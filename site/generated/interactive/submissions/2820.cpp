#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    
    int countA = 1; // mushroom 0 is species A
    for (int i = 1; i < n; ++i) {
        cout << "? 2 0 " << i << endl;
        cout.flush();
        
        int ans;
        cin >> ans;
        if (ans == -1) return 0; // judge reported failure
        if (ans == 0) {
            // mushroom i has the same species as mushroom 0 (A)
            ++countA;
        }
    }
    
    cout << "! " << countA << endl;
    cout.flush();
    return 0;
}
