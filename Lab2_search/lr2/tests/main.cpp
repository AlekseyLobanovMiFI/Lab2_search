#include <iostream>
#include <stdexcept>
#include <string>

#include "iDictionary.h"
#include "hashFunctions.h"
#include "hashTable.h"
#include "sortedSequence.h"
#include "person.h"
#include "binarySearchTree.h"
#include "avlTree.h"
#include "treeDictionary.h"
#include "histogram.h"
#include "houseModel.h"
#include <sstream>
#include <map>

// ---------- мини-проверялка ----------
int passed = 0, failed = 0;

void Check(bool condition, const std::string& name) {
    if (condition) {
        passed++;
        std::cout << "  [OK]   " << name << "\n";
    } else {
        failed++;
        std::cout << "  [FAIL] " << name << "\n";
    }
}

// true, если выражение бросило исключение
template <class F>
bool Throws(F action) {
    try { action(); } catch (const std::exception&) { return true; }
    return false;
}

int BadHash(const int&) { return 0; }      // все ключи в одну корзину
int NegHash(const int& k) { return -k; }   // отрицательный хеш

// ---------- хеш-таблица ----------
void TestHashTable() {
    std::cout << "HashTable\n";

    HashTable<int, int> t(&HashInt, 10);
    Check(t.GetCount() == 0 && t.GetCapacity() == 10, "empty table: count 0, capacity 10");
    t.Add(1990, 5);
    t.Add(2001, 7);
    Check(t.ContainsKey(1990) && !t.ContainsKey(1985), "ContainsKey");
    Check(t.Get(2001) == 7 && t.GetCount() == 2, "Get + count");
    Check(Throws([&] { t.Add(1990, 1); }), "Add duplicate -> exception");
    Check(Throws([&] { t.Get(12345); }), "Get missing -> exception");
    t.Remove(1990);
    Check(!t.ContainsKey(1990) && t.Get(2001) == 7, "Remove does not touch neighbours");
    Check(Throws([&] { t.Remove(1990); }), "Remove missing -> exception");

    HashTable<int, int> big(&HashInt, 10);
    for (int i = 0; i < 1000; i++) big.Add(i, i * 10);
    Check(big.GetCount() == 1000 && big.GetCapacity() > 1000, "grows on 1000 items");
    bool allFound = true;
    for (int i = 0; i < 1000; i++) allFound = allFound && big.Get(i) == i * 10;
    Check(allFound, "all 1000 found after rehash");
    int capBefore = big.GetCapacity();
    for (int i = 0; i < 990; i++) big.Remove(i);
    Check(big.GetCapacity() < capBefore && big.Get(995) == 9950, "shrinks after removals");

    HashTable<int, int> bad(&BadHash, 4);
    for (int i = 0; i < 100; i++) bad.Add(i, i);
    bool badOk = true;
    for (int i = 0; i < 100; i++) badOk = badOk && bad.Get(i) == i;
    Check(badOk, "bad hash (all collide) still works");

    HashTable<int, int> neg(&NegHash, 10);
    neg.Add(7, 70);
    Check(neg.Get(7) == 70, "negative hash handled");

    HashTable<std::string, int> names(&HashString, 4);
    names.Add("Ivanov", 1);
    names.Add("Petrov", 2);
    Check(names.Get("Ivanov") == 1 && names.Get("Petrov") == 2, "string keys");
}

// ---------- отсортированная последовательность ----------
void TestSortedSequence() {
    std::cout << "SortedSequence\n";

    SortedSequence<int> empty;
    Check(empty.GetIsEmpty() && empty.GetLength() == 0, "empty sequence");
    Check(Throws([&] { empty.GetFirst(); }), "GetFirst on empty -> exception");
    Check(empty.IndexOf(5) == -1, "IndexOf on empty -> -1");

    int a[] = {3, 7, 7, 12, 15, 15, 15, 21};
    SortedSequence<int> s(a, 8);
    Check(s.LowerBound(15) == 4 && s.UpperBound(15) == 7, "Lower/Upper bound of 15");
    Check(s.LowerBound(10) == 3 && s.UpperBound(10) == 3, "bounds of missing 10");
    Check(s.LowerBound(1) == 0 && s.UpperBound(21) == 8, "bounds at edges");
    Check(s.IndexOf(15) == 4 && s.IndexOf(10) == -1 && s.IndexOf(100) == -1, "IndexOf");

    s.SetSplit(618, 382);
    Check(s.LowerBound(15) == 4 && s.UpperBound(15) == 7, "golden ratio: same answers");
    s.SetSplit(1, 3);
    Check(s.LowerBound(15) == 4 && s.UpperBound(15) == 7, "1:3 split: same answers");
    Check(Throws([&] { s.SetSplit(0, 1); }), "SetSplit(0,1) -> exception");

    int bad[] = {3, 12, 7};
    Check(Throws([&] { SortedSequence<int> x(bad, 3); }), "unsorted array -> exception");

    SortedSequence<int> added;
    int values[] = {5, 1, 9, 5, 3};
    for (int v : values) added.Add(v);
    Check(added.GetLength() == 5 && added.Get(0) == 1 && added.Get(1) == 3 &&
          added.Get(2) == 5 && added.Get(3) == 5 && added.Get(4) == 9, "Add keeps order: 1 3 5 5 9");

    SortedSequence<int>* range = s.GetRange(7, 15);
    Check(range->GetLength() == 6 && range->GetFirst() == 7 && range->GetLast() == 15, "GetRange(7,15)");
    delete range;

    SortedSequence<int>* none = s.GetRange(8, 11);
    Check(none->GetIsEmpty(), "GetRange with nothing inside -> empty");
    delete none;

    SortedSequence<int>* reversed = s.GetRange(15, 7);
    Check(reversed->GetIsEmpty(), "GetRange(a > b) -> empty");
    delete reversed;

    Check(Throws([&] { s.GetSubsequence(3, 2); }), "GetSubsequence(3,2) -> exception");

    ISortedSequence<int>* viaInterface = &s;           // работа через интерфейс
    ISortedSequence<int>* piece = viaInterface->GetSubsequence(1, 4);
    Check(viaInterface->IndexOf(12) == 3 && piece->GetLength() == 4 && piece->GetFirst() == 7,
          "works through ISortedSequence*");
    delete piece;                                        // виртуальный деструктор -> корректно

    SortedSequence<int> r;
    SortedSequence<int>* part = s.GetRange(7, 15);
    SortedSequence<int>* all = s.GetRange(0, 100);
    r = *part;
    r = *all;
    delete part;
    delete all;
    Check(r.GetLength() == 8, "assignment of result (operator=)");
}

// ---------- Person ----------
void TestPerson() {
    std::cout << "Person\n";

    Person p("Ivan", "Petrovich", "Ivanov", 1990);
    Check(p.GetFullName() == "Ivanov Ivan Petrovich", "GetFullName");
    Check(p.GetFIO() == "Ivanov I.P.", "GetFIO");

    Person noMiddle("Ivan", "", "Ivanov", 1990);
    Check(noMiddle.GetFIO() == "Ivanov I.", "GetFIO without middle name");
    Check(noMiddle.GetFullName() == "Ivanov Ivan", "GetFullName without middle name");

    Check(p.GetAge(2026) == 36, "GetAge");
    Check(Throws([&] { p.GetAge(1980); }), "GetAge before birth -> exception");

    Person empty;
    Check(empty.GetLastName().empty() && empty.GetBirthYear() == 0, "default constructor");

    MutableArraySequence<Person> people;
    people.Append(p);
    people.Append(Person("Anna", "Sergeevna", "Petrova", 2001));
    Check(people.GetLength() == 2 && people[1].GetLastName() == "Petrova", "Person in MutableArraySequence");
}

// ---------- обычное дерево поиска ----------
void TestBinarySearchTree() {
    std::cout << "BinarySearchTree\n";

    BinarySearchTree<int> t;
    Check(t.GetCount() == 0, "empty tree: count 0");

    int vals[] = {50, 30, 70, 20, 40, 60, 80};
    for (int v : vals) t.Add(v);
    Check(t.GetCount() == 7, "Add: count 7");
    Check(t.Contains(40) && !t.Contains(45), "Contains");
    Check(t.Contains(20) && t.Contains(80) && !t.Contains(10) && !t.Contains(90), "Contains: leaves and outside values");
    Check(Throws([&] { t.Add(30); }), "Add duplicate -> exception");
    Check(t.GetCount() == 7, "count unchanged after failed Add");

    std::string order;
    t.ForEachKey([&](const int& x) { order += std::to_string(x) + " "; });
    Check(order == "20 30 40 50 60 70 80 ", "ForEach: in-order is sorted");

    int sum = 0;
    t.ForEachKey([&](const int& x) { sum += x; });
    Check(sum == 350, "ForEach: sum via lambda");

}

// ---------- AVL-дерево ----------
void TestAVLTree() {
    std::cout << "AVLTree\n";

    AVLTree<int> asc;
    for (int i = 1; i <= 100; i++) asc.Add(i);
    Check(asc.GetHeight() == 7 && asc.GetCount() == 100, "sorted input 1..100: height 7 ");

    AVLTree<int> desc;
    for (int i = 100; i >= 1; i--) desc.Add(i);
    Check(desc.GetHeight() == 7, "reverse input 100..1: height 7");

    AVLTree<int> zig;
    zig.Add(30); zig.Add(10); zig.Add(20);
    Check(zig.GetHeight() == 2, "zigzag 30,10,20: double rotation, height 2");

    std::string order;
    asc.ForEachKey([&](const int& x) { order += std::to_string(x) + " "; });
    std::string expected;
    for (int i = 1; i <= 100; i++) expected += std::to_string(i) + " ";
    Check(order == expected, "rotations keep in-order sorted");

    bool allFound = true;
    for (int i = 1; i <= 100; i++) allFound = allFound && asc.Contains(i);
    Check(allFound && !asc.Contains(0) && !asc.Contains(101), "all found after rotations");

    Check(Throws([&] { asc.Add(50); }), "AVL: duplicate -> exception");

    BinarySearchTree<int>* viaBase = new AVLTree<int>();
    for (int i = 1; i <= 100; i++) viaBase->Add(i);
    Check(static_cast<AVLTree<int>*>(viaBase)->GetHeight() == 7, "virtual AfterChange works through base pointer");
    delete viaBase;
}

// ---------- удаление из деревьев ----------
void TestTreeRemove() {
    std::cout << "Tree Remove\n";

    // обычное дерево:        50
    //                      /    \
    //                    30      70
    //                   /  \    /  \
    //                 20   40  60   80
    //                            \
    //                             65
    BinarySearchTree<int> t;
    int vals[] = {50, 30, 70, 20, 40, 60, 80, 65};
    for (int v : vals) t.Add(v);

    t.Remove(20);   // лист
    Check(!t.Contains(20) && t.GetCount() == 7, "remove leaf (20)");

    t.Remove(60);   // один ребёнок (65)
    Check(!t.Contains(60) && t.Contains(65) && t.GetCount() == 6, "remove node with one child (60)");

    t.Remove(50);   // корень с двумя детьми -> преемник 65
    std::string order;
    t.ForEachKey([&](const int& x) { order += std::to_string(x) + " "; });
    Check(!t.Contains(50) && order == "30 40 65 70 80 ", "remove root with two children (50)");

    Check(Throws([&] { t.Remove(12345); }), "remove missing -> exception");
    Check(t.GetCount() == 5, "count unchanged after failed Remove");

    int rest[] = {30, 40, 65, 70, 80};
    for (int v : rest) t.Remove(v);
    Check(t.GetCount() == 0 && !t.Contains(7), "remove everything -> empty tree");
    t.Add(7);
    Check(t.Contains(7) && t.GetCount() == 1, "tree works again after emptying");

    // AVL: удаление половины не ломает баланс и порядок
    AVLTree<int> a;
    for (int i = 1; i <= 100; i++) a.Add(i);
    for (int i = 1; i <= 50; i++) a.Remove(i);
    std::string order2, expected2;
    a.ForEachKey([&](const int& x) { order2 += std::to_string(x) + " "; });
    for (int i = 51; i <= 100; i++) expected2 += std::to_string(i) + " ";
    Check(a.GetCount() == 50 && order2 == expected2, "AVL: remove 1..50, order 51..100");
    Check(a.GetHeight() <= 7, "AVL: still balanced after removals");

    // AVL: много случайных операций против простого массива-эталона
    AVLTree<int> r;
    bool present[1000] = {false};
    int expectedCount = 0;
    unsigned seed = 12345;
    bool ok = true;
    for (int step = 0; step < 20000; step++) {
        seed = seed * 1103515245u + 12345u;
        int v = (seed >> 8) % 1000;
        if (present[v]) { r.Remove(v); present[v] = false; expectedCount--; }
        else            { r.Add(v);    present[v] = true;  expectedCount++; }
        ok = ok && r.GetCount() == expectedCount && r.Contains(v) == present[v];
    }
    for (int v = 0; v < 1000; v++) ok = ok && r.Contains(v) == present[v];
    Check(ok, "AVL: 20000 random Add/Remove match reference");
    Check(r.GetHeight() <= 13, "AVL: height stays logarithmic under random ops");
}

// ---------- словарь на дереве ----------
void TestTreeDictionary() {
    std::cout << "TreeDictionary\n";

    TreeDictionary<int, int> d;
    Check(d.GetCount() == 0, "empty dictionary");
    d.Add(1990, 5);
    d.Add(2001, 7);
    Check(d.ContainsKey(1990) && !d.ContainsKey(1985), "ContainsKey");
    Check(d.Get(2001) == 7 && d.GetCount() == 2, "Get + count");
    Check(Throws([&] { d.Add(1990, 1); }), "Add duplicate key -> exception");
    Check(d.Get(1990) == 5, "value unchanged after failed Add");
    Check(Throws([&] { d.Get(12345); }), "Get missing -> exception");
    d.Remove(1990);
    Check(!d.ContainsKey(1990) && d.Get(2001) == 7 && d.GetCount() == 1, "Remove does not touch neighbours");
    Check(Throws([&] { d.Remove(1990); }), "Remove missing -> exception");

    TreeDictionary<std::string, Person> people;
    people.Add("Ivanov", Person("Ivan", "Petrovich", "Ivanov", 1990));
    people.Add("Petrova", Person("Anna", "Sergeevna", "Petrova", 2001));
    Check(people.Get("Petrova").GetBirthYear() == 2001, "string keys, Person values");

    IDictionary<int, int>* viaInterface = new TreeDictionary<int, int>();
    for (int i = 0; i < 100; i++) viaInterface->Add(i, i * i);
    Check(viaInterface->Get(9) == 81 && viaInterface->GetCount() == 100, "works through IDictionary*");
    delete viaInterface;

    // сверка со std::map на случайных операциях
    TreeDictionary<int, int> r;
    std::map<int, int> ref;
    unsigned seed = 777;
    bool ok = true;
    for (int step = 0; step < 20000; step++) {
        seed = seed * 1103515245u + 12345u;
        int k = (seed >> 8) % 2000;
        if (ref.count(k)) {
            ok = ok && r.Get(k) == ref[k];
            r.Remove(k); ref.erase(k);
        } else {
            r.Add(k, step); ref[k] = step;
        }
        ok = ok && r.GetCount() == (int)ref.size() && r.ContainsKey(k) == (ref.count(k) == 1);
    }
    for (auto& kv : ref) ok = ok && r.Get(kv.first) == kv.second;
    Check(ok, "20000 random operations match std::map");
}

// ---------- гистограмма ----------
void TestHistogram() {
    std::cout << "Histogram\n";

    // возраст на 2026 год: 16, 18, 26, 36, 76, 126
    MutableArraySequence<Person> people;
    people.Append(Person("A", "", "A", 2010));
    people.Append(Person("B", "", "B", 2008));
    people.Append(Person("C", "", "C", 2000));
    people.Append(Person("D", "", "D", 1990));
    people.Append(Person("E", "", "E", 1950));
    people.Append(Person("F", "", "F", 1900));
    auto age = [](const Person& p) { return p.GetAge(2026); };

    int bounds[] = {0, 18, 30, 60, 120};   // [0,18) [18,30) [30,60) [60,120)
    for (int useTree = 0; useTree <= 1; useTree++) {
        std::string which = useTree ? " (tree)" : " (hash)";
        Histogram<Person> h(bounds, 5, MakeCounts(useTree == 1));
        h.Build(people, age);
        Check(h.GetBinCount() == 4, "4 bins from 5 bounds" + which);
        Check(h.GetCount(0) == 1 && h.GetCount(1) == 2 && h.GetCount(2) == 1 && h.GetCount(3) == 1,
              "counts 1 2 1 1 (age 18 goes to [18,30))" + which);
        Check(h.GetOutside() == 1, "age 126 is outside" + which);
        Check(h.GetLow(1) == 18 && h.GetHigh(1) == 30, "bin 1 = [18, 30)" + which);
    }

    // признак задаётся параметром: тот же список, но по году рождения
    int years[] = {1900, 1960, 2000, 2030};
    Histogram<Person> byYear(years, 4, MakeCounts(false));
    byYear.Build(people, [](const Person& p) { return p.GetBirthYear(); });
    Check(byYear.GetCount(0) == 2 && byYear.GetCount(1) == 1 && byYear.GetCount(2) == 3,
          "other criterion: birth year");

    // пустой диапазон -> 0, а не исключение
    int wide[] = {0, 10, 1000};
    Histogram<Person> w(wide, 3, MakeCounts(true));
    w.Build(people, age);
    Check(w.GetCount(0) == 0 && w.GetCount(1) == 6, "empty bin gives 0");

    Check(Throws([&] { int one[] = {5}; Histogram<Person> bad(one, 1, MakeCounts(true)); }), "less than 2 bounds -> exception");
    Check(Throws([&] { int uns[] = {0, 30, 18}; Histogram<Person> bad(uns, 3, MakeCounts(true)); }), "unsorted bounds -> exception");

    std::ostringstream out;
    Histogram<Person> printed(bounds, 5, MakeCounts(true));
    printed.Build(people, age);
    printed.Print(out);
    Check(out.str().find("[18, 30)") != std::string::npos && out.str().find("**  2") != std::string::npos,
          "Print shows ranges and stars");

    // большие случайные данные: хеш и дерево дают те же счётчики, что и простой подсчёт
    MutableArraySequence<int> nums;
    unsigned seed = 2026;
    for (int i = 0; i < 10000; i++) {
        seed = seed * 1103515245u + 12345u;
        nums.Append((int)((seed >> 8) % 1200) - 100);       // от -100 до 1099
    }
    int b[] = {0, 1, 7, 100, 101, 500, 999};               // неравные диапазоны
    int expected[6] = {0}, expectedOutside = 0;
    for (int i = 0; i < nums.GetLength(); i++) {
        int v = nums.Get(i), bin = -1;
        for (int k = 0; k < 6; k++) if (b[k] <= v && v < b[k + 1]) bin = k;
        if (bin < 0) expectedOutside++; else expected[bin]++;
    }
    bool ok = true;
    for (int useTree = 0; useTree <= 1; useTree++) {
        Histogram<int> hn(b, 7, MakeCounts(useTree == 1));
        hn.Build(nums, [](const int& x) { return x; });
        for (int k = 0; k < 6; k++) ok = ok && hn.GetCount(k) == expected[k];
        ok = ok && hn.GetOutside() == expectedOutside;
    }
    Check(ok, "10000 random values, uneven bins: hash and tree match brute force");
}

// ---------- логика окна «Дом поколений» ----------
void TestHouseModel() {
    std::cout << "HouseModel\n";

    HouseModel m;
    int bad[] = {0, 30, 18};
    Check(!m.Configure(bad, 3, false, 1, 1).empty(), "bounds must increase");
    int one[] = {5};
    Check(!m.Configure(one, 1, false, 1, 1).empty(), "at least two bounds");

    int b[] = {0, 18, 30, 45, 60, 75, 101};
    int lefts[] = {1, 618, 1}, rights[] = {1, 382, 3};
    bool liftAgrees = true, verified = true;
    for (int s = 0; s < 3; s++) {
        for (int tree = 0; tree <= 1; tree++) {
            m.Configure(b, 7, tree == 1, lefts[s], rights[s]);
            m.GeneratePeople(300, 10 + s);
            m.AddPerson(Person("", "", "Edge", 2008));        // ровно 18 лет
            while (m.TakeNext()) {
                int bin = m.GetCurrentBin();
                int before = bin >= 0 ? m.GetResidents(bin) : m.GetOutside();
                m.Commit();
                int after = bin >= 0 ? m.GetResidents(bin) : m.GetOutside();
                liftAgrees = liftAgrees && after == before + 1;
            }
            verified = verified && m.Verify() && m.GetSettledCount() == 301;
        }
    }
    Check(liftAgrees, "lift floor (binary search steps) = floor counted by Histogram");
    Check(verified, "Verify: histogram matches brute force, all splits and dictionaries");

    m.Configure(b, 7, false, 1, 1);
    m.AddPerson(Person("", "", "X", 2026 - 26));               // 26 лет -> [18, 30)
    m.TakeNext();
    Check(m.GetCurrentBin() == 1 && m.GetSteps().size() == 3, "26 years: floor [18,30) in 3 steps");
}


// ---------- копирование, перемещение, словарь снаружи ----------
void TestCopyMove() {
    std::cout << "Copy / move\n";

    BinarySearchTree<int> a;
    for (int x : {5, 3, 8, 1}) a.Add(x);
    BinarySearchTree<int> b = a;          // копия
    b.Add(100); b.Remove(3);
    Check(a.Contains(3) && !a.Contains(100) && a.GetCount() == 4, "BST copy is independent");
    BinarySearchTree<int> c = std::move(b);
    Check(c.GetCount() == 4 && b.GetCount() == 0 && !b.Contains(5), "BST move takes nodes");
    c = a;
    Check(c.GetCount() == 4 && c.Contains(3), "BST copy assignment");

    AVLTree<int> av;
    for (int i = 1; i <= 100; i++) av.Add(i);
    AVLTree<int> avc = av;
    for (int i = 101; i <= 200; i++) avc.Add(i);   // копия должна балансироваться как AVL
    Check(av.GetCount() == 100 && avc.GetCount() == 200, "AVL copy is independent");
    Check(avc.GetHeight() <= 9, "AVL copy keeps balancing (heights stored)");
    AVLTree<int> avm = std::move(avc);
    Check(avm.GetCount() == 200 && avc.GetCount() == 0, "AVL move");


    HashTable<int, int> h(&HashInt, 4);
    for (int i = 0; i < 50; i++) h.Add(i, i * i);
    HashTable<int, int> hc = h;
    hc.Remove(7); hc.Add(1000, 1);
    Check(h.ContainsKey(7) && !h.ContainsKey(1000) && h.GetCount() == 50, "HashTable copy is independent");
    HashTable<int, int> hm = std::move(hc);
    Check(hm.GetCount() == 50 && hc.GetCount() == 0, "HashTable move");
    hc.Add(1, 1);
    Check(hc.Get(1) == 1, "moved-from HashTable still usable");
    hm = h;
    Check(hm.Get(7) == 49 && hm.GetCount() == 50, "HashTable copy assignment");

    IDictionary<int, int>* orig = new TreeDictionary<int, int>();
    orig->Add(1, 10);
    IDictionary<int, int>* cl = orig->Clone();
    cl->Add(2, 20);
    Check(orig->GetCount() == 1 && cl->GetCount() == 2, "Clone through interface");
    delete orig; delete cl;

    MutableArraySequence<int> nums;
    for (int i = 0; i < 30; i++) nums.Append(i);
    int bnd[] = {0, 10, 20, 30};
    Histogram<int> hist(bnd, 4, MakeCounts(false));
    hist.Build(nums, [](const int& x) { return x; });
    Histogram<int> hcopy = hist;
    hcopy.Build(nums, [](const int& x) { return x; });
    Check(hist.GetCount(0) == 10 && hcopy.GetCount(0) == 20, "Histogram copy is independent");

    Check(Throws([&] { Histogram<int> bad(bnd, 4, nullptr); }), "null dictionary -> exception");
    Check(Throws([&] {
        std::unique_ptr<IDictionary<int, int>> d(new HashTable<int, int>(&HashInt, 4));
        d->Add(0, 5);
        Histogram<int> bad(bnd, 4, std::move(d));
    }), "non-empty dictionary -> exception");
}


// ---------- дерево «ключ → значение»: сравниваются только ключи ----------
void TestKeyValueTree() {
    std::cout << "Key-value tree\n";

    // значение Person не умеет сравниваться (нет operator<) — и не должно:
    // порядок задают только ключи (год рождения)
    AVLTree<int, Person> byYear;
    byYear.Add(1990, Person("Ivan", "", "Sidorov", 1990));
    byYear.Add(2005, Person("Petr", "", "Abramov", 2005));
    byYear.Add(1970, Person("Anna", "", "Kuznetsova", 1970));
    std::string order;
    byYear.ForEach([&](const int& year, const Person& p) { order += std::to_string(year) + ":" + p.GetLastName() + " "; });
    Check(order == "1970:Kuznetsova 1990:Sidorov 2005:Abramov ", "ordered by key, value is not compared");

    const Person* found = byYear.Find(2005);
    Check(found && found->GetLastName() == "Abramov", "Find by key returns value");
    Check(byYear.Find(1800) == nullptr, "Find missing key -> nullptr");
    Check(Throws([&] { byYear.Add(1990, Person("Y", "", "Y", 1990)); }), "duplicate key -> exception");

    byYear.Remove(1990);
    Check(byYear.GetCount() == 2 && !byYear.Contains(1990) && byYear.Find(2005)->GetLastName() == "Abramov",
          "Remove by key keeps other pairs");

    // удаление узла с двумя детьми переносит и ключ, и значение преемника
    BinarySearchTree<int, std::string> t;
    for (int k : {50, 30, 70, 60, 80}) t.Add(k, "v" + std::to_string(k));
    t.Remove(50);
    Check(t.Find(60) && *t.Find(60) == "v60" && *t.Find(70) == "v70", "two-children remove moves key and value");

    // строковые ключи: порядок по алфавиту
    AVLTree<std::string, int> words;
    words.Add("pear", 3); words.Add("apple", 1); words.Add("melon", 2);
    order.clear();
    words.ForEachKey([&](const std::string& w) { order += w + " "; });
    Check(order == "apple melon pear ", "string keys in alphabetical order");

    // множество: TValue = Empty, значение не передаём
    AVLTree<int> set;
    for (int i = 1; i <= 100; i++) set.Add(i);
    Check(set.GetCount() == 100 && set.Contains(42) && set.GetHeight() == 7, "set (no value) is a balanced AVL");

    // копия независима и хранит и ключи, и значения
    AVLTree<int, Person> copy = byYear;
    copy.Remove(2005);
    Check(byYear.Contains(2005) && !copy.Contains(2005) && copy.Find(1970)->GetLastName() == "Kuznetsova",
          "copy of key-value tree is independent");
}

int main() {
    TestHashTable();
    TestSortedSequence();
    TestPerson();
    TestBinarySearchTree();
    TestAVLTree();
    TestTreeRemove();
    TestTreeDictionary();
    TestHistogram();
    TestCopyMove();
    TestKeyValueTree();
    TestHouseModel();
    std::cout << "\nPassed: " << passed << ", failed: " << failed << "\n";
    return failed == 0 ? 0 : 1;
}
