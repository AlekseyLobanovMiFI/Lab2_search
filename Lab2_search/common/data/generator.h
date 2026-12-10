#ifndef GENERATOR_H
#define GENERATOR_H

#include <random>
#include <string>
#include "mutableArraySequence.h"
#include "person.h"

// Три случая входа из ТЗ: уже отсортировано, отсортировано наоборот, вперемешку.
enum class Order { Ascending, Descending, Random };

inline const char* OrderName(Order order) {
    switch (order) {
        case Order::Ascending:  return "ascending";
        case Order::Descending: return "descending";
        default:                return "random";
    }
}

// Перемешивание Фишера–Йетса: каждая перестановка равновероятна, O(n).
template <class T>
void Shuffle(MutableArraySequence<T>& seq, unsigned seed) {
    std::mt19937 rng(seed);
    for (int i = seq.GetLength() - 1; i > 0; i--) {
        int j = (int)(rng() % (unsigned)(i + 1));
        T tmp = seq[i];
        seq[i] = seq[j];
        seq[j] = tmp;
    }
}

// n РАЗНЫХ ключей: 0, 2, 4, ..., 2(n-1) в нужном порядке.
// Чётные — чтобы нечётные числа можно было использовать как гарантированно отсутствующие.
inline void MakeKeys(MutableArraySequence<int>& out, int n, Order order, unsigned seed) {
    for (int i = 0; i < n; i++) {
        int key = (order == Order::Descending) ? 2 * (n - 1 - i) : 2 * i;
        out.Append(key);
    }
    if (order == Order::Random) {
        Shuffle(out, seed);
    }
}

// n случайных людей с годом рождения 1926..2025; порядок — по году рождения.
inline void MakePeople(MutableArraySequence<Person>& out, int n, Order order, unsigned seed) {
    static const char* firstNames[]  = {"Ivan", "Petr", "Anna", "Maria", "Oleg", "Olga", "Sergey", "Elena"};
    static const char* middleNames[] = {"Ivanovich", "Petrovna", "Sergeevich", "Olegovna", ""};
    static const char* lastNames[]   = {"Ivanov", "Petrova", "Sidorov", "Smirnova", "Kuznetsov", "Popova"};
    const int MIN_YEAR = 1926, MAX_YEAR = 2025, YEARS = MAX_YEAR - MIN_YEAR + 1;

    std::mt19937 rng(seed);
    MutableArraySequence<int> years;
    for (int i = 0; i < n; i++) {
        years.Append(MIN_YEAR + (int)(rng() % YEARS));
    }

    if (order != Order::Random) {
        // сортировка подсчётом: годов всего 100, это O(n)
        int countByYear[YEARS] = {0};
        for (int i = 0; i < n; i++) countByYear[years[i] - MIN_YEAR]++;
        int pos = 0;
        for (int k = 0; k < YEARS; k++) {
            int y = (order == Order::Ascending) ? MIN_YEAR + k : MAX_YEAR - k;
            for (int c = 0; c < countByYear[y - MIN_YEAR]; c++) years[pos++] = y;
        }
    }

    for (int i = 0; i < n; i++) {
        out.Append(Person(firstNames[rng() % 8], middleNames[rng() % 5], lastNames[rng() % 6], years[i]));
    }
}

#endif
