#include "native.h"
#include "../value.h"
#include "../Environment.h"

#if defined(_WIN32)
#  include "../sqlite/sqlite3.h"
#elif defined(__linux__)
#  include <sqlite3.h>
#else
#  error "Unsupported platform."
#endif

namespace {

sqlite3 *db = nullptr;

const NativeDef defs[] = {
    { "dbOpen", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string path = str(args[0], "dbOpen");
            if (db) sqlite3_close(db);
            int code = sqlite3_open(path.c_str(), &db);
            if (code != SQLITE_OK) {
                std::string msg = sqlite3_errmsg(db);
                sqlite3_close(db);
                db = nullptr;
                throw NativeError{"dbOpen", msg, 0};
            }
            return true;
        }
    },

    { "dbExec", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (!db) throw NativeError{"dbExec", "No database opened.", 0};
            std::string sql = str(args[0], "dbExec");
            char *err = nullptr;
            int code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &err);
            if (code != SQLITE_OK) {
                std::string msg = err ? err : sqlite3_errmsg(db);
                sqlite3_free(err);
                throw NativeError{"dbExec", msg, 0};
            }
            return std::string("OK");
        }
    },

    { "dbQuery", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (!db) throw NativeError{"dbQuery", "No database opened.", 0};
            std::string sql = str(args[0], "dbQuery");
            sqlite3_stmt *stmt = nullptr;
            int code = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            if (code != SQLITE_OK) {
                std::string msg = sqlite3_errmsg(db);
                throw NativeError{"dbQuery", msg, 0};
            }

            std::string out;
            int cols = sqlite3_column_count(stmt);
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                for (int c = 0; c < cols; ++c) {
                    if (c) out += '|';
                    const unsigned char *text = sqlite3_column_text(stmt, c);
                    out += text ? (const char *)text : "";
                }
                out += '\n';
            }
            sqlite3_finalize(stmt);
            return out;
        }
    },

    { "dbClose", 0, [](Interpreter &, std::vector<Value> &) -> Value
        {
            if (!db) return false;
            sqlite3_close(db);
            db = nullptr;
            return true;
        }
    },
};

} // namespace

void register_db(Environment &e)
{
    register_defs(e, defs);
}
