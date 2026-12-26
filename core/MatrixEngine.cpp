#include "MatrixEngine.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace procalc {
namespace {

double cleanZero(double v) {
    return (v == 0.0) ? 0.0 : v;
}

double cleanTolerance(double v) {
    return (std::abs(v) < 1e-12) ? 0.0 : v;
}

void requireNonEmpty(const Matrix& m, const std::string& label) {
    if (m.rows == 0 || m.cols == 0 || m.data.size() != m.rows * m.cols) {
        throw std::invalid_argument(label + " must not be empty");
    }
}

void requireSquare(const Matrix& m, const std::string& label) {
    requireNonEmpty(m, label);
    if (m.rows != m.cols) {
        throw std::invalid_argument(label + " must be a square matrix");
    }
}

void requireSameSize(const Matrix& a, const Matrix& b) {
    requireNonEmpty(a, "Matrix A");
    requireNonEmpty(b, "Matrix B");
    if (a.rows != b.rows || a.cols != b.cols) {
        throw std::invalid_argument("Matrices must have identical dimensions");
    }
}

double maxAbsEntry(const Matrix& m) {
    double maxVal = 0.0;
    for (double v : m.data) {
        maxVal = std::max(maxVal, std::abs(v));
    }
    return maxVal;
}

void swapRows(Matrix& m, std::size_t r1, std::size_t r2) {
    if (r1 == r2) {
        return;
    }
    for (std::size_t c = 0; c < m.cols; ++c) {
        std::swap(m.at(r1, c), m.at(r2, c));
    }
}

Matrix gaussJordanSolve(const Matrix& a, const Matrix& b, const char* singularMessage) {
    requireSquare(a, "Matrix A");
    requireNonEmpty(b, "Matrix B");
    if (a.rows != b.rows) {
        throw std::invalid_argument("Matrix B must have the same number of rows as Matrix A");
    }

    const std::size_t n = a.rows;
    const std::size_t rhsCols = b.cols;
    const std::size_t totalCols = n + rhsCols;

    Matrix aug(n, totalCols, 0.0);
    for (std::size_t r = 0; r < n; ++r) {
        for (std::size_t c = 0; c < n; ++c) {
            aug.at(r, c) = a.at(r, c);
        }
        for (std::size_t c = 0; c < rhsCols; ++c) {
            aug.at(r, n + c) = b.at(r, c);
        }
    }

    const double eps = 1e-12 * std::max(1.0, maxAbsEntry(a));

    for (std::size_t col = 0; col < n; ++col) {
        std::size_t pivotRow = col;
        double best = std::abs(aug.at(col, col));
        for (std::size_t r = col + 1; r < n; ++r) {
            const double val = std::abs(aug.at(r, col));
            if (val > best) {
                best = val;
                pivotRow = r;
            }
        }
        if (best < eps) {
            throw std::runtime_error(singularMessage);
        }

        swapRows(aug, col, pivotRow);

        const double pivot = aug.at(col, col);
        for (std::size_t c = col; c < totalCols; ++c) {
            aug.at(col, c) /= pivot;
        }

        for (std::size_t r = 0; r < n; ++r) {
            if (r == col) {
                continue;
            }
            const double factor = aug.at(r, col);
            if (factor == 0.0) {
                continue;
            }
            for (std::size_t c = col; c < totalCols; ++c) {
                aug.at(r, c) -= factor * aug.at(col, c);
            }
        }
    }

    Matrix out(n, rhsCols, 0.0);
    for (std::size_t r = 0; r < n; ++r) {
        for (std::size_t c = 0; c < rhsCols; ++c) {
            out.at(r, c) = cleanTolerance(aug.at(r, n + c));
        }
    }
    return out;
}

}

Matrix::Matrix(std::size_t r, std::size_t c, double fill)
    : rows(r), cols(c), data(r * c, fill) {}

double& Matrix::at(std::size_t r, std::size_t c) {
    if (r >= rows || c >= cols) {
        throw std::out_of_range("Matrix index out of range");
    }
    return data[r * cols + c];
}

double Matrix::at(std::size_t r, std::size_t c) const {
    if (r >= rows || c >= cols) {
        throw std::out_of_range("Matrix index out of range");
    }
    return data[r * cols + c];
}

Matrix MatrixEngine::identity(std::size_t n) {
    if (n == 0) {
        throw std::invalid_argument("Identity matrix size must be positive");
    }
    Matrix out(n, n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        out.at(i, i) = 1.0;
    }
    return out;
}

Matrix MatrixEngine::add(const Matrix& a, const Matrix& b) {
    requireSameSize(a, b);
    Matrix out(a.rows, a.cols, 0.0);
    for (std::size_t i = 0; i < a.data.size(); ++i) {
        out.data[i] = cleanZero(a.data[i] + b.data[i]);
    }
    return out;
}

Matrix MatrixEngine::subtract(const Matrix& a, const Matrix& b) {
    requireSameSize(a, b);
    Matrix out(a.rows, a.cols, 0.0);
    for (std::size_t i = 0; i < a.data.size(); ++i) {
        out.data[i] = cleanZero(a.data[i] - b.data[i]);
    }
    return out;
}

Matrix MatrixEngine::multiply(const Matrix& a, const Matrix& b) {
    requireNonEmpty(a, "Matrix A");
    requireNonEmpty(b, "Matrix B");
    if (a.cols != b.rows) {
        throw std::invalid_argument("Columns of A must match rows of B");
    }
    Matrix out(a.rows, b.cols, 0.0);
    for (std::size_t r = 0; r < a.rows; ++r) {
        for (std::size_t k = 0; k < a.cols; ++k) {
            const double aik = a.at(r, k);
            for (std::size_t c = 0; c < b.cols; ++c) {
                out.at(r, c) += aik * b.at(k, c);
            }
        }
    }
    for (double& v : out.data) {
        v = cleanZero(v);
    }
    return out;
}

Matrix MatrixEngine::scale(const Matrix& a, double scalar) {
    requireNonEmpty(a, "Matrix A");
    Matrix out(a.rows, a.cols, 0.0);
    for (std::size_t i = 0; i < a.data.size(); ++i) {
        out.data[i] = cleanZero(a.data[i] * scalar);
    }
    return out;
}

Matrix MatrixEngine::transpose(const Matrix& a) {
    requireNonEmpty(a, "Matrix");
    Matrix out(a.cols, a.rows, 0.0);
    for (std::size_t r = 0; r < a.rows; ++r) {
        for (std::size_t c = 0; c < a.cols; ++c) {
            out.at(c, r) = cleanZero(a.at(r, c));
        }
    }
    return out;
}

Matrix MatrixEngine::power(const Matrix& a, int exponent) {
    requireSquare(a, "Matrix A");
    if (exponent == 0) {
        return identity(a.rows);
    }
    Matrix base = a;
    long long exp = exponent;
    if (exp < 0) {
        base = inverse(a);
        exp = -exp;
    }
    Matrix result = identity(a.rows);
    while (exp > 0) {
        if ((exp & 1LL) != 0LL) {
            result = multiply(result, base);
        }
        exp >>= 1;
        if (exp > 0) {
            base = multiply(base, base);
        }
    }
    for (double& v : result.data) {
        v = cleanTolerance(v);
    }
    return result;
}

double MatrixEngine::trace(const Matrix& a) {
    requireSquare(a, "Matrix A");
    double sum = 0.0;
    for (std::size_t i = 0; i < a.rows; ++i) {
        sum += a.at(i, i);
    }
    return cleanZero(sum);
}

double MatrixEngine::determinant(const Matrix& a) {
    requireSquare(a, "Matrix A");
    const std::size_t n = a.rows;
    Matrix m = a;
    const double eps = 1e-12 * std::max(1.0, maxAbsEntry(a));
    double det = 1.0;
    int sign = 1;

    for (std::size_t col = 0; col < n; ++col) {
        std::size_t pivotRow = col;
        double best = std::abs(m.at(col, col));
        for (std::size_t r = col + 1; r < n; ++r) {
            const double val = std::abs(m.at(r, col));
            if (val > best) {
                best = val;
                pivotRow = r;
            }
        }
        if (best < eps) {
            return 0.0;
        }
        if (pivotRow != col) {
            swapRows(m, col, pivotRow);
            sign = -sign;
        }
        const double pivot = m.at(col, col);
        det *= pivot;
        for (std::size_t r = col + 1; r < n; ++r) {
            const double factor = m.at(r, col) / pivot;
            for (std::size_t c = col; c < n; ++c) {
                m.at(r, c) -= factor * m.at(col, c);
            }
        }
    }
    return cleanTolerance(det * static_cast<double>(sign));
}

int MatrixEngine::rank(const Matrix& a) {
    requireNonEmpty(a, "Matrix A");
    Matrix m = a;
    const double eps = 1e-10 * std::max(1.0, maxAbsEntry(a));
    std::size_t pivotRowIndex = 0;

    for (std::size_t col = 0; col < m.cols && pivotRowIndex < m.rows; ++col) {
        std::size_t bestRow = pivotRowIndex;
        double bestVal = std::abs(m.at(pivotRowIndex, col));
        for (std::size_t r = pivotRowIndex + 1; r < m.rows; ++r) {
            const double val = std::abs(m.at(r, col));
            if (val > bestVal) {
                bestVal = val;
                bestRow = r;
            }
        }
        if (bestVal < eps) {
            continue;
        }
        swapRows(m, pivotRowIndex, bestRow);
        const double pivot = m.at(pivotRowIndex, col);
        for (std::size_t r = pivotRowIndex + 1; r < m.rows; ++r) {
            const double factor = m.at(r, col) / pivot;
            for (std::size_t c = col; c < m.cols; ++c) {
                m.at(r, c) -= factor * m.at(pivotRowIndex, c);
            }
        }
        ++pivotRowIndex;
    }

    return static_cast<int>(pivotRowIndex);
}

Matrix MatrixEngine::inverse(const Matrix& a) {
    requireSquare(a, "Matrix A");
    return gaussJordanSolve(a, identity(a.rows), "Matrix A is singular and cannot be inverted");
}

Matrix MatrixEngine::solve(const Matrix& a, const Matrix& b) {
    return gaussJordanSolve(a, b, "Matrix A is singular; system has no unique solution");
}

std::string MatrixEngine::format(const Matrix& m, int precision) {
    if (m.rows == 0 || m.cols == 0) {
        return "";
    }
    std::vector<std::string> cells(m.rows * m.cols);
    std::vector<std::size_t> colWidths(m.cols, 0);

    for (std::size_t r = 0; r < m.rows; ++r) {
        for (std::size_t c = 0; c < m.cols; ++c) {
            std::ostringstream cellStream;
            cellStream << std::setprecision(precision) << cleanTolerance(m.at(r, c));
            std::string s = cellStream.str();
            colWidths[c] = std::max(colWidths[c], s.size());
            cells[r * m.cols + c] = std::move(s);
        }
    }

    std::ostringstream out;
    for (std::size_t r = 0; r < m.rows; ++r) {
        if (r > 0) {
            out << '\n';
        }
        for (std::size_t c = 0; c < m.cols; ++c) {
            if (c > 0) {
                out << "  ";
            }
            out << std::setw(static_cast<int>(colWidths[c])) << cells[r * m.cols + c];
        }
    }
    return out.str();
}

}