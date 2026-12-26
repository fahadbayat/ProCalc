#pragma once
#include <string>
#include <unordered_map>

namespace procalc {

enum class AngleMode {
    Deg,
    Rad
};

class Engine {
public:
    Engine() = default;

    double evaluate(const std::string& expr);

    void setAngleMode(AngleMode mode);
    AngleMode angleMode() const;

    void setVariable(const std::string& name, double value) {
        std::string key = name;
        for (char& ch : key) {
            if (ch >= 'A' && ch <= 'Z') {
                ch = static_cast<char>(ch - 'A' + 'a');
            }
        }
        vars_[key] = value;
    }

    double lastResult() const;
    void clearVariables();
    const std::unordered_map<std::string, double>& variables() const { return vars_; }

private:
    AngleMode angleMode_ = AngleMode::Deg;
    double lastResult_ = 0.0;
    std::unordered_map<std::string, double> vars_;
};

}