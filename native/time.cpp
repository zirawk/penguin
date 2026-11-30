#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <chrono>

namespace {

const NativeDef defs[] = {
    {"clock", 0, [](Interpreter &, const std::vector<Value> &) -> Value
        {
            using namespace std::chrono;
            return duration<double>(steady_clock::now().time_since_epoch()).count();
        }
    },
};

}; // namespace

void register_time(Environment &e)
{
    register_defs(e, defs);
}
