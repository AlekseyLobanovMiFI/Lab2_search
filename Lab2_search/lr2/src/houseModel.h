#ifndef HOUSE_MODEL_H
#define HOUSE_MODEL_H

// Логика окна «Дом поколений» без WinAPI: её можно проверить отдельно от интерфейса.
// Этажи дома — диапазоны гистограммы по возрасту, жильцы — объекты Person.
// Лифт ищет этаж тем же бинарным поиском, что и SortedSequence::UpperBound,
// поэтому шаги лифта можно показать на экране.

#include <chrono>
#include <string>
#include <vector>
#include "histogram.h"
#include "hashTable.h"
#include "hashFunctions.h"
#include "treeDictionary.h"
#include "generator.h"

const int CURRENT_YEAR = 2026;
const int MAX_FLOORS = 10;

// Какой словарь дать гистограмме — решает тот, кто её создаёт (здесь — окно).
inline std::unique_ptr<IDictionary<int, int>> MakeCounts(bool useTree) {
    if (useTree) {
        return std::unique_ptr<IDictionary<int, int>>(new TreeDictionary<int, int>());
    }
    return std::unique_ptr<IDictionary<int, int>>(new HashTable<int, int>(&HashInt, 8));
}

struct LiftStep {
    int lo, hi;        // текущий полуинтервал [lo, hi) по индексам границ
    int mid;           // какую границу проверяем
    int bound;         // её значение
    bool goRight;      // bound <= возраст  ->  ищем выше
};

class HouseModel {
private:
    int bounds[MAX_FLOORS + 1];
    int boundCount = 0;
    bool useTree = false;
    int splitLeft = 1, splitRight = 1;

    Histogram<Person>* histogram = nullptr;
    MutableArraySequence<Person>* queue = nullptr;     // кто ждёт заселения
    MutableArraySequence<Person>* settled = nullptr;   // кого уже обработали (для проверки)
    int nextInQueue = 0;

    bool hasCurrent = false;
    Person current;
    std::vector<LiftStep> steps;
    int currentBin = -1;   // этаж текущего жильца, -1 — не подходит по возрасту
    int lastBin = -1;      // куда заселили последнего

    void Clear() {
        delete histogram; histogram = nullptr;
        delete queue;     queue = nullptr;
        delete settled;   settled = nullptr;
    }

public:
    HouseModel() {}
    ~HouseModel() { Clear(); }
    HouseModel(const HouseModel&) = delete;
    HouseModel& operator=(const HouseModel&) = delete;

    // Новый пустой дом. Возвращает текст ошибки или пустую строку.
    std::string Configure(const int* b, int n, bool tree, int left, int right) {
        if (n < 2) return "Нужно хотя бы две границы";
        if (n > MAX_FLOORS + 1) return "Слишком много этажей (максимум 10)";
        for (int i = 1; i < n; i++) {
            if (b[i] <= b[i - 1]) return "Границы должны строго возрастать";
        }
        if (b[0] < 0) return "Возраст не бывает отрицательным";

        Clear();
        for (int i = 0; i < n; i++) bounds[i] = b[i];
        boundCount = n;
        useTree = tree;
        splitLeft = left;
        splitRight = right;

        histogram = new Histogram<Person>(bounds, boundCount, MakeCounts(useTree));
        histogram->SetSplit(splitLeft, splitRight);
        queue = new MutableArraySequence<Person>();
        settled = new MutableArraySequence<Person>();
        nextInQueue = 0;
        hasCurrent = false;
        steps.clear();
        currentBin = -1;
        lastBin = -1;
        return "";
    }

    void GeneratePeople(int n, unsigned seed) {
        MakePeople(*queue, n, Order::Random, seed);
    }

    void AddPerson(const Person& p) {
        queue->Append(p);
    }

    // Взять следующего из очереди и посчитать шаги лифта. false — очередь пуста.
    bool TakeNext() {
        if (hasCurrent || nextInQueue >= queue->GetLength()) return false;
        current = queue->Get(nextInQueue++);
        hasCurrent = true;
        steps.clear();

        int age = current.GetAge(CURRENT_YEAR);
        if (age < bounds[0] || age >= bounds[boundCount - 1]) {
            currentBin = -1;              // в дом не проходит, лифт не нужен
            return true;
        }
        // тот же цикл, что SortedSequence::Bound(x, upper = true)
        int lo = 0, hi = boundCount;
        while (lo < hi) {
            int mid = lo + (int)((long long)(hi - lo) * splitLeft / (splitLeft + splitRight));
            bool goRight = !(age < bounds[mid]);
            steps.push_back(LiftStep{lo, hi, mid, bounds[mid], goRight});
            if (goRight) lo = mid + 1; else hi = mid;
        }
        currentBin = lo - 1;              // UpperBound - 1
        return true;
    }

    // Заселить текущего: настоящая гистограмма считает его через Build.
    void Commit() {
        if (!hasCurrent) return;
        MutableArraySequence<Person> one;
        one.Append(current);
        histogram->Build(one, [](const Person& p) { return p.GetAge(CURRENT_YEAR); });
        settled->Append(current);
        lastBin = currentBin;
        hasCurrent = false;
    }

    // Заселить всех без анимации.
    void SettleAll() {
        if (hasCurrent) Commit();
        while (TakeNext()) Commit();
    }

    // Пересчитать гистограмму перебором и сравнить. true — всё совпало.
    bool Verify() const {
        int expected[MAX_FLOORS] = {0};
        int expectedOutside = 0;
        for (int i = 0; i < settled->GetLength(); i++) {
            int age = settled->Get(i).GetAge(CURRENT_YEAR);
            int bin = -1;
            for (int k = 0; k + 1 < boundCount; k++) {
                if (bounds[k] <= age && age < bounds[k + 1]) bin = k;
            }
            if (bin < 0) expectedOutside++; else expected[bin]++;
        }
        for (int k = 0; k < GetFloorCount(); k++) {
            if (histogram->GetCount(k) != expected[k]) return false;
        }
        return histogram->GetOutside() == expectedOutside;
    }

    // Время построения гистограммы на n случайных людях: хеш и дерево, в миллисекундах.
    void Compare(int n, double& hashMs, double& treeMs) const {
        MutableArraySequence<Person> people;
        MakePeople(people, n, Order::Random, 777);
        auto age = [](const Person& p) { return p.GetAge(CURRENT_YEAR); };
        for (int pass = 0; pass < 2; pass++) {
            auto start = std::chrono::steady_clock::now();
            Histogram<Person> h(bounds, boundCount, MakeCounts(pass == 1));
            h.SetSplit(splitLeft, splitRight);
            h.Build(people, age);
            auto finish = std::chrono::steady_clock::now();
            double ms = std::chrono::duration<double, std::milli>(finish - start).count();
            if (pass == 0) hashMs = ms; else treeMs = ms;
        }
    }

    // ---------- для отрисовки ----------
    int GetFloorCount() const { return boundCount - 1; }
    int GetBound(int i) const { return bounds[i]; }
    int GetBoundCount() const { return boundCount; }
    int GetResidents(int floor) const { return histogram->GetCount(floor); }
    int GetOutside() const { return histogram->GetOutside(); }
    int GetSettledCount() const { return settled->GetLength(); }
    int GetWaitingCount() const { return queue->GetLength() - nextInQueue; }
    bool UsesTree() const { return useTree; }

    bool HasCurrent() const { return hasCurrent; }
    const Person& GetCurrent() const { return current; }
    const std::vector<LiftStep>& GetSteps() const { return steps; }
    int GetCurrentBin() const { return currentBin; }
    int GetLastBin() const { return lastBin; }
};

#endif
