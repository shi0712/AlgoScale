#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;

    vector<int> ans(n + 1, 0);

    if (n == 1) {
        printf("! 1\n");
        fflush(stdout);
        return 0;
    }

    if (n == 2) {
        printf("? 1 2\n");
        fflush(stdout);
        char c;
        scanf(" %c", &c);
        if (c == '>') {
            ans[1] = 2;
            ans[2] = 1;
        } else {
            ans[1] = 1;
            ans[2] = 2;
        }
        printf("! %d %d\n", ans[1], ans[2]);
        fflush(stdout);
        return 0;
    }

    // n >= 3
    vector<int> U;
    U.push_back(n - 2);
    U.push_back(n - 1);
    U.push_back(n);

    for (int v = n; v >= 3; --v) {
        int a = U[0], b = U[1], c = U[2];

        printf("? %d %d\n", a, b);
        fflush(stdout);
        char ch;
        scanf(" %c", &ch);

        int w1;
        if (ch == '>') w1 = a;
        else w1 = b;

        printf("? %d %d\n", w1, c);
        fflush(stdout);
        scanf(" %c", &ch);

        int max_pos;
        if (ch == '>') max_pos = w1;
        else max_pos = c;

        ans[max_pos] = v;

        vector<int> newU;
        for (int x : U) {
            if (x != max_pos) newU.push_back(x);
        }
        if (v > 3) {
            newU.push_back(v - 3);
        }
        U = newU;
    }

    // v = 2
    int a = U[0], b = U[1];
    printf("? %d %d\n", a, b);
    fflush(stdout);
    char ch;
    scanf(" %c", &ch);

    int max_pos;
    if (ch == '>') max_pos = a;
    else max_pos = b;

    ans[max_pos] = 2;
    int rem = (max_pos == a) ? b : a;
    ans[rem] = 1;

    printf("! ");
    for (int i = 1; i <= n; ++i) {
        printf("%d", ans[i]);
        if (i < n) printf(" ");
    }
    printf("\n");
    fflush(stdout);

    return 0;
}
