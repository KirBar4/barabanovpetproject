#include "ScienceCalculator.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <spdlog/spdlog.h>

#include "History.hpp"


namespace
{

    /// Бросается, когда ввод закончился (Ctrl+D / Ctrl+Z / конец файла): программа завершается.
    struct InputClosed
    {
    };

    std::string trim(const std::string& s)
    {
        const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
        const auto begin = std::find_if_not(s.begin(), s.end(), isSpace);
        const auto end = std::find_if_not(s.rbegin(), s.rend(), isSpace).base();
        return begin < end ? std::string(begin, end) : std::string();
    }

    std::string toLower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    /// Показать приглашение и прочитать строку.
    std::string readLine(const std::string& prompt)
    {
        std::cout << prompt << std::flush;
        std::string line;
        if (!std::getline(std::cin, line))
        {
            std::cout << '\n';
            throw InputClosed{};
        }
        return trim(line);
    }

    /// Число из строки; допускается запятая как десятичный разделитель.
    std::optional<double> parseNumber(std::string text)
    {
        std::replace(text.begin(), text.end(), ',', '.');
        if (text.empty())
        {
            return std::nullopt;
        }
        char* end = nullptr;
        const double value = std::strtod(text.c_str(), &end);
        if (end == text.c_str() || *end != '\0' || !std::isfinite(value))
        {
            return std::nullopt;
        }
        return value;
    }

    /// Спросить число. Пустая строка -> std::nullopt. Некорректный ввод -> повторный запрос.
    std::optional<double> askNumber(const std::string& prompt)
    {
        while (true)
        {
            const std::string line = readLine(prompt);
            if (line.empty())
            {
                return std::nullopt;
            }
            if (const auto value = parseNumber(line))
            {
                return value;
            }
            std::cout << "  Некорректное число. Повторите ввод или нажмите Enter.\n";
        }
    }

    /// Спросить номер пункта меню (0..maxItem). Некорректный ввод -> повторный запрос.
    int askMenuItem(int maxItem)
    {
        while (true)
        {
            const std::string line = readLine("Ваш выбор: ");
            const auto value = parseNumber(line);
            if (value && *value == std::floor(*value) && *value >= 0 && *value <= maxItem)
            {
                return static_cast<int>(*value);
            }
            std::cout << "  Введите номер пункта от 0 до " << maxItem << ".\n";
        }
    }

    using history::formatNumber; // число без хвоста нулей

    /// Убрать парные кавычки вокруг имени файла (так вставляет путь перетаскивание файла в консоль Windows).
    std::string unquote(const std::string& s)
    {
        if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
        {
            return trim(s.substr(1, s.size() - 2));
        }
        return s;
    }

    /// Вопрос "да/нет"; пустой ввод означает "нет".
    bool askYesNo(const std::string& prompt)
    {
        while (true)
        {
            const std::string answer = readLine(prompt);
            const std::string lower = toLower(answer);
            if (answer.empty() || lower == "n" || lower == "no" || answer == "н" || answer == "Н" ||
                answer == "нет" || answer == "Нет" || answer == "НЕТ")
            {
                return false;
            }
            if (lower == "y" || lower == "yes" || answer == "д" || answer == "Д" || answer == "да" ||
                answer == "Да" || answer == "ДА")
            {
                return true;
            }
            std::cout << "  Ответьте «да» или «нет».\n";
        }
    }


    /// Таблица операций инженерного режима: обозначение и число операндов (в порядке показа в меню).
    struct Operation
    {
        std::string symbol;
        std::size_t operands;
    };

    const std::vector<Operation>& operations()
    {
        static const std::vector<Operation> list = {
            {"+", 2}, {"-", 2}, {"*", 2}, {"/", 2}, {"^", 2},
            {"sqrt", 1}, {"sin", 1}, {"cos", 1}, {"tg", 1}, {"ctg", 1} };
        return list;
    }

} // namespace

// инициализация статического указателя
AppCalculator* AppCalculator::instance = nullptr;

// приватный конструктор
AppCalculator::AppCalculator() {}

// метод доступа к единственному объекту
AppCalculator* AppCalculator::getInstance()
{
    spdlog::trace("AppCalculator getInstance() called.");
    if (instance == nullptr)
    {
        instance = new AppCalculator();
    }
    return instance;
}

void AppCalculator::destroyInstance()
{
    spdlog::trace("AppCalculator destroyInstance() called.");
    delete instance;
    instance = nullptr;
}

// метод run — принимает аргументы командной строки
void AppCalculator::run(int argc, char* argv[])
{
    spdlog::set_level(spdlog::level::err); // по умолчанию в консоль попадают только ошибки
    parseArguments(argc, argv);

    spdlog::info("Запуск калькулятора...");
    spdlog::trace("AppCalculator run() called with {} arguments.", argc);

    try
    {
        if (m_showHelp)
        {
            printHelp();
        }
        else
        {
            if (!m_loadHistoryPath.empty())
            {
                loadHistory(m_loadHistoryPath);
            }
            if (m_startMode == "scientific" || m_startMode == "engineering")
            {
                scientificMenu();
            }
            else if (!m_startMode.empty())
            {
                std::cout << "Режим '" << m_startMode << "' пока не реализован.\n";
            }
            mainMenu();
        }
    }
    catch (const InputClosed&)
    {
        std::cout << "Ввод завершён. До свидания!\n";
    }

    spdlog::info("Завершение работы калькулятора...");
}

// ---------------------------------------------------------------------------
// Параметры командной строки
// ---------------------------------------------------------------------------

void AppCalculator::parseArguments(int argc, char* argv[])
{
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        spdlog::debug("Argument {}: {}", i, arg);

        if (arg.rfind("--log-level=", 0) == 0)
        {
            setLogLevel(arg.substr(std::string("--log-level=").size()));
        }
        else if (arg.rfind("--mode=", 0) == 0)
        {
            m_startMode = toLower(arg.substr(std::string("--mode=").size()));
        }
        else if (arg == "--help" || arg == "-h")
        {
            m_showHelp = true;
        }
        else if (arg == "--calculate" || arg.rfind("--calculate", 0) == 0)
        {
            std::cout << "Параметр --calculate пока не поддерживается.\n";
        }
        else if (arg == "--load-history")
        {
            if (i + 1 < argc)
            {
                m_loadHistoryPath = unquote(argv[++i]);
            }
            else
            {
                std::cout << "Для --load-history нужно указать имя файла.\n";
            }
        }
        else if (arg.rfind("--load-history=", 0) == 0)
        {
            m_loadHistoryPath = unquote(arg.substr(std::string("--load-history=").size()));
            if (m_loadHistoryPath.empty())
            {
                std::cout << "Для --load-history нужно указать имя файла.\n";
            }
        }
        else
        {
            std::cout << "Неизвестный параметр: " << arg << " (список: --help)\n";
        }
    }
}

void AppCalculator::setLogLevel(const std::string& name)
{
    static const std::vector<std::string> known = { "trace", "debug", "info", "warn",
                                                   "warning", "error", "critical", "off" };
    const std::string level = toLower(name);
    if (std::find(known.begin(), known.end(), level) == known.end())
    {
        std::cout << "Неизвестный уровень логирования '" << name
            << "' (допустимо: trace, debug, info, warn, error, critical, off).\n";
        return;
    }
    spdlog::set_level(spdlog::level::from_str(level));
}

void AppCalculator::printHelp() const
{
    std::cout << "Расширенный консольный калькулятор\n"
        "Использование: app_calculator [параметры]\n"
        "  --mode=scientific       сразу открыть инженерный режим\n"
        "  --load-history ФАЙЛ     загрузить историю из файла при запуске (например, history.txt)\n"
        "  --log-level=УРОВЕНЬ     trace, debug, info, warn, error, critical, off\n"
        "  --help                  показать эту справку\n";
}

// ---------------------------------------------------------------------------
// Меню 1-го уровня: выбор режима
// ---------------------------------------------------------------------------

void AppCalculator::mainMenu()
{
    static const std::vector<std::string> modes = {
        "Стандартный", "Инженерный", "Программист", "Вычисление выражений",
        "Работа с числами", "Работа со строками", "Работа с датами",
        "Сортировки массивов данных", "История", "Выход" };

    while (true)
    {
        std::cout << "\n=== Выбор режима ===\n";
        for (std::size_t i = 0; i < modes.size(); ++i)
        {
            const bool available = (i == 1 || i == 8 || i == 9);
            std::cout << std::setw(3) << (i + 1) << ". " << modes[i]
                << (available ? "" : "  (пока не реализовано)") << '\n';
        }

        const int choice = askMenuItem(static_cast<int>(modes.size()));
        spdlog::debug("Главное меню: выбран пункт {}", choice);
        switch (choice)
        {
        case 2:
            scientificMenu();
            break;
        case 9:
            historyMenu();
            break;
        case 10:
        case 0:
            return;
        default:
            std::cout << "Режим «" << modes[static_cast<std::size_t>(choice - 1)]
                << "» пока не реализован.\n";
        }
    }
}

// ---------------------------------------------------------------------------
// Меню 2-го уровня: инженерный режим
// ---------------------------------------------------------------------------

void AppCalculator::scientificMenu()
{
    const int n = static_cast<int>(operations().size());

    while (true)
    {
        std::cout << "\n=== Инженерный режим (углы: "
            << (m_angleUnit == scientific::AngleUnit::Radians ? "радианы" : "градусы") << ") ===\n";
        if (m_lastResult)
        {
            std::cout << "Последний результат: " << formatNumber(*m_lastResult) << '\n';
        }

        std::cout << "Операции:";
        for (int i = 0; i < n; ++i)
        {
            std::cout << "  " << (i + 1) << ") " << operations()[static_cast<std::size_t>(i)].symbol;
        }
        std::cout << "\nДействия: " << (n + 1) << ") Радианы/градусы  " << (n + 2) << ") История  "
            << (n + 3) << ") Сбросить всё  0) Назад\n";

        const int choice = askMenuItem(n + 3);
        spdlog::debug("Инженерный режим: выбран пункт {}", choice);

        if (choice == 0)
        {
            return;
        }
        if (choice <= n)
        {
            const Operation& op = operations()[static_cast<std::size_t>(choice - 1)];
            runOperation(op.symbol, op.operands);
        }
        else if (choice == n + 1)
        {
            m_angleUnit = (m_angleUnit == scientific::AngleUnit::Radians) ? scientific::AngleUnit::Degrees
                : scientific::AngleUnit::Radians;
        }
        else if (choice == n + 2)
        {
            printHistory();
        }
        else
        {
            m_lastResult.reset();
            m_history.clear();
            std::cout << "Результат и история очищены.\n";
        }
    }
}

void AppCalculator::runOperation(const std::string& symbol, std::size_t operands)
{
    double args[2] = { 0.0, 0.0 };

    // 1. спрашиваем операнды (первый можно не вводить, а взять предыдущий результат)
    for (std::size_t i = 0; i < operands; ++i)
    {
        const bool canReuse = (i == 0) && m_lastResult.has_value();
        std::string prompt = operands == 1 ? "Число" : (i == 0 ? "Первое число" : "Второе число");
        prompt += canReuse ? " (Enter — взять результат " + formatNumber(*m_lastResult) + "): "
            : " (Enter — отмена): ";

        const auto value = askNumber(prompt);
        if (value)
        {
            args[i] = *value;
        }
        else if (canReuse)
        {
            args[i] = *m_lastResult;
        }
        else
        {
            std::cout << "Операция отменена.\n";
            return;
        }
    }

    // 2. для корня спрашиваем степень (она передаётся вторым аргументом: sqrt(x, n))
    const bool isRoot = (symbol == "sqrt");
    if (isRoot)
    {
        args[1] = askNumber("Степень корня (Enter — 2): ").value_or(2.0);
    }

    // 3. считаем; исключения библиотеки (деление на 0, sqrt(-1), tg(90°) ...) показываем пользователю
    try
    {
        const double result = calculate(symbol, args[0], args[1]);

        const std::string record = history::formatRecord(symbol, operands, args[0], args[1], result);

        m_lastResult = result;
        m_history.push_back(record);
        spdlog::debug("Выполнено: {}", record);
        std::cout << "Результат: " << formatNumber(result) << '\n';
    }
    catch (const std::exception& e)
    {
        spdlog::warn("Операция '{}' не выполнена: {}", symbol, e.what());
        std::cout << "Ошибка: " << e.what() << '\n';
    }
}

/// Вызывает функцию библиотеки по обозначению операции.
/// Для унарных операций b не используется, для sqrt это степень корня.
double AppCalculator::calculate(const std::string& symbol, double a, double b) const
{
    if (symbol == "+") return scientific::add(a, b);
    if (symbol == "-") return scientific::subtract(a, b);
    if (symbol == "*") return scientific::multiply(a, b);
    if (symbol == "/") return scientific::divide(a, b);
    if (symbol == "^") return scientific::power(a, b);
    if (symbol == "sqrt") return scientific::sqrt(a, b);
    if (symbol == "sin") return scientific::sin(a, m_angleUnit);
    if (symbol == "cos") return scientific::cos(a, m_angleUnit);
    if (symbol == "tg") return scientific::tg(a, m_angleUnit);
    if (symbol == "ctg") return scientific::ctg(a, m_angleUnit);

    throw std::invalid_argument("Unknown operation: " + symbol);
}

// ---------------------------------------------------------------------------
// История
// ---------------------------------------------------------------------------

void AppCalculator::printHistory() const
{
    if (m_history.empty())
    {
        std::cout << "История пуста.\n";
        return;
    }
    std::cout << "История:\n";
    int number = 0;
    std::for_each(m_history.begin(), m_history.end(), [&number](const std::string& line) {
        std::cout << std::setw(3) << ++number << ". " << line << '\n';
        });
}

void AppCalculator::historyMenu()
{
    while (true)
    {
        std::cout << "\n=== История ===\n"
            "  1. Показать\n"
            "  2. Очистить\n"
            "  3. Сохранить в файл\n"
            "  4. Загрузить из файла\n"
            "  0. Назад\n";
        switch (askMenuItem(4))
        {
        case 1:
            printHistory();
            break;
        case 2:
            m_history.clear();
            std::cout << "История очищена.\n";
            break;
        case 3:
            saveHistory();
            break;
        case 4:
            loadHistory(askFileName());
            break;
        default:
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// История: файл
// ---------------------------------------------------------------------------

std::string AppCalculator::askFileName() const
{
    const std::string name = unquote(readLine("Имя файла (Enter — " + std::string(kDefaultHistoryFile) + "): "));
    return name.empty() ? kDefaultHistoryFile : name;
}

void AppCalculator::saveHistory()
{
    if (m_history.empty())
    {
        std::cout << "История пуста, сохранять нечего.\n";
        return;
    }

    const std::string path = askFileName();
    if (history::fileExists(path) &&
        !askYesNo("Файл '" + path + "' уже существует. Перезаписать? (да/нет): "))
    {
        std::cout << "Сохранение отменено.\n";
        return;
    }

    try
    {
        history::save(path, m_history);
        spdlog::info("История сохранена в '{}': {} записей", path, m_history.size());
        std::cout << "История сохранена в '" << path << "' (записей: " << m_history.size() << ").\n";
    }
    catch (const std::exception& e)
    {
        spdlog::error("Не удалось сохранить историю в '{}': {}", path, e.what());
        std::cout << "Ошибка: " << e.what() << '\n';
    }
}

void AppCalculator::loadHistory(const std::string& path)
{
    try
    {
        const history::LoadResult loaded = history::load(path);

        // Загруженные записи добавляются в конец текущей истории.
        m_history.insert(m_history.end(), loaded.records.begin(), loaded.records.end());
        spdlog::info("История загружена из '{}': {} записей, пропущено {}", path, loaded.records.size(),
            loaded.skipped);

        std::cout << "Загружено записей: " << loaded.records.size() << " (файл '" << path << "')";
        if (loaded.skipped > 0)
        {
            std::cout << ", пропущено некорректных строк: " << loaded.skipped;
        }
        std::cout << ".\n";
        if (loaded.truncated)
        {
            std::cout << "Достигнут предел в " << history::kMaxRecords << " записей, остальное не прочитано.\n";
        }

        if (loaded.records.empty())
        {
            std::cout << "В файле нет ни одной корректной записи истории.\n";
        }
        else
        {
            // результат последней загруженной записи можно сразу использовать (Enter)
            m_lastResult = history::parseRecord(loaded.records.back());
            if (m_lastResult)
            {
                std::cout << "Последний результат: " << formatNumber(*m_lastResult) << '\n';
            }
        }
    }
    catch (const std::exception& e)
    {
        spdlog::error("Не удалось загрузить историю из '{}': {}", path, e.what());
        std::cout << "Ошибка: " << e.what() << '\n';
    }
}
