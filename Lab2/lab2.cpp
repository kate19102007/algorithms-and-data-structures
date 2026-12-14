// Варіант 13: однозв'язний список
// A: видалити перший додатний елемент
// Б: знайти найменший елемент
// В: перевірити за допомогою двох покажчиків, чи є цикл
#include <iostream>
#include <iomanip>
using namespace std;

struct Node {
    int val;
    Node* next;
};

struct List {
    Node* head = nullptr;
    Node* tail = nullptr;
    int size = 0;
};

long long hops = 0;  // лічильник переходів за покажчиком next

Node* step(Node* p) {  // єдине місце, де ми йдемо за next у задачах А, Б, В
    hops++;
    return p->next;
}

bool empty(const List& L) { return L.head == nullptr; }

void pushFront(List& L, int v) {
    Node* n = new Node{ v, L.head };
    L.head = n;
    if (!L.tail) L.tail = n;
    L.size++;
}

void pushBack(List& L, int v) {
    Node* n = new Node{ v, nullptr };
    if (L.tail) L.tail->next = n;
    else L.head = n;
    L.tail = n;
    L.size++;
}

void print(const List& L) {
    cout << "[";
    for (Node* p = L.head; p; p = p->next)
        cout << p->val << (p->next ? ", " : "");
    cout << "], length = " << L.size << "\n";
}

void clear(List& L) {
    while (L.head) {
        Node* t = L.head;
        L.head = L.head->next;
        delete t;
    }
    L.tail = nullptr;
    L.size = 0;
}
void makeCycle(List& L, int pos) {   // замкнути хвіст на вузол з індексом pos (з 0)
    Node* p = L.head;
    for (int i = 0; i < pos; i++)
        p = p->next;
    L.tail->next = p;
}

// Завдання А
bool removeFirstPositive(List& L, int& removed) {
    Node* prev = nullptr;
    Node* cur = L.head;
    while (cur && cur->val <= 0) {
        prev = cur;
        cur = step(cur);
    }
    if (!cur) return false;  // додатних немає
    Node* nxt = step(cur);
    if (prev) prev->next = nxt;
    else L.head = nxt;
    if (cur == L.tail) L.tail = prev;
    removed = cur->val;              // запам'ятати, що видаляємо
    delete cur;
    L.size--;
    return true;
}

// Завдання Б
bool findMin(const List& L, int& m) {
    if (empty(L)) return false;
    m = L.head->val;
    for (Node* p = step(L.head); p; p = step(p))
        if (p->val < m) m = p->val;
    return true;
}

// Завдання В: slow йде на 1 крок, fast — на 2
bool hasCycle(const List& L) {
    Node* slow = L.head;
    Node* fast = L.head;
    while (fast) {
        Node* f1 = step(fast);
        if (!f1) return false;
        fast = step(f1);
        slow = step(slow);
        if (slow == fast) return true;
    }
    return false;
}

int main() {
    List L;
    int data[] = { -3, -1, 4, -7, 2, 9, -5 };
    for (int x : data) pushBack(L, x);
    pushFront(L, -10);
	
	pushBack(L, -1);


    cout << "Initial list: ";
    print(L);

    long long hA, hB, hC;

    // А
    hops = 0;
    int removed = 0;
    bool okA = removeFirstPositive(L, removed);
    hA = hops;
    cout << "\nTask A) ";
    if (okA) cout << "Removed first positive element: " << removed << "\n   ";
    else cout << "No positive element found\n   ";
    print(L);

    // Б
    hops = 0;
    int m = 0;
    bool okB = findMin(L, m);
    hB = hops;
    cout << "\nTask B) Smallest element: ";
    if (okB) cout << m << "\n   "; else cout << "list is empty\n   ";
    print(L);

    // В: звичайний список (без циклу)
    hops = 0;
    bool cyc = hasCycle(L);
    hC = hops;
    cout << "\nTask C) Cycle in list: " << (cyc ? "yes" : "no") << "\n   ";
    print(L);

    makeCycle(L, 3);                 // хвіст замикається на вузол з індексом 3
    hops = 0;
    bool cyc2 = hasCycle(L);
    long long hC2 = hops;
    cout << "\nTask C) Cycle in list (after makeCycle): " << (cyc2 ? "yes" : "no") << "\n";
    L.tail->next = nullptr;          // ОБОВ'ЯЗКОВО розірвати цикл, інакше print() і clear() зациклюються
    print(L);

    cout << "\nPointer hops table:\n";
    cout << "+-----------------------------+----------+\n";
    cout << "| Task                        |     Hops |\n";
    cout << "+-----------------------------+----------+\n";
    cout << "| A (remove first positive)   | " << setw(8) << hA << " |\n";
    cout << "| B (smallest element)        | " << setw(8) << hB << " |\n";
    cout << "| C (no cycle)                | " << setw(8) << hC << " |\n";
    cout << "| C (with cycle)              | " << setw(8) << hC2 << " |\n";
    cout << "+-----------------------------+----------+\n";

    clear(L);
    cout << "\nAfter freeing memory: ";
    print(L);
    return 0;
}
