#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> candidates(n);
    iota(candidates.begin(), candidates.end(), 1);

    // nonzero[i] is set only when a query proves that a_i > 0.
    vector<char> nonzero(n + 1, false);

    auto ask = [&](int i, int j, int k) -> long long {
        cout << "? " << i << ' ' << j << ' ' << k << '\n' << flush;
        long long response;
        if (!(cin >> response)) exit(0);
        if (response == -1) exit(0);

        if (response == 0) {
            // Three equal values cannot contain the unique zero.
            nonzero[i] = nonzero[j] = nonzero[k] = true;
        }
        return response;
    };

    // Returns two indices containing the minimum among the four given indices.
    auto reduceFour = [&](const array<int, 4>& v) -> array<int, 2> {
        long long r0 = ask(v[1], v[2], v[3]);
        if (r0 == 0) return {v[0], v[1]};

        long long r1 = ask(v[0], v[2], v[3]);
        if (r1 == 0) return {v[0], v[1]};

        long long r2 = ask(v[0], v[1], v[3]);
        if (r2 == 0) return {v[0], v[2]};

        long long maximum = max({r0, r1, r2});
        array<long long, 3> r = {r0, r1, r2};

        int maximumCount = 0;
        for (long long x : r) maximumCount += (x == maximum);

        if (maximumCount == 1) {
            for (int p = 0; p < 3; ++p) {
                if (r[p] == maximum) {
                    if (p == 0) return {v[1], v[2]};
                    if (p == 1) return {v[0], v[2]};
                    return {v[0], v[1]};
                }
            }
        }

        for (int p = 0; p < 3; ++p) {
            if (r[p] < maximum) return {v[3], v[p]};
        }

        return {v[3], v[0]};
    };

    // Indices discarded by previous reductions cannot contain the global zero.
    vector<int> discarded;

    while (candidates.size() > 2) {
        vector<int> next;
        int m = static_cast<int>(candidates.size());

        if (m == 3) {
            int padding = discarded.back();
            array<int, 4> group = {
                candidates[0], candidates[1], candidates[2], padding
            };

            auto result = reduceFour(group);
            next.push_back(result[0]);
            next.push_back(result[1]);

            for (int x : group) {
                if (x != result[0] && x != result[1]) {
                    discarded.push_back(x);
                }
            }
        } else {
            int position = 0;
            while (position + 4 <= m) {
                array<int, 4> group = {
                    candidates[position],
                    candidates[position + 1],
                    candidates[position + 2],
                    candidates[position + 3]
                };

                auto result = reduceFour(group);
                next.push_back(result[0]);
                next.push_back(result[1]);

                for (int x : group) {
                    if (x != result[0] && x != result[1]) {
                        discarded.push_back(x);
                    }
                }
                position += 4;
            }

            while (position < m) {
                next.push_back(candidates[position++]);
            }
        }

        candidates.clear();
        for (int x : next) {
            if (!nonzero[x]) candidates.push_back(x);
        }
    }

    int i = candidates[0];
    int j = candidates.size() == 2 ? candidates[1] : candidates[0];
    cout << "! " << i << ' ' << j << '\n' << flush;

    return 0;
}
