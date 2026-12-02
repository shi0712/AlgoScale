#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    vector<int> door_to_switch(N, -1);
    vector<int> switch_bit(N, -1);
    vector<int> remaining(N);
    iota(remaining.begin(), remaining.end(), 0);

    string base(N, '0');

    auto do_query = [&](const string& s) -> int {
        cout << "? " << s << '\n' << flush;
        int r;
        cin >> r;
        return r;
    };

    int cur = 0;
    while (cur < N) {
        // Query all remaining switches set to 0 (known switches already correct in base)
        int r = do_query(base);
        if (r == cur) {
            // door cur has correct bit 1
            vector<int> cand = remaining;
            while (cand.size() > 1) {
                int half = (int)cand.size() / 2;
                vector<int> S(cand.begin(), cand.begin() + half);
                vector<int> comp(cand.begin() + half, cand.end());

                string qs = base;
                for (int i : S) qs[i] = '1';

                int resp = do_query(qs);
                if (resp == cur) {
                    cand = comp;
                } else {
                    cand = S;
                }
            }
            int i = cand[0];
            switch_bit[i] = 1;
            door_to_switch[cur] = i;
            auto it = find(remaining.begin(), remaining.end(), i);
            *it = remaining.back();
            remaining.pop_back();
            base[i] = '1';
        } else {
            // door cur has correct bit 0
            vector<int> cand = remaining;
            while (cand.size() > 1) {
                int half = (int)cand.size() / 2;
                vector<int> S(cand.begin(), cand.begin() + half);
                vector<int> comp(cand.begin() + half, cand.end());

                string qs = base;
                for (int i : remaining) qs[i] = '1';
                for (int i : S) qs[i] = '0';

                int resp = do_query(qs);
                if (resp == cur) {
                    cand = comp;
                } else {
                    cand = S;
                }
            }
            int i = cand[0];
            switch_bit[i] = 0;
            door_to_switch[cur] = i;
            auto it = find(remaining.begin(), remaining.end(), i);
            *it = remaining.back();
            remaining.pop_back();
            base[i] = '0';
        }
        ++cur;
    }

    // Build final answer
    string s(N, '0');
    vector<int> d(N);
    for (int i = 0; i < N; ++i) {
        s[i] = char('0' + switch_bit[i]);
    }
    for (int j = 0; j < N; ++j) {
        d[door_to_switch[j]] = j;
    }

    cout << "! " << s;
    for (int i = 0; i < N; ++i) cout << ' ' << d[i];
    cout << '\n' << flush;

    return 0;
}
