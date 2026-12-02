#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    
    // Compute optimal K
    int K;
    if (n == 2) {
        K = 1;
    } else {
        int best_total = n - 1;
        K = n - 1;
        for (int D = 2; D <= n - 1; ++D) {
            int M = D / 2;
            if (M == 0) continue;
            int R = n - 1 - D;
            int extra = (R + M - 1) / M;
            int total = D + extra;
            if (total < best_total) {
                best_total = total;
                K = D;
            }
        }
    }
    
    vector<int> knownA, knownB;
    knownA.push_back(0); // mushroom 0 is A
    
    // Determine first K mushrooms
    for (int i = 1; i <= K; ++i) {
        cout << "? 2 0 " << i << endl;
        int r;
        cin >> r;
        if (r == -1) return 0;
        if (r == 0) {
            knownA.push_back(i);
        } else {
            knownB.push_back(i);
        }
    }
    
    int a = knownA.size();
    int b = knownB.size();
    int R = n - 1 - K;
    vector<int> remaining;
    for (int i = K + 1; i <= n - 1; ++i) {
        remaining.push_back(i);
    }
    
    int totalA = a;
    int totalB = b;
    
    if (a >= b) {
        // Use A separators to count B in remaining
        int M = a - 1;
        for (int i = 0; i < R; i += M) {
            int sz = min(M, R - i);
            if (sz == 0) break;
            cout << "? " << (2 * sz + 1);
            cout << " " << knownA[0];
            for (int j = 0; j < sz; ++j) {
                cout << " " << remaining[i + j];
                cout << " " << knownA[j + 1];
            }
            cout << endl;
            int r;
            cin >> r;
            if (r == -1) return 0;
            totalB += r / 2;
        }
    } else {
        // Use B separators to count A in remaining
        int M = b - 1;
        for (int i = 0; i < R; i += M) {
            int sz = min(M, R - i);
            if (sz == 0) break;
            cout << "? " << (2 * sz + 1);
            cout << " " << knownB[0];
            for (int j = 0; j < sz; ++j) {
                cout << " " << remaining[i + j];
                cout << " " << knownB[j + 1];
            }
            cout << endl;
            int r;
            cin >> r;
            if (r == -1) return 0;
            totalA += r / 2;
        }
    }
    
    int ansA;
    if (a >= b) {
        ansA = n - totalB;
    } else {
        ansA = totalA;
    }
    
    cout << "! " << ansA << endl;
    
    return 0;
}
