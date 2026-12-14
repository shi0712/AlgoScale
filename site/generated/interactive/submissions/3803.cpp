#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    auto ask = [&](int p) -> int {
        cout << "? " << p << '\n' << flush;
        int r;
        cin >> r;
        if (r == -1) exit(0);
        return r;
    };

    auto aperiodic = [&](const vector<int>& v) -> bool {
        for (int d = 1; d < n; ++d) {
            bool same = true;
            for (int i = 0; i < n; ++i) {
                if (v[i] != v[(i + d) % n]) {
                    same = false;
                    break;
                }
            }
            if (same) return false;
        }
        return true;
    };

    // Move dial 1 through a full cycle to learn the occupied positions
    // of all other dials relative to dial 1's initial position.
    vector<int> otherSupport(n, 0);
    for (int d = 1; d <= n; ++d) {
        int r = ask(1);
        otherSupport[d % n] = (r == 1);
    }

    int chosenK = -1;
    vector<int> chosenU;

    auto findPositionForMarker = [&]() -> bool {
        for (int k = 0; k < n; ++k) {
            vector<int> u = otherSupport;
            u[k] = 1;
            if (aperiodic(u)) {
                chosenK = k;
                chosenU = move(u);
                return true;
            }
        }
        return false;
    };

    if (!findPositionForMarker()) {
        // Extremely defensive fallback: perturb another dial and remap.
        for (int tries = 0; tries < n * n && chosenK == -1; ++tries) {
            ask(2);
            fill(otherSupport.begin(), otherSupport.end(), 0);
            for (int d = 1; d <= n; ++d) {
                int r = ask(1);
                otherSupport[d % n] = (r == 1);
            }
            findPositionForMarker();
        }
    }

    // Dial 1 is currently at position 0. Move it to chosenK.
    for (int step = 0; step < chosenK; ++step) {
        ask(1);
    }

    vector<int> support = chosenU;
    vector<int> pos(n + 1, 0);
    pos[1] = chosenK;

    // Identify dials 2 through n-1 with full cycles, leaving the
    // configuration unchanged after each identification.
    for (int q = 2; q < n; ++q) {
        vector<int> resp(n + 1, 0);
        for (int d = 1; d <= n; ++d) {
            resp[d] = ask(q);
        }

        int found = -1;
        for (int a = 0; a < n; ++a) {
            if (!support[a]) continue;

            bool ok = true;
            for (int d = 1; d < n; ++d) {
                if (support[(a + d) % n] != resp[d]) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                found = a;
                break;
            }
        }

        if (found == -1) {
            // Should not happen when support is aperiodic.
            for (int a = 0; a < n && found == -1; ++a) {
                if (support[a]) found = a;
            }
        }

        pos[q] = found;
    }

    // Handle the last dial. If its position is already forced by support,
    // no query is needed. Otherwise stop probing as soon as it becomes unique.
    vector<int> processedSupport(n, 0);
    for (int i = 1; i < n; ++i) {
        processedSupport[pos[i]] = 1;
    }

    vector<int> missing;
    for (int c = 0; c < n; ++c) {
        if (support[c] && !processedSupport[c]) missing.push_back(c);
    }

    if (missing.size() == 1) {
        pos[n] = missing[0];
    } else {
        vector<int> candidates;
        for (int a = 0; a < n; ++a) {
            if (support[a]) candidates.push_back(a);
        }

        int d = 0;
        while (candidates.size() > 1 && d < n - 1) {
            ++d;
            int r = ask(n);

            vector<int> next;
            for (int a : candidates) {
                if (support[(a + d) % n] == r) {
                    next.push_back(a);
                }
            }
            candidates.swap(next);
        }

        int start = candidates.empty() ? 0 : candidates[0];
        pos[n] = (start + d) % n;
    }

    // Choose the common target position minimizing total remaining moves.
    long long bestCost = LLONG_MAX;
    int target = 0;

    for (int t = 0; t < n; ++t) {
        long long cost = 0;
        for (int i = 1; i <= n; ++i) {
            cost += (t - pos[i] + n) % n;
        }
        if (cost < bestCost) {
            bestCost = cost;
            target = t;
        }
    }

    // Move every dial to the chosen target.
    for (int i = 1; i <= n; ++i) {
        int dist = (target - pos[i] + n) % n;
        for (int step = 0; step < dist; ++step) {
            ask(i);
        }
    }

    cout << "!\n" << flush;
    return 0;
}
