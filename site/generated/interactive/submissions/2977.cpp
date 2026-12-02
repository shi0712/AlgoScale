#include <bits/stdc++.h>
using namespace std;

int read_int() {
    int x;
    cin >> x;
    if (x == -1) exit(0);
    return x;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if (!(cin >> n)) return 0;
    if (n == 1) {
        cout << "C 1" << endl;
        return 0;
    }
    if (n == 2) {
        cout << "B 2" << endl;
        int r = read_int();
        cout << "A 1" << endl;
        r = read_int();
        int x = (r == 2) ? 2 : 1;
        cout << "C " << x << endl;
        return 0;
    }
    if (n == 3) {
        cout << "B 2" << endl;
        int r = read_int();
        cout << "A 1" << endl;
        r = read_int();
        if (r == 3) {
            cout << "C 2" << endl;
        } else {
            cout << "B 3" << endl;
            r = read_int();
            cout << "A 1" << endl;
            r = read_int();
            int x = (r == 2) ? 3 : 1;
            cout << "C " << x << endl;
        }
        return 0;
    }

    vector<bool> is_prime(n + 1, true);
    is_prime[0] = is_prime[1] = false;
    vector<int> primes;
    for (int i = 2; i <= n; ++i) {
        if (is_prime[i]) {
            primes.push_back(i);
            if ((long long)i * i <= n) {
                for (int j = i * i; j <= n; j += i) {
                    is_prime[j] = false;
                }
            }
        }
    }

    int sqrt_n = (int)sqrt(n);
    vector<int> Q, P_large;
    for (int p : primes) {
        if (p <= sqrt_n) Q.push_back(p);
        else P_large.push_back(p);
    }
    int large_count = (int)P_large.size();

    // Phase 1: eliminate all composites and small primes
    for (int p : Q) {
        cout << "B " << p << endl;
        read_int();
    }

    // Check if an extra element (x) exists beyond {1} ∪ P_large
    cout << "A 1" << endl;
    int r1 = read_int();
    int base_size = 1 + large_count;
    bool extra_exists = (r1 > base_size);

    if (!extra_exists) {
        // x is either 1 or a large prime
        vector<int> candidates = P_large;
        while (candidates.size() > 1) {
            int mid = (int)candidates.size() / 2;
            vector<int> Q_sub(candidates.begin(), candidates.begin() + mid);
            for (int q : Q_sub) {
                cout << "B " << q << endl;
                read_int();
            }
            cout << "A 1" << endl;
            int r = read_int();
            int rem = r - 1 - (int)candidates.size() + (int)Q_sub.size();
            if (rem == 1) {
                candidates = Q_sub;
            } else {
                candidates = vector<int>(candidates.begin() + mid, candidates.end());
            }
        }
        int x = candidates[0];
        // Final check to distinguish x=1 from x=candidates[0]
        cout << "B " << x << endl;
        read_int();
        cout << "A 1" << endl;
        int r = read_int();
        if (r != 2) x = 1;
        cout << "C " << x << endl;
    } else {
        // x is a small prime or a composite
        vector<int> F;
        for (int p : Q) {
            cout << "A " << p << endl;
            int r = read_int();
            if (r == 1) F.push_back(p);
        }
        // Compute L = product of all small prime powers in x
        int L = 1;
        for (int p : F) {
            int cur = p;
            while (true) {
                if (cur > n / p) break;
                int next = cur * p;
                cout << "A " << next << endl;
                int r = read_int();
                if (r == 1) {
                    cur = next;
                } else {
                    break;
                }
            }
            L *= cur;
        }
        // x = L * q, where q is either 1 or a prime > sqrt(n)
        int x = L;
        for (int q : P_large) {
            if (q > n / L) break;
            cout << "B " << q << endl;
            int r = read_int();
            if (r == 2) {
                x = L * q;
                break;
            }
        }
        cout << "C " << x << endl;
    }

    return 0;
}
