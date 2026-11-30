#include "Class.h"
#include "Instance.h"
#include <memory>
#include <unordered_map>

Class::Class(std::string name_,
             std::shared_ptr<Class> superclass_,
             std::unordered_map<std::string, std::shared_ptr<Func>> methods_)
    : methods(std::move(methods_)),
      name(std::move(name_)),
      superclass(std::move(superclass_)) {}

std::shared_ptr<Func> Class::get_method(const std::string &method_name)
{
    auto it = methods.find(method_name);
    if (it != methods.end()) return it->second;

    if (superclass) return superclass->get_method(method_name);

    return nullptr;
}

// 类的元数即为构造函数的元数
unsigned Class::arity()
{
    auto it = methods.find("init");
    if (it != methods.end()) return it->second->arity();
    return 0;
}

Value Class::call(Interpreter &interp, const std::vector<Value> &args)
{
    auto instance = std::make_shared<Instance>(*this);
    
    auto it = methods.find("init");
    if (it != methods.end()) {
        // 为 init 方法绑定指向实例的 this 并调用
        it->second->bind(instance)->call(interp, args);
    }

    // 局部变量，隐式移动/NVRO
    return instance;
}

std::string Class::str() const
{
    return "<class " + name + ">";
}
