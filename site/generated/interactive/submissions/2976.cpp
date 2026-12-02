#include <bits/stdc++.h>
using namespace std;

int f(int a, int b, int c) {
    int s1 = a + b + c;
    int s2 = a + b - c;
    int s3 = a - b + c;
    int s4 = -a + b + c;
    if (s2 > 0 && s3 > 0 && s4 > 0) return s1 * s2 * s3 * s4;
    return 0;
}

int inv[5][1000];

void init() {
    memset(inv, -1, sizeof(inv));
    for (int x = 1; x <= 4; ++x) {
        for (int a = 1; a <= 4; ++a) {
            int r = f(x, x, a);
            if (inv[x][r] == -1) inv[x][r] = a;
        }
    }
}

int ask(int i, int j, int k) {
    int a[3] = {i, j, k};
    sort(a, a + 3);
    cout << "? " << a[0] << " " << a[1] << " " << a[2] << endl;
    int r;
    cin >> r;
    if (r == -1) exit(0);
    return r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init();

    int n;
    cin >> n;

    if (n <= 4) {
        map<tuple<int, int, int>, int> resp;
        for (int i = 1; i <= n; ++i)
            for (int j = i + 1; j <= n; ++j)
                for (int k = j + 1; k <= n; ++k) {
                    int r = ask(i, j, k);
                    resp[{i, j, k}] = r;
                }

        vector<int> cur(n + 1);
        int count = 0;
        vector<int> best(n + 1);

        function<void(int)> dfs = [&](int idx) {
            if (idx > n) {
                bool ok = true;
                for (auto &kv : resp) {
                    int i, j, k;
                    tie(i, j, k) = kv.first;
                    if (f(cur[i], cur[j], cur[k]) != kv.second) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    ++count;
                    best = cur;
                }
                return;
            }
            for (int v = 1; v <= 4; ++v) {
                cur[idx] = v;
                dfs(idx + 1);
            }
        };

        dfs(1);

        if (count == 1) {
            cout << "!";
            for (int i = 1; i <= n; ++i) cout << " " << best[i];
            cout << endl;
        } else {
            cout << "! -1" << endl;
        }
        return 0;
    }

    // n >= 5
    int resp[6][6][6] = {0};
    for (int i = 1; i <= 5; ++i)
        for (int j = i + 1; j <= 5; ++j)
            for (int k = j + 1; k <= 5; ++k) {
                resp[i][j][k] = ask(i, j, k);
            }

    vector<int> assign(6);
    vector<vector<int>> consistent;

    function<void(int)> dfs5 = [&](int idx) {
        if (idx > 5) {
            bool ok = true;
            for (int i = 1; i <= 5; ++i)
                for (int j = i + 1; j <= 5; ++j)
                    for (int k = j + 1; k <= 5; ++k)
                        if (f(assign[i], assign[j], assign[k]) != resp[i][j][k]) {
                            ok = false;
                            break;
                        }
            if (ok) consistent.push_back(assign);
            return;
        }
        for (int v = 1; v <= 4; ++v) {
            assign[idx] = v;
            dfs5(idx + 1);
        }
    };
    dfs5(1);

    int p = -1, q = -1, x = -1;
    for (int i = 1; i <= 5 && p == -1; ++i) {
        for (int j = i + 1; j <= 5 && p == -1; ++j) {
            for (int val = 1; val <= 4; ++val) {
                bool all = true;
                for (auto &a : consistent) {
                    if (a[i] != val || a[j] != val) {
                        all = false;
                        break;
                    }
                }
                if (all) {
                    p = i;
                    q = j;
                    x = val;
                    break;
                }
            }
        }
    }

    if (x >= 2) {
        vector<int> ans(n + 1, 0);
        ans[p] = ans[q] = x;
        for (int k = 1; k <= n; ++k) {
            if (k == p || k == q) continue;
            int r = ask(p, q, k);
            ans[k] = inv[x][r];
        }
        cout << "!";
        for (int i = 1; i <= n; ++i) cout << " " << ans[i];
        cout << endl;
        return 0;
    }

    // x == 1
    vector<int> S;
    for (int k = 1; k <= n; ++k) {
        if (k == p || k == q) continue;
        int r = ask(p, q, k);
        if (r != 3) {
            S.push_back(k);
        }
    }

    if (S.empty()) {
        vector<int> ans(n + 1, 1);
        cout << "!";
        for (int i = 1; i <= n; ++i) cout << " " << ans[i];
        cout << endl;
        return 0;
    }

    if (S.size() >= 5) {
        vector<int> sub(S.begin(), S.begin() + 5);
        int resp2[5][5][5] = {0};
        for (int i = 0; i < 5; ++i)
            for (int j = i + 1; j < 5; ++j)
                for (int k = j + 1; k < 5; ++k) {
                    resp2[i][j][k] = ask(sub[i], sub[j], sub[k]);
                }

        vector<int> assign2(5);
        vector<vector<int>> consistent2;

        function<void(int)> dfs5b = [&](int idx) {
            if (idx > 4) {
                bool ok = true;
                for (int i = 0; i < 5; ++i)
                    for (int j = i + 1; j < 5; ++j)
                        for (int k = j + 1; k < 5; ++k)
                            if (f(assign2[i], assign2[j], assign2[k]) != resp2[i][j][k]) {
                                ok = false;
                                break;
                            }
                if (ok) consistent2.push_back(assign2);
                return;
            }
            for (int v = 1; v <= 4; ++v) {
                assign2[idx] = v;
                dfs5b(idx + 1);
            }
        };
        dfs5b(0);

        int p2 = -1, q2 = -1, x2 = -1;
        for (int i = 0; i < 5 && p2 == -1; ++i) {
            for (int j = i + 1; j < 5 && p2 == -1; ++j) {
                for (int val = 1; val <= 4; ++val) {
                    bool all = true;
                    for (auto &a : consistent2) {
                        if (a[i] != val || a[j] != val) {
                            all = false;
                            break;
                        }
                    }
                    if (all) {
                        p2 = i;
                        q2 = j;
                        x2 = val;
                        break;
                    }
                }
            }
        }

        int pp = sub[p2], qq = sub[q2];
        vector<int> ans(n + 1, 1);
        ans[pp] = ans[qq] = x2;
        for (int idx : S) {
            if (idx == pp || idx == qq) continue;
            int r = ask(pp, qq, idx);
            ans[idx] = inv[x2][r];
        }
        cout << "!";
        for (int i = 1; i <= n; ++i) cout << " " << ans[i];
        cout << endl;
        return 0;
    }

    // |S| <= 4
    vector<int> T = S;
    T.push_back(p);
    T.push_back(q);
    sort(T.begin(), T.end());
    int m = T.size();

    int resp3[6][6][6] = {0};
    for (int i = 0; i < m; ++i)
        for (int j = i + 1; j < m; ++j)
            for (int k = j + 1; k < m; ++k) {
                resp3[i][j][k] = ask(T[i], T[j], T[k]);
            }

    int sz = S.size();
    vector<int> bestAssign(sz);
    int count = 0;
    vector<int> cur(sz);

    function<void(int)> dfsS = [&](int idx) {
        if (idx == sz) {
            vector<int> val(m);
            for (int i = 0; i < m; ++i) {
                int idxT = T[i];
                if (idxT == p || idxT == q) {
                    val[i] = 1;
                } else {
                    int pos = lower_bound(S.begin(), S.end(), idxT) - S.begin();
                    val[i] = cur[pos];
                }
            }
            bool ok = true;
            for (int i = 0; i < m; ++i)
                for (int j = i + 1; j < m; ++j)
                    for (int k = j + 1; k < m; ++k)
                        if (f(val[i], val[j], val[k]) != resp3[i][j][k]) {
                            ok = false;
                            break;
                        }
            if (ok) {
                ++count;
                bestAssign = cur;
            }
            return;
        }
        for (int v = 2; v <= 4; ++v) {
            cur[idx] = v;
            dfsS(idx + 1);
        }
    };
    dfsS(0);

    if (count == 1) {
        vector<int> ans(n + 1, 1);
        for (int i = 0; i < sz; ++i) ans[S[i]] = bestAssign[i];
        cout << "!";
        for (int i = 1; i <= n; ++i) cout << " " << ans[i];
        cout << endl;
    } else {
        cout << "! -1" << endl;
    }

    return 0;
}
