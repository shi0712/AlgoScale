#include <bits/stdc++.h>
using namespace std;

int n;
int current_k;

int move_wheel(int i, int j) {
    printf("%d %d\n", i, j);
    fflush(stdout);
    if (scanf("%d", &current_k) != 1) exit(0);
    if (current_k == 1) exit(0);
    return current_k;
}

// Learn the current set of positions that no wheel displays.
set<int> learn_G() {
    vector<int> ks(n);
    ks[0] = current_k;

    // Rotate wheel 1 through all n positions.
    for (int s = 1; s < n; ++s) {
        move_wheel(1, 1);
        ks[s] = current_k;
    }
    // Return wheel 1 to position 0.
    move_wheel(1, 1);

    int min_k = *min_element(ks.begin(), ks.end());
    set<int> Qset;
    for (int s = 0; s < n; ++s) {
        if (ks[s] == min_k) Qset.insert(s);
    }

    set<int> G;
    for (int s = 0; s < n; ++s) {
        if (Qset.find(s) == Qset.end() && s != 0) {
            G.insert(s);
        }
    }
    return G;
}

// Smallest positive shift that leaves G invariant.  n means "no nontrivial period".
int period(const set<int>& G) {
    if (G.empty()) return n;
    for (int d = 1; d < n; ++d) {
        bool ok = true;
        for (int x : G) {
            if (G.find((x + d) % n) == G.end()) {
                ok = false;
                break;
            }
        }
        if (ok) return n / d;
    }
    return 1;
}

int main() {
    if (scanf("%d", &n) != 1) return 0;
    if (scanf("%d", &current_k) != 1) return 0;
    if (current_k == 1) return 0;

    set<int> unaligned;
    for (int i = 2; i <= n; ++i) unaligned.insert(i);

    set<int> G = learn_G();

    while (true) {
        int d = period(G);

        if (d == 1) {
            // The free-position pattern has trivial stabilizer, so one full
            // rotation of a wheel determines its exact position.
            if (unaligned.empty()) break;
            int i = *unaligned.begin();

            vector<int> ks(n);
            ks[0] = current_k;
            for (int s = 1; s < n; ++s) {
                move_wheel(i, 1);
                ks[s] = current_k;
            }

            bool is_dup = false;
            for (int s = 1; s < n; ++s) {
                if (ks[s] == ks[0] + 1) {
                    is_dup = true;
                    break;
                }
            }

            set<int> S;
            if (is_dup) {
                for (int s = 1; s < n; ++s) {
                    if (ks[s] == ks[0] + 1) S.insert(s);
                }
            } else {
                for (int s = 1; s < n; ++s) {
                    if (ks[s] == ks[0]) S.insert(s);
                }
            }

            // Find the unique q_i such that S = G - q_i.
            // Start with candidates from one element of S, then filter
            // using all other elements of S.
            int s0 = *S.begin();
            set<int> cand;
            for (int g : G) cand.insert((g - s0 + n) % n);
            for (int s : S) {
                set<int> nxt;
                for (int q : cand) {
                    if (G.find((q + s) % n) != G.end()) nxt.insert(q);
                }
                cand = nxt;
            }
            int q_i = *cand.begin();

            // After n-1 forward moves the wheel is at q_i - 1.
            // Move it from there to position 0.
            int rot = (1 - q_i + n) % n;
            if (rot != 0) move_wheel(i, rot);

            unaligned.erase(i);
            if (!is_dup) G.insert(q_i);
        } else {
            // Break the period by moving one unaligned wheel one step.
            int i = *unaligned.begin();
            move_wheel(i, 1);
            G = learn_G();
        }
    }

    return 0;
}
