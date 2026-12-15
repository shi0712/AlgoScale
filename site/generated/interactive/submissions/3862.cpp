#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static const ll INF = (1LL << 60);

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "C 1\n" << flush;
        return 0;
    }

    // Sieve primes up to n.
    vector<bool> isPrime(n + 1, true);
    if (n >= 0) isPrime[0] = false;
    if (n >= 1) isPrime[1] = false;
    for (int i = 2; 1LL * i * i <= n; ++i) {
        if (isPrime[i]) {
            for (int j = i * i; j <= n; j += i) isPrime[j] = false;
        }
    }
    vector<int> primes;
    for (int i = 2; i <= n; ++i) if (isPrime[i]) primes.push_back(i);
    int P = (int)primes.size();

    vector<pair<int,int>> batches; // half-open indices into primes

    if (n <= 5) {
        batches.push_back({0, P});
    } else {
        int r = (int)sqrt((long double)n);
        while (1LL * (r + 1) * (r + 1) <= n) ++r;
        while (1LL * r * r > n) --r;
        int K = upper_bound(primes.begin(), primes.end(), r) - primes.begin();
        if (K < 1) K = 1;
        if (K >= P) {
            batches.push_back({0, P});
        } else {
            int R = P - K;

            auto maxCapacity = [&](int M, int m) -> ll {
                ll U = 0;
                for (int g = m; g >= 1; --g) {
                    ll mx = (ll)M - g + U;
                    if (mx < 1) return -1;
                    U += mx;
                    if (U > (ll)R) U = (ll)R; // cap, only need >= R
                }
                return U;
            };

            int bestM = -1;
            for (int M = 1; M <= 200 && bestM == -1; ++M) {
                int lim = min(R, M - 1);
                for (int m = 1; m <= lim; ++m) {
                    if (maxCapacity(M, m) >= R) {
                        bestM = M;
                        break;
                    }
                }
            }
            if (bestM == -1) {
                // Should not happen for the constraints; fallback: one tail batch.
                batches.push_back({0, K});
                batches.push_back({K, P});
            } else {
                ll bestObj = INF;
                vector<int> bestSizes;

                int limM = min(R, bestM - 1);
                for (int m = 1; m <= limM; ++m) {
                    if (maxCapacity(bestM, m) < R) continue;

                    vector<vector<int>> parent(m + 1, vector<int>(R + 1, -1));
                    vector<ll> prev(R + 1, INF), cur(R + 1, INF);
                    prev[0] = 0;
                    bool ok = true;

                    for (int g = 1; g <= m; ++g) {
                        fill(cur.begin(), cur.end(), INF);
                        int Emin = g;
                        int Emax = R - (m - g);
                        for (int E = Emin; E <= Emax; ++E) {
                            int prevLo = max(g - 1, 2 * E + g - (R + bestM));
                            int prevHi = E - 1;
                            ll bestVal = INF;
                            int bestPr = -1;
                            for (int pr = prevLo; pr <= prevHi; ++pr) {
                                if (prev[pr] >= INF) continue;
                                int s = E - pr;
                                // Sum of operation counts for all tail primes in this batch.
                                ll c = 1LL * s * (K + E + g) + 1LL * s * (s + 3) / 2 - 1;
                                ll cand = prev[pr] + c;
                                if (cand < bestVal) {
                                    bestVal = cand;
                                    bestPr = pr;
                                }
                            }
                            cur[E] = bestVal;
                            parent[g][E] = bestPr;
                        }
                        prev.swap(cur);
                    }

                    if (prev[R] >= INF || parent[m][R] == -1) continue;
                    ll obj = prev[R] + (ll)(P + 1 + m); // include x = 1 cost
                    if (obj < bestObj) {
                        bestObj = obj;
                        vector<int> sizes(m);
                        int E = R;
                        for (int g = m; g >= 1; --g) {
                            int pr = parent[g][E];
                            if (pr < 0) { ok = false; break; }
                            sizes[g - 1] = E - pr;
                            E = pr;
                        }
                        if (ok && E == 0) bestSizes = sizes;
                    }
                }

                if (bestSizes.empty()) {
                    batches.push_back({0, K});
                    batches.push_back({K, P});
                } else {
                    batches.push_back({0, K});
                    int cur = K;
                    for (int s : bestSizes) {
                        batches.push_back({cur, cur + s});
                        cur += s;
                    }
                }
            }
        }
    }

    // Current deterministic base set T = [1..n] minus all multiples of queried B values.
    vector<unsigned char> alive(n + 1, 1);
    alive[0] = 0;
    int aliveCount = n;

    auto askB = [&](int q) -> int {
        int base = 0;
        for (int v = q; v <= n; v += q) {
            if (alive[v]) {
                alive[v] = 0;
                --aliveCount;
                ++base;
            }
        }
        cout << "B " << q << '\n' << flush;
        int ans;
        if (!(cin >> ans)) exit(0);
        return ans - base;
    };

    auto askA = [&](int a) -> int {
        cout << "A " << a << '\n' << flush;
        int ans;
        if (!(cin >> ans)) exit(0);
        return ans;
    };

    // d currently contains the first power of q and equals base * q.
    // Determine the full exponent of q, update d, and return true iff no
    // further prime factor (>= q) can possibly remain.
    auto addPrimePowers = [&](ll base, int q, ll &d) -> bool {
        vector<ll> pw;
        pw.push_back(1);
        while (base * pw.back() <= n / q) pw.push_back(pw.back() * q);
        int emax = (int)pw.size() - 1; // max e with base*q^e <= n

        if (emax == 1) {
            d = base * pw[1];
            return true;
        }

        int e = 1;
        ll cur = base * pw[1];
        bool failed = false;
        while (e < emax && e < 4) {
            int ne = e + 1;
            int rr = askA((int)(base * pw[ne]));
            if (rr == 1) {
                e = ne;
                cur = base * pw[e];
            } else {
                failed = true;
                break;
            }
        }

        if (e == emax) {
            d = cur;
            return true;
        }
        if (failed) {
            d = cur;
            return false;
        }

        // e == 4 and emax > 4: binary search the exact exponent.
        int lo = e, hi = emax;
        while (lo < hi) {
            int mid = (lo + hi + 1) / 2;
            int rr = askA((int)(base * pw[mid]));
            if (rr == 1) lo = mid;
            else hi = mid - 1;
        }
        d = base * pw[lo];
        return (lo == emax);
    };

    for (auto [start, end] : batches) {
        vector<int> delta(end - start, 0);
        bool early = false;
        int qIndex = -1;

        for (int i = start; i < end; ++i) {
            int dlt = askB(primes[i]);
            delta[i - start] = dlt;
            if (dlt > 0) {
                early = true;
                qIndex = i;
                break;
            }
        }

        if (early) {
            // q = primes[qIndex] divides x, and x was already captured by
            // exactly one prime in [start, qIndex). Find that prime p.
            int pIndex = -1;
            for (int i = start; i < qIndex; ++i) {
                if (i == qIndex - 1) {
                    pIndex = i;
                    break;
                }
                int r = askA(primes[i]);
                if (r == 1) {
                    pIndex = i;
                    break;
                }
            }

            int p = primes[pIndex];
            int q = primes[qIndex];
            ll d = 1LL * p * q;
            bool stop = addPrimePowers(d / p, p, d);
            if (!stop) stop = addPrimePowers(d / q, q, d);

            for (int i = qIndex + 1; i < (int)primes.size() && !stop; ++i) {
                int r = primes[i];
                if (1LL * d * r > n) {
                    stop = true;
                    break;
                }
                int a = (int)(d * r);
                int rr = askA(a);
                if (rr == 1) {
                    ll base = d;
                    d *= r;
                    stop = addPrimePowers(base, r, d);
                }
            }

            cout << "C " << d << '\n' << flush;
            return 0;
        }

        int resp = askA(1);
        if (resp == aliveCount) {
            // Not captured by this batch.
            continue;
        }
        // Captured: resp should be aliveCount + 1.
        int j = -1;
        for (int i = start; i < end; ++i) {
            if (i == end - 1) {
                // All previous primes in this batch were negative; the last one divides x.
                j = i;
                break;
            }
            int a = askA(primes[i]);
            if (a == 1) {
                j = i;
                break;
            }
        }

        int p = primes[j];
        ll d = p;
        bool stop = false;

        for (int i = j; i < (int)primes.size() && !stop; ) {
            int q = primes[i];

            if (i == j) {
                // d already contains p once; determine its remaining exponent.
                stop = addPrimePowers(d / q, q, d);
            } else if (i < end) {
                // In the same positive batch: first-power divisibility is known from B responses.
                // Here all such delta values are 0, since a positive delta would have triggered early exit.
                int div = delta[i - start];
                if (div) {
                    ll base = d;
                    d *= q;
                    stop = addPrimePowers(base, q, d);
                } else {
                    if (1LL * d * q > n) stop = true;
                }
            } else {
                // Unknown prime: test whether it divides the remaining cofactor.
                if (1LL * d * q > n) {
                    stop = true;
                    break;
                }
                int a = (int)(d * q);
                int rr = askA(a);
                if (rr == 1) {
                    ll base = d;
                    d *= q;
                    stop = addPrimePowers(base, q, d);
                }
            }

            if (!stop) ++i;
        }

        cout << "C " << d << '\n' << flush;
        return 0;
    }

    // If every batch was negative, x is not divisible by any prime <= n, hence x = 1.
    cout << "C 1\n" << flush;
    return 0;
}
