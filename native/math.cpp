#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <cmath>
#include <variant>
#include <vector>

namespace {

double num(const Value &v, const char *func)
{
    if (auto d = std::get_if<double>(&v)) return *d;
    throw NativeError{func, "Expect number.", 0};
}

const NativeDef defs[] = {
    { "sqrt", 1, [](Interpreter &, const std::vector<Value> &args) -> Value
        { return sqrt(num(args[0], "sqrt")); } },
};

} // namespace

void register_math(Environment &e)
{
    register_defs(e, defs);
}
