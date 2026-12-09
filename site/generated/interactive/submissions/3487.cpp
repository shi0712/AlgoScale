#include <bits/stdc++.h>
using namespace std;

bool ask_less(int i, int j) {
    cout << "? " << i << ' ' << j << '\n' << flush;
    int res;
    if (!(cin >> res) || res == -1) {
        exit(0);
    }
    return res == 1;
}

int ask_add(int i, int j) {
    cout << "+ " << i << ' ' << j << '\n' << flush;
    int label;
    if (!(cin >> label) || label == -1) {
        exit(0);
    }
    return label;
}

vector<int> ford_johnson(const vector<int>& a) {
    int n = static_cast<int>(a.size());
    if (n <= 1) return a;
    if (n == 2) {
        if (ask_less(a[0], a[1])) return {a[0], a[1]};
        return {a[1], a[0]};
    }

    int m = n / 2;
    vector<int> big;
    big.reserve(m);
    unordered_map<int, int> partner;
    partner.reserve(static_cast<size_t>(m) * 2);

    for (int i = 0; i < m; ++i) {
        int x = a[2 * i];
        int y = a[2 * i + 1];
        if (ask_less(x, y)) {
            big.push_back(y);
            partner[y] = x;
        } else {
            big.push_back(x);
            partner[x] = y;
        }
    }

    vector<int> sorted_big = ford_johnson(big);

    int num_b = m + (n % 2);
    vector<int> b;
    b.reserve(num_b);
    for (int x : sorted_big) {
        b.push_back(partner[x]);
    }
    if (n % 2 == 1) {
        b.push_back(a[n - 1]);
    }

    vector<int> chain;
    chain.reserve(n);
    chain.push_back(b[0]);
    for (int x : sorted_big) {
        chain.push_back(x);
    }

    int prev_t = 1;
    int curr_t = 3;
    while (prev_t < num_b) {
        int upper = min(curr_t, num_b);
        for (int idx = upper - 1; idx >= prev_t; --idx) {
            int val = b[idx];
            int hi;
            if (idx < m) {
                hi = static_cast<int>(
                    find(chain.begin(), chain.end(), sorted_big[idx]) - chain.begin()
                );
            } else {
                hi = static_cast<int>(chain.size());
            }
            int lo = 0;
            while (lo < hi) {
                int mid = (lo + hi - 1) / 2;
                if (ask_less(val, chain[mid])) {
                    hi = mid;
                } else {
                    lo = mid + 1;
                }
            }
            chain.insert(chain.begin() + lo, val);
        }
        int next_t = curr_t + 2 * prev_t;
        prev_t = curr_t;
        curr_t = next_t;
    }

    return chain;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N) || N == -1) {
        return 0;
    }

    vector<int> cur(N);
    iota(cur.begin(), cur.end(), 1);

    if (N == 2) {
        ask_add(cur[0], cur[1]);
        cout << "!\n" << flush;
        return 0;
    }

    cur = ford_johnson(cur);

    while (static_cast<int>(cur.size()) > 1) {
        int n = static_cast<int>(cur.size());
        if (n == 2) {
            ask_add(cur[0], cur[1]);
            break;
        }

        int k = (n + 1) / 3;
        vector<int> W;
        W.reserve(k);
        for (int i = 0; i < k; ++i) {
            W.push_back(ask_add(cur[i], cur[n - 1 - i]));
        }

        vector<int> M(cur.begin() + k, cur.begin() + (n - k));
        if (M.size() + W.size() == 2) {
            vector<int> rem = M;
            rem.insert(rem.end(), W.begin(), W.end());
            ask_add(rem[0], rem[1]);
            break;
        }

        W = ford_johnson(W);

        vector<int> nxt;
        nxt.reserve(M.size() + W.size());
        size_t i = 0, j = 0;
        while (i < M.size() && j < W.size()) {
            if (ask_less(M[i], W[j])) {
                nxt.push_back(M[i++]);
            } else {
                nxt.push_back(W[j++]);
            }
        }
        while (i < M.size()) nxt.push_back(M[i++]);
        while (j < W.size()) nxt.push_back(W[j++]);

        cur = move(nxt);
    }

    cout << "!\n" << flush;
    return 0;
}
