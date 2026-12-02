#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    long long l = 0, r = 100000000000000LL;
    long long money = 1;
    
    while (l < r) {
        long long mid = (l + r + 1) / 2;
        long long x;
        if (money < mid) {
            if (money >= l) x = money;
            else x = l;
        } else {
            x = mid;
        }
        
        cout << "? " << x << endl;
        string resp;
        cin >> resp;
        if (resp == "Fired!") {
            return 0;
        }
        if (resp == "Lucky!") {
            if (x > l) l = x;
            money += x;
        } else { // Fraudster!
            if (x <= r) r = x - 1;
            money -= x;
        }
    }
    
    cout << "! " << l << endl;
    return 0;
}
