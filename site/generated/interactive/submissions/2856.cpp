#include <bits/stdc++.h>
using namespace std;
using ll = long long;

const ll MAXM = 100000000000000LL; // 10^14

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ll L = 0;      // known lower bound (M >= L)
    ll balance = 1; // current account balance

    while (true) {
        if (L == MAXM) {
            cout << "! " << L << endl;
            return 0;
        }

        if (balance <= L) {
            // Safe query: we know L <= M, so X = L will always be Lucky!
            cout << "? " << L << endl;
            string res;
            cin >> res;
            if (res != "Lucky!") return 0; // should not happen
            balance += L;
        } else {
            // Risky query: try to increase L quickly
            ll X = min(balance, MAXM);
            cout << "? " << X << endl;
            string res;
            cin >> res;

            if (res == "Lucky!") {
                L = X;
                balance += X;
            } else if (res == "Fraudster!") {
                // Fraud detected, we now know M < X
                ll R = X - 1;
                balance = 0; // we paid the fine X

                // Binary search on [L, R] with deposits when needed
                while (L < R) {
                    ll mid = (L + R + 1) / 2; // upper mid to avoid infinite loop
                    while (balance < mid) {
                        // Deposit: safe query of L to increase balance
                        cout << "? " << L << endl;
                        string r;
                        cin >> r;
                        if (r != "Lucky!") return 0;
                        balance += L;
                    }
                    cout << "? " << mid << endl;
                    string r;
                    cin >> r;
                    if (r == "Lucky!") {
                        L = mid;
                        balance += mid;
                    } else if (r == "Fraudster!") {
                        R = mid - 1;
                        balance -= mid;
                    } else { // Fired!
                        return 0;
                    }
                }
                cout << "! " << L << endl;
                return 0;
            } else { // Fired!
                return 0;
            }
        }
    }
}
