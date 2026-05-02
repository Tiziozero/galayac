#include <fstream>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
typedef size_t ExprId;
typedef size_t StmtId;
typedef size_t SymId;
typedef size_t TypeId;
enum class TokenKind {
    Identifier,
    Number,
    Fn,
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
struct BinOp {
    enum class Op {
        Add, Sub, Mlt, Div,
    } op;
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
    Module parse_module() {
        std::printf("Module");
        std::vector<StmtId> stmts;
        while (current().type != TokenKind::Eof) {
            stmts.push_back(parse_tls_stmt());
        }
        return {stmts};
    }
    StmtId parse_tls_stmt() {
        switch (current().type) {
            case TokenKind::If:     return parse_if();
            case TokenKind::For:    return parse_for();
            default:                return parse_expr_stmt();
        }
    }
    StmtId parse_if() {
        throw std::runtime_error("impl");
    }
    StmtId parse_for() {
        throw std::runtime_error("impl");
    }
    StmtId parse_expr_stmt() {
        throw std::runtime_error("impl");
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
}
