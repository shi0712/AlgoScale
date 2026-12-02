#include <bits/stdc++.h>
using namespace std;

int n;
int vis;
bool inU[15];

int ask(int i, int j) {
    cout << i << " " << j << endl;
    int new_vis;
    cin >> new_vis;
    vis = new_vis;
    if (vis == n) exit(0);
    return new_vis;
}

void determine_U() {
    for (int c = 1; c <= n; c++) {
        int new_vis = ask(c, c);
        int delta = new_vis - vis;
        vis = new_vis;
        if (delta == 1) {
            inU[c] = false;
        } else if (delta == -1) {
            new_vis = ask(c, c);
            vis = new_vis;
            inU[c] = false;
        } else {
            new_vis = ask(c, c);
            vis = new_vis;
            inU[c] = true;
        }
    }
}

int U_size() {
    int sz = 0;
    for (int c = 1; c <= n; c++) if (inU[c]) sz++;
    return sz;
}

bool all_visible() {
    return U_size() == 0;
}

bool is_subset(int i, int j) {
    for (int k = i; k <= j; k++) if (!inU[k]) return false;
    return true;
}

void conservative_scan(bool &progress) {
    progress = false;
    for (int len = n; len >= 1; len--) {
        for (int i = 1; i <= n - len + 1; i++) {
            int j = i + len - 1;
            if (!is_subset(i, j)) continue;
            int new_vis = ask(i, j);
            int delta = new_vis - vis;
            vis = new_vis;
            if (delta > 0) {
                progress = true;
            } else {
                new_vis = ask(i, j);
                vis = new_vis;
            }
        }
    }
}

int main() {
    cin >> n;
    cin >> vis;
    for (int c = 1; c <= n; c++) inU[c] = true;

    determine_U();

    while (!all_visible()) {
        bool progress = false;
        conservative_scan(progress);
        determine_U();
        if (all_visible()) break;
        if (progress) continue;

        bool found = false;
        for (int mask = 1; mask < (1 << n); mask++) {
            for (int len = 1; len <= n; len++) {
                if (mask & (1 << (len - 1))) {
                    for (int i = 1; i <= n - len + 1; i++) {
                        int j = i + len - 1;
                        if (is_subset(i, j)) ask(i, j);
                    }
                }
            }
            determine_U();
            if (vis == n) exit(0);
            bool progress2 = false;
            conservative_scan(progress2);
            determine_U();
            if (vis == n) exit(0);
            if (progress2 || !all_visible()) {
                // if U shrank, we made progress
                if (U_size() < n) {
                    found = true;
                    break;
                }
            }
            // undo mask
            for (int len = 1; len <= n; len++) {
                if (mask & (1 << (len - 1))) {
                    for (int i = 1; i <= n - len + 1; i++) {
                        int j = i + len - 1;
                        if (is_subset(i, j)) ask(i, j);
                    }
                }
            }
            determine_U();
            if (vis == n) exit(0);
        }
        if (found) continue;

        // Fallback: random walk
        for (int iter = 0; iter < 1000; iter++) {
            vector<pair<int,int>> intervals;
            for (int i = 1; i <= n; i++) {
                for (int j = i; j <= n; j++) {
                    if (is_subset(i, j)) intervals.push_back({i, j});
                }
            }
            if (intervals.empty()) break;
            int idx = rand() % intervals.size();
            int i = intervals[idx].first, j = intervals[idx].second;
            ask(i, j);
            determine_U();
            if (vis == n) exit(0);
        }
    }
    return 0;
}
