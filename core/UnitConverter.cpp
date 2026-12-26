#include "UnitConverter.hpp"
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace procalc {
namespace {

double cleanZero(double v) {
    return (std::abs(v) < 1e-15 || v == 0.0) ? 0.0 : v;
}

double temperatureToKelvin(std::size_t unitIndex, double value) {
    double k = 0.0;
    switch (unitIndex) {
        case 0:
            k = value + 273.15;
            break;
        case 1:
            k = (value - 32.0) * 5.0 / 9.0 + 273.15;
            break;
        case 2:
            k = value;
            break;
        case 3:
            k = value * 5.0 / 9.0;
            break;
        default:
            throw std::out_of_range("Invalid temperature unit index");
    }
    if (k < -1e-9) {
        throw std::domain_error("Temperature cannot be below absolute zero (0 K)");
    }
    return (k < 0.0) ? 0.0 : k;
}

double kelvinToTemperature(std::size_t unitIndex, double kelvin) {
    double out = 0.0;
    switch (unitIndex) {
        case 0:
            out = kelvin - 273.15;
            break;
        case 1:
            out = (kelvin - 273.15) * 9.0 / 5.0 + 32.0;
            break;
        case 2:
            out = kelvin;
            break;
        case 3:
            out = kelvin * 9.0 / 5.0;
            break;
        default:
            throw std::out_of_range("Invalid temperature unit index");
    }
    return (std::abs(out) < 1e-12) ? 0.0 : out;
}

}

const std::vector<UnitCategory>& UnitConverter::categories() {
    static const double g0 = 9.80665;
    static const double lbKg = 0.45359237;
    static const double inM = 0.0254;
    static const double ftM = 0.3048;
    static const double ydM = 0.9144;
    static const double miM = 1609.344;
    static const double usGalL = 3.785411784;
    static const double lbfN = lbKg * g0;
    static const double pi = std::numbers::pi;

    static const std::vector<UnitCategory> kCategories = {
        {
            "Length", false, 4, 7,
            {
                {"Nanometer", "nm", 1e-9},
                {"Micrometer", "um", 1e-6},
                {"Millimeter", "mm", 1e-3},
                {"Centimeter", "cm", 1e-2},
                {"Meter", "m", 1.0},
                {"Kilometer", "km", 1000.0},
                {"Inch", "in", inM},
                {"Foot", "ft", ftM},
                {"Yard", "yd", ydM},
                {"Mile", "mi", miM},
                {"Nautical Mile", "nmi", 1852.0}
            }
        },
        {
            "Mass", false, 3, 6,
            {
                {"Microgram", "ug", 1e-9},
                {"Milligram", "mg", 1e-6},
                {"Gram", "g", 1e-3},
                {"Kilogram", "kg", 1.0},
                {"Metric Ton", "t", 1000.0},
                {"Ounce", "oz", lbKg / 16.0},
                {"Pound", "lb", lbKg},
                {"Stone", "st", lbKg * 14.0}
            }
        },
        {
            "Temperature", true, 0, 1,
            {
                {"Celsius", "C", 1.0},
                {"Fahrenheit", "F", 1.0},
                {"Kelvin", "K", 1.0},
                {"Rankine", "R", 1.0}
            }
        },
        {
            "Time", false, 5, 4,
            {
                {"Nanosecond", "ns", 1e-9},
                {"Microsecond", "us", 1e-6},
                {"Millisecond", "ms", 1e-3},
                {"Second", "s", 1.0},
                {"Minute", "min", 60.0},
                {"Hour", "h", 3600.0},
                {"Day", "d", 86400.0},
                {"Week", "wk", 604800.0}
            }
        },
        {
            "Area", false, 2, 6,
            {
                {"Square Millimeter", "mm^2", 1e-6},
                {"Square Centimeter", "cm^2", 1e-4},
                {"Square Meter", "m^2", 1.0},
                {"Hectare", "ha", 10000.0},
                {"Square Kilometer", "km^2", 1e6},
                {"Square Inch", "in^2", inM * inM},
                {"Square Foot", "ft^2", ftM * ftM},
                {"Square Yard", "yd^2", ydM * ydM},
                {"Acre", "ac", 43560.0 * ftM * ftM},
                {"Square Mile", "mi^2", miM * miM}
            }
        },
        {
            "Volume", false, 2, 10,
            {
                {"Milliliter", "mL", 1e-3},
                {"Cubic Centimeter", "cm^3", 1e-3},
                {"Liter", "L", 1.0},
                {"Cubic Meter", "m^3", 1000.0},
                {"Teaspoon (US)", "tsp", usGalL / 768.0},
                {"Tablespoon (US)", "tbsp", usGalL / 256.0},
                {"Fluid Ounce (US)", "fl oz", usGalL / 128.0},
                {"Cup (US)", "cup", usGalL / 16.0},
                {"Pint (US)", "pt", usGalL / 8.0},
                {"Quart (US)", "qt", usGalL / 4.0},
                {"Gallon (US)", "gal", usGalL},
                {"Gallon (UK)", "gal (UK)", 4.54609}
            }
        },
        {
            "Speed", false, 1, 2,
            {
                {"Meter per Second", "m/s", 1.0},
                {"Kilometer per Hour", "km/h", 1.0 / 3.6},
                {"Mile per Hour", "mph", miM / 3600.0},
                {"Foot per Second", "ft/s", ftM},
                {"Knot", "kn", 1852.0 / 3600.0},
                {"Mach (Sea Level)", "Mach", 340.29}
            }
        },
        {
            "Pressure", false, 3, 6,
            {
                {"Pascal", "Pa", 1.0},
                {"Kilopascal", "kPa", 1000.0},
                {"Megapascal", "MPa", 1e6},
                {"Bar", "bar", 1e5},
                {"Millibar", "mbar", 100.0},
                {"Atmosphere", "atm", 101325.0},
                {"PSI", "psi", lbfN / (inM * inM)},
                {"mmHg", "mmHg", 133.322387415},
                {"Torr", "torr", 101325.0 / 760.0}
            }
        },
        {
            "Energy", false, 6, 2,
            {
                {"Joule", "J", 1.0},
                {"Kilojoule", "kJ", 1000.0},
                {"Megajoule", "MJ", 1e6},
                {"Calorie", "cal", 4.184},
                {"Kilocalorie", "kcal", 4184.0},
                {"Watt-hour", "Wh", 3600.0},
                {"Kilowatt-hour", "kWh", 3.6e6},
                {"BTU (IT)", "BTU", 1055.05585262},
                {"Electronvolt", "eV", 1.602176634e-19},
                {"Foot-pound", "ft-lbf", lbfN * ftM}
            }
        },
        {
            "Power", false, 1, 3,
            {
                {"Watt", "W", 1.0},
                {"Kilowatt", "kW", 1000.0},
                {"Megawatt", "MW", 1e6},
                {"Horsepower (Mech)", "hp", lbfN * ftM * 550.0},
                {"BTU per Hour", "BTU/h", 1055.05585262 / 3600.0},
                {"Calorie per Second", "cal/s", 4.184}
            }
        },
        {
            "Data", false, 4, 8,
            {
                {"Bit", "bit", 0.125},
                {"Byte", "B", 1.0},
                {"Kilobyte (SI)", "KB", 1e3},
                {"Megabyte (SI)", "MB", 1e6},
                {"Gigabyte (SI)", "GB", 1e9},
                {"Terabyte (SI)", "TB", 1e12},
                {"Kibibyte (Binary)", "KiB", 1024.0},
                {"Mebibyte (Binary)", "MiB", 1024.0 * 1024.0},
                {"Gibibyte (Binary)", "GiB", 1024.0 * 1024.0 * 1024.0},
                {"Tebibyte (Binary)", "TiB", 1024.0 * 1024.0 * 1024.0 * 1024.0}
            }
        },
        {
            "Angle", false, 0, 1,
            {
                {"Degree", "deg", pi / 180.0},
                {"Radian", "rad", 1.0},
                {"Gradian", "grad", pi / 200.0},
                {"Turn", "turn", 2.0 * pi},
                {"Arcminute", "arcmin", pi / (180.0 * 60.0)},
                {"Arcsecond", "arcsec", pi / (180.0 * 3600.0)}
            }
        },
        {
            "Force", false, 0, 3,
            {
                {"Newton", "N", 1.0},
                {"Kilonewton", "kN", 1000.0},
                {"Dyne", "dyn", 1e-5},
                {"Pound-force", "lbf", lbfN},
                {"Kilogram-force", "kgf", g0}
            }
        },
        {
            "Frequency", false, 2, 1,
            {
                {"Hertz", "Hz", 1.0},
                {"Kilohertz", "kHz", 1e3},
                {"Megahertz", "MHz", 1e6},
                {"Gigahertz", "GHz", 1e9},
                {"Revolutions per Min", "rpm", 1.0 / 60.0}
            }
        }
    };

    return kCategories;
}

double UnitConverter::convert(std::size_t categoryIndex,
                              std::size_t fromIndex,
                              std::size_t toIndex,
                              double value) {
    const auto& cats = categories();
    if (categoryIndex >= cats.size()) {
        throw std::out_of_range("Invalid unit category");
    }
    const UnitCategory& cat = cats[categoryIndex];
    if (fromIndex >= cat.units.size() || toIndex >= cat.units.size()) {
        throw std::out_of_range("Invalid unit selection");
    }
    if (!std::isfinite(value)) {
        throw std::invalid_argument("Input value must be finite");
    }

    double result = 0.0;
    if (cat.isTemperature) {
        const double kelvin = temperatureToKelvin(fromIndex, value);
        result = kelvinToTemperature(toIndex, kelvin);
    } else if (fromIndex == toIndex) {
        result = value;
    } else {
        const double baseValue = value * cat.units[fromIndex].toBase;
        result = baseValue / cat.units[toIndex].toBase;
    }

    if (!std::isfinite(result)) {
        throw std::overflow_error("Conversion result is out of range");
    }
    return cleanZero(result);
}

std::string UnitConverter::describeRelation(std::size_t categoryIndex,
                                            std::size_t fromIndex,
                                            std::size_t toIndex,
                                            int precision) {
    const auto& cats = categories();
    if (categoryIndex >= cats.size()) {
        return "";
    }
    const UnitCategory& cat = cats[categoryIndex];
    if (fromIndex >= cat.units.size() || toIndex >= cat.units.size()) {
        return "";
    }
    if (cat.isTemperature) {
        return "Affine temperature scale conversion via Kelvin";
    }
    const double factor = convert(categoryIndex, fromIndex, toIndex, 1.0);
    return "1 " + cat.units[fromIndex].symbol + " = " + formatValue(factor, precision) + " " + cat.units[toIndex].symbol;
}

std::string UnitConverter::formatValue(double value, int precision) {
    std::ostringstream oss;
    oss << std::setprecision(precision) << cleanZero(value);
    return oss.str();
}

}