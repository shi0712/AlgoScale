#include <bits/stdc++.h>
using namespace std;

static long long n;
static int N;
static vector<char> alive;      // model of R: numbers not yet covered by a B query
static long long aliveCnt;

static long long readResp() {
    long long r;
    if (scanf("%lld", &r) != 1) exit(0);
    if (r < 0) exit(0);
    return r;
}

static long long expectedMul(long long a) {
    if (a == 1) return aliveCnt;
    long long c = 0;
    for (long long j = a; j <= N; j += a) if (alive[(size_t)j]) ++c;
    return c;
}

static void killMul(long long a) {
    for (long long j = a; j <= N; j += a)
        if (alive[(size_t)j]) { alive[(size_t)j] = 0; --aliveCnt; }
}

// returns bit = [x already removed from R] && [a | x]
static int queryA(long long a) {
    long long e = expectedMul(a);
    printf("A %lld\n", a);
    fflush(stdout);
    long long r = readResp();
    return (r > e) ? 1 : 0;
}

static int queryB(long long a) {
    long long e = expectedMul(a);
    printf("B %lld\n", a);
    fflush(stdout);
    long long r = readResp();
    killMul(a);
    return (r > e) ? 1 : 0;
}

[[noreturn]] static void answerX(long long a) {
    printf("C %lld\n", a);
    fflush(stdout);
    exit(0);
}

int main() {
    if (scanf("%lld", &n) != 1) return 0;
    if (n <= 1) answerX(1);
    N = (int)n;

    int sq = (int)sqrtl((long double)n);
    while ((long long)(sq + 1) * (sq + 1) <= n) ++sq;
    while ((long long)sq * sq > n) --sq;
    if (sq < 1) sq = 1;

    vector<char> comp(N + 1, 0);
    vector<int> sp, lp;
    for (int i = 2; i <= N; ++i) {
        if (!comp[i]) {
            if (i <= sq) sp.push_back(i); else lp.push_back(i);
            for (long long j = (long long)i * i; j <= N; j += i) comp[(size_t)j] = 1;
        }
    }

    alive.assign(N + 1, 1);
    alive[0] = 0;
    aliveCnt = N;

    int sz = (int)sp.size();
    vector<char> extra(sz, 0);
    int firstExtra = -1;
    for (int i = 0; i < sz; ++i) {
        int bit = queryB(sp[i]);          // free bit once x has been removed from R
        if (bit) { extra[i] = 1; if (firstExtra < 0) firstExtra = i; }
    }
    // Now R = {1} U {primes > sq}

    bool hasSmall;
    if (firstExtra >= 0) hasSmall = true;
    else if (sz == 0) hasSmall = false;
    else hasSmall = (queryA(1) == 1);

    if (hasSmall) {
        vector<int> facs;
        long long d = 1;
        int bound = (firstExtra >= 0 ? firstExtra : sz);
        for (int i = bound; i < sz; ++i) if (extra[i]) { facs.push_back(sp[i]); d *= sp[i]; }
        {
            // exactly one of sp[0..bound-1] divides x (the smallest prime factor)
            vector<int> cand;
            for (int i = 0; i < bound; ++i)
                if (d * (long long)sp[i] <= n) cand.push_back(sp[i]);
            int found = -1;
            for (size_t t = 0; t + 1 < cand.size(); ++t)
                if (queryA(cand[t]) == 1) { found = cand[t]; break; }
            if (found < 0 && !cand.empty()) found = cand.back();   // by elimination
            if (found > 0) { facs.push_back(found); d *= found; }
        }
        sort(facs.begin(), facs.end());
        for (int p : facs) {
            long long cur = p;
            while (d * (long long)p <= n) {
                if (queryA(cur * p) == 1) { cur *= p; d *= p; }
                else break;
            }
        }
        long long lim = n / d;
        for (int q : lp) {
            if ((long long)q > lim) break;
            if (queryA(q) == 1) answerX(d * (long long)q);
        }
        answerX(d);
    }

    // x = 1 or a prime > sq
    int m = (int)lp.size();
    if (m == 0) answerX(1);

    vector<int> ks;
    for (long long T = m + 1;; ++T) {
        ks.clear();
        long long j = 0, b = 0;
        bool ok = true;
        while (j < m) {
            ++b;
            long long k = (T + 1 - b - j) / 2;      // j + 2k + b - 1 <= T
            if (k <= 0) { ok = false; break; }
            if (k > (long long)m - j) k = (long long)m - j;
            ks.push_back((int)k);
            j += k;
        }
        if (ok && (long long)m + b <= T) break;     // cost when x == 1
    }

    int idx = 0;
    for (int k : ks) {
        for (int i = 0; i < k; ++i) queryB(lp[idx + i]);
        if (queryA(1) == 1) {                       // x is inside this block
            for (int i = 0; i + 1 < k; ++i)
                if (queryA(lp[idx + i]) == 1) answerX(lp[idx + i]);
            answerX(lp[idx + k - 1]);               // by elimination
        }
        idx += k;
    }
    answerX(1);
}
