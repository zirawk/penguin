#include "Parser.h"
#include "Expr.h"
#include "Stmt.h"
#include "Token.h"
#include "error.h"
#include <cassert>
#include <initializer_list>
#include <memory>
#include <string>
#include <variant>
#include <vector>

Parser::Parser(std::vector<Token> tokens_)
    : tokens(std::move(tokens_)), current(0) {}

bool Parser::at_end()
{
    return peek().type == END_OF_FILE;
}

const Token &Parser::peek()
{
    return tokens[current];
}

const Token &Parser::previous()
{
    assert(current > 0);
    return tokens[current - 1];
}

const Token &Parser::advance()
{
    if (!at_end()) ++current;
    return previous();
}

bool Parser::match(std::initializer_list<TokenType> types)
{
    for (auto t : types) {
        if (peek().type == t) {
            // 用advance()的好处是，即使types里含END_OF_FILE，current也不会越界
            advance();
            return true;
        }
    }
    return false;
}

const Token &Parser::consume(TokenType type, std::string msg)
{
    if (peek().type == type) {
        advance();
        return previous();
    }
    throw ParseError{peek(), msg};
}

std::unique_ptr<Expr> Parser::expression()
{
    return assignment();
}

std::unique_ptr<Expr> Parser::assignment()
{
    auto expr = logic_or();

    // 处理赋值表达式
    if (match({EQUAL})) {
        const Token &equal = previous(); // for ParseError
        auto value = assignment(); // 右结合

        if (auto var = dynamic_cast<Variable *>(expr.get())) { // expr 是变量
            Token name = std::move(var->name);
            return std::make_unique<Assign>(name, std::move(value));
        } else if (auto get = dynamic_cast<Get *>(expr.get())) { // expr 是实例的成员
            return std::make_unique<Set>(std::move(get->object), std::move(get->property), std::move(value));
        }

        throw ParseError{equal, "Invalid assignment target."};
    }

    return expr;
}

std::unique_ptr<Expr> Parser::logic_or()
{
    auto expr = logic_and();
    while (match({OR})) {
        const Token &op = previous();
        auto right = logic_and();
        expr = std::make_unique<Logical>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::logic_and()
{
    auto expr = equality();
    while (match({AND})) {
        const Token &op = previous();
        auto right = equality();
        expr = std::make_unique<Logical>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::equality()
{
    auto expr = comparison();
    while (match({BANG_EQUAL, EQUAL_EQUAL})) {
        const Token &op = previous();
        auto right = comparison();
        // 等号右侧为prvalue，移动构造，下同
        expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::comparison()
{
    auto expr = term();
    while (match({GREATER, GREATER_EQUAL, LESS, LESS_EQUAL})) {
        const Token &op = previous();
        auto right = term();
        expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::term()
{
    auto expr = factor();
    while (match({PLUS, MINUS})) {
        const Token &op = previous();
        auto right = factor();
        expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::factor()
{
    auto expr = unary();
    while (match({STAR, SLASH})) {
        const Token &op = previous();
        auto right = unary();
        expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::unary()
{
    if (match({BANG, MINUS})) {
        const Token &op = previous();
        // 不要对unique_ptr进行std::move，以保证拷贝消除
        return std::make_unique<Unary>(op, unary());
    }
    return call();
}

// 生成 Call 和 Get 的逻辑均在此处
// 让 Call 的结果可以被 get，Get 的结果可以被 call
std::unique_ptr<Expr> Parser::call()
{
    auto expr = primary();

    while (true) {
        if (match({LEFT_PAREN})) {
            // expr 应为函数，生成对应的 Call
            expr = finish_call(std::move(expr));
        } else if (match({DOT})) {
            // expr 应为实例，生产对应的 Get
            const Token &property = consume(IDENTIFIER, "Expect property name after '.'.");
            expr = std::make_unique<Get>(std::move(expr), property);
        } else {
            break;
        }
    }

    return expr;
}

std::unique_ptr<Expr> Parser::finish_call(std::unique_ptr<Expr> callee)
{
    std::vector<std::unique_ptr<Expr>> args;
    if (peek().type != RIGHT_PAREN) {
        do {
            if (args.size() >= 255) {
                error(previous(), "Expect no more than 255 arguments.");
            }
            args.push_back(expression());
        } while (match({COMMA}));
    }
    const Token &rparen = consume(RIGHT_PAREN, "Expect ')' after arguments.");

    return std::make_unique<Call>(std::move(callee), std::move(args), rparen);
}

std::unique_ptr<Expr> Parser::primary()
{
    if (match({FALSE})) return std::make_unique<Literal>(false);
    if (match({TRUE})) return std::make_unique<Literal>(true);
    if (match({NIL})) return std::make_unique<Literal>(std::monostate{});

    if (match({NUMBER, STRING})) return std::make_unique<Literal>(previous().literal);

    if (match({THIS})) return std::make_unique<This>(previous());
    
    if (match({SUPER})) {
        const Token &kw = previous();
        consume(DOT, "Expect '.' after 'super'.");
        const Token &method = consume(IDENTIFIER, "Expect superclass method name.");
        return std::make_unique<Super>(kw, method);
    }

    if (match({IDENTIFIER})) return std::make_unique<Variable>(previous());

    if (match({LEFT_PAREN})) {
        auto expr = expression();
        consume(RIGHT_PAREN, "Expect ')' after expression.");
        return std::make_unique<Grouping>(std::move(expr));
    }
    // Control flow shouldn't reach here
    throw ParseError{peek(), "Expect expression."};
}

std::unique_ptr<Stmt> Parser::declaration()
{
    try {
        if (match({VAR})) return variable_declaration();
        if (match({FUN})) return function_declaration("function");
        if (match({CLASS})) return class_declaration();
        return statement();
    } catch (const ParseError &e) {
        error(e);
        recover();
        return nullptr;
    }
}

std::unique_ptr<VarDeclStmt> Parser::variable_declaration()
{
    const Token &name = consume(IDENTIFIER, "Expect variable name.");

    // 先置 nil，若有初始化表达式再更新
    std::unique_ptr<Expr> initializer = std::make_unique<Literal>(std::monostate{});
    if (match({EQUAL})) initializer = expression();

    consume(SEMICOLON, "Expect ';' after variable declaration.");
    return std::make_unique<VarDeclStmt>(name, std::move(initializer));
}

std::unique_ptr<FuncDeclStmt> Parser::function_declaration(std::string kind)
{
    const Token &name = consume(IDENTIFIER, "Expect " + kind + " name.");
    consume(LEFT_PAREN, "Expect '(' after " + kind + " name.");

    std::vector<Token> params;
    // 填充形参名
    if (peek().type != RIGHT_PAREN) {
        do {
            if (params.size() >= 255) {
                error(peek(), "Expect no more than 255 parameters.");
            }
            params.push_back(consume(IDENTIFIER, "Expect parameter name."));
        } while (match({COMMA}));
    }
    consume(RIGHT_PAREN, "Expect ')' after parameters.");

    consume(LEFT_BRACE, "Expect '{' before " + kind + " body.");
    auto body = block();

    return std::make_unique<FuncDeclStmt>(name, std::move(params), std::move(body));
}

std::unique_ptr<ClassDeclStmt> Parser::class_declaration()
{
    const Token &name = consume(IDENTIFIER, "Expect class name.");

    std::unique_ptr<Variable> superclass = nullptr;
    if (match({LESS})) {
        const Token &sc = consume(IDENTIFIER, "Expect superclass name.");
        superclass = std::make_unique<Variable>(sc);
    }

    consume(LEFT_BRACE, "Expect '{' before class body.");

    std::vector<std::unique_ptr<FuncDeclStmt>> methods;
    while (peek().type != RIGHT_BRACE && !at_end()) {
        // 每个方法单独恢复，防止一个方法出错连带丢掉后面的方法
        int before = current;
        try {
            methods.push_back(function_declaration("method"));
        } catch (const ParseError &e) {
            error(e);
            recover();
            // function_declaration() 并不能消耗 sync 可能停留在的关键字上
            // 因此，没有前进时需要跳过一个 token，避免死循环
            if (current == before) advance();
        }
    }

    consume(RIGHT_BRACE, "Expect '}' after class body.");

    return std::make_unique<ClassDeclStmt>(name, std::move(superclass), std::move(methods));
}

std::unique_ptr<Stmt> Parser::statement()
{
    if (match({LEFT_BRACE})) return block_statement();
    if (match({IF})) return if_statement();
    if (match({WHILE})) return while_statement();
    if (match({FOR})) return for_statement();
    if (match({BREAK})) return break_statement();
    if (match({CONTINUE})) return continue_statement();
    if (match({RETURN})) return return_statement();
    return expression_statement();
}

std::vector<std::unique_ptr<Stmt>> Parser::block()
{
    std::vector<std::unique_ptr<Stmt>> stmts;
    while (peek().type != RIGHT_BRACE && !at_end()) {
        if (auto stmt = declaration())
            stmts.push_back(std::move(stmt));
    }
    consume(RIGHT_BRACE, "Expect '}' after block.");
    return stmts;
}

std::unique_ptr<ExprStmt> Parser::expression_statement()
{
    auto expr = expression();
    consume(SEMICOLON, "Expect ';' after expression.");
    return std::make_unique<ExprStmt>(std::move(expr));
}

std::unique_ptr<BlockStmt> Parser::block_statement()
{
    return std::make_unique<BlockStmt>(block());
}

std::unique_ptr<IfStmt> Parser::if_statement()
{
    consume(LEFT_PAREN, "Expect '(' after 'if'.");
    auto cond = expression();
    consume(RIGHT_PAREN, "Expect ')' after 'if' condition.");
    auto then_stmt = statement();
    std::unique_ptr<Stmt> else_stmt = nullptr;
    if (match({ELSE})) else_stmt = statement();
    return std::make_unique<IfStmt>(std::move(cond), std::move(then_stmt), std::move(else_stmt));
}

std::unique_ptr<WhileStmt> Parser::while_statement()
{
    consume(LEFT_PAREN, "Expect '(' after 'while'.");
    auto cond = expression();
    consume(RIGHT_PAREN, "Expect ')' after 'while' condition.");
    auto body = statement();

    return std::make_unique<WhileStmt>(std::move(cond), std::move(body));
}

std::unique_ptr<ForStmt> Parser::for_statement()
{
    consume(LEFT_PAREN, "Expect '(' after 'for'.");

    std::unique_ptr<Stmt> init;
    if (match({SEMICOLON})) init = nullptr;
    else if (match({VAR})) init = variable_declaration();
    else init = expression_statement();

    std::unique_ptr<Expr> cond;
    if (peek().type != SEMICOLON) cond = expression();
    else cond = std::make_unique<Literal>(true);
    consume(SEMICOLON, "Expect ';' after 'for' condition.");

    std::unique_ptr<Expr> incr = nullptr;
    if (peek().type != RIGHT_PAREN) incr = expression();

    consume(RIGHT_PAREN, "Expect ')' after 'for' clauses.");

    auto body = statement();

    return std::make_unique<ForStmt>(std::move(init), std::move(cond), std::move(incr), std::move(body));
}

std::unique_ptr<BreakStmt> Parser::break_statement()
{
    const Token &kw = previous();
    consume(SEMICOLON, "Expect ';' after 'break'.");
    return std::make_unique<BreakStmt>(kw);
}

std::unique_ptr<ContinueStmt> Parser::continue_statement()
{
    const Token &kw = previous();
    consume(SEMICOLON, "Expect ';' after 'continue'.");
    return std::make_unique<ContinueStmt>(kw);
}

std::unique_ptr<ReturnStmt> Parser::return_statement()
{
    const Token &token = previous();
    std::unique_ptr<Expr> value = nullptr;
    if (peek().type != SEMICOLON) value = expression();
    consume(SEMICOLON, "Expect ';' after return value.");
    return std::make_unique<ReturnStmt>(token, std::move(value));
}

void Parser::synchronize()
{
    int depth = 0;

    while (!at_end()) {
        switch (peek().type) {
        case LEFT_BRACE:
            ++depth;
            break;
        case RIGHT_BRACE:
            // 原所在块结尾
            // '}' 留给 *外层* 处理
            if (depth == 0) return;
            // 一个完整的块跳完了，出错的语句到此为止
            if (--depth == 0) {
                advance();
                return;
            }
            break;
        case SEMICOLON:
            // 事实上，只有在未曾进入任何新块的条件下才会进入这条分支
            // 否则在上面 --depth == 0 处已经返回了
            if (depth == 0) {
                advance();
                return;
            }
            break;
        case CLASS:  case FUN: case FOR:   case IF:
        case RETURN: case VAR: case WHILE:
            if (depth == 0) return;
            break;
        default:
            break;
        }

        advance();
    }
}

void Parser::recover()
{
    if (peek().type == LEFT_BRACE) {
        try {
            statement();
            if (match({ELSE})) statement(); // TODO
        } catch (const ParseError &e) {
            error(e);
            recover();
        }
        return;
    }

    synchronize();
}

std::vector<std::unique_ptr<Stmt>> Parser::parse()
{
    std::vector<std::unique_ptr<Stmt>> stmts;
    while (!at_end()) {
        if (auto stmt = declaration()) {
            stmts.push_back(std::move(stmt));
        } else if (peek().type == RIGHT_BRACE) {
            // 发生错误，且 sync 停在 '}' 上，且来到顶层
            // 跳过 '}' 防止死循环
            advance();
        }
    }
    return stmts;
}
