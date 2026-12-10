#ifndef MUTABLE_ARRAY_SEQUENCE_H
#define MUTABLE_ARRAY_SEQUENCE_H

#include "arraySequence.h"

template<class T> class MutableArraySequence : public ArraySequence<T>{
private:

public:
    using ArraySequence<T>::operator[];

    void RemoveLast(){
        if (this->GetLength() == 0){
            throw std::out_of_range("EmptySequence");
        }
        this->ResizeSelf(this->GetLength() - 1);
    }

    virtual MutableArraySequence<T>* Instance() override { 
        return this; 
    }

    virtual MutableArraySequence<T>* CreateNewArray(const T* items, int cnt) const override{
        return new MutableArraySequence<T>(items, cnt);
    }

    virtual Sequence<T>* NewEmpty() const override {
        return new MutableArraySequence<T>();
    }

    MutableArraySequence (const T* items, int count) : ArraySequence<T>(items, count){};
    MutableArraySequence () : ArraySequence<T>(){};
    MutableArraySequence (const MutableArraySequence & seq) : ArraySequence<T>(seq){};
    MutableArraySequence (MutableArraySequence&& seq) = default;//hash
    MutableArraySequence& operator=(MutableArraySequence&&) = default;
    MutableArraySequence (int cnt) : ArraySequence<T>(cnt){};
    MutableArraySequence& operator=(const MutableArraySequence&) = default;   // копирует DynamicArray (глубоко)

};

#endif
