#include "core/ComplexEngine.hpp"
#include "core/Engine.hpp"
#include "core/MatrixEngine.hpp"
#include "core/ProgrammerEngine.hpp"
#include "core/UnitConverter.hpp"
#include <cctype>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>

namespace {

int gPassed = 0;
int gFailed = 0;

void expectTrue(bool condition, const std::string& label) {
    if (!condition) {
        throw std::runtime_error("Expected true: " + label);
    }
}

void expectNear(double actual, double expected, double tol, const std::string& label) {
    if (!std::isfinite(actual) || std::abs(actual - expected) > tol) {
        throw std::runtime_error(
            label + " (expected " + std::to_string(expected) + ", got " + std::to_string(actual) + ")");
    }
}

void expectEqualStr(const std::string& actual, const std::string& expected, const std::string& label) {
    if (actual != expected) {
        throw std::runtime_error(label + " (expected '" + expected + "', got '" + actual + "')");
    }
}

void expectEqualU64(std::uint64_t actual, std::uint64_t expected, const std::string& label) {
    if (actual != expected) {
        throw std::runtime_error(
            label + " (expected " + std::to_string(expected) + ", got " + std::to_string(actual) + ")");
    }
}

std::string normalizeFormatted(const std::string& input, const std::string& prefix, bool stripLeadingZeros) {
    std::string out;
    out.reserve(input.size());
    for (char ch : input) {
        if (ch == ' ' || ch == ',' || ch == '_' || ch == '\'') {
            continue;
        }
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
    }
    std::string upperPrefix;
    for (char ch : prefix) {
        upperPrefix.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
    }
    if (!upperPrefix.empty() && out.size() >= upperPrefix.size() &&
        out.compare(0, upperPrefix.size(), upperPrefix) == 0) {
        out.erase(0, upperPrefix.size());
    }
    if (stripLeadingZeros && out.size() > 1) {
        const std::size_t firstNonZero = out.find_first_not_of('0');
        if (firstNonZero == std::string::npos) {
            return "0";
        }
        out.erase(0, firstNonZero);
    }
    return out;
}

void expectComplexNear(const procalc::Complex& actual,
                       const procalc::Complex& expected,
                       double tol,
                       const std::string& label) {
    expectNear(actual.real(), expected.real(), tol, label + " [real]");
    expectNear(actual.imag(), expected.imag(), tol, label + " [imag]");
}

void expectMatrixNear(const procalc::Matrix& actual,
                      const procalc::Matrix& expected,
                      double tol,
                      const std::string& label) {
    expectTrue(actual.rows == expected.rows && actual.cols == expected.cols, label + " [dims]");
    for (std::size_t r = 0; r < actual.rows; ++r) {
        for (std::size_t c = 0; c < actual.cols; ++c) {
            expectNear(actual.at(r, c), expected.at(r, c), tol,
                       label + " [" + std::to_string(r) + "," + std::to_string(c) + "]");
        }
    }
}

template <typename Fn>
void expectThrows(Fn&& fn, const std::string& label) {
    bool threw = false;
    try {
        fn();
    } catch (const std::exception&) {
        threw = true;
    }
    if (!threw) {
        throw std::runtime_error("Expected exception: " + label);
    }
}

void runTest(const std::string& name, const std::function<void()>& fn) {
    try {
        fn();
        ++gPassed;
        std::cout << "[PASS] " << name << '\n';
    } catch (const std::exception& e) {
        ++gFailed;
        std::cout << "[FAIL] " << name << ": " << e.what() << '\n';
    }
}

void testScientificEngine() {
    procalc::Engine engine;
    expectNear(engine.evaluate("2 + 3 * 4"), 14.0, 1e-12, "operator precedence");
    expectNear(engine.evaluate("(2 + 3) * 4"), 20.0, 1e-12, "parentheses");
    expectNear(engine.evaluate("2(3 + 4)"), 14.0, 1e-12, "implicit multiplication");

    engine.setAngleMode(procalc::AngleMode::Deg);
    expectNear(engine.evaluate("sin(30)"), 0.5, 1e-12, "sin in deg mode");

    engine.setAngleMode(procalc::AngleMode::Rad);
    expectNear(engine.evaluate("cos(0)"), 1.0, 1e-12, "cos in rad mode");

    expectNear(engine.evaluate("sqrt(16) + pow(2, 5)"), 36.0, 1e-12, "sqrt and pow");
    expectNear(engine.evaluate("5!"), 120.0, 1e-12, "factorial");

    expectNear(engine.evaluate("x = 12"), 12.0, 1e-12, "variable assignment");
    expectNear(engine.evaluate("x + 3"), 15.0, 1e-12, "variable reuse");
    expectNear(engine.evaluate("ans * 2"), 30.0, 1e-12, "ans reuse");

    engine.setVariable("X", 5.0);
    expectNear(engine.evaluate("x^2 - 1"), 24.0, 1e-12, "setVariable lowercase normalization");

    engine.clearVariables();
    expectTrue(engine.variables().empty(), "clearVariables empties map");
    expectThrows([&]() { engine.evaluate("1 / 0"); }, "division by zero");
}

void testProgrammerEngine() {
    procalc::ProgrammerEngine pe;
    expectTrue(pe.base() == procalc::NumberBase::Dec, "default base Dec");
    expectTrue(pe.wordSize() == procalc::WordSize::Bit64, "default wordSize Bit64");
    expectTrue(pe.isSigned(), "default signed true");
    expectEqualU64(pe.lastResult(), 0ULL, "default lastResult 0");

    expectEqualU64(procalc::ProgrammerEngine::maskFor(procalc::WordSize::Bit64), 0xFFFFFFFFFFFFFFFFULL, "maskFor 64");
    expectEqualU64(procalc::ProgrammerEngine::maskFor(procalc::WordSize::Bit32), 0xFFFFFFFFULL, "maskFor 32");
    expectEqualU64(procalc::ProgrammerEngine::maskFor(procalc::WordSize::Bit16), 0xFFFFULL, "maskFor 16");
    expectEqualU64(procalc::ProgrammerEngine::maskFor(procalc::WordSize::Bit8), 0xFFULL, "maskFor 8");
    expectEqualU64(pe.mask(), 0xFFFFFFFFFFFFFFFFULL, "mask 64");

    expectEqualU64(pe.evaluate("2 + 3 * 4"), 14ULL, "precedence");
    expectEqualU64(pe.evaluate("(2 + 3) * 4"), 20ULL, "parentheses");
    expectEqualU64(pe.lastResult(), 20ULL, "lastResult updated");

    expectEqualU64(pe.evaluate("12 & 10"), 8ULL, "bitwise AND");
    expectEqualU64(pe.evaluate("12 | 10"), 14ULL, "bitwise OR");
    expectEqualU64(pe.evaluate("12 ^ 10"), 6ULL, "bitwise XOR");
    expectEqualU64(pe.evaluate("1 << 4"), 16ULL, "left shift");
    expectEqualU64(pe.evaluate("32 >> 2"), 8ULL, "right shift");

    pe.setLastResult(0ULL);
    pe.toggleBit(0);
    expectEqualU64(pe.lastResult(), 1ULL, "toggleBit 0 on");
    pe.toggleBit(3);
    expectEqualU64(pe.lastResult(), 9ULL, "toggleBit 3 on");
    pe.toggleBit(0);
    expectEqualU64(pe.lastResult(), 8ULL, "toggleBit 0 off");

    pe.setWordSize(procalc::WordSize::Bit8);
    expectTrue(pe.wordSize() == procalc::WordSize::Bit8, "wordSize getter Bit8");
    expectEqualU64(pe.mask(), 0xFFULL, "mask 8");
    expectEqualU64(pe.evaluate("255 + 1"), 0ULL, "8-bit overflow wrap");
    expectEqualU64(pe.evaluate("0 - 1"), 0xFFULL, "8-bit underflow wrap");
    expectEqualU64(pe.evaluate("~0"), 0xFFULL, "8-bit bitwise NOT");

    pe.setSigned(true);
    expectTrue(pe.isSigned(), "isSigned true");
    expectEqualStr(pe.format(0xFFULL, procalc::NumberBase::Dec), "-1", "signed 8-bit dec");
    pe.setSigned(false);
    expectTrue(!pe.isSigned(), "isSigned false");
    expectEqualStr(pe.format(0xFFULL, procalc::NumberBase::Dec), "255", "unsigned 8-bit dec");

    pe.setWordSize(procalc::WordSize::Bit64);
    expectEqualStr(normalizeFormatted(pe.format(255ULL, procalc::NumberBase::Hex), "0x", true), "FF", "format hex");
    expectEqualStr(normalizeFormatted(pe.format(255ULL, procalc::NumberBase::Oct), "0o", true), "377", "format oct");
    expectEqualStr(normalizeFormatted(pe.format(10ULL, procalc::NumberBase::Bin), "0b", true), "1010", "format bin");
    expectEqualStr(normalizeFormatted(pe.formatGrouped(0xABCDULL, procalc::NumberBase::Hex), "0x", true),
                   "ABCD",
                   "formatGrouped hex");
    expectEqualStr(normalizeFormatted(pe.formatGrouped(1234567ULL, procalc::NumberBase::Dec), "", false),
                   "1234567",
                   "formatGrouped dec");

    pe.setBase(procalc::NumberBase::Hex);
    expectTrue(pe.base() == procalc::NumberBase::Hex, "base getter Hex");
    expectEqualU64(pe.evaluate("FF + 1"), 256ULL, "hex eval");

    pe.setBase(procalc::NumberBase::Oct);
    expectEqualU64(pe.evaluate("10 + 7"), 15ULL, "oct eval");

    pe.setBase(procalc::NumberBase::Bin);
    expectEqualU64(pe.evaluate("1010 + 1"), 11ULL, "bin eval");

    pe.setBase(procalc::NumberBase::Dec);
    expectThrows([&]() { pe.evaluate("10 / 0"); }, "programmer div by zero");
}

void testMatrixEngine() {
    const procalc::Matrix id3 = procalc::MatrixEngine::identity(3);
    for (std::size_t r = 0; r < 3; ++r) {
        for (std::size_t c = 0; c < 3; ++c) {
            expectNear(id3.at(r, c), (r == c) ? 1.0 : 0.0, 1e-12, "identity3");
        }
    }

    procalc::Matrix a(2, 2);
    a.at(0, 0) = 4.0;
    a.at(0, 1) = 7.0;
    a.at(1, 0) = 2.0;
    a.at(1, 1) = 6.0;

    expectNear(procalc::MatrixEngine::determinant(a), 10.0, 1e-10, "det(A)");
    expectNear(procalc::MatrixEngine::trace(a), 10.0, 1e-12, "trace(A)");
    expectTrue(procalc::MatrixEngine::rank(a) == 2, "rank(A)");

    procalc::Matrix expectedInv(2, 2);
    expectedInv.at(0, 0) = 0.6;
    expectedInv.at(0, 1) = -0.7;
    expectedInv.at(1, 0) = -0.2;
    expectedInv.at(1, 1) = 0.4;

    const procalc::Matrix invA = procalc::MatrixEngine::inverse(a);
    expectMatrixNear(invA, expectedInv, 1e-10, "inv(A)");
    expectMatrixNear(procalc::MatrixEngine::multiply(a, invA), procalc::MatrixEngine::identity(2), 1e-10, "A * inv(A)");
    expectMatrixNear(procalc::MatrixEngine::power(a, 0), procalc::MatrixEngine::identity(2), 1e-10, "A^0");
    expectMatrixNear(procalc::MatrixEngine::power(a, -1), expectedInv, 1e-10, "A^-1");

    procalc::Matrix expectedPow2(2, 2);
    expectedPow2.at(0, 0) = 30.0;
    expectedPow2.at(0, 1) = 70.0;
    expectedPow2.at(1, 0) = 20.0;
    expectedPow2.at(1, 1) = 50.0;
    expectMatrixNear(procalc::MatrixEngine::power(a, 2), expectedPow2, 1e-10, "A^2");

    procalc::Matrix rhs(2, 1);
    rhs.at(0, 0) = 1.0;
    rhs.at(1, 0) = 0.0;
    procalc::Matrix expectedSol(2, 1);
    expectedSol.at(0, 0) = 0.6;
    expectedSol.at(1, 0) = -0.2;
    expectMatrixNear(procalc::MatrixEngine::solve(a, rhs), expectedSol, 1e-10, "solve Ax=B");

    procalc::Matrix c(2, 2);
    c.at(0, 0) = 1.0;
    c.at(0, 1) = 2.0;
    c.at(1, 0) = 3.0;
    c.at(1, 1) = 4.0;
    procalc::Matrix d(2, 2);
    d.at(0, 0) = 5.0;
    d.at(0, 1) = 6.0;
    d.at(1, 0) = 7.0;
    d.at(1, 1) = 8.0;

    procalc::Matrix expectedAdd(2, 2);
    expectedAdd.at(0, 0) = 6.0;
    expectedAdd.at(0, 1) = 8.0;
    expectedAdd.at(1, 0) = 10.0;
    expectedAdd.at(1, 1) = 12.0;
    expectMatrixNear(procalc::MatrixEngine::add(c, d), expectedAdd, 1e-12, "add");
    expectMatrixNear(procalc::MatrixEngine::subtract(d, c), procalc::Matrix(2, 2, 4.0), 1e-12, "subtract");

    procalc::Matrix expectedScale(2, 2);
    expectedScale.at(0, 0) = 3.0;
    expectedScale.at(0, 1) = 6.0;
    expectedScale.at(1, 0) = 9.0;
    expectedScale.at(1, 1) = 12.0;
    expectMatrixNear(procalc::MatrixEngine::scale(c, 3.0), expectedScale, 1e-12, "scale");

    procalc::Matrix rect(2, 3);
    rect.at(0, 0) = 1.0;
    rect.at(0, 1) = 2.0;
    rect.at(0, 2) = 3.0;
    rect.at(1, 0) = 4.0;
    rect.at(1, 1) = 5.0;
    rect.at(1, 2) = 6.0;
    const procalc::Matrix tr = procalc::MatrixEngine::transpose(rect);
    expectTrue(tr.rows == 3 && tr.cols == 2, "transpose dims");
    expectNear(tr.at(0, 0), 1.0, 1e-12, "tr(0,0)");
    expectNear(tr.at(1, 0), 2.0, 1e-12, "tr(1,0)");
    expectNear(tr.at(2, 1), 6.0, 1e-12, "tr(2,1)");

    procalc::Matrix singular(2, 2);
    singular.at(0, 0) = 1.0;
    singular.at(0, 1) = 2.0;
    singular.at(1, 0) = 2.0;
    singular.at(1, 1) = 4.0;
    expectNear(procalc::MatrixEngine::determinant(singular), 0.0, 1e-12, "singular det");
    expectTrue(procalc::MatrixEngine::rank(singular) == 1, "singular rank");
    expectThrows([&]() { procalc::MatrixEngine::inverse(singular); }, "singular inverse");
    expectThrows([&]() { procalc::MatrixEngine::solve(singular, rhs); }, "singular solve");
    expectThrows([&]() { procalc::MatrixEngine::add(a, rect); }, "add mismatch");
    expectThrows([&]() { procalc::MatrixEngine::multiply(rect, a); }, "multiply mismatch");

    expectEqualStr(procalc::MatrixEngine::format(procalc::Matrix(2, 2, 1.0)), "1  1\n1  1", "matrix format");
}

void testComplexEngine() {
    procalc::ComplexEngine ce;
    expectTrue(ce.angleMode() == procalc::AngleMode::Deg, "default deg mode");

    expectComplexNear(ce.evaluate("(3 + 4i) * conj(3 + 4i)"), {25.0, 0.0}, 1e-10, "conjugate product");
    expectComplexNear(ce.evaluate("sqrt(-9)"), {0.0, 3.0}, 1e-10, "sqrt negative");
    expectComplexNear(ce.evaluate("5@90"), {0.0, 5.0}, 1e-10, "polar deg 90");
    expectComplexNear(ce.evaluate("2@-30"), {std::sqrt(3.0), -1.0}, 1e-10, "polar deg -30");
    expectComplexNear(ce.evaluate("exp(i * pi) + 1"), {0.0, 0.0}, 1e-10, "euler identity");
    expectComplexNear(ce.evaluate("j * j"), {-1.0, 0.0}, 1e-10, "j squared");
    expectComplexNear(ce.evaluate("abs(3 + 4i)"), {5.0, 0.0}, 1e-10, "abs");
    expectComplexNear(ce.evaluate("arg(1 + i)"), {45.0, 0.0}, 1e-10, "arg deg");

    expectComplexNear(ce.evaluate("z = 1 + i"), {1.0, 1.0}, 1e-10, "assign z");
    expectComplexNear(ce.evaluate("z^2"), {0.0, 2.0}, 1e-10, "z squared");
    expectComplexNear(ce.evaluate("real(ans) + imag(ans)"), {2.0, 0.0}, 1e-10, "real imag ans");

    ce.setAngleMode(procalc::AngleMode::Rad);
    expectComplexNear(ce.evaluate("arg(i)"), {std::numbers::pi / 2.0, 0.0}, 1e-10, "arg rad");

    expectEqualStr(procalc::ComplexEngine::formatRect({3.0, 4.0}), "3 + 4i", "formatRect 3+4i");
    expectEqualStr(procalc::ComplexEngine::formatRect({0.0, -1.0}), "-i", "formatRect -i");
    expectEqualStr(procalc::ComplexEngine::formatPolar({0.0, 5.0}, procalc::AngleMode::Deg), "5 @ 90 deg", "formatPolar deg");
    expectEqualStr(procalc::ComplexEngine::formatExp({1.0, 0.0}), "1", "formatExp 1");
    expectEqualStr(procalc::ComplexEngine::formatExp({0.0, 0.0}), "0", "formatExp 0");

    ce.clearVariables();
    expectTrue(ce.variables().empty(), "clearVariables empties map");
    expectComplexNear(ce.lastResult(), {0.0, 0.0}, 1e-12, "lastResult reset");

    expectThrows([&]() { ce.evaluate("(1 + i) / 0"); }, "complex div by zero");
    expectThrows([&]() { ce.evaluate("i = 5"); }, "overwrite reserved");
    expectThrows([&]() { ce.evaluate("ln(0)"); }, "ln zero");
}

void testUnitConverter() {
    expectTrue(procalc::UnitConverter::categories().size() == 14, "14 categories");
    expectNear(procalc::UnitConverter::convert(0, 4, 7, 1.0), 3.280839895013123, 1e-9, "m to ft");
    expectNear(procalc::UnitConverter::convert(0, 6, 7, 30.0), 2.5, 1e-9, "in to ft");
    expectNear(procalc::UnitConverter::convert(1, 3, 2, 2.5), 2500.0, 1e-9, "kg to g");
    expectNear(procalc::UnitConverter::convert(2, 0, 1, 100.0), 212.0, 1e-9, "C to F boiling");
    expectNear(procalc::UnitConverter::convert(2, 0, 1, 0.0), 32.0, 1e-9, "C to F freezing");
    expectNear(procalc::UnitConverter::convert(2, 0, 2, -273.15), 0.0, 1e-9, "C to K abs zero");
    expectNear(procalc::UnitConverter::convert(2, 2, 3, 300.0), 540.0, 1e-9, "K to R");
    expectNear(procalc::UnitConverter::convert(7, 5, 6, 1.0), 14.6959487755, 1e-7, "atm to psi");
    expectNear(procalc::UnitConverter::convert(10, 4, 8, 1.0), 0.9313225746, 1e-9, "GB to GiB");
    expectNear(procalc::UnitConverter::convert(10, 1, 0, 1.0), 8.0, 1e-12, "B to bit");
    expectNear(procalc::UnitConverter::convert(11, 0, 1, 180.0), std::numbers::pi, 1e-12, "deg to rad");

    expectEqualStr(procalc::UnitConverter::describeRelation(0, 4, 5), "1 m = 0.001 km", "linear relation");
    expectEqualStr(procalc::UnitConverter::describeRelation(2, 0, 1),
                   "Affine temperature scale conversion via Kelvin",
                   "temperature relation");

    expectThrows([&]() { procalc::UnitConverter::convert(2, 0, 2, -300.0); }, "below absolute zero");
    expectThrows([&]() { procalc::UnitConverter::convert(99, 0, 1, 1.0); }, "invalid category");
}

}

int main() {
    runTest("Scientific Engine", testScientificEngine);
    runTest("Programmer Engine", testProgrammerEngine);
    runTest("Matrix Engine", testMatrixEngine);
    runTest("Complex Engine", testComplexEngine);
    runTest("Unit Converter", testUnitConverter);

    std::cout << "\nSummary: " << gPassed << " passed, " << gFailed << " failed\n";
    return (gFailed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}