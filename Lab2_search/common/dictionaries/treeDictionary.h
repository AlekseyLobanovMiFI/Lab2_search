#ifndef TREE_DICTIONARY_H
#define TREE_DICTIONARY_H

#include <stdexcept>
#include "iDictionary.h"
#include "avlTree.h"

// Словарь на AVL-дереве: дерево само хранит пары «ключ → значение»
// и сравнивает только ключи.
template <class TKey, class TElement>
class TreeDictionary : public IDictionary<TKey, TElement>{
private:
    AVLTree<TKey, TElement> tree;

public:
    int GetCount() const override{
        return tree.GetCount();
    }

    int GetCapacity() const override{
        return tree.GetCount();
    }

    void Add(const TKey& key, const TElement& element) override{
        tree.Add(key, element);
    }

    void Remove(const TKey& key) override{
        tree.Remove(key);
    }

    bool ContainsKey(const TKey& key) const override{
        return tree.Contains(key);
    }

    TElement Get(const TKey& key) const override{
        const TElement* value = tree.Find(key);
        if (!value){
            throw std::invalid_argument("KeyNotFound");
        }
        return *value;
    }

    // копирование/перемещение генерирует компилятор: он копирует поле tree,
    // а у AVLTree уже есть глубокое копирование
    TreeDictionary* Clone() const override{
        return new TreeDictionary(*this);
    }
};

#endif
