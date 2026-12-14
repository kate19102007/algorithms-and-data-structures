// Варіант 13: B-tree (t = 3) + quadtree над [0,100]x[0,100], місткість листка 2, 25 записів
// Завдання А: запис із найбільшим ключем <= K
// Завдання Б: точки у вікні [x, x+30] x [y, y+30]
// Завдання В: запис із точкою q

#include <algorithm>
#include <iostream>
#include <memory>
#include <queue>
#include <random>
#include <set>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const int N = 25;          // кількість записів
const int T = 3;           // мінімальний степінь B-tree
const int LEAF_CAP = 2;    // місткість листка quadtree
const int WIN = 30;        // розмір вікна
const double LO = 0, HI = 100;

struct Record {
    int id;   // номер запису (1..N)
    int key;  // ключ 1..100
    int x, y; // точка 0..100
};

vector<Record> recs;

// ======================= B-tree =======================
struct BNode {
    bool leaf = true;
    vector<int> keys;  // ключі
    vector<int> rid;   // індекси записів у recs
    vector<unique_ptr<BNode>> ch;
};

class BTree {
public:
    unique_ptr<BNode> root;
    BTree() : root(new BNode()) {}

    void insert(int r) {
        int k = recs[r].key;
        if ((int)root->keys.size() == 2 * T - 1) {
            auto s = make_unique<BNode>();
            s->leaf = false;
            s->ch.push_back(move(root));
            splitChild(s.get(), 0);
            root = move(s);
        }
        insertNonFull(root.get(), k, r);
    }

    // Завдання А: найбільший ключ <= K. Повертає індекс запису або -1
    int floorSearch(int K) const { return floorRec(root.get(), K); }

    void print() const {
        queue<pair<const BNode*, int>> q;
        q.push({ root.get(), 0 });
        int curLevel = -1;
        while (!q.empty()) {
            auto [node, lvl] = q.front();
            q.pop();
            if (lvl != curLevel) {
                curLevel = lvl;
                cout << "  Рівень " << lvl << ": ";
            }
            else {
                cout << "  ";
            }
            cout << "[";
            for (size_t i = 0; i < node->keys.size(); i++) {
                if (i) cout << " ";
                cout << node->keys[i];
            }
            cout << "]";
            for (auto& c : node->ch) q.push({ c.get(), lvl + 1 });
            if (!q.empty() && q.front().second != lvl) cout << "\n";
        }
        cout << "\n";
    }

private:
    static void splitChild(BNode* x, int i) {
        BNode* y = x->ch[i].get();
        auto z = make_unique<BNode>();
        z->leaf = y->leaf;
        // z отримує останні T-1 ключів y
        z->keys.assign(y->keys.begin() + T, y->keys.end());
        z->rid.assign(y->rid.begin() + T, y->rid.end());
        if (!y->leaf) {
            for (int j = T; j < 2 * T; j++) z->ch.push_back(move(y->ch[j]));
            y->ch.resize(T);
        }
        int medKey = y->keys[T - 1];
        int medRid = y->rid[T - 1];
        y->keys.resize(T - 1);
        y->rid.resize(T - 1);
        x->keys.insert(x->keys.begin() + i, medKey);
        x->rid.insert(x->rid.begin() + i, medRid);
        x->ch.insert(x->ch.begin() + i + 1, move(z));
    }

    static void insertNonFull(BNode* x, int k, int r) {
        int i = (int)x->keys.size() - 1;
        if (x->leaf) {
            x->keys.push_back(0);
            x->rid.push_back(0);
            while (i >= 0 && k < x->keys[i]) {
                x->keys[i + 1] = x->keys[i];
                x->rid[i + 1] = x->rid[i];
                i--;
            }
            x->keys[i + 1] = k;
            x->rid[i + 1] = r;
        }
        else {
            while (i >= 0 && k < x->keys[i]) i--;
            i++;
            if ((int)x->ch[i]->keys.size() == 2 * T - 1) {
                splitChild(x, i);
                if (k > x->keys[i]) i++;
            }
            insertNonFull(x->ch[i].get(), k, r);
        }
    }

    static int floorRec(const BNode* x, int K) {
        // i — перший ключ, що > K
        size_t i = 0;
        while (i < x->keys.size() && x->keys[i] <= K) i++;
        int best = (i > 0) ? x->rid[i - 1] : -1;
        if (!x->leaf) {
            int fromChild = floorRec(x->ch[i].get(), K);
            if (fromChild != -1) best = fromChild;  // у дитині ключі більші за keys[i-1]
        }
        return best;
    }
};

// ======================= Quadtree =======================
struct QNode {
    double x0, y0, x1, y1;
    bool leaf = true;
    vector<int> pts;  // індекси записів
    unique_ptr<QNode> ch[4];  // 0: ПдЗ, 1: ПдС, 2: ПнЗ, 3: ПнС
    QNode(double a, double b, double c, double d) : x0(a), y0(b), x1(c), y1(d) {}
};

class QuadTree {
public:
    unique_ptr<QNode> root;
    QuadTree() : root(new QNode(LO, LO, HI, HI)) {}

    void insert(int r) { insertRec(root.get(), r); }

    // Завдання Б
    void window(double wx0, double wy0, double wx1, double wy1, vector<int>& out) const {
        windowRec(root.get(), wx0, wy0, wx1, wy1, out);
    }

    // Завдання В: запис із точкою (x, y), або -1
    int findPoint(int x, int y) const {
        const QNode* n = root.get();
        while (!n->leaf) n = n->ch[quadrant(n, x, y)].get();
        for (int r : n->pts)
            if (recs[r].x == x && recs[r].y == y) return r;
        return -1;
    }

    void print() const {
        queue<pair<const QNode*, int>> q;
        q.push({ root.get(), 0 });
        int curLevel = -1;
        while (!q.empty()) {
            auto [n, lvl] = q.front();
            q.pop();
            if (lvl != curLevel) {
                curLevel = lvl;
                cout << "  Рівень " << lvl << ":\n";
            }
            cout << "    [" << n->x0 << "," << n->x1 << "]x[" << n->y0 << "," << n->y1 << "] ";
            if (n->leaf) {
                cout << "листок, точки:";
                if (n->pts.empty()) cout << " (порожньо)";
                for (int r : n->pts) cout << " (" << recs[r].x << "," << recs[r].y << ")";
                cout << "\n";
            }
            else {
                cout << "внутрішній вузол, область поділено на 4\n";
                for (int i = 0; i < 4; i++) q.push({ n->ch[i].get(), lvl + 1 });
            }
        }
    }

private:
    static int quadrant(const QNode* n, int x, int y) {
        double mx = (n->x0 + n->x1) / 2, my = (n->y0 + n->y1) / 2;
        return (x >= mx ? 1 : 0) | (y >= my ? 2 : 0);
    }

    static void insertRec(QNode* n, int r) {
        if (n->leaf) {
            if ((int)n->pts.size() < LEAF_CAP) {
                n->pts.push_back(r);
                return;
            }
            // переповнення -> поділ на 4 квадранти
            double mx = (n->x0 + n->x1) / 2, my = (n->y0 + n->y1) / 2;
            n->ch[0] = make_unique<QNode>(n->x0, n->y0, mx, my);
            n->ch[1] = make_unique<QNode>(mx, n->y0, n->x1, my);
            n->ch[2] = make_unique<QNode>(n->x0, my, mx, n->y1);
            n->ch[3] = make_unique<QNode>(mx, my, n->x1, n->y1);
            n->leaf = false;
            vector<int> old = move(n->pts);
            n->pts.clear();
            for (int p : old) insertRec(n->ch[quadrant(n, recs[p].x, recs[p].y)].get(), p);
        }
        insertRec(n->ch[quadrant(n, recs[r].x, recs[r].y)].get(), r);
    }

    static void windowRec(const QNode* n, double wx0, double wy0, double wx1, double wy1,
        vector<int>& out) {
        if (n->x1 < wx0 || n->x0 > wx1 || n->y1 < wy0 || n->y0 > wy1) return;
        if (n->leaf) {
            for (int r : n->pts)
                if (recs[r].x >= wx0 && recs[r].x <= wx1 && recs[r].y >= wy0 && recs[r].y <= wy1)
                    out.push_back(r);
            return;
        }
        for (int i = 0; i < 4; i++) windowRec(n->ch[i].get(), wx0, wy0, wx1, wy1, out);
    }
};

// ======================= Введення =======================
int readInt(const string& prompt, int lo, int hi) {
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= lo && v <= hi) return v;
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "  Помилка: введіть ціле число від " << lo << " до " << hi << ".\n";
    }
}

void generateRecords() {
    mt19937 rng(random_device{}());
    vector<int> keys(100);
    for (int i = 0; i < 100; i++) keys[i] = i + 1;
    shuffle(keys.begin(), keys.end(), rng);  // унікальні ключі
    set<pair<int, int>> used;
    uniform_int_distribution<int> d(0, 100);
    for (int i = 0; i < N; i++) {
        int x, y;
        do {
            x = d(rng);
            y = d(rng);
        } while (used.count({ x, y }));
        used.insert({ x, y });
        recs.push_back({ i + 1, keys[i], x, y });
    }
}

void inputRecords() {
    set<int> keys;
    set<pair<int, int>> pts;
    for (int i = 1; i <= N; i++) {
        while (true) {
            cout << "Запис №" << i << ":\n";
            int k = readInt("  ключ (1..100): ", 1, 100);
            int x = readInt("  x (0..100): ", 0, 100);
            int y = readInt("  y (0..100): ", 0, 100);
            if (keys.count(k)) {
                cout << "  Такий ключ уже є, введіть запис ще раз.\n";
                continue;
            }
            if (pts.count({ x, y })) {
                cout << "  Така точка вже є, введіть запис ще раз.\n";
                continue;
            }
            keys.insert(k);
            pts.insert({ x, y });
            recs.push_back({ i, k, x, y });
            break;
        }
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    cout << "Варіант 13: B-tree (t=3) + quadtree, місткість листка 2, " << N << " записів\n\n";
    int mode = readInt("Записи: 1 - згенерувати, 2 - ввести з клавіатури: ", 1, 2);
    if (mode == 1) generateRecords();
    else inputRecords();

    cout << "\nЗаписи (№: ключ, точка):\n";
    for (auto& r : recs)
        cout << "  №" << r.id << ": key=" << r.key << " (" << r.x << "," << r.y << ")\n";

    BTree bt;
    QuadTree qt;
    for (int i = 0; i < (int)recs.size(); i++) {
        bt.insert(i);
        qt.insert(i);
    }

    cout << "\n=== B-tree (t = 3), ключі за рівнями ===\n";
    bt.print();
    cout << "\n=== Quadtree, вузли за рівнями ===\n";
    qt.print();

    cout << "\n=== Виконання завдань ===\n";
    while (true) {
        // Завдання А
        int K = readInt("\n[А] Введіть K: ", 0, 1000);
        int a = bt.floorSearch(K);
        if (a == -1) cout << "  Відповідь А: запису з ключем <= " << K << " немає.\n";
        else cout << "  Відповідь А: запис №" << recs[a].id << ", ключ " << recs[a].key << "\n";

        // Завдання Б
        int wx = readInt("[Б] Введіть x лівого нижнього кута вікна: ", 0, 100);
        int wy = readInt("[Б] Введіть y лівого нижнього кута вікна: ", 0, 100);
        vector<int> found;
        qt.window(wx, wy, wx + WIN, wy + WIN, found);
        sort(found.begin(), found.end());
        cout << "  Вікно [" << wx << "," << wx + WIN << "]x[" << wy << "," << wy + WIN << "]\n";
        if (found.empty()) cout << "  Відповідь Б: точок у вікні немає.\n";
        else {
            cout << "  Відповідь Б: знайдено " << found.size() << " точок:\n";
            for (int r : found)
                cout << "    (" << recs[r].x << "," << recs[r].y << ") - запис №" << recs[r].id
                << ", ключ " << recs[r].key << "\n";
        }

        // Завдання В
        int qx = readInt("[В] Введіть x точки q: ", 0, 100);
        int qy = readInt("[В] Введіть y точки q: ", 0, 100);
        int c = qt.findPoint(qx, qy);
        if (c == -1) cout << "  Відповідь В: запису з точкою (" << qx << "," << qy << ") немає.\n";
        else cout << "  Відповідь В: запис №" << recs[c].id << ", ключ " << recs[c].key << "\n";

        if (readInt("\nПовторити? (1 - так, 0 - ні): ", 0, 1) == 0) break;
    }
    return 0;
}
