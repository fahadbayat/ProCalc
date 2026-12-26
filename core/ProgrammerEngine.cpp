#include "ProgrammerEngine.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace procalc {
namespace {

enum class TokenType {
    Number,
    Ans,
    Plus,
    Minus,
    Star,
    Slash,
    Mod,
    And,
    Or,
    Xor,
    Not,
    Nand,
    Nor,
    Shl,
    Shr,
    Rol,
    Ror,
    LParen,
    RParen,
    End
};

struct Token {
    TokenType type;
    std::uint64_t value = 0;
};

int digitValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

std::int64_t toSigned(std::uint64_t value, WordSize size) {
    switch (size) {
        case WordSize::Bit8:
            return static_cast<std::int64_t>(static_cast<std::int8_t>(value & 0xFFULL));
        case WordSize::Bit16:
            return static_cast<std::int64_t>(static_cast<std::int16_t>(value & 0xFFFFULL));
        case WordSize::Bit32:
            return static_cast<std::int64_t>(static_cast<std::int32_t>(value & 0xFFFFFFFFULL));
        case WordSize::Bit64:
            return static_cast<std::int64_t>(value);
    }
    return static_cast<std::int64_t>(value);
}

std::uint64_t parseIntegerLiteral(const std::string& raw, const std::string& lower, NumberBase defaultBase) {
    int radix = static_cast<int>(defaultBase);
    std::size_t start = 0;

    if (lower.size() >= 2 && lower[0] == '0') {
        if (lower[1] == 'x') {
            radix = 16;
            start = 2;
        } else if (lower[1] == 'b') {
            radix = 2;
            start = 2;
        } else if (lower[1] == 'o') {
            radix = 8;
            start = 2;
        }
    }

    if (start >= lower.size()) {
        throw std::invalid_argument("Invalid number literal: " + raw);
    }

    std::uint64_t val = 0;
    std::size_t digitCount = 0;
    const std::uint64_t maxVal = std::numeric_limits<std::uint64_t>::max();
    const auto uradix = static_cast<std::uint64_t>(radix);

    for (std::size_t i = start; i < lower.size(); ++i) {
        const char ch = lower[i];
        if (ch == '_') {
            continue;
        }
        const int d = digitValue(ch);
        if (d < 0 || d >= radix) {
            throw std::invalid_argument("Invalid literal for base " + std::to_string(radix) + ": " + raw);
        }
        const auto ud = static_cast<std::uint64_t>(d);
        if (val > (maxVal - ud) / uradix) {
            throw std::overflow_error("Integer literal exceeds 64-bit range");
        }
        val = val * uradix + ud;
        ++digitCount;
    }

    if (digitCount == 0) {
        throw std::invalid_argument("Invalid number literal: " + raw);
    }

    return val;
}

std::vector<Token> tokenize(const std::string& input, NumberBase defaultBase) {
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

        if (std::isalnum(uc) || c == '_') {
            const std::size_t start = i;
            while (i < n && (std::isalnum(static_cast<unsigned char>(input[i])) || input[i] == '_')) {
                ++i;
            }
            const std::string raw = input.substr(start, i - start);
            std::string lower = raw;
            std::transform(lower.begin(), lower.end(), lower.begin(),
                           [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

            if (lower == "and") {
                tokens.push_back({TokenType::And});
            } else if (lower == "or") {
                tokens.push_back({TokenType::Or});
            } else if (lower == "xor") {
                tokens.push_back({TokenType::Xor});
            } else if (lower == "not") {
                tokens.push_back({TokenType::Not});
            } else if (lower == "nand") {
                tokens.push_back({TokenType::Nand});
            } else if (lower == "nor") {
                tokens.push_back({TokenType::Nor});
            } else if (lower == "shl") {
                tokens.push_back({TokenType::Shl});
            } else if (lower == "shr") {
                tokens.push_back({TokenType::Shr});
            } else if (lower == "rol") {
                tokens.push_back({TokenType::Rol});
            } else if (lower == "ror") {
                tokens.push_back({TokenType::Ror});
            } else if (lower == "mod") {
                tokens.push_back({TokenType::Mod});
            } else if (lower == "ans") {
                tokens.push_back({TokenType::Ans});
            } else {
                tokens.push_back({TokenType::Number, parseIntegerLiteral(raw, lower, defaultBase)});
            }
            continue;
        }

        switch (c) {
            case '+': tokens.push_back({TokenType::Plus}); break;
            case '-': tokens.push_back({TokenType::Minus}); break;
            case '*': tokens.push_back({TokenType::Star}); break;
            case '/': tokens.push_back({TokenType::Slash}); break;
            case '%': tokens.push_back({TokenType::Mod}); break;
            case '&': tokens.push_back({TokenType::And}); break;
            case '|': tokens.push_back({TokenType::Or}); break;
            case '^': tokens.push_back({TokenType::Xor}); break;
            case '~': tokens.push_back({TokenType::Not}); break;
            case '(': tokens.push_back({TokenType::LParen}); break;
            case ')': tokens.push_back({TokenType::RParen}); break;
            case '<':
                if (i + 1 < n && input[i + 1] == '<') {
                    tokens.push_back({TokenType::Shl});
                    ++i;
                } else {
                    throw std::invalid_argument("Unexpected character: <");
                }
                break;
            case '>':
                if (i + 1 < n && input[i + 1] == '>') {
                    tokens.push_back({TokenType::Shr});
                    ++i;
                } else {
                    throw std::invalid_argument("Unexpected character: >");
                }
                break;
            default:
                throw std::invalid_argument(std::string("Unexpected character: ") + c);
        }
        ++i;
    }

    tokens.push_back({TokenType::End});
    return tokens;
}

class ProgrammerParser {
public:
    ProgrammerParser(const std::vector<Token>& tokens,
                       WordSize wordSize,
                       bool isSigned,
                       std::uint64_t lastResult)
        : tokens_(tokens),
          wordSize_(wordSize),
          mask_(ProgrammerEngine::maskFor(wordSize)),
          isSigned_(isSigned),
          lastResult_(lastResult & mask_) {}

    std::uint64_t parse() {
        const std::uint64_t val = parseOr();
        if (peek().type != TokenType::End) {
            throw std::invalid_argument("Unexpected token in expression");
        }
        return val & mask_;
    }

private:
    const Token& peek() const {
        return tokens_[pos_];
    }

    const Token& consume() {
        return tokens_[pos_++];
    }

    std::uint64_t parseOr() {
        std::uint64_t val = parseXor();
        while (peek().type == TokenType::Or || peek().type == TokenType::Nor) {
            const TokenType op = consume().type;
            const std::uint64_t rhs = parseXor();
            if (op == TokenType::Or) {
                val = (val | rhs) & mask_;
            } else {
                val = (~(val | rhs)) & mask_;
            }
        }
        return val;
    }

    std::uint64_t parseXor() {
        std::uint64_t val = parseAnd();
        while (peek().type == TokenType::Xor) {
            consume();
            const std::uint64_t rhs = parseAnd();
            val = (val ^ rhs) & mask_;
        }
        return val;
    }

    std::uint64_t parseAnd() {
        std::uint64_t val = parseShift();
        while (peek().type == TokenType::And || peek().type == TokenType::Nand) {
            const TokenType op = consume().type;
            const std::uint64_t rhs = parseShift();
            if (op == TokenType::And) {
                val = (val & rhs) & mask_;
            } else {
                val = (~(val & rhs)) & mask_;
            }
        }
        return val;
    }

    std::uint64_t parseShift() {
        std::uint64_t val = parseAdd();
        while (true) {
            const TokenType t = peek().type;
            if (t == TokenType::Shl || t == TokenType::Shr || t == TokenType::Rol || t == TokenType::Ror) {
                consume();
                const std::uint64_t rhs = parseAdd();
                const auto bits = static_cast<unsigned>(wordSize_);
                val &= mask_;

                if (t == TokenType::Shl) {
                    val = (rhs >= bits) ? 0ULL : ((val << rhs) & mask_);
                } else if (t == TokenType::Shr) {
                    if (isSigned_) {
                        const std::int64_t s = toSigned(val, wordSize_);
                        if (rhs >= bits) {
                            val = (s < 0) ? mask_ : 0ULL;
                        } else {
                            val = static_cast<std::uint64_t>(s >> rhs) & mask_;
                        }
                    } else {
                        val = (rhs >= bits) ? 0ULL : ((val >> rhs) & mask_);
                    }
                } else if (t == TokenType::Rol) {
                    const auto r = static_cast<unsigned>(rhs % bits);
                    val = (r == 0) ? val : (((val << r) | (val >> (bits - r))) & mask_);
                } else {
                    const auto r = static_cast<unsigned>(rhs % bits);
                    val = (r == 0) ? val : (((val >> r) | (val << (bits - r))) & mask_);
                }
            } else {
                break;
            }
        }
        return val;
    }

    std::uint64_t parseAdd() {
        std::uint64_t val = parseMul();
        while (peek().type == TokenType::Plus || peek().type == TokenType::Minus) {
            const TokenType op = consume().type;
            const std::uint64_t rhs = parseMul();
            if (op == TokenType::Plus) {
                val = (val + rhs) & mask_;
            } else {
                val = (val - rhs) & mask_;
            }
        }
        return val;
    }

    std::uint64_t parseMul() {
        std::uint64_t val = parseUnary();
        while (peek().type == TokenType::Star || peek().type == TokenType::Slash || peek().type == TokenType::Mod) {
            const TokenType op = consume().type;
            const std::uint64_t rhs = parseUnary();
            if (op == TokenType::Star) {
                val = (val * rhs) & mask_;
            } else {
                const std::uint64_t maskedRhs = rhs & mask_;
                if (maskedRhs == 0) {
                    throw std::invalid_argument(op == TokenType::Slash ? "Division by zero" : "Modulo by zero");
                }
                const std::uint64_t maskedLhs = val & mask_;
                if (isSigned_) {
                    const std::int64_t a = toSigned(maskedLhs, wordSize_);
                    const std::int64_t b = toSigned(maskedRhs, wordSize_);
                    if (wordSize_ == WordSize::Bit64 && a == std::numeric_limits<std::int64_t>::min() && b == -1) {
                        throw std::overflow_error("Signed division overflow");
                    }
                    val = static_cast<std::uint64_t>(op == TokenType::Slash ? (a / b) : (a % b)) & mask_;
                } else {
                    val = (op == TokenType::Slash ? (maskedLhs / maskedRhs) : (maskedLhs % maskedRhs)) & mask_;
                }
            }
        }
        return val;
    }

    std::uint64_t parseUnary() {
        if (peek().type == TokenType::Plus) {
            consume();
            return parseUnary() & mask_;
        }
        if (peek().type == TokenType::Minus) {
            consume();
            const std::uint64_t v = parseUnary() & mask_;
            return ((~v) + 1ULL) & mask_;
        }
        if (peek().type == TokenType::Not) {
            consume();
            return (~parseUnary()) & mask_;
        }
        return parsePrimary();
    }

    std::uint64_t parsePrimary() {
        const Token& tok = peek();
        if (tok.type == TokenType::Number) {
            consume();
            return tok.value & mask_;
        }
        if (tok.type == TokenType::Ans) {
            consume();
            return lastResult_ & mask_;
        }
        if (tok.type == TokenType::LParen) {
            consume();
            const std::uint64_t val = parseOr();
            if (peek().type != TokenType::RParen) {
                throw std::invalid_argument("Missing closing parenthesis ')'");
            }
            consume();
            return val & mask_;
        }
        throw std::invalid_argument("Expected number, ANS, or '('");
    }

    const std::vector<Token>& tokens_;
    std::size_t pos_ = 0;
    WordSize wordSize_;
    std::uint64_t mask_;
    bool isSigned_;
    std::uint64_t lastResult_;
};

std::string toUnsignedRadix(std::uint64_t value, unsigned radix) {
    if (value == 0) {
        return "0";
    }
    static const char digits[] = "0123456789ABCDEF";
    std::string out;
    while (value > 0) {
        out.push_back(digits[value % radix]);
        value /= radix;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

std::string groupFromRight(const std::string& input, std::size_t groupSize, char sep) {
    std::string out;
    std::size_t count = 0;
    for (std::size_t i = input.size(); i > 0; --i) {
        if (count > 0 && count % groupSize == 0) {
            out.push_back(sep);
        }
        out.push_back(input[i - 1]);
        ++count;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

}

std::uint64_t ProgrammerEngine::maskFor(WordSize size) {
    if (size == WordSize::Bit64) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    return (std::uint64_t{1} << static_cast<unsigned>(size)) - 1ULL;
}

std::uint64_t ProgrammerEngine::evaluate(const std::string& expr) {
    const auto tokens = tokenize(expr, base_);
    if (tokens.size() == 1) {
        throw std::invalid_argument("Empty expression");
    }
    ProgrammerParser parser(tokens, wordSize_, isSigned_, lastResult_);
    lastResult_ = parser.parse() & mask();
    return lastResult_;
}

void ProgrammerEngine::setBase(NumberBase base) {
    base_ = base;
}

NumberBase ProgrammerEngine::base() const {
    return base_;
}

void ProgrammerEngine::setWordSize(WordSize size) {
    wordSize_ = size;
    lastResult_ &= mask();
}

WordSize ProgrammerEngine::wordSize() const {
    return wordSize_;
}

void ProgrammerEngine::setSigned(bool isSigned) {
    isSigned_ = isSigned;
}

bool ProgrammerEngine::isSigned() const {
    return isSigned_;
}

std::uint64_t ProgrammerEngine::lastResult() const {
    return lastResult_ & mask();
}

void ProgrammerEngine::setLastResult(std::uint64_t value) {
    lastResult_ = value & mask();
}

void ProgrammerEngine::toggleBit(unsigned bitIndex) {
    if (bitIndex >= static_cast<unsigned>(wordSize_)) {
        return;
    }
    lastResult_ = (lastResult_ ^ (std::uint64_t{1} << bitIndex)) & mask();
}

std::uint64_t ProgrammerEngine::mask() const {
    return maskFor(wordSize_);
}

std::string ProgrammerEngine::format(std::uint64_t value, NumberBase base) const {
    const std::uint64_t v = value & mask();
    switch (base) {
        case NumberBase::Hex:
            return toUnsignedRadix(v, 16);
        case NumberBase::Dec:
            if (isSigned_) {
                return std::to_string(toSigned(v, wordSize_));
            }
            return std::to_string(v);
        case NumberBase::Oct:
            return toUnsignedRadix(v, 8);
        case NumberBase::Bin:
            return toUnsignedRadix(v, 2);
    }
    return "0";
}

std::string ProgrammerEngine::formatGrouped(std::uint64_t value, NumberBase base) const {
    const std::uint64_t v = value & mask();
    if (base == NumberBase::Dec) {
        const std::string raw = format(v, base);
        const bool neg = !raw.empty() && raw[0] == '-';
        const std::string digits = neg ? raw.substr(1) : raw;
        const std::string grouped = groupFromRight(digits, 3, ',');
        return neg ? ("-" + grouped) : grouped;
    }
    if (base == NumberBase::Hex) {
        return groupFromRight(toUnsignedRadix(v, 16), 4, ' ');
    }
    if (base == NumberBase::Oct) {
        return groupFromRight(toUnsignedRadix(v, 8), 3, ' ');
    }
    std::string bin = toUnsignedRadix(v, 2);
    const std::size_t rem = bin.size() % 4;
    if (rem != 0) {
        bin.insert(0, 4 - rem, '0');
    }
    return groupFromRight(bin, 4, ' ');
}

}