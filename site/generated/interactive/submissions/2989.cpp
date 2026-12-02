#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    cin >> n;

    if (n == 2) {
        cout << "! 1 2" << endl;
        return 0;
    }

    // Brute force for very small n
    if (n <= 6) {
        vector<vector<int>> subsets;
        for (int k = 2; k <= n - 1; ++k) {
            vector<int> inds(k);
            for (int i = 0; i < k; ++i) inds[i] = i;
            while (true) {
                vector<int> sub;
                for (int i = 0; i < k; ++i) sub.push_back(inds[i] + 1);
                subsets.push_back(sub);
                int i = k - 1;
                while (i >= 0 && inds[i] == n - k + i) --i;
                if (i < 0) break;
                inds[i]++;
                for (int j = i + 1; j < k; ++j) inds[j] = inds[j - 1] + 1;
            }
        }
        vector<int> ans_sub(subsets.size());
        for (int idx = 0; idx < (int)subsets.size(); ++idx) {
            auto &sub = subsets[idx];
            cout << "? " << sub.size();
            for (int x : sub) cout << " " << x;
            cout << endl;
            cin >> ans_sub[idx];
        }
        vector<int> perm(n);
        iota(perm.begin(), perm.end(), 1);
        do {
            if (perm[0] > n / 2) continue;
            bool ok = true;
            for (int idx = 0; idx < (int)subsets.size(); ++idx) {
                int sum = 0;
                for (int x : subsets[idx]) sum += perm[x - 1];
                int k = subsets[idx].size();
                if (sum % k == 0) {
                    if (ans_sub[idx] != 1) { ok = false; break; }
                } else {
                    if (ans_sub[idx] != 0) { ok = false; break; }
                }
            }
            if (ok) {
                cout << "!";
                for (int x : perm) cout << " " << x;
                cout << endl;
                return 0;
            }
        } while (next_permutation(perm.begin(), perm.end()));
        return 0;
    }

    int M = n - 3;
    long long total = 1LL * n * (n + 1) / 2;
    int total_mod = total % M;
    int m = n / 2;

    vector<int> val(n + 1, 0);
    vector<bool> known_val(n + 1, false);

    // Step 1: find positions of 1 and n using n-1 queries
    vector<int> pos_cand;
    for (int i = 1; i <= n; ++i) {
        cout << "? " << n - 1;
        for (int j = 1; j <= n; ++j) if (j != i) cout << " " << j;
        cout << endl;
        int ans;
        cin >> ans;
        if (ans == 1) pos_cand.push_back(i);
    }
    int A = pos_cand[0], B = pos_cand[1];

    // Step 2: explore c=2 graph from A to determine 1/n and find initial known values
    vector<int> partners_A;
    for (int j = 1; j <= n; ++j) {
        if (j == A) continue;
        cout << "? " << n - 2;
        for (int k = 1; k <= n; ++k) if (k != A && k != j) cout << " " << k;
        cout << endl;
        int ans;
        cin >> ans;
        if (ans == 1) partners_A.push_back(j);
    }

    int pos1, posn;
    if (partners_A.size() == 2) {
        // A = 1
        pos1 = A; posn = B;
        int X = partners_A[0], Y = partners_A[1];
        vector<int> partners_B;
        for (int j = 1; j <= n; ++j) {
            if (j == B) continue;
            cout << "? " << n - 2;
            for (int k = 1; k <= n; ++k) if (k != B && k != j) cout << " " << k;
            cout << endl;
            int ans;
            cin >> ans;
            if (ans == 1) partners_B.push_back(j);
        }
        int pos_m = partners_B[0];
        vector<int> partners_m;
        for (int j = 1; j <= n; ++j) {
            if (j == pos_m) continue;
            cout << "? " << n - 2;
            for (int k = 1; k <= n; ++k) if (k != pos_m && k != j) cout << " " << k;
            cout << endl;
            int ans;
            cin >> ans;
            if (ans == 1) partners_m.push_back(j);
        }
        int pos2 = -1;
        for (int j : partners_m) if (j != B) pos2 = j;
        int r = (total_mod - 2 - m) % M;
        if (r < 0) r += M;
        cout << "? " << n - 3;
        for (int k = 1; k <= n; ++k) if (k != X && k != pos2 && k != pos_m) cout << " " << k;
        cout << endl;
        int ans;
        cin >> ans;
        if (ans == 1) {
            val[X] = m + 1; val[Y] = 2 * m - 1;
        } else {
            val[X] = 2 * m - 1; val[Y] = m + 1;
        }
        val[pos1] = 1; val[posn] = 2 * m; val[pos_m] = m; val[pos2] = 2;
    } else {
        // A = n = 2m, B = 1
        posn = A; pos1 = B;
        int Z = partners_A[0];
        vector<int> partners_B;
        for (int j = 1; j <= n; ++j) {
            if (j == B) continue;
            cout << "? " << n - 2;
            for (int k = 1; k <= n; ++k) if (k != B && k != j) cout << " " << k;
            cout << endl;
            int ans;
            cin >> ans;
            if (ans == 1) partners_B.push_back(j);
        }
        int X = partners_B[0], Y = partners_B[1];
        vector<int> partners_m;
        for (int j = 1; j <= n; ++j) {
            if (j == Z) continue;
            cout << "? " << n - 2;
            for (int k = 1; k <= n; ++k) if (k != Z && k != j) cout << " " << k;
            cout << endl;
            int ans;
            cin >> ans;
            if (ans == 1) partners_m.push_back(j);
        }
        int pos2 = -1;
        for (int j : partners_m) if (j != A) pos2 = j;
        int r = (total_mod - 2 - m) % M;
        if (r < 0) r += M;
        cout << "? " << n - 3;
        for (int k = 1; k <= n; ++k) if (k != X && k != pos2 && k != Z) cout << " " << k;
        cout << endl;
        int ans;
        cin >> ans;
        if (ans == 1) {
            val[X] = m + 1; val[Y] = 2 * m - 1;
        } else {
            val[X] = 2 * m - 1; val[Y] = m + 1;
        }
        val[pos1] = 1; val[posn] = 2 * m; val[Z] = m; val[pos2] = 2;
    }

    for (int i = 1; i <= n; ++i) {
        if (val[i] != 0) known_val[val[i]] = true;
    }

    vector<int> known_positions;
    vector<int> unassigned;
    for (int i = 1; i <= n; ++i) {
        if (val[i] == 0) unassigned.push_back(i);
        else known_positions.push_back(i);
    }

    // BFS to assign all remaining positions using n-3 queries
    while (!unassigned.empty()) {
        vector<int> newly_assigned;
        for (int i : unassigned) {
            bool found = false;
            for (int a : known_positions) {
                for (int b : known_positions) {
                    if (a == b) continue;
                    int va = val[a], vb = val[b];
                    int r = (total_mod - va - vb) % M;
                    if (r < 0) r += M;
                    if (r == 0) r = M;
                    if (known_val[r]) continue;

                    cout << "? " << n - 3;
                    for (int k = 1; k <= n; ++k)
                        if (k != i && k != a && k != b) cout << " " << k;
                    cout << endl;
                    int ans;
                    cin >> ans;
                    if (ans == 1) {
                        if (r > 3) {
                            val[i] = r;
                            known_val[r] = true;
                            found = true;
                            break;
                        } else {
                            int cand1 = r;
                            int cand2 = (r + M <= n) ? r + M : -1;
                            if (cand2 != -1) {
                                if (known_val[cand2]) {
                                    val[i] = cand1; known_val[cand1] = true; found = true; break;
                                } else if (known_val[cand1]) {
                                    val[i] = cand2; known_val[cand2] = true; found = true; break;
                                }
                            } else {
                                val[i] = cand1; known_val[cand1] = true; found = true; break;
                            }
                        }
                    }
                }
                if (found) break;
            }
            if (found) newly_assigned.push_back(i);
        }
        if (newly_assigned.empty()) break; // safety, should not happen
        for (int i : newly_assigned) {
            unassigned.erase(remove(unassigned.begin(), unassigned.end(), i), unassigned.end());
            known_positions.push_back(i);
        }
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) cout << " " << val[i];
    cout << endl;
    return 0;
}
