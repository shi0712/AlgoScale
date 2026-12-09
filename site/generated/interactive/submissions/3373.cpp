#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) {
        return 0;
    }

    if (n == 1) {
        cout << "C 1\n";
        cout.flush();
        return 0;
    }

    vector<bool> is_prime(n + 1, true);
    is_prime[0] = false;
    is_prime[1] = false;
    for (int i = 2; 1LL * i * i <= n; ++i) {
        if (is_prime[i]) {
            for (int j = i * i; j <= n; j += i) {
                is_prime[j] = false;
            }
        }
    }

    int sq = static_cast<int>(sqrt(static_cast<long double>(n)));
    while (1LL * (sq + 1) * (sq + 1) <= n) {
        ++sq;
    }
    while (1LL * sq * sq > n) {
        --sq;
    }

    vector<int> small_primes;
    vector<int> large_primes;
    for (int p = 2; p <= n; ++p) {
        if (is_prime[p]) {
            if (p <= sq) {
                small_primes.push_back(p);
            } else {
                large_primes.push_back(p);
            }
        }
    }

    vector<bool> in_U(n + 1, true);
    int U_size = n;
    bool known_x_not_in_U = false;
    long long x_known = 1;

    auto ask_A = [&](int a) -> int {
        cout << "A " << a << '\n';
        cout.flush();
        int res;
        if (!(cin >> res) || res < 0) {
            exit(0);
        }
        return res;
    };

    auto ask_B = [&](int a) -> int {
        cout << "B " << a << '\n';
        cout.flush();
        int res;
        if (!(cin >> res) || res < 0) {
            exit(0);
        }
        int cu = 0;
        for (int m = a; m <= n; m += a) {
            if (in_U[m]) {
                ++cu;
                in_U[m] = false;
                --U_size;
            }
        }
        return res - cu;
    };

    auto apply_prime = [&](int p) {
        long long cur_pow = p;
        int max_k = 1;
        while (x_known * cur_pow <= n / p) {
            cur_pow *= p;
            ++max_k;
        }
        int best_k = 1;
        if (max_k >= 2) {
            if (ask_A(p * p) == 1) {
                best_k = 2;
                vector<int> p_pows(max_k + 1, 1);
                for (int k = 1; k <= max_k; ++k) {
                    p_pows[k] = p_pows[k - 1] * p;
                }
                int lo = 3, hi = max_k;
                while (lo <= hi) {
                    int mid = lo + (hi - lo) / 2;
                    if (ask_A(p_pows[mid]) == 1) {
                        best_k = mid;
                        lo = mid + 1;
                    } else {
                        hi = mid - 1;
                    }
                }
            }
        }
        for (int k = 0; k < best_k; ++k) {
            x_known *= p;
        }
    };

    if (!large_primes.empty()) {
        int K = static_cast<int>(large_primes.size());
        int B = max(1, static_cast<int>(round(sqrt(static_cast<long double>(K)))));
        for (int idx = 0; idx < K; idx += B) {
            int end_idx = min(K, idx + B);
            for (int i = idx; i < end_idx; ++i) {
                ask_B(large_primes[i]);
            }
            if (ask_A(1) == U_size + 1) {
                known_x_not_in_U = true;
                for (int i = idx; i < end_idx; ++i) {
                    if (i == end_idx - 1 || ask_A(large_primes[i]) == 1) {
                        x_known = large_primes[i];
                        break;
                    }
                }
                break;
            }
        }
    }

    if (!small_primes.empty() && x_known * small_primes[0] <= n) {
        int S = static_cast<int>(small_primes.size());
        int B_s = max(1, static_cast<int>(round(sqrt(static_cast<long double>(S)))));
        for (int idx = 0; idx < S; idx += B_s) {
            if (x_known * small_primes[idx] > n) {
                break;
            }
            if (!known_x_not_in_U) {
                int end_idx = idx;
                int limit = min(S, idx + B_s);
                while (end_idx < limit && x_known * small_primes[end_idx] <= n) {
                    ++end_idx;
                }
                for (int i = idx; i < end_idx; ++i) {
                    ask_B(small_primes[i]);
                }
                if (ask_A(1) == U_size + 1) {
                    known_x_not_in_U = true;
                    bool found_in_block = false;
                    for (int i = idx; i < end_idx; ++i) {
                        if (x_known * small_primes[i] > n) {
                            break;
                        }
                        if ((i == end_idx - 1 && !found_in_block) || ask_A(small_primes[i]) == 1) {
                            found_in_block = true;
                            apply_prime(small_primes[i]);
                        }
                    }
                }
            } else {
                int limit = min(S, idx + B_s);
                for (int i = idx; i < limit; ++i) {
                    if (x_known * small_primes[i] > n) {
                        break;
                    }
                    if (ask_B(small_primes[i]) == 1) {
                        apply_prime(small_primes[i]);
                    }
                }
            }
        }
    }

    cout << "C " << x_known << '\n';
    cout.flush();

    return 0;
}
