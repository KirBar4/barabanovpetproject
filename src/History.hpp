#pragma once

/**
 * @file History.hpp
 * @brief Форматирование, проверка, сохранение и загрузка истории вычислений.
 *
 * Файл истории — обычный текстовый файл в кодировке UTF-8, одна запись на строку:
 *
 * @code
 *   9 + 16 = 25
 *   sqrt(25) = 5
 *   sqrt[3](27) = 3
 *   sin(30) = 0.5
 * @endcode
 *
 * Бинарные операции записываются в формате "a <операция> b = результат".
 * Унарные функции — в формате "функция(a) = результат".
 * Для корня степени n используется формат "sqrt[n](a) = результат".
 * Поддерживаемые операции: +, -, *, /, ^, sqrt, sin, cos, tg, ctg.
 * Числа форматируются с точностью до 12 значащих цифр.
 *
 * При загрузке пустые строки и строки, не соответствующие формату записи,
 * пропускаются. Поддерживаются окончания строк Windows (CRLF) и UTF-8 BOM
 * в начале файла.
 */

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace history {

/// Максимальное число записей, читаемых из одного файла.
constexpr std::size_t kMaxRecords = 100000;

/// Максимальный размер файла истории в байтах.
constexpr std::size_t kMaxFileSize = 16 * 1024 * 1024;

/// Форматировать число (например, 5 -> "5", 0.5 -> "0.5") с 12 значащими цифрами.
[[nodiscard]] std::string formatNumber(double value);

/**
 * @brief Сформировать строку записи истории.
 * @param symbol Операция: "+", "-", "*", "/", "^", "sqrt", "sin", "cos", "tg", "ctg".
 * @param operands Количество операндов: 2 для бинарной и 1 для унарной операции.
 * @param a Первый операнд (для sqrt — подкоренное число).
 * @param b Второй операнд (для sqrt — степень корня; для других унарных операций не используется).
 * @param result Результат вычисления.
 */
[[nodiscard]] std::string formatRecord(const std::string& symbol, std::size_t operands,
                                       double a, double b, double result);

/**
 * @brief Проверить, является ли строка корректной записью истории.
 * @return Результат записи (число после " = ") либо std::nullopt, если формат некорректен.
 */
[[nodiscard]] std::optional<double> parseRecord(const std::string& line);

/// Результат загрузки файла истории.
struct LoadResult {
    std::vector<std::string> records;  ///< Корректные записи в порядке следования в файле.
    std::size_t skipped = 0;           ///< Количество непустых некорректных строк.
    bool truncated = false;            ///< true, если достигнут предел kMaxRecords.
};

/// Проверить, существует ли файл или каталог с указанным путём в UTF-8.
[[nodiscard]] bool fileExists(const std::string& pathUtf8);

/**
 * @brief Сохранить историю в файл (существующий файл перезаписывается).
 * @param pathUtf8 Путь к файлу в UTF-8.
 * @throws std::runtime_error Если файл не удалось открыть или записать.
 */
void save(const std::string& pathUtf8, const std::vector<std::string>& records);

/**
 * @brief Загрузить историю из файла.
 * @param pathUtf8 Путь к файлу в UTF-8.
 * @throws std::runtime_error Если файл отсутствует, не является обычным файлом,
 *         слишком велик (больше kMaxFileSize) или при чтении произошла ошибка.
 */
[[nodiscard]] LoadResult load(const std::string& pathUtf8);

}  // namespace history
