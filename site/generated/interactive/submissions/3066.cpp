#include <bits/stdc++.h>
using namespace std;

typedef long long ll;

ll modpow(ll a, ll e, ll mod) {
    ll res = 1;
    while (e) {
        if (e & 1) res = res * a % mod;
        a = a * a % mod;
        e >>= 1;
    }
    return res;
}

ll modinv(ll a, ll mod) {
    return modpow(a, mod - 2, mod);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    vector<pair<int,int>> vertices(n);
    map<int, vector<int>> y_by_x;
    for (int i = 0; i < n; ++i) {
        int x, y;
        cin >> x >> y;
        vertices[i] = {x, y};
        y_by_x[x].push_back(y);
    }
    
    vector<int> X;
    for (auto& kv : y_by_x) X.push_back(kv.first);
    sort(X.begin(), X.end());
    int m = X.size();
    
    vector<ll> left_R(1001, -1), left_S(1001, -1);
    vector<ll> right_R(1001, -1), right_S(1001, -1);
    vector<ll> exact_R(1001, -1), exact_S(1001, -1);
    
    auto do_query = [&](int p, int q) -> pair<ll,ll> {
        cout << "? " << p << " " << q << endl;
        ll r, s;
        cin >> r >> s;
        return {r, s};
    };
    
    for (int x : X) {
        int cnt = y_by_x[x].size();
        if (cnt == 1) {
            auto [r, s] = do_query(x, 1);
            exact_R[x] = r; exact_S[x] = s;
        } else {
            if (x == X.front()) {
                auto [r, s] = do_query(x * 1000 + 1, 1000);
                right_R[x] = r; right_S[x] = s;
            } else if (x == X.back()) {
                auto [r, s] = do_query(x * 1000 - 1, 1000);
                left_R[x] = r; left_S[x] = s;
            } else {
                auto [r1, s1] = do_query(x * 1000 - 1, 1000);
                left_R[x] = r1; left_S[x] = s1;
                auto [r2, s2] = do_query(x * 1000 + 1, 1000);
                right_R[x] = r2; right_S[x] = s2;
            }
        }
    }
    
    const ll P = 1000000007;
    ll inv1000 = modinv(1000, P);
    ll S_mod = 0;
    
    for (int i = 0; i < m - 1; ++i) {
        int A = X[i], B = X[i+1];
        ll x1_num, r1, s1;
        if (exact_R[A] != -1) {
            x1_num = A * 1000;
            r1 = exact_R[A]; s1 = exact_S[A];
        } else {
            x1_num = A * 1000 + 1;
            r1 = right_R[A]; s1 = right_S[A];
        }
        ll x2_num, r2, s2;
        if (exact_R[B] != -1) {
            x2_num = B * 1000;
            r2 = exact_R[B]; s2 = exact_S[B];
        } else {
            x2_num = B * 1000 - 1;
            r2 = left_R[B]; s2 = left_S[B];
        }
        
        ll A_prime = A * 1000;
        ll B_prime = B * 1000;
        ll DenD = x2_num - x1_num;
        ll NumT = (B_prime - x1_num) * (B_prime - x1_num) - (A_prime - x1_num) * (A_prime - x1_num);
        ll d = B - A;
        
        ll inv_DenD = modinv(DenD % P, P);
        ll C2_mod = (NumT % P) * inv1000 % P * inv_DenD % P;
        ll C1_mod = ( (2 * d) % P - C2_mod + P ) % P;
        
        ll inv_s1 = modinv(s1 % P, P);
        ll inv_s2 = modinv(s2 % P, P);
        
        ll term1 = C1_mod * (r1 % P) % P * inv_s1 % P;
        ll term2 = C2_mod * (r2 % P) % P * inv_s2 % P;
        ll S_i_mod = (term1 + term2) % P;
        S_mod = (S_mod + S_i_mod) % P;
    }
    
    ll S = S_mod;
    ll u, v;
    if (S % 2 == 0) {
        u = S / 2;
        v = 1;
    } else {
        u = S;
        v = 2;
    }
    
    cout << "! " << u << " " << v << endl;
    
    return 0;
}
