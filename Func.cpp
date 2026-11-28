#include "Func.h"
#include "Environment.h"
#include "Interpreter.h"
#include "Instance.h"
#include <cassert>
#include <memory>
#include <variant>

Func::Func(const FuncDeclStmt *decl_, std::shared_ptr<Environment> closure_)
    : decl(decl_), closure(closure_) {}

std::shared_ptr<Func> Func::bind(std::shared_ptr<Instance> object)
{
    // 以原闭包为外层创建新环境，绑定指向 object 的 this
    auto env = std::make_shared<Environment>(closure);
    env->define("this", std::move(object));
    // 将新环境作为方法的闭包
    return std::make_shared<Func>(decl, std::move(env));
}

unsigned Func::arity()
{
    return decl->params.size();
}

Value Func::call(Interpreter &interp, const std::vector<Value> &args)
{
    assert(args.size() <= decl->params.size());

    // 环境准备
    auto call_env = std::make_shared<Environment>(closure);
    for (unsigned i = 0; i < args.size(); ++i)
        call_env->define(decl->params[i].lexeme, args[i]);
    for (unsigned i = args.size(); i < arity(); ++i)
        call_env->define(decl->params[i].lexeme, std::monostate{});

    try {
        interp.execute_block(decl->body, call_env);
    } catch (const Return &ret) {
        return ret.value;
    }

    return std::monostate{};
}

std::string Func::str() const
{
    return "<fun " + decl->name.lexeme + ">";
}

