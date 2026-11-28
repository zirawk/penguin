#ifndef INSTANCE_H
#define INSTANCE_H

#include "Class.h"
#include "Token.h"
#include <memory>
#include <unordered_map>

class Instance : public std::enable_shared_from_this<Instance> {
private:
    Class &klass;
    std::unordered_map<std::string, Value> fields;
public:
    Instance(Class &klass_);
    Value get(const Token &property);
    void set(const Token &property, Value value);
    std::string str() const;
};


#endif // INSTANCE_H
