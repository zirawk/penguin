#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "value.h"
#include "Token.h"
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

class Environment {
private:
    std::shared_ptr<Environment> outer;
    std::unordered_map<std::string, Value> values;

    Environment *ancestor(int distance);
public:
    Environment();
    Environment(std::shared_ptr<Environment> out);

    void define(const std::string &name, Value val);

    Value get(const Token &name);
    Value get_at(int distance, const Token &name);
 
    // 只查找不报错
    // 若找不到返回 std::nullopt
    std::optional<Value> find_at(int distance, const std::string &name);

    void assign(const Token &name, const Value &val);
    void assign_at(int distance, const Token &name, const Value &val);
};

#endif // ENVIRONMENT_H
