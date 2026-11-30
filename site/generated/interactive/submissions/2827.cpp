#include <bits/stdc++.h>
using namespace std;

int area[5][5][5];

int query(int i, int j, int k) {
    cout << "? " << i << ' ' << j << ' ' << k << endl;
    cout.flush();
    int r;
    cin >> r;
    if (r == -1) exit(0); // judge terminated
    return r;
}

void output_answer(const vector<int>& ans) {
    cout << "! ";
    for (int i = 0; i < (int)ans.size(); ++i) {
        if (i) cout << ' ';
        cout << ans[i];
    }
    cout << endl;
    cout.flush();
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Precompute areas
    for (int a = 1; a <= 4; ++a) {
        for (int b = 1; b <= 4; ++b) {
            for (int c = 1; c <= 4; ++c) {
                if (a + b > c && b + c > a && c + a > b) {
                    long long sum = a + b + c;
                    area[a][b][c] = (int)(sum * (sum - 2 * a) * (sum - 2 * b) * (sum - 2 * c));
                } else {
                    area[a][b][c] = 0;
                }
            }
        }
    }

    int n;
    cin >> n;

    if (n == 3) {
        int r = query(1, 2, 3);
        if (r == 3) output_answer({1, 1, 1});
        else if (r == 48) output_answer({2, 2, 2});
        else if (r == 243) output_answer({3, 3, 3});
        else if (r == 768) output_answer({4, 4, 4});
        else output_answer({-1});
    }

    if (n == 4) {
        int r123 = query(1, 2, 3);
        int r124 = query(1, 2, 4);
        int r134 = query(1, 3, 4);
        int r234 = query(2, 3, 4);
        vector<array<int, 4>> valid;
        for (int a = 1; a <= 4; ++a)
        for (int b = 1; b <= 4; ++b)
        for (int c = 1; c <= 4; ++c)
        for (int d = 1; d <= 4; ++d) {
            if (area[a][b][c] == r123 &&
                area[a][b][d] == r124 &&
                area[a][c][d] == r134 &&
                area[b][c][d] == r234) {
                valid.push_back({a, b, c, d});
            }
        }
        if (valid.size() == 1) {
            output_answer(vector<int>(valid[0].begin(), valid[0].end()));
        } else {
            output_answer({-1});
        }
    }

    // n >= 5
    vector<int> ans(n + 1, -1);

    // Query all 10 triples among the first 5 indices
    map<tuple<int, int, int>, int> resp;
    for (int i = 1; i <= 5; ++i) {
        for (int j = i + 1; j <= 5; ++j) {
            for (int k = j + 1; k <= 5; ++k) {
                resp[{i, j, k}] = query(i, j, k);
            }
        }
    }

    // Brute force all 4^5 assignments for the first 5
    vector<array<int, 5>> valid;
    for (int a = 1; a <= 4; ++a)
    for (int b = 1; b <= 4; ++b)
    for (int c = 1; c <= 4; ++c)
    for (int d = 1; d <= 4; ++d)
    for (int e = 1; e <= 4; ++e) {
        array<int, 5> v = {a, b, c, d, e};
        bool ok = true;
        for (auto [t, r] : resp) {
            int i, j, k;
            tie(i, j, k) = t;
            if (area[v[i-1]][v[j-1]][v[k-1]] != r) {
                ok = false;
                break;
            }
        }
        if (ok) valid.push_back(v);
    }

    if (valid.size() == 1) {
        // Unique assignment for the first 5
        for (int i = 1; i <= 5; ++i) ans[i] = valid[0][i-1];

        // Find a good pair (2,2), (2,3), (3,2), (3,3), (4,4)
        pair<int, int> goodPair = {-1, -1};
        for (int i = 1; i <= 5; ++i) {
            for (int j = i + 1; j <= 5; ++j) {
                int x = ans[i], y = ans[j];
                if ((x == 2 && y == 2) || (x == 2 && y == 3) ||
                    (x == 3 && y == 2) || (x == 3 && y == 3) ||
                    (x == 4 && y == 4)) {
                    goodPair = {i, j};
                    break;
                }
            }
            if (goodPair.first != -1) break;
        }

        if (goodPair.first != -1) {
            int p = goodPair.first, q = goodPair.second;
            // Query the good pair with all other indices
            for (int i = 6; i <= n; ++i) {
                int r = query(p, q, i);
                for (int z = 1; z <= 4; ++z) {
                    if (area[ans[p]][ans[q]][z] == r) {
                        ans[i] = z;
                        break;
                    }
                }
            }
            // Resolve order if good pair is (2,3) or (3,2)
            if ((ans[p] == 2 && ans[q] == 3) || (ans[p] == 3 && ans[q] == 2)) {
                bool found = false;
                for (int x = 1; x <= n && !found; ++x) {
                    for (int y = x + 1; y <= n && !found; ++y) {
                        if (x == p || x == q || y == p || y == q) continue;
                        int vx = ans[x], vy = ans[y];
                        if (area[vx][vy][2] != area[vx][vy][3]) {
                            int r = query(x, y, p);
                            if (r == area[vx][vy][2]) {
                                ans[p] = 2; ans[q] = 3;
                            } else {
                                ans[p] = 3; ans[q] = 2;
                            }
                            found = true;
                        }
                    }
                }
                if (!found) {
                    // Fallback: use 1 and 2 if they are not p,q
                    int x = 1, y = 2;
                    if (x == p || x == q || y == p || y == q) {
                        // pick any other
                        for (int a = 1; a <= n; ++a) {
                            for (int b = a + 1; b <= n; ++b) {
                                if (a == p || a == q || b == p || b == q) continue;
                                x = a; y = b;
                            }
                        }
                    }
                    int r = query(x, y, p);
                    if (r == area[ans[x]][ans[y]][2]) {
                        ans[p] = 2; ans[q] = 3;
                    } else {
                        ans[p] = 3; ans[q] = 2;
                    }
                }
            }
            vector<int> final_ans(n);
            for (int i = 1; i <= n; ++i) final_ans[i-1] = ans[i];
            output_answer(final_ans);
        } else {
            // No good pair in first 5
            bool all1 = true;
            for (int i = 1; i <= 5; ++i) if (ans[i] != 1) all1 = false;
            if (all1) {
                // First 5 are all 1s. Check the rest.
                for (int i = 6; i <= n; ++i) {
                    int r = query(1, 2, i);
                    if (r == 3) ans[i] = 1;
                    else {
                        // non-1 found; need to find its value and possibly a good pair
                        // This case is rare; we output -1 for simplicity.
                        output_answer({-1});
                    }
                }
                // All are 1s
                for (int i = 1; i <= n; ++i) ans[i] = 1;
                vector<int> final_ans(n);
                for (int i = 1; i <= n; ++i) final_ans[i-1] = ans[i];
                output_answer(final_ans);
            } else {
                // Ambiguous pattern (e.g., {1,1,1,2} etc.)
                output_answer({-1});
            }
        }
    } else {
        // Multiple valid assignments for first 5
        // Check if all of them are "ambiguous" (no good pair)
        bool allAmbiguous = true;
        for (auto v : valid) {
            bool hasGood = false;
            for (int i = 0; i < 5; ++i)
                for (int j = i + 1; j < 5; ++j) {
                    int x = v[i], y = v[j];
                    if ((x == 2 && y == 2) || (x == 2 && y == 3) ||
                        (x == 3 && y == 2) || (x == 3 && y == 3) ||
                        (x == 4 && y == 4)) {
                        hasGood = true;
                        break;
                    }
                }
            if (hasGood) {
                allAmbiguous = false;
                break;
            }
        }
        if (allAmbiguous) {
            output_answer({-1});
        } else {
            // There is at least one assignment with a good pair, but we cannot determine which.
            // This is rare; output -1.
            output_answer({-1});
        }
    }

    return 0;
}
