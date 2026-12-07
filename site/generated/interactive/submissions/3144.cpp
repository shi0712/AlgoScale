#include <bits/stdc++.h>
using namespace std;

using U = unsigned long long;
constexpr int MAXW = 40;

struct Plan {
    bool right = false;
    int endpoint = -1;
    int maxv = 0;
    long long prod = -1;
    array<U, MAXW> h{};
};

inline void applyWord(U &word, U mask, U valid, int &ones) {
    U old = word & valid;
    word ^= mask;
    U now = word & valid;
    ones += __builtin_popcountll(now) - __builtin_popcountll(old);
}

inline void flipRange(array<U, MAXW> &h, const array<U, MAXW> &valid,
                      int l, int r, int W, int &ones) {
    if (l >= r) return;
    int wl = l >> 6;
    int wr = (r - 1) >> 6;
    int lb = l & 63;
    int rb = (r - 1) & 63;

    for (int w = wl; w <= wr; ++w) {
        U mask;
        if (wl == wr) {
            mask = (~0ULL << lb) & (~0ULL >> (63 - rb));
        } else if (w == wl) {
            mask = ~0ULL << lb;
        } else if (w == wr) {
            mask = ~0ULL >> (63 - rb);
        } else {
            mask = ~0ULL;
        }
        mask &= valid[w];
        applyWord(h[w], mask, valid[w], ones);
    }
}

void buildCut(const vector<int> &cand, int m, vector<int> &cut) {
    cut.resize(m);
    int p = 0;
    int s = static_cast<int>(cand.size());
    for (int k = 0; k < m; ++k) {
        while (p < s && cand[p] <= k) ++p;
        cut[k] = p;
    }
}

Plan makePlan(bool right, int L, int R, const vector<int> &rankAtPos,
              const vector<int> &cut, const vector<int> &cand) {
    int s = static_cast<int>(cand.size());
    int W = (s + 63) / 64;

    array<U, MAXW> valid{};
    for (int w = 0; w < W; ++w) valid[w] = ~0ULL;
    if (s & 63) valid[W - 1] = (1ULL << (s & 63)) - 1;

    array<U, MAXW> h{};
    Plan best;
    best.right = right;
    best.maxv = s + 1;
    best.prod = -1;

    int ones = 0;
    int lower = (s + 1) / 2;

    if (right) {
        for (int i = R; i >= L; --i) {
            int idx = cut[rankAtPos[i]];
            flipRange(h, valid, 0, idx, W, ones);

            int maxv = max(ones, s - ones);
            long long prod = 1LL * ones * (s - ones);
            if (maxv < best.maxv || (maxv == best.maxv && prod > best.prod)) {
                best.maxv = maxv;
                best.prod = prod;
                best.endpoint = i;
                best.h = h;
            }
            if (best.maxv == lower) break;
        }
    } else {
        for (int i = L; i <= R; ++i) {
            int idx = cut[rankAtPos[i]];
            flipRange(h, valid, idx, s, W, ones);

            int maxv = max(ones, s - ones);
            long long prod = 1LL * ones * (s - ones);
            if (maxv < best.maxv || (maxv == best.maxv && prod > best.prod)) {
                best.maxv = maxv;
                best.prod = prod;
                best.endpoint = i;
                best.h = h;
            }
            if (best.maxv == lower) break;
        }
    }

    return best;
}

bool better(const Plan &a, const Plan &b) {
    if (a.maxv != b.maxv) return a.maxv < b.maxv;
    return a.prod > b.prod;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    int start = (n + 1) / 2;

    vector<int> order;
    order.push_back(start);

    vector<int> rankAtPos(n + 1, 0);
    vector<int> suf(n + 2, 0), pre(n + 2, 0);

    int L = start, R = start;
    vector<int> cand, cut;

    while (R - L + 1 < n) {
        int m = R - L + 1;

        cand.resize(m + 1);
        iota(cand.begin(), cand.end(), 0);
        buildCut(cand, m, cut);

        Plan plan;
        bool have = false;

        if (R < n) {
            plan = makePlan(true, L, R, rankAtPos, cut, cand);
            have = true;
        }
        if (L > 1) {
            Plan other = makePlan(false, L, R, rankAtPos, cut, cand);
            if (!have || better(other, plan)) plan = other;
        }

        while (cand.size() > 1) {
            int ql, qr, known;
            if (plan.right) {
                ql = plan.endpoint;
                qr = R + 1;
                known = suf[ql];
            } else {
                ql = L - 1;
                qr = plan.endpoint;
                known = pre[qr];
            }

            cout << "? " << ql << ' ' << qr << '\n' << flush;

            int response;
            if (!(cin >> response) || response < 0) return 0;

            int bit = response ^ known;

            vector<int> next;
            next.reserve(cand.size());
            for (int i = 0; i < static_cast<int>(cand.size()); ++i) {
                bool hbit = (plan.h[i >> 6] >> (i & 63)) & 1ULL;
                if (hbit == (bit != 0)) next.push_back(cand[i]);
            }
            cand.swap(next);

            if (cand.size() > 1) {
                buildCut(cand, m, cut);
                plan = makePlan(plan.right, L, R, rankAtPos, cut, cand);
            }
        }

        int t = cand[0];

        if (plan.right) {
            int x = R + 1;
            int par = 0;
            for (int i = R; i >= L; --i) {
                par ^= (rankAtPos[i] >= t);
                suf[i] ^= par;
            }
            pre[x] = pre[R] ^ par;
            suf[x] = 0;

            order.insert(order.begin() + t, x);
            for (int i = 0; i < static_cast<int>(order.size()); ++i) {
                rankAtPos[order[i]] = i;
            }
            R = x;
        } else {
            int x = L - 1;
            int par = 0;
            for (int i = L; i <= R; ++i) {
                par ^= (rankAtPos[i] < t);
                pre[i] ^= par;
            }
            suf[x] = suf[L] ^ par;
            pre[x] = 0;

            order.insert(order.begin() + t, x);
            for (int i = 0; i < static_cast<int>(order.size()); ++i) {
                rankAtPos[order[i]] = i;
            }
            L = x;
        }
    }

    vector<int> answer(n + 1);
    for (int i = 0; i < n; ++i) answer[order[i]] = i + 1;

    cout << '!';
    for (int i = 1; i <= n; ++i) cout << ' ' << answer[i];
    cout << '\n' << flush;
    return 0;
}
