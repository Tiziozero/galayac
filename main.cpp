#include <cmath>
#include <fstream>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <variant>
typedef size_t ExprId;
typedef size_t StmtId;
typedef size_t SymId;
typedef size_t TypeId;
enum class TokenKind {
    Identifier,
    Number,
    Fn,
    Struct,
    If,
    Else,
    For,
    Symbol,
    Eof
};

struct SourceLocation {
    std::size_t line = 1;    // 1-based
    std::size_t column = 1;  // 1-based
};
struct Token {
    TokenKind type;
    std::string lexeme;
    SourceLocation begin;
    SourceLocation end;
};
enum class Op {
    Add, Sub, Mlt, Div,
};
class galaerr : public std::exception {
    std::string msg;

public:
    explicit galaerr(std::string message)
        : msg(std::move(message)) {}

    const char* what() const noexcept override {
        return msg.c_str();
    }
};
Op  op_from_symbol(std::string& s) {
    if (s == "+") {
        return Op::Add;
    }
    if (s == "-") {
        return Op::Sub;
    }
    if (s == "*") {
        return Op::Mlt;
    }
    if (s == "/") {
        return Op::Div;
    }
    throw galaerr("invalid op string");
}
struct BinOp {
    Op op;
    TypeId type;
    ExprId lhs, rhs;
};
struct Number {
    std::string str_repr;
    TypeId type;
};
struct Symbol {
    std::string name;
    TypeId type;
    SymId id;
};

struct Module {
    std::vector<StmtId> stmts;
    std::optional<std::string> name;
};

struct ExprStmt {
    ExprId id;
};

using Expr = std::variant<BinOp, Number, Symbol>;

using Stmt = std::variant<ExprStmt>;



std::string read_file(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("failed to opne file.");
    }
    return {
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>(),
    };
}

class Lexer {
    std::string input;
    size_t pos = 0;
    SourceLocation loc{1, 1};


public:
    explicit Lexer(std::string src) : input(std::move(src)) {}
    std::vector<Token> tokenise() {
        std::vector<Token> tokens;
        while (!eof()) {
            skip_ignored(); // whitespace + comments
            if (eof()) break;
            if (std::isalpha(peek())) {
                Token t = identifier();
                if (t.lexeme == "fn") {
                    t.type = TokenKind::Fn;
                } else if (t.lexeme == "if") {
                    t.type = TokenKind::If;
                } else if (t.lexeme == "else") {
                    t.type = TokenKind::Else;
                } else if (t.lexeme == "struct") {
                    t.type = TokenKind::Struct;
                }
                tokens.push_back(t);
            } else if (std::isdigit(peek())) {
                tokens.push_back(number());
            } else {
                tokens.push_back(symbol());
            }
        }

        tokens.push_back({TokenKind::Eof, ""});

        return tokens;
    }

private:
    bool eof() const { return pos >= input.size(); }
    char peek() const { return input[pos]; }
    char peek_next() const {
        return (pos + 1 < input.size()) ? input[pos + 1] : '\0';
    }

    char advance() {
        char c = input[pos++];

        if (c == '\n') {
            loc.line++;
            loc.column = 1;
        } else {
            loc.column++;
        }

        return c;
    }

    void skip_whitespace() {
        while (!eof() && std::isspace(peek()))
            advance();
    }
    
    void skip_ignored() {
        while (!eof()) {
            // whitespace
            if (std::isspace(peek())) {
                advance();
                continue;
            }

            // line comment //
            if (peek() == '/' && peek_next() == '/') {
                skip_line_comment();
                continue;
            }

            // block comment /* ... */
            if (peek() == '/' && peek_next() == '*') {
                skip_block_comment();
                continue;
            }

            break; // nothing more to skip
        }
    }
    void skip_line_comment() {
        // consume "//"
        advance();
        advance();

        while (!eof() && peek() != '\n')
            advance();

        // consume newline if present
        if (!eof())
            advance();
    }
    void skip_block_comment() {
        // consume "/*"
        advance();
        advance();

        while (!eof()) {
            if (peek() == '*' && peek_next() == '/') {
                advance(); // *
                advance(); // /
                return;
            }
            advance();
        }

        // optional: unterminated comment error
        // error("unterminated block comment");
    }
    
    Token identifier() {
        SourceLocation begin = loc;
        std::size_t start = pos;

        while (!eof() && std::isalnum(peek()))
            advance();

        SourceLocation end = loc;

        std::string text = input.substr(start, pos - start);
        TokenKind type = TokenKind::Identifier;

        return { type, text, begin, end };
    }

    Token number() {
        SourceLocation begin = loc;
        std::size_t start = pos;

        while (!eof() && std::isdigit(peek()))
            advance();

        SourceLocation end = loc;
        return {
            TokenKind::Number,
            input.substr(start, pos - start),
            begin,
            end
        };
    }

    Token symbol() {
        SourceLocation begin = loc;
        char c = advance();
        SourceLocation end = loc;

        return {
            TokenKind::Symbol,
            std::string(1, c),
            begin,
            end
        };
    }


};

int precedence(Token k) {
    if (k.type == TokenKind::Symbol) {
        if (k.lexeme == "+" || k.lexeme == "-") {
                return 10;
        }
        if (k.lexeme == "*" || k.lexeme == "/") {
                return 20;
        }
    }
    return -1;
}
class Parser {
    std::vector<Token> tokens;
    size_t pos = 0;
    Module base;
public:
    Parser(const std::vector<Token>& tokens): tokens(std::move(tokens)) {}
    void parse() {
        base = parse_module();
    }

private:
    std::vector<Stmt> statements;
    std::vector<Expr> expressions;
    ExprId new_expr(Expr expr) {
        expressions.push_back(expr);
        return ExprId(expressions.size() - 1);
    }
    StmtId new_stmt(Stmt stmt) {
        statements.push_back(stmt);
        return StmtId(statements.size() - 1);
    }
    Stmt& get_stmt(StmtId id) {
        if (id > expressions.size()) {
            throw std::runtime_error("Id  > statements length");
        }
        return statements[id];
    }
    Expr& get_expr(ExprId id) {
        if (id > expressions.size()) {
            throw std::runtime_error("Id  > expression length");
        }
        return expressions[id];
    }
    size_t current_node_id = 0;

    Module parse_module() {
        std::vector<StmtId> stmts;
        while (current().type != TokenKind::Eof) {
            stmts.push_back(parse_tls_stmt());
        }
        return {stmts};
    }
    StmtId parse_struct_dec() {
        throw galaerr("implement");
    }
    StmtId parse_tls_stmt() {
        StmtId id;
        switch (current().type) {
            case TokenKind::Struct: id = parse_struct_dec(); break;
            default:                id = parse_expr_stmt(); break;
        }
        if (is_symbol(";")) { // make semicolons optional
            consume();
        }
        return id;
    }
    Token expect_symbol(const char* s) {
        if (!is_symbol(s)) {
            throw galaerr("Expected symbol");
        }
        return consume();
    }
    bool is_symbol(const char* s) {
        if (current().type == TokenKind::Symbol) {
            if (current().lexeme == s) {
                return true;
            }
        }
        return false;
    }
    StmtId parse_if() {
        throw std::runtime_error("impl");
    }
    StmtId parse_for() {
        throw std::runtime_error("impl");
    }
    ExprId parse_primary() {
        if (current().type == TokenKind::Number) {
            Expr s = Number{.str_repr=current().lexeme};
            consume();
            return new_expr(s);
        } else if (current().type == TokenKind::Identifier) {
            Expr s = Symbol{.name=current().lexeme};
            consume();
            return new_expr(s);
        }
        throw std::runtime_error("invalid token");
    }
    
    ExprId parse_binop(int min_prec) {
        // Parse left-hand side (atom)
        ExprId lhs = parse_primary();

        while (true) {
            Token op = current();
            int prec = precedence(op);

            // Stop if operator is too weak
            if (prec < min_prec)
                break;

            consume(); // consume operator

            // For left-associative operators, use prec + 1
            ExprId rhs = parse_binop(prec + 1);
            lhs = new_expr(BinOp{
                    .op = op_from_symbol(op.lexeme),
                    .lhs=lhs, .rhs=rhs});
        }

        return lhs;
    }

    ExprId parse_expr() {
        return parse_binop(0);
    }
    StmtId parse_expr_stmt() {
        Stmt s = ExprStmt { parse_expr() };
        return new_stmt(s);
    }
    Token current() {
        if (pos >= tokens.size()) {
            return {TokenKind::Eof, ""};
        }
        return tokens[pos];
    }
    Token consume() {
        if (pos >= tokens.size()) {
            return {TokenKind::Eof, ""};
        }
        return tokens[pos++];
    }
    Token peek() {
        if (pos >= tokens.size()) {
            return {TokenKind::Eof, ""};
        }
        return tokens[pos+1];
    }
};

#define println(fmt, ...) printf(fmt "\n", ##__VA_ARGS__)
int main(int argc, char** argv) {
    if (argc < 2) {
        throw std::runtime_error("Missing arguments, need \"gala <filename>\"");
    }
    std::printf("gala file: %s\n", argv[1]);
    auto f = read_file(argv[1]);
    Lexer lexer = Lexer(f);
    auto tokens = lexer.tokenise();
    std::printf("got %zu tokens.\n", tokens.size());
    Parser p = Parser(tokens);
    p.parse();
    println("ok");
}
