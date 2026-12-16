#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <string_view>
#include <charconv>

namespace {

const NativeDef defs[] = {
    { "type", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const Value &v = args[0];
            if (std::holds_alternative<std::monostate>(v)) return std::string("nil");
            if (std::holds_alternative<bool>(v))           return std::string("bool");
            if (std::holds_alternative<double>(v))         return std::string("number");
            if (std::holds_alternative<std::string>(v))    return std::string("string");
            if (std::holds_alternative<std::shared_ptr<Callable>>(v)) return std::string("function");
            if (std::holds_alternative<std::shared_ptr<Instance>>(v)) return std::string("object");
            return std::string("unknown"); // Unreachable
        }
    },

    { "num", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const Value &v = args[0];

            if (auto d = std::get_if<double>(&v)) return *d;
            if (auto b = std::get_if<bool>(&v))   return *b ? 1.0 : 0.0;

            if (auto s = std::get_if<std::string>(&v)) {
                std::string_view sv(*s);
                // from_chars 不识别开头的 '+'
                if (sv.front() == '+') {
                    sv.remove_prefix(1);
                    if (sv.empty()) throw NativeError{"num", "Cannot convert.", 0};
                }

                double result;
                auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), result);

                if (ec != std::errc{} || ptr != sv.data() + sv.size()) {
                    throw NativeError{"num", "Cannot convert.", 0};
                }

                return result;
            }

            throw NativeError{"num", "Cannot convert.", 0};
        }
    },

    { "str", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            return stringify(args[0]);
        }
    },

    { "bool", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            return boolean(args[0]);
        }
    },
};

} // namespace

void register_type(Environment &e)
{
    register_defs(e, defs);
}
