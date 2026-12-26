#pragma once
#include <cstdint>
#include <string>

namespace procalc {

enum class NumberBase {
    Hex = 16,
    Dec = 10,
    Oct = 8,
    Bin = 2
};

enum class WordSize {
    Bit64 = 64,
    Bit32 = 32,
    Bit16 = 16,
    Bit8 = 8
};

class ProgrammerEngine {
public:
    ProgrammerEngine() = default;

    std::uint64_t evaluate(const std::string& expr);

    void setBase(NumberBase base);
    NumberBase base() const;

    void setWordSize(WordSize size);
    WordSize wordSize() const;

    void setSigned(bool isSigned);
    bool isSigned() const;

    std::uint64_t lastResult() const;
    void setLastResult(std::uint64_t value);
    void toggleBit(unsigned bitIndex);

    std::string format(std::uint64_t value, NumberBase base) const;
    std::string formatGrouped(std::uint64_t value, NumberBase base) const;
    std::uint64_t mask() const;

    static std::uint64_t maskFor(WordSize size);

private:
    NumberBase base_ = NumberBase::Dec;
    WordSize wordSize_ = WordSize::Bit64;
    bool isSigned_ = true;
    std::uint64_t lastResult_ = 0;
};

}