#include "Interpreter.h"
#include "Class.h"
#include "Expr.h"
#include "Instance.h"
#include "Environment.h"
#include "Stmt.h"
#include "Token.h"
#include "Func.h"
#include "value.h"
#include "error.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace {
class EnvGuard {
private:
    std::shared_ptr<Environment> &slot;
    std::shared_ptr<Environment> saved;
public:
    // 初始化引用，保存原始值
    EnvGuard(std::shared_ptr<Environment> &slot_, std::shared_ptr<Environment> next)
        : slot(slot_), saved(slot_)
    { slot = std::move(next); } // 赋新值
    
    EnvGuard(const EnvGuard &) = delete;
    EnvGuard &operator=(const EnvGuard &) = delete;

    // 析构时恢复原始值
    ~EnvGuard()
    { slot = std::move(saved); }
};

struct Break {};
struct Continue {};

class ClockFunc : public Callable {
public:
    virtual unsigned arity() override
    { return 0; }

    virtual Value call(Interpreter &, const std::vector<Value> &) override
    {
        using namespace std::chrono;
        return duration<double>(steady_clock::now().time_since_epoch()).count();
    }

    virtual std::string str() const override
    { return "<native fun clock>"; }
};
}

Interpreter::Interpreter() : env(std::make_shared<Environment>()), global(env)
{
    global->define("clock", std::make_shared<ClockFunc>());
}

double Interpreter::number(const Value &v, const Token &op)
{
    if (auto d = std::get_if<double>(&v)) return *d;
    throw RuntimeError{op, "Operand must be a number."};
}

Value Interpreter::add(const Value &l, const Value &r, const Token &op)
{
    auto ld = std::get_if<double>(&l);
    auto rd = std::get_if<double>(&r);
    if (ld && rd) return *ld + *rd;

    auto ls = std::get_if<std::string>(&l);
    auto rs = std::get_if<std::string>(&r);
    if (ls && rs) return *ls + *rs;

    throw RuntimeError{op, "Operands must be numbers or strings."};
}

Value Interpreter::evaluate(const Expr &expr)
{
    // Interpreter as ExprVisitor，作用为求值
    expr.accept(*this);
    return std::move(result);
}

void Interpreter::execute(const Stmt &stmt)
{
    // Interpreter as StmtVisitor，作用为执行语句
    stmt.accept(*this);
}

// 赋值表达式 - 对表达式求值同时完成赋值
void Interpreter::visit(const Assign &o)
{
    Value val = evaluate(*o.value);
    // env->assign(o.name, val);
    auto it = locals.find(&o);
    if (it != locals.end()) {
        int distance = it->second;
        env->assign_at(distance, o.name, val);
    } else {
        global->assign(o.name, val);
    }
    result = std::move(val);
}

void Interpreter::visit(const Set &o)
{
    Value object = evaluate(*o.object);

    if (auto obj = std::get_if<std::shared_ptr<Instance>>(&object)) {
        Value value = evaluate(*o.value);
        (*obj)->set(o.property, value);
        result = std::move(value);
        return;
    }

    throw RuntimeError{o.property, "Only instances have fields."};
}

// 与 Lua 相似，逻辑运算的结果未必是布尔值
void Interpreter::visit(const Logical &o)
{
    Value left = evaluate(*o.left);

    // 短路
    if (o.op.type == AND) {
        // left 为假 -> 直接返回 left
        if (!boolean(left)) {
            result = std::move(left);
            return;
        }
    } else { // OR
        // left 为真 -> 直接返回 left
        if (boolean(left)) {
            result = std::move(left);
            return;
        }
    }

    // 未短路，返回 right
    result = evaluate(*o.right);
}

void Interpreter::visit(const Binary &o)
{
    Value l = evaluate(*o.left);
    Value r = evaluate(*o.right);

    switch (o.op.type) {
    case MINUS:
        result = number(l, o.op) - number(r, o.op);
        break;
    case STAR:
        result = number(l, o.op) * number(r, o.op);
        break;
    case SLASH:
        result = number(l, o.op) / number(r, o.op);
        break;
    case GREATER:
        result = number(l, o.op) > number(r, o.op);
        break;
    case GREATER_EQUAL:
        result = number(l, o.op) >= number(r, o.op);
        break;
    case LESS:
        result = number(l, o.op) < number(r, o.op);
        break;
    case LESS_EQUAL:
        result = number(l, o.op) <= number(r, o.op);
        break;

    case BANG_EQUAL:
        result = l != r;
        break;
    case EQUAL_EQUAL:
        result = l == r;
        break;

    case PLUS:
        result = add(l, r, o.op);
        break;
    default:
        break; // Unreachable
    }
}

void Interpreter::visit(const Unary &o)
{
    Value right = evaluate(*o.right);

    switch (o.op.type) {
    case BANG:
        result = !boolean(right);
        break;
    case MINUS:
        result = -number(right, o.op);
        break;
    default:
        break; // Unreachable
    }
}

void Interpreter::visit(const Call &o)
{
    Value callee = evaluate(*o.callee);
    // std::shared_ptr<Callable> *fn
    auto fn = std::get_if<std::shared_ptr<Callable>>(&callee);
    if (!fn) {
        throw RuntimeError{o.rparen, "Calling an uncallable target."};
    }

    // shared_ptr 拷贝
    auto func = *fn;

    if (o.args.size() > func->arity()) {
        throw RuntimeError{o.rparen, "Expect no more than " + std::to_string(func->arity())
                + " arguments but got " + std::to_string(o.args.size()) + "."};
    }

    std::vector<Value> args;
    for (const auto &arg : o.args) {
        // 对每个参数求值
        args.push_back(evaluate(*arg));
    }

    result = func->call(*this, args);
}

void Interpreter::visit(const Get &o)
{
    auto object = evaluate(*o.object);
    if (auto obj = std::get_if<std::shared_ptr<Instance>>(&object)) {
        result = (*obj)->get(o.property);
        return;
    }

    throw RuntimeError{o.property, "Only instances have properties."};
}

void Interpreter::visit(const Grouping &o)
{
    result = evaluate(*o.expr);
}

void Interpreter::visit(const Literal &o)
{
    // o.lit 有 const 属性，std::move 无效
    result = o.lit;
}

void Interpreter::visit(const Variable &o)
{
    auto it = locals.find(&o);
    if (it != locals.end()) {
        result = env->get_at(it->second, o.name);
    } else {
        result = global->get(o.name);
    }
}

void Interpreter::visit(const This &o)
{
    // Resolver 已保证：只要 this 能通过静态检查
    // locals 一定含有对应的键
    // 且对于 this 而言，层数是确定的，不应回落到全局
    result = env->get_at(locals.at(&o), o.keyword);

    //auto it = locals.find(&o);
    //if (it != locals.end()) {
    //    result = env->get_at(it->second, o.keyword);
    //} else {
    //    result = global->get(o.keyword);
    //}
}

// 通过查 locals 拿到 super 所指的类
// 再动态查找类中的 method
void Interpreter::visit(const Super &o)
{
    // Resolver 已保证键存在
    int distance = locals.at(&o);

    // Resolver 已保证：只要 super 能通过静态检查
    // super 和 this 一定分别在 distance 和 distance-1 层
    auto super = env->find_at(distance, "super");
    auto self = env->find_at(distance - 1, "this");
    assert(super && self);

    // 理论上，这里的转换不会失败
    auto superclass = std::dynamic_pointer_cast<Class>(
            std::get<std::shared_ptr<Callable>>(*super));
    auto object = std::get<std::shared_ptr<Instance>>(*self);

    auto method = superclass->get_method(o.method.lexeme);
    if (!method) throw RuntimeError{o.method, "Undefined method."};

    result = method->bind(object);
}

void Interpreter::visit(const ExprStmt &o)
{
    evaluate(*o.expr);
}

void Interpreter::visit(const VarDeclStmt &o)
{
    // 对变量的初始化表达式求值
    Value init = evaluate(*o.initializer);
    env->define(o.name.lexeme, std::move(init));
}

void Interpreter::visit(const FuncDeclStmt &o)
{
    // 构造Func，传入函数声明和当前环境
    auto func = std::make_shared<Func>(&o, env);
    // 将函数加入当前环境
    env->define(o.name.lexeme, std::move(func));
}

// super 指向的类仅与其所在类有关
// super 永远指向其所在类的父类
// 因此在解释类的声明时，就要给类中每个方法传入带 super 的环境
void Interpreter::visit(const ClassDeclStmt &o)
{
    std::shared_ptr<Class> superclass = nullptr;
    if (o.superclass) {
        // evaluate 若返回，变量一定存在
        Value val = evaluate(*o.superclass);
        // Value 特化为 Callable
        auto callable = std::get_if<std::shared_ptr<Callable>>(&val);
        // Callable 特化为 Class
        if (callable) superclass = std::dynamic_pointer_cast<Class>(*callable);

        if (!superclass) throw RuntimeError{o.superclass->name, "Superclass should be a class."};
    }

    env->define(o.name.lexeme, std::monostate{});

    std::shared_ptr<Environment> method_env = env;
    // 若存在父类，套一层带 super 的环境
    if (superclass) {
        method_env = std::make_shared<Environment>(env);
        method_env->define("super", superclass);
    }

    std::unordered_map<std::string, std::shared_ptr<Func>> methods;
    for (const auto &method : o.methods) {
        // 以 method 为函数定义，传入环境，构造 func
        auto func = std::make_shared<Func>(method.get(), method_env);
        methods[method->name.lexeme] = std::move(func);
    }

    auto klass = std::make_shared<Class>(o.name.lexeme, std::move(superclass), std::move(methods));
    env->assign(o.name, std::move(klass));
}

void Interpreter::visit(const BlockStmt &o)
{
    auto block_env = std::make_shared<Environment>(env);
    execute_block(o.stmts, block_env);
}

void Interpreter::visit(const IfStmt &o)
{
    Value cond = evaluate(*o.condition);
    if (boolean(cond)) {
        execute(*o.then_stmt);
    } else if (o.else_stmt) {
        execute(*o.else_stmt);
    }
}

void Interpreter::visit(const WhileStmt &o)
{
    while (boolean(evaluate(*o.condition))) {
        try {
            execute(*o.body);
        } catch (const Break &) {
            return; // 捕获 Break 信号，终止循环
        } catch (const Continue &) {}
    }
}

void Interpreter::visit(const ForStmt &o)
{
    auto loop_env = std::make_shared<Environment>(env);
    EnvGuard guard(env, loop_env);

    if (o.initializer) execute(*o.initializer);

    while (boolean(evaluate(*o.condition))) {
        try {
            execute(*o.body);
        } catch (const Break &) {
            return;
        } catch (const Continue &) {}

        if (o.increment) evaluate(*o.increment);
    }
}

void Interpreter::visit(const BreakStmt &)
{
    throw Break{};
}

void Interpreter::visit(const ContinueStmt &)
{
    throw Continue{};
}

void Interpreter::visit(const ReturnStmt &o)
{
    Value val = std::monostate{};
    if (o.value) val = evaluate(*o.value);
    throw Return{val};
}

void Interpreter::visit(const PrintStmt &o)
{
    Value val = evaluate(*o.expr);
    std::cout << stringify(val) << '\n';
}

void Interpreter::commit_locals(std::unordered_map<const Expr *, int> locals_)
{
    locals.merge(locals_);
    // AST 中每个 Expr 只被解析一次，地址不会被复用
    // 所以 pending 和 locals 不应有交集
    assert(locals_.empty());
}

void Interpreter::execute_block(const std::vector<std::unique_ptr<Stmt>> &stmts,
                                std::shared_ptr<Environment> nenv)
{
    EnvGuard guard(env, nenv);
    for (const auto &stmt : stmts) execute(*stmt);
}

void Interpreter::interpret(std::vector<std::unique_ptr<Stmt>> stmts)
{
    unsigned first = kept_stmts.size();
    for (auto &s : stmts) kept_stmts.push_back(std::move(s));

    try {
        for (unsigned i = first; i < kept_stmts.size(); ++i)
            execute(*kept_stmts[i]);
    } catch (const RuntimeError &e) {
        error(e);
    }
}
