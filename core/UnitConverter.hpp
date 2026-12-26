#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace procalc {

struct UnitDef {
    std::string name;
    std::string symbol;
    double toBase = 1.0;
};

struct UnitCategory {
    std::string name;
    bool isTemperature = false;
    std::size_t defaultFrom = 0;
    std::size_t defaultTo = 1;
    std::vector<UnitDef> units;
};

class UnitConverter {
public:
    static const std::vector<UnitCategory>& categories();
    static double convert(std::size_t categoryIndex,
                          std::size_t fromIndex,
                          std::size_t toIndex,
                          double value);
    static std::string describeRelation(std::size_t categoryIndex,
                                        std::size_t fromIndex,
                                        std::size_t toIndex,
                                        int precision = 10);
    static std::string formatValue(double value, int precision = 10);
};

}