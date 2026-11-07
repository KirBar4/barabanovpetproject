#include "ScienceCalculator.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // параметры командной строки передаются в run()
    AppCalculator::getInstance()->run(argc, argv);

    // освобождаем единственный объект
    AppCalculator::destroyInstance();
    return 0;
}
