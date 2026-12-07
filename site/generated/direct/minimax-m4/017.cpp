#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<int> trump(n);
    for (int i = 0; i < n; ++i) {
        cin >> trump[i];
    }

    vector<vector<int64>> a(n, vector<int64>(m));
    vector<vector<int64>> d(n, vector<int64>(m));

    vector<int64> attackByRank(m, 0);
    vector<int64> trumpAttackByRank(m, 0);
    vector<int64> trumpDefenseByRank(m, 0);

    for (int i = 0; i < n; ++i) {
        for (int r = 0; r < m; ++r) {
            cin >> a[i][r];
            attackByRank[r] += a[i][r];
            if (trump[i]) {
                trumpAttackByRank[r] += a[i][r];
            }
        }
    }

    for (int i = 0; i < n; ++i) {
        for (int r = 0; r < m; ++r) {
            cin >> d[i][r];
            if (trump[i]) {
                trumpDefenseByRank[r] += d[i][r];
            }
        }
    }

    const int masks = 1 << m;

    vector<int> highest(masks, 0);
    for (int mask = 1; mask < masks; ++mask) {
        highest[mask] = 31 - __builtin_clz(static_cast<unsigned>(mask));
    }

    vector<int64> trumpAttack(masks, 0);
    vector<int64> trumpDefense(masks, 0);

    for (int mask = 1; mask < masks; ++mask) {
        int bit = __builtin_ctz(static_cast<unsigned>(mask));
        int without = mask & (mask - 1);

        trumpAttack[mask] = trumpAttack[without] + trumpAttackByRank[bit];
        trumpDefense[mask] = trumpDefense[without] + trumpDefenseByRank[bit];
    }

    vector<int64> need(masks, 0);
    vector<int64> regularNeed(masks, 0);
    vector<unsigned char> trumpBad(masks, 0);

    vector<int64> p(m);

    for (int i = 0; i < n; ++i) {
        for (int r = 0; r < m; ++r) {
            p[r] = a[i][r] - d[i][r];
        }

        need[0] = 0;

        for (int mask = 1; mask < masks; ++mask) {
            int q = highest[mask];
            int without = mask ^ (1 << q);

            int64 value = p[q] + need[without];
            if (value < a[i][q]) value = a[i][q];
            if (value < 0) value = 0;

            need[mask] = value;

            if (trump[i]) {
                if (value > 0) trumpBad[mask] = 1;
            } else {
                regularNeed[mask] += value;
            }
        }
    }

    int safeRanks = 0;

    for (int mask = 0; mask < masks; ++mask) {
        int64 remainingTrump = trumpDefense[mask] - trumpAttack[mask];

        if (!trumpBad[mask] && regularNeed[mask] <= remainingTrump) {
            safeRanks |= mask;
        }
    }

    int64 answer = 0;
    for (int r = 0; r < m; ++r) {
        if (!(safeRanks & (1 << r))) {
            answer += attackByRank[r];
        }
    }

    cout << answer << '\n';
    return 0;
}
