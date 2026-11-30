#ifndef NATIVE_H
#define NATIVE_H

#include "../value.h"
#include "../Environment.h"
#include <functional>
#include <span>
#include <vector>

struct NativeError {
    std::string func;
    std::string message;
    int line;
};

class NativeFunc : public Callable {
public:
    using Body = std::function<Value(Interpreter &, std::vector<Value> &)>;

    const std::string name;
    const int arity_;
 
    NativeFunc(std::string name_, int arity__, Body body_);

    virtual int arity() override;
    virtual Value call(Interpreter &interp, std::vector<Value> &args) override;
    virtual std::string str() const override;
private:
    Body body;
};

struct NativeDef {
    const char *name;
    int arity;
    NativeFunc::Body body;
};

void register_io(Environment &e);
void register_math(Environment &e);
void register_time(Environment &e);

void register_defs(Environment &e, std::span<const NativeDef> defs);

// 由 Interpreter 调用
void register_native(Environment &e);

#endif // NATIVE_H
