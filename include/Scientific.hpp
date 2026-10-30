#pragma once

/**
 * @file Scientific.hpp
 * @brief Функции инженерного (научного) калькулятора.
 *
 * Все функции реализованы самостоятельно, без вызова математических функций
 * стандартной библиотеки (<cmath>): sqrt (корень любой натуральной степени) -
 * метод Ньютона, sin/cos - ряд Тейлора с приведением угла к диапазону
 * [-45°, 45°], возведение в степень - быстрое возведение для целых показателей
 * и exp(y * ln(x)) для дробных.
 *
 * Функции находятся в пространстве имён scientific, чтобы не конфликтовать
 * с функциями стандартного калькулятора (Standard.hpp) и с <cmath>.
 *
 * Ошибки вычислений сообщаются исключениями:
 *  - std::invalid_argument - аргумент вне области определения
 *    (деление на 0, sqrt(-1), sqrt(x, 2.5), tg(90°), ctg(0°), 0^(-1), (-8)^(1/3),
 *    NaN/inf на входе);
 *  - std::overflow_error   - результат слишком велик для double.
 */

namespace scientific {

/// Единицы измерения угла для тригонометрических функций.
enum class AngleUnit {
    Radians,  ///< радианы
    Degrees   ///< градусы
};

// ----------------------------------------------------------------------------
// Арифметика
// ----------------------------------------------------------------------------

/**
 * @brief Сложение.
 * @throws std::overflow_error если результат не помещается в double.
 */
double add(double a, double b);

/**
 * @brief Вычитание a - b.
 * @throws std::overflow_error если результат не помещается в double.
 */
double subtract(double a, double b);

/**
 * @brief Умножение.
 * @throws std::overflow_error если результат не помещается в double.
 */
double multiply(double a, double b);

/**
 * @brief Деление a / b.
 * @throws std::invalid_argument при b == 0.
 * @throws std::overflow_error если результат не помещается в double.
 */
double divide(double a, double b);

/**
 * @brief Возведение в степень base ^ exponent.
 *
 * Целые показатели вычисляются быстрым возведением (точно), дробные -
 * через exp(exponent * ln(base)), поэтому для них точность около 1e-13
 * (показатель 0.5 считается через sqrt и точен). Условимся 0^0 = 1.
 *
 * @throws std::invalid_argument при 0 в отрицательной степени, при
 *         отрицательном основании и дробном показателе.
 * @throws std::overflow_error если результат не помещается в double.
 */
double power(double base, double exponent);

/**
 * @brief Корень n-й степени из x. Без второго аргумента - квадратный корень.
 *
 * sqrt(16)     = 4    (квадратный корень, n = 2 по умолчанию)
 * sqrt(27, 3)  = 3    (кубический корень)
 * sqrt(-27, 3) = -3   (для нечётного n отрицательное x допустимо)
 * sqrt(x, 1)   = x
 *
 * Если результат - точная целая степень (например, 1024 при n = 10 даёт 2),
 * он возвращается точно, без погрешности округления.
 *
 * @param x подкоренное число.
 * @param n степень корня: натуральное число 1, 2, 3, ... (меньше 1e18).
 * @throws std::invalid_argument если n не натуральное число (0, -2, 2.5, NaN, inf ...),
 *         а также если x < 0 при чётном n.
 */
double sqrt(double x, double n = 2.0);

// ----------------------------------------------------------------------------
// Тригонометрия
// ----------------------------------------------------------------------------

/**
 * @brief Синус.
 * @param angle угол в единицах @p unit.
 * @param unit  радианы (по умолчанию) или градусы.
 * @note Допустимый диапазон: |angle| <= 1e8 для радиан и <= 1e15 для градусов.
 * @throws std::invalid_argument для NaN/inf и углов вне допустимого диапазона.
 */
double sin(double angle, AngleUnit unit = AngleUnit::Radians);

/**
 * @brief Косинус. Диапазон и исключения - как у sin().
 */
double cos(double angle, AngleUnit unit = AngleUnit::Radians);

/**
 * @brief Тангенс (tg).
 * @throws std::invalid_argument если cos(angle) = 0 (например, 90°, 270°),
 *         а также в случаях, перечисленных у sin().
 */
double tg(double angle, AngleUnit unit = AngleUnit::Radians);

/**
 * @brief Котангенс (ctg).
 * @throws std::invalid_argument если sin(angle) = 0 (например, 0°, 180°),
 *         а также в случаях, перечисленных у sin().
 */
double ctg(double angle, AngleUnit unit = AngleUnit::Radians);

}  // namespace scientific