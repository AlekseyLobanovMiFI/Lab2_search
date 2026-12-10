#ifndef AVL_TREE_H
#define AVL_TREE_H

#include "binarySearchTree.h"

// AVL = BST + высота в узле + балансировка после каждого изменения.
template <class TKey, class TValue = Empty>
class AVLTree : public BinarySearchTree<TKey, TValue>{
protected:
    using Base = BinarySearchTree<TKey, TValue>;
    using Node = typename Base::Node;

    struct AvlNode : Node {
        int height;
        AvlNode(const TKey& k, const TValue& v) : Node(k, v), height(1){}
    };

    // все узлы AVL-дерева создаёт CreateNode, поэтому static_cast безопасен
    int Height(const Node* n) const{
        return n ? static_cast<const AvlNode*>(n)->height : 0;
    }
    void Update(Node* n){
        static_cast<AvlNode*>(n)->height = 1 + std::max(Height(n->left), Height(n->right));
    }
    int Balance(const Node* n) const{
        return Height(n->left) - Height(n->right);
    }

    Node* RotateRight(Node* y){
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        Update(y);
        Update(x);
        return x;
    }

    Node* RotateLeft(Node* y){
        Node* x = y->right;
        y->right = x->left;
        x->left = y;
        Update(y);
        Update(x);
        return x;
    }

    Node* CreateNode(const TKey& key, const TValue& value) const override{
        return new AvlNode(key, value);
    }

    Node* AfterChange(Node* n) override{
        Update(n);
        int b = Balance(n);
        if (b > 1){
            if (Balance(n->left) < 0){
                n->left = RotateLeft(n->left);     // большой поворот (зигзаг)
            }
            return RotateRight(n);
        }
        if (b < -1){
            if (Balance(n->right) > 0){
                n->right = RotateRight(n->right);
            }
            return RotateLeft(n);
        }
        return n;
    }

public:
    AVLTree() = default;

    // базовый конструктор копирования вызвал бы CreateNode из BST (обычные Node),
    // поэтому копируем здесь, когда объект уже AVLTree
    AVLTree(const AVLTree& other) : Base(){
        this->root = this->CloneNode(other.root);
        this->count = other.count;
    }
    AVLTree(AVLTree&& other) noexcept : Base(std::move(other)){}

    AVLTree& operator=(AVLTree other){
        std::swap(this->root, other.root);
        std::swap(this->count, other.count);
        return *this;
    }

    // высота хранится в корне — O(1)
    int GetHeight() const {
        return Height(this->root);
    }
};

#endif
