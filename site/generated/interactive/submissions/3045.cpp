#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if (!(cin >> n)) return 0;

    vector<int> primes;
    vector<char> is_prime(n + 1, true);
    is_prime[0] = is_prime[1] = false;
    for (int i = 2; i <= n; ++i) {
        if (is_prime[i]) {
            primes.push_back(i);
            if ((long long)i * i <= n) {
                for (int j = i * i; j <= n; j += i) is_prime[j] = false;
            }
        }
    }
    int N = (int)primes.size();
    if (N == 0) {
        cout << "C 1" << endl;
        return 0;
    }

    // DP for optimal batch sizes to find the first prime factor (or x = 1).
    // T[m] = worst-case operations to resolve m remaining primes.
    vector<int> T(N + 1, 0), choice(N + 1, 0);
    T[0] = 0;
    for (int m = 1; m <= N; ++m) {
        T[m] = INT_MAX;
        for (int k = 1; k <= m; ++k) {
            int cost = max(2 * k, k + 1 + T[m - k]);
            if (cost < T[m]) {
                T[m] = cost;
                choice[m] = k;
            }
        }
    }

    vector<char> alive(n + 1, true);
    alive[0] = false;
    int alive_count = n;

    vector<int> B_resp(n + 1, -1), B_base(n + 1, -1);
    vector<int> div(n + 1, -1); // -1 unknown, 0 no, 1 yes

    int idx = 0;
    int s = 0; // 1 iff x is not in U (already caught by some B)
    long long current_product = 1;

    // Phase 1: find the smallest prime factor of x (or determine x = 1).
    while (idx < N) {
        int m = N - idx;
        int k = choice[m];
        int batch_start = idx;
        int batch_end = idx + k - 1;

        for (int i = idx; i <= batch_end; ++i) {
            int a = primes[i];
            int base = 0;
            for (int mult = a; mult <= n; mult += a) {
                if (alive[mult]) ++base;
            }
            B_base[a] = base;
            for (int mult = a; mult <= n; mult += a) {
                if (alive[mult]) {
                    alive[mult] = false;
                    --alive_count;
                }
            }
            cout << "B " << a << endl;
            int c;
            cin >> c;
            B_resp[a] = c;
        }

        cout << "A 1" << endl;
        int c1;
        cin >> c1;
        int s_new = c1 - alive_count;

        if (s_new == 0) {
            for (int i = batch_start; i <= batch_end; ++i) {
                div[primes[i]] = 0;
            }
            idx = batch_end + 1;
        } else {
            int p = -1, p_idx = -1;
            if (k == 1) {
                p = primes[batch_start];
                p_idx = batch_start;
                div[p] = 1;
            } else {
                for (int i = batch_start; i <= batch_end; ++i) {
                    int a = primes[i];
                    cout << "A " << a << endl;
                    int ca;
                    cin >> ca;
                    if (ca == 1) {
                        p = a;
                        p_idx = i;
                        break;
                    } else {
                        div[a] = 0;
                    }
                }
                div[p] = 1;
                for (int i = p_idx + 1; i <= batch_end; ++i) {
                    int a = primes[i];
                    int is_div = B_resp[a] - B_base[a];
                    div[a] = is_div;
                }
            }
            s = 1;
            idx = batch_end + 1;
            break;
        }
    }

    if (s == 0) {
        cout << "C 1" << endl;
        return 0;
    }

    // Phase 2: determine exponents of already known prime factors.
    for (int i = 0; i < idx; ++i) {
        int a = primes[i];
        if (div[a] == 1) {
            int e = 1;
            while (true) {
                long long power = 1;
                bool overflow = false;
                for (int j = 0; j <= e; ++j) {
                    power *= a;
                    if (power > n) { overflow = true; break; }
                }
                if (overflow) break;
                cout << "A " << power << endl;
                int cp;
                cin >> cp;
                if (cp == 1) {
                    ++e;
                } else {
                    break;
                }
            }
            for (int j = 0; j < e; ++j) current_product *= a;
        }
    }

    // Phase 3: test remaining primes until x is fully identified.
    for (; idx < N; ++idx) {
        int a = primes[idx];
        if (a > n / current_product) break;

        int base = 0;
        for (int mult = a; mult <= n; mult += a) {
            if (alive[mult]) ++base;
        }
        for (int mult = a; mult <= n; mult += a) {
            if (alive[mult]) {
                alive[mult] = false;
                --alive_count;
            }
        }
        cout << "B " << a << endl;
        int c;
        cin >> c;
        int is_div = c - base;
        div[a] = is_div;

        if (is_div == 1) {
            int e = 1;
            while (true) {
                long long power = 1;
                bool overflow = false;
                for (int j = 0; j <= e; ++j) {
                    power *= a;
                    if (power > n) { overflow = true; break; }
                }
                if (overflow) break;
                cout << "A " << power << endl;
                int cp;
                cin >> cp;
                if (cp == 1) {
                    ++e;
                } else {
                    break;
                }
            }
            for (int j = 0; j < e; ++j) current_product *= a;
        }
    }

    cout << "C " << current_product << endl;
    return 0;
}
