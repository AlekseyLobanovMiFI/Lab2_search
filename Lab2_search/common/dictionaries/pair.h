#ifndef PAIR_H
#define PAIR_H

// Пара «ключ — значение» для корзин хеш-таблицы.
template <class TKey, class TElement>
struct Pair {
    TKey key;
    TElement value;
};

#endif
