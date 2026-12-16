#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <algorithm>

namespace {

constexpr bool is_ascii_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' ||
           c == '\r' || c == '\f' || c == '\v';
}

const NativeDef defs[] = {
    { "repeat", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "repeat");
            int n = static_cast<int>(num(args[1], "repeat"));
            std::string out;
            for (int i = 0; i < n; ++i) out += s;
            return out;
        }
    },

    { "upper", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "upper");
            for (char &c : s) {
                if (c >= 'a' && c <= 'z') c += 'A' - 'a';
            }
            return s;
        }
    },

    { "lower", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "lower");
            for (char &c : s)
                if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            return s;
        }
    },

    { "reverse", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "reverse");
            std::reverse(s.begin(), s.end());
            return s;
        }
    },

    { "len", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "len");
            return static_cast<double>(s.size());
        }
    },

    { "contains", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "contains");
            std::string sub = str(args[1], "contains");
            return s.find(sub) != std::string::npos;
        }
    },

    { "trim", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "trim");
            size_t begin = 0;
            while (begin < s.size() && is_ascii_space(s[begin])) ++begin;
            size_t end = s.size();
            while (end > begin && is_ascii_space(s[end - 1])) --end;
            return s.substr(begin, end - begin);
        }
    },

    { "replace", 3, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s   = str(args[0], "replace");
            std::string old = str(args[1], "replace");
            std::string nw  = str(args[2], "replace");
            if (old.empty()) return s;
            size_t pos = 0;
            while ((pos = s.find(old, pos)) != std::string::npos) {
                s.replace(pos, old.size(), nw);
                pos += nw.size();
            }
            return s;
        }
    },

    { "countChar", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s = str(args[0], "countChar");
            std::string c = str(args[1], "countChar");
            if (c.size() != 1) throw NativeError{"countChar", "Need one char.", 0};
            int total = 0;
            for (char ch : s)
                if (ch == c[0]) ++total;
            return static_cast<double>(total);
        }
    },

    { "startsWith", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s   = str(args[0], "startsWith");
            std::string pre = str(args[1], "startsWith");
            return s.rfind(pre, 0) == 0;
        }
    },

    { "endsWith", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            std::string s   = str(args[0], "endsWith");
            std::string suf = str(args[1], "endsWith");
            if (suf.size() > s.size()) return false;
            return s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
        }
    },
};

} // namespace

void register_string(Environment &e)
{
    register_defs(e, defs);
}
