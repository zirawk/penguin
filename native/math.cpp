#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <cmath>
#include <vector>

namespace {

int igcd(int a, int b)
{
    a = std::abs(a);
    b = std::abs(b);
    while (b != 0) {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

const NativeDef defs[] = {
    { "sum", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double total = 0;
            for (auto &a : args) total += num(a, "sum");
            return total;
        }
    },

    { "max", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"max", "Need 1 argument at least.", 0};
            double best = num(args[0], "max");
            for (unsigned i = 1; i < args.size(); ++i) {
                double d = num(args[i], "max");
                if (d > best) best = d;
            }
            return best;
        }
    },

    { "min", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"min", "Need 1 argument at least.", 0};
            double best = num(args[0], "min");
            for (unsigned i = 1; i < args.size(); ++i) {
                double d = num(args[i], "min");
                if (d < best) best = d;
            }
            return best;
        }
    },

    { "avg", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"avg", "Need 1 argument at least.", 0};
            double total = 0;
            for (auto &a : args) total += num(a, "avg");
            return total / args.size();
        }
    },

    { "sqrt", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            return sqrt(num(args[0], "sqrt"));
        }
    },

    { "pow", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double x = num(args[0], "pow");
            double y = num(args[1], "pow");
            return std::pow(x, y);
        }
    },

    { "square", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double x = num(args[0], "square");
            return x * x;
        }
    },

    { "cube", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double x = num(args[0], "cube");
            return x * x * x;
        }
    },

    { "fac", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int n = static_cast<int>(num(args[0], "fac"));
            if (n < 0) throw NativeError{"fac", "Need non-negative.", 0};
            double result = 1;
            for (int i = 2; i <= n; ++i) result *= i;
            return result;
        }
    },

    { "gcd", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int a = static_cast<int>(num(args[0], "gcd"));
            int b = static_cast<int>(num(args[1], "gcd"));
            return static_cast<double>(igcd(a, b));
        }
    },

    { "lcm", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int a = static_cast<int>(num(args[0], "lcm"));
            int b = static_cast<int>(num(args[1], "lcm"));
            if (a == 0 || b == 0) return 0.0; // TODO ?
            int g = igcd(a, b);
            return static_cast<double>(a / g * b);
        }
    },

    { "variance", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"variance", "Need 1 argument at least.", 0};
            double sum = 0;
            for (auto &a : args) sum += num(a, "variance");
            double mean = sum / args.size();
            double sq = 0;
            for (auto &a : args) {
                double d = num(a, "variance") - mean;
                sq += d * d;
            }
            return sq / args.size();
        }
    },

    { "comb", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int n = static_cast<int>(num(args[0], "comb"));
            int k = static_cast<int>(num(args[1], "comb"));
            if (k < 0 || k > n) return 0.0;
            if (k > n - k) k = n - k;
            double result = 1;
            for (int i = 1; i <= k; ++i) {
                result = result * (n - k + i) / i;
            }
            return result;
        }
    },

    { "fib", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int n = static_cast<int>(num(args[0], "fib"));
            if (n < 0) throw NativeError{"fib", "Need non-negative.", 0};
            if (n <= 1) return static_cast<double>(n);

            double prev = 0, cur = 1;
            for (int i = 2; i <= n; ++i) {
                double next = prev + cur;
                prev = cur;
                cur = next;
            }
            return cur;
        }
    },

    { "isPrime", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int n = static_cast<int>(num(args[0], "isPrime"));
            if (n < 2) return false;
            for (int i = 2; i * i <= n; ++i) {
                if (n % i == 0) return false;
            }
            return true;
        }
    },

    { "clamp", 3, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double x  = num(args[0], "clamp");
            double lo = num(args[1], "clamp");
            double hi = num(args[2], "clamp");
            if (x < lo) return lo;
            if (x > hi) return hi;
            return x;
        }
    },

    { "sign", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double x = num(args[0], "sign");
            if (x > 0) return 1.0;
            if (x < 0) return -1.0;
            return 0.0;
        }
    },

    { "isEven", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int n = static_cast<int>(num(args[0], "isEven"));
            return n % 2 == 0;
        }
    },
};

} // namespace

void register_math(Environment &e)
{
    register_defs(e, defs);
}
