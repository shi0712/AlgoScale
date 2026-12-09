#include <bits/stdc++.h>

using namespace std;

int ask(int i, int j) {
    cout << "? " << i << " " << j << "\n" << flush;
    int res;
    if (!(cin >> res) || res == -1) {
        exit(0);
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) {
        return 0;
    }

    if (n == 1) {
        cout << "!\n1\n0\n" << flush;
        return 0;
    }
    if (n == 2) {
        cout << "!\n2\n0 1\n" << flush;
        return 0;
    }

    int xor_all = 0;
    for (int i = 0; i < n; ++i) {
        xor_all ^= i;
    }

    if (n % 2 == 1) {
        vector<int> A(n);
        int xor_A = 0;
        for (int i = 0; i < n; ++i) {
            A[i] = ask(i, 0);
            xor_A ^= A[i];
        }
        int b0 = xor_all ^ xor_A;
        cout << "!\n1\n";
        for (int i = 0; i < n; ++i) {
            cout << (A[i] ^ b0) << (i + 1 == n ? '\n' : ' ');
        }
        cout << flush;
        return 0;
    }

    // Even n >= 4
    vector<int> A(n);
    int xor_A = 0;
    for (int i = 0; i < n - 1; ++i) {
        A[i] = ask(i, 0);
        xor_A ^= A[i];
    }
    A[n - 1] = xor_all ^ xor_A;

    int max_val = 1;
    while (max_val <= n) {
        max_val <<= 1;
    }

    vector<int> posA(max_val, -1);
    for (int i = 0; i < n; ++i) {
        posA[A[i]] = i;
    }

    vector<int> candidates;
    for (int c = 0; c < n; ++c) {
        if (A[c] != c) continue;
        bool ok = true;
        for (int i = 0; i < n; ++i) {
            if ((A[i] ^ c) >= n) {
                ok = false;
                break;
            }
        }
        if (ok) {
            candidates.push_back(c);
        }
    }

    vector<int> active_j;
    active_j.reserve(n - 1);
    for (int j = 1; j < n; ++j) {
        active_j.push_back(j);
    }

    vector<int> freq(max_val, 0);
    vector<int> touched;
    touched.reserve(n);

    while (candidates.size() > 1 && !active_j.empty()) {
        int best_j = -1;
        int best_max_bucket = (int)candidates.size();
        vector<int> next_active_j;
        next_active_j.reserve(active_j.size());

        for (int j : active_j) {
            int max_bucket = 0;
            touched.clear();
            for (int c : candidates) {
                int val = (A[0] ^ c) ^ posA[j ^ c];
                if (freq[val] == 0) {
                    touched.push_back(val);
                }
                int f = ++freq[val];
                if (f > max_bucket) {
                    max_bucket = f;
                }
            }
            for (int v : touched) {
                freq[v] = 0;
            }
            if (max_bucket < (int)candidates.size()) {
                next_active_j.push_back(j);
                if (max_bucket < best_max_bucket) {
                    best_max_bucket = max_bucket;
                    best_j = j;
                }
            }
        }

        if (best_j == -1) {
            break;
        }

        int ans = ask(0, best_j);
        vector<int> next_candidates;
        next_candidates.reserve(best_max_bucket);
        for (int c : candidates) {
            int val = (A[0] ^ c) ^ posA[best_j ^ c];
            if (val == ans) {
                next_candidates.push_back(c);
            }
        }
        candidates.swap(next_candidates);

        active_j.clear();
        for (int j : next_active_j) {
            if (j != best_j) {
                active_j.push_back(j);
            }
        }
    }

    int chosen_b0 = candidates[0];
    cout << "!\n" << candidates.size() << "\n";
    for (int i = 0; i < n; ++i) {
        cout << (A[i] ^ chosen_b0) << (i + 1 == n ? '\n' : ' ');
    }
    cout << flush;

    return 0;
}
