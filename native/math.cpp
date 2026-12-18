#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <cmath>
#include <vector>
#include <algorithm>

namespace {

// 把可变参数全部取成数字
std::vector<double> numbers(const std::vector<Value> &args, const char *func)
{
    std::vector<double> nums;
    for (auto &a : args) nums.push_back(num(a, func));
    return nums;
}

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
    { "abs", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double x = num(args[0], "abs");
            return x < 0 ? -x : x;
        }
    },

    // 累加
    { "sum", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double total = 0;
            for (auto &a : args) total += num(a, "sum");
            return total;
        }
    },

    // 累乘
    { "product", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double total = 1;
            for (auto &a : args) total *= num(a, "product");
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

    // 算术平均
    { "avg", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"avg", "Need 1 argument at least.", 0};
            double total = 0;
            for (auto &a : args) total += num(a, "avg");
            return total / args.size();
        }
    },

    // 几何平均
    { "geomean", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"geomean", "Need 1 argument at least.", 0};
            // 用对数求和再取指数，避免多个数直接相乘溢出
            double total = 0;
            for (auto &a : args) {
                double x = num(a, "geomean");
                if (x <= 0) throw NativeError{"geomean", "Need positive numbers.", 0};
                total += std::log(x);
            }
            return std::exp(total / args.size());
        }
    },

    // 调和平均
    { "harmonic", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"harmonic", "Need 1 argument at least.", 0};
            double total = 0;
            for (auto &a : args) {
                double x = num(a, "harmonic");
                if (x == 0) throw NativeError{"harmonic", "Zero has no reciprocal.", 0};
                total += 1.0 / x;
            }
            // 调和平均：n / (1/x1 + 1/x2 + ...)
            return args.size() / total;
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

    // 方差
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

    // 总体标准差
    { "stdev", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"stdev", "Need 1 argument at least.", 0};
            std::vector<double> nums = numbers(args, "stdev");
            double total = 0;
            for (double x : nums) total += x;
            double mean = total / nums.size();
            double sq = 0;
            for (double x : nums) {
                double d = x - mean;
                sq += d * d;
            }
            // 和 variance 保持一致，除以 n 得到总体标准差
            return std::sqrt(sq / nums.size());
        }
    },

    // 中位数
    { "median", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"median", "Need 1 argument at least.", 0};
            std::vector<double> nums;
            for (auto &a : args) nums.push_back(num(a, "median"));
            std::sort(nums.begin(), nums.end());
            size_t mid = nums.size() / 2;
            if (nums.size() % 2 == 1) return nums[mid];
            return (nums[mid - 1] + nums[mid]) / 2;
        }
    },

    // 众数
    { "mode", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"mode", "Need 1 argument at least.", 0};
            std::unordered_map<double, int> counts;
            for (auto &a : args) ++counts[num(a, "mode")];

            // 出现次数最多的数；并列时取较小的那个，保证结果确定
            double best = 0;
            int bestCount = 0;
            bool first = true;
            for (const auto &[value, count] : counts) {
                if (first || count > bestCount || (count == bestCount && value < best)) {
                    best = value;
                    bestCount = count;
                    first = false;
                }
            }
            return best;
        }
    },

    // 极差
    { "range", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            if (args.empty()) throw NativeError{"range", "Need 1 argument at least.", 0};
            double lo = num(args[0], "range");
            double hi = lo;
            for (unsigned i = 1; i < args.size(); ++i) {
                double x = num(args[i], "range");
                if (x < lo) lo = x;
                if (x > hi) hi = x;
            }
            return hi - lo;
        }
    },

    // 组合数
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

    // 排列数
    { "perm", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int n = static_cast<int>(num(args[0], "perm"));
            int k = static_cast<int>(num(args[1], "perm"));
            if (k < 0 || k > n) return 0.0;
            double result = 1;
            for (int i = 0; i < k; ++i) {
                result *= n - i;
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

    { "powMod", 3, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int base = static_cast<int>(num(args[0], "powMod"));
            int exp = static_cast<int>(num(args[1], "powMod"));
            int mod = static_cast<int>(num(args[2], "powMod"));
            if (mod <= 0) throw NativeError{"powMod", "Modulus must be positive.", 0};
            if (exp < 0) throw NativeError{"powMod", "Exponent must be non-negative.", 0};

            // 中间乘法用 long long，避免两个 mod 以内的数相乘溢出 int
            long long result = 1 % mod;
            long long b = base % mod;
            if (b < 0) b += mod;
            while (exp > 0) {
                if (exp % 2 == 1) result = result * b % mod;
                b = b * b % mod;
                exp /= 2;
            }
            return static_cast<double>(result);
        }
    },


    { "isPerfect", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int n = static_cast<int>(num(args[0], "isPerfect"));
            if (n <= 1) return false;

            // 真因子从 1 开始累加，成对的另一个因子一起加上
            int total = 1;
            for (int i = 2; i * i <= n; ++i) {
                if (n % i != 0) continue;
                total += i;
                int other = n / i;
                if (other != i) total += other;
            }
            return total == n;
        }
    },

    { "collatzSteps", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            long long n = static_cast<long long>(num(args[0], "collatzSteps"));
            if (n <= 0) throw NativeError{"collatzSteps", "Need positive integer.", 0};
            int steps = 0;
            while (n != 1) {
                if (n % 2 == 0) n /= 2;
                else n = n * 3 + 1;
                ++steps;
            }
            return static_cast<double>(steps);
        }
    },
};

} // namespace

void register_math(Environment &e)
{
    register_defs(e, defs);
}
