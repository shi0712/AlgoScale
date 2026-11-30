#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    
    // Special case for n = 2
    if (n == 2) {
        cout << "? 1 2" << endl;
        cout.flush();
        int g;
        cin >> g;
        if (g == -1) return 0;
        cout << "! 1 2" << endl;
        cout.flush();
        int resp;
        cin >> resp;
        return 0;
    }
    
    // Randomize the order of indices to avoid worst-case instances
    vector<int> order(n);
    iota(order.begin(), order.end(), 1);
    mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
    shuffle(order.begin(), order.end(), rng);
    
    // known[i][j] = gcd(p_i, p_j) if already queried
    vector<unordered_map<int, int>> known(n + 1);
    // seen[i] = set of distinct gcd values observed for index i
    vector<unordered_set<int>> seen(n + 1);
    // eliminated[i] = true if index i has been proven non-zero
    vector<bool> eliminated(n + 1, false);
    
    for (int c : order) {
        if (eliminated[c]) continue;
        
        for (int i : order) {
            if (i == c) continue;
            if (known[c].count(i)) continue; // already queried
            
            cout << "? " << c << " " << i << endl;
            cout.flush();
            int g;
            cin >> g;
            if (g == -1) return 0;
            
            known[c][i] = g;
            known[i][c] = g;
            
            if (g > n / 2) { // this pair must contain the 0
                cout << "! " << c << " " << i << endl;
                cout.flush();
                int resp;
                cin >> resp;
                return 0;
            }
            
            // Check if this gcd creates a duplicate for c
            if (seen[c].count(g)) {
                eliminated[c] = true;
                break; // move to the next candidate
            } else {
                seen[c].insert(g);
            }
            
            // Check if this gcd creates a duplicate for i
            if (seen[i].count(g)) {
                eliminated[i] = true;
            } else {
                seen[i].insert(g);
            }
        }
        
        // If we finished the loop without eliminating c, it must be the 0
        if (!eliminated[c]) {
            cout << "! " << c << " " << c << endl;
            cout.flush();
            int resp;
            cin >> resp;
            return 0;
        }
    }
    
    return 0;
}
