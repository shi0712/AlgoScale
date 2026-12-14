#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "!\n";
        cout << 1 << '\n';
        cout << 0 << '\n';
        cout.flush();
        return 0;
    }

    auto ask = [&](int i, int j) -> int {
        cout << "? " << i << ' ' << j << '\n';
        cout.flush();
        int ans;
        if (!(cin >> ans)) exit(0);
        if (ans == -1) exit(0);
        return ans;
    };

    int LIM = 1;
    while (LIM < n) LIM <<= 1;

    vector<int> y(n);
    bool powerOfTwo = ((n & (n - 1)) == 0);

    if (powerOfTwo) {
        vector<char> seen(n, false);
        for (int i = 0; i < n - 1; ++i) {
            y[i] = ask(i, 0);
            if (0 <= y[i] && y[i] < n) seen[y[i]] = true;
        }
        int missing = -1;
        for (int v = 0; v < n; ++v) {
            if (!seen[v]) {
                missing = v;
                break;
            }
        }
        y[n - 1] = missing;
    } else {
        for (int i = 0; i < n; ++i) {
            y[i] = ask(i, 0);
        }
    }

    int H = n & -n;

    // Valid candidates for c = b_0.
    vector<int> validCandidates;
    for (int c = 0; c < n; ++c) {
        if (y[c] != c) continue;

        bool ok = true;
        for (int i = 0; i < n; ++i) {
            if ((y[i] ^ c) >= n) {
                ok = false;
                break;
            }
        }
        if (ok) validCandidates.push_back(c);
    }

    // Translations preserving [0, n-1].
    // Find all k such that y commutes with XOR by k.
    vector<int> Klist;
    for (int k = 0; k < H; ++k) {
        bool ok = true;
        for (int i = 0; i < n; ++i) {
            int ni = i ^ k;
            if (y[ni] != (y[i] ^ k)) {
                ok = false;
                break;
            }
        }
        if (ok) Klist.push_back(k);
    }

    int classSize = (int)Klist.size();

    // Merge candidates equivalent modulo K.
    vector<int> reps;
    vector<char> seenCanon(n, false);
    for (int c : validCandidates) {
        int canon = c;
        for (int k : Klist) {
            canon = min(canon, c ^ k);
        }
        if (!seenCanon[canon]) {
            seenCanon[canon] = true;
            reps.push_back(c);
        }
    }

    // Inverse positions of y values.
    vector<int> invY(LIM, -1);
    for (int i = 0; i < n; ++i) {
        if (0 <= y[i] && y[i] < LIM) invY[y[i]] = i;
    }

    auto predict = [&](int c, int j) -> int {
        // Query (0, j): p_0 XOR b_j
        int p0 = y[0] ^ c;
        int x = j ^ c;
        int bj = invY[x];
        return p0 ^ bj;
    };

    vector<char> done(n, false);
    done[0] = true;

    vector<int> freq(LIM, 0);
    vector<int> touched;
    touched.reserve(n);

    auto filterReps = [&](int j, int observed) {
        vector<int> nextReps;
        nextReps.reserve(reps.size());
        for (int c : reps) {
            if (predict(c, j) == observed) {
                nextReps.push_back(c);
            }
        }
        reps.swap(nextReps);
    };

    while (reps.size() > 1) {
        int m = (int)reps.size();

        // Find a query minimizing the largest possible remaining class.
        int bestJ = -1;
        int bestMax = m + 1;
        int bestDistinct = -1;

        for (int j = 1; j < n; ++j) {
            if (done[j]) continue;

            touched.clear();
            int mx = 0;

            for (int c : reps) {
                int r = predict(c, j);
                if (r < 0 || r >= LIM) continue;
                if (freq[r] == 0) touched.push_back(r);
                ++freq[r];
                if (freq[r] > mx) mx = freq[r];
            }

            int distinct = (int)touched.size();

            for (int r : touched) freq[r] = 0;

            if (mx < bestMax || (mx == bestMax && distinct > bestDistinct)) {
                bestMax = mx;
                bestDistinct = distinct;
                bestJ = j;
            }
        }

        if (bestJ == -1 || bestMax == m) {
            // Should only happen if all remaining representatives are equivalent.
            break;
        }

        // If this query can substantially reduce the worst-case number of
        // candidates, use it immediately.
        if (bestMax * 4 <= 3 * m) {
            done[bestJ] = true;
            int observed = ask(0, bestJ);
            filterReps(bestJ, observed);
            continue;
        }

        // Sparse regime: scan columns sequentially, skipping useless ones.
        int startM = (int)reps.size();
        int pos = 1;

        while (reps.size() > 1 && (int)reps.size() > startM / 2) {
            bool found = false;

            while (pos < n) {
                int j = pos++;
                if (done[j]) continue;

                int firstPred = predict(reps[0], j);
                bool distinguishable = false;

                for (size_t t = 1; t < reps.size(); ++t) {
                    if (predict(reps[t], j) != firstPred) {
                        distinguishable = true;
                        break;
                    }
                }

                if (!distinguishable) {
                    done[j] = true;
                    continue;
                }

                done[j] = true;
                int observed = ask(0, j);
                filterReps(j, observed);
                found = true;
                break;
            }

            if (!found) break;
        }
    }

    int chosenC = reps.empty() ? validCandidates[0] : reps[0];

    vector<int> p(n);
    for (int i = 0; i < n; ++i) {
        p[i] = y[i] ^ chosenC;
    }

    cout << "!\n";
    cout << classSize << '\n';
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << p[i];
    }
    cout << '\n';
    cout.flush();

    return 0;
}
