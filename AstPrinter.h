#ifndef AST_PRINTER_H
#define AST_PRINTER_H

#include "Expr.h"
#include "Stmt.h"
#include <memory>
#include <string>
#include <vector>

class AstPrinter : public ExprVisitor, public StmtVisitor {
private:
    std::string result;

    std::string evaluate(const Expr &expr);
    std::string evaluate(const Stmt &stmt);

    // ExprVisitor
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

    // StmtVisitor
    virtual void visit(const ExprStmt &o) override;
    virtual void visit(const VarDeclStmt &o) override;
    virtual void visit(const FuncDeclStmt &o) override;
    virtual void visit(const ClassDeclStmt &o) override;
    virtual void visit(const BlockStmt &o) override;
    virtual void visit(const IfStmt &o) override;
    virtual void visit(const WhileStmt &o) override;
    virtual void visit(const ForStmt &o) override;
    virtual void visit(const BreakStmt &o) override;
    virtual void visit(const ContinueStmt &o) override;
    virtual void visit(const ReturnStmt &o) override;
public:
    std::string print(const Expr &expr);
    std::string print(const Stmt &stmt);
    std::string print_program(const std::vector<std::unique_ptr<Stmt>> &stmts);
};

#endif // AST_PRINTER_H
