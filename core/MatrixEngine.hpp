#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace procalc {

struct Matrix {
    std::size_t rows = 0;
    std::size_t cols = 0;
    std::vector<double> data;

    Matrix() = default;
    Matrix(std::size_t r, std::size_t c, double fill = 0.0);

    double& at(std::size_t r, std::size_t c);
    double at(std::size_t r, std::size_t c) const;
};

class MatrixEngine {
public:
    static Matrix identity(std::size_t n);
    static Matrix add(const Matrix& a, const Matrix& b);
    static Matrix subtract(const Matrix& a, const Matrix& b);
    static Matrix multiply(const Matrix& a, const Matrix& b);
    static Matrix scale(const Matrix& a, double scalar);
    static Matrix transpose(const Matrix& a);
    static Matrix power(const Matrix& a, int exponent);
    static double trace(const Matrix& a);
    static double determinant(const Matrix& a);
    static int rank(const Matrix& a);
    static Matrix inverse(const Matrix& a);
    static Matrix solve(const Matrix& a, const Matrix& b);
    static std::string format(const Matrix& m, int precision = 6);
};

}