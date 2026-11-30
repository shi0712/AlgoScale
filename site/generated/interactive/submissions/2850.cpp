#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int c;
    if (!(cin >> c)) return 0;
    if (c == -1) return 0;
    
    long long ans = 0;
    while (c > 0) {
        cout << "- 1\n" << flush;
        int c1;
        cin >> c1;
        if (c1 == -1) return 0;
        if (!cin) return 0;
        
        int t = c1 - c + 1;
        ans += (1LL << t);
        
        if (t == 0) {
            c = c1;
            continue;
        }
        
        long long x = (1LL << t) - 1;
        cout << "- " << x << "\n" << flush;
        int c2;
        cin >> c2;
        if (c2 == -1) return 0;
        if (!cin) return 0;
        
        c = c2;
    }
    
    cout << "! " << ans << "\n" << flush;
    return 0;
}
