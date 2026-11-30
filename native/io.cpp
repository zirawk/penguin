#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <iostream>

namespace {

const NativeDef defs[] = {
    { "print", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            for (unsigned i = 0; i < args.size(); ++i) {
                if (i) std::cout << ' ';
                std::cout << stringify(args[i]);
            }
            std::cout << '\n';
            return {};
        }
    },
};

} // namespace

void register_io(Environment &e)
{
    register_defs(e, defs);
}
