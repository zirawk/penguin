#include "Stmt.h"
#include "error.h"
#include "Resolver.h"
#include "Interpreter.h"
#include <memory>
#include <string_view>

Resolver::Resolver(Interpreter &interp)
    : interpreter(interp), current_func(FuncType::NONE), current_class(ClassType::NONE),
      in_loop(false), failed(false) {}

void Resolver::report(const Token &token, std::string_view msg)
{
    error(token, msg);
    failed = true;
}

void Resolver::begin_scope()
{
    scopes.emplace_back();
}

void Resolver::end_scope()
{
    scopes.pop_back();
}

void Resolver::declare(const Token &name)
{
    auto &scope = scopes.back();
    auto it = scope.find(name.lexeme);
    if (it == scope.end()) {
        scope.insert(name.lexeme);
    } else {
        report(name, "Redeclaration.");
    }
}

void Resolver::resolve(const Expr &expr)
{
    expr.accept(*this);
}

void Resolver::resolve(const std::unique_ptr<Expr> &expr)
{
    expr->accept(*this);
}

void Resolver::resolve(const std::unique_ptr<Stmt> &stmt)
{
    stmt->accept(*this);
}

void Resolver::resolve_statements(const std::vector<std::unique_ptr<Stmt>> &stmts)
{
    // 解析前，扫描所有函数声明并登记
    for (const auto &stmt : stmts) {
        // dynamic_cast 不加 const 是安全的，因 stmt.get() 返回非 const 指针
        if (auto f = dynamic_cast<FuncDeclStmt *>(stmt.get()))
            declare(f->name);
    }

    for (const auto &stmt : stmts) resolve(stmt);
}

// 将 expr 距离最内层的距离保存到 pending
void Resolver::resolve_local(const Expr &expr, const Token &name)
{
    // 若已发生错误，跳过静态绑定
    if (failed) return;

    for (int i = scopes.size() - 1; i >= 0; --i) {
        if (scopes[i].contains(name.lexeme)) {
            // interpreter.resolve(expr, scopes.size() - 1 - i);
            pending[&expr] = scopes.size() - i - 1;
            return;
        }
    }
}

void Resolver::resolve_function(const FuncDeclStmt &func, FuncType type)
{
    FuncType outer_func = current_func;
    current_func = type;
    // break/continue 不可跨函数抛出
    bool outer_loop = in_loop;
    in_loop = false;

    begin_scope();
    for (const Token &param : func.params) declare(param);
    resolve_statements(func.body);
    end_scope();

    in_loop = outer_loop;
    current_func = outer_func;
}

void Resolver::visit(const Assign &o)
{
    resolve(o.value);
    resolve_local(o, o.name);
}

void Resolver::visit(const Set &o)
{
    // TODO 这里的顺序是否重要？
    resolve(o.value);
    resolve(o.object);
}

void Resolver::visit(const Logical &o)
{
    resolve(o.left);
    resolve(o.right);
}

void Resolver::visit(const Binary &o)
{
    resolve(o.left);
    resolve(o.right);
}

void Resolver::visit(const Unary &o)
{
    resolve(o.right);
}

void Resolver::visit(const Call &o)
{
    resolve(o.callee);
    for (const auto &arg : o.args) resolve(arg);
}

// 查找 property 的行为是动态的，无法静态绑定
void Resolver::visit(const Get &o)
{
    resolve(o.object);
}

void Resolver::visit(const Grouping &o)
{
    resolve(o.expr);
}

void Resolver::visit(const Literal &) {}

void Resolver::visit(const Variable &o)
{
    resolve_local(o, o.name);
}

void Resolver::visit(const This &o)
{
    if (current_class == ClassType::NONE) {
        report(o.keyword, "'this' can only be used in classes.");
        return;
    }
    resolve_local(o, o.keyword);
}

void Resolver::visit(const Super &o)
{
    if (current_class != ClassType::SUBCLASS) {
        report(o.keyword, "'super' can only be used in subclasses.");
        return;
    }
    // super 是静态绑定的，但 super.method 不是
    // 解释时先拿到 super 所指的类，再处理 method
    resolve_local(o, o.keyword);
}

void Resolver::visit(const ExprStmt &o)
{
    resolve(o.expr);
}

void Resolver::visit(const VarDeclStmt &o)
{
    if (o.initializer) resolve(o.initializer);
    declare(o.name);
}

void Resolver::visit(const FuncDeclStmt &o)
{
    // 函数已在进入作用域时登记，无需重复声明
    // declare(o.name);
    resolve_function(o, FuncType::FUNCTION);
}

void Resolver::visit(const ClassDeclStmt &o)
{
    declare(o.name);

    ClassType prev = current_class;
    current_class = ClassType::CLASS;

    if (o.superclass) {
        current_class = ClassType::SUBCLASS;

        if (o.superclass->name.lexeme == o.name.lexeme) {
            report(o.superclass->name, "A class can't inherit from itself.");
        }

        resolve(*o.superclass);

        begin_scope();
        scopes.back().insert("super");
    }

    begin_scope();
    scopes.back().insert("this");
    for (const auto &method : o.methods) {
        FuncType type = FuncType::METHOD;
        if (method->name.lexeme == "init") type = FuncType::INITIALIZER;
        resolve_function(*method, type);
    }
    end_scope();

    if (o.superclass) end_scope();

    current_class = prev;
}

void Resolver::visit(const BlockStmt &o)
{
    begin_scope();
    resolve_statements(o.stmts);
    end_scope();
}

void Resolver::visit(const IfStmt &o)
{
    resolve(o.condition);
    resolve(o.then_stmt);
    if (o.else_stmt) resolve(o.else_stmt);
}

void Resolver::visit(const WhileStmt &o)
{
    bool prev = in_loop;
    in_loop = true;

    resolve(o.condition);
    resolve(o.body);

    in_loop = prev;
}

void Resolver::visit(const ForStmt &o)
{
    bool prev = in_loop;
    in_loop = true;

    begin_scope();
    if (o.initializer) resolve(o.initializer);
    resolve(o.condition);
    if (o.increment) resolve(o.increment);
    resolve(o.body);
    end_scope();

    in_loop = prev;
}

void Resolver::visit(const BreakStmt &o)
{
    if (!in_loop) report(o.keyword, "'break' not in loop.");
}

void Resolver::visit(const ContinueStmt &o)
{
    if (!in_loop) report(o.keyword, "'continue' not in loop.");
}

void Resolver::visit(const ReturnStmt &o)
{
    if (current_func == FuncType::NONE) {
        report(o.keyword, "'return' not in function.");
    }
    
    if (o.value) {
        // init 里可以写 return，但不能返回值
        if (current_func == FuncType::INITIALIZER) {
            report(o.keyword, "Can't return a value from an initializer.");
        }
        resolve(o.value);
    }
}

void Resolver::visit(const PrintStmt &o)
{
    resolve(o.expr);
}

void Resolver::resolve_program(const std::vector<std::unique_ptr<Stmt>> &stmts)
{
    begin_scope();
    resolve_statements(stmts);
    end_scope();

    if (!failed) interpreter.commit_locals(std::move(pending));
}
