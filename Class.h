#ifndef CLASS_H
#define CLASS_H

#include "value.h"
#include "Func.h"
#include <memory>
#include <string>
#include <unordered_map>

class Class : public Callable {
private:
    std::unordered_map<std::string, std::shared_ptr<Func>> methods;
public:
    const std::string name;
    const std::shared_ptr<Class> superclass;

    Class(std::string name_,
          std::shared_ptr<Class> superclass_,
          std::unordered_map<std::string, std::shared_ptr<Func>> methods_);

    std::shared_ptr<Func> get_method(const std::string &method_name);

    virtual unsigned arity() override;
    virtual Value call(Interpreter &interp, const std::vector<Value> &args) override;
    virtual std::string str() const override;
};

#endif // CLASS_H
