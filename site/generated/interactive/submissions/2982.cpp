#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if (!(cin >> n)) return 0;
    if (n == 1) {
        cout << "T" << endl;
        int c;
        cin >> c;
        if (c == 1) {
            return 0;
        } else {
            cout << "F" << endl;
            int c2;
            cin >> c2;
            return 0;
        }
    }
    if (n == 2) {
        cout << "FF" << endl;
        int c1;
        cin >> c1;
        if (c1 == 2) return 0;
        if (c1 == 0) {
            cout << "TT" << endl;
            int c2;
            cin >> c2;
            return 0;
        }
        cout << "FT" << endl;
        int c2;
        cin >> c2;
        if (c2 == 2) return 0;
        cout << "TF" << endl;
        int c3;
        cin >> c3;
        return 0;
    }
    vector<int> c(n);
    long long sum_c = 0;
    for (int i = 0; i < n; ++i) {
        string s(n, 'T');
        s[i] = 'F';
        cout << s << endl;
        cin >> c[i];
        if (c[i] == -1) return 0;
        sum_c += c[i];
    }
    long long K = (sum_c - n) / (n - 2);
    string ans(n, 'F');
    for (int i = 0; i < n; ++i) {
        int x = (K + 1 - c[i]) / 2;
        if (x == 1) ans[i] = 'T';
        else ans[i] = 'F';
    }
    cout << ans << endl;
    int final_c;
    cin >> final_c;
    if (final_c == -1) return 0;
    return 0;
}
