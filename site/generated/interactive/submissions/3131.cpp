#include <bits/stdc++.h>
using namespace std;

constexpr int MAXN = 640;
using Bits = bitset<MAXN>;

struct BitsHash {
    size_t operator()(const Bits& b) const noexcept {
        size_t h = 0;
        for (int i = 0; i < MAXN; i += 64) {
            uint64_t x = 0;
            for (int j = 0; j < 64 && i + j < MAXN; ++j) {
                if (b.test(i + j)) x |= (1ULL << j);
            }
            h ^= std::hash<uint64_t>{}(x) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return h;
    }
};

class Solver {
    int n;
    vector<int> parent, sz, parity;
    int components;
    bool stop = false;
    bool odd = false;
    int oddU = -1, oddV = -1;
    vector<pair<int, int>> forest;

    unordered_map<Bits, int, BitsHash> cache;
    vector<vector<int>> intervalCount;
    vector<vector<char>> zeroDone;
    vector<int> mark;
    int stamp = 0;

    Bits make_bits(int l, int r) const {
        Bits b;
        for (int i = l; i < r; ++i) b.set(i);
        return b;
    }

    Bits make_bits(const vector<int>& v) const {
        Bits b;
        for (int x : v) b.set(x);
        return b;
    }

    vector<int> range(int l, int r) const {
        vector<int> v;
        v.reserve(r - l);
        for (int i = l; i < r; ++i) v.push_back(i);
        return v;
    }

    int count(const Bits& s) {
        if (s.none()) return 0;
        auto it = cache.find(s);
        if (it != cache.end()) return it->second;
        if (s.count() == 1) {
            cache.emplace(s, 0);
            return 0;
        }

        vector<int> vertices;
        for (int i = 0; i < n; ++i) {
            if (s.test(i)) vertices.push_back(i + 1);
        }

        cout << "? " << vertices.size() << '\n' << flush;
        for (int i = 0; i < (int)vertices.size(); ++i) {
            if (i) cout << ' ';
            cout << vertices[i];
        }
        cout << '\n' << flush;

        int answer;
        if (!(cin >> answer) || answer < 0) std::exit(0);
        cache.emplace(s, answer);
        return answer;
    }

    int get_interval(int l, int r) {
        if (r - l <= 1) return 0;
        int& cell = intervalCount[l][r];
        if (cell != -1) return cell;
        int answer = count(make_bits(l, r));
        cell = answer;
        return answer;
    }

    void mark_zero(int l, int r) {
        if (r - l <= 1 || zeroDone[l][r]) return;
        if (intervalCount[l][r] != -1 && intervalCount[l][r] != 0) return;
        intervalCount[l][r] = 0;
        zeroDone[l][r] = 1;
        cache[make_bits(l, r)] = 0;
        int mid = (l + r) / 2;
        mark_zero(l, mid);
        mark_zero(mid, r);
    }

    int get_count(const vector<int>& v) {
        if (v.size() <= 1) return 0;
        if ((int)v.back() - v.front() + 1 == (int)v.size()) {
            return get_interval(v.front(), v.back() + 1);
        }
        return count(make_bits(v));
    }

    int union_count(const vector<int>& a, const vector<int>& b) {
        Bits s = make_bits(a);
        s |= make_bits(b);
        return count(s);
    }

    int find_root(int x) {
        if (parent[x] == x) return x;
        int p = parent[x];
        int root = find_root(p);
        parity[x] ^= parity[p];
        return parent[x] = root;
    }

    void add_edge(int u, int v) {
        int ru = find_root(u);
        int rv = find_root(v);
        int pu = parity[u];
        int pv = parity[v];

        if (ru == rv) {
            if ((pu ^ pv) == 0) {
                odd = true;
                oddU = u;
                oddV = v;
                stop = true;
            }
            return;
        }

        if (sz[ru] > sz[rv]) swap(ru, rv);
        parent[ru] = rv;
        parity[ru] = pu ^ pv ^ 1;
        sz[rv] += sz[ru];
        forest.emplace_back(u, v);
        --components;
        if (components == 1) stop = true;
    }

    void enumerate(vector<int> X, vector<int> Y, int c, int fx, int fy) {
        if (stop || c <= 0) return;
        if (X.size() == 1 && Y.size() == 1) {
            add_edge(X[0], Y[0]);
            return;
        }

        bool allSame = true;
        int commonRoot = -1;
        bool px[2] = {false, false};
        bool py[2] = {false, false};
        ++stamp;

        for (int x : X) {
            int r = find_root(x);
            if (commonRoot == -1) commonRoot = r;
            else if (r != commonRoot) allSame = false;
            px[parity[x]] = true;
            mark[r] = stamp;
        }

        int shared = -1;
        for (int y : Y) {
            int r = find_root(y);
            if (r != commonRoot) allSame = false;
            if (mark[r] == stamp) shared = r;
            py[parity[y]] = true;
        }

        if (allSame) {
            bool conflictPossible = (px[0] && py[0]) || (px[1] && py[1]);
            if (!conflictPossible) return;
        }

        bool xMultiple = false;
        bool yMultiple = false;
        if (shared != -1) {
            for (int x : X) {
                if (find_root(x) != shared) xMultiple = true;
            }
            for (int y : Y) {
                if (find_root(y) != shared) yMultiple = true;
            }
        }

        bool splitX = false;
        bool byRoot = false;
        if (shared != -1) {
            if (xMultiple) {
                splitX = true;
                byRoot = true;
            } else if (yMultiple) {
                splitX = false;
                byRoot = true;
            }
        }
        if (!byRoot) splitX = X.size() >= Y.size();

        vector<int> A, B;
        if (byRoot) {
            const vector<int>& S = splitX ? X : Y;
            for (int z : S) {
                if (find_root(z) == shared) A.push_back(z);
                else B.push_back(z);
            }
        } else {
            const vector<int>& S = splitX ? X : Y;
            int mid = (int)S.size() / 2;
            A.assign(S.begin(), S.begin() + mid);
            B.assign(S.begin() + mid, S.end());
        }

        int ca;
        int fa = 0;
        if (splitX) {
            fa = get_count(A);
            ca = union_count(A, Y) - fa - fy;
            int cb = c - ca;
            if (ca > 0) enumerate(std::move(A), Y, ca, fa, fy);
            if (!stop && cb > 0) {
                int fb = get_count(B);
                enumerate(std::move(B), std::move(Y), cb, fb, fy);
            }
        } else {
            fa = get_count(A);
            ca = union_count(X, A) - fx - fa;
            int cb = c - ca;
            if (ca > 0) enumerate(X, std::move(A), ca, fx, fa);
            if (!stop && cb > 0) {
                int fb = get_count(B);
                enumerate(std::move(X), std::move(B), cb, fx, fb);
            }
        }
    }

    void solve(int l, int r) {
        if (stop || r - l <= 1) return;
        int total = get_interval(l, r);
        if (total == 0) {
            mark_zero(l, r);
            return;
        }

        int mid = (l + r) / 2;
        int left = get_interval(l, mid);
        int right;
        if (left == total) {
            right = 0;
            mark_zero(mid, r);
        } else {
            right = get_interval(mid, r);
            if (right == total) mark_zero(l, mid);
        }

        int cross = total - left - right;
        if (cross > 0 && !stop) {
            enumerate(range(l, mid), range(mid, r), cross, left, right);
        }
        if (!stop) solve(l, mid);
        if (!stop) solve(mid, r);
    }

    pair<int, int> find_cross(vector<int> a, vector<int> b, int c, int fa, int fb) {
        if (a.size() == 1 && b.size() == 1) return {a[0], b[0]};

        if (a.size() >= b.size()) {
            int mid = (int)a.size() / 2;
            vector<int> a1(a.begin(), a.begin() + mid);
            vector<int> a2(a.begin() + mid, a.end());
            int fa1 = get_count(a1);
            int c1 = union_count(a1, b) - fa1 - fb;
            if (c1 > 0) return find_cross(std::move(a1), std::move(b), c1, fa1, fb);
            int fa2 = get_count(a2);
            return find_cross(std::move(a2), std::move(b), c - c1, fa2, fb);
        } else {
            int mid = (int)b.size() / 2;
            vector<int> b1(b.begin(), b.begin() + mid);
            vector<int> b2(b.begin() + mid, b.end());
            int fb1 = get_count(b1);
            int c1 = union_count(a, b1) - fa - fb1;
            if (c1 > 0) return find_cross(std::move(a), std::move(b1), c1, fa, fb1);
            int fb2 = get_count(b2);
            return find_cross(std::move(a), std::move(b2), c - c1, fa, fb2);
        }
    }

    pair<int, int> find_edge(vector<int> s, int total) {
        if (s.size() == 2) return {s[0], s[1]};

        int mid = (int)s.size() / 2;
        vector<int> a(s.begin(), s.begin() + mid);
        vector<int> b(s.begin() + mid, s.end());

        int fa = get_count(a);
        if (fa > 0) return find_edge(std::move(a), fa);

        int fb = get_count(b);
        if (fb > 0) return find_edge(std::move(b), fb);

        return find_cross(std::move(a), std::move(b), total - fa - fb, fa, fb);
    }

    void print_cycle() {
        vector<vector<int>> adjacency(n);
        for (auto [u, v] : forest) {
            adjacency[u].push_back(v);
            adjacency[v].push_back(u);
        }

        vector<int> previous(n, -1);
        queue<int> q;
        previous[oddU] = oddU;
        q.push(oddU);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : adjacency[u]) {
                if (previous[v] == -1) {
                    previous[v] = u;
                    q.push(v);
                }
            }
        }

        vector<int> path;
        int x = oddV;
        while (x != oddU) {
            path.push_back(x);
            x = previous[x];
        }
        path.push_back(oddU);
        reverse(path.begin(), path.end());

        cout << "N " << path.size() << '\n' << flush;
        for (int i = 0; i < (int)path.size(); ++i) {
            if (i) cout << ' ';
            cout << path[i] + 1;
        }
        cout << '\n' << flush;
    }

    void print_bipartite(const vector<int>& a, const vector<int>& b) {
        const vector<int>& side = a.empty() ? b : a;
        cout << "Y " << side.size() << '\n' << flush;
        for (int i = 0; i < (int)side.size(); ++i) {
            if (i) cout << ' ';
            cout << side[i] + 1;
        }
        cout << '\n' << flush;
    }

public:
    explicit Solver(int n_)
        : n(n_),
          parent(n_),
          sz(n_, 1),
          parity(n_, 0),
          components(n_),
          intervalCount(n_ + 1, vector<int>(n_ + 1, -1)),
          zeroDone(n_ + 1, vector<char>(n_ + 1, 0)),
          mark(n_, -1) {
        iota(parent.begin(), parent.end(), 0);
        cache.reserve(1 << 15);
    }

    void run() {
        solve(0, n);
        if (odd) {
            print_cycle();
            return;
        }

        while (!odd) {
            vector<int> side[2];
            for (int v = 0; v < n; ++v) {
                find_root(v);
                side[parity[v]].push_back(v);
            }

            int f0 = get_count(side[0]);
            if (f0 > 0) {
                auto e = find_edge(side[0], f0);
                add_edge(e.first, e.second);
                continue;
            }

            int f1 = get_count(side[1]);
            if (f1 > 0) {
                auto e = find_edge(side[1], f1);
                add_edge(e.first, e.second);
                continue;
            }

            print_bipartite(side[0], side[1]);
            return;
        }

        print_cycle();
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    Solver solver(n);
    solver.run();
    return 0;
}
