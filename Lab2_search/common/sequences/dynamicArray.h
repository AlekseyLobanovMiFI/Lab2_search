#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stdexcept>
#include <utility>

template <class T> class DynamicArray{
private:
    T* data;
    int size; 
    int capacity;

public:
    DynamicArray(const T* items, int count){
        if (count < 0){
            throw std::out_of_range("NegativeCount");
        }
        data =  new T [count];
        size = count;
        capacity = count;
        for (int i=0; i<size; i++){
            data[i] = items[i];
        }
    }

    DynamicArray(int size){
        if (size < 0){
            throw std::out_of_range("NegativeSize");
        }
        data = (size > 0) ? new T [size] : nullptr;
        this->size = size;
        this->capacity = size;
    }

    DynamicArray(const DynamicArray<T> & dynamicArray){
        data = new T [dynamicArray.size];
        size = dynamicArray.size;
        capacity = dynamicArray.size;
        for (int i=0; i<size; i++){
            data[i] = dynamicArray.data[i];
        }    
    }

    DynamicArray<T>& operator=(const DynamicArray<T>& other){
        if (this == &other){
            return *this;
        }
        T* newData = new T[other.size];
        for (int i = 0; i < other.size; i++){
            newData[i] = other.data[i];
        }
        delete [] data;
        data = newData;
        size = other.size;
        capacity = other.size;

        return *this;
    }

    DynamicArray(DynamicArray<T> && dynamicArray) noexcept : data(dynamicArray.data), size(dynamicArray.size), capacity(dynamicArray.capacity){
        dynamicArray.data = nullptr;
        dynamicArray.size = 0;
        dynamicArray.capacity = 0;
    }

    DynamicArray<T>& operator=(DynamicArray<T>&& other) noexcept{
        if (this == &other){
            return *this;
        }
        delete [] data;
        size = other.size;
        capacity = other.capacity;
        data = other.data;
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
        return *this;
    }

    ~DynamicArray(){
        delete [] data;
    }

    T Get(int index) const{
        if (index < 0 || index >= size){
            throw std::out_of_range("IndexOutOfRange");
        }
        return data[index];
    }

    T& operator[](int index){
        if (index<0 || index >= size){
            throw std::out_of_range("IndexOutOfRange");
        }
        return data[index];
    }

    const T& operator[](int index) const{
        if (index<0 || index >= size){
            throw std::out_of_range("IndexOutOfRange");
        }
        return data[index];
    }

    int GetSize() const{
        return size;
    }

    void Set(int index, const T& value){
        if (index < 0 || index >= size){
            throw std::out_of_range("IndexOutOfRange");
        }
        data[index] = value;
    }

    void Set(int index, T&& value){
        if (index < 0 || index >= size){
            throw std::out_of_range("IndexOutOfRange");
        }
        data[index] = std::move(value);
    }

    void Resize(int newSize){
        if (newSize > capacity){
            int newCapacity = newSize;
            if (newCapacity < capacity * 2){
                newCapacity = capacity * 2;
            }

            T* result = new T [newCapacity];
            for (int i=0; i<size; i++){
                result[i] = std::move(data[i]);
            }

            delete [] data;
            data = result;
            capacity = newCapacity;

        }

        size = newSize;
    }

};

#endif