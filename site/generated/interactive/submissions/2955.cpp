#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;
    int m = n - 1;
    vector<vector<int>> M(n + 1, vector<int>(m + 1, 0));
    string all_ones(m, '1');
    
    for (int v = 1; v <= n; ++v) {
        // Query with all bits = 1
        printf("? %d %s\n", v, all_ones.c_str());
        fflush(stdout);
        int C;
        if (scanf("%d", &C) != 1) return 0;
        if (C == -1) return 0;
        
        // For each edge i, query with bit i = 0, others = 1
        for (int i = 1; i <= m; ++i) {
            string b = all_ones;
            b[i - 1] = '0';
            printf("? %d %s\n", v, b.c_str());
            fflush(stdout);
            int ans;
            if (scanf("%d", &ans) != 1) return 0;
            if (ans == -1) return 0;
            M[v][i] = (C + 1 - ans) / 2;
        }
    }
    
    vector<int> s(m + 1, 0), f(m + 1, 0);
    for (int a = 1; a <= n; ++a) {
        for (int b = a + 1; b <= n; ++b) {
            int diff = 0;
            int edge_idx = -1;
            for (int i = 1; i <= m; ++i) {
                if (M[a][i] != M[b][i]) {
                    ++diff;
                    edge_idx = i;
                }
            }
            if (diff == 1) {
                if (M[a][edge_idx] == 1) {
                    f[edge_idx] = a;
                    s[edge_idx] = b;
                } else {
                    f[edge_idx] = b;
                    s[edge_idx] = a;
                }
            }
        }
    }
    
    printf("!");
    for (int i = 1; i <= m; ++i) {
        printf(" %d %d", s[i], f[i]);
    }
    printf("\n");
    fflush(stdout);
    return 0;
}
