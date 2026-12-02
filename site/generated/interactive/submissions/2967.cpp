#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;
    int ans = 0;
    for (int i = 1; i <= n; ++i) {
        printf("? %d %d\n", i, i);
        fflush(stdout);
        int x;
        if (scanf("%d", &x) != 1) return 0;
        if (x == -1) return 0;
        if (x > ans) ans = x;
    }
    printf("! %d\n", ans);
    fflush(stdout);
    return 0;
}
