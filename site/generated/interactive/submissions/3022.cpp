#include <bits/stdc++.h>
using namespace std;

int N;
vector<vector<int>> memo;

int ask(int i, int j) {
    if (i == j) return 0;
    if (memo[i][j] != -1) return memo[i][j];
    cout << "? " << i << " " << j << endl;
    int d;
    cin >> d;
    memo[i][j] = memo[j][i] = d;
    return d;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> N;
    memo.assign(N, vector<int>(N, -1));
    for (int i = 0; i < N; ++i) memo[i][i] = 0;

    // First sweep: from town 0, find farthest town B.
    int B = -1, maxd = -1;
    for (int i = 1; i < N; ++i) {
        int d = ask(0, i);
        if (d > maxd) {
            maxd = d;
            B = i;
        }
    }

    // Second sweep: from B, find farthest town A.  A-B is a diameter.
    int A = -1;
    maxd = -1;
    for (int i = 0; i < N; ++i) {
        if (i == B) continue;
        int d = ask(B, i);
        if (d > maxd) {
            maxd = d;
            A = i;
        }
    }
    int D = maxd; // d(B, A)

    // Third sweep: from A, ensure all distances from A are known.
    for (int i = 0; i < N; ++i) {
        if (i == A) continue;
        ask(A, i);
    }

    // Projection coordinate of every leaf onto the diameter path A-B.
    vector<int> x(N);
    for (int i = 0; i < N; ++i) {
        int dA = ask(A, i);
        int dB = ask(B, i);
        x[i] = (D + dA - dB) / 2;
    }

    // Internal nodes on the diameter path appear exactly as distinct
    // projection coordinates of leaves other than the two endpoints.
    set<int> internal_x;
    for (int i = 0; i < N; ++i) {
        if (i != A && i != B) internal_x.insert(x[i]);
    }

    // R = min over internal nodes on the diameter path of max(x, D-x).
    int R = INT_MAX;
    vector<int> candidates;
    for (int xv : internal_x) {
        int r = max(xv, D - xv);
        if (r < R) {
            R = r;
            candidates.clear();
            candidates.push_back(xv);
        } else if (r == R) {
            candidates.push_back(xv);
        }
    }

    int K = N / 2;
    bool found = false;

    for (int xc : candidates) {
        int L_A = 0, L_B = 0;
        vector<int> S;
        for (int i = 0; i < N; ++i) {
            if (x[i] < xc) ++L_A;
            else if (x[i] > xc) ++L_B;
            else S.push_back(i);
        }

        bool balanced = true;
        if (L_A > K || L_B > K) {
            balanced = false;
        } else if ((int)S.size() <= K) {
            balanced = true;
        } else {
            // Boyer-Moore majority vote over the equivalence classes
            // (side branches at xc).  Any branch larger than K is a
            // strict majority of S, so it is found as a candidate.
            int m = (int)S.size();
            int cand = S[0];
            int cnt = 1;
            for (int i = 1; i < m; ++i) {
                int u = S[i];
                if (cnt == 0) {
                    cand = u;
                    cnt = 1;
                } else {
                    int dC_cand = ask(A, cand) - xc;
                    int dC_u = ask(A, u) - xc;
                    int duv = ask(cand, u);
                    if (duv < dC_cand + dC_u) ++cnt;
                    else --cnt;
                }
            }

            int actual = 1; // cand itself
            for (int v : S) {
                if (v == cand) continue;
                int dC_cand = ask(A, cand) - xc;
                int dC_v = ask(A, v) - xc;
                int duv = ask(cand, v);
                if (duv < dC_cand + dC_v) ++actual;
            }
            if (actual > K) balanced = false;
        }

        if (balanced) {
            found = true;
            break;
        }
    }

    int answer = found ? R : -R;
    cout << "! " << answer << endl;
    return 0;
}
