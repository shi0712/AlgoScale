#include <bits/stdc++.h>
using namespace std;

static bool ask(int i, int j) {
    cout << "? " << i << " " << j << endl;
    char c;
    if (!(cin >> c)) exit(0);
    return c == '<';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "! 1" << endl;
        return 0;
    }

    vector<int> cand;
    cand.reserve(3);

    auto insert_pos = [&](int pos) {
        if (cand.empty()) {
            cand.push_back(pos);
        } else if (cand.size() == 1) {
            if (ask(pos, cand[0])) {
                cand.insert(cand.begin(), pos);
            } else {
                cand.push_back(pos);
            }
        } else if (cand.size() == 2) {
            int a = cand[0], b = cand[1];
            if (ask(pos, b)) {
                if (ask(pos, a)) {
                    cand.insert(cand.begin(), pos);
                } else {
                    cand.insert(cand.begin() + 1, pos);
                }
            } else {
                cand.push_back(pos);
            }
        }
    };

    vector<int> ans(n + 1);

    if (n == 2) {
        insert_pos(1);
        insert_pos(2);
        int next_pos = 0;
        for (int v = n; v >= 1; --v) {
            int pos = cand.back();
            cand.pop_back();
            ans[pos] = v;
            if (next_pos >= 1) {
                insert_pos(next_pos);
                --next_pos;
            }
        }
    } else {
        insert_pos(n - 2);
        insert_pos(n - 1);
        insert_pos(n);
        int next_pos = n - 3;
        for (int v = n; v >= 1; --v) {
            int pos = cand.back();
            cand.pop_back();
            ans[pos] = v;
            if (next_pos >= 1) {
                insert_pos(next_pos);
                --next_pos;
            }
        }
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) cout << " " << ans[i];
    cout << endl;
    return 0;
}
