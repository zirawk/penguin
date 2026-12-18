#include "AstPrinter.h"
#include "value.h"

namespace {

// 字符串类型加引号，并反向转义
std::string literal_text(const Value &v)
{
    if (auto s = std::get_if<std::string>(&v)) {
        std::string out = "\"";
        for (char c : *s) {
            switch (c) {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;      break;
            }
        }
        out += '"';
        return out;
    }
    return stringify(v);
}

} // namespace

std::string AstPrinter::evaluate(const Expr &expr)
{
    expr.accept(*this);
    return std::move(result);
}

std::string AstPrinter::evaluate(const Stmt &stmt)
{
    stmt.accept(*this);
    return std::move(result);
}

void AstPrinter::visit(const Assign &o)
{
    result = "(= " + o.name.lexeme + ' ' + evaluate(*o.value) + ')';
}

void AstPrinter::visit(const Set &o)
{
    result = "(set " + evaluate(*o.object) + ' ' + o.property.lexeme + ' ' + evaluate(*o.value) + ')';
}

void AstPrinter::visit(const Logical &o)
{
    result = '(' + o.op.lexeme + ' ' + evaluate(*o.left) + ' ' + evaluate(*o.right) + ')';
}

void AstPrinter::visit(const Binary &o)
{
    result = '(' + o.op.lexeme + ' ' + evaluate(*o.left) + ' ' + evaluate(*o.right) + ')';
}

void AstPrinter::visit(const Unary &o)
{
    result = '(' + o.op.lexeme + ' ' + evaluate(*o.right) + ')';
}

void AstPrinter::visit(const Call &o)
{
    std::string args("(args");
    for (const auto &arg : o.args) args += ' ' + evaluate(*arg);
    args += ')';

    result = "(call " + evaluate(*o.callee) + ' ' + args + ')';
}

void AstPrinter::visit(const Get &o)
{
    result = "(get " + evaluate(*o.object) + ' ' + o.property.lexeme + ')';
}

void AstPrinter::visit(const Grouping &o)
{
    result = "(group " + evaluate(*o.expr) + ')';
}

void AstPrinter::visit(const Literal &o)
{
    result = literal_text(o.lit);
}

void AstPrinter::visit(const Variable &o)
{
    result = "(var " + o.name.lexeme + ')';
}

void AstPrinter::visit(const This &)
{
    result = "(this)";
}

void AstPrinter::visit(const Super &o)
{
    result = "(super " + o.method.lexeme + ')';
}

void AstPrinter::visit(const ExprStmt &o)
{
    result = "(expr " + evaluate(*o.expr) + ')';
}

void AstPrinter::visit(const VarDeclStmt &o)
{
    std::string init = o.initializer ? evaluate(*o.initializer) : "nil";
    result = "(var " + o.name.lexeme + ' ' + init + ')';
}

void AstPrinter::visit(const FuncDeclStmt &o)
{
    std::string s = "(fun " + o.name.lexeme + " (params";
    for (unsigned i = 0; i < o.params.size(); ++i) {
        s += ' ' + o.params[i].lexeme;
    }
    s += ')';
    for (const auto &stmt : o.body) s += ' ' + evaluate(*stmt);
    s += ')';
    result = std::move(s);
}

void AstPrinter::visit(const ClassDeclStmt &o)
{
    std::string s = "(class " + o.name.lexeme;
    if (o.superclass) s += " (super " + o.superclass->name.lexeme + ')';
    for (const auto &method : o.methods) s += ' ' + evaluate(*method);
    s += ')';
    result = std::move(s);
}

void AstPrinter::visit(const BlockStmt &o)
{
    std::string s = "(block";
    for (const auto &stmt : o.stmts) s += ' ' + evaluate(*stmt);
    s += ')';
    result = std::move(s);
}

void AstPrinter::visit(const IfStmt &o)
{
    std::string cond = evaluate(*o.condition);
    std::string then = evaluate(*o.then_stmt);
    std::string s = "(if " + cond + ' ' + then;
    if (o.else_stmt) s += ' ' + evaluate(*o.else_stmt);
    s += ')';
    result = std::move(s);
}

void AstPrinter::visit(const WhileStmt &o)
{
    std::string cond = evaluate(*o.condition);
    std::string body = evaluate(*o.body);
    result = "(while " + cond + ' ' + body + ')';
}

void AstPrinter::visit(const ForStmt &o)
{
    std::string s = "(for";
    s += ' ' + (o.initializer ? evaluate(*o.initializer) : std::string("_"));
    s += ' ' + (o.condition ? evaluate(*o.condition) : std::string("_"));
    s += ' ' + (o.increment ? evaluate(*o.increment) : std::string("_"));
    s += ' ' + evaluate(*o.body);
    s += ')';
    result = std::move(s);
}

void AstPrinter::visit(const BreakStmt &)
{
    result = "(break)";
}

void AstPrinter::visit(const ContinueStmt &)
{
    result = "(continue)";
}

void AstPrinter::visit(const ReturnStmt &o)
{
    std::string s = "(return";
    if (o.value) s += ' ' + evaluate(*o.value);
    s += ')';
    result = std::move(s);
}

std::string AstPrinter::print(const Expr &expr)
{
    return evaluate(expr);
}

std::string AstPrinter::print(const Stmt &stmt)
{
    return evaluate(stmt);
}

std::string AstPrinter::print_program(const std::vector<std::unique_ptr<Stmt>> &stmts)
{
    std::string out;
    for (const auto &stmt : stmts) {
        if (!stmt) continue;
        out += evaluate(*stmt) + '\n';
    }
    return out;
}
