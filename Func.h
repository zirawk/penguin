#ifndef FUNC_H
#define FUNC_H

#include "Environment.h"
#include "value.h"
#include "Stmt.h"
#include <memory>

class Interpreter;

class Func : public Callable {
private:
    const FuncDeclStmt *decl;
    std::shared_ptr<Environment> closure;
public:
    Func(const FuncDeclStmt *decl_, std::shared_ptr<Environment> closure_);

    std::shared_ptr<Func> bind(std::shared_ptr<Instance> object);

    virtual int arity() override;
    virtual Value call(Interpreter &interp, std::vector<Value> &args) override;
    virtual std::string str() const override;
};

#endif // FUNC_H
