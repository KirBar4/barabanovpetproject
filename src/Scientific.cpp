#include <limits>
#include <stdexcept>

#include "Scientific.hpp"

// ВАЖНО: <cmath> здесь намеренно не подключается - по требованиям
// все функции реализованы самостоятельно.

namespace scientific {

    namespace {

        // ---------------------------------------------------------------------------
        // Константы
        // ---------------------------------------------------------------------------
        constexpr double kPi = 3.14159265358979323846;
        constexpr double kHalfPi = kPi / 2.0;
        constexpr double kLn2 = 0.693147180559945309417;
        constexpr double kSqrt2 = 1.41421356237309504880;
        constexpr double kMaxDouble = std::numeric_limits<double>::max();

        // Если |sin| или |cos| меньше порога, считаем его нулём (tg / ctg не определены).
        // Нужен, потому что в радианах cos(pi/2) на double не равен нулю точно.
        constexpr double kTrigEpsilon = 1e-12;

        // Границы допустимых углов: дальше приведение к периоду теряет точность
        // (радианы) или выходит за диапазон long long (градусы).
        constexpr double kMaxRadians = 1e8;
        constexpr double kMaxDegrees = 1e15;

        // Показатели степени по модулю меньше этого значения проверяются на "целость".
        constexpr double kMaxIntegerExponent = 1e18;

        // exp(y) переполняется при y > ln(DBL_MAX) и обращается в 0 при y < ~-745.2
        constexpr double kExpOverflowArg = 709.782712893384;
        constexpr double kExpUnderflowArg = -745.2;

        // ---------------------------------------------------------------------------
        // Вспомогательные функции
        // ---------------------------------------------------------------------------

        bool isFinite(double x) {
            return x == x && x >= -kMaxDouble && x <= kMaxDouble;  // x == x отсекает NaN
        }

        double absValue(double x) { return x < 0.0 ? -x : x; }

        void requireFinite(double x) {
            if (!isFinite(x)) {
                throw std::invalid_argument("Argument is not a finite number");
            }
        }

        double checkedResult(double r) {
            if (!isFinite(r)) {
                throw std::overflow_error("Result is out of range");
            }
            return r;
        }

        /// Округление до ближайшего целого (половинки - от нуля).
        long long roundToInteger(double v) {
            return static_cast<long long>(v < 0.0 ? v - 0.5 : v + 0.5);
        }

        bool isIntegral(double x) {
            return x > -kMaxIntegerExponent && x < kMaxIntegerExponent &&
                x == static_cast<double>(static_cast<long long>(x));
        }

        // ---------------------------------------------------------------------------
        // exp и ln (нужны только для дробных степеней, наружу не выставляются)
        // ---------------------------------------------------------------------------

        /// Натуральный логарифм, x > 0 и конечно.
        /// x = m * 2^k, m в [sqrt(1/2), sqrt(2)); ln(m) = 2 * atanh((m-1)/(m+1)).
        double lnPositive(double x) {
            int k = 0;
            while (x >= kSqrt2) {
                x *= 0.5;
                ++k;
            }
            while (x < 1.0 / kSqrt2) {
                x *= 2.0;
                --k;
            }

            const double z = (x - 1.0) / (x + 1.0);  // |z| <= 0.1716
            const double z2 = z * z;
            double term = z;
            double sum = 0.0;
            for (int n = 0; n < 14; ++n) {
                sum += term / static_cast<double>(2 * n + 1);
                term *= z2;
            }
            return 2.0 * sum + static_cast<double>(k) * kLn2;
        }

        /// Экспонента. y = k*ln2 + r, |r| <= ln2/2; e^y = e^r * 2^k.
        double expValue(double y) {
            if (y > kExpOverflowArg) {
                throw std::overflow_error("Result is out of range");
            }
            if (y < kExpUnderflowArg) {
                return 0.0;
            }

            const long long k = roundToInteger(y / kLn2);
            const double r = y - static_cast<double>(k) * kLn2;

            double term = 1.0;
            double sum = 1.0;
            for (int n = 1; n <= 20; ++n) {
                term *= r / static_cast<double>(n);
                sum += term;
            }

            for (long long i = 0; i < k; ++i) sum *= 2.0;
            for (long long i = 0; i > k; --i) sum *= 0.5;
            return checkedResult(sum);
        }

        // ---------------------------------------------------------------------------
        // Степень
        // ---------------------------------------------------------------------------

        /// Целая степень быстрым возведением (за O(log n) умножений).
        double powInteger(double base, long long n) {
            if (n == 0) {
                return 1.0;  // включая 0^0
            }
            if (base == 0.0) {
                if (n < 0) {
                    throw std::invalid_argument("Zero cannot be raised to a negative power");
                }
                return 0.0;
            }

            const bool negative = n < 0;
            unsigned long long m = negative ? static_cast<unsigned long long>(-n)
                : static_cast<unsigned long long>(n);
            double result = 1.0;
            double b = base;
            while (m != 0) {
                if (m & 1ULL) result *= b;
                m >>= 1;
                if (m != 0) b *= b;
                if (!isFinite(result) || !isFinite(b)) {
                    if (negative) return 0.0;  // 1 / (огромное число) -> 0
                    throw std::overflow_error("Result is out of range");
                }
            }

            if (negative) {
                if (result == 0.0) {  // 1 / 0: исходная степень не помещается в double
                    throw std::overflow_error("Result is out of range");
                }
                return checkedResult(1.0 / result);
            }
            return result;
        }

        // ---------------------------------------------------------------------------
        // Корни
        // ---------------------------------------------------------------------------

        /// Квадратный корень, x > 0 и конечно (метод Ньютона).
        double squareRoot(double x) {
            // x = m * 4^k, m в [1, 4)  =>  sqrt(x) = sqrt(m) * 2^k (умножения на 4 и 2 точные).
            int k = 0;
            while (x >= 4.0) {
                x *= 0.25;
                ++k;
            }
            while (x < 1.0) {
                x *= 4.0;
                --k;
            }

            // Метод Ньютона: g = (g + m/g) / 2. Для m в [1, 4) хватает нескольких итераций.
            const double m = x;
            double g = 2.0;
            for (int i = 0; i < 60; ++i) {
                const double next = 0.5 * (g + m / g);
                if (next == g) break;
                g = next;
            }

            for (; k > 0; --k) g *= 2.0;
            for (; k < 0; ++k) g *= 0.5;
            return g;
        }

        /// Корень n-й степени, x > 0 и конечно, n >= 3.
        /// Первое приближение exp(ln(x) / n) (точность ~1e-13) уточняется методом Ньютона
        /// для уравнения g^n = x: g = g - (g - x / g^(n-1)) / n.
        double nthRootPositive(double x, long long n) {
            const double dn = static_cast<double>(n);
            double g = expValue(lnPositive(x) / dn);

            try {
                for (int i = 0; i < 3; ++i) {
                    const double p = powInteger(g, n - 1);
                    const double next = g - (g - x / p) / dn;
                    if (!isFinite(next) || next <= 0.0) break;
                    g = next;
                }
            }
            catch (const std::overflow_error&) {
                // остаёмся с текущим приближением
            }

            // Точная целая степень (27 = 3^3, 1024 = 2^10): возвращаем целое без хвоста погрешности.
            const double r = static_cast<double>(roundToInteger(g));
            if (r >= 1.0 && r <= 1e15 && absValue(g - r) <= 1e-9 * r) {
                try {
                    if (powInteger(r, n) == x) {
                        return r;
                    }
                }
                catch (const std::overflow_error&) {
                    // r^n не поместилось в double - значит, x не равен r^n
                }
            }
            return g;
        }

        // ---------------------------------------------------------------------------
        // Тригонометрия
        // ---------------------------------------------------------------------------

        struct SinCos {
            double sin;
            double cos;
        };

        /// sin и cos для малого угла |r| <= pi/4 рядом Тейлора.
        SinCos sinCosSmall(double r) {
            const double r2 = r * r;

            double sinTerm = r;
            double sinSum = r;
            double cosTerm = 1.0;
            double cosSum = 1.0;
            for (int n = 1; n <= 10; ++n) {
                const double a = static_cast<double>(2 * n);
                cosTerm *= -r2 / ((a - 1.0) * a);
                cosSum += cosTerm;
                sinTerm *= -r2 / (a * (a + 1.0));
                sinSum += sinTerm;
            }
            return { sinSum, cosSum };
        }

        /// Угол x = r + q * (pi/2): поворачиваем (sin r, cos r) на q четвертей.
        SinCos applyQuadrant(SinCos v, long long q) {
            switch (((q % 4) + 4) % 4) {
            case 0: return { v.sin, v.cos };
            case 1: return { v.cos, -v.sin };
            case 2: return { -v.sin, -v.cos };
            default: return { -v.cos, v.sin };
            }
        }

        /// Считает sin и cos угла в заданных единицах.
        SinCos sinCos(double angle, AngleUnit unit) {
            requireFinite(angle);

            SinCos result{};
            if (unit == AngleUnit::Degrees) {
                if (absValue(angle) > kMaxDegrees) {
                    throw std::invalid_argument("Angle is too large");
                }
                // Приводим к [0, 360): здесь вычитание целого числа периодов точное.
                double d = angle - 360.0 * static_cast<double>(static_cast<long long>(angle / 360.0));
                if (d < 0.0) d += 360.0;
                if (d >= 360.0) d -= 360.0;

                // Ближайшая четверть и остаток в [-45°, 45°]: углы 0, 90, 180, 270 дают ровно 0.
                const long long q = roundToInteger(d / 90.0);
                const double rest = d - 90.0 * static_cast<double>(q);
                result = applyQuadrant(sinCosSmall(rest * kPi / 180.0), q);
            }
            else {
                if (absValue(angle) > kMaxRadians) {
                    throw std::invalid_argument("Angle is too large");
                }
                const long long q = roundToInteger(angle / kHalfPi);
                const double rest = angle - static_cast<double>(q) * kHalfPi;
                result = applyQuadrant(sinCosSmall(rest), q);
            }

            // "+ 0.0" превращает -0.0 в 0.0, чтобы не печаталось "-0".
            result.sin += 0.0;
            result.cos += 0.0;
            return result;
        }

    }  // namespace

    // ---------------------------------------------------------------------------
    // Арифметика
    // ---------------------------------------------------------------------------

    double add(double a, double b) {
        requireFinite(a);
        requireFinite(b);
        return checkedResult(a + b);
    }

    double subtract(double a, double b) {
        requireFinite(a);
        requireFinite(b);
        return checkedResult(a - b);
    }

    double multiply(double a, double b) {
        requireFinite(a);
        requireFinite(b);
        return checkedResult(a * b);
    }

    double divide(double a, double b) {
        requireFinite(a);
        requireFinite(b);
        if (b == 0.0) {
            throw std::invalid_argument("Division by zero");
        }
        return checkedResult(a / b);
    }

    double power(double base, double exponent) {
        requireFinite(base);
        requireFinite(exponent);

        if (isIntegral(exponent)) {
            return powInteger(base, static_cast<long long>(exponent));
        }
        if (exponent == 0.5) {
            return sqrt(base);
        }
        if (base < 0.0) {
            throw std::invalid_argument("Negative base with a fractional exponent");
        }
        if (base == 0.0) {
            if (exponent < 0.0) {
                throw std::invalid_argument("Zero cannot be raised to a negative power");
            }
            return 0.0;
        }
        return expValue(exponent * lnPositive(base));
    }

    double sqrt(double x, double n) {
        requireFinite(x);
        requireFinite(n);
        if (n < 1.0 || !isIntegral(n)) {
            throw std::invalid_argument("Root degree must be a natural number");
        }

        const long long degree = static_cast<long long>(n);
        if (x == 0.0) {
            return 0.0;
        }
        if (degree == 1) {
            return x;
        }

        if (x < 0.0) {
            if (degree % 2 == 0) {
                throw std::invalid_argument("Even-degree root of a negative number");
            }
            return -nthRootPositive(-x, degree);  // нечётный корень: ∛(-8) = -2
        }

        return degree == 2 ? squareRoot(x) : nthRootPositive(x, degree);
    }

    // ---------------------------------------------------------------------------
    // Тригонометрия
    // ---------------------------------------------------------------------------

    double sin(double angle, AngleUnit unit) { return sinCos(angle, unit).sin; }

    double cos(double angle, AngleUnit unit) { return sinCos(angle, unit).cos; }

    double tg(double angle, AngleUnit unit) {
        const SinCos v = sinCos(angle, unit);
        if (absValue(v.cos) < kTrigEpsilon) {
            throw std::invalid_argument("Tangent is undefined for this angle (cos = 0)");
        }
        return v.sin / v.cos;
    }

    double ctg(double angle, AngleUnit unit) {
        const SinCos v = sinCos(angle, unit);
        if (absValue(v.sin) < kTrigEpsilon) {
            throw std::invalid_argument("Cotangent is undefined for this angle (sin = 0)");
        }
        return v.cos / v.sin;
    }

}  // namespace scientific