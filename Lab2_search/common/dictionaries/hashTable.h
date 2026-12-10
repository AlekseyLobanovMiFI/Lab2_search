#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stdexcept>
#include <utility>
#include "iDictionary.h"
#include "mutableArraySequence.h"
#include "pair.h"


template <class TKey, class TElement>
class HashTable : public IDictionary<TKey, TElement> {
private:
    using Bucket = MutableArraySequence<Pair<TKey, TElement>>;   // одна корзина = список пар

    MutableArraySequence<Bucket> buckets;   // массив корзин
    int count;                                // сколько пар лежит всего
    int (*hashFunc)(const TKey&);             // указатель на хеш-функцию

    // номер корзины для ключа при заданной ёмкости;
    // поправка нужна, если хеш-функция вернула отрицательное число (-7 % 10 == -7 в C++)
    int IndexFor(const TKey& key, int capacity) const {
        int h = hashFunc(key) % capacity;
        return h < 0 ? h + capacity : h;
    }

    int IndexFor(const TKey& key) const {
        return IndexFor(key, buckets.GetLength());
    }

    // позиция ключа в корзине или -1, если ключа нет
    int FindInBucket(const Bucket& bucket, const TKey& key) const {
        for (int i = 0; i < bucket.GetLength(); i++) {
            if (bucket[i].key == key) {   // ссылка на пару, без копирования
                return i;
            }
        }
        return -1;
    }

    static const int P = 4; //коэффициент сжатия
    static const int Q = 2; //коэффициент расширения
    static const int MIN_CAPACITY = 4;

    void Rehash(int newCapacity) {
        MutableArraySequence<Bucket> newBuckets(newCapacity);

        // перекладываем каждую пару: номер корзины считаем заново от НОВОГО размера
        for (int i = 0; i < buckets.GetLength(); i++) {
            Bucket& oldBucket = buckets[i];
            for (int j = 0; j < oldBucket.GetLength(); j++) {
                int index = IndexFor(oldBucket[j].key, newCapacity);
                newBuckets[index].Append(std::move(oldBucket[j]));
            }
        }

        buckets = std::move(newBuckets);
    }

public:
    HashTable(int (*hashFunc)(const TKey&), int capacity) : buckets(capacity), count(0), hashFunc(hashFunc)
    {
        if (capacity <= 0) {
            throw std::invalid_argument("InvalidCapacity");
        }
    }

    ~HashTable()=default;

    // глубокая копия: свои корзины, в них копии пар
    HashTable(const HashTable& other) = default;

    // перемещение: забираем массив корзин; other получает новые пустые корзины,
    // чтобы им можно было пользоваться дальше (иначе % 0 в IndexFor)
    HashTable(HashTable&& other) : buckets(std::move(other.buckets)), count(other.count), hashFunc(other.hashFunc) {
        other.buckets = MutableArraySequence<Bucket>(MIN_CAPACITY);//нормальное пустое состояние
        other.count = 0;
    }

    // copy-and-swap
    HashTable& operator=(HashTable other) {
        std::swap(buckets, other.buckets);
        std::swap(count, other.count);
        std::swap(hashFunc, other.hashFunc);
        return *this;
    }

    HashTable* Clone() const override {
        return new HashTable(*this);
    }

    int GetCount() const override    { return count; }
    int GetCapacity() const override { return buckets.GetLength(); }

    TElement Get(const TKey& key) const override {
        const Bucket& bucket = buckets[IndexFor(key)];
        int pos = FindInBucket(bucket, key);
        if (pos == -1) {
            throw std::out_of_range("KeyNotFound");
        }
        return bucket[pos].value;
    }

    bool ContainsKey(const TKey& key) const override {
        return FindInBucket(buckets[IndexFor(key)], key) != -1;
    }

    void Add(const TKey& key, const TElement& elem) override {
        if (ContainsKey(key)) {
            throw std::invalid_argument("KeyAlreadyExists");
        }
        Bucket& bucket = buckets[IndexFor(key)];
        bucket.Append(Pair<TKey, TElement>{key, elem});
        count++;
        if (count == buckets.GetLength()) {
            Rehash(buckets.GetLength() * Q);
        }
    }

    void Remove(const TKey& key) override {
        Bucket& bucket = buckets[IndexFor(key)];
        int pos = FindInBucket(bucket, key);
        if (pos == -1) {
            throw std::out_of_range("KeyNotFound");
        }

        int last = bucket.GetLength() - 1;
        if (pos != last){
            bucket[pos] = std::move(bucket[last]);   // последнюю пару — на место удаляемой
        }
        bucket.RemoveLast();               // и отрезаем хвост
        count--;

        int cap = buckets.GetLength();
        if (count <= cap / P && cap / Q >= MIN_CAPACITY) {
            Rehash(cap / Q);
        }
    }
};

#endif
