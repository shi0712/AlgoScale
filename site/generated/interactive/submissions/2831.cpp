#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto ask = [&](const vector<int>& S) -> int {
        string s(n, '0');
        for (int v : S) s[v] = '1';
        cout << "? " << s << endl;
        int ans;
        cin >> ans;
        if (ans == -1) exit(0);
        return ans;
    };

    vector<int> C = {0}; // start with vertex 1 (0-indexed)

    while (true) {
        int a = ask(C);
        if (a == 0) {
            if ((int)C.size() == n) {
                cout << "! 1" << endl;
            } else {
                cout << "! 0" << endl;
            }
            cout.flush();
            return 0;
        }

        // Build U = V \ C
        vector<bool> inC(n, false);
        for (int v : C) inC[v] = true;
        vector<int> U;
        for (int i = 0; i < n; ++i)
            if (!inC[i]) U.push_back(i);

        // Binary search on U to find a vertex in the same component as C
        vector<int> T = U;
        while (T.size() > 1) {
            int mid = T.size() / 2;
            vector<int> T1(T.begin(), T.begin() + mid);

            int qT1 = ask(T1);
            vector<int> C_T1 = C;
            C_T1.insert(C_T1.end(), T1.begin(), T1.end());
            int qC_T1 = ask(C_T1);

            int D1 = a + qT1 - qC_T1;
            if (D1 > 0) {
                T = T1;
            } else {
                T = vector<int>(T.begin() + mid, T.end());
            }
        }

        int v = T[0];
        C.push_back(v);
    }

    return 0;
}
