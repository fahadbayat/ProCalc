#include "Engine.hpp"
#include <sstream>
#include <stdexcept>

namespace procalc {

double Engine::evaluate(const std::string& expr) const {
    std::istringstream in(expr);
    double a = 0.0;
    double b = 0.0;
    char op = '\0';

    if (!(in >> a)) {
        throw std::invalid_argument("Expression must start with a number");
    }
    if (!(in >> op)) {
        return a;
    }
    if (!(in >> b)) {
        throw std::invalid_argument("Missing second operand");
    }

    char extra = '\0';
    if (in >> extra) {
        throw std::invalid_argument("Single operation only in v0.1.0 (e.g. 12 + 5)");
    }

    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/':
            if (b == 0.0) {
                throw std::invalid_argument("Division by zero");
            }
            return a / b;
        default:
            throw std::invalid_argument("Unsupported operator");
    }
}

} 