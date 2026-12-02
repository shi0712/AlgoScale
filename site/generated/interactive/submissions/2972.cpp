#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N;
    if (!(cin >> N)) return 0;
    
    if (N == 1) {
        cout << "? 0" << endl;
        int r;
        cin >> r;
        int c = (r == -1) ? 0 : 1;
        cout << "! " << c << " 0" << endl;
        return 0;
    }
    
    // Initial query: all 0s. If all doors open, all correct bits are 0.
    string init_query(N, '0');
    cout << "? " << init_query << endl;
    int r0;
    cin >> r0;
    bool all_zero = (r0 == -1);
    
    vector<int> known_bit(N, -1);
    if (all_zero) {
        for (int i = 0; i < N; ++i) known_bit[i] = 0;
    }
    
    vector<int> correct_bit(N, 0);
    vector<int> door_of_switch(N, -1);
    vector<int> U(N);
    iota(U.begin(), U.end(), 0);
    string base(N, '0');
    
    for (int j = 0; j < N; ++j) {
        int k = U.size();
        int c;
        if (known_bit[j] != -1) {
            c = known_bit[j];
        } else {
            // Step 1: determine the correct bit of the switch at door j.
            string query = base;
            for (int idx : U) query[idx] = '1';
            cout << "? " << query << endl;
            int r;
            cin >> r;
            if (r == -1) {
                // All remaining switches have correct bit 1.
                for (int m = j; m < N; ++m) known_bit[m] = 1;
                c = 1;
            } else if (r == j) {
                c = 0;
            } else { // r > j
                c = 1;
                known_bit[r] = 0;
            }
        }
        
        int s;
        if (k == 1) {
            s = U[0];
        } else {
            // Step 2: binary search for the switch controlling door j among U.
            vector<int> C = U;
            while (C.size() > 1) {
                int mid = C.size() / 2;
                string query = base;
                for (int i = 0; i < mid; ++i) {
                    query[C[i]] = '1';
                }
                cout << "? " << query << endl;
                int r;
                cin >> r;
                bool mismatch = (r == j);
                vector<int> nextC;
                if (c == 0) {
                    if (mismatch) {
                        for (int i = 0; i < mid; ++i) nextC.push_back(C[i]);
                    } else {
                        for (int i = mid; i < (int)C.size(); ++i) nextC.push_back(C[i]);
                    }
                } else {
                    if (mismatch) {
                        for (int i = mid; i < (int)C.size(); ++i) nextC.push_back(C[i]);
                    } else {
                        for (int i = 0; i < mid; ++i) nextC.push_back(C[i]);
                    }
                }
                C = move(nextC);
            }
            s = C[0];
        }
        
        // Assign switch s to door j with correct bit c.
        correct_bit[s] = c;
        door_of_switch[s] = j;
        base[s] = char('0' + c);
        for (int i = 0; i < (int)U.size(); ++i) {
            if (U[i] == s) {
                U[i] = U.back();
                U.pop_back();
                break;
            }
        }
    }
    
    // Output the final answer.
    string s_bits(N, '0');
    for (int i = 0; i < N; ++i) {
        s_bits[i] = char('0' + correct_bit[i]);
    }
    cout << "! " << s_bits;
    for (int i = 0; i < N; ++i) {
        cout << " " << door_of_switch[i];
    }
    cout << endl;
    return 0;
}
