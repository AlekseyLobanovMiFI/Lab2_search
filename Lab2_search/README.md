# Лабораторные, 3 семестр — «Информатика (организация и поиск данных)»

Лобанов Алексей, Б25-527.

## Структура

```
common/                 общее для всех лаб (пригодится в ЛР-1 и ЛР-3)
  sequences/            DynamicArray, Sequence, ArraySequence, MutableArraySequence
  trees/                BinarySearchTree, AVLTree
  dictionaries/         IDictionary, Pair, хеш-функции, HashTable, TreeDictionary
  data/                 Person, генератор тестовых данных
lr2/                    ЛР-2: поиск, задача «гистограмма»
  src/                  ISortedSequence + SortedSequence (бинарный поиск), Histogram, логика окна
  gui/                  окно «Дом поколений» (WinAPI)
  tests/                автотесты
  bench/                замеры и графики
  TZ.md                 техническое задание
build/                  сюда собираются .exe (в git не попадает)
```

Каждая лаба собирается отдельно и подключает из `common/` только нужное.

## Сборка ЛР-2 (MinGW, из корня репозитория)

В VS Code: Ctrl+Shift+B → «ЛР-2: собрать тесты» / «собрать окно» / «собрать замеры».

Вручную:

```
set INC=-Icommon/sequences -Icommon/trees -Icommon/dictionaries -Icommon/data -Ilr2/src
g++ -std=c++14 -g -Wall -Wextra %INC% lr2/tests/main.cpp -static-libgcc -static-libstdc++ -o build/tests.exe
g++ -std=c++14 -O2 %INC% lr2/gui/gui.cpp -mwindows -lgdi32 -static-libgcc -static-libstdc++ -o build/gui.exe
g++ -std=c++14 -O2 %INC% -Ilr2/bench lr2/bench/bench.cpp -static-libgcc -static-libstdc++ -o build/bench.exe
```

Замеры: запустить `build/bench.exe` из папки `build`, потом там же `python ../lr2/bench/plot_results.py` (графики появятся рядом с results.csv).

Linux / WSL (санитайзеры): `g++ -std=c++14 -g -fsanitize=address,undefined $INC lr2/tests/main.cpp -o build/tests && ./build/tests`
