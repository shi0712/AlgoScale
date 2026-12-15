#include <bits/stdc++.h>
using namespace std;

using i64 = long long;
using u64 = unsigned long long;

static const i64 NMAX = 100000000000000LL; // 10^14

static const int KCAND = 24;
static const int KCOARSE = 32;
static const int KFINE = 8192;
static const int TOPK = 4;
static const int EXACT = 2048;
static const double WEND = 0.06;

static inline i64 base_query(i64 L, i64 R, i64 B) {
    if (B <= L) return L; // guaranteed successful query (farm)
    i64 mid = L + (R - L + 1) / 2;
    i64 x = min(mid, B);
    if (x < L + 1) x = L + 1;
    return x;
}

static inline int sim_base(i64 L, i64 R, i64 B, i64 M) {
    int cnt = 0;
    while (L < R) {
        ++cnt;
        i64 x = base_query(L, R, B);
        if (x <= L) {
            B += x;
        } else if (x > M) {
            R = x - 1;
            B -= x;
        } else {
            L = x;
            B += x;
        }
        if (cnt > 1000) break;
    }
    return cnt;
}

static void make_samples(i64 L, i64 R, int K, vector<i64>& out, mt19937_64& rng) {
    out.clear();
    i64 w = R - L + 1;
    if (w <= EXACT) {
        out.reserve((size_t)w);
        for (i64 m = L; m <= R; ++m) out.push_back(m);
        return;
    }
    out.reserve(K);
    if (w <= K) {
        u64 uw = (u64)w;
        for (int i = 0; i < K; ++i) out.push_back(L + (i64)(rng() % uw));
    } else {
        for (int i = 0; i < K; ++i) {
            i64 lo = L + (i64)((__int128)w * i / K);
            i64 hi = L + (i64)((__int128)w * (i + 1) / K);
            out.push_back(lo + (i64)(rng() % (u64)(hi - lo)));
        }
    }
}

static double eval_cand(i64 L, i64 R, i64 B, i64 x,
                        const vector<i64>& samples) {
    double sum = 0;
    if (x <= L) {
        for (i64 M : samples) sum += sim_base(L, R, B + x, M);
    } else {
        i64 L2 = L, R2 = x - 1, B2 = B - x;
        i64 L3 = x, R3 = R, B3 = B + x;
        for (i64 M : samples) {
            if (M < x) sum += sim_base(L2, R2, B2, M);
            else sum += sim_base(L3, R3, B3, M);
        }
    }
    double res = 1.0 + sum / (double)samples.size();
    if (WEND > 0 && R == NMAX) {
        int dR = 0;
        if (x <= L) dR = sim_base(L, R, B + x, R);
        else if (x <= R) dR = sim_base(x, R, B + x, R);
        res += WEND * (double)dR;
    }
    return res;
}

static i64 choose_query(i64 L, i64 R, i64 B, mt19937_64& rng) {
    if (L >= R) return L;
    if (B <= L) {
        if (L >= 1) return L; // farm
        return 1;
    }
    i64 hi = min(R, B);
    if (hi <= L) {
        if (L >= 1) return L;
        return 1;
    }

    vector<i64> cands;
    auto add = [&](i64 x) {
        if (x >= 1 && x <= hi) cands.push_back(x);
    };
    add(hi);
    add(L + 1);
    add(L + (R - L + 1) / 2);
    for (int j = 1; j <= KCAND; ++j) {
        double p = (double)j / (KCAND + 1);
        add(L + 1 + (i64)(p * (double)(hi - (L + 1))));
    }
    for (i64 d = 1; d <= 8 && d <= hi - L - 1; d *= 2) add(hi - d);
    sort(cands.begin(), cands.end());
    cands.erase(unique(cands.begin(), cands.end()), cands.end());

    vector<i64> sc, sf;
    i64 w = R - L + 1;
    if (w <= EXACT) {
        make_samples(L, R, 0, sc, rng);
        sf = sc;
    } else {
        make_samples(L, R, KCOARSE, sc, rng);
        make_samples(L, R, KFINE, sf, rng);
    }

    struct Item { double c; i64 x; };
    vector<Item> coarse;
    coarse.reserve(cands.size());
    for (i64 x : cands) coarse.push_back({eval_cand(L, R, B, x, sc), x});
    sort(coarse.begin(), coarse.end(),
         [](const Item& a, const Item& b) { return a.c < b.c; });

    i64 basex = base_query(L, R, B);
    vector<i64> top;
    for (const auto& it : coarse) {
        bool in = false;
        for (i64 y : top) if (y == it.x) { in = true; break; }
        if (in) continue;
        top.push_back(it.x);
        if ((int)top.size() >= TOPK) break;
    }
    bool hasbase = false;
    for (i64 y : top) if (y == basex) { hasbase = true; break; }
    if (!hasbase) top.push_back(basex);

    double best = 1e100;
    i64 bestx = basex;
    for (i64 x : top) {
        double c = eval_cand(L, R, B, x, sf);
        if (c < best) { best = c; bestx = x; }
    }
    if (bestx <= L) {
        if (L >= 1) bestx = L;
        else bestx = min(hi, (i64)1);
    }
    if (bestx > hi) bestx = hi;
    return bestx;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    mt19937_64 rng(123456789ULL);

    i64 L = 0, R = NMAX, B = 1;
    while (L < R) {
        i64 X = choose_query(L, R, B, rng);
        cout << "? " << X << '\n' << flush;

        string resp;
        if (!(cin >> resp)) return 0;
        if (resp == "Lucky!") {
            L = X;
            B += X;
        } else if (resp == "Fraudster!") {
            R = X - 1;
            B -= X;
        } else {
            // Fired! or judge closed the stream
            return 0;
        }
    }
    cout << "! " << L << '\n' << flush;
    return 0;
}
