#ifndef HISTOGRAM_H
#define HISTOGRAM_H

#include <iostream>
#include <stdexcept>
#include <string>
#include "sequence.h"
#include "sortedSequence.h"
#include "iDictionary.h"
#include <memory>
#include <utility>

// Гистограмма: сколько объектов попало в каждый диапазон по выбранному признаку.
// Границы {0, 18, 30, 60} -> диапазоны [0,18), [18,30), [30,60).
// Результат: словарь "номер диапазона -> количество".
template <class T>
class Histogram {
private:
    SortedSequence<int> bounds;        // границы диапазонов (по возрастанию)
    std::unique_ptr<IDictionary<int, int>> counts;   // номер диапазона -> количество; какой словарь — решает вызывающий
    int outside;                       // сколько объектов не попало ни в один диапазон

    void Increment(int bin) {
        if (!counts->ContainsKey(bin)){
            counts->Add(bin, 1);
        }
        else{
            int old = counts->Get(bin);
            counts->Remove(bin);
            counts->Add(bin, old+1);
        }
    }

public:
    // boundsArr — отсортированные границы, n — сколько их (нужно минимум 2)
    // dict — ПУСТОЙ словарь, которым будет пользоваться гистограмма (хеш, дерево — любой IDictionary).
    // Гистограмма забирает его во владение (unique_ptr), удалять снаружи не нужно.
    Histogram(const int* boundsArr, int n, std::unique_ptr<IDictionary<int, int>> dict) : bounds(boundsArr, n), counts(std::move(dict)), outside(0) {
        if (n < 2) {
            throw std::invalid_argument("TooFewBounds");
        }
        if (!counts) {
            throw std::invalid_argument("NullDictionary");
        }
        if (counts->GetCount() != 0) {
            throw std::invalid_argument("DictionaryNotEmpty");
        }
    }

    // глубокая копия: Clone() создаёт словарь того же типа, что у other
    Histogram(const Histogram& other) : bounds(other.bounds), counts(other.counts->Clone()), outside(other.outside) {}

    Histogram(Histogram&& other) = default;   // unique_ptr просто переезжает

    Histogram& operator=(Histogram other) {    // copy-and-swap
        std::swap(bounds, other.bounds);
        std::swap(counts, other.counts);
        std::swap(outside, other.outside);
        return *this;
    }

    // Пропорция деления бинарного поиска по границам: (1,1) пополам, (618,382) золотое сечение, ...
    void SetSplit(int left, int right) {
        bounds.SetSplit(left, right);
    }

    template <class F>
    void Build(const Sequence<T>& items, const F& criterion) {
        for (int i=0; i<items.GetLength(); i++){
            int v = criterion(items.Get(i));
            if (v < bounds.GetFirst() || v >= bounds.GetLast()){
                outside++;
                continue;
            }
            int bin = bounds.UpperBound(v) - 1;
            Increment(bin);
        }
    }

    int GetBinCount() const {          // сколько диапазонов (границ на 1 меньше)
        return bounds.GetLength()-1;
    }

    int GetCount(int bin) const {      // сколько объектов в диапазоне; 0, если ключа нет
        if (!counts->ContainsKey(bin)){
            return 0;
        }
        return counts->Get(bin);
    }

    int GetLow(int bin) const {        // левая граница диапазона (входит)
        return bounds.Get(bin);
    }

    int GetHigh(int bin) const {       // правая граница диапазона (не входит)
        return bounds.Get(bin + 1);
    }

    int GetOutside() const {
        return outside;
    }

    // [18, 30)  *********  9
    // Если в каком-то диапазоне больше MAX_STARS объектов, звёздочки масштабируются:
    // самый большой столбик = MAX_STARS звёздочек, остальные пропорционально.
    void Print(std::ostream& out) const {
        const int MAX_STARS = 50;

        int maxCount = 0;
        for (int bin = 0; bin < GetBinCount(); bin++) {
            if (GetCount(bin) > maxCount) maxCount = GetCount(bin);
        }

        for (int bin = 0; bin < GetBinCount(); bin++) {
            int c = GetCount(bin);

            std::string range = "[" + std::to_string(GetLow(bin)) + ", " + std::to_string(GetHigh(bin)) + ")";
            out << range;
            for (int i = (int)range.size(); i < 14; i++) out << ' ';   // выравнивание колонки

            int stars = c;
            if (maxCount > MAX_STARS) {
                stars = (int)((long long)c * MAX_STARS / maxCount);
                if (c > 0 && stars == 0) stars = 1;                      // непустой столбик хотя бы с одной *
            }
            for (int i = 0; i < stars; i++) out << '*';
            out << "  " << c << "\n";
        }
        out << "outside: " << outside << "\n";
    }
};

#endif
