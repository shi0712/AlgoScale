#include <bits/stdc++.h>
using namespace std;

int N, M;
vector<vector<int>> items;
vector<pair<vector<int>, vector<int>>> mixed;
vector<int> is_cf;

int query(int x, int y) {
    cout << "? " << x << " " << y << endl;
    int res;
    cin >> res;
    if (cin.fail()) exit(0);
    return res;
}

int find_genuine() {
    int same = 0, diff = 0;
    int g = -1;
    for (int i = 2; i <= 21; ++i) {
        int res = query(1, i);
        if (res == 0) {
            ++same;
        } else {
            ++diff;
            if (g == -1) g = i;
        }
        if (same >= 10) {
            g = 1;
            break;
        }
        if (diff >= 11) {
            break;
        }
    }
    return g;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> N >> M;
    is_cf.assign(N + 1, 0);

    items.resize(N);
    for (int i = 1; i <= N; ++i) {
        items[i - 1] = {i};
    }

    int g = find_genuine();
    int C = M;

    while (C > 0 && items.size() > 1) {
        if (items.size() % 2 == 1) {
            auto leftover = items.back();
            items.pop_back();
            int res = query(g, leftover[0]);
            if (res == 1) {
                for (int coin : leftover) is_cf[coin] = 1;
                --C;
            } else {
                for (int coin : leftover) is_cf[coin] = 0;
            }
        }

        vector<vector<int>> new_items;
        int m = 0;
        for (size_t i = 0; i < items.size(); i += 2) {
            auto &A = items[i];
            auto &B = items[i + 1];
            int res = query(A[0], B[0]);
            if (res == 0) {
                vector<int> merged;
                merged.reserve(A.size() + B.size());
                merged.insert(merged.end(), A.begin(), A.end());
                merged.insert(merged.end(), B.begin(), B.end());
                new_items.push_back(move(merged));
            } else {
                mixed.push_back({A, B});
                ++m;
            }
        }
        items = move(new_items);
        C = (C - m) / 2;
    }

    if (C > 0) {
        if (!items.empty()) {
            for (int coin : items[0]) is_cf[coin] = 1;
        }
    } else {
        for (auto &item : items) {
            for (int coin : item) is_cf[coin] = 0;
        }
    }

    for (auto &p : mixed) {
        auto &A = p.first;
        auto &B = p.second;
        int res = query(A[0], g);
        if (res == 0) {
            for (int coin : A) is_cf[coin] = 0;
            for (int coin : B) is_cf[coin] = 1;
        } else {
            for (int coin : A) is_cf[coin] = 1;
            for (int coin : B) is_cf[coin] = 0;
        }
    }

    vector<int> ans;
    for (int i = 1; i <= N; ++i) {
        if (is_cf[i]) ans.push_back(i);
    }

    cout << "!";
    for (int x : ans) cout << " " << x;
    cout << endl;

    return 0;
}
