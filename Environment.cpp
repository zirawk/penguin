#include "Environment.h"
#include "error.h"
#include <memory>
#include <optional>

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

void Environment::define(const std::string &name, Value val)
{
    values.insert_or_assign(name, std::move(val));
}

// 沿链递归查找变量
Value Environment::get(const Token &name)
{
    auto it = values.find(name.lexeme);
    if (it != values.end()) return it->second;

    if (outer != nullptr) return outer->get(name);

    throw RuntimeError{name, "Undefined variable."};
}

// 仅在指定环境查找变量
Value Environment::get_at(int distance, const Token &name)
{
    Environment *env = ancestor(distance);
    auto it = env->values.find(name.lexeme);
    if (it != env->values.end()) return it->second;

    throw RuntimeError{name, "Undefined variable."};
}

std::optional<Value> Environment::find_at(int distance, const std::string &name)
{
    Environment *env = ancestor(distance);
    auto it = env->values.find(name);
    if (it != env->values.end()) return it->second;
    return std::nullopt;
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
        throw RuntimeError{name, "Undefined variable."};
    }
}

// 仅在指定环境查找变量
void Environment::assign_at(int distance, const Token &name, const Value &val)
{
    Environment *env = ancestor(distance);
    auto it = env->values.find(name.lexeme);
    if (it != env->values.end()) {
        it->second = val;
        return;
    }
    throw RuntimeError{name, "Undefined variable."};
}
