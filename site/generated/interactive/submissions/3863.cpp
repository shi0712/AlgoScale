#include <bits/stdc++.h>
using namespace std;
using ull = unsigned long long;

static inline uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

struct Solver {
    int K, K1, K2, T0;
    int NL, NR;
    ull base;
    vector<ull> pw, cL, cR;
    vector<uint64_t> qmask;
    int cap, hmask;
    vector<ull> keys;
    vector<int> head, nxt;
    static constexpr ull EMPTY = ~0ULL;
    mt19937_64 rng;
    int sampleN = 70;
    int hillPass = 1;

    Solver(int K_, int T0_, uint64_t seed) : K(K_), T0(T0_), rng(seed) {
        K1 = K / 2;
        K2 = K - K1;
        NL = 1 << K1;
        NR = 1 << K2;
        base = (ull)K + 1;
        pw.resize(T0);
        if (T0 > 0) {
            pw[0] = 1;
            for (int t = 1; t < T0; ++t) pw[t] = pw[t - 1] * base;
        }
        cap = 1;
        while (cap < NR * 2) cap <<= 1;
        hmask = cap - 1;
        keys.assign(cap, EMPTY);
        head.assign(cap, -1);
        nxt.assign(NR, -1);

        qmask.resize(T0);
        for (int t = 0; t < T0; ++t) {
            uint64_t m = 0;
            for (int i = 0; i < K; ++i)
                if (rng() & 1) m |= 1ULL << i;
            qmask[t] = m;
        }
        cL.assign(K1, 0);
        cR.assign(K2, 0);
        for (int i = 0; i < K1; ++i) {
            ull s = 0;
            for (int t = 0; t < T0; ++t)
                if ((qmask[t] >> i) & 1) s += pw[t];
            cL[i] = s;
        }
        for (int i = 0; i < K2; ++i) {
            ull s = 0;
            for (int t = 0; t < T0; ++t)
                if ((qmask[t] >> (K1 + i)) & 1) s += pw[t];
            cR[i] = s;
        }
        ull rkey = 0;
        insert(0, 0);
        for (int s = 1; s < NR; ++s) {
            int bit = __builtin_ctz(s);
            int gray = s ^ (s >> 1);
            if ((gray >> bit) & 1) rkey += cR[bit];
            else rkey -= cR[bit];
            insert(rkey, gray);
        }
    }

    inline void insert(ull key, int r) {
        int idx = (int)(splitmix64(key) & (ull)hmask);
        while (true) {
            if (keys[idx] == EMPTY) {
                keys[idx] = key;
                head[idx] = r;
                nxt[r] = -1;
                return;
            }
            if (keys[idx] == key) {
                nxt[r] = head[idx];
                head[idx] = r;
                return;
            }
            idx = (idx + 1) & hmask;
        }
    }
    inline int find(ull key) const {
        int idx = (int)(splitmix64(key) & (ull)hmask);
        while (true) {
            if (keys[idx] == EMPTY) return -1;
            if (keys[idx] == key) return head[idx];
            idx = (idx + 1) & hmask;
        }
    }

    vector<uint64_t> enumerate(const vector<int>& y, int lowW, int highW) const {
        ull Ykey = 0;
        for (int t = 0; t < T0; ++t) Ykey += (ull)y[t] * pw[t];
        vector<uint64_t> cand;
        ull lkey = 0;
        auto checkAdd = [&](int lmask, ull target) {
            int h = find(target);
            if (h == -1) return;
            for (int r = h; r != -1; r = nxt[r]) {
                uint64_t full = (uint64_t)lmask | ((uint64_t)r << K1);
                int w = __builtin_popcountll(full);
                if (w >= lowW && w <= highW) cand.push_back(full);
            }
        };
        checkAdd(0, Ykey);
        for (int s = 1; s < NL; ++s) {
            int bit = __builtin_ctz(s);
            int gray = s ^ (s >> 1);
            if ((gray >> bit) & 1) lkey += cL[bit];
            else lkey -= cL[bit];
            checkAdd(gray, Ykey - lkey);
        }
        return cand;
    }

    inline long long evalScore(const vector<uint64_t>& cand, uint64_t qm) const {
        int cnt[68];
        int sz = K + 1;
        for (int i = 0; i < sz; ++i) cnt[i] = 0;
        for (uint64_t x : cand) ++cnt[__builtin_popcountll(x & qm)];
        long long score = 0;
        for (int c = 0; c < sz; ++c)
            if (cnt[c] > 1) score += 1LL * cnt[c] * cnt[c];
        return score;
    }

    uint64_t chooseQuery(const vector<uint64_t>& cand) {
        size_t C = cand.size();
        uint64_t bestq = 0;
        long long bestScore = LLONG_MAX;
        int samples = sampleN;
        if (C > 100000) samples = 20;
        else if (C > 20000) samples = 40;
        for (int si = 0; si < samples; ++si) {
            uint64_t qm = 0;
            if ((si & 3) == 3) {
                int pp = 25 + (int)(rng() % 51);
                for (int i = 0; i < K; ++i)
                    if ((int)(rng() % 100) < pp) qm |= 1ULL << i;
            } else {
                for (int i = 0; i < K; ++i)
                    if (rng() & 1) qm |= 1ULL << i;
            }
            long long sc = evalScore(cand, qm);
            if (sc < bestScore) {
                bestScore = sc;
                bestq = qm;
            }
        }
        if (C <= 30000) {
            for (int iter = 0; iter < hillPass; ++iter) {
                bool imp = false;
                for (int bit = 0; bit < K; ++bit) {
                    uint64_t qm = bestq ^ (1ULL << bit);
                    long long sc = evalScore(cand, qm);
                    if (sc < bestScore) {
                        bestScore = sc;
                        bestq = qm;
                        imp = true;
                    }
                }
                if (!imp) break;
            }
        }
        long long total = (long long)C * (long long)C;
        if (bestScore >= total) {
            uint64_t diff = 0;
            for (uint64_t x : cand) diff |= (x ^ cand[0]);
            if (diff) {
                int bit = __builtin_ctzll(diff);
                bestq = 1ULL << bit;
            }
        }
        return bestq;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto sendSheet = [&](const string& s) -> int {
        cout << s << '\n' << flush;
        int r;
        if (!(cin >> r)) return -2;
        if (r == -1) return -2;
        return r;
    };

    string allF(n, 'F');
    int r0 = sendSheet(allF);
    if (r0 == -2) return 0;
    if (r0 == n) return 0;

    int W = n - r0; // number of T's in the secret

    if (W == n) {
        string allT(n, 'T');
        int r = sendSheet(allT);
        (void)r;
        return 0;
    }

    int Kbase = min(44, n);
    auto chooseT0 = [&](int klen) -> int {
        if (klen <= 1) return 0;
        int t;
        if (klen >= 42) t = 10;
        else t = (int)llround(klen * 0.25);
        if (t < 1) t = 1;
        if (t > klen) t = klen;
        while (t > 0) {
            __uint128_t p = 1;
            ull b = (ull)klen + 1;
            bool ok = true;
            for (int i = 0; i < t; ++i) {
                p *= b;
                if (p > (__uint128_t)ULLONG_MAX) { ok = false; break; }
            }
            if (ok) break;
            --t;
        }
        return t;
    };

    vector<int> ans(n, 0);
    int pos = 0;
    int R = W, L = n;
    map<pair<int,int>, Solver*> cache;

    while (pos < n) {
        if (R == 0) {
            for (int i = pos; i < n; ++i) ans[i] = 0;
            break;
        }
        if (R == L) {
            for (int i = pos; i < n; ++i) ans[i] = 1;
            break;
        }
        int klen = min(Kbase, n - pos);
        int lowW = max(0, R - (L - klen));
        int highW = min(klen, R);
        int T0 = chooseT0(klen);

        pair<int,int> key = {klen, T0};
        Solver* sol;
        auto it = cache.find(key);
        if (it != cache.end()) sol = it->second;
        else {
            uint64_t seed = 0x123456789abcdefULL ^ ((uint64_t)klen << 40) ^ ((uint64_t)T0 << 24);
            sol = new Solver(klen, T0, seed);
            cache[key] = sol;
        }

        vector<int> y(T0);
        for (int t = 0; t < T0; ++t) {
            uint64_t qm = sol->qmask[t];
            string s(n, 'F');
            for (int i = 0; i < klen; ++i)
                if ((qm >> i) & 1ULL) s[pos + i] = 'T';
            int r = sendSheet(s);
            if (r == -2) return 0;
            if (r == n) return 0;
            int Q = __builtin_popcountll(qm);
            int I = (r - n + Q + W) / 2;
            y[t] = I;
        }

        vector<uint64_t> cand = sol->enumerate(y, lowW, highW);
        while (cand.size() > 1) {
            uint64_t qm = sol->chooseQuery(cand);
            string s(n, 'F');
            for (int i = 0; i < klen; ++i)
                if ((qm >> i) & 1ULL) s[pos + i] = 'T';
            int r = sendSheet(s);
            if (r == -2) return 0;
            if (r == n) return 0;
            int Q = __builtin_popcountll(qm);
            int I = (r - n + Q + W) / 2;
            vector<uint64_t> nc;
            nc.reserve(cand.size());
            for (uint64_t x : cand)
                if (__builtin_popcountll(x & qm) == I) nc.push_back(x);
            if (nc.empty()) {
                // Should never happen; terminate gracefully.
                return 0;
            }
            cand.swap(nc);
        }
        if (cand.empty()) return 0;

        uint64_t mask = cand[0];
        int wc = __builtin_popcountll(mask);
        for (int i = 0; i < klen; ++i) ans[pos + i] = (mask >> i) & 1ULL;
        R -= wc;
        L -= klen;
        pos += klen;
    }

    string finalSheet(n, 'F');
    for (int i = 0; i < n; ++i)
        if (ans[i]) finalSheet[i] = 'T';
    int rf = sendSheet(finalSheet);
    (void)rf;
    return 0;
}
