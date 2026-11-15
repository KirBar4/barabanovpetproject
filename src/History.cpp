#include "History.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace history {

    namespace {

        namespace fs = std::filesystem;

        constexpr std::size_t kMaxLineLength = 256;

        /// Путь из строки в UTF-8. Нужен, чтобы имена файлов с русскими буквами
        /// одинаково работали в Windows и Linux.
        fs::path toPath(const std::string& utf8) {
            return fs::path(std::u8string(utf8.begin(), utf8.end()));
        }

        std::string trim(const std::string& s) {
            const auto isSpace = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
            const auto begin = std::find_if_not(s.begin(), s.end(), isSpace);
            const auto end = std::find_if_not(s.rbegin(), s.rend(), isSpace).base();
            return begin < end ? std::string(begin, end) : std::string();
        }

        /// Число в том виде, в каком его печатает formatNumber: цифры, '.', 'e', '+', '-'.
        bool isNumber(const std::string& text, double* value = nullptr) {
            if (text.empty() || text.size() > 32 ||
                text.find_first_not_of("0123456789.eE+-") != std::string::npos) {
                return false;
            }
            char* end = nullptr;
            const double parsed = std::strtod(text.c_str(), &end);
            if (end == text.c_str() || *end != '\0' || !std::isfinite(parsed)) {
                return false;
            }
            if (value != nullptr) {
                *value = parsed;
            }
            return true;
        }

        bool isFunctionName(const std::string& name) {
            return name == "sqrt" || name == "sin" || name == "cos" || name == "tg" || name == "ctg";
        }

        /// "a op b", где op - один из + - * / ^
        bool isBinaryExpression(const std::string& text) {
            const std::size_t first = text.find(' ');
            const std::size_t second = first == std::string::npos ? first : text.find(' ', first + 1);
            if (second == std::string::npos || text.find(' ', second + 1) != std::string::npos) {
                return false;
            }
            const std::string op = text.substr(first + 1, second - first - 1);
            return op.size() == 1 && std::string("+-*/^").find(op[0]) != std::string::npos &&
                isNumber(text.substr(0, first)) && isNumber(text.substr(second + 1));
        }

        /// "функция(a)" или "sqrt[n](a)"
        bool isUnaryExpression(const std::string& text) {
            const std::size_t open = text.find('(');
            if (open == std::string::npos || open == 0 || text.back() != ')') {
                return false;
            }
            const std::string name = text.substr(0, open);
            if (!isNumber(text.substr(open + 1, text.size() - open - 2))) {
                return false;
            }
            if (isFunctionName(name)) {
                return true;
            }

            // корень n-й степени: sqrt[n], n - натуральное число
            if (name.size() > 6 && name.compare(0, 5, "sqrt[") == 0 && name.back() == ']') {
                double degree = 0.0;
                return isNumber(name.substr(5, name.size() - 6), &degree) && degree >= 1.0 &&
                    degree < 1e18 && degree == std::floor(degree);
            }
            return false;
        }

    }  // namespace

    std::string formatNumber(double value) {
        std::ostringstream out;
        out << std::setprecision(12) << value;
        return out.str();
    }

    std::string formatRecord(const std::string& symbol, std::size_t operands, double a, double b,
        double result) {
        std::string record;
        if (symbol == "sqrt") {
            const std::string degree = b == 2.0 ? "" : "[" + formatNumber(b) + "]";
            record = symbol + degree + "(" + formatNumber(a) + ")";
        }
        else if (operands == 1) {
            record = symbol + "(" + formatNumber(a) + ")";
        }
        else {
            record = formatNumber(a) + " " + symbol + " " + formatNumber(b);
        }
        return record + " = " + formatNumber(result);
    }

    std::optional<double> parseRecord(const std::string& line) {
        if (line.empty() || line.size() > kMaxLineLength) {
            return std::nullopt;
        }
        if (std::any_of(line.begin(), line.end(),
            [](unsigned char c) { return c < 0x20 || c == 0x7F; })) {
            return std::nullopt;
        }

        const std::size_t separator = line.rfind(" = ");
        if (separator == std::string::npos || separator == 0) {
            return std::nullopt;
        }

        const std::string expression = line.substr(0, separator);
        double result = 0.0;
        if (!isNumber(line.substr(separator + 3), &result)) {
            return std::nullopt;
        }
        if (!isBinaryExpression(expression) && !isUnaryExpression(expression)) {
            return std::nullopt;
        }
        return result;
    }

    bool fileExists(const std::string& pathUtf8) {
        std::error_code ec;
        return fs::exists(toPath(pathUtf8), ec);
    }

    void save(const std::string& pathUtf8, const std::vector<std::string>& records) {
        std::ofstream out(toPath(pathUtf8), std::ios::out | std::ios::trunc);
        if (!out) {
            throw std::runtime_error("Cannot open file for writing: " + pathUtf8);
        }
        for (const std::string& record : records) {
            out << record << '\n';
        }
        out.flush();
        if (!out) {
            throw std::runtime_error("Failed to write file: " + pathUtf8);
        }
    }

    LoadResult load(const std::string& pathUtf8) {
        const fs::path path = toPath(pathUtf8);

        std::error_code ec;
        if (!fs::exists(path, ec)) {
            throw std::runtime_error("File not found: " + pathUtf8);
        }
        if (!fs::is_regular_file(path, ec)) {
            throw std::runtime_error("Not a regular file: " + pathUtf8);
        }
        const std::uintmax_t size = fs::file_size(path, ec);
        if (!ec && size > kMaxFileSize) {
            throw std::runtime_error("File is too large: " + pathUtf8);
        }

        std::ifstream in(path);
        if (!in) {
            throw std::runtime_error("Cannot open file for reading: " + pathUtf8);
        }

        LoadResult result;
        std::string line;
        bool firstLine = true;
        while (std::getline(in, line)) {
            if (firstLine) {
                firstLine = false;
                if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
                    line.erase(0, 3);
                }
            }

            line = trim(line);
            if (line.empty()) {
                continue;
            }

            if (parseRecord(line)) {
                if (result.records.size() >= kMaxRecords) {
                    result.truncated = true;
                    break;
                }
                result.records.push_back(line);
            }
            else {
                ++result.skipped;
            }
        }

        if (in.bad()) {
            throw std::runtime_error("Failed to read file: " + pathUtf8);
        }
        return result;
    }

}  // namespace history
