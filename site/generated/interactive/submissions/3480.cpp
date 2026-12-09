#include <bits/stdc++.h>
using namespace std;

const double PHI = (1.0 + sqrt(5.0)) / 2.0;
const double V_WEIGHT[6] = {0.0, 1.0 - PHI, -PHI, PHI - 1.0, PHI, 0.0};
const int NEXT_H[6] = {1, 2, 5, 1, 1, 5};
const int NEXT_D[6] = {3, 3, 3, 4, 5, 5};

const int MAX_K = 24;
vector<vector<int>> maxB_table;

void precompute_dp() {
    maxB_table.reserve(MAX_K + 1);
    vector<int> maxB = {2, 1, 0};
    maxB_table.push_back(maxB);
    for (int k = 1; k <= MAX_K; k++) {
        int L = (int)maxB.size();
        vector<int> best_S(2 * L + 5, -1);
        for (int a1 = 0; a1 < L; a1++) {
            int b1 = maxB[a1];
            for (int a2 = a1; a2 < L; a2++) {
                int b2 = maxB[a2];
                int S = a1 + a2;
                int Acap = min(b1, a2) + min(b2, a1);
                if (S > best_S[Acap]) best_S[Acap] = S;
            }
        }
        int maxA = 0;
        for (int a = (int)best_S.size() - 1; a >= 0; a--) {
            if (best_S[a] != -1) {
                maxA = a;
                break;
            }
        }
        vector<int> sufS(maxA + 1, 0);
        int cur = 0;
        for (int a = maxA; a >= 0; a--) {
            if (best_S[a] > cur) cur = best_S[a];
            sufS[a] = cur;
        }
        vector<int> new_maxB(maxA + 1);
        for (int a = 0; a <= maxA; a++) {
            new_maxB[a] = sufS[a] - a;
        }
        maxB = move(new_maxB);
        maxB_table.push_back(maxB);
    }
}

inline int get_dp(int A, int B) {
    if (A + B <= 2) return 0;
    for (int k = 1; k <= MAX_K; k++) {
        if (A < (int)maxB_table[k].size() && B <= maxB_table[k][A]) {
            return k;
        }
    }
    return 1000;
}

struct Run {
    int st;
    int cnt;
};

vector<Run> apply_query(const vector<Run>& runs, int l, int r, bool is_in) {
    vector<Run> res;
    res.reserve(runs.size() + 2);
    int pos = 1;
    auto push = [&](int st, int c) {
        if (c <= 0) return;
        if (!res.empty() && res.back().st == st) {
            res.back().cnt += c;
        } else {
            res.push_back({st, c});
        }
    };
    for (const auto& [st, cnt] : runs) {
        int a = pos;
        int b = pos + cnt - 1;
        pos += cnt;
        if (a < l) {
            int c = min(b, l - 1) - a + 1;
            push(is_in ? NEXT_D[st] : NEXT_H[st], c);
        }
        int lo = max(a, l);
        int hi = min(b, r);
        if (lo <= hi) {
            int c = hi - lo + 1;
            push(is_in ? NEXT_H[st] : NEXT_D[st], c);
        }
        if (b > r) {
            int c = b - max(a, r + 1) + 1;
            push(is_in ? NEXT_D[st] : NEXT_H[st], c);
        }
    }
    return res;
}

pair<int, int> get_AB(const vector<Run>& runs) {
    int A = 0, B = 0;
    for (const auto& [st, cnt] : runs) {
        if (st == 0 || st == 1 || st == 3) A += cnt;
        else if (st == 2 || st == 4) B += cnt;
    }
    return {A, B};
}

pair<int, int> choose_query(const vector<Run>& runs, int n) {
    if (runs.size() == 1 && runs[0].st == 0) {
        return {1, n / 2};
    }
    auto [A, B] = get_AB(runs);
    int live = A + B;

    if (live <= 100) {
        vector<pair<int, int>> elems;
        elems.reserve(live);
        int pos = 1;
        for (const auto& [st, cnt] : runs) {
            if (st != 5) {
                for (int i = 0; i < cnt; i++) {
                    elems.push_back({pos + i, st});
                }
            }
            pos += cnt;
        }
        vector<array<int, 5>> pref(live + 1);
        pref[0] = {0, 0, 0, 0, 0};
        for (int i = 0; i < live; i++) {
            pref[i + 1] = pref[i];
            pref[i + 1][elems[i].second]++;
        }
        int totH = pref[live][1];
        int totHH = pref[live][2];
        int totD = pref[live][3];
        int totDD = pref[live][4];

        int best_max_dp = 1000000;
        int best_min_dp = 1000000;
        double best_max_phi = 1e18;
        pair<int, int> best_q = {1, n};

        auto eval_subset = [&](int hi, int hhi, int di, int ddi, int l, int r) {
            int ho = totH - hi;
            int hho = totHH - hhi;
            int do_ = totD - di;
            int ddo = totDD - ddi;
            int A_in = di + ddi + ho + hho;
            int B_in = hi + do_;
            int A_out = do_ + ddo + hi + hhi;
            int B_out = ho + di;
            int d_in = get_dp(A_in, B_in);
            int d_out = get_dp(A_out, B_out);
            int mx = max(d_in, d_out);
            int mn = min(d_in, d_out);
            double p_in = PHI * A_in + B_in;
            double p_out = PHI * A_out + B_out;
            double mxp = max(p_in, p_out);
            if (mx < best_max_dp ||
                (mx == best_max_dp && mn < best_min_dp) ||
                (mx == best_max_dp && mn == best_min_dp && mxp < best_max_phi - 1e-9)) {
                best_max_dp = mx;
                best_min_dp = mn;
                best_max_phi = mxp;
                best_q = {l, r};
            }
        };

        eval_subset(totH, totHH, totD, totDD, 1, n);
        for (int i = 0; i < live; i++) {
            for (int j = i; j < live; j++) {
                int hi = pref[j + 1][1] - pref[i][1];
                int hhi = pref[j + 1][2] - pref[i][2];
                int di = pref[j + 1][3] - pref[i][3];
                int ddi = pref[j + 1][4] - pref[i][4];
                eval_subset(hi, hhi, di, ddi, elems[i].first, elems[j].first);
            }
        }
        return best_q;
    }

    int R = (int)runs.size();
    vector<int> run_start(R + 1);
    vector<double> run_pref(R + 1, 0.0);
    run_start[0] = 1;
    for (int i = 0; i < R; i++) {
        run_start[i + 1] = run_start[i] + runs[i].cnt;
        run_pref[i + 1] = run_pref[i] + V_WEIGHT[runs[i].st] * runs[i].cnt;
    }
    double target = run_pref[R] / 2.0;

    double best_err = 1e18;
    pair<int, int> best_q = {1, n};

    for (int i = 0; i < R; i++) {
        double base = run_pref[i];
        int l = run_start[i];
        double want = base + target;
        for (int j = i; j < R; j++) {
            double v = V_WEIGHT[runs[j].st];
            double cur = run_pref[j];
            int cnt = runs[j].cnt;
            if (fabs(v) < 1e-12) {
                double err = fabs(cur - want);
                if (err < best_err) {
                    best_err = err;
                    best_q = {l, run_start[j]};
                }
            } else {
                double kf = (want - cur) / v;
                int cands[4] = {1, cnt, (int)floor(kf), (int)ceil(kf)};
                for (int k : cands) {
                    if (k >= 1 && k <= cnt) {
                        double val = cur + k * v;
                        double err = fabs(val - want);
                        if (err < best_err) {
                            best_err = err;
                            best_q = {l, run_start[j] + k - 1};
                        }
                    }
                }
            }
        }
    }
    return best_q;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    precompute_dp();

    vector<Run> runs = {{0, n}};
    while (true) {
        auto [A, B] = get_AB(runs);
        if (A + B <= 2) break;

        auto [l, r] = choose_query(runs, n);
        cout << "? " << l << " " << r << "\n" << flush;

        int c;
        if (!(cin >> c)) return 0;
        if (c == r - l) {
            runs = apply_query(runs, l, r, true);
        } else if (c == r - l + 1) {
            runs = apply_query(runs, l, r, false);
        } else {
            return 0;
        }
    }

    vector<int> cands;
    int pos = 1;
    for (const auto& [st, cnt] : runs) {
        if (st != 5) {
            for (int i = 0; i < cnt; i++) {
                cands.push_back(pos + i);
            }
        }
        pos += cnt;
    }
    if (cands.empty()) cands.push_back(1);

    cout << "! " << cands[0] << "\n" << flush;
    int res;
    if (!(cin >> res)) return 0;
    if (res == 1) {
        cout << "#\n" << flush;
        return 0;
    } else if (res == 0 && cands.size() >= 2) {
        cout << "! " << cands[1] << "\n" << flush;
        int res2;
        if (!(cin >> res2)) return 0;
        cout << "#\n" << flush;
        return 0;
    } else if (res == 0) {
        cout << "#\n" << flush;
        return 0;
    }
    return 0;
}
