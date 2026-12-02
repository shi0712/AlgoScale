#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;
    if (n == 2) {
        printf("! 1 2\n");
        fflush(stdout);
        int verdict;
        scanf("%d", &verdict);
        return 0;
    }
    vector<int> S(n);
    for (int i = 0; i < n; ++i) S[i] = i + 1;
    vector<int> res(n + 1, 0);
    while (true) {
        if (S.size() == 1) {
            printf("! %d %d\n", S[0], S[0]);
            fflush(stdout);
            int verdict;
            scanf("%d", &verdict);
            return 0;
        }
        int i = S[0];
        int M = 0;
        for (int j : S) {
            if (j == i) continue;
            printf("? %d %d\n", i, j);
            fflush(stdout);
            int r;
            if (scanf("%d", &r) != 1) return 0;
            if (r == -1) return 0;
            if (r > n / 2) {
                printf("! %d %d\n", i, j);
                fflush(stdout);
                int verdict;
                scanf("%d", &verdict);
                return 0;
            }
            res[j] = r;
            if (r > M) M = r;
        }
        vector<int> newS;
        for (int j : S) {
            if (j == i) continue;
            if (res[j] == M) newS.push_back(j);
        }
        S = move(newS);
    }
    return 0;
}
