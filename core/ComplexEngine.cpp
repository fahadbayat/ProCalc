#include "ComplexEngine.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <numbers>
#include <sstream>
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
    Caret,
    At,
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
    Complex value{0.0, 0.0};
    std::string assignedVar;
};

double cleanSmall(double v) {
    return (std::abs(v) < 1e-12) ? 0.0 : v;
}

Complex cleanSignedZero(const Complex& z) {
    const double re = (z.real() == 0.0) ? 0.0 : z.real();
    const double im = (z.imag() == 0.0) ? 0.0 : z.imag();
    return {re, im};
}

double exactSinDeg(double deg) {
    if (std::fmod(deg, 180.0) == 0.0) {
        return 0.0;
    }
    return std::sin(deg * std::numbers::pi / 180.0);
}

double exactCosDeg(double deg) {
    const double m = std::fmod(std::abs(deg), 360.0);
    if (m == 90.0 || m == 270.0) {
        return 0.0;
    }
    return std::cos(deg * std::numbers::pi / 180.0);
}

bool isReservedName(const std::string& name) {
    static const std::unordered_set<std::string> reserved = {
        "i", "j", "pi", "e", "tau", "ans",
        "real", "re", "imag", "im", "abs", "mag", "arg", "phase", "conj",
        "sin", "cos", "tan", "asin", "acos", "atan",
        "sinh", "cosh", "tanh", "sqrt", "exp",
        "ln", "log", "log10", "log2",
        "pow", "polar", "rect"
    };
    return reserved.contains(name);
}

bool isConstantName(const std::string& name) {
    return name == "i" || name == "j" || name == "pi" || name == "e" || name == "tau" || name == "ans";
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
            case '^': tokens.push_back({TokenType::Caret}); break;
            case '@': tokens.push_back({TokenType::At}); break;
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

class ComplexParser {
public:
    ComplexParser(const std::vector<Token>& tokens,
                  AngleMode mode,
                  Complex lastResult,
                  const std::unordered_map<std::string, Complex>& vars)
        : tokens_(tokens), mode_(mode), lastResult_(lastResult), vars_(vars) {}

    ParseResult parseStatement() {
        if (peek().type == TokenType::Ident && peekNext().type == TokenType::Equal) {
            const std::string name = consume().text;
            if (isReservedName(name)) {
                throw std::invalid_argument("Cannot overwrite built-in name: " + name);
            }
            consume();
            const Complex val = parseExpr();
            if (peek().type != TokenType::End) {
                throw std::invalid_argument("Unexpected token after expression");
            }
            return {val, name};
        }

        const Complex val = parseExpr();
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

    Complex makePolar(double mag, double angle) const {
        if (mode_ == AngleMode::Deg) {
            return {mag * exactCosDeg(angle), mag * exactSinDeg(angle)};
        }
        return {mag * std::cos(angle), mag * std::sin(angle)};
    }

    static void requireArgs(const std::string& name, const std::vector<Complex>& args, std::size_t expected) {
        if (args.size() != expected) {
            throw std::invalid_argument("Function '" + name + "' expects " + std::to_string(expected) + " argument(s)");
        }
    }

    static void requireReal(const std::string& name, const Complex& z) {
        if (std::abs(z.imag()) > 1e-12) {
            throw std::invalid_argument("Function '" + name + "' expects real argument(s)");
        }
    }

    bool isValueName(const std::string& name) const {
        return isConstantName(name) || vars_.contains(name);
    }

    Complex lookupValue(const std::string& name) const {
        if (name == "i" || name == "j") return {0.0, 1.0};
        if (name == "pi") return {std::numbers::pi, 0.0};
        if (name == "e") return {std::numbers::e, 0.0};
        if (name == "tau") return {2.0 * std::numbers::pi, 0.0};
        if (name == "ans") return lastResult_;

        const auto it = vars_.find(name);
        if (it != vars_.end()) {
            return it->second;
        }
        throw std::invalid_argument("Unknown identifier: " + name);
    }

    Complex callFunction(const std::string& name, std::vector<Complex> args) const {
        for (Complex& z : args) {
            z = cleanSignedZero(z);
        }

        if (name == "real" || name == "re") {
            requireArgs(name, args, 1);
            return {args[0].real(), 0.0};
        }
        if (name == "imag" || name == "im") {
            requireArgs(name, args, 1);
            return {args[0].imag(), 0.0};
        }
        if (name == "abs" || name == "mag") {
            requireArgs(name, args, 1);
            return {std::abs(args[0]), 0.0};
        }
        if (name == "arg" || name == "phase") {
            requireArgs(name, args, 1);
            return {fromRad(std::arg(args[0])), 0.0};
        }
        if (name == "conj") {
            requireArgs(name, args, 1);
            return std::conj(args[0]);
        }
        if (name == "sin") {
            requireArgs(name, args, 1);
            if (mode_ == AngleMode::Deg && args[0].imag() == 0.0) {
                return {exactSinDeg(args[0].real()), 0.0};
            }
            const Complex z = (mode_ == AngleMode::Deg) ? (args[0] * (std::numbers::pi / 180.0)) : args[0];
            return std::sin(z);
        }
        if (name == "cos") {
            requireArgs(name, args, 1);
            if (mode_ == AngleMode::Deg && args[0].imag() == 0.0) {
                return {exactCosDeg(args[0].real()), 0.0};
            }
            const Complex z = (mode_ == AngleMode::Deg) ? (args[0] * (std::numbers::pi / 180.0)) : args[0];
            return std::cos(z);
        }
        if (name == "tan") {
            requireArgs(name, args, 1);
            if (mode_ == AngleMode::Deg && args[0].imag() == 0.0) {
                const double m = std::fmod(std::abs(args[0].real()), 180.0);
                if (m == 90.0) throw std::domain_error("tan is undefined at this angle");
                if (m == 0.0) return {0.0, 0.0};
            }
            const Complex z = (mode_ == AngleMode::Deg) ? (args[0] * (std::numbers::pi / 180.0)) : args[0];
            if (std::abs(std::cos(z)) < 1e-15) {
                throw std::domain_error("tan is undefined at this angle");
            }
            return std::tan(z);
        }
        if (name == "asin") {
            requireArgs(name, args, 1);
            const Complex res = std::asin(args[0]);
            return (mode_ == AngleMode::Deg) ? (res * (180.0 / std::numbers::pi)) : res;
        }
        if (name == "acos") {
            requireArgs(name, args, 1);
            const Complex res = std::acos(args[0]);
            return (mode_ == AngleMode::Deg) ? (res * (180.0 / std::numbers::pi)) : res;
        }
        if (name == "atan") {
            requireArgs(name, args, 1);
            const Complex res = std::atan(args[0]);
            return (mode_ == AngleMode::Deg) ? (res * (180.0 / std::numbers::pi)) : res;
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
            return std::sqrt(args[0]);
        }
        if (name == "exp") {
            requireArgs(name, args, 1);
            return std::exp(args[0]);
        }
        if (name == "ln") {
            requireArgs(name, args, 1);
            if (std::abs(args[0]) == 0.0) throw std::domain_error("ln of zero is undefined");
            return std::log(args[0]);
        }
        if (name == "log" || name == "log10") {
            requireArgs(name, args, 1);
            if (std::abs(args[0]) == 0.0) throw std::domain_error("log of zero is undefined");
            return std::log10(args[0]);
        }
        if (name == "log2") {
            requireArgs(name, args, 1);
            if (std::abs(args[0]) == 0.0) throw std::domain_error("log2 of zero is undefined");
            return std::log(args[0]) / std::log(2.0);
        }
        if (name == "pow") {
            requireArgs(name, args, 2);
            return safePower(args[0], args[1]);
        }
        if (name == "polar") {
            requireArgs(name, args, 2);
            requireReal(name, args[0]);
            requireReal(name, args[1]);
            return makePolar(args[0].real(), args[1].real());
        }
        if (name == "rect") {
            requireArgs(name, args, 2);
            requireReal(name, args[0]);
            requireReal(name, args[1]);
            return {args[0].real(), args[1].real()};
        }

        throw std::invalid_argument("Unknown function: " + name);
    }

    static Complex safePower(const Complex& base, const Complex& exp) {
        if (std::abs(base) == 0.0) {
            if (std::abs(exp) == 0.0) {
                return {1.0, 0.0};
            }
            if (exp.real() > 0.0) {
                return {0.0, 0.0};
            }
            throw std::invalid_argument("Zero cannot be raised to this power");
        }
        return std::pow(cleanSignedZero(base), cleanSignedZero(exp));
    }

    Complex parseExpr() {
        Complex val = parseTerm();
        while (peek().type == TokenType::Plus || peek().type == TokenType::Minus) {
            const TokenType op = consume().type;
            const Complex rhs = parseTerm();
            val = (op == TokenType::Plus) ? (val + rhs) : (val - rhs);
        }
        return val;
    }

    Complex parseTerm() {
        Complex val = parseUnary();
        while (true) {
            const TokenType t = peek().type;
            if (t == TokenType::Star) {
                consume();
                val *= parseUnary();
            } else if (t == TokenType::Slash) {
                consume();
                const Complex rhs = parseUnary();
                if (std::abs(rhs) == 0.0) {
                    throw std::invalid_argument("Division by zero");
                }
                val /= rhs;
            } else if (t == TokenType::LParen || t == TokenType::Ident) {
                val *= parseUnary();
            } else {
                break;
            }
        }
        return val;
    }

    Complex parseUnary() {
        if (peek().type == TokenType::Plus) {
            consume();
            return parseUnary();
        }
        if (peek().type == TokenType::Minus) {
            consume();
            return cleanSignedZero(-parseUnary());
        }
        return parsePower();
    }

    Complex parsePower() {
        Complex base = parsePolar();
        if (peek().type == TokenType::Caret) {
            consume();
            const Complex exp = parseUnary();
            base = safePower(base, exp);
        }
        return base;
    }

    Complex parsePolar() {
        Complex val = parsePrimary();
        if (peek().type == TokenType::At) {
            consume();
            double sign = 1.0;
            while (peek().type == TokenType::Plus || peek().type == TokenType::Minus) {
                if (consume().type == TokenType::Minus) {
                    sign = -sign;
                }
            }
            const Complex angleVal = parsePrimary();
            if (std::abs(val.imag()) > 1e-12) {
                throw std::invalid_argument("Polar magnitude must be a real number");
            }
            if (std::abs(angleVal.imag()) > 1e-12) {
                throw std::invalid_argument("Polar angle must be a real number");
            }
            return makePolar(val.real(), sign * angleVal.real());
        }
        return val;
    }

    Complex parsePrimary() {
        const Token& tok = peek();
        if (tok.type == TokenType::Number) {
            consume();
            return {tok.value, 0.0};
        }
        if (tok.type == TokenType::LParen) {
            consume();
            const Complex val = parseExpr();
            if (peek().type != TokenType::RParen) {
                throw std::invalid_argument("Missing closing parenthesis ')'");
            }
            consume();
            return val;
        }
        if (tok.type == TokenType::Ident) {
            const std::string name = consume().text;
            if (peek().type == TokenType::LParen && !isValueName(name)) {
                consume();
                std::vector<Complex> args;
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
    Complex lastResult_;
    const std::unordered_map<std::string, Complex>& vars_;
};

}

Complex ComplexEngine::evaluate(const std::string& expr) {
    const auto tokens = tokenize(expr);
    if (tokens.size() == 1) {
        throw std::invalid_argument("Empty expression");
    }

    ComplexParser parser(tokens, angleMode_, lastResult_, vars_);
    ParseResult res = parser.parseStatement();

    if (!std::isfinite(res.value.real()) || !std::isfinite(res.value.imag())) {
        throw std::runtime_error("Math error (undefined or infinite result)");
    }

    res.value = cleanSignedZero(res.value);

    lastResult_ = res.value;
    if (!res.assignedVar.empty()) {
        vars_[res.assignedVar] = res.value;
    }
    return res.value;
}

void ComplexEngine::setAngleMode(AngleMode mode) {
    angleMode_ = mode;
}

AngleMode ComplexEngine::angleMode() const {
    return angleMode_;
}

Complex ComplexEngine::lastResult() const {
    return lastResult_;
}

void ComplexEngine::clearVariables() {
    vars_.clear();
    lastResult_ = {0.0, 0.0};
}

std::string ComplexEngine::formatReal(double value, int precision) {
    std::ostringstream oss;
    oss << std::setprecision(precision) << cleanSmall(value);
    return oss.str();
}

std::string ComplexEngine::formatRect(const Complex& z, int precision) {
    const double re = cleanSmall(z.real());
    const double im = cleanSmall(z.imag());

    if (im == 0.0) {
        return formatReal(re, precision);
    }

    auto formatImagMag = [precision](double mag) -> std::string {
        if (std::abs(mag - 1.0) < 1e-12) {
            return "i";
        }
        return formatReal(mag, precision) + "i";
    };

    if (re == 0.0) {
        return (im < 0.0 ? "-" : "") + formatImagMag(std::abs(im));
    }

    return formatReal(re, precision) + (im < 0.0 ? " - " : " + ") + formatImagMag(std::abs(im));
}

std::string ComplexEngine::formatPolar(const Complex& z, AngleMode mode, int precision) {
    const Complex cleaned{cleanSmall(z.real()), cleanSmall(z.imag())};
    const double r = cleanSmall(std::abs(cleaned));
    const char* unit = (mode == AngleMode::Deg) ? " deg" : " rad";
    if (r == 0.0) {
        return std::string("0 @ 0") + unit;
    }
    double theta = std::arg(cleaned);
    if (mode == AngleMode::Deg) {
        theta *= 180.0 / std::numbers::pi;
    }
    return formatReal(r, precision) + " @ " + formatReal(theta, precision) + unit;
}

std::string ComplexEngine::formatExp(const Complex& z, int precision) {
    const Complex cleaned{cleanSmall(z.real()), cleanSmall(z.imag())};
    const double r = cleanSmall(std::abs(cleaned));
    if (r == 0.0) {
        return "0";
    }
    const double theta = cleanSmall(std::arg(cleaned));
    if (theta == 0.0) {
        return formatReal(r, precision);
    }
    const std::string magPrefix = (std::abs(r - 1.0) < 1e-12) ? "" : (formatReal(r, precision) + " * ");
    return magPrefix + "e^(" + formatReal(theta, precision) + "i)";
}

std::string ComplexEngine::format(const Complex& z, ComplexFormat fmt, AngleMode mode, int precision) {
    switch (fmt) {
        case ComplexFormat::Rect:
            return formatRect(z, precision);
        case ComplexFormat::Polar:
            return formatPolar(z, mode, precision);
        case ComplexFormat::Exp:
            return formatExp(z, precision);
    }
    return formatRect(z, precision);
}

}