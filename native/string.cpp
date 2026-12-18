/*
 * string.cpp：字符串的内置函数。
 *   to_str(x)                         把任何值转成字符串，写法和 print 一致
 *   str_len(s)                        字符个数
 *   str_slice(s, [start], [end])    取出一段（含头不含尾）
 *   str_char_at(s, i)                 第 i 个字符
 *   str_find(s, sub, [from])        从 from 开始找，第一次出现的位置
 *   str_rfind(s, sub)                 最后一次出现的位置
 *   str_contains(s, sub)              是否包含
 *   str_count(s, sub)                 出现几次
 *   str_replace(s, old, new)          全部替换
 *   str_starts_with(s, prefix)        是否以 prefix 开头
 *   str_ends_with(s, suffix)          是否以 suffix 结尾
 *   str_remove_prefix(s, prefix)      以 prefix 开头就去掉它
 *   str_remove_suffix(s, suffix)      以 suffix 结尾就去掉它
 *   str_trim(s, [chars])            去掉两头的空白（或 chars 里列出的字符）
 *   str_trim_left(s, [chars])       只去左边
 *   str_trim_right(s, [chars])      只去右边
 *   str_pad_left(s, width, [pad])   左边补 pad，补到 width 个字符
 *   str_pad_right(s, width, [pad])  右边补
 *   str_pad_center(s, width, [pad]) 两边平分着补
 *
 * 共同的约定：
 *   字符串按 UTF-8 处理，汉字、字母、数字都算 1 个字符。
 *   位置从 0 开始数，负数从末尾往前数（-1 是最后一个字符），超出范围时截断到两端。
 *   方括号里的实参可以省略，也可以写成 nil。
 *   这些函数都不修改原来的字符串，结果作为返回值交回来。
 *   实参不对时抛出 NativeError。
 */
#include "native.h"
#include "../value.h"
#include "../Environment.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <variant>
#include <vector>

namespace {

// 按 UTF-8 的规定，由第一个字节判断这个字符占几个字节：
// 汉字一般占 3 个，英文字母、数字、标点占 1 个
std::size_t char_length(unsigned char c)
{
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

// 求出每个字符的起点：offs[k] 是第 k 个字符第一个字节的下标，
// 末尾多一项 offs[n] 等于字节总数，n 是字符个数
std::vector<std::size_t> char_offsets(const std::string &s)
{
    std::vector<std::size_t> offs;
    std::size_t i = 0;
    while (i < s.size()) {
        offs.push_back(i);
        i += std::min(char_length(static_cast<unsigned char>(s[i])), s.size() - i);
    }
    offs.push_back(s.size());
    return offs;
}

// at 是某个字符的起点（按字节算的下标），求出它是第几个字符
std::size_t char_index(const std::vector<std::size_t> &offs, std::size_t at)
{
    return static_cast<std::size_t>(std::upper_bound(offs.begin(), offs.end(), at) - offs.begin()) - 1;
}

// arg 必须是字符串
const std::string &get_string(const Value &arg, const char *func, const char *what)
{
    if (auto s = std::get_if<std::string>(&arg)) return *s;
    throw NativeError{func, std::string("Expect a string as ") + what + ".", 0};
}

// arg 必须是整数（不带小数部分的数字）
long long get_int(const Value &arg, const char *func, const char *what)
{
    if (auto d = std::get_if<double>(&arg)) {
        if (*d == std::floor(*d) && std::fabs(*d) <= 9007199254740992.0) return static_cast<long long>(*d);
    }
    throw NativeError{func, std::string("Expect an integer as ") + what + ".", 0};
}

// 第 i 个实参没有给出或者是 nil 时返回空指针，表示“用默认值”
const Value *opt_arg(const std::vector<Value> &args, std::size_t i)
{
    if (i >= args.size() || std::holds_alternative<std::monostate>(args[i])) return nullptr;
    return &args[i];
}

// 把脚本给出的位置换算成 0 到 n 之间的值：负数从末尾往前数，超出两头时截断。
// arg 为空指针时取 fallback
std::size_t clamp_index(const Value *arg, std::size_t n, std::size_t fallback,
                        const char *func, const char *what)
{
    if (!arg) return fallback;
    long long pos = get_int(*arg, func, what);
    if (pos < 0) pos += static_cast<long long>(n);
    if (pos <= 0) return 0;
    return pos >= static_cast<long long>(n) ? n : static_cast<std::size_t>(pos);
}

// 实参个数必须在 min 到 max 之间。required 说明必须有的那几个实参，all 说明全部实参
void check_argc(const std::vector<Value> &args, std::size_t min, std::size_t max, const char *func,
                const char *required, const char *all)
{
    if (args.size() < min) {
        throw NativeError{func, "Expect at least " + std::to_string(min)
                + (min == 1 ? " argument: " : " arguments: ") + required + ".", 0};
    }
    if (args.size() > max) {
        throw NativeError{func, "Expect no more than " + std::to_string(max)
                + " arguments: " + all + ".", 0};
    }
}

// 一个字符 c 要不要被 trim 去掉：has_set 为假时去掉空白字符，
// 为真时去掉 chars 里列出的字符
bool is_trimmed(const std::string &c, const std::vector<std::string> &chars, bool has_set)
{
    if (!has_set) return c.size() == 1 && std::isspace(static_cast<unsigned char>(c[0])) != 0;
    return std::find(chars.begin(), chars.end(), c) != chars.end();
}

// str_trim、str_trim_left、str_trim_right 共用的实现，left、right 为真时分别处理那一边
Value trim(const std::vector<Value> &args, const char *func, bool left, bool right)
{
    check_argc(args, 1, 2, func, "string", "string, characters");
    const std::string &s = get_string(args[0], func, "string");
    const Value *set = opt_arg(args, 1);
    std::vector<std::string> chars;
    if (set) {
        const std::string &list = get_string(*set, func, "characters");
        auto offs = char_offsets(list);
        for (std::size_t k = 0; k + 1 < offs.size(); ++k)
            chars.push_back(list.substr(offs[k], offs[k + 1] - offs[k]));
    }

    auto offs = char_offsets(s);
    std::size_t begin = 0, end = offs.size() - 1;
    bool has_set = set != nullptr;
    while (left && begin < end
           && is_trimmed(s.substr(offs[begin], offs[begin + 1] - offs[begin]), chars, has_set))
        ++begin;
    while (right && end > begin
           && is_trimmed(s.substr(offs[end - 1], offs[end] - offs[end - 1]), chars, has_set))
        --end;
    return s.substr(offs[begin], offs[end] - offs[begin]);
}

// 用 pad 里的字符循环着填出 count 个字符，poffs 是 pad 的字符起点表
std::string fill_text(const std::string &pad, const std::vector<std::size_t> &poffs, std::size_t count)
{
    std::string out;
    std::size_t k = poffs.size() - 1;
    for (std::size_t i = 0; i < count; ++i) {
        std::size_t c = i % k;
        out.append(pad, poffs[c], poffs[c + 1] - poffs[c]);
    }
    return out;
}

// 三个补位函数共用的实现：补到 width 个字符。
// side 为 -1 补在左边，1 补在右边，0 左右平分（平分不了时右边多一个）
Value pad(const std::vector<Value> &args, const char *func, int side)
{
    check_argc(args, 2, 3, func, "string, width", "string, width, padding");
    const std::string &s = get_string(args[0], func, "string");
    long long width = get_int(args[1], func, "width");
    if (width < 0 || width > 1000000) throw NativeError{func, "Expect width from 0 to 1000000.", 0};
    const Value *p = opt_arg(args, 2);
    std::string pad_text = p ? get_string(*p, func, "padding") : std::string(" ");
    if (pad_text.empty()) throw NativeError{func, "Expect a non-empty string as padding.", 0};

    std::size_t len = char_offsets(s).size() - 1;
    if (len >= static_cast<std::size_t>(width)) return s;
    std::size_t need = static_cast<std::size_t>(width) - len;
    auto poffs = char_offsets(pad_text);
    std::size_t left = side == 1 ? 0 : side == -1 ? need : need / 2;
    return fill_text(pad_text, poffs, left) + s + fill_text(pad_text, poffs, need - left);
}

const NativeDef defs[] = {
    // to_str(x)：把任何值转成字符串
    { "to_str", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        { return stringify(args[0]); } },

    // str_len(s)：字符个数
    { "str_len", 1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            auto offs = char_offsets(get_string(args[0], "str_len", "string"));
            return static_cast<double>(offs.size() - 1);
        }
    },

    // str_slice(string, start, end)：取出第 start 个到第 end 个字符之前的一段（含头不含尾）。
    // start 省略时从头开始，end 省略时到末尾为止
    { "str_slice", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            check_argc(args, 1, 3, "str_slice", "string", "string, start, end");
            const std::string &s = get_string(args[0], "str_slice", "string");
            auto offs = char_offsets(s);
            std::size_t n = offs.size() - 1;
            std::size_t begin = clamp_index(opt_arg(args, 1), n, 0, "str_slice", "start");
            std::size_t end = clamp_index(opt_arg(args, 2), n, n, "str_slice", "end");
            if (begin >= end) return std::string{};
            return s.substr(offs[begin], offs[end] - offs[begin]);
        }
    },

    // str_char_at(string, index)：第 index 个字符
    { "str_char_at", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const std::string &s = get_string(args[0], "str_char_at", "string");
            auto offs = char_offsets(s);
            std::size_t n = offs.size() - 1;
            long long i = get_int(args[1], "str_char_at", "index");
            if (i < 0) i += static_cast<long long>(n);
            if (i < 0 || i >= static_cast<long long>(n)) {
                throw NativeError{"str_char_at", "Index " + stringify(args[1])
                        + " is out of range: the string has " + std::to_string(n) + " characters.", 0};
            }
            std::size_t k = static_cast<std::size_t>(i);
            return s.substr(offs[k], offs[k + 1] - offs[k]);
        }
    },

    // str_find(string, substring, from)：从第 from 个字符开始找（省略时从头开始），
    // 返回 substring 第一次出现的位置，找不到返回 -1
    { "str_find", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            check_argc(args, 2, 3, "str_find", "string, substring", "string, substring, from");
            const std::string &s = get_string(args[0], "str_find", "string");
            const std::string &sub = get_string(args[1], "str_find", "substring");
            auto offs = char_offsets(s);
            std::size_t from = clamp_index(opt_arg(args, 2), offs.size() - 1, 0, "str_find", "from");
            std::size_t at = s.find(sub, offs[from]);
            if (at == std::string::npos) return -1.0;
            return static_cast<double>(char_index(offs, at));
        }
    },

    // str_rfind(string, substring)：最后一次出现的位置，找不到返回 -1
    { "str_rfind", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const std::string &s = get_string(args[0], "str_rfind", "string");
            std::size_t at = s.rfind(get_string(args[1], "str_rfind", "substring"));
            if (at == std::string::npos) return -1.0;
            return static_cast<double>(char_index(char_offsets(s), at));
        }
    },

    // str_contains(string, substring)：是否包含
    { "str_contains", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            return get_string(args[0], "str_contains", "string")
                    .find(get_string(args[1], "str_contains", "substring")) != std::string::npos;
        }
    },

    // str_count(string, substring)：出现几次。重叠的部分不重复计算，"aaaa" 里的 "aa" 算 2 次
    { "str_count", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const std::string &s = get_string(args[0], "str_count", "string");
            const std::string &sub = get_string(args[1], "str_count", "substring");
            if (sub.empty()) throw NativeError{"str_count", "Expect a non-empty string as substring.", 0};
            std::size_t count = 0;
            std::size_t at = s.find(sub);
            while (at != std::string::npos) {
                ++count;
                at = s.find(sub, at + sub.size());
            }
            return static_cast<double>(count);
        }
    },

    // str_replace(string, old, new)：把所有的 old 换成 new，new 可以是空串（相当于删除）
    { "str_replace", 3, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const std::string &s = get_string(args[0], "str_replace", "string");
            const std::string &old_text = get_string(args[1], "str_replace", "text to replace");
            const std::string &new_text = get_string(args[2], "str_replace", "replacement");
            if (old_text.empty())
                throw NativeError{"str_replace", "Expect a non-empty string as text to replace.", 0};
            std::string out;
            std::size_t last = 0;
            std::size_t at = s.find(old_text);
            while (at != std::string::npos) {
                out.append(s, last, at - last);
                out.append(new_text);
                last = at + old_text.size();
                at = s.find(old_text, last);
            }
            out.append(s, last, std::string::npos);
            return out;
        }
    },

    // str_starts_with(string, prefix) / str_ends_with(string, suffix)：是否以它开头 / 结尾
    { "str_starts_with", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            return get_string(args[0], "str_starts_with", "string")
                    .starts_with(get_string(args[1], "str_starts_with", "prefix"));
        }
    },
    { "str_ends_with", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            return get_string(args[0], "str_ends_with", "string")
                    .ends_with(get_string(args[1], "str_ends_with", "suffix"));
        }
    },

    // str_remove_prefix(string, prefix)：以 prefix 开头就去掉它，否则原样返回
    { "str_remove_prefix", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const std::string &s = get_string(args[0], "str_remove_prefix", "string");
            const std::string &prefix = get_string(args[1], "str_remove_prefix", "prefix");
            return s.starts_with(prefix) ? s.substr(prefix.size()) : s;
        }
    },

    // str_remove_suffix(string, suffix)：以 suffix 结尾就去掉它，否则原样返回
    { "str_remove_suffix", 2, [](Interpreter &, std::vector<Value> &args) -> Value
        {
            const std::string &s = get_string(args[0], "str_remove_suffix", "string");
            const std::string &suffix = get_string(args[1], "str_remove_suffix", "suffix");
            return s.ends_with(suffix) ? s.substr(0, s.size() - suffix.size()) : s;
        }
    },

    // str_trim(string, characters)：去掉两头的空白字符（空格、制表符、换行、回车）。
    // 给了 characters 时，改成去掉其中列出的字符。
    // str_trim_left、str_trim_right 只处理一头
    { "str_trim", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        { return trim(args, "str_trim", true, true); } },
    { "str_trim_left", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        { return trim(args, "str_trim_left", true, false); } },
    { "str_trim_right", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        { return trim(args, "str_trim_right", false, true); } },

    // str_pad_left(string, width, padding)：在左边补 padding，补到一共 width 个字符。
    // padding 省略时用一个空格；原字符串已经够长时原样返回。
    // str_pad_right 补在右边；str_pad_center 两边平分
    { "str_pad_left", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        { return pad(args, "str_pad_left", -1); } },
    { "str_pad_right", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        { return pad(args, "str_pad_right", 1); } },
    { "str_pad_center", -1, [](Interpreter &, std::vector<Value> &args) -> Value
        { return pad(args, "str_pad_center", 0); } },
};

} // namespace

void register_string(Environment &e)
{
    register_defs(e, defs);
}
