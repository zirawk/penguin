#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include "AstPrinter.h"
#include "Resolver.h"
#include "Scanner.h"
#include "Parser.h"
#include "Interpreter.h"
#include "Token.h"
#include "error.h"

namespace {

void run(Interpreter &interpreter, const std::string &source, bool dump_ast)
{
    Scanner scanner(source);
    std::vector<Token> tokens = scanner.scan_tokens();

    Parser parser(tokens);
    auto stmts = parser.parse();
    if (has_error) return;

    if (dump_ast) {
        AstPrinter printer;
        std::cout << printer.print_program(stmts);
        return;
    }

    Resolver resolver(interpreter);
    resolver.resolve_program(stmts);
    if (has_error) return;

    interpreter.interpret(std::move(stmts));
}

void run_file(Interpreter &interpreter, std::string path, bool dump_ast = false)
{
    std::ifstream ifs(path);
    if (!ifs) {
        std::cerr << "Cannot open file: " << path << '\n';
        exit(1);
    }
    std::stringstream ss;
    ss << ifs.rdbuf();
    run(interpreter, ss.str(), dump_ast);
    if (has_error) exit(1);
}

void run_prompt(Interpreter &interpreter, bool dump_ast = false)
{
    std::string line;
    while (true) {
        std::cout << "> ";
        if (!getline(std::cin, line)) break;
        run(interpreter, line, dump_ast);
        has_error = false;
    }
}

} // namespace

int main(int argc, char **argv)
{
    std::ios::sync_with_stdio(false);
    Interpreter interpreter;

    if (argc == 3 && std::string(argv[1]) == "--ast") {
        run_file(interpreter, argv[2], true);
    } else if (argc == 2 && std::string(argv[1]) == "--ast") {
        run_prompt(interpreter, true);
    } else if (argc == 2) {
        run_file(interpreter, argv[1]);
    } else if (argc == 1) {
        run_prompt(interpreter);
    } else {
        std::cerr << "Usage: " << argv[0] << " [--ast] [script]\n";
        return 1;
    }

    return 0;
}

