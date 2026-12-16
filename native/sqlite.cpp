#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <cmath>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>
#include "../sqlite/sqlite3.h"

namespace {

// 已打开的数据库，按路径复用连接
// 同一路径的调用共用一个连接，因此可以跨调用开事务
// 连接在 sqlite_close 时或进程退出时关闭
std::unordered_map<std::string, sqlite3 *> &connections()
{
    static struct Cache {
        std::unordered_map<std::string, sqlite3 *> open;
        ~Cache()
        {
            for (const auto &[path, db] : open) sqlite3_close_v2(db);
        }
    } cache;
    return cache.open;
}

// 报告 SQLite 的错误，消息取自 SQLite
[[noreturn]] void fail(sqlite3 *db, const char *func)
{
    throw NativeError{func, sqlite3_errmsg(db), 0};
}

// 取得 path 对应的连接，尚未打开则打开
sqlite3 *get_connection(const std::string &path, const char *func)
{
    auto &conns = connections();
    auto it = conns.find(path);
    if (it != conns.end()) return it->second;

    sqlite3 *db = nullptr;
    // 与 sqlite3_open 相同：以读写方式打开，文件不存在时创建
    int rc = sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (rc != SQLITE_OK) {
        // 打开失败时 db 也可能非空，先取错误消息再释放
        NativeError e{func, db ? sqlite3_errmsg(db) : "unable to open database file", 0};
        sqlite3_close(db);
        throw e;
    }
    conns.emplace(path, db);
    return db;
}

// arg 必须是字符串
const std::string &get_string(const Value &arg, const char *func, const char *what)
{
    if (auto s = std::get_if<std::string>(&arg)) return *s;
    throw NativeError{func, std::string("Expect a string as ") + what + ".", 0};
}

// 把脚本里的值绑定为 SQL 参数
void bind_value(sqlite3 *db, sqlite3_stmt *stmt, int index, const Value &v, const char *func)
{
    int rc;
    if (std::holds_alternative<std::monostate>(v)) {
        rc = sqlite3_bind_null(stmt, index);
    } else if (auto b = std::get_if<bool>(&v)) {
        rc = sqlite3_bind_int(stmt, index, *b ? 1 : 0);
    } else if (auto d = std::get_if<double>(&v)) {
        // 整数值按 INTEGER 绑定，其余按 REAL，与直接写 SQL 字面量时一致
        // 2^53 以内的整数都能被 double 精确表示
        if (*d == std::floor(*d) && std::fabs(*d) <= 9007199254740992.0) {
            rc = sqlite3_bind_int64(stmt, index, static_cast<sqlite3_int64>(*d));
        } else {
            rc = sqlite3_bind_double(stmt, index, *d);
        }
    } else if (auto s = std::get_if<std::string>(&v)) {
        // SQLITE_TRANSIENT：由 SQLite 复制一份内容，不依赖脚本里的字符串
        rc = sqlite3_bind_text(stmt, index, s->c_str(), static_cast<int>(s->size()), SQLITE_TRANSIENT);
    } else {
        throw NativeError{func, "Expect nil, number or string as parameter.", 0};
    }

    if (rc != SQLITE_OK) fail(db, func);
}

// 读取一列：NULL -> nil，INTEGER/REAL -> 数字，TEXT/BLOB -> 字符串
Value column_value(sqlite3_stmt *stmt, int index)
{
    switch (sqlite3_column_type(stmt, index)) {
    case SQLITE_INTEGER:
        return static_cast<double>(sqlite3_column_int64(stmt, index));
    case SQLITE_FLOAT:
        return sqlite3_column_double(stmt, index);
    case SQLITE_TEXT:
    case SQLITE_BLOB: {
        // 先取 text 再取 bytes，按长度构造，内容里可以含有 '\0'
        const char *text = reinterpret_cast<const char *>(sqlite3_column_text(stmt, index));
        int size = sqlite3_column_bytes(stmt, index);
        return text ? std::string(text, static_cast<std::size_t>(size)) : std::string{};
    }
    default:
        return std::monostate{};
    }
}

// 回调的实参规则与脚本里调用函数时一致：多于元数报错，少于补 nil
void invoke(Interpreter &interp, const std::shared_ptr<Callable> &callback, std::vector<Value> args)
{
    int arity = callback->arity();
    if (arity >= 0 && static_cast<int>(args.size()) > arity) {
        throw NativeError{"sqlite_query", "Expect no more than " + std::to_string(arity)
                + " columns but got " + std::to_string(args.size()) + ".", 0};
    }
    for (int i = static_cast<int>(args.size()); i < arity; ++i) args.push_back(std::monostate{});
    callback->call(interp, args);
}

// 依次执行 sql 中的每条语句
// params 按出现顺序绑定给各条语句的 ?
// callback 非空时，每取到一行就以各列为实参调用它
// 返回取到的行数
int run_sql(Interpreter &interp, sqlite3 *db, const std::string &sql,
            const std::shared_ptr<Callable> *callback, std::span<const Value> params, const char *func)
{
    int rows = 0;
    std::size_t bound = 0; // 已绑定的参数个数
    const char *rest = sql.c_str();

    while (*rest != '\0') {
        sqlite3_stmt *handle = nullptr;
        const char *tail = nullptr;
        if (sqlite3_prepare_v2(db, rest, -1, &handle, &tail) != SQLITE_OK) fail(db, func);

        // handle 为空表示剩下的只有空白或分号
        if (!handle) break;
        // 离开作用域时（包括抛异常时）释放语句
        std::unique_ptr<sqlite3_stmt, int (*)(sqlite3_stmt *)> stmt{handle, sqlite3_finalize};
        rest = tail;

        int count = sqlite3_bind_parameter_count(handle);
        for (int i = 1; i <= count; ++i) {
            // 参数不足时剩下的 ? 不绑定，SQLite 把它当作 NULL
            if (bound < params.size()) bind_value(db, handle, i, params[bound], func);
            ++bound;
        }

        int rc;
        while ((rc = sqlite3_step(handle)) == SQLITE_ROW) {
            ++rows;
            if (!callback) continue;

            std::vector<Value> row;
            int columns = sqlite3_column_count(handle);
            for (int i = 0; i < columns; ++i) row.push_back(column_value(handle, i));
            invoke(interp, *callback, std::move(row));
        }
        if (rc != SQLITE_DONE) fail(db, func);
    }

    if (bound < params.size()) {
        throw NativeError{func, "Expect no more than " + std::to_string(bound)
                + " parameters but got " + std::to_string(params.size()) + ".", 0};
    }
    return rows;
}

const NativeDef defs[] = {
    { "sqlite_exec", -1, [](Interpreter &interp, std::vector<Value> &args) -> Value
        {
            // (path, sql, 绑定给 ? 的参数...)
            if (args.size() < 2)
                throw NativeError{"sqlite_exec", "Expect at least 2 arguments: path, sql.", 0};
            const std::string &path = get_string(args[0], "sqlite_exec", "database path");
            const std::string &sql = get_string(args[1], "sqlite_exec", "sql");

            sqlite3 *db = get_connection(path, "sqlite_exec");
            int before = sqlite3_total_changes(db);
            run_sql(interp, db, sql, nullptr, std::span<const Value>(args).subspan(2), "sqlite_exec");
            // 返回受影响的行数
            return static_cast<double>(sqlite3_total_changes(db) - before);
        }
    },
    { "sqlite_query", -1, [](Interpreter &interp, std::vector<Value> &args) -> Value
        {
            // (path, sql, callback, 绑定给 ? 的参数...)
            if (args.size() < 3)
                throw NativeError{"sqlite_query", "Expect at least 3 arguments: path, sql, callback.", 0};
            const std::string &path = get_string(args[0], "sqlite_query", "database path");
            const std::string &sql = get_string(args[1], "sqlite_query", "sql");
            // 先确认回调是函数，再去执行语句
            auto callback = std::get_if<std::shared_ptr<Callable>>(&args[2]);
            if (!callback) throw NativeError{"sqlite_query", "Expect a function as callback.", 0};

            sqlite3 *db = get_connection(path, "sqlite_query");
            // 返回交给回调的行数
            return static_cast<double>(run_sql(interp, db, sql, callback,
                                               std::span<const Value>(args).subspan(3), "sqlite_query"));
        }
    },
    { "sqlite_close", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const std::string &path = get_string(args[0], "sqlite_close", "database path");

            auto &conns = connections();
            auto it = conns.find(path);
            if (it != conns.end()) {
                sqlite3_close_v2(it->second);
                conns.erase(it);
            }
            return {};
        }
    },
};

} // namespace

void register_sqlite(Environment &e)
{
    register_defs(e, defs);
}
