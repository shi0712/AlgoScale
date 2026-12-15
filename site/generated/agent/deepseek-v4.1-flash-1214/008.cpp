#include <bits/stdc++.h>
using namespace std;

static vector<int> freqArr;
static vector<int> sqrtTbl;
static vector<int> gArr;
static vector<unsigned char> bArr;
static vector<int> cntStep;
static vector<int> sumSec;
static vector<int> cntY;
static int maxH = 0;
static int yMax = 0;
static int Pbud = 0;

// Builds g[y] = min_b (floor(y/2^b) + mu*b)
// and b[y] = an optimal number of halvings, breaking ties toward maxB if maxTie.
static inline void buildGB(int mu, bool maxTie) {
    gArr[0] = 0;
    bArr[0] = 0;
    int* g = gArr.data();
    unsigned char* b = bArr.data();
    for (int y = 1; y <= maxH; ++y) {
        int half = y >> 1;
        int c1 = mu + g[half];
        if (y > c1) {
            g[y] = c1;
            b[y] = (unsigned char)(1 + b[half]);
        } else if (y < c1) {
            g[y] = y;
            b[y] = 0;
        } else {
            g[y] = y;
            b[y] = maxTie ? (unsigned char)(1 + b[half]) : 0;
        }
    }
}

// Returns {minimum penalized cost, number of halvings} for fixed mu and secondary sign.
// s = +1: among minimum penalized-cost solutions minimize total halvings.
// s = -1: among minimum penalized-cost solutions maximize total halvings.
static inline pair<long long, long long> evalMu(int mu, int s) {
    bool maxTie = (s < 0);
    buildGB(mu, maxTie);

    memset(cntStep.data(), 0, sizeof(int) * (maxH + 1));
    memset(sumSec.data(), 0, sizeof(int) * (maxH + 1));

    long long baseC = 0;
    long long baseSec = 0;

    const int* g = gArr.data();
    const unsigned char* b = bArr.data();
    const int* sq = sqrtTbl.data();

    for (int h = 0; h <= maxH; ++h) {
        int cnt = freqArr[h];
        if (!cnt) continue;
        int bh = (int)b[h];
        baseC += (long long)cnt * g[h];
        baseSec += (long long)cnt * (long long)(s * bh);
        if (h > 1) {
            int y1 = sq[h];
            int dc = g[h] - g[y1];
            int dsec = s * (bh - (int)b[y1]);
            cntStep[dc] += cnt;
            sumSec[dc] += cnt * dsec;
        }
    }

    // Steps after the first sqrt only depend on the current value y in [2, yMax].
    for (int y = 2; y <= yMax; ++y) {
        int cnt = cntY[y];
        if (!cnt) continue;
        int cur = y;
        while (cur > 1) {
            int nxt = sq[cur];
            int dc = g[cur] - g[nxt];
            int dsec = s * ((int)b[cur] - (int)b[nxt]);
            cntStep[dc] += cnt;
            sumSec[dc] += cnt * dsec;
            cur = nxt;
        }
    }

    long long used = 0;
    long long redC = 0;
    long long redSec = 0;
    int threshold = -1;
    long long partial = 0;

    for (int dc = maxH; dc >= 1; --dc) {
        if (used >= Pbud) break;
        int c = cntStep[dc];
        if (!c) continue;
        if (used + c <= Pbud) {
            used += c;
            redC += (long long)c * dc;
            redSec += sumSec[dc];
        } else {
            threshold = dc;
            partial = Pbud - used;
            redC += partial * dc;
            used = Pbud;
            break;
        }
    }

    if (threshold == -1 && used < Pbud) {
        threshold = 0;
        partial = Pbud - used;
    }

    if (threshold != -1 && partial > 0) {
        // Collect secondary values of steps whose primary reduction equals threshold.
        static long long hist[64];
        memset(hist, 0, sizeof(hist));
        const int OFF = 32;

        for (int h = 2; h <= maxH; ++h) {
            int cnt = freqArr[h];
            if (!cnt) continue;
            int y1 = sq[h];
            if (g[h] - g[y1] == threshold) {
                int dsec = s * ((int)b[h] - (int)b[y1]);
                hist[dsec + OFF] += cnt;
            }
        }
        for (int y = 2; y <= yMax; ++y) {
            int cnt = cntY[y];
            if (!cnt) continue;
            int cur = y;
            while (cur > 1) {
                int nxt = sq[cur];
                if (g[cur] - g[nxt] == threshold) {
                    int dsec = s * ((int)b[cur] - (int)b[nxt]);
                    hist[dsec + OFF] += cnt;
                }
                cur = nxt;
            }
        }

        long long rem = partial;
        int minD = (threshold == 0 ? 1 : -21);
        for (int d = 21; d >= minD && rem > 0; --d) {
            long long take = hist[d + OFF];
            if (take > rem) take = rem;
            if (take > 0) {
                redSec += take * d;
                rem -= take;
            }
        }
    }

    long long totalC = baseC - redC;
    long long totalSec = baseSec - redSec;
    long long B = (long long)s * totalSec;
    return {totalC, B};
}

int main() {
    // Fast input
    static char buf[1 << 25];
    size_t len = fread(buf, 1, sizeof(buf), stdin);
    (void)len;
    char* p = buf;
    auto readInt = [&]() -> int {
        while (*p && (*p < '0' || *p > '9')) ++p;
        int x = 0;
        while (*p >= '0' && *p <= '9') {
            x = x * 10 + (*p - '0');
            ++p;
        }
        return x;
    };

    int n = readInt();
    int P = readInt();
    int Q = readInt();
    Pbud = P;

    // First pass: read heights into temporary vector? We need maxH to allocate.
    // Read into vector<int> of size n.
    vector<int> hs(n);
    int mh = 0;
    for (int i = 0; i < n; ++i) {
        int h = readInt();
        hs[i] = h;
        if (h > mh) mh = h;
    }
    maxH = mh;

    freqArr.assign(maxH + 1, 0);
    for (int h : hs) ++freqArr[h];
    vector<int>().swap(hs);

    sqrtTbl.assign(maxH + 1, 0);
    {
        int r = 0;
        for (int x = 0; x <= maxH; ++x) {
            while (1LL * (r + 1) * (r + 1) <= x) ++r;
            sqrtTbl[x] = r;
        }
    }
    yMax = sqrtTbl[maxH];

    cntY.assign(yMax + 2, 0);
    for (int h = 2; h <= maxH; ++h) {
        int cnt = freqArr[h];
        if (cnt) cntY[sqrtTbl[h]] += cnt;
    }

    gArr.assign(maxH + 1, 0);
    bArr.assign(maxH + 1, 0);
    cntStep.assign(maxH + 1, 0);
    sumSec.assign(maxH + 1, 0);

    // Check if zero total is achievable with Q halvings.
    auto zeroEval = evalMu(0, +1);
    long long minB0 = zeroEval.second;
    if (minB0 <= Q) {
        printf("0\n");
        return 0;
    }

    int lo = 0;
    int hi = maxH + 2;

    // Find largest mu with maxB(mu) >= Q.
    while (lo < hi) {
        int mid = lo + (hi - lo + 1) / 2;
        auto r = evalMu(mid, -1);
        if (r.second >= Q) lo = mid;
        else hi = mid - 1;
    }
    int mu = lo;

    auto rmin = evalMu(mu, +1);
    auto rmax = evalMu(mu, -1);

    long long F = rmin.first;
    long long Bmin = rmin.second;
    long long Bmax = rmax.second;

    // Sanity fallback (shouldn't be needed if duality holds).
    if (!(Bmin <= Q && Q <= Bmax)) {
        // Try adjacent prices just in case.
        bool solved = false;
        for (int delta = -2; delta <= 2 && !solved; ++delta) {
            int m2 = mu + delta;
            if (m2 < 0 || m2 > maxH + 2) continue;
            auto a = evalMu(m2, +1);
            auto bb = evalMu(m2, -1);
            if (a.second <= Q && Q <= bb.second) {
                F = a.first;
                Bmin = a.second;
                Bmax = bb.second;
                mu = m2;
                solved = true;
            }
        }
        (void)solved;
    }

    long long ans = F - (long long)mu * (long long)Q;
    printf("%lld\n", ans);
    return 0;
}
