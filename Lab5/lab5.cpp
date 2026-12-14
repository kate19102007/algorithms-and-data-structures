// Варіант 13
// Генератор: квадратичний конгруентний метод, m = 2^16, d = 4, a = 5, c = 3, X0 = 9
//            X(n+1) = (d*X(n)^2 + a*X(n) + c) mod m
// Hash table: спрощена FNV-1a, cuckoo hashing, дві таблиці по 64 комірки
// Записів: 30
// Завдання А: запис за ключем K
// Завдання Б: записи, що містять хоча б одне зі слів w1, w2
// Завдання В: записи, що містять обидва слова w1 і w2

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cstdint>
#include <cmath>
#include <algorithm>

using namespace std;

// ---------------------------------------------------------------- генератор
class QuadGen {
public:
    static const uint32_t M = 65536;  // 2^16
    static const uint32_t D = 4, A = 5, C = 3;
    explicit QuadGen(uint32_t x0 = 9) : x(x0) {}
    uint32_t next() {
        x = (uint32_t)((uint64_t)D * x % M * x % M + (uint64_t)A * x + C) % M;
        return x;
    }
    // вибір числа з [0, n) за старшими бітами (молодші біти слабші)
    uint32_t pick(uint32_t n) { return (next() >> 4) % n; }
private:
    uint32_t x;
};

// ---------------------------------------------------------------- запис
struct Record {
    int id;                 // номер
    string key;             // 3-8 малих латинських літер
    vector<string> words;   // 3-6 слів з набору 15 слів
    string text() const {
        string s;
        for (size_t i = 0; i < words.size(); i++) {
            if (i) s += ' ';
            s += words[i];
        }
        return s;
    }
};

const vector<string> VOCAB = {
    "apple", "river", "stone", "cloud", "forest",
    "light", "music", "garden", "bridge", "winter",
    "silver", "dream", "ocean", "window", "story"
};

vector<Record> generateRecords(QuadGen& g, int count) {
    vector<Record> res;
    set<string> usedKeys;
    for (int i = 1; i <= count; i++) {
        Record r;
        r.id = i;
        do {
            int len = 3 + g.pick(6);  // 3..8
            r.key.clear();
            for (int j = 0; j < len; j++) r.key += char('a' + g.pick(26));
        } while (usedKeys.count(r.key));  // ключі не повторюються
        usedKeys.insert(r.key);
        int wc = 3 + g.pick(4);  // 3..6
        for (int j = 0; j < wc; j++) r.words.push_back(VOCAB[g.pick(VOCAB.size())]);
        res.push_back(r);
    }
    return res;
}

// ---------------------------------------------------------------- cuckoo hash table
// спрощена FNV-1a (32 біти): h = offset; для кожного байта: h ^= byte; h *= prime
uint32_t fnv1a(const string& s, uint32_t basis) {
    uint32_t h = basis;
    for (unsigned char c : s) {
        h ^= c;
        h *= 16777619u;
    }
    return h;
}

class CuckooTable {
public:
    static const int M = 64;
    struct Cell {
        bool used = false;
        string key;
        int id = 0;
    };

    void insert(const string& key, int id) {
        Cell c;
        c.used = true; c.key = key; c.id = id;
        items.push_back(c);
        if (!place(c)) rebuild();
    }

    // повертає номер запису або -1
    int find(const string& key) const {
        const Cell& a = t[0][hash(0, key)];
        if (a.used && a.key == key) return a.id;
        const Cell& b = t[1][hash(1, key)];
        if (b.used && b.key == key) return b.id;
        return -1;
    }

    void print() const {
        for (int k = 0; k < 2; k++) {
            cout << "Таблиця " << (k + 1) << ":\n";
            for (int i = 0; i < M; i++) {
                cout << "  [" << setw(2) << i << "] ";
                if (t[k][i].used) cout << t[k][i].key << " (запис " << t[k][i].id << ")";
                else cout << "-";
                cout << "\n";
            }
        }
        cout << "Кількість перебудов (rehash): " << rehashes << "\n";
    }

private:
    Cell t[2][M];
    vector<Cell> items;
    uint32_t seed = 0;
    int rehashes = 0;


    uint32_t hash(int which, const string& key) const {
        uint32_t basis = (which == 0) ? 2166136261u
            : (2166136261u ^ (0x9E3779B1u * (seed + 1)));
        return fnv1a(key, basis) % M;
    }
    // вставка з виштовхуванням; false, якщо виник цикл
    bool place(Cell cur) {
        const int MAX_KICKS = 32;
        int k = 0;
        for (int i = 0; i < MAX_KICKS; i++) {
            uint32_t pos = hash(k, cur.key);
            swap(cur, t[k][pos]);
            if (!cur.used) return true;
            k ^= 1;
        }
        return false;
    }

    void rebuild() {
        while (true) {
            seed++;
            rehashes++;
            for (int k = 0; k < 2; k++)
                for (int i = 0; i < M; i++) t[k][i] = Cell();
            bool ok = true;
            for (const Cell& c : items)
                if (!place(c)) { ok = false; break; }
            if (ok) return;
        }
    }
};

// ---------------------------------------------------------------- inverted index
typedef map<string, vector<int>> InvertedIndex;

InvertedIndex buildIndex(const vector<Record>& recs) {
    InvertedIndex idx;
    for (const Record& r : recs) {
        set<string> uniq(r.words.begin(), r.words.end());
        for (const string& w : uniq) idx[w].push_back(r.id);  // id зростають
    }
    return idx;
}

void printIndex(const InvertedIndex& idx) {
    for (const auto& p : idx) {
        cout << "  " << left << setw(8) << p.first << " -> {";
        for (size_t i = 0; i < p.second.size(); i++) {
            if (i) cout << ", ";
            cout << p.second[i];
        }
        cout << "}\n";
    }
    cout << right;
}

vector<int> postings(const InvertedIndex& idx, const string& w) {
    auto it = idx.find(w);
    return it == idx.end() ? vector<int>() : it->second;
}

void printIds(const vector<int>& v, const vector<Record>& recs) {
    if (v.empty()) { cout << "  нічого не знайдено\n"; return; }
    for (int id : v)
        cout << "  запис " << id << " [" << recs[id - 1].key << "]: " << recs[id - 1].text() << "\n";
}

// ---------------------------------------------------------------- перевірка генератора
void testGenerator() {
    const int N = 1000, INTERVALS = 10;
    QuadGen g(9);
    vector<double> u(N);
    for (int i = 0; i < N; i++) u[i] = (double)g.next() / QuadGen::M;  // [0,1)

    double mean = 0;
    for (double v : u) mean += v;
    mean /= N;
    double var = 0;
    for (double v : u) var += (v - mean) * (v - mean);
    var /= (N - 1);

    vector<int> cnt(INTERVALS, 0);
    for (double v : u) cnt[min(INTERVALS - 1, (int)(v * INTERVALS))]++;
    double expected = (double)N / INTERVALS, chi2 = 0;
    for (int c : cnt) chi2 += (c - expected) * (c - expected) / expected;

    const double CRIT = 16.919;  // chi^2, df = 9, alpha = 0.05

    cout << "\n=== Перевірка генератора (" << N << " чисел) ===\n";
    cout << fixed << setprecision(5);
    cout << "Середнє:   " << mean << "  (теоретичне 0.50000, відхилення "
        << fabs(mean - 0.5) << ")\n";
    cout << "Дисперсія: " << var << "  (теоретична " << 1.0 / 12 << ", відхилення "
        << fabs(var - 1.0 / 12) << ")\n";
    cout << "Кількість у інтервалах: ";
    for (int c : cnt) cout << c << " ";
    cout << "\nchi^2 = " << setprecision(3) << chi2 << ", критичне значення (df=9, alpha=0.05) = "
        << CRIT << "\n";
    cout << (chi2 < CRIT ? "Гіпотезу про рівномірність НЕ відхилено (генератор проходить тест)\n"
        : "Гіпотезу про рівномірність відхилено\n");
}

// ---------------------------------------------------------------- main
int main() {
    QuadGen gen(9);
    vector<Record> recs = generateRecords(gen, 30);

    cout << "=== Згенеровані записи ===\n";
    for (const Record& r : recs)
        cout << setw(2) << r.id << ". " << left << setw(9) << r.key << right << r.text() << "\n";

    CuckooTable table;
    for (const Record& r : recs) table.insert(r.key, r.id);
    InvertedIndex idx = buildIndex(recs);

    cout << "\n=== Hash table (cuckoo, 2 x 64) ===\n";
    table.print();


    cout << "\n=== Inverted index ===\n";
    printIndex(idx);

    string K, w1, w2;
    cout << "\nВведіть ключ K: ";
    cin >> K;
    cout << "Введіть слово w1: ";
    cin >> w1;
    cout << "Введіть слово w2: ";
    cin >> w2;
    cout << "\n=== Завдання А: запис із ключем \"" << K << "\" ===\n";
    int id = table.find(K);
    if (id < 0) cout << "  запис із таким ключем не знайдено\n";
    else cout << "  номер: " << id << ", текст: " << recs[id - 1].text() << "\n";

    vector<int> p1 = postings(idx, w1), p2 = postings(idx, w2);

    cout << "\n=== Завдання Б: хоча б одне зі слів \"" << w1 << "\", \"" << w2 << "\" ===\n";
    vector<int> un;
    set_union(p1.begin(), p1.end(), p2.begin(), p2.end(), back_inserter(un));
    printIds(un, recs);

    cout << "\n=== Завдання В: обидва слова \"" << w1 << "\" і \"" << w2 << "\" ===\n";
    vector<int> in;
    set_intersection(p1.begin(), p1.end(), p2.begin(), p2.end(), back_inserter(in));
    printIds(in, recs);

    testGenerator();
    return 0;
}
