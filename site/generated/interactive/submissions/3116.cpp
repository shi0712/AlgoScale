#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    const long long LIMIT = 100000;
    long long used = 0;

    auto ask = [&](const vector<int>& q) -> int {
        cout << "? " << q.size();
        for (int x : q) cout << ' ' << x;
        cout << endl;

        int r;
        if (!(cin >> r)) std::exit(0);
        if (r < 0) std::exit(0);
        used += static_cast<long long>(q.size());
        return r;
    };

    vector<int> unk;
    for (int i = n - 1; i >= 1; --i) unk.push_back(i);

    vector<int> known[2];
    vector<int> pending;
    known[0].push_back(0);

    long long answer = 1;

    auto mark = [&](int x, int species, bool countIt) {
        known[species].push_back(x);
        if (countIt && species == 0) ++answer;
    };

    if (n == 2) {
        int r = ask(vector<int>{0, 1});
        unk.pop_back();
        mark(1, r, true);
    } else {
        int t = ask(vector<int>{0, 1, 2});
        int s1, s2;
        if (t == 0) {
            s1 = 0;
            s2 = 0;
        } else if (t == 2) {
            s1 = 1;
            s2 = 0;
        } else {
            s2 = 1;
            s1 = ask(vector<int>{0, 1});
        }
        unk.pop_back();
        unk.pop_back();
        mark(1, s1, true);
        mark(2, s2, true);
    }

    auto ceilDiv = [](long long a, long long b) -> long long {
        return (a + b - 1) / b;
    };

    auto chooseCodeSteps = [&]() -> int {
        long long U = static_cast<long long>(unk.size());
        long long P = static_cast<long long>(pending.size());
        if (U == 0) return 0;

        long long p = static_cast<long long>(known[0].size());
        long long q = static_cast<long long>(known[1].size());
        long long r0 = max(p, q);

        long long bestCost = ceilDiv(U, r0 - 1);
        int best = 0;
        long long maxT = (U + P) / 2;

        for (long long t = 1; t <= maxT; ++t) {
            long long d = max(0LL, 2 * t - P);
            if (d > U) break;

            long long rem = U - d;
            long long rt = max({p, q, (p + q + 2 * t + 1) / 2});
            long long cost = t;
            if (rem > 0) cost += ceilDiv(rem, rt - 1);

            if (cost <= bestCost) {
                bestCost = cost;
                best = static_cast<int>(t);
            }
        }
        return best;
    };

    auto doCode = [&]() -> bool {
        int u, v;
        bool countU, countV;

        if (pending.size() >= 2) {
            u = pending.back();
            pending.pop_back();
            v = pending.back();
            pending.pop_back();
            countU = false;
            countV = false;
        } else if (!pending.empty() && !unk.empty()) {
            u = pending.back();
            pending.pop_back();
            v = unk.back();
            unk.pop_back();
            countU = false;
            countV = true;
        } else if (unk.size() >= 2) {
            u = unk.back();
            unk.pop_back();
            v = unk.back();
            unk.pop_back();
            countU = true;
            countV = true;
        } else {
            return false;
        }

        int s = (known[0].size() >= known[1].size() ? 0 : 1);
        if (known[s].size() < 2) s = 1 - s;

        int t = ask(vector<int>{known[s][0], u, known[s][1], v});
        int w = (s == 0 ? t : 3 - t);

        mark(u, w / 2, countU);
        mark(v, w % 2, countV);
        return true;
    };

    auto doCount = [&]() -> bool {
        if (unk.empty()) return false;

        int s = (known[0].size() >= known[1].size() ? 0 : 1);
        if (known[s].size() < 2) s = 1 - s;

        long long cap = static_cast<long long>(known[s].size()) - 1;
        long long maxM = (LIMIT - used - 1) / 2;

        if (maxM < 1) {
            int u = unk.back();
            unk.pop_back();
            int r = ask(vector<int>{0, u});
            mark(u, r, true);
            return true;
        }

        long long mll = min({cap, static_cast<long long>(unk.size()), maxM});
        int m = static_cast<int>(mll);

        vector<int> batch;
        batch.reserve(m);
        for (int i = 0; i < m; ++i) {
            batch.push_back(unk.back());
            unk.pop_back();
        }

        vector<int> q;
        q.reserve(2 * m + 1);
        for (int i = 0; i <= m; ++i) {
            q.push_back(known[s][i]);
            if (i < m) q.push_back(batch[i]);
        }

        int t = ask(q);
        int opposite = t / 2;
        int same = m - opposite;

        if (s == 0) answer += same;
        else answer += opposite;

        if (opposite == 0) {
            for (int x : batch) known[s].push_back(x);
        } else if (opposite == m) {
            for (int x : batch) known[1 - s].push_back(x);
        } else {
            pending.insert(pending.end(), batch.begin(), batch.end());
        }
        return true;
    };

    while (!unk.empty()) {
        int steps = chooseCodeSteps();
        if (steps > 0 && used + 4 + 3LL * static_cast<long long>(unk.size()) <= LIMIT) {
            if (doCode()) continue;
        }
        if (!doCount()) break;
    }

    cout << "! " << answer << endl;
    return 0;
}
