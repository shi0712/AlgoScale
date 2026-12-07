#include <bits/stdc++.h>
using namespace std;

void resetMemory() {
    cout << "R\n" << flush;
}

char ask(int c) {
    cout << "? " << c << '\n' << flush;
    string s;
    if (!(cin >> s) || s == "E") exit(0);
    return s[0];
}

struct DSU {
    vector<int> p, sz;
    explicit DSU(int n = 0) : p(n), sz(n, 1) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }
    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (sz[a] < sz[b]) swap(a, b);
        p[b] = a;
        sz[a] += sz[b];
    }
    int components() {
        int c = 0;
        for (int i = 0; i < (int)p.size(); ++i)
            if (find(i) == i) ++c;
        return c;
    }
};

// Removes from B every value that also occurs in A.
// A and B internally contain distinct values.
// certificateMode is used only until the first discovered intersection.
void compareFilter(const vector<int>& A, vector<int>& B, int k,
                   bool certificateMode, bool& hadMatch) {
    if (A.empty() || B.empty()) return;

    const int a = (int)A.size();
    const int b = (int)B.size();
    hadMatch = false;

    if (a + b <= k + 1) {
        resetMemory();
        for (int x : A) ask(x);

        vector<int> rem;
        rem.reserve(b);
        for (int x : B) {
            char r = ask(x);
            if (r == 'Y') hadMatch = true;
            else rem.push_back(x);
        }
        B.swap(rem);
        return;
    }

    const int pmax = max(0, a + b - k - 1);
    const int genericWorst = a + b + pmax + (b - 1);
    const int individualCost = b * (a + 1);

    // With no certificate phase, direct individual tests can be cheaper
    // for very small chunks.
    if (!certificateMode && individualCost < genericWorst) {
        vector<int> rem;
        rem.reserve(b);
        for (int x : B) {
            resetMemory();
            for (int y : A) ask(y);
            char r = ask(x);
            if (r == 'Y') hadMatch = true;
            else rem.push_back(x);
        }
        B.swap(rem);
        return;
    }

    resetMemory();
    for (int x : A) ask(x);

    vector<char> firstY(b, false);
    bool anyFirstY = false;
    for (int j = 0; j < b; ++j) {
        firstY[j] = (ask(B[j]) == 'Y');
        anyFirstY |= firstY[j];
    }

    vector<char> matched(b, false);
    vector<int> unresolved;
    int p = 0;

    for (int j = 0; j < b; ++j) {
        // L is one-based; B[j] sees A[L-1..a-1] in the first pass.
        int L = max(1, a + (j + 1) - k);
        if (firstY[j]) {
            matched[j] = true;
        } else if (L > 1) {
            unresolved.push_back(j);
            p = max(p, L - 1);
        }
    }

    if (anyFirstY) hadMatch = true;

    int exactNeed = -1;

    // Speculative no-intersection certificate.  It is cheap when there is
    // no intersection.  If it succeeds, no second pass is needed.
    if (certificateMode && !anyFirstY && !unresolved.empty()) {
        resetMemory();
        int ycnt = 0;
        for (int i = 0; i < p; ++i)
            if (ask(A[i]) == 'Y') ++ycnt;

        if (ycnt == 0) {
            B.clear();
            for (int j = 0; j < b; ++j)
                if (!matched[j]) B.push_back(B[j]);
            return;
        }

        hadMatch = true;
        exactNeed = ycnt;

        if (ycnt == (int)unresolved.size()) {
            for (int j : unresolved) matched[j] = true;
            vector<int> rem;
            rem.reserve(b);
            for (int j = 0; j < b; ++j)
                if (!matched[j]) rem.push_back(B[j]);
            B.swap(rem);
            return;
        }
    }

    if (unresolved.empty()) {
        vector<int> rem;
        rem.reserve(b);
        for (int j = 0; j < b; ++j)
            if (!matched[j]) rem.push_back(B[j]);
        B.swap(rem);
        return;
    }

    const int u = (int)unresolved.size();
    long long individualRemaining = 0;
    for (int j : unresolved) {
        int L = max(1, a + (j + 1) - k);
        individualRemaining += L;
    }

    if (individualRemaining < p + u) {
        int need = exactNeed;
        for (int idx = u - 1; idx >= 0 && need != 0; --idx) {
            int remaining = idx + 1;
            if (need == remaining) {
                for (int t = 0; t <= idx; ++t)
                    matched[unresolved[t]] = true;
                need = 0;
                break;
            }

            int j = unresolved[idx];
            int L = max(1, a + (j + 1) - k);

            resetMemory();
            for (int i = 0; i < L - 1; ++i) ask(A[i]);
            char r = ask(B[j]);

            if (r == 'Y') {
                matched[j] = true;
                if (need > 0) --need;
            }
        }
    } else {
        resetMemory();
        for (int i = p - 1; i >= 0; --i) ask(A[i]);

        int need = exactNeed;
        for (int idx = u - 1; idx >= 0 && need != 0; --idx) {
            int remaining = idx + 1;
            if (need == remaining) {
                for (int t = 0; t <= idx; ++t)
                    matched[unresolved[t]] = true;
                need = 0;
                break;
            }

            int j = unresolved[idx];
            char r = ask(B[j]);
            if (r == 'Y') {
                matched[j] = true;
                if (need > 0) --need;
            }
        }
    }

    vector<int> rem;
    rem.reserve(b);
    for (int j = 0; j < b; ++j)
        if (!matched[j]) rem.push_back(B[j]);
    B.swap(rem);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    // Everything fits into one memory window.
    if (n <= k + 1) {
        resetMemory();
        int d = 0;
        for (int i = 1; i <= n; ++i)
            if (ask(i) == 'N') ++d;
        cout << "! " << d << '\n' << flush;
        return 0;
    }

    // Specialized optimal-style handling for memory size one.
    if (k == 1) {
        DSU dsu(n);
        vector<int> reps;
        int next = 0;

        // Build at most three known distinct classes directly.
        while (next < n && (int)reps.size() < 3) {
            int v = next++;
            bool found = false;
            for (int r : reps) {
                resetMemory();
                ask(r + 1);
                if (ask(v + 1) == 'Y') {
                    dsu.unite(v, r);
                    found = true;
                    break;
                }
            }
            if (!found) reps.push_back(v);
        }

        if (next == n) {
            cout << "! " << dsu.components() << '\n' << flush;
            return 0;
        }

        int oldCount = (int)reps.size();
        int newCount = n - next;
        int m = oldCount + newCount;

        vector<int> original(m);
        for (int i = 0; i < oldCount; ++i) original[i] = reps[i];
        for (int j = 0; j < newCount; ++j)
            original[oldCount + j] = next + j;

        vector<vector<int>> g(m);
        vector<int> deg(m, 0);
        auto addEdge = [&](int u, int v) {
            g[u].push_back(v);
            g[v].push_back(u);
            ++deg[u];
            ++deg[v];
        };

        // Old-old pairs are already known to be different.
        for (int i = 0; i < oldCount; ++i)
            for (int j = 0; j < newCount; ++j)
                addEdge(i, oldCount + j);

        for (int i = 0; i < newCount; ++i)
            for (int j = i + 1; j < newCount; ++j)
                addEdge(oldCount + i, oldCount + j);

        vector<int> odd;
        for (int i = 0; i < m; ++i)
            if (deg[i] & 1) odd.push_back(i);
        for (int i = 0; i < (int)odd.size(); i += 2)
            addEdge(odd[i], odd[i + 1]);

        // Hierholzer's algorithm.
        vector<int> it(m, 0), st, circuit;
        st.reserve(m * m + 5);
        st.push_back(0);

        while (!st.empty()) {
            int v = st.back();
            if (it[v] < (int)g[v].size()) {
                int to = g[v][it[v]++];
                st.push_back(to);
            } else {
                circuit.push_back(v);
                st.pop_back();
            }
        }
        reverse(circuit.begin(), circuit.end());

        resetMemory();
        int prev = circuit[0];
        ask(original[prev] + 1);

        for (int i = 1; i < (int)circuit.size(); ++i) {
            int v = circuit[i];
            char r = ask(original[v] + 1);
            if (r == 'Y') dsu.unite(original[prev], original[v]);
            prev = v;
        }

        cout << "! " << dsu.components() << '\n' << flush;
        return 0;
    }

    // Reduce each block of k+1 cafes to its distinct representatives.
    const int blockSize = k + 1;
    vector<vector<int>> blocks;
    long long totalReps = 0;

    for (int st = 0; st < n; st += blockSize) {
        int en = min(n, st + blockSize);
        vector<int> reps;

        if (en - st == 1) {
            reps.push_back(st + 1);
        } else {
            resetMemory();
            for (int i = st; i < en; ++i) {
                if (ask(i + 1) == 'N') reps.push_back(i + 1);
            }
        }

        totalReps += (long long)reps.size();
        blocks.push_back(std::move(reps));
    }

    // If all remaining representatives fit in memory, one pass suffices.
    if (totalReps <= k + 1) {
        resetMemory();
        int d = 0;
        for (const auto& b : blocks)
            for (int x : b)
                if (ask(x) == 'N') ++d;
        cout << "! " << d << '\n' << flush;
        return 0;
    }

    sort(blocks.begin(), blocks.end(),
         [](const vector<int>& a, const vector<int>& b) {
             return a.size() < b.size();
         });

    // Disjoint global representatives, packed into chunks of size at most k.
    // If a partial chunk exists, it is kept at the front.
    vector<vector<int>> chunks;
    bool certificateMode = true;

    for (auto& B : blocks) {
        for (const auto& A : chunks) {
            bool hadMatch = false;
            compareFilter(A, B, k, certificateMode, hadMatch);
            if (hadMatch) certificateMode = false;
            if (B.empty()) break;
        }

        if (B.empty()) continue;

        if (chunks.empty()) chunks.push_back({});

        size_t pos = 0;
        if (chunks.front().size() < (size_t)k) {
            size_t take = min((size_t)k - chunks.front().size(), B.size());
            chunks.front().insert(chunks.front().end(),
                                  B.begin(), B.begin() + take);
            pos = take;
        }

        while (pos < B.size()) {
            size_t take = min((size_t)k, B.size() - pos);
            chunks.emplace_back(B.begin() + pos, B.begin() + pos + take);
            pos += take;
        }

        if (chunks.size() > 1 && chunks.back().size() < (size_t)k)
            swap(chunks.front(), chunks.back());
    }

    int d = 0;
    for (const auto& c : chunks) d += (int)c.size();

    cout << "! " << d << '\n' << flush;
    return 0;
}
