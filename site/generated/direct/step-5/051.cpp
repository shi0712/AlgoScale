#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 1000000007;

inline int addmod(int a, int b) {
    int s = a + b;
    if (s >= MOD) s -= MOD;
    return s;
}

inline int submod(int a, int b) {
    int s = a - b;
    if (s < 0) s += MOD;
    return s;
}

struct Query {
    int x, y, z;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, Q;
    string s;
    cin >> n >> Q >> s;

    vector<Query> queries(Q);
    for (auto &q : queries) {
        cin >> q.x >> q.y >> q.z;
    }

    int m = 0;
    for (char ch : s) {
        if (ch == '?') ++m;
    }

    // dp[color][a][b]:
    // a = number of new 'a', b = number of new 'b'.
    // The number of new 'c' is q-a-b, where q is the number of processed '?'.
    const int stride = n + 2;
    vector<int> buffer[3];
    for (int k = 0; k < 3; ++k) {
        buffer[k].assign(stride * stride, 0);
    }

    int *p[3] = {
        buffer[0].data(),
        buffer[1].data(),
        buffer[2].data()
    };

    int q = 0;
    int mask = 0; // one bit: only one last letter possible; 7: all three
    bool impossible = false;

    if (s[0] == '?') {
        q = 1;
        mask = 7;
        p[0][stride] = 1; // new 'a'
        p[1][1] = 1;      // new 'b'
        p[2][0] = 1;      // new 'c'
    } else {
        int k = s[0] - 'a';
        p[k][0] = 1;
        mask = 1 << k;
    }

    for (int pos = 1; pos < n; ++pos) {
        if (s[pos] == '?') {
            int oldq = q;
            int *A = p[0];
            int *B = p[1];
            int *C = p[2];

            if (mask == 7) {
                // Descending order makes the update safely in-place:
                // A[a+1][b] and B[a][b+1] have already been processed.
                for (int a = oldq; a >= 0; --a) {
                    int base = a * stride;
                    for (int b = oldq - a; b >= 0; --b) {
                        int idx = base + b;
                        int av = A[idx];
                        int bv = B[idx];
                        int cv = C[idx];

                        int ab = av + bv;
                        if (ab >= MOD) ab -= MOD;
                        int ac = av + cv;
                        if (ac >= MOD) ac -= MOD;
                        int bc = bv + cv;
                        if (bc >= MOD) bc -= MOD;

                        C[idx] = ab;
                        B[idx + 1] = ac;
                        A[idx + stride] = bc;
                    }
                }
            } else {
                int k = __builtin_ctz(static_cast<unsigned>(mask));
                int *D = p[k];

                if (k == 0) {
                    for (int a = oldq; a >= 0; --a) {
                        int base = a * stride;
                        for (int b = oldq - a; b >= 0; --b) {
                            int idx = base + b;
                            int val = D[idx];
                            C[idx] = val;
                            B[idx + 1] = val;
                            A[idx + stride] = 0;
                        }
                    }
                } else if (k == 1) {
                    for (int a = oldq; a >= 0; --a) {
                        int base = a * stride;
                        for (int b = oldq - a; b >= 0; --b) {
                            int idx = base + b;
                            int val = D[idx];
                            C[idx] = val;
                            A[idx + stride] = val;
                            B[idx + 1] = 0;
                        }
                    }
                } else {
                    for (int a = oldq; a >= 0; --a) {
                        int base = a * stride;
                        for (int b = oldq - a; b >= 0; --b) {
                            int idx = base + b;
                            int val = D[idx];
                            A[idx + stride] = val;
                            B[idx + 1] = val;
                            C[idx] = 0;
                        }
                    }
                }
            }

            int nq = oldq + 1;

            // These states are impossible after appending one new letter.
            for (int b = 0; b <= nq; ++b) A[b] = 0;
            for (int a = 0; a <= nq; ++a) B[a * stride] = 0;
            for (int a = 0; a <= nq; ++a) {
                C[a * stride + (nq - a)] = 0;
            }

            q = nq;
            mask = 7;
        } else {
            int k = s[pos] - 'a';

            if (mask == 7) {
                int *A = p[0];
                int *B = p[1];
                int *C = p[2];

                if (k == 0) {
                    for (int a = 0; a <= q; ++a) {
                        int base = a * stride;
                        for (int b = 0; a + b <= q; ++b) {
                            int idx = base + b;
                            A[idx] = addmod(B[idx], C[idx]);
                        }
                    }
                } else if (k == 1) {
                    for (int a = 0; a <= q; ++a) {
                        int base = a * stride;
                        for (int b = 0; a + b <= q; ++b) {
                            int idx = base + b;
                            B[idx] = addmod(A[idx], C[idx]);
                        }
                    }
                } else {
                    for (int a = 0; a <= q; ++a) {
                        int base = a * stride;
                        for (int b = 0; a + b <= q; ++b) {
                            int idx = base + b;
                            C[idx] = addmod(A[idx], B[idx]);
                        }
                    }
                }

                mask = 1 << k;
            } else {
                int cur = __builtin_ctz(static_cast<unsigned>(mask));
                if (cur == k) {
                    impossible = true;
                    break;
                }
                swap(p[cur], p[k]);
                mask = 1 << k;
            }
        }
    }

    if (impossible) {
        for (int i = 0; i < Q; ++i) {
            cout << 0 << '\n';
        }
        return 0;
    }

    // Exact distribution f[a][b], with c = m-a-b.
    int fs = m + 1;
    vector<int> f(fs * fs, 0);

    if (mask == 7) {
        int *A = p[0];
        int *B = p[1];
        int *C = p[2];
        for (int a = 0; a <= m; ++a) {
            int base = a * stride;
            for (int b = 0; a + b <= m; ++b) {
                int idx = base + b;
                f[a * fs + b] = addmod(addmod(A[idx], B[idx]), C[idx]);
            }
        }
    } else {
        int k = __builtin_ctz(static_cast<unsigned>(mask));
        int *D = p[k];
        for (int a = 0; a <= m; ++a) {
            int base = a * stride;
            for (int b = 0; a + b <= m; ++b) {
                f[a * fs + b] = D[base + b];
            }
        }
    }

    // Query:
    // sum f[a][b] over a<=x, b<=y, a+b>=m-z.
    // Process t=m-z in increasing order, deleting diagonals a+b<t.
    int d = m + 1;
    int ps = d + 1;
    vector<int> pref((d + 1) * (d + 1), 0);

    for (int i = 1; i <= d; ++i) {
        for (int j = 1; j <= d; ++j) {
            int v = f[(i - 1) * fs + (j - 1)];
            int sum = addmod(addmod(pref[(i - 1) * ps + j],
                                    pref[i * ps + j - 1]), v);
            sum = submod(sum, pref[(i - 1) * ps + j - 1]);
            pref[i * ps + j] = sum;
        }
    }

    int bs = d + 1;
    vector<int> bit((d + 1) * (d + 1), 0);

    for (int i = 1; i <= d; ++i) {
        int li = i - (i & -i);
        for (int j = 1; j <= d; ++j) {
            int lj = j - (j & -j);
            int v = pref[i * ps + j];
            if (li) v = submod(v, pref[li * ps + j]);
            if (lj) v = submod(v, pref[i * ps + lj]);
            if (li && lj) v = addmod(v, pref[li * ps + lj]);
            bit[i * bs + j] = v;
        }
    }

    vector<int>().swap(pref);

    auto removePoint = [&](int a, int b, int val) {
        if (val == 0) return;
        for (int i = a + 1; i <= d; i += i & -i) {
            for (int j = b + 1; j <= d; j += j & -j) {
                int &ref = bit[i * bs + j];
                ref -= val;
                if (ref < 0) ref += MOD;
            }
        }
    };

    auto prefixSum = [&](int x, int y) -> int {
        long long sum = 0;
        for (int i = x + 1; i > 0; i -= i & -i) {
            for (int j = y + 1; j > 0; j -= j & -j) {
                sum += bit[i * bs + j];
            }
        }
        return static_cast<int>(sum % MOD);
    };

    vector<vector<int>> buckets(m + 1);
    for (int i = 0; i < Q; ++i) {
        int z = min(queries[i].z, m);
        int t = m - z;
        buckets[t].push_back(i);
    }

    vector<int> answer(Q);

    for (int t = 0; t <= m; ++t) {
        if (t > 0) {
            int diagonal = t - 1;
            for (int a = 0; a <= diagonal; ++a) {
                int b = diagonal - a;
                removePoint(a, b, f[a * fs + b]);
            }
        }

        for (int id : buckets[t]) {
            int x = min(queries[id].x, m);
            int y = min(queries[id].y, m);
            answer[id] = prefixSum(x, y);
        }
    }

    for (int v : answer) {
        cout << v << '\n';
    }

    return 0;
}
