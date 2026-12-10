#ifndef BINARY_SEARCH_TREE_H
#define BINARY_SEARCH_TREE_H

#include <stdexcept>
#include <algorithm>
#include <utility>

// Пустое значение: дерево без значений — это множество ключей.
struct Empty {};

// Дерево поиска «ключ → значение».
// Порядок задаётся только ключами через operator< (требование к TKey).
// Значения дерево никогда не сравнивает, от TValue нужно только копирование.
// BinarySearchTree<int> (TValue = Empty) — множество чисел.
//
// Точки расширения для наследников:
//   CreateNode  — какой узел создать (AVL создаёт узел с высотой);
//   AfterChange — что сделать с узлом после вставки/удаления под ним (AVL балансирует).
template <class TKey, class TValue = Empty>
class BinarySearchTree{
protected:

    struct Node{
        TKey key;
        TValue value;
        Node* left;
        Node* right;
        Node(const TKey& k, const TValue& v) : key(k), value(v), left(nullptr), right(nullptr){}
        virtual ~Node() = default;   // наследник AvlNode удаляется через Node*
    };

    Node* root;
    int count;

    virtual Node* CreateNode(const TKey& key, const TValue& value) const {
        return new Node(key, value);
    }

    virtual Node* AfterChange(Node* n) {
        return n;                    // в обычном BST ничего не делаем
    }

    Node* InsertNode(Node* node, const TKey& key, const TValue& value){
        if (!node){
            return CreateNode(key, value);
        }
        if (key < node->key){
            node->left = InsertNode(node->left, key, value);
        }
        else if (node->key < key){
            node->right = InsertNode(node->right, key, value);
        }
        else{
            throw std::invalid_argument("KeyAlreadyExists");
        }
        return AfterChange(node);
    }

    Node* RemoveNode(Node* node, const TKey& key){
        if (!node){
            throw std::invalid_argument("KeyNotFound");
        }
        if (key < node->key){
            node->left = RemoveNode(node->left, key);
        }
        else if (node->key < key){
            node->right = RemoveNode(node->right, key);
        }
        else{
            if (!node->left || !node->right){
                Node* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }
            Node* next = MinNode(node->right);     // преемник
            node->key = next->key;
            node->value = next->value;
            node->right = RemoveNode(node->right, next->key);
        }
        return AfterChange(node);
    }

    Node* MinNode(Node* n) const{
        while (n->left){
            n = n->left;
        }
        return n;
    }

    Node* FindNode(const TKey& key) const{
        Node* cur = root;
        while (cur){
            if (key < cur->key){
                cur = cur->left;
            }
            else if (cur->key < key){
                cur = cur->right;
            }
            else{
                return cur;
            }
        }
        return nullptr;
    }

    // симметричный обход: левое → узел → правое, ключи по возрастанию
    template <typename F>
    void InOrder(Node* n, F& f) const {
        if (n) {
            InOrder(n->left, f);
            f(n->key, n->value);
            InOrder(n->right, f);
        }
    }

    void Clear(Node* n){
        if (n){
            Clear(n->left);
            Clear(n->right);
            delete n;
        }
    }

    // глубокая копия поддерева: новые узлы того же вида (CreateNode),
    // поэтому AVL-копия получит AvlNode
    Node* CloneNode(const Node* n) {
        if (!n){
            return nullptr;
        }
        Node* copy = CreateNode(n->key, n->value);
        copy->left = CloneNode(n->left);
        copy->right = CloneNode(n->right);
        return AfterChange(copy);   // в AVL пересчитает высоту (дерево уже сбалансировано)
    }

public:
    BinarySearchTree() : root(nullptr), count(0){}
    virtual ~BinarySearchTree(){ Clear(root); }

    // копирование: своё дерево из новых узлов
    // (в конструкторе виртуальные функции вызываются из BST,
    //  поэтому наследник копирует сам — см. AVLTree)
    BinarySearchTree(const BinarySearchTree& other) : root(nullptr), count(other.count){
        root = CloneNode(other.root);
    }

    // перемещение: забираем узлы, у other оставляем пустое дерево
    BinarySearchTree(BinarySearchTree&& other) noexcept : root(other.root), count(other.count){
        other.root = nullptr;
        other.count = 0;
    }

    // copy-and-swap: other уже копия (или перемещён), просто меняемся
    BinarySearchTree& operator=(BinarySearchTree other){
        std::swap(root, other.root);
        std::swap(count, other.count);
        return *this;
    }

    // для множества значение можно не передавать
    void Add(const TKey& key, const TValue& value = TValue()){
        root = InsertNode(root, key, value);
        count++;
    }

    void Remove(const TKey& key){
        root = RemoveNode(root, key);
        count--;
    }

    // указатель на значение по ключу или nullptr
    const TValue* Find(const TKey& key) const{
        Node* n = FindNode(key);
        return n ? &n->value : nullptr;
    }

    bool Contains(const TKey& key) const{
        return FindNode(key) != nullptr;
    }

    // обход по возрастанию ключей: f(key, value)
    template <typename F>
    void ForEach(F&& f) const{
        InOrder(root, f);
    }

    // обход по возрастанию, только ключи: f(key) — удобно для множества
    template <typename F>
    void ForEachKey(F&& f) const{
        auto onlyKey = [&f](const TKey& key, const TValue&) { f(key); };
        InOrder(root, onlyKey);
    }

    int GetCount() const{
        return count;
    }
};

#endif
