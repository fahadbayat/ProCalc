#pragma once
#include <complex>
#include <string>
#include <unordered_map>
#include "core/Engine.hpp"

namespace procalc {

using Complex = std::complex<double>;

enum class ComplexFormat {
    Rect,
    Polar,
    Exp
};

class ComplexEngine {
public:
    ComplexEngine() = default;

    Complex evaluate(const std::string& expr);

    void setAngleMode(AngleMode mode);
    AngleMode angleMode() const;

    Complex lastResult() const;
    void clearVariables();
    const std::unordered_map<std::string, Complex>& variables() const { return vars_; }

    static std::string format(const Complex& z, ComplexFormat fmt, AngleMode mode, int precision = 10);
    static std::string formatRect(const Complex& z, int precision = 10);
    static std::string formatPolar(const Complex& z, AngleMode mode, int precision = 10);
    static std::string formatExp(const Complex& z, int precision = 10);
    static std::string formatReal(double value, int precision = 10);

private:
    AngleMode angleMode_ = AngleMode::Deg;
    Complex lastResult_{0.0, 0.0};
    std::unordered_map<std::string, Complex> vars_;
};

}