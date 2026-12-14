#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;
using ll = long long;

static const int NTT_MOD = 998244353;
static const int NTT_ROOT = 3;

int mod_pow(int a, long long e, int mod) {
    long long r = 1, x = a;
    while (e > 0) {
        if (e & 1) r = r * x % mod;
        x = x * x % mod;
        e >>= 1;
    }
    return (int)r;
}

void ntt(vector<int>& a, bool invert) {
    int n = (int)a.size();
    if (n == 1) return;

    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        int wlen = mod_pow(NTT_ROOT, (NTT_MOD - 1) / len, NTT_MOD);
        if (invert) wlen = mod_pow(wlen, NTT_MOD - 2, NTT_MOD);

        for (int i = 0; i < n; i += len) {
            ll w = 1;
            int half = len >> 1;
            for (int j = 0; j < half; ++j) {
                int u = a[i + j];
                int v = (int)(a[i + j + half] * w % NTT_MOD);

                int x = u + v;
                if (x >= NTT_MOD) x -= NTT_MOD;
                int y = u - v;
                if (y < 0) y += NTT_MOD;

                a[i + j] = x;
                a[i + j + half] = y;
                w = w * wlen % NTT_MOD;
            }
        }
    }

    if (invert) {
        int inv_n = mod_pow(n, NTT_MOD - 2, NTT_MOD);
        for (int& x : a) x = (int)((ll)x * inv_n % NTT_MOD);
    }
}

vector<int> build_digit_product(const vector<int>& cdig,
                                int start, int count,
                                int p, const int Csmall[6][6]) {
    vector<int> arr(1, 1);
    for (int i = 0; i < count; ++i) {
        int ci = cdig[start + i];
        int oldSize = (int)arr.size();
        vector<int> nxt(oldSize * p, 0);

        for (int idx = 0; idx < oldSize; ++idx) {
            for (int d = 0; d < p; ++d) {
                nxt[idx + d * oldSize] =
                    (int)((ll)arr[idx] * Csmall[d][ci] % p);
            }
        }
        arr.swap(nxt);
    }
    return arr;
}

int solve_mod_p(ull n, ull c, int p, const int e10[11]) {
    // Base-p digits of c.
    vector<int> cdig;
    ull tmp = c;
    while (tmp > 0) {
        cdig.push_back((int)(tmp % p));
        tmp /= p;
    }
    int L = (int)cdig.size();

    ull P = 1;
    for (int i = 0; i < L; ++i) P *= (ull)p;

    // Choose P1 = p^m for the high part, P0 = p^(L-m) for the low part.
    int m = L / 2;
    if ((L % 2 == 0) && m > 0) --m;
    m = max(m, 0);

    int P1 = 1;
    for (int i = 0; i < m; ++i) P1 *= p;
    int h = L - m;
    int P0 = 1;
    for (int i = 0; i < h; ++i) P0 *= p;

    // Small binomial coefficients modulo p.
    int Csmall[6][6] = {};
    for (int i = 0; i < p; ++i) {
        Csmall[i][0] = Csmall[i][i] = 1;
        for (int j = 1; j < i; ++j) {
            Csmall[i][j] = (Csmall[i - 1][j - 1] + Csmall[i - 1][j]) % p;
        }
    }

    // gLow covers digits [0, h), gHigh covers digits [h, L).
    vector<int> gLow = build_digit_product(cdig, 0, h, p, Csmall);
    vector<int> gHigh = build_digit_product(cdig, h, L - h, p, Csmall);

    bool sumPeriodNonZero = true;
    for (int d : cdig) {
        if (d != p - 1) {
            sumPeriodNonZero = false;
            break;
        }
    }

    // NTT data, initialized lazily.
    int nttN = 0;
    vector<int> gHighFFT;
    bool fftReady = false;

    auto ensure_fft = [&]() {
        if (fftReady || P1 <= 1) return;
        nttN = 1;
        while (nttN < 2 * P1 - 1) nttN <<= 1;

        gHighFFT.assign(nttN, 0);
        for (int i = 0; i < P1; ++i) gHighFFT[i] = gHigh[i];
        ntt(gHighFFT, false);
        fftReady = true;
    };

    // Build F[s] = sum_{t=0..Kmax} gHigh[(s - M*t) mod P1].
    auto build_convolution = [&](int Kmax, int stepM1, vector<int>& kerPos) {
        ensure_fft();

        kerPos.assign(Kmax + 1, 0);
        vector<int> a(nttN, 0);

        int pos = 0;
        for (int t = 0; t <= Kmax; ++t) {
            kerPos[t] = pos;
            a[pos] = 1;
            pos += stepM1;
            if (pos >= P1) pos -= P1;
        }

        ntt(a, false);
        for (int i = 0; i < nttN; ++i) {
            a[i] = (int)((ll)a[i] * gHighFFT[i] % NTT_MOD);
        }
        ntt(a, true);

        vector<int> F(P1, 0);
        int maxIdx = 2 * P1 - 2;
        for (int i = 0; i < P1; ++i) {
            int val = a[i];
            int j = i + P1;
            if (j <= maxIdx) val += a[j];
            F[i] = val % p;
        }
        return F;
    };

    int answer = 0;

    // Iterate over base-11 digit positions.
    ull B = 1;  // 11^pos
    while (B <= n) {
        ull Q = n / B;
        if (Q == 0) break;

        // Step for q -> q+11, i.e. M = 11*B, modulo P.
        ull MmodP = ((B % P) * 11ULL) % P;
        int stepLow = (int)(MmodP % (ull)P0);
        int stepHigh = (int)(MmodP / (ull)P0);

        struct Info {
            int delta;
            ull count;
            ull rem;
            ull Y;
        };
        vector<Info> infos;

        for (int r = 0; r < 11; ++r) {
            int prev = (r + 10) % 11;
            int delta = (e10[r] % p - e10[prev] % p + p) % p;
            if (delta == 0) continue;

            ull qStart = (r == 0 ? 11ULL : (ull)r);
            if (qStart > Q) continue;

            ull cnt = (Q - qStart) / 11ULL + 1ULL;
            ull Y = n - qStart * B + c;

            ull full = cnt / P;
            ull rem = cnt % P;

            if (full > 0 && sumPeriodNonZero) {
                int add = (int)((full % (ull)p) * (ull)delta % (ull)p);
                answer += add;
                if (answer >= p) answer -= p;
            }

            if (rem > 0) infos.push_back({delta, cnt, rem, Y});
        }

        auto direct_sum = [&](ull Y, ull count) -> int {
            int ymod = (int)(Y % P);
            int low = ymod % P0;
            int high = ymod / P0;

            ll acc = 0;
            for (ull t = 0; t < count; ++t) {
                int v = (int)((ll)gLow[low] * gHigh[high] % p);
                acc += v;

                low -= stepLow;
                int borrow = 0;
                if (low < 0) {
                    low += P0;
                    borrow = 1;
                }
                high -= stepHigh + borrow;
                if (high < 0) high += P1;
            }
            return (int)(acc % p);
        };

        if (!infos.empty()) {
            ull totalRem = 0;
            for (const auto& it : infos) totalRem += it.rem;

            static const ull DIRECT_LIMIT = 500000ULL;

            if (totalRem <= DIRECT_LIMIT) {
                for (const auto& it : infos) {
                    int part = direct_sum(it.Y, it.rem);
                    int add = (int)((ll)it.delta * part % p);
                    answer += add;
                    if (answer >= p) answer -= p;
                }
            } else {
                // Small remainders are summed directly; large ones share one convolution.
                vector<int> largeIdx;
                ull largeSum = 0;
                for (int i = 0; i < (int)infos.size(); ++i) {
                    if (infos[i].rem > (ull)P0) {
                        largeIdx.push_back(i);
                        largeSum += infos[i].rem;
                    } else {
                        int part = direct_sum(infos[i].Y, infos[i].rem);
                        int add = (int)((ll)infos[i].delta * part % p);
                        answer += add;
                        if (answer >= p) answer -= p;
                    }
                }

                if (!largeIdx.empty()) {
                    if (largeSum <= DIRECT_LIMIT) {
                        for (int idx : largeIdx) {
                            const auto& it = infos[idx];
                            int part = direct_sum(it.Y, it.rem);
                            int add = (int)((ll)it.delta * part % p);
                            answer += add;
                            if (answer >= p) answer -= p;
                        }
                    } else {
                        ull maxRem = 0;
                        for (int idx : largeIdx) {
                            maxRem = max(maxRem, infos[idx].rem);
                        }

                        int Kmax = (int)((maxRem - 1) / (ull)P0);
                        int stepM1 = (int)(MmodP % (ull)P1);

                        vector<int> kerPos;
                        vector<int> F = build_convolution(Kmax, stepM1, kerPos);

                        for (int idx : largeIdx) {
                            const auto& it = infos[idx];
                            int Kr = (int)((it.rem - 1) / (ull)P0);
                            int Rr = (int)((it.rem - 1) % (ull)P0);

                            int ymod = (int)(it.Y % P);
                            int low = ymod % P0;
                            int high = ymod / P0;

                            ll acc = 0;

                            for (int t0 = 0; t0 < P0; ++t0) {
                                int s = high;

                                int desiredUpper = Kr - (t0 > Rr ? 1 : 0);
                                int corr = 0;
                                for (int tt = desiredUpper + 1; tt <= Kmax; ++tt) {
                                    int pos = s - kerPos[tt];
                                    if (pos < 0) pos += P1;
                                    corr += gHigh[pos];
                                }
                                corr %= p;

                                int fv = F[s] - corr;
                                if (fv < 0) fv += p;

                                acc += (ll)gLow[low] * fv % p;

                                low -= stepLow;
                                int borrow = 0;
                                if (low < 0) {
                                    low += P0;
                                    borrow = 1;
                                }
                                high -= stepHigh + borrow;
                                if (high < 0) high += P1;
                            }

                            int part = (int)(acc % p);
                            int add = (int)((ll)it.delta * part % p);
                            answer += add;
                            if (answer >= p) answer -= p;
                        }
                    }
                }
            }
        }

        B *= 11ULL;
    }

    answer %= p;
    if (answer < 0) answer += p;
    return answer;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Central trinomial coefficients T_d mod 11 for d=0..10.
    const int Tmod11[11] = {
        1, 1, 3, 7, 8, 7, 9, 8, 7, 4, 10
    };

    // Discrete logarithms base 2 modulo 11.
    int log2mod11[11] = {};
    int cur = 1;
    for (int i = 0; i < 10; ++i) {
        log2mod11[cur] = i;
        cur = cur * 2 % 11;
    }

    // e[d] = log_2(T_d mod 11) modulo 10.
    int e10[11];
    for (int d = 0; d <= 10; ++d) {
        e10[d] = log2mod11[Tmod11[d]];
    }

    int T;
    cin >> T;
    while (T--) {
        ull n, c;
        cin >> n >> c;

        int s2 = solve_mod_p(n, c, 2, e10);
        int s5 = solve_mod_p(n, c, 5, e10);

        // CRT modulo 10.
        int t = (s2 - (s5 & 1) + 2) & 1;
        int exponent = s5 + 5 * t;  // 0..9

        int ans = mod_pow(2, exponent, 11);
        cout << ans << '\n';
    }

    return 0;
}
