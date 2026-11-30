#ifndef RESOLVER_H
#define RESOLVER_H

#include "Expr.h"
#include "Interpreter.h"
#include "Stmt.h"
#include <memory>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Resolver : public ExprVisitor, public StmtVisitor {
private:
    Interpreter &interpreter;
    std::vector<std::unordered_set<std::string_view>> scopes;
    std::unordered_map<const Expr *, int> pending;

    enum class FuncType {
        NONE, FUNCTION, INITIALIZER, METHOD
    } current_func;

    enum class ClassType {
        NONE, CLASS, SUBCLASS
    } current_class;

    bool in_loop;
    bool failed;

    void report(const Token &token, std::string_view msg);

    void begin_scope();
    void end_scope();
    void declare(const Token &name);

    void resolve(const Expr &expr);
    void resolve(const std::unique_ptr<Expr> &expr);
    void resolve(const std::unique_ptr<Stmt> &stmt);
    void resolve_statements(const std::vector<std::unique_ptr<Stmt>> &stmts);

    // 从 Assign/Variable 的 visit() 调用
    // 因此有 name.type == IDENTIFIER
    // 调用 Interpreter::resolve 将 expr 与嵌套深度绑定
    void resolve_local(const Expr &expr, const Token &name);

    void resolve_function(const FuncDeclStmt &func, FuncType type);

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
    virtual void visit(const PrintStmt &o) override;
public:
    Resolver(Interpreter &interp);
    
    void resolve_program(const std::vector<std::unique_ptr<Stmt>> &stmts);
};

#endif // RESOLVER_H
