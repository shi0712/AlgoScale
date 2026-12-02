#include <bits/stdc++.h>
using namespace std;

long long ask(int i, int j, int k) {
    cout << "? " << i + 1 << " " << j + 1 << " " << k + 1 << endl;
    long long ans;
    cin >> ans;
    if (ans == -1) exit(0);
    return ans;
}

bool solve_perm(int perm[5], long long Q[5][5][5], long long v[5]) {
    int n = 5;
    vector<vector<long double>> A(10, vector<long double>(6, 0));
    int row = 0;
    for (int i = 0; i < 5; i++) {
        for (int j = i + 1; j < 5; j++) {
            for (int k = j + 1; k < 5; k++) {
                int idx[3] = {i, j, k};
                int min_idx = idx[0], max_idx = idx[0];
                for (int t = 1; t < 3; t++) {
                    if (perm[idx[t]] < perm[min_idx]) min_idx = idx[t];
                    if (perm[idx[t]] > perm[max_idx]) max_idx = idx[t];
                }
                A[row][min_idx] += 1;
                A[row][max_idx] += 1;
                A[row][5] = Q[i][j][k];
                row++;
            }
        }
    }

    int r = 0;
    vector<int> where(n, -1);
    for (int col = 0; col < n; col++) {
        int pivot = -1;
        for (int i = r; i < 10; i++) {
            if (fabsl(A[i][col]) > 1e-12) {
                pivot = i;
                break;
            }
        }
        if (pivot == -1) continue;
        swap(A[r], A[pivot]);
        long double div = A[r][col];
        for (int j = col; j <= n; j++) A[r][j] /= div;
        for (int i = 0; i < 10; i++) {
            if (i != r && fabsl(A[i][col]) > 1e-12) {
                long double factor = A[i][col];
                for (int j = col; j <= n; j++) {
                    A[i][j] -= factor * A[r][j];
                }
            }
        }
        where[col] = r;
        r++;
    }

    for (int i = r; i < 10; i++) {
        bool all_zero = true;
        for (int j = 0; j < n; j++) {
            if (fabsl(A[i][j]) > 1e-12) {
                all_zero = false;
                break;
            }
        }
        if (all_zero && fabsl(A[i][n]) > 1e-9) return false;
    }
    if (r < n) return false;

    for (int col = 0; col < n; col++) {
        v[col] = (long long)roundl(A[where[col]][n]);
    }

    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (v[perm[i]] > v[perm[j]]) return false;
        }
    }
    return true;
}

int main() {
    int n;
    cin >> n;

    long long Q[5][5][5] = {0};
    for (int i = 0; i < 5; i++) {
        for (int j = i + 1; j < 5; j++) {
            for (int k = j + 1; k < 5; k++) {
                Q[i][j][k] = ask(i, j, k);
            }
        }
    }

    long long v[5];
    int perm[5] = {0, 1, 2, 3, 4};
    do {
        if (solve_perm(perm, Q, v)) break;
    } while (next_permutation(perm, perm + 5));

    vector<long long> ans(n);
    for (int i = 0; i < 5; i++) ans[i] = v[i];

    int dup_idx = -1;
    long long dup_val = 0;
    for (int i = 0; i < 5; i++) {
        for (int j = i + 1; j < 5; j++) {
            if (v[i] == v[j]) {
                dup_idx = i;
                dup_val = v[i];
                break;
            }
        }
        if (dup_idx != -1) break;
    }

    if (dup_idx != -1) {
        for (int k = 5; k < n; k++) {
            long long q = ask(dup_idx, dup_idx, k);
            ans[k] = q - dup_val;
        }
    } else {
        vector<pair<long long, int>> anchors;
        for (int i = 0; i < 5; i++) anchors.push_back({v[i], i});
        sort(anchors.begin(), anchors.end());
        int s[5];
        for (int i = 0; i < 5; i++) s[i] = anchors[i].second;
        long long L1 = anchors[0].first;
        long long L2 = anchors[1].first;
        long long L4 = anchors[3].first;
        long long L5 = anchors[4].first;

        for (int k = 5; k < n; k++) {
            long long Q1 = ask(s[0], s[1], k);
            long long Q2 = ask(s[3], s[4], k);
            long long x = -1;
            if (Q1 == L1 + L2) {
                x = Q2 - L5;
            } else if (Q2 == L4 + L5) {
                x = Q1 - L1;
            } else {
                long long cand1 = Q1 - L1;
                if (cand1 > L2 && cand1 < L4) {
                    if (Q2 == cand1 + L5) x = cand1;
                } else if (cand1 > L5) {
                    if (Q2 == L4 + cand1) x = cand1;
                }
                if (x == -1) {
                    long long cand2 = Q1 - L2;
                    if (cand2 < L1) {
                        if (Q2 == cand2 + L5) x = cand2;
                    }
                }
            }
            ans[k] = x;
        }
    }

    cout << "!";
    for (int i = 0; i < n; i++) {
        cout << " " << ans[i];
    }
    cout << endl;
    return 0;
}
