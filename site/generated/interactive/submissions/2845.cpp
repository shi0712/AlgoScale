#include <bits/stdc++.h>
using namespace std;

int n;

int query(char op, int a) {
    cout << op << " " << a << endl;
    int res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    cin >> n;
    if (n == 1) {
        cout << "C 1" << endl;
        return 0;
    }
    
    // Sieve all primes up to n
    vector<int> primes;
    vector<bool> is_prime(n + 1, true);
    is_prime[0] = is_prime[1] = false;
    for (int i = 2; i <= n; i++) {
        if (is_prime[i]) {
            primes.push_back(i);
            if ((long long)i * i <= n) {
                for (int j = i * i; j <= n; j += i) {
                    is_prime[j] = false;
                }
            }
        }
    }
    
    int sqrt_n = sqrt(n);
    vector<int> small_primes, large_primes;
    for (int p : primes) {
        if (p <= sqrt_n) small_primes.push_back(p);
        else large_primes.push_back(p);
    }
    
    long long ans = 1;
    vector<int> factors;
    
    // Phase 1: find small prime factors (p <= sqrt(n))
    for (int p : small_primes) {
        query('B', p);                 // delete multiples of p (except x)
        int cnt = query('A', p);       // check if x is a multiple of p
        if (cnt == 1) factors.push_back(p);
    }
    
    // Phase 2: determine the exact exponent for each small prime factor
    for (int p : factors) {
        long long power = p;
        while (power * p <= n) {
            int cnt = query('A', power * p);
            if (cnt == 1) power *= p;
            else break;
        }
        ans *= power;
    }
    
    if (ans == 1) {
        // x is 1 or a prime > sqrt(n)
        if (large_primes.empty()) {
            ans = 1;
        } else {
            int block_size = max(1, (int)sqrt(large_primes.size()));
            int s0 = query('A', 1);       // initial size of the set
            bool found = false;
            for (size_t i = 0; i < large_primes.size(); i += block_size) {
                size_t end = min(i + block_size, large_primes.size());
                // Delete all primes in this block
                for (size_t j = i; j < end; j++) {
                    query('B', large_primes[j]);
                }
                int s1 = query('A', 1);   // size after deletions
                int expected = end - i;   // how many should disappear if x is not in the block
                int actual = s0 - s1;
                if (actual == expected) {
                    // x is not in this block
                    s0 = s1;
                } else {
                    // x is in this block – find it by individual queries
                    for (size_t j = i; j < end; j++) {
                        int cnt = query('A', large_primes[j]);
                        if (cnt == 1) {
                            ans = large_primes[j];
                            found = true;
                            break;
                        }
                    }
                    break;
                }
            }
            if (!found) ans = 1;   // x was not found among large primes, so it must be 1
        }
    } else {
        // x = ans * y, where y is 1 or a prime > sqrt(n) with ans * y <= n
        bool found = false;
        for (int p : large_primes) {
            if ((long long)ans * p > n) break;
            int cnt = query('A', ans * p);
            if (cnt == 1) {
                ans *= p;
                found = true;
                break;
            }
        }
        // if no large prime factor found, y = 1 and ans remains unchanged
    }
    
    query('C', ans);
    return 0;
}
