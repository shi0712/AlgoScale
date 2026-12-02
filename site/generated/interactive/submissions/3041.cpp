#include <bits/stdc++.h>
using namespace std;

static int ask(const string& s) {
    cout << "? " << s << '\n' << flush;
    int x;
    if (!(cin >> x)) exit(0);
    return x;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    vector<int> deg(n, 0);
    string s(n, '0');

    for (int i = 0; i < n; ++i) {
        s[i] = '1';
        deg[i] = ask(s);
        s[i] = '0';
    }

    long long sum = 0;
    int mn = n;
    for (int d : deg) {
        sum += d;
        mn = min(mn, d);
    }

    if (mn == 0) {
        cout << "! 0\n" << flush;
        return 0;
    }

    if (sum < 2LL * (n - 1)) {
        cout << "! 0\n" << flush;
        return 0;
    }

    if (2LL * mn >= n - 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    vector<int> rem;
    rem.reserve(n - 1);
    for (int i = 1; i < n; ++i) rem.push_back(i);

    queue<int> q;
    q.push(0);

    while (!q.empty() && !rem.empty()) {
        int u = q.front();
        q.pop();

        int idx = 0;
        while (idx < (int)rem.size()) {
            int v = rem[idx];

            s[u] = '1';
            s[v] = '1';
            int ans = ask(s);
            s[u] = '0';
            s[v] = '0';

            int commonPlusTwiceEdge = deg[u] + deg[v] - ans;
            if (commonPlusTwiceEdge > 0) {
                q.push(v);
                rem[idx] = rem.back();
                rem.pop_back();
            } else {
                ++idx;
            }
        }
    }

    cout << (rem.empty() ? "! 1\n" : "! 0\n") << flush;
    return 0;
}
