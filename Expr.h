#ifndef EXPR_H
#define EXPR_H

#include "Token.h"
#include <memory>
#include <vector>

struct Assign;
struct Set;
struct Logical;
struct Binary;
struct Unary;
struct Call;
struct Get;
struct Grouping;
struct Literal;
struct Variable;
struct This;
struct Super;

class ExprVisitor {
public:
    virtual ~ExprVisitor() = default;
    virtual void visit(const Assign &o) = 0;
    virtual void visit(const Set &o) = 0;
    virtual void visit(const Logical &o) = 0;
    virtual void visit(const Binary &o) = 0;
    virtual void visit(const Unary &o) = 0;
    virtual void visit(const Call &o) = 0;
    virtual void visit(const Get &o) = 0;
    virtual void visit(const Grouping &o) = 0;
    virtual void visit(const Literal &o) = 0;
    virtual void visit(const Variable &o) = 0;
    virtual void visit(const This &o) = 0;
    virtual void visit(const Super &o) = 0;
};

struct Expr {
    virtual ~Expr() = default;
    virtual void accept(ExprVisitor &v) const = 0;
};

struct Assign : Expr {
    Token name;
    std::unique_ptr<Expr> value;

    Assign(Token name_, std::unique_ptr<Expr> value_)
        : name(std::move(name_)), value(std::move(value_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Set : Expr {
    std::unique_ptr<Expr> object;
    Token property;
    std::unique_ptr<Expr> value;

    Set(std::unique_ptr<Expr> object_, Token property_, std::unique_ptr<Expr> value_)
        : object(std::move(object_)), property(property_), value(std::move(value_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Logical : Expr {
    std::unique_ptr<Expr> left;
    Token op;
    std::unique_ptr<Expr> right;

    Logical(std::unique_ptr<Expr> left_, Token op_, std::unique_ptr<Expr> right_)
        : left(std::move(left_)), op(std::move(op_)), right(std::move(right_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Binary : Expr {
    std::unique_ptr<Expr> left;
    Token op;
    std::unique_ptr<Expr> right;

    Binary(std::unique_ptr<Expr> left_, Token op_, std::unique_ptr<Expr> right_)
        : left(std::move(left_)), op(std::move(op_)), right(std::move(right_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Unary : Expr {
    Token op;
    std::unique_ptr<Expr> right;

    Unary(Token op_, std::unique_ptr<Expr> right_)
        : op(std::move(op_)), right(std::move(right_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Call : Expr {
    std::unique_ptr<Expr> callee;
    std::vector<std::unique_ptr<Expr>> args;
    Token rparen;

    Call(std::unique_ptr<Expr> callee_, std::vector<std::unique_ptr<Expr>> args_, Token rparen_)
        : callee(std::move(callee_)), args(std::move(args_)), rparen(std::move(rparen_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Get : Expr {
    std::unique_ptr<Expr> object;
    Token property;

    Get(std::unique_ptr<Expr> object_, Token property_)
        : object(std::move(object_)), property(std::move(property_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Grouping : Expr {
    std::unique_ptr<Expr> expr;

    Grouping(std::unique_ptr<Expr> expr_) : expr(std::move(expr_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Literal : Expr {
    Value lit;

    Literal(Value lit_) : lit(std::move(lit_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Variable : Expr {
    Token name;

    Variable(Token name_) : name(std::move(name_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct This : Expr {
    Token keyword;

    This(Token keyword_) : keyword(std::move(keyword_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

struct Super : Expr {
    Token keyword;
    Token method;

    Super(Token keyword_, Token method_)
        : keyword(std::move(keyword_)), method(std::move(method_)) {}

    virtual void accept(ExprVisitor &v) const override
    { v.visit(*this); }
};

#endif // EXPR_H
