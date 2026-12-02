#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(0);
    int n;
    if (!(cin >> n)) return 0;
    
    // First cycle of position 1
    vector<bool> S1(n, false);
    for (int k = 1; k <= n; ++k) {
        cout << "? 1" << endl;
        int r;
        cin >> r;
        if (r == -1) return 0;
        if (r == 0) {
            int mod = k % n;
            if (mod != 0) S1[mod] = true;
        }
    }
    
    bool nonempty = false;
    for (int mod = 1; mod < n; ++mod) {
        if (S1[mod]) {
            nonempty = true;
            break;
        }
    }
    
    if (nonempty) {
        // A is nonempty
        vector<vector<bool>> S(n + 1, vector<bool>(n, false));
        S[1] = S1;
        for (int i = 2; i <= n; ++i) {
            for (int k = 1; k <= n; ++k) {
                cout << "? " << i << endl;
                int r;
                cin >> r;
                if (r == -1) return 0;
                if (r == 0) {
                    int mod = k % n;
                    if (mod != 0) S[i][mod] = true;
                }
            }
        }
        vector<int> x(n + 1, 0);
        x[1] = 0;
        for (int i = 2; i <= n; ++i) {
            int found_s = -1;
            for (int s = 0; s < n; ++s) {
                bool ok = true;
                for (int mod = 0; mod < n; ++mod) {
                    if (S[i][mod] != S[1][(mod - s + n) % n]) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    found_s = s;
                    break;
                }
            }
            x[i] = (n - found_s) % n;
        }
        // target T = x[1] = 0
        for (int i = 2; i <= n; ++i) {
            int moves = (n - x[i]) % n;
            for (int m = 0; m < moves; ++m) {
                cout << "? " << i << endl;
                int r;
                cin >> r;
                if (r == -1) return 0;
            }
        }
        cout << "!" << endl;
    } else {
        // All unique
        // Advance position 1 by 1
        cout << "? 1" << endl;
        int r;
        cin >> r;
        if (r == -1) return 0;
        
        vector<int> k(n + 1, -1);
        for (int i = 1; i <= n; ++i) {
            int found_k = -1;
            for (int step = 1; step <= n; ++step) {
                cout << "? " << i << endl;
                int resp;
                cin >> resp;
                if (resp == -1) return 0;
                if (resp == 0 && found_k == -1) {
                    found_k = step;
                }
            }
            k[i] = found_k;
        }
        
        int T = (n - k[1]) % n;
        for (int i = 2; i <= n; ++i) {
            int x_i = (n - k[i]) % n;
            int moves = (T - x_i + n) % n;
            for (int m = 0; m < moves; ++m) {
                cout << "? " << i << endl;
                int resp;
                cin >> resp;
                if (resp == -1) return 0;
            }
        }
        cout << "!" << endl;
    }
    return 0;
}
