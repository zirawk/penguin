#include "native.h"
#include <cassert>
#include <memory>

NativeFunc::NativeFunc(std::string name_, int arity__, Body body_)
    : name(std::move(name_)), arity_(arity__), body(std::move(body_)) {}

int NativeFunc::arity()
{
    return arity_;
}

Value NativeFunc::call(Interpreter &interp, std::vector<Value> &args)
{
    assert(arity_ < 0 || args.size() == arity_);

    return body(interp, args);
}

std::string NativeFunc::str() const
{
    return "<native fun " + name + ">";
}

double num(const Value &v, const char *func)
{
    if (auto d = std::get_if<double>(&v)) return *d;
    throw NativeError{func, "Expect number.", 0};
}

std::string str(const Value &v, const char *func)
{
    if (auto s = std::get_if<std::string>(&v)) return *s;
    throw NativeError{func, "Expect string.", 0};
}

void register_defs(Environment &e, std::span<const NativeDef> defs)
{
    for (const auto &def : defs)
        e.define(def.name, std::make_shared<NativeFunc>(def.name, def.arity, def.body));
}

void register_native(Environment &e)
{
    register_type(e);
    register_io(e);
    register_string(e);
    register_math(e);
    register_time(e);
    register_sqlite(e);
}
