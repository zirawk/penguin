#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <chrono>
#include <ctime>
#include <string>
#include <cmath>

namespace {

// 公历闰年规则：4 年一闰，100 年不闰，400 年再闰
bool is_leap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

int days_of_month(int y, int m)
{
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && is_leap(y)) return 29;
    return days[m - 1];
}

// 时间戳可能带小数，向下取整后再转换
// localtime 按本机时区换算，返回静态缓冲区，这里立刻拷贝到 out
bool to_local(double ts, std::tm &out)
{
    std::time_t t = static_cast<std::time_t>(std::floor(ts));
    std::tm *p = std::localtime(&t);
    if (!p) return false;
    out = *p;
    return true;
}

// 月和日、时、分、秒始终补齐两位
std::string pad2(int n)
{
    if (n < 10) return "0" + std::to_string(n);
    return std::to_string(n);
}

const NativeDef defs[] = {
    { "clock", 0, [](Interpreter &, std::vector<Value> &) -> Value
        {
            using namespace std::chrono;
            return duration<double>(steady_clock::now().time_since_epoch()).count();
        }
    },

    { "timestamp", 0, [](Interpreter &, std::vector<Value> &) -> Value
        {
            // system_clock 从 1970-01-01 起算，可从机器时钟读出
            using namespace std::chrono;
            return duration<double>(system_clock::now().time_since_epoch()).count();
        }
    },

    { "date", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double ts = num(args[0], "date");
            std::tm t;
            if (!to_local(ts, t)) throw NativeError{"date", "Invalid timestamp.", 0};
            return std::to_string(t.tm_year + 1900) + "-"
                   + pad2(t.tm_mon + 1) + "-" + pad2(t.tm_mday);
        }
    },

    { "timeStr", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double ts = num(args[0], "timeStr");
            std::tm t;
            if (!to_local(ts, t)) throw NativeError{"timeStr", "Invalid timestamp.", 0};
            return pad2(t.tm_hour) + ":" + pad2(t.tm_min) + ":" + pad2(t.tm_sec);
        }
    },

    { "dateTime", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double ts = num(args[0], "dateTime");
            std::tm t;
            if (!to_local(ts, t)) throw NativeError{"dateTime", "Invalid timestamp.", 0};
            return std::to_string(t.tm_year + 1900) + "-"
                   + pad2(t.tm_mon + 1) + "-" + pad2(t.tm_mday) + " "
                   + pad2(t.tm_hour) + ":" + pad2(t.tm_min) + ":" + pad2(t.tm_sec);
        }
    },

    { "weekday", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            static const char *names[7] = {
                "Sunday", "Monday", "Tuesday", "Wednesday",
                "Thursday", "Friday", "Saturday"
            };
            double ts = num(args[0], "weekday");
            std::tm t;
            if (!to_local(ts, t)) throw NativeError{"weekday", "Invalid timestamp.", 0};
            return std::string(names[t.tm_wday]);
        }
    },

    { "isLeapYear", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int y = static_cast<int>(num(args[0], "isLeapYear"));
            return is_leap(y);
        }
    },

    { "daysInMonth", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            int y = static_cast<int>(num(args[0], "daysInMonth"));
            int m = static_cast<int>(num(args[1], "daysInMonth"));
            if (m < 1 || m > 12) throw NativeError{"daysInMonth", "Month must be 1 to 12.", 0};
            return static_cast<double>(days_of_month(y, m));
        }
    },

    { "diffDays", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            double a = num(args[0], "diffDays");
            double b = num(args[1], "diffDays");
            // 一天按 86400 秒算，结果向下取整到整天
            return std::floor((b - a) / 86400.0);
        }
    },
};

}; // namespace

void register_time(Environment &e)
{
    register_defs(e, defs);
}
