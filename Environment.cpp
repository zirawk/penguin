#include "Environment.h"
#include "error.h"
#include <memory>

Environment::Environment() : outer(nullptr) {}

Environment::Environment(std::shared_ptr<Environment> out) : outer(out) {}

Environment *Environment::ancestor(int distance)
{
    auto env = this;
    for (int i = 0; i < distance; ++i) {
        env = env->outer.get();
    }
    return env;
}

void Environment::define(const std::string &name, const Value &val)
{
    values.insert_or_assign(name, val);
}

// 沿链递归查找变量
Value Environment::get(const Token &name)
{
    auto it = values.find(name.lexeme);
    if (it != values.end()) return it->second;

    if (outer != nullptr) return outer->get(name);

    error(name, "Undefined variable.");
    throw RuntimeError{};
}

// 仅在当前环境查找变量
Value Environment::get_at(int distance, const Token &name)
{
    auto vals = ancestor(distance)->values;
    auto it = vals.find(name.lexeme);
    if (it != vals.end()) return it->second;

    error(name, "Undefined variable.");
    throw RuntimeError{};
}

// 沿链递归查找变量
void Environment::assign(const Token &name, const Value &val)
{
    auto it = values.find(name.lexeme);
    if (it != values.end()) {
        it->second = val;
    } else if (outer != nullptr) {
        outer->assign(name, val);
    } else {
        error(name, "Undefined variable.");
        throw RuntimeError{};
    }
}

// 仅在当前环境查找变量
void Environment::assign_at(int distance, const Token &name, const Value &val)
{
    auto vals = ancestor(distance)->values;
    auto it = vals.find(name.lexeme);
    if (it != vals.end()) {
        it->second = val;
        return;
    }
    error(name, "Undefined variable.");
    throw RuntimeError{};
}
