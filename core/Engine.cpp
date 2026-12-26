#include "Engine.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace procalc {
namespace {

enum class TokenType {
    Number,
    Ident,
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Caret,
    Bang,
    LParen,
    RParen,
    Comma,
    Equal,
    End
};

struct Token {
    TokenType type;
    double value = 0.0;
    std::string text;
};

struct ParseResult {
    double value = 0.0;
    std::string assignedVar;
};

bool isReservedName(const std::string& name) {
    static const std::unordered_set<std::string> reserved = {
        "pi", "e", "tau", "ans",
        "sin", "cos", "tan", "asin", "acos", "atan",
        "sinh", "cosh", "tanh", "sqrt", "cbrt", "abs",
        "ln", "log", "log10", "log2", "exp",
        "floor", "ceil", "round",
        "pow", "min", "max", "mod", "hypot"
    };
    return reserved.contains(name);
}

double factorial(double x) {
    if (!std::isfinite(x) || x < 0.0) {
        throw std::invalid_argument("Factorial requires a non-negative integer");
    }
    const double rounded = std::round(x);
    if (std::abs(x - rounded) > 1e-12) {
        throw std::invalid_argument("Factorial requires an integer");
    }
    if (rounded > 170.0) {
        throw std::overflow_error("Factorial overflow (max 170!)");
    }
    double result = 1.0;
    const int n = static_cast<int>(rounded);
    for (int k = 2; k <= n; ++k) {
        result *= static_cast<double>(k);
    }
    return result;
}

std::vector<Token> tokenize(const std::string& input) {
    std::vector<Token> tokens;
    std::size_t i = 0;
    const std::size_t n = input.size();

    while (i < n) {
        const char c = input[i];
        const auto uc = static_cast<unsigned char>(c);

        if (std::isspace(uc)) {
            ++i;
            continue;
        }

        if (std::isdigit(uc) || (c == '.' && i + 1 < n && std::isdigit(static_cast<unsigned char>(input[i + 1])))) {
            const std::size_t start = i;
            bool seenDot = false;
            while (i < n) {
                const char ch = input[i];
                if (std::isdigit(static_cast<unsigned char>(ch))) {
                    ++i;
                } else if (ch == '.' && !seenDot) {
                    seenDot = true;
                    ++i;
                } else {
                    break;
                }
            }
            if (i < n && input[i] == '.') {
                throw std::invalid_argument("Invalid number format");
            }
            if (i < n && (input[i] == 'e' || input[i] == 'E')) {
                std::size_t j = i + 1;
                if (j < n && (input[j] == '+' || input[j] == '-')) {
                    ++j;
                }
                if (j < n && std::isdigit(static_cast<unsigned char>(input[j]))) {
                    while (j < n && std::isdigit(static_cast<unsigned char>(input[j]))) {
                        ++j;
                    }
                    i = j;
                }
            }

            double val = 0.0;
            try {
                val = std::stod(input.substr(start, i - start));
            } catch (const std::exception&) {
                throw std::invalid_argument("Number out of range");
            }
            tokens.push_back({TokenType::Number, val, {}});
            continue;
        }

        if (std::isalpha(uc) || c == '_') {
            const std::size_t start = i;
            while (i < n && (std::isalnum(static_cast<unsigned char>(input[i])) || input[i] == '_')) {
                ++i;
            }
            std::string ident = input.substr(start, i - start);
            std::transform(ident.begin(), ident.end(), ident.begin(),
                           [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
            tokens.push_back({TokenType::Ident, 0.0, std::move(ident)});
            continue;
        }

        switch (c) {
            case '+': tokens.push_back({TokenType::Plus}); break;
            case '-': tokens.push_back({TokenType::Minus}); break;
            case '*': tokens.push_back({TokenType::Star}); break;
            case '/': tokens.push_back({TokenType::Slash}); break;
            case '%': tokens.push_back({TokenType::Percent}); break;
            case '^': tokens.push_back({TokenType::Caret}); break;
            case '!': tokens.push_back({TokenType::Bang}); break;
            case '(': tokens.push_back({TokenType::LParen}); break;
            case ')': tokens.push_back({TokenType::RParen}); break;
            case ',': tokens.push_back({TokenType::Comma}); break;
            case '=': tokens.push_back({TokenType::Equal}); break;
            default:
                throw std::invalid_argument(std::string("Unexpected character: ") + c);
        }
        ++i;
    }

    tokens.push_back({TokenType::End});
    return tokens;
}

class Parser {
public:
    Parser(const std::vector<Token>& tokens,
           AngleMode mode,
           double lastResult,
           const std::unordered_map<std::string, double>& vars)
        : tokens_(tokens), mode_(mode), lastResult_(lastResult), vars_(vars) {}

    ParseResult parseStatement() {
        if (peek().type == TokenType::Ident && peekNext().type == TokenType::Equal) {
            const std::string name = consume().text;
            if (isReservedName(name)) {
                throw std::invalid_argument("Cannot overwrite built-in name: " + name);
            }
            consume();
            const double val = parseExpr();
            if (peek().type != TokenType::End) {
                throw std::invalid_argument("Unexpected token after expression");
            }
            return {val, name};
        }

        const double val = parseExpr();
        if (peek().type != TokenType::End) {
            throw std::invalid_argument("Unexpected token after expression");
        }
        return {val, {}};
    }

private:
    const Token& peek() const {
        return tokens_[pos_];
    }

    const Token& peekNext() const {
        return (pos_ + 1 < tokens_.size()) ? tokens_[pos_ + 1] : tokens_.back();
    }

    const Token& consume() {
        return tokens_[pos_++];
    }

    double toRad(double x) const {
        return (mode_ == AngleMode::Deg) ? (x * std::numbers::pi / 180.0) : x;
    }

    double fromRad(double x) const {
        return (mode_ == AngleMode::Deg) ? (x * 180.0 / std::numbers::pi) : x;
    }

    static void requireArgs(const std::string& name, const std::vector<double>& args, std::size_t expected) {
        if (args.size() != expected) {
            throw std::invalid_argument("Function '" + name + "' expects " + std::to_string(expected) + " argument(s)");
        }
    }

    double lookupValue(const std::string& name) const {
        if (name == "pi") return std::numbers::pi;
        if (name == "e") return std::numbers::e;
        if (name == "tau") return 2.0 * std::numbers::pi;
        if (name == "ans") return lastResult_;

        const auto it = vars_.find(name);
        if (it != vars_.end()) {
            return it->second;
        }
        throw std::invalid_argument("Unknown identifier: " + name);
    }

    double callFunction(const std::string& name, const std::vector<double>& args) const {
        if (name == "sin") {
            requireArgs(name, args, 1);
            if (mode_ == AngleMode::Deg && std::fmod(args[0], 180.0) == 0.0) {
                return 0.0;
            }
            return std::sin(toRad(args[0]));
        }
        if (name == "cos") {
            requireArgs(name, args, 1);
            if (mode_ == AngleMode::Deg) {
                const double m = std::fmod(std::abs(args[0]), 360.0);
                if (m == 90.0 || m == 270.0) return 0.0;
            }
            return std::cos(toRad(args[0]));
        }
        if (name == "tan") {
            requireArgs(name, args, 1);
            if (mode_ == AngleMode::Deg) {
                const double m = std::fmod(std::abs(args[0]), 180.0);
                if (m == 90.0) throw std::domain_error("tan is undefined at this angle");
                if (m == 0.0) return 0.0;
            }
            return std::tan(toRad(args[0]));
        }
        if (name == "asin") {
            requireArgs(name, args, 1);
            if (args[0] < -1.0 || args[0] > 1.0) throw std::domain_error("asin input must be in [-1, 1]");
            return fromRad(std::asin(args[0]));
        }
        if (name == "acos") {
            requireArgs(name, args, 1);
            if (args[0] < -1.0 || args[0] > 1.0) throw std::domain_error("acos input must be in [-1, 1]");
            return fromRad(std::acos(args[0]));
        }
        if (name == "atan") {
            requireArgs(name, args, 1);
            return fromRad(std::atan(args[0]));
        }
        if (name == "sinh") {
            requireArgs(name, args, 1);
            return std::sinh(args[0]);
        }
        if (name == "cosh") {
            requireArgs(name, args, 1);
            return std::cosh(args[0]);
        }
        if (name == "tanh") {
            requireArgs(name, args, 1);
            return std::tanh(args[0]);
        }
        if (name == "sqrt") {
            requireArgs(name, args, 1);
            if (args[0] < 0.0) throw std::domain_error("sqrt of negative number");
            return std::sqrt(args[0]);
        }
        if (name == "cbrt") {
            requireArgs(name, args, 1);
            return std::cbrt(args[0]);
        }
        if (name == "abs") {
            requireArgs(name, args, 1);
            return std::abs(args[0]);
        }
        if (name == "ln") {
            requireArgs(name, args, 1);
            if (args[0] <= 0.0) throw std::domain_error("ln input must be positive");
            return std::log(args[0]);
        }
        if (name == "log" || name == "log10") {
            requireArgs(name, args, 1);
            if (args[0] <= 0.0) throw std::domain_error("log input must be positive");
            return std::log10(args[0]);
        }
        if (name == "log2") {
            requireArgs(name, args, 1);
            if (args[0] <= 0.0) throw std::domain_error("log2 input must be positive");
            return std::log2(args[0]);
        }
        if (name == "exp") {
            requireArgs(name, args, 1);
            return std::exp(args[0]);
        }
        if (name == "floor") {
            requireArgs(name, args, 1);
            return std::floor(args[0]);
        }
        if (name == "ceil") {
            requireArgs(name, args, 1);
            return std::ceil(args[0]);
        }
        if (name == "round") {
            requireArgs(name, args, 1);
            return std::round(args[0]);
        }
        if (name == "pow") {
            requireArgs(name, args, 2);
            if (args[0] == 0.0 && args[1] < 0.0) throw std::invalid_argument("Division by zero in negative power");
            return std::pow(args[0], args[1]);
        }
        if (name == "min") {
            requireArgs(name, args, 2);
            return std::min(args[0], args[1]);
        }
        if (name == "max") {
            requireArgs(name, args, 2);
            return std::max(args[0], args[1]);
        }
        if (name == "mod") {
            requireArgs(name, args, 2);
            if (args[1] == 0.0) throw std::invalid_argument("Modulo by zero");
            return std::fmod(args[0], args[1]);
        }
        if (name == "hypot") {
            requireArgs(name, args, 2);
            return std::hypot(args[0], args[1]);
        }

        throw std::invalid_argument("Unknown function: " + name);
    }

    double parseExpr() {
        double val = parseTerm();
        while (peek().type == TokenType::Plus || peek().type == TokenType::Minus) {
            const TokenType op = consume().type;
            const double rhs = parseTerm();
            val = (op == TokenType::Plus) ? (val + rhs) : (val - rhs);
        }
        return val;
    }

    double parseTerm() {
        double val = parseUnary();
        while (true) {
            const TokenType t = peek().type;
            if (t == TokenType::Star) {
                consume();
                val *= parseUnary();
            } else if (t == TokenType::Slash) {
                consume();
                const double rhs = parseUnary();
                if (rhs == 0.0) throw std::invalid_argument("Division by zero");
                val /= rhs;
            } else if (t == TokenType::Percent) {
                consume();
                const double rhs = parseUnary();
                if (rhs == 0.0) throw std::invalid_argument("Modulo by zero");
                val = std::fmod(val, rhs);
            } else if (t == TokenType::LParen || t == TokenType::Ident) {
                val *= parseUnary();
            } else {
                break;
            }
        }
        return val;
    }

    double parseUnary() {
        if (peek().type == TokenType::Plus) {
            consume();
            return parseUnary();
        }
        if (peek().type == TokenType::Minus) {
            consume();
            return -parseUnary();
        }
        return parsePower();
    }

    double parsePower() {
        double base = parsePostfix();
        if (peek().type == TokenType::Caret) {
            consume();
            const double exp = parseUnary();
            if (base == 0.0 && exp < 0.0) {
                throw std::invalid_argument("Division by zero in negative power");
            }
            base = std::pow(base, exp);
        }
        return base;
    }

    double parsePostfix() {
        double val = parsePrimary();
        while (peek().type == TokenType::Bang) {
            consume();
            val = factorial(val);
        }
        return val;
    }

    double parsePrimary() {
        const Token& tok = peek();
        if (tok.type == TokenType::Number) {
            consume();
            return tok.value;
        }
        if (tok.type == TokenType::LParen) {
            consume();
            const double val = parseExpr();
            if (peek().type != TokenType::RParen) {
                throw std::invalid_argument("Missing closing parenthesis ')'");
            }
            consume();
            return val;
        }
        if (tok.type == TokenType::Ident) {
            const std::string name = consume().text;
            if (peek().type == TokenType::LParen) {
                consume();
                std::vector<double> args;
                if (peek().type != TokenType::RParen) {
                    args.push_back(parseExpr());
                    while (peek().type == TokenType::Comma) {
                        consume();
                        args.push_back(parseExpr());
                    }
                }
                if (peek().type != TokenType::RParen) {
                    throw std::invalid_argument("Missing closing parenthesis ')' after arguments");
                }
                consume();
                return callFunction(name, args);
            }
            return lookupValue(name);
        }
        throw std::invalid_argument("Expected number, variable, or '('");
    }

    const std::vector<Token>& tokens_;
    std::size_t pos_ = 0;
    AngleMode mode_;
    double lastResult_;
    const std::unordered_map<std::string, double>& vars_;
};

}

double Engine::evaluate(const std::string& expr) {
    const auto tokens = tokenize(expr);
    if (tokens.size() == 1) {
        throw std::invalid_argument("Empty expression");
    }

    Parser parser(tokens, angleMode_, lastResult_, vars_);
    ParseResult res = parser.parseStatement();

    if (!std::isfinite(res.value)) {
        throw std::runtime_error("Math error (undefined or infinite result)");
    }
    if (res.value == 0.0) {
        res.value = 0.0;
    }

    lastResult_ = res.value;
    if (!res.assignedVar.empty()) {
        vars_[res.assignedVar] = res.value;
    }
    return res.value;
}

void Engine::setAngleMode(AngleMode mode) {
    angleMode_ = mode;
}

AngleMode Engine::angleMode() const {
    return angleMode_;
}

double Engine::lastResult() const {
    return lastResult_;
}

void Engine::clearVariables() {
    vars_.clear();
    lastResult_ = 0.0;
}

}