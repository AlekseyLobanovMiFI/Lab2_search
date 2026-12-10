#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <chrono>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <string>
#include "generator.h"
#include "hashTable.h"
#include "hashFunctions.h"
#include "binarySearchTree.h"
#include "avlTree.h"
#include "sortedSequence.h"
#include "histogram.h"
#include "houseModel.h"

// ---------- время ----------
// Среднее время одного запуска action в миллисекундах.
// Маленькие N повторяем несколько раз, иначе таймер не успевает ничего намерить.
template <class F>
double MeasureMs(F action, int repeats) {
    auto start = std::chrono::steady_clock::now();
    for (int r = 0; r < repeats; r++) {
        action();
    }
    auto finish = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(finish - start).count() / repeats;
}

inline int RepeatsFor(int n) {
    int r = 200000 / n;
    if (r < 1) r = 1;
    if (r > 50) r = 50;
    return r;
}

// ---------- сортировка слиянием (для построения SortedSequence из произвольного входа) ----------
inline void MergeSortRec(int* a, int* tmp, int lo, int hi) {   // [lo, hi)
    if (hi - lo < 2) return;
    int mid = lo + (hi - lo) / 2;
    MergeSortRec(a, tmp, lo, mid);
    MergeSortRec(a, tmp, mid, hi);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) tmp[k++] = (a[j] < a[i]) ? a[j++] : a[i++];
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi)  tmp[k++] = a[j++];
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}

inline void MergeSort(int* a, int n) {
    int* tmp = new int[n];
    MergeSortRec(a, tmp, 0, n);
    delete[] tmp;
}

// ---------- запись результатов ----------
class ResultWriter {
private:
    std::ofstream csv;
public:
    explicit ResultWriter(const std::string& fileName) : csv(fileName) {
        csv << "experiment,structure,order,n,total_ms,ns_per_op\n";
        std::cout << std::left << std::setw(11) << "experiment" << std::setw(16) << "structure"
                  << std::setw(12) << "order" << std::right << std::setw(9) << "n"
                  << std::setw(13) << "total_ms" << std::setw(12) << "ns/op" << "\n";
    }

    void Write(const std::string& experiment, const std::string& structure, Order order, int n, double ms) {
        double nsPerOp = ms * 1e6 / n;
        csv << experiment << "," << structure << "," << OrderName(order) << "," << n << ","
            << ms << "," << nsPerOp << "\n";
        csv.flush();
        std::cout << std::left << std::setw(11) << experiment << std::setw(16) << structure
                  << std::setw(12) << OrderName(order) << std::right << std::setw(9) << n
                  << std::setw(13) << std::fixed << std::setprecision(3) << ms
                  << std::setw(12) << std::setprecision(1) << nsPerOp << "\n";
        std::cout.unsetf(std::ios::fixed);
    }
};

// Обычное (несбалансированное) дерево на отсортированном входе вырождается в список:
// вставка O(n^2) и рекурсия глубины n. На больших N это минуты и переполнение стека,
// поэтому для упорядоченного входа его меряем только до этого порога.
const int BST_SORTED_LIMIT = 5000;

inline bool BstAllowed(Order order, int n) {
    return order == Order::Random || n <= BST_SORTED_LIMIT;
}

// ---------- 1. построение ----------
inline void BenchBuild(ResultWriter& out, Order order, int n, const MutableArraySequence<int>& keys) {
    int repeats = RepeatsFor(n);

    out.Write("build", "hash", order, n, MeasureMs([&] {
        HashTable<int, int> t(&HashInt, 8);
        for (int i = 0; i < n; i++) t.Add(keys[i], i);
    }, repeats));

    if (BstAllowed(order, n)) {
        int bstRepeats = (order == Order::Random) ? repeats : 1;   // на упорядоченном входе и так долго
        out.Write("build", "bst", order, n, MeasureMs([&] {
            BinarySearchTree<int> t;
            for (int i = 0; i < n; i++) t.Add(keys[i]);
        }, bstRepeats));
    }

    out.Write("build", "avl", order, n, MeasureMs([&] {
        AVLTree<int> t;
        for (int i = 0; i < n; i++) t.Add(keys[i]);
    }, repeats));

    // SortedSequence: скопировать -> отсортировать слиянием -> построить из готового массива
    out.Write("build", "sorted_seq", order, n, MeasureMs([&] {
        int* a = new int[n];
        for (int i = 0; i < n; i++) a[i] = keys[i];
        MergeSort(a, n);
        SortedSequence<int> s(a, n);
        delete[] a;
    }, repeats));
}

// ---------- 2. поиск ----------
// Все структуры строятся заранее (вне замера), потом ищем каждый ключ по одному разу
// в одном и том же случайном порядке.
inline void BenchSearch(ResultWriter& out, Order order, int n, const MutableArraySequence<int>& keys, unsigned seed) {
    MutableArraySequence<int> queries;
    for (int i = 0; i < n; i++) queries.Append(keys[i]);
    Shuffle(queries, seed + 1);

    int repeats = RepeatsFor(n);
    long long found = 0;   // копим результат, чтобы компилятор не выбросил поиск как «ненужный»

    HashTable<int, int> hash(&HashInt, 8);
    for (int i = 0; i < n; i++) hash.Add(keys[i], i);
    out.Write("search", "hash", order, n, MeasureMs([&] {
        for (int i = 0; i < n; i++) found += hash.ContainsKey(queries[i]);
    }, repeats));

    if (BstAllowed(order, n)) {
        BinarySearchTree<int> bst;
        for (int i = 0; i < n; i++) bst.Add(keys[i]);
        int bstRepeats = (order == Order::Random) ? repeats : 1;
        out.Write("search", "bst", order, n, MeasureMs([&] {
            for (int i = 0; i < n; i++) found += bst.Contains(queries[i]);
        }, bstRepeats));
    }

    AVLTree<int> avl;
    for (int i = 0; i < n; i++) avl.Add(keys[i]);
    out.Write("search", "avl", order, n, MeasureMs([&] {
        for (int i = 0; i < n; i++) found += avl.Contains(queries[i]);
    }, repeats));

    int* a = new int[n];
    for (int i = 0; i < n; i++) a[i] = keys[i];
    MergeSort(a, n);
    SortedSequence<int> seq(a, n);
    delete[] a;

    struct Split { const char* name; int left; int right; };
    const Split splits[] = { {"binary_1:1", 1, 1}, {"golden_618:382", 618, 382}, {"split_1:3", 1, 3} };
    for (const Split& s : splits) {
        seq.SetSplit(s.left, s.right);
        out.Write("search", s.name, order, n, MeasureMs([&] {
            for (int i = 0; i < n; i++) found += (seq.IndexOf(queries[i]) >= 0);
        }, repeats));
    }

    if (found < 0) std::cout << "";   // found используется — оптимизатор не выкинет циклы
}

// ---------- 3. гистограмма ----------
inline void BenchHistogram(ResultWriter& out, Order order, int n, unsigned seed) {
    MutableArraySequence<Person> people;
    MakePeople(people, n, order, seed);
    int ageBounds[] = {0, 18, 30, 45, 60, 75, 101};
    auto age = [](const Person& p) { return p.GetAge(2026); };
    int repeats = RepeatsFor(n);

    out.Write("histogram", "hash", order, n, MeasureMs([&] {
        Histogram<Person> h(ageBounds, 7, MakeCounts(false));
        h.Build(people, age);
    }, repeats));

    out.Write("histogram", "avl", order, n, MeasureMs([&] {
        Histogram<Person> h(ageBounds, 7, MakeCounts(true));
        h.Build(people, age);
    }, repeats));
}

// ---------- всё вместе ----------
inline void RunBenchmarks(const int* sizes, int sizeCount, const std::string& csvName) {
    ResultWriter out(csvName);
    const Order orders[] = {Order::Ascending, Order::Descending, Order::Random};
    unsigned seed = 2026;

    for (Order order : orders) {
        for (int k = 0; k < sizeCount; k++) {
            int n = sizes[k];
            MutableArraySequence<int> keys;
            MakeKeys(keys, n, order, seed + n);
            BenchBuild(out, order, n, keys);
            BenchSearch(out, order, n, keys, seed + n);
            BenchHistogram(out, order, n, seed + n);
        }
    }
    std::cout << "\nSaved to " << csvName << "\n";
}

#endif
