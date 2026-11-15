#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Scientific.hpp"

/**
 * @brief Приложение "Научный калькулятор": параметры командной
 *        строки и двухуровневое меню.
 *
 * Математика находится в библиотеке (include/Scientific.hpp); ScienceCalculator только
 * спрашивает у пользователя числа и операцию, вызывает нужную функцию и показывает
 * результат. Класс лежит в src/, а не в библиотеке: повторно он не используется.
 */
/// Имя файла истории по умолчанию.
constexpr const char *kDefaultHistoryFile = "history.txt";

class AppCalculator
{
private:
    static AppCalculator *instance; // статический указатель на единственный объект

    // приватные конструктор и деструктор
    AppCalculator();
    ~AppCalculator() = default;

public:
    // запрет копирования и присваивания
    AppCalculator(const AppCalculator &) = delete;
    AppCalculator &operator=(const AppCalculator &) = delete;

    // метод доступа к единственному объекту
    static AppCalculator *getInstance();

    // удаление единственного объекта (вызывается при завершении программы)
    static void destroyInstance();

    /**
     * @brief Запустить приложение.
     *
     * Поддерживаемые параметры: --mode=scientific, --load-history ФАЙЛ,
     * --log-level=УРОВЕНЬ (trace, debug, info, warn, error, critical, off), --help.
     */
    void run(int argc, char *argv[]);

private:
    void parseArguments(int argc, char *argv[]);
    void setLogLevel(const std::string &name);
    void printHelp() const;

    // уровни меню
    void mainMenu();
    void scientificMenu();
    void historyMenu();

    // инженерный режим
    void runOperation(const std::string &symbol, std::size_t operands);
    double calculate(const std::string &symbol, double a, double b) const;
    void printHistory() const;
    void saveHistory();                           // спрашивает имя файла и сохраняет историю
    void loadHistory(const std::string &path);    // добавляет записи из файла в конец истории
    std::string askFileName() const;              // имя файла (Enter - history.txt)

    scientific::AngleUnit m_angleUnit = scientific::AngleUnit::Radians;
    std::optional<double> m_lastResult; // результат предыдущей операции (его можно взять по Enter)
    std::vector<std::string> m_history; // выполненные операции
    std::string m_startMode;            // режим из --mode=..., пусто - сразу главное меню
    std::string m_loadHistoryPath;      // файл из --load-history, пусто - не загружать
    bool m_showHelp = false;
};
