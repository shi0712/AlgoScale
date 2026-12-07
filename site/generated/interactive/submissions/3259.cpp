#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    string full(n, '1');
    unordered_map<string, int> memo;
    memo.reserve(50000);
    memo.max_load_factor(0.7f);

    auto finish = [&](int ans) {
        cout << "! " << ans << '\n' << flush;
        exit(0);
    };

    auto ask = [&](const string& mask) -> int {
        if (mask == full) return 0;
        if (mask.find('1') == string::npos) return 0;

        auto it = memo.find(mask);
        if (it != memo.end()) return it->second;

        cout << "? " << mask << '\n' << flush;

        int x;
        if (!(cin >> x)) exit(0);
        if (x < 0) exit(0);

        memo.emplace(mask, x);

        if (x == 0) finish(0);
        return x;
    };

    string S(n, '0');
    S[0] = '1';

    int qS = ask(S);
    int sz = 1;
    int denseDelay = 1;

    while (sz < n) {
        int m = n - sz;

        if (qS == 0) finish(0);
        if (qS == m) finish(1);
        if (m == 1) finish(1);

        // Exactly one outside vertex is not adjacent to S.
        // If every outside vertex has positive degree, the graph is connected.
        if (m - qS == 1) {
            if (m <= 4 || denseDelay == 0) {
                for (int i = 0; i < n; ++i) {
                    if (S[i] == '0') {
                        string one(n, '0');
                        one[i] = '1';
                        ask(one);
                    }
                }
                finish(1);
            }
            --denseDelay;
        }

        vector<int> cand;
        cand.reserve(m);
        for (int i = 0; i < n; ++i) {
            if (S[i] == '0') cand.push_back(i);
        }

        // For qS = 1, D >= 2 identifies the unique neighbor of S.
        // Otherwise, D > 0 identifies a vertex at distance at most two from S.
        int target = (qS == 1 ? 2 : 1);

        int found = -1;
        int newQ = -1;

        while (cand.size() > 1) {
            int h = (int)cand.size() / 2;

            string A(n, '0');
            string SA = S;
            for (int i = 0; i < h; ++i) {
                A[cand[i]] = '1';
                SA[cand[i]] = '1';
            }

            int D;
            int qsa = -1;
            bool hasA = (memo.find(A) != memo.end());

            if (qS == 1 || hasA) {
                int qa = ask(A);
                qsa = ask(SA);
                D = qS + qa - qsa;
            } else {
                qsa = ask(SA);
                if (qsa < qS) {
                    D = 1;
                } else {
                    int qa = ask(A);
                    D = qS + qa - qsa;
                }
            }

            if (D >= target) {
                if (h == 1) {
                    found = cand[0];
                    newQ = qsa;
                    break;
                }
                cand.resize(h);
            } else {
                int bsz = (int)cand.size() - h;
                if (bsz == 1) {
                    int v = cand[h];
                    string Sv = S;
                    Sv[v] = '1';
                    newQ = ask(Sv);
                    found = v;
                    break;
                }

                vector<int> B(cand.begin() + h, cand.end());
                cand.swap(B);
            }
        }

        if (found == -1) {
            int v = cand[0];
            string Sv = S;
            Sv[v] = '1';
            newQ = ask(Sv);
            found = v;
        }

        S[found] = '1';
        ++sz;
        qS = newQ;
    }

    finish(1);
}
