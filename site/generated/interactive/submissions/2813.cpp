#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;
    if (n == 1) {
        printf("! 1\n");
        fflush(stdout);
        return 0;
    }

    // cache[l][r] = -1 unknown, 0/1 known
    vector<vector<int8_t>> cache(n + 2, vector<int8_t>(n + 2, -1));

    auto query = [&](int l, int r) -> int {
        if (l >= r) return 0;
        if (cache[l][r] != -1) return cache[l][r];
        printf("? %d %d\n", l, r);
        fflush(stdout);
        int res;
        if (scanf("%d", &res) != 1) exit(0);
        if (res == -1) exit(0);
        cache[l][r] = static_cast<int8_t>(res);
        return res;
    };

    vector<int> sorted;
    sorted.reserve(n);
    sorted.push_back(1);
    vector<int> pos(n + 1, -1);
    pos[1] = 0;

    for (int i = 2; i <= n; ++i) {
        int left = 0, right = static_cast<int>(sorted.size());
        while (left < right) {
            int mid = (left + right) / 2;
            int j = sorted[mid];

            int A = query(j, i);
            int B = query(j + 1, i);
            int S = 0;
            for (int k = j + 1; k < i; ++k) {
                if (pos[j] > pos[k]) S ^= 1;
            }
            int cmp = (A ^ B) ^ S;

            if (cmp) { // p_j > p_i
                right = mid;
            } else {
                left = mid + 1;
            }
        }
        sorted.insert(sorted.begin() + left, i);
        for (int k = left; k < static_cast<int>(sorted.size()); ++k) {
            pos[sorted[k]] = k;
        }
    }

    vector<int> ans(n + 1);
    for (int r = 0; r < n; ++r) {
        ans[sorted[r]] = r + 1;
    }

    printf("!");
    for (int i = 1; i <= n; ++i) {
        printf(" %d", ans[i]);
    }
    printf("\n");
    fflush(stdout);

    return 0;
}
