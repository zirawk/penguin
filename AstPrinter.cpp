#include "AstPrinter.h"
#include "value.h"

std::string AstPrinter::evaluate(const Expr &expr)
{
    expr.accept(*this);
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
    result = stringify(o.lit);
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

std::string AstPrinter::print(const Expr &expr)
{
    return evaluate(expr);
}

