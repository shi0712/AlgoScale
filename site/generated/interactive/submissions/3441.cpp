#include <bits/stdc++.h>
using namespace std;

int n;

int ask(const string& s) {
    cout << s << '\n';
    cout.flush();
    int resp;
    if (!(cin >> resp) || resp == -1 || resp == n) {
        exit(0);
    }
    return resp;
}

string bits_to_str(const vector<uint8_t>& bits) {
    string s(n, 'F');
    for (int i = 0; i < n; ++i) {
        if (bits[i]) s[i] = 'T';
    }
    return s;
}

void solve_small(int S) {
    vector<int> cands;
    int total = 1 << n;
    for (int m = 0; m < total; ++m) {
        if (__builtin_popcount(m) == S) cands.push_back(m);
    }
    mt19937 rng(712367821);
    auto mask_to_str = [&](int m) {
        string s(n, 'F');
        for (int i = 0; i < n; ++i) {
            if ((m >> i) & 1) s[i] = 'T';
        }
        return s;
    };

    while (cands.size() > 1) {
        if (cands.size() == 2) {
            ask(mask_to_str(cands[0]));
            ask(mask_to_str(cands[1]));
            return;
        }
        vector<int> pool;
        if (n <= 10) {
            pool.resize(total);
            iota(pool.begin(), pool.end(), 0);
        } else {
            pool = cands;
            for (int i = 0; i < 512; ++i) {
                pool.push_back((int)(rng() & (total - 1)));
            }
        }
        int best_q = cands[0];
        int best_max = (int)cands.size() + 1;
        long long best_sq = (1LL << 60);
        int best_in_cands = 0;
        int cnt[16];
        for (int q : pool) {
            memset(cnt, 0, sizeof(int) * (n + 1));
            for (int x : cands) {
                ++cnt[n - __builtin_popcount(q ^ x)];
            }
            int mx = 0;
            long long sq = 0;
            for (int k = 0; k <= n; ++k) {
                if (cnt[k] > mx) mx = cnt[k];
                sq += 1LL * cnt[k] * cnt[k];
            }
            int in_c = (cnt[n] > 0) ? 1 : 0;
            if (mx < best_max ||
                (mx == best_max && sq < best_sq) ||
                (mx == best_max && sq == best_sq && in_c > best_in_cands)) {
                best_max = mx;
                best_sq = sq;
                best_in_cands = in_c;
                best_q = q;
            }
        }
        int resp = ask(mask_to_str(best_q));
        vector<int> next_cands;
        for (int x : cands) {
            if (n - __builtin_popcount(best_q ^ x) == resp) {
                next_cands.push_back(x);
            }
        }
        cands.swap(next_cands);
    }
    if (!cands.empty()) {
        ask(mask_to_str(cands[0]));
    }
}

void solve_sparse(int S) {
    vector<uint8_t> ans(n, 0);
    struct Interval { int l, r, s; };
    queue<Interval> q;
    q.push({0, n - 1, S});

    while (!q.empty()) {
        auto [l, r, s] = q.front();
        q.pop();
        if (q.empty() && r - l + 1 == 2 && s == 1) {
            ans[l] = 1;
            ans[r] = 0;
            ask(bits_to_str(ans));
            ans[l] = 0;
            ans[r] = 1;
            ask(bits_to_str(ans));
            return;
        }
        int mid = (l + r) / 2;
        int lenL = mid - l + 1;
        int lenR = r - mid;
        string qs(n, 'F');
        for (int i = l; i <= mid; ++i) qs[i] = 'T';
        int resp = ask(qs);
        int sL = (resp - n + lenL + S) / 2;
        int sR = s - sL;

        if (sL == 0) {
            for (int i = l; i <= mid; ++i) ans[i] = 0;
        } else if (sL == lenL) {
            for (int i = l; i <= mid; ++i) ans[i] = 1;
        } else {
            q.push({l, mid, sL});
        }

        if (sR == 0) {
            for (int i = mid + 1; i <= r; ++i) ans[i] = 0;
        } else if (sR == lenR) {
            for (int i = mid + 1; i <= r; ++i) ans[i] = 1;
        } else {
            q.push({mid + 1, r, sR});
        }
    }
    ask(bits_to_str(ans));
}

int split_upper_bound(int len, int k) {
    int cost = 0;
    int nodes = 1;
    int cur = len;
    while (cur > 1) {
        cost += min(nodes, k);
        nodes = min(len, nodes * 2);
        cur = (cur + 1) / 2;
    }
    return cost;
}

struct Choice {
    int type; // 0 = BASE, 1 = DOUBLE, 2 = SUM
    int a, b;
};

static const int R_MAX = 255;
int dp[R_MAX + 1];
Choice choice[R_MAX + 1];

vector<vector<uint8_t>> build_matrix(int r) {
    if (r == 1) return {{1}};
    if (choice[r].type == 1) {
        int h = choice[r].a;
        auto M = build_matrix(h);
        int ch = dp[h];
        int c = 2 * ch + h + 1;
        vector<vector<uint8_t>> res(r, vector<uint8_t>(c, 0));
        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < ch; ++j) {
                res[i][j] = M[i][j];
                res[i][ch + j] = 1 - M[i][j];
            }
            res[i][2 * ch + i] = 1;
            res[i][2 * ch + h] = 1;
        }
        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < ch; ++j) {
                res[h + i][j] = M[i][j];
                res[h + i][ch + j] = M[i][j];
            }
        }
        for (int j = 0; j < ch; ++j) {
            res[2 * h][ch + j] = 1;
        }
        res[2 * h][2 * ch + h] = 1;
        return res;
    } else {
        int a = choice[r].a, b = choice[r].b;
        auto Ma = build_matrix(a);
        auto Mb = build_matrix(b);
        int ca = dp[a], cb = dp[b];
        vector<vector<uint8_t>> res(r, vector<uint8_t>(ca + cb, 0));
        for (int i = 0; i < a; ++i)
            for (int j = 0; j < ca; ++j)
                res[i][j] = Ma[i][j];
        for (int i = 0; i < b; ++i)
            for (int j = 0; j < cb; ++j)
                res[a + i][ca + j] = Mb[i][j];
        return res;
    }
}

bool decode(int r, const vector<int>& y, vector<uint8_t>& out) {
    if (r == 1) {
        if (y[0] != 0 && y[0] != 1) return false;
        out = {(uint8_t)y[0]};
        return true;
    }
    if (choice[r].type == 1) {
        int h = choice[r].a;
        int ch = dp[h];
        int L = y[2 * h];
        if (L < 0 || L > ch + 1) return false;
        vector<uint8_t> w(h);
        vector<int> yu(h), yv(h);
        for (int i = 0; i < h; ++i) {
            int val = y[i] + y[h + i] - L;
            if (val < 0) return false;
            w[i] = val & 1;
            yu[i] = (val - w[i]) / 2;
            yv[i] = y[h + i] - yu[i];
            if (yv[i] < 0) return false;
        }
        vector<uint8_t> u, v;
        if (!decode(h, yu, u)) return false;
        if (!decode(h, yv, v)) return false;
        int sum_v = 0;
        for (uint8_t bit : v) sum_v += bit;
        int w0 = L - sum_v;
        if (w0 != 0 && w0 != 1) return false;
        out.clear();
        out.reserve(2 * ch + h + 1);
        out.insert(out.end(), u.begin(), u.end());
        out.insert(out.end(), v.begin(), v.end());
        out.insert(out.end(), w.begin(), w.end());
        out.push_back((uint8_t)w0);
        return true;
    } else {
        int a = choice[r].a, b = choice[r].b;
        vector<int> ya(y.begin(), y.begin() + a);
        vector<int> yb(y.begin() + a, y.end());
        vector<uint8_t> xa, xb;
        if (!decode(a, ya, xa)) return false;
        if (!decode(b, yb, xb)) return false;
        out.clear();
        out.reserve(xa.size() + xb.size());
        out.insert(out.end(), xa.begin(), xa.end());
        out.insert(out.end(), xb.begin(), xb.end());
        return true;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    int r0 = ask(string(n, 'F'));
    int S = n - r0;
    if (S == n) {
        ask(string(n, 'T'));
        return 0;
    }

    if (n <= 12) {
        solve_small(S);
        return 0;
    }

    dp[1] = 1;
    choice[1] = {0, 0, 0};
    for (int r = 2; r <= R_MAX; ++r) {
        dp[r] = 0;
        if (r % 2 == 1) {
            int h = (r - 1) / 2;
            int c = 2 * dp[h] + h + 1;
            if (c > dp[r]) {
                dp[r] = c;
                choice[r] = {1, h, 0};
            }
        }
        for (int a = 1; a <= r / 2; ++a) {
            int b = r - a;
            int c = dp[a] + dp[b];
            if (c > dp[r]) {
                dp[r] = c;
                choice[r] = {2, a, b};
            }
        }
    }

    int best_r = 1;
    while (best_r <= R_MAX && dp[best_r] < n) ++best_r;

    int k = min(S, n - S);
    if (split_upper_bound(n, k) < best_r) {
        solve_sparse(S);
        return 0;
    }

    auto M = build_matrix(best_r);
    int C = dp[best_r];
    unordered_map<string, int> cache;
    auto get_dot = [&](const vector<uint8_t>& row) -> int {
        string s(n, 'F'), comp(n, 'T');
        int pop = 0;
        for (int j = 0; j < n; ++j) {
            if (row[j]) {
                s[j] = 'T';
                comp[j] = 'F';
                ++pop;
            }
        }
        if (pop == 0) return 0;
        if (pop == n) return S;
        auto it = cache.find(s);
        if (it != cache.end()) return it->second;
        auto it2 = cache.find(comp);
        if (it2 != cache.end()) return S - it2->second;
        int resp = ask(s);
        int dot = (resp - n + pop + S) / 2;
        cache[s] = dot;
        return dot;
    };

    vector<int> y(best_r, 0);
    if (choice[best_r].type == 1) {
        for (int i = 0; i < best_r - 1; ++i) {
            y[i] = get_dot(M[i]);
        }
        int h = choice[best_r].a;
        int ch = dp[h];
        int maxL = min(S, ch + 1);
        vector<vector<uint8_t>> valid_cands;
        vector<uint8_t> tmp;
        for (int L = 0; L <= maxL; ++L) {
            y[best_r - 1] = L;
            if (!decode(best_r, y, tmp)) continue;
            bool ok = true;
            for (int j = n; j < C; ++j) {
                if (tmp[j] != 0) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;
            int sum_x = 0;
            for (int j = 0; j < n; ++j) sum_x += tmp[j];
            if (sum_x != S) continue;
            tmp.resize(n);
            valid_cands.push_back(tmp);
            if (valid_cands.size() >= 3) break;
        }
        if (valid_cands.size() == 1) {
            ask(bits_to_str(valid_cands[0]));
            return 0;
        }
        if (valid_cands.size() == 2) {
            ask(bits_to_str(valid_cands[0]));
            ask(bits_to_str(valid_cands[1]));
            return 0;
        }
        y[best_r - 1] = get_dot(M[best_r - 1]);
        vector<uint8_t> ans;
        decode(best_r, y, ans);
        ans.resize(n);
        ask(bits_to_str(ans));
    } else {
        for (int i = 0; i < best_r; ++i) {
            y[i] = get_dot(M[i]);
        }
        vector<uint8_t> ans;
        decode(best_r, y, ans);
        ans.resize(n);
        ask(bits_to_str(ans));
    }

    return 0;
}
