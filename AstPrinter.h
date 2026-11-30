#ifndef AST_PRINTER_H
#define AST_PRINTER_H

#include "Expr.h"
#include <string>

class AstPrinter : public ExprVisitor {
private:
    std::string result;

    std::string evaluate(const Expr &expr);

    virtual void visit(const Assign &o) override;
    virtual void visit(const Set &o) override;
    virtual void visit(const Logical &o) override;
    virtual void visit(const Binary &o) override;
    virtual void visit(const Unary &o) override;
    virtual void visit(const Call &o) override;
    virtual void visit(const Get &o) override;
    virtual void visit(const Grouping &o) override;
    virtual void visit(const Literal &o) override;
    virtual void visit(const Variable &o) override;
    virtual void visit(const This &o) override;
    virtual void visit(const Super &o) override;
public:
    std::string print(const Expr &expr);
};

#endif // AST_PRINTER_H
