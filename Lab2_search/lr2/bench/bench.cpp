// Замеры для ЛР-2. Отдельная программа, тесты остаются в main.cpp.
// Сборка (обязательно с -O2, иначе замеры бессмысленны):
//     g++ -O2 bench.cpp -o bench.exe
// Запуск:
//     bench.exe          — N = 1000 ... 1 000 000
//     bench.exe quick    — N = 1000 ... 100 000 (быстрее, для проверки)
// Результат: results.csv рядом с программой.
#include <cstring>
#include "benchmark.h"

int main(int argc, char* argv[]) {
    const int fullSizes[]  = {1000, 5000, 10000, 50000, 100000, 500000, 1000000};
    const int quickSizes[] = {1000, 5000, 10000, 50000, 100000};

    bool quick = (argc > 1 && std::strcmp(argv[1], "quick") == 0);
    if (quick) {
        RunBenchmarks(quickSizes, 5, "results.csv");
    } else {
        RunBenchmarks(fullSizes, 7, "results.csv");
    }
    return 0;
}
