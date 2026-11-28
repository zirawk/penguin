#include "Instance.h"
#include "error.h"

Instance::Instance(Class &klass_) : klass(klass_) {}

Value Instance::get(const Token &property)
{
    auto it = fields.find(property.lexeme);
    if (it != fields.end()) return it->second;

    auto method = klass.get_method(property.lexeme);
    if (method) return method->bind(shared_from_this());

    throw RuntimeError{property, "Undefined property."};
}

void Instance::set(const Token &property, Value value)
{
    fields.insert_or_assign(property.lexeme, std::move(value));
}

std::string Instance::str() const
{
    return "<obj " + klass.name + ">";
}
