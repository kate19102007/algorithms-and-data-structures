#include <iostream>
#ifdef _WIN32
#include <windows.h>   // лише для налаштування кодування консолі
#endif
using namespace std;

/* ================= допоміжні функції виведення ================= */
// вивід рядка, доповненого пробілами до ширини w (рахуємо символи UTF-8)
void put(const char* s, int w) {
    cout << s;
    int len = 0;
    for (const char* p = s; *p; ++p)
        if ((((unsigned char)*p) & 0xC0) != 0x80) ++len;
    for (; len < w; ++len) cout << ' ';
}
void putInt(int v, int w) {
    char buf[16]; int i = 15; buf[i] = 0;
    long long x = v; bool neg = x < 0; if (neg) x = -x;
    if (x == 0) buf[--i] = '0';
    while (x > 0) { buf[--i] = char('0' + x % 10); x /= 10; }
    if (neg) buf[--i] = '-';
    put(buf + i, w);
}

/* ====================== ДВІЙКОВЕ ДЕРЕВО ПОШУКУ ====================== */
struct BNode { int key; BNode* l, * r; };

BNode* bstInsert(BNode* t, int k) {           // повторно ключ не вставляємо
    if (!t) { BNode* n = new BNode; n->key = k; n->l = n->r = 0; return n; }
    if (k < t->key) t->l = bstInsert(t->l, k);
    else if (k > t->key) t->r = bstInsert(t->r, k);
    return t;
}
bool bstSearch(BNode* t, int k) {
    while (t) {
        if (k == t->key) return true;
        t = (k < t->key) ? t->l : t->r;
    }
    return false;
}
BNode* bstMin(BNode* t) { while (t->l) t = t->l; return t; }
BNode* bstRemove(BNode* t, int k) {
    if (!t) return 0;
    if (k < t->key) t->l = bstRemove(t->l, k);
    else if (k > t->key) t->r = bstRemove(t->r, k);
    else {
        if (!t->l) { BNode* r = t->r; delete t; return r; }
        if (!t->r) { BNode* l = t->l; delete t; return l; }
        BNode* m = bstMin(t->r);
        t->key = m->key;
        t->r = bstRemove(t->r, m->key);
    }
    return t;
}
void bstFree(BNode* t) {
    if (!t) return;
    bstFree(t->l); bstFree(t->r); delete t;
}
int bstCount(BNode* t) { return t ? 1 + bstCount(t->l) + bstCount(t->r) : 0; }
int bstHeight(BNode* t) {
    if (!t) return 0;
    int a = bstHeight(t->l), b = bstHeight(t->r);
    return 1 + (a > b ? a : b);
}
int bstCountEven(BNode* t) {                  // завдання А
    if (!t) return 0;
    return (t->key % 2 == 0 ? 1 : 0) + bstCountEven(t->l) + bstCountEven(t->r);
}
void bstMerge(BNode*& dst, BNode* src) {      // завдання Б
    if (!src) return;
    dst = bstInsert(dst, src->key);
    bstMerge(dst, src->l);
    bstMerge(dst, src->r);
}
int bstRange(BNode* t, int a, int b) {        // завдання В (в порядку зростання)
    if (!t) return 0;
    int c = 0;
    if (t->key > a) c += bstRange(t->l, a, b);
    if (t->key >= a && t->key <= b) { cout << t->key << ' '; ++c; }
    if (t->key < b) c += bstRange(t->r, a, b);
    return c;
}
void bstPrint(BNode* root) {
    int n = bstCount(root);
    if (n == 0) { cout << "(порожнє дерево)\nвисота: 0\n"; return; }
    put("вузол", 8); put("рівень", 8); put("батько", 8); put("бік", 8); put("ключ", 8); cout << '\n';
    BNode** q = new BNode * [n]; int* lv = new int[n], * par = new int[n], * sd = new int[n];
    int head = 0, tail = 0, h = 0;
    q[tail] = root; lv[tail] = 1; par[tail] = 0; sd[tail] = 0; ++tail;
    while (head < tail) {
        BNode* x = q[head];
        putInt(head + 1, 8); putInt(lv[head], 8);
        if (par[head]) { putInt(par[head], 8); put(sd[head] == 0 ? "лівий" : "правий", 8); }
        else { put("-", 8); put("-", 8); }
        putInt(x->key, 8); cout << '\n';
        if (lv[head] > h) h = lv[head];
        if (x->l) { q[tail] = x->l; lv[tail] = lv[head] + 1; par[tail] = head + 1; sd[tail] = 0; ++tail; }
        if (x->r) { q[tail] = x->r; lv[tail] = lv[head] + 1; par[tail] = head + 1; sd[tail] = 1; ++tail; }
        ++head;
    }
    cout << "висота: " << h << '\n';
    delete[] q; delete[] lv; delete[] par; delete[] sd;
}

/* ========================= ЧЕРВОНО-ЧОРНЕ ДЕРЕВО ========================= */
struct RNode { int key; bool red; RNode* l, * r, * p; };
struct RBTree { RNode* root; RNode* nil; };

void rbInit(RBTree& t) {
    t.nil = new RNode;
    t.nil->key = 0; t.nil->red = false;
    t.nil->l = t.nil->r = t.nil->p = t.nil;
    t.root = t.nil;
}
void rotL(RBTree& t, RNode* x) {
    RNode* y = x->r;
    x->r = y->l;
    if (y->l != t.nil) y->l->p = x;
    y->p = x->p;
    if (x->p == t.nil) t.root = y;
    else if (x == x->p->l) x->p->l = y;
    else x->p->r = y;
    y->l = x; x->p = y;
}
void rotR(RBTree& t, RNode* x) {
    RNode* y = x->l;
    x->l = y->r;
    if (y->r != t.nil) y->r->p = x;
    y->p = x->p;
    if (x->p == t.nil) t.root = y;
    else if (x == x->p->r) x->p->r = y;
    else x->p->l = y;
    y->r = x; x->p = y;
}
RNode* rbFind(RBTree& t, int k) {
    RNode* x = t.root;
    while (x != t.nil && x->key != k) x = (k < x->key) ? x->l : x->r;
    return x;
}
bool rbSearch(RBTree& t, int k) { return rbFind(t, k) != t.nil; }

void rbInsertFix(RBTree& t, RNode* z) {
    while (z->p->red) {
        if (z->p == z->p->p->l) {
            RNode* y = z->p->p->r;
            if (y->red) { z->p->red = false; y->red = false; z->p->p->red = true; z = z->p->p; }
            else {
                if (z == z->p->r) { z = z->p; rotL(t, z); }
                z->p->red = false; z->p->p->red = true; rotR(t, z->p->p);
            }
        }
        else {
            RNode* y = z->p->p->l;
            if (y->red) { z->p->red = false; y->red = false; z->p->p->red = true; z = z->p->p; }
            else {
                if (z == z->p->l) { z = z->p; rotR(t, z); }
                z->p->red = false; z->p->p->red = true; rotL(t, z->p->p);
            }
        }
    }
    t.root->red = false;
}
bool rbInsert(RBTree& t, int k) {             // false, якщо ключ уже є
    RNode* y = t.nil, * x = t.root;
    while (x != t.nil) {
        y = x;
        if (k == x->key) return false;
        x = (k < x->key) ? x->l : x->r;
    }
    RNode* z = new RNode;
    z->key = k; z->red = true; z->l = z->r = t.nil; z->p = y;
    if (y == t.nil) t.root = z;
    else if (k < y->key) y->l = z;
    else y->r = z;
    rbInsertFix(t, z);
    return true;
}
void rbTransplant(RBTree& t, RNode* u, RNode* v) {
    if (u->p == t.nil) t.root = v;
    else if (u == u->p->l) u->p->l = v;
    else u->p->r = v;
    v->p = u->p;
}
void rbRemoveFix(RBTree& t, RNode* x) {
    while (x != t.root && !x->red) {
        if (x == x->p->l) {
            RNode* w = x->p->r;
            if (w->red) { w->red = false; x->p->red = true; rotL(t, x->p); w = x->p->r; }
            if (!w->l->red && !w->r->red) { w->red = true; x = x->p; }
            else {
                if (!w->r->red) { w->l->red = false; w->red = true; rotR(t, w); w = x->p->r; }
                w->red = x->p->red; x->p->red = false; w->r->red = false;
                rotL(t, x->p); x = t.root;
            }
        }
        else {
            RNode* w = x->p->l;
            if (w->red) { w->red = false; x->p->red = true; rotR(t, x->p); w = x->p->l; }
            if (!w->r->red && !w->l->red) { w->red = true; x = x->p; }
            else {
                if (!w->l->red) { w->r->red = false; w->red = true; rotL(t, w); w = x->p->l; }
                w->red = x->p->red; x->p->red = false; w->l->red = false;
                rotR(t, x->p); x = t.root;
            }
        }
    }
    x->red = false;
}
bool rbRemove(RBTree& t, int k) {
    RNode* z = rbFind(t, k);
    if (z == t.nil) return false;
    RNode* y = z, * x;
    bool yRed = y->red;
    if (z->l == t.nil) { x = z->r; rbTransplant(t, z, z->r); }
    else if (z->r == t.nil) { x = z->l; rbTransplant(t, z, z->l); }
    else {
        y = z->r;
        while (y->l != t.nil) y = y->l;
        yRed = y->red; x = y->r;
        if (y->p == z) x->p = y;
        else { rbTransplant(t, y, y->r); y->r = z->r; y->r->p = y; }
        rbTransplant(t, z, y);
        y->l = z->l; y->l->p = y; y->red = z->red;
    }
    delete z;
    if (!yRed) rbRemoveFix(t, x);
    t.nil->p = t.nil;
    return true;
}
void rbFreeNodes(RBTree& t, RNode* x) {
    if (x == t.nil) return;
    rbFreeNodes(t, x->l); rbFreeNodes(t, x->r); delete x;
}
void rbFree(RBTree& t) {
    rbFreeNodes(t, t.root);
    delete t.nil;
    t.root = t.nil = 0;
}
int rbCount(RBTree& t, RNode* x) { return x == t.nil ? 0 : 1 + rbCount(t, x->l) + rbCount(t, x->r); }
int rbHeight(RBTree& t, RNode* x) {
    if (x == t.nil) return 0;
    int a = rbHeight(t, x->l), b = rbHeight(t, x->r);
    return 1 + (a > b ? a : b);
}
int rbCountEven(RBTree& t, RNode* x) {        // завдання А
    if (x == t.nil) return 0;
    return (x->key % 2 == 0 ? 1 : 0) + rbCountEven(t, x->l) + rbCountEven(t, x->r);
}
void rbMerge(RBTree& dst, RBTree& src, RNode* x) {   // завдання Б
    if (x == src.nil) return;
    rbInsert(dst, x->key);
    rbMerge(dst, src, x->l);
    rbMerge(dst, src, x->r);
}
int rbRange(RBTree& t, RNode* x, int a, int b) {     // завдання В
    if (x == t.nil) return 0;
    int c = 0;
    if (x->key > a) c += rbRange(t, x->l, a, b);
    if (x->key >= a && x->key <= b) { cout << x->key << ' '; ++c; }
    if (x->key < b) c += rbRange(t, x->r, a, b);
    return c;
}
void rbPrint(RBTree& t) {
    int n = rbCount(t, t.root);
    if (n == 0) { cout << "(порожнє дерево)\nвисота: 0\n"; return; }
    put("вузол", 8); put("рівень", 8); put("батько", 8); put("бік", 8); put("ключ", 8); put("колір", 8); cout << '\n';
    RNode** q = new RNode * [n]; int* lv = new int[n], * par = new int[n], * sd = new int[n];
    int head = 0, tail = 0, h = 0;
    q[tail] = t.root; lv[tail] = 1; par[tail] = 0; sd[tail] = 0; ++tail;
    while (head < tail) {
        RNode* x = q[head];
        putInt(head + 1, 8); putInt(lv[head], 8);
        if (par[head]) { putInt(par[head], 8); put(sd[head] == 0 ? "лівий" : "правий", 8); }
        else { put("-", 8); put("-", 8); }
        putInt(x->key, 8); put(x->red ? "червоний" : "чорний", 8); cout << '\n';
        if (lv[head] > h) h = lv[head];
        if (x->l != t.nil) { q[tail] = x->l; lv[tail] = lv[head] + 1; par[tail] = head + 1; sd[tail] = 0; ++tail; }
        if (x->r != t.nil) { q[tail] = x->r; lv[tail] = lv[head] + 1; par[tail] = head + 1; sd[tail] = 1; ++tail; }
        ++head;
    }
    cout << "висота: " << h << '\n';
    delete[] q; delete[] lv; delete[] par; delete[] sd;
}

/* ============================ 2-3-4 ДЕРЕВО ============================ */
struct N234 { int n; int k[3]; N234* c[4]; };

// чорний вузол разом із червоними дітьми -> один вузол 2-3-4 дерева
N234* convert(RBTree& t, RNode* x) {
    if (x == t.nil) return 0;
    RNode* ch[4]; int keys[3]; int nk = 0, nc = 0;
    if (x->l->red) { ch[nc++] = x->l->l; keys[nk++] = x->l->key; ch[nc++] = x->l->r; }
    else ch[nc++] = x->l;
    keys[nk++] = x->key;
    if (x->r->red) { ch[nc++] = x->r->l; keys[nk++] = x->r->key; ch[nc++] = x->r->r; }
    else ch[nc++] = x->r;

    N234* v = new N234;
    v->n = nk;
    for (int i = 0; i < 3; ++i) v->k[i] = (i < nk) ? keys[i] : 0;
    for (int i = 0; i < 4; ++i) v->c[i] = 0;
    for (int i = 0; i < nc; ++i) v->c[i] = convert(t, ch[i]);
    return v;
}
void free234(N234* v) {
    if (!v) return;
    for (int i = 0; i <= v->n; ++i) free234(v->c[i]);
    delete v;
}
int count234(N234* v) {
    if (!v) return 0;
    int s = 1;
    for (int i = 0; i <= v->n; ++i) s += count234(v->c[i]);
    return s;
}
void print234(N234* root) {
    int n = count234(root);
    if (n == 0) { cout << "(порожнє дерево)\nвисота: 0\n"; return; }
    put("вузол", 8); put("рівень", 8); put("батько", 8); put("нащадок", 9); put("ключі", 8); cout << '\n';
    N234** q = new N234 * [n]; int* lv = new int[n], * par = new int[n], * ix = new int[n];
    int head = 0, tail = 0, h = 0;
    q[tail] = root; lv[tail] = 1; par[tail] = 0; ix[tail] = 0; ++tail;
    while (head < tail) {
        N234* x = q[head];
        putInt(head + 1, 8); putInt(lv[head], 8);
        if (par[head]) { putInt(par[head], 8); putInt(ix[head], 9); }
        else { put("-", 8); put("-", 9); }
        for (int i = 0; i < x->n; ++i) { cout << x->k[i]; if (i + 1 < x->n) cout << ' '; }
        cout << '\n';
        if (lv[head] > h) h = lv[head];
        for (int i = 0; i <= x->n; ++i)
            if (x->c[i]) { q[tail] = x->c[i]; lv[tail] = lv[head] + 1; par[tail] = head + 1; ix[tail] = i + 1; ++tail; }
        ++head;
    }
    cout << "висота: " << h << '\n';
    delete[] q; delete[] lv; delete[] par; delete[] ix;
}

/* =============================== ГОЛОВНА ЧАСТИНА =============================== */
BNode* bT1 = 0; BNode* bT2 = 0;
RBTree rT1, rT2;

void showAll() {
    cout << "\n--- Двійкове дерево пошуку, T1 ---\n"; bstPrint(bT1);
    cout << "\n--- Двійкове дерево пошуку, T2 ---\n"; bstPrint(bT2);
    cout << "\n--- Червоно-чорне дерево, T1 ---\n"; rbPrint(rT1);
    cout << "\n--- Червоно-чорне дерево, T2 ---\n"; rbPrint(rT2);
}
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // виведення українською
    SetConsoleCP(CP_UTF8);         // введення
#endif
    rbInit(rT1); rbInit(rT2);

    int n1, n2, a, b, x;
    cout << "Перший набір (кількість, ключі): ";
    cin >> n1;
    for (int i = 0; i < n1; ++i) { cin >> x; bT1 = bstInsert(bT1, x); rbInsert(rT1, x); }
    cout << "Другий набір (кількість, ключі): ";
    cin >> n2;
    for (int i = 0; i < n2; ++i) { cin >> x; bT2 = bstInsert(bT2, x); rbInsert(rT2, x); }
    cout << "a b (a <= b): ";
    cin >> a >> b;
    if (a > b) { int tmp = a; a = b; b = tmp; }

    cout << "\n===== Початкові дерева =====";
    showAll();

    /* ---------- Завдання А ---------- */
    cout << "\n===== Завдання А: кількість парних ключів дерева T =====\n";
    cout << "Двійкове дерево пошуку: " << bstCountEven(bT1) << '\n';
    cout << "Червоно-чорне дерево:   " << rbCountEven(rT1, rT1.root) << '\n';
    showAll();

    /* ---------- Завдання Б ---------- */
    cout << "\n===== Завдання Б: вставити в T1 усі ключі T2 =====\n";
    bstMerge(bT1, bT2);
    rbMerge(rT1, rT2, rT2.root);
    cout << "Результат: немає (змінилось дерево T1)\n";
    showAll();

    /* ---------- Завдання В ---------- */
    cout << "\n===== Завдання В: ключі T з проміжку [" << a << ", " << b << "] =====\n";
    cout << "Двійкове дерево пошуку: ";
    if (bstRange(bT1, a, b) == 0) cout << "немає";
    cout << '\n';
    cout << "Червоно-чорне дерево:   ";
    if (rbRange(rT1, rT1.root, a, b) == 0) cout << "немає";
    cout << '\n';
    showAll();

    /* ---------- Завдання Г ---------- */
    cout << "\n===== Завдання Г: червоно-чорне дерево T -> 2-3-4 дерево =====\n";
    cout << "\n--- Дерево T до перетворення (червоно-чорне) ---\n";
    rbPrint(rT1);
    N234* t234 = convert(rT1, rT1.root);
    cout << "\n--- Дерево T після перетворення (2-3-4) ---\n";
    print234(t234);
    showAll();

    /* ---------- звільнення пам'яті ---------- */
    free234(t234);
    bstFree(bT1); bstFree(bT2);
    rbFree(rT1); rbFree(rT2);
    return 0;
}
