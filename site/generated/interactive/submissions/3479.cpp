#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto ask = [&](int i, int j, int k) -> long long {
        cout << "? " << i << ' ' << j << ' ' << k << '\n';
        cout.flush();
        long long res;
        if (!(cin >> res) || res == -1) exit(0);
        return res;
    };

    auto answer = [&](int i, int j) -> void {
        cout << "! " << i << ' ' << j << '\n';
        cout.flush();
        exit(0);
    };

    vector<int> rem(n);
    iota(rem.begin(), rem.end(), 1);
    mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count() ^ (uintptr_t)&n);
    shuffle(rem.begin(), rem.end(), rng);

    vector<int> elim;
    vector<int> nz_triple;
    long long nz_val = -1;
    bool seen_zero_triple = false;

    while ((int)rem.size() >= 3) {
        int a = rem.back(); rem.pop_back();
        int b = rem.back(); rem.pop_back();
        int c = rem.back(); rem.pop_back();
        long long d = ask(a, b, c);
        if (d == 0) {
            seen_zero_triple = true;
            elim.push_back(a);
            elim.push_back(b);
            elim.push_back(c);
        } else {
            if (!seen_zero_triple) {
                nz_triple = {a, b, c};
                nz_val = d;
                break;
            }
            if (nz_triple.empty()) {
                nz_triple = {a, b, c};
                nz_val = d;
            } else {
                rem.push_back(a);
                rem.push_back(b);
                rem.push_back(c);
                break;
            }
        }
    }

    if (!nz_triple.empty()) {
        for (int x : nz_triple) rem.push_back(x);
    }

    bool has_span = false;
    int X = -1, Y = -1, W = -1;
    long long D = -1;

    while (!has_span) {
        int sz = (int)rem.size();
        if (sz == 1) {
            answer(rem[0], rem[0]);
        }
        if (sz == 2) {
            answer(rem[0], rem[1]);
        }
        if (sz == 3) {
            int u = rem[0], v = rem[1], w = rem[2];
            int e = elim[0];
            if (!nz_triple.empty()) {
                long long qu = ask(v, w, e);
                long long qv = ask(u, w, e);
                long long qe = nz_val;
                long long Q = max({qu, qv, qe});
                if (qu == Q) answer(v, w);
                if (qv == Q) answer(u, w);
                answer(u, v);
            } else {
                long long qu = ask(v, w, e);
                long long qv = ask(u, w, e);
                long long qw = ask(u, v, e);
                long long Q = max({qu, qv, qw});
                if (qu == Q) answer(v, w);
                if (qv == Q) answer(u, w);
                answer(u, v);
            }
        }

        int u[4];
        bool reuse_nz = (!nz_triple.empty());
        if (reuse_nz) {
            u[2] = rem.back(); rem.pop_back();
            u[1] = rem.back(); rem.pop_back();
            u[0] = rem.back(); rem.pop_back();
            u[3] = rem.back(); rem.pop_back();
            nz_triple.clear();
        } else {
            u[0] = rem.back(); rem.pop_back();
            u[1] = rem.back(); rem.pop_back();
            u[2] = rem.back(); rem.pop_back();
            u[3] = rem.back(); rem.pop_back();
        }

        long long q[4];
        q[3] = reuse_nz ? nz_val : ask(u[0], u[1], u[2]);
        nz_val = -1;

        if (q[3] == 0) {
            elim.push_back(u[0]);
            elim.push_back(u[1]);
            elim.push_back(u[2]);
            rem.push_back(u[3]);
            continue;
        }

        q[0] = ask(u[1], u[2], u[3]);
        q[1] = ask(u[0], u[2], u[3]);
        long long Q = max({q[0], q[1], q[3]});

        int idx[3] = {0, 1, 3};
        vector<int> max_idx, non_max_idx;
        for (int id : idx) {
            if (q[id] == Q) max_idx.push_back(id);
            else non_max_idx.push_back(id);
        }

        if ((int)max_idx.size() == 3) {
            elim.push_back(u[0]);
            elim.push_back(u[1]);
            elim.push_back(u[3]);
            rem.push_back(u[2]);
        } else if ((int)max_idx.size() == 1) {
            int mi = max_idx[0];
            elim.push_back(u[mi]);
            elim.push_back(u[2]);
            X = u[non_max_idx[0]];
            Y = u[non_max_idx[1]];
            W = u[mi];
            D = Q;
            has_span = true;
        } else {
            int m1 = max_idx[0], m2 = max_idx[1];
            int nm = non_max_idx[0];
            if (rem.empty()) {
                answer(u[nm], u[2]);
            }
            q[2] = ask(u[0], u[1], u[3]);
            if (q[2] < Q) {
                elim.push_back(u[m1]);
                elim.push_back(u[m2]);
                X = u[nm];
                Y = u[2];
                W = u[m1];
                D = Q;
                has_span = true;
            } else {
                elim.push_back(u[m1]);
                elim.push_back(u[m2]);
                elim.push_back(u[2]);
                rem.push_back(u[nm]);
            }
        }
    }

    while (!rem.empty()) {
        int Z = rem.back();
        rem.pop_back();
        long long r = ask(X, Y, Z);
        if (r == D) {
            elim.push_back(Z);
            continue;
        }
        long long s = ask(X, W, Z);
        if (s < r) {
            elim.push_back(X);
            W = X;
            X = Z;
            D = r;
        } else {
            if (rem.empty()) {
                answer(X, Z);
            }
            long long t = ask(Y, W, Z);
            if (t < r) {
                elim.push_back(Y);
                W = Y;
                Y = X;
                X = Z;
                D = r;
            } else {
                elim.push_back(Y);
                int oldX = X;
                X = Z;
                Y = W;
                W = oldX;
                D = r;
            }
        }
    }

    answer(X, Y);
    return 0;
}
