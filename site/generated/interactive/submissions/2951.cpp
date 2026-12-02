#include <bits/stdc++.h>
using namespace std;

int N;
vector<vector<int>> dist;

int getDist(int i, int j) {
    if (i == j) return 0;
    if (dist[i][j] != -1) return dist[i][j];
    cout << "? " << i << " " << j << "\n";
    cout.flush();
    int x;
    cin >> x;
    if (x == -1) exit(0);
    dist[i][j] = dist[j][i] = x;
    return x;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cin >> N;
    dist.assign(N, vector<int>(N, -1));

    // Step 1: find one endpoint A of a diameter
    vector<int> d0(N, 0);
    for (int i = 1; i < N; ++i) {
        d0[i] = getDist(0, i);
    }
    int A = 0;
    int maxd = -1;
    for (int i = 1; i < N; ++i) {
        if (d0[i] > maxd) {
            maxd = d0[i];
            A = i;
        }
    }

    // Step 2: find the other endpoint B and distances from A
    vector<int> dA(N, -1);
    dA[A] = 0;
    for (int i = 0; i < N; ++i) {
        if (i != A) dA[i] = getDist(A, i);
    }
    int B = -1;
    maxd = -1;
    for (int i = 0; i < N; ++i) {
        if (i != A && dA[i] > maxd) {
            maxd = dA[i];
            B = i;
        }
    }
    int D = maxd;

    // Step 3: distances from B
    vector<int> dB(N, -1);
    dB[B] = 0;
    for (int i = 0; i < N; ++i) {
        if (i != B) dB[i] = getDist(B, i);
    }

    // Projection coordinate on the A-B path for every town
    vector<int> p(N, -1);
    p[A] = 0;
    p[B] = D;
    for (int i = 0; i < N; ++i) {
        if (i == A || i == B) continue;
        int val = dA[i] - dB[i] + D;
        p[i] = val / 2;
    }

    // Minimum possible eccentricity among internal nodes on A-B
    int R = INT_MAX;
    for (int i = 0; i < N; ++i) {
        if (i == A || i == B) continue;
        R = min(R, max(p[i], D - p[i]));
    }

    // Collect all internal nodes on A-B that achieve R (at most two)
    vector<int> cands;
    for (int i = 0; i < N; ++i) {
        if (i == A || i == B) continue;
        if (max(p[i], D - p[i]) == R) {
            bool found = false;
            for (int x : cands) if (x == p[i]) found = true;
            if (!found) cands.push_back(p[i]);
        }
    }

    int H = N / 2;

    for (int x : cands) {
        int cnt_less = 0, cnt_greater = 0;
        vector<int> S;
        for (int i = 0; i < N; ++i) {
            if (i == A) {
                cnt_less++;
            } else if (i == B) {
                cnt_greater++;
            } else {
                if (p[i] < x) cnt_less++;
                else if (p[i] > x) cnt_greater++;
                else S.push_back(i);
            }
        }

        int A_side = cnt_less;   // includes A
        int B_side = cnt_greater; // includes B
        bool balanced = true;
        if (A_side > H || B_side > H) balanced = false;

        // Check side branches attached exactly at this internal node.
        // If any child subtree has > H towns, it is unbalanced.
        if (balanced && (int)S.size() > H) {
            // Boyer-Moore majority vote over the equivalence classes
            // (two towns are in the same child subtree iff their distance
            //  is strictly less than the sum of their distances to x).
            int cand = -1;
            int count = 0;
            for (int leaf : S) {
                if (count == 0) {
                    cand = leaf;
                    count = 1;
                } else {
                    int hc = dA[cand] - x;
                    int hx = dA[leaf] - x;
                    int d = getDist(cand, leaf);
                    if (d < hc + hx) {
                        count++;
                    } else {
                        count--;
                    }
                }
            }
            int sz = 0;
            for (int y : S) {
                if (y == cand) {
                    sz++;
                    continue;
                }
                int hc = dA[cand] - x;
                int hy = dA[y] - x;
                int d = getDist(cand, y);
                if (d < hc + hy) sz++;
            }
            if (sz > H) balanced = false;
        }

        if (balanced) {
            cout << "! " << R << "\n";
            cout.flush();
            return 0;
        }
    }

    cout << "! " << -R << "\n";
    cout.flush();
    return 0;
}
