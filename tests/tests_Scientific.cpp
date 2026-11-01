#include <gtest/gtest.h>

#include <cmath>  // только как эталон для сравнения в тестах
#include <limits>
#include <stdexcept>

#include "Scientific.hpp"

using scientific::AngleUnit;

namespace {
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kEps = 1e-12;
    constexpr double kInf = std::numeric_limits<double>::infinity();
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kMax = std::numeric_limits<double>::max();

    /// Сравнение с относительной погрешностью.
    void expectRelNear(double actual, double expected, double rel) {
        EXPECT_NEAR(actual, expected, std::fabs(expected) * rel) << "expected " << expected;
    }
}  // namespace

// ============================================================================
// Арифметика
// ============================================================================

TEST(ScientificArithmetic, Add) {
    EXPECT_DOUBLE_EQ(scientific::add(2, 3), 5);
    EXPECT_DOUBLE_EQ(scientific::add(-2, 3), 1);
    EXPECT_DOUBLE_EQ(scientific::add(0.5, 0.25), 0.75);
}

TEST(ScientificArithmetic, Subtract) {
    EXPECT_DOUBLE_EQ(scientific::subtract(5, 3), 2);
    EXPECT_DOUBLE_EQ(scientific::subtract(3, 5), -2);
}

TEST(ScientificArithmetic, Multiply) {
    EXPECT_DOUBLE_EQ(scientific::multiply(4, 2.5), 10);
    EXPECT_DOUBLE_EQ(scientific::multiply(-4, 2), -8);
    EXPECT_DOUBLE_EQ(scientific::multiply(0, 123), 0);
}

TEST(ScientificArithmetic, Divide) {
    EXPECT_DOUBLE_EQ(scientific::divide(10, 4), 2.5);
    EXPECT_DOUBLE_EQ(scientific::divide(-9, 3), -3);
    EXPECT_DOUBLE_EQ(scientific::divide(0, 5), 0);
}

TEST(ScientificArithmetic, DivideByZeroThrows) {
    EXPECT_THROW(scientific::divide(1, 0), std::invalid_argument);
    EXPECT_THROW(scientific::divide(0, 0), std::invalid_argument);
}

TEST(ScientificArithmetic, OverflowThrows) {
    EXPECT_THROW(scientific::add(kMax, kMax), std::overflow_error);
    EXPECT_THROW(scientific::subtract(-kMax, kMax), std::overflow_error);
    EXPECT_THROW(scientific::multiply(kMax, 2), std::overflow_error);
    EXPECT_THROW(scientific::divide(kMax, 0.5), std::overflow_error);
}

TEST(ScientificArithmetic, NonFiniteInputThrows) {
    EXPECT_THROW(scientific::add(kInf, 1), std::invalid_argument);
    EXPECT_THROW(scientific::multiply(1, kNaN), std::invalid_argument);
    EXPECT_THROW(scientific::divide(kNaN, 1), std::invalid_argument);
}

// ============================================================================
// sqrt
// ============================================================================

TEST(ScientificSqrt, KnownValues) {
    EXPECT_DOUBLE_EQ(scientific::sqrt(0), 0);
    EXPECT_DOUBLE_EQ(scientific::sqrt(1), 1);
    EXPECT_DOUBLE_EQ(scientific::sqrt(4), 2);
    EXPECT_DOUBLE_EQ(scientific::sqrt(16), 4);
    EXPECT_DOUBLE_EQ(scientific::sqrt(144), 12);
    EXPECT_DOUBLE_EQ(scientific::sqrt(0.25), 0.5);
    expectRelNear(scientific::sqrt(2), 1.4142135623730951, 1e-15);
}

TEST(ScientificSqrt, MatchesReferenceAcrossMagnitudes) {
    for (double x : {1e-300, 1e-100, 1e-10, 0.001, 0.5, 2.0, 3.0, 10.0, 12345.678, 1e10, 1e100, 1e300}) {
        expectRelNear(scientific::sqrt(x), std::sqrt(x), 1e-15);
    }
}

TEST(ScientificSqrt, NegativeThrows) {
    EXPECT_THROW(scientific::sqrt(-1), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(-1e-300), std::invalid_argument);
}

TEST(ScientificSqrt, NonFiniteThrows) {
    EXPECT_THROW(scientific::sqrt(kNaN), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(kInf), std::invalid_argument);
}

// ============================================================================
// Корень n-й степени: sqrt(x, n)
// ============================================================================

TEST(ScientificRoot, DefaultDegreeIsTwo) {
    EXPECT_DOUBLE_EQ(scientific::sqrt(81), scientific::sqrt(81, 2));
    EXPECT_DOUBLE_EQ(scientific::sqrt(81, 2), 9);
}

TEST(ScientificRoot, PerfectPowersAreExact) {
    EXPECT_EQ(scientific::sqrt(27, 3), 3.0);
    EXPECT_EQ(scientific::sqrt(8, 3), 2.0);
    EXPECT_EQ(scientific::sqrt(1000, 3), 10.0);
    EXPECT_EQ(scientific::sqrt(64, 6), 2.0);
    EXPECT_EQ(scientific::sqrt(81, 4), 3.0);
    EXPECT_EQ(scientific::sqrt(1024, 10), 2.0);
    EXPECT_EQ(scientific::sqrt(1e15, 5), 1000.0);
    EXPECT_EQ(scientific::sqrt(1, 7), 1.0);
}

TEST(ScientificRoot, FirstDegreeReturnsNumber) {
    EXPECT_DOUBLE_EQ(scientific::sqrt(7, 1), 7);
    EXPECT_DOUBLE_EQ(scientific::sqrt(-5, 1), -5);
    EXPECT_DOUBLE_EQ(scientific::sqrt(0.25, 1), 0.25);
}

TEST(ScientificRoot, ZeroRootIsZero) {
    EXPECT_DOUBLE_EQ(scientific::sqrt(0, 2), 0);
    EXPECT_DOUBLE_EQ(scientific::sqrt(0, 3), 0);
    EXPECT_DOUBLE_EQ(scientific::sqrt(0, 100), 0);
}

TEST(ScientificRoot, NonPerfectPowersMatchReference) {
    expectRelNear(scientific::sqrt(2, 3), std::cbrt(2.0), 1e-14);
    expectRelNear(scientific::sqrt(10, 3), std::cbrt(10.0), 1e-14);
    expectRelNear(scientific::sqrt(0.125, 3), 0.5, 1e-14);
    expectRelNear(scientific::sqrt(100, 4), std::pow(100.0, 0.25), 1e-14);
}

TEST(ScientificRoot, MatchesReferenceAcrossMagnitudesAndDegrees) {
    for (double x : {1e-300, 1e-30, 0.001, 0.5, 2.0, 10.0, 12345.6789, 1e30, 1e300}) {
        for (double n : {3.0, 4.0, 5.0, 7.0, 10.0, 100.0, 1000.0}) {
            // Эталон std::pow(x, 1.0 / n) сам неточен: 1.0 / n округляется, и ошибка
            // умножается на ln(x). Допуск учитывает погрешность эталона.
            const double referenceError = std::fabs(std::log(x)) / n * 2.3e-16;
            expectRelNear(scientific::sqrt(x, n), std::pow(x, 1.0 / n), 1e-14 + referenceError);
        }
    }
}

TEST(ScientificRoot, RoundTripWithPower) {
    for (double x : {0.01, 0.7, 3.0, 50.0, 1e6}) {
        for (double n : {3.0, 4.0, 5.0, 8.0}) {
            expectRelNear(scientific::power(scientific::sqrt(x, n), n), x, 1e-13);
        }
    }
}

TEST(ScientificRoot, HugeAndTinyArguments) {
    expectRelNear(scientific::sqrt(kMax, 3), std::cbrt(kMax), 1e-14);
    expectRelNear(scientific::sqrt(4.9406564584124654e-324, 3), std::cbrt(4.9406564584124654e-324), 1e-13);
    expectRelNear(scientific::sqrt(2, 1e6), std::pow(2.0, 1e-6), 1e-14);
    expectRelNear(scientific::sqrt(1e300, 1e15), std::pow(1e300, 1e-15), 1e-14);
}

TEST(ScientificRoot, OddRootOfNegativeNumber) {
    EXPECT_EQ(scientific::sqrt(-27, 3), -3.0);
    EXPECT_EQ(scientific::sqrt(-32, 5), -2.0);
    expectRelNear(scientific::sqrt(-2, 3), -std::cbrt(2.0), 1e-14);
}

TEST(ScientificRoot, EvenRootOfNegativeNumberThrows) {
    EXPECT_THROW(scientific::sqrt(-1, 2), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(-16, 4), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(-1, 100), std::invalid_argument);
}

TEST(ScientificRoot, DegreeMustBeNatural) {
    EXPECT_THROW(scientific::sqrt(16, 0), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(16, -2), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(16, 2.5), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(16, 0.5), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(16, kNaN), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(16, kInf), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(16, 1e18), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(0, 0), std::invalid_argument);  // степень проверяется и для x = 0
}

TEST(ScientificRoot, NonFiniteArgumentThrows) {
    EXPECT_THROW(scientific::sqrt(kNaN, 3), std::invalid_argument);
    EXPECT_THROW(scientific::sqrt(kInf, 3), std::invalid_argument);
}

// ============================================================================
// Степень
// ============================================================================

TEST(ScientificPower, IntegerExponents) {
    EXPECT_DOUBLE_EQ(scientific::power(2, 10), 1024);
    EXPECT_DOUBLE_EQ(scientific::power(2, -2), 0.25);
    EXPECT_DOUBLE_EQ(scientific::power(-2, 3), -8);
    EXPECT_DOUBLE_EQ(scientific::power(-2, 2), 4);
    EXPECT_DOUBLE_EQ(scientific::power(10, 3), 1000);
    EXPECT_DOUBLE_EQ(scientific::power(5, 1), 5);
    EXPECT_DOUBLE_EQ(scientific::power(0, 5), 0);
}

TEST(ScientificPower, ZeroExponentIsOne) {
    EXPECT_DOUBLE_EQ(scientific::power(5, 0), 1);
    EXPECT_DOUBLE_EQ(scientific::power(-5, 0), 1);
    EXPECT_DOUBLE_EQ(scientific::power(0, 0), 1);
}

TEST(ScientificPower, FractionalExponents) {
    EXPECT_DOUBLE_EQ(scientific::power(9, 0.5), 3);
    EXPECT_NEAR(scientific::power(8, 1.0 / 3.0), 2, kEps);
    EXPECT_NEAR(scientific::power(2, 0.5), 1.4142135623730951, kEps);
    expectRelNear(scientific::power(2.5, 3.7), std::pow(2.5, 3.7), 1e-12);
    expectRelNear(scientific::power(100, -1.5), std::pow(100, -1.5), 1e-12);
    expectRelNear(scientific::power(0.3, 2.2), std::pow(0.3, 2.2), 1e-12);
    EXPECT_DOUBLE_EQ(scientific::power(0, 2.5), 0);
}

TEST(ScientificPower, LargeAndSmallResults) {
    expectRelNear(scientific::power(10, 300), 1e300, 1e-13);
    expectRelNear(scientific::power(10, -300), 1e-300, 1e-13);
    EXPECT_DOUBLE_EQ(scientific::power(2, -2000), 0);  // исчезающе мало -> 0
    expectRelNear(scientific::power(7.5, 200.5), std::pow(7.5, 200.5), 1e-11);
}

TEST(ScientificPower, InvalidArgumentsThrow) {
    EXPECT_THROW(scientific::power(0, -1), std::invalid_argument);
    EXPECT_THROW(scientific::power(0, -0.5), std::invalid_argument);
    EXPECT_THROW(scientific::power(-8, 1.0 / 3.0), std::invalid_argument);
    EXPECT_THROW(scientific::power(-4, 0.5), std::invalid_argument);  // как sqrt(-4)
    EXPECT_THROW(scientific::power(kNaN, 2), std::invalid_argument);
    EXPECT_THROW(scientific::power(2, kInf), std::invalid_argument);
}

TEST(ScientificPower, OverflowThrows) {
    EXPECT_THROW(scientific::power(10, 1000), std::overflow_error);
    EXPECT_THROW(scientific::power(-10, 1001), std::overflow_error);
    EXPECT_THROW(scientific::power(1e-200, -2), std::overflow_error);
    EXPECT_THROW(scientific::power(10, 1000.5), std::overflow_error);
}

// ============================================================================
// sin / cos: радианы
// ============================================================================

TEST(ScientificTrigRadians, SinKnownValues) {
    EXPECT_NEAR(scientific::sin(0), 0, kEps);
    EXPECT_NEAR(scientific::sin(kPi / 6), 0.5, kEps);
    EXPECT_NEAR(scientific::sin(kPi / 4), std::sqrt(2.0) / 2, kEps);
    EXPECT_NEAR(scientific::sin(kPi / 2), 1, kEps);
    EXPECT_NEAR(scientific::sin(kPi), 0, kEps);
    EXPECT_NEAR(scientific::sin(3 * kPi / 2), -1, kEps);
    EXPECT_NEAR(scientific::sin(-kPi / 2), -1, kEps);
}

TEST(ScientificTrigRadians, CosKnownValues) {
    EXPECT_NEAR(scientific::cos(0), 1, kEps);
    EXPECT_NEAR(scientific::cos(kPi / 3), 0.5, kEps);
    EXPECT_NEAR(scientific::cos(kPi / 2), 0, kEps);
    EXPECT_NEAR(scientific::cos(kPi), -1, kEps);
    EXPECT_NEAR(scientific::cos(2 * kPi), 1, kEps);
}

TEST(ScientificTrigRadians, MatchesReferenceOnSweep) {
    for (double x = -50.0; x <= 50.0; x += 0.137) {
        EXPECT_NEAR(scientific::sin(x), std::sin(x), 1e-14) << "x = " << x;
        EXPECT_NEAR(scientific::cos(x), std::cos(x), 1e-14) << "x = " << x;
    }
}

TEST(ScientificTrigRadians, LargeAngles) {
    EXPECT_NEAR(scientific::sin(1000.0), std::sin(1000.0), 1e-12);
    EXPECT_NEAR(scientific::cos(123456.789), std::cos(123456.789), 1e-10);
}

TEST(ScientificTrigRadians, IdentitySinSquaredPlusCosSquared) {
    for (double x = -10.0; x <= 10.0; x += 0.31) {
        const double s = scientific::sin(x);
        const double c = scientific::cos(x);
        EXPECT_NEAR(s * s + c * c, 1.0, 1e-14) << "x = " << x;
    }
}

TEST(ScientificTrigRadians, TgCtgKnownValues) {
    EXPECT_NEAR(scientific::tg(0), 0, kEps);
    EXPECT_NEAR(scientific::tg(kPi / 4), 1, kEps);
    EXPECT_NEAR(scientific::tg(-kPi / 4), -1, kEps);
    EXPECT_NEAR(scientific::tg(kPi / 3), std::sqrt(3.0), kEps);
    EXPECT_NEAR(scientific::ctg(kPi / 4), 1, kEps);
    EXPECT_NEAR(scientific::ctg(kPi / 6), std::sqrt(3.0), kEps);
    EXPECT_NEAR(scientific::ctg(kPi / 2), 0, kEps);
}

TEST(ScientificTrigRadians, TgCtgMatchReference) {
    for (double x = 0.05; x < 1.5; x += 0.07) {
        expectRelNear(scientific::tg(x), std::tan(x), 1e-13);
        expectRelNear(scientific::ctg(x), 1.0 / std::tan(x), 1e-13);
    }
}

TEST(ScientificTrigRadians, TgUndefinedThrows) {
    EXPECT_THROW(scientific::tg(kPi / 2), std::invalid_argument);
    EXPECT_THROW(scientific::tg(-kPi / 2), std::invalid_argument);
    EXPECT_THROW(scientific::tg(3 * kPi / 2), std::invalid_argument);
}

TEST(ScientificTrigRadians, CtgUndefinedThrows) {
    EXPECT_THROW(scientific::ctg(0), std::invalid_argument);
    EXPECT_THROW(scientific::ctg(kPi), std::invalid_argument);
    EXPECT_THROW(scientific::ctg(-kPi), std::invalid_argument);
}

// ============================================================================
// sin / cos / tg / ctg: градусы
// ============================================================================

TEST(ScientificTrigDegrees, ExactValuesAtQuadrantAngles) {
    const auto deg = AngleUnit::Degrees;
    EXPECT_EQ(scientific::sin(0, deg), 0.0);
    EXPECT_EQ(scientific::sin(90, deg), 1.0);
    EXPECT_EQ(scientific::sin(180, deg), 0.0);
    EXPECT_EQ(scientific::sin(270, deg), -1.0);
    EXPECT_EQ(scientific::sin(360, deg), 0.0);
    EXPECT_EQ(scientific::cos(0, deg), 1.0);
    EXPECT_EQ(scientific::cos(90, deg), 0.0);
    EXPECT_EQ(scientific::cos(180, deg), -1.0);
    EXPECT_EQ(scientific::cos(270, deg), 0.0);
    EXPECT_EQ(scientific::cos(360, deg), 1.0);
}

TEST(ScientificTrigDegrees, NoNegativeZero) {
    const auto deg = AngleUnit::Degrees;
    EXPECT_FALSE(std::signbit(scientific::cos(90, deg)));
    EXPECT_FALSE(std::signbit(scientific::sin(180, deg)));
    EXPECT_FALSE(std::signbit(scientific::sin(-0.0, deg)));
}

TEST(ScientificTrigDegrees, CommonAngles) {
    const auto deg = AngleUnit::Degrees;
    EXPECT_NEAR(scientific::sin(30, deg), 0.5, kEps);
    EXPECT_NEAR(scientific::cos(60, deg), 0.5, kEps);
    EXPECT_NEAR(scientific::sin(45, deg), std::sqrt(2.0) / 2, kEps);
    EXPECT_NEAR(scientific::cos(45, deg), std::sqrt(2.0) / 2, kEps);
    EXPECT_NEAR(scientific::sin(-30, deg), -0.5, kEps);
    EXPECT_NEAR(scientific::sin(150, deg), 0.5, kEps);
    EXPECT_NEAR(scientific::cos(120, deg), -0.5, kEps);
}

TEST(ScientificTrigDegrees, PeriodicityAndNegativeAngles) {
    const auto deg = AngleUnit::Degrees;
    EXPECT_NEAR(scientific::sin(390, deg), 0.5, kEps);    // 390° = 30°
    EXPECT_NEAR(scientific::cos(-300, deg), 0.5, kEps);   // -300° = 60°
    EXPECT_NEAR(scientific::sin(-720 - 30, deg), -0.5, kEps);
    EXPECT_NEAR(scientific::sin(3.6e11 + 30, deg), 0.5, 1e-9);
}

TEST(ScientificTrigDegrees, MatchesReferenceOnSweep) {
    const auto deg = AngleUnit::Degrees;
    for (double d = -800.0; d <= 800.0; d += 7.3) {
        const double rad = d * kPi / 180.0;
        EXPECT_NEAR(scientific::sin(d, deg), std::sin(rad), 1e-14) << "d = " << d;
        EXPECT_NEAR(scientific::cos(d, deg), std::cos(rad), 1e-14) << "d = " << d;
    }
}

TEST(ScientificTrigDegrees, TgCtg) {
    const auto deg = AngleUnit::Degrees;
    EXPECT_NEAR(scientific::tg(0, deg), 0, kEps);
    EXPECT_NEAR(scientific::tg(45, deg), 1, kEps);
    EXPECT_NEAR(scientific::tg(135, deg), -1, kEps);
    EXPECT_NEAR(scientific::tg(60, deg), std::sqrt(3.0), kEps);
    EXPECT_NEAR(scientific::ctg(45, deg), 1, kEps);
    EXPECT_NEAR(scientific::ctg(30, deg), std::sqrt(3.0), kEps);
    EXPECT_NEAR(scientific::ctg(90, deg), 0, kEps);
}

TEST(ScientificTrigDegrees, TgCtgUndefinedThrows) {
    const auto deg = AngleUnit::Degrees;
    EXPECT_THROW(scientific::tg(90, deg), std::invalid_argument);
    EXPECT_THROW(scientific::tg(270, deg), std::invalid_argument);
    EXPECT_THROW(scientific::tg(-90, deg), std::invalid_argument);
    EXPECT_THROW(scientific::tg(450, deg), std::invalid_argument);
    EXPECT_THROW(scientific::ctg(0, deg), std::invalid_argument);
    EXPECT_THROW(scientific::ctg(180, deg), std::invalid_argument);
    EXPECT_THROW(scientific::ctg(360, deg), std::invalid_argument);
    EXPECT_THROW(scientific::ctg(-180, deg), std::invalid_argument);
}

// ============================================================================
// Некорректные углы
// ============================================================================

TEST(ScientificTrigInvalid, NonFiniteAngleThrows) {
    EXPECT_THROW(scientific::sin(kInf), std::invalid_argument);
    EXPECT_THROW(scientific::cos(kNaN), std::invalid_argument);
    EXPECT_THROW(scientific::tg(-kInf, AngleUnit::Degrees), std::invalid_argument);
    EXPECT_THROW(scientific::ctg(kNaN, AngleUnit::Degrees), std::invalid_argument);
}

TEST(ScientificTrigInvalid, TooLargeAngleThrows) {
    EXPECT_THROW(scientific::sin(1e9), std::invalid_argument);
    EXPECT_THROW(scientific::cos(-1e300), std::invalid_argument);
    EXPECT_THROW(scientific::sin(1e16, AngleUnit::Degrees), std::invalid_argument);
}