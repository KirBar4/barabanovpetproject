#pragma once

/**
 * @file History.hpp
 * @brief Запись истории операций: формат строки, проверка строки и работа с файлом.
 *
 * Файл истории - обычный текстовый файл в кодировке UTF-8, одна запись на строку:
 *
 * @code
 *   9 + 16 = 25
 *   sqrt(25) = 5
 *   sqrt[3](27) = 3
 *   sin(30) = 0.5
 * @endcode
 *
 * Записи: "a <операция> b = результат" для + - * / ^ и "функция(a) = результат"
 * для sqrt, sin, cos, tg, ctg (корень n-й степени: "sqrt[n](a) = результат").
 * Числа записываются с точностью 12 значащих цифр.
 *
 * При загрузке пустые строки и строки, не похожие на запись истории, пропускаются.
 * Поддерживаются окончания строк Windows (CRLF) и UTF-8 BOM в начале файла.
 */

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace history {

/// Максимальное число записей, читаемых из одного файла.
constexpr std::size_t kMaxRecords = 100000;

/// Файлы больше этого размера (в байтах) не загружаются.
constexpr std::size_t kMaxFileSize = 16 * 1024 * 1024;

/// Число в текстовом виде: 5 -> "5", 0.5 -> "0.5" (12 значащих цифр).
[[nodiscard]] std::string formatNumber(double value);

/**
 * @brief Собрать строку записи истории.
 * @param symbol   операция: "+", "-", "*", "/", "^", "sqrt", "sin", "cos", "tg", "ctg".
 * @param operands число операндов операции: 2 - бинарная, 1 - унарная.
 * @param a        первый операнд (для sqrt - подкоренное число).
 * @param b        второй операнд (для sqrt - степень корня; для остальных унарных не используется).
 * @param result   результат.
 */
[[nodiscard]] std::string formatRecord(const std::string& symbol, std::size_t operands, double a,
                                       double b, double result);

/**
 * @brief Проверить, что строка является корректной записью истории.
 * @return результат из записи (число после " = ") или std::nullopt, если строка не запись.
 */
[[nodiscard]] std::optional<double> parseRecord(const std::string& line);

/// Результат загрузки файла истории.
struct LoadResult {
    std::vector<std::string> records;  ///< корректные записи в порядке следования в файле
    std::size_t skipped = 0;           ///< сколько непустых строк пропущено как некорректные
    bool truncated = false;            ///< true, если достигнут предел kMaxRecords
};

/// Существует ли файл или каталог с таким именем (путь в UTF-8).
[[nodiscard]] bool fileExists(const std::string& pathUtf8);

/**
 * @brief Записать историю в файл (существующий файл перезаписывается).
 * @param pathUtf8 путь к файлу в UTF-8.
 * @throws std::runtime_error если файл не удалось открыть или записать.
 */
void save(const std::string& pathUtf8, const std::vector<std::string>& records);

/**
 * @brief Загрузить историю из файла.
 * @param pathUtf8 путь к файлу в UTF-8.
 * @throws std::runtime_error если файла нет, это не обычный файл, он слишком велик
 *         (больше kMaxFileSize) или при чтении произошла ошибка.
 */
[[nodiscard]] LoadResult load(const std::string& pathUtf8);

}  // namespace history