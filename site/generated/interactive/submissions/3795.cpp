#include <bits/stdc++.h>
using namespace std;

struct Component {
    bool active = true;
    vector<int> side[2];
};

int N, M;
int remainingM;
vector<Component> comps;
vector<int> foundFake;
mt19937 rng;

int totalSize(int id) {
    return (int)comps[id].side[0].size() + (int)comps[id].side[1].size();
}

int s0Size(int id) {
    return (int)comps[id].side[0].size();
}

int s1Size(int id) {
    return (int)comps[id].side[1].size();
}

bool isMixed(int id) {
    return comps[id].active &&
           !comps[id].side[0].empty() &&
           !comps[id].side[1].empty();
}

void checkForced(int id) {
    if (!comps[id].active) return;

    int a = s0Size(id);
    int b = s1Size(id);

    if (a > remainingM || b > remainingM) {
        if (a > remainingM && b > remainingM) {
            // Impossible under a consistent judge.
            exit(0);
        }

        if (a > remainingM) {
            // Side 0 cannot be counterfeit, so side 1 is counterfeit.
            for (int x : comps[id].side[1]) foundFake.push_back(x);
            remainingM -= b;
        } else {
            // Side 1 cannot be counterfeit, so side 0 is counterfeit.
            for (int x : comps[id].side[0]) foundFake.push_back(x);
            remainingM -= a;
        }

        comps[id].active = false;

        if (remainingM < 0) {
            exit(0);
        }
    }
}

void normalize() {
    bool changed = true;
    while (changed && remainingM > 0) {
        changed = false;
        for (int i = 0; i < N; ++i) {
            if (!comps[i].active) continue;

            int a = s0Size(i);
            int b = s1Size(i);

            if (a > remainingM || b > remainingM) {
                checkForced(i);
                changed = true;
                if (remainingM < 0) exit(0);
                if (remainingM == 0) return;
            }
        }
    }
}

int freshId(int exclude = -1) {
    for (int i = 0; i < N; ++i) {
        if (i == exclude) continue;
        if (comps[i].active && totalSize(i) == 1) return i;
    }
    return -1;
}

int countFresh() {
    int result = 0;
    for (int i = 0; i < N; ++i) {
        if (comps[i].active && totalSize(i) == 1) ++result;
    }
    return result;
}

// Merges component ib into ia by querying one representative from each.
void mergeComponents(int ia, int ib) {
    int pa = !comps[ia].side[0].empty() ? 0 : 1;
    int pb = !comps[ib].side[0].empty() ? 0 : 1;

    int x = comps[ia].side[pa][0];
    int y = comps[ib].side[pb][0];

    cout << "? " << x << ' ' << y << '\n' << flush;

    int response;
    cin >> response;
    if (response == -1) {
        exit(0);
    }

    int shift = pa ^ pb ^ response;

    for (int coin : comps[ib].side[0]) {
        comps[ia].side[shift].push_back(coin);
    }
    for (int coin : comps[ib].side[1]) {
        comps[ia].side[shift ^ 1].push_back(coin);
    }

    comps[ib].active = false;
    comps[ib].side[0].clear();
    comps[ib].side[1].clear();

    checkForced(ia);
    normalize();
}

// Grows a mixed component until one of its sides is known to be genuine.
void resolveMixed(int id) {
    if (!comps[id].active) return;

    while (comps[id].active &&
           s0Size(id) <= remainingM &&
           s1Size(id) <= remainingM) {

        int best = -1;
        int bestSize = -1;

        for (int j = 0; j < N; ++j) {
            if (j == id || !comps[j].active) continue;
            int sz = totalSize(j);
            if (sz > bestSize) {
                bestSize = sz;
                best = j;
            }
        }

        if (best == -1) {
            exit(0);
        }

        mergeComponents(id, best);
    }

    normalize();
}

// Builds a block from fresh singletons. Returns component id if it remains active.
// Returns -2 if remainingM changed during the construction, -1 if discarded.
int buildBlock(int targetSize) {
    if (targetSize <= 0) return -1;

    int id = freshId();
    if (id == -1) return -1;

    while (comps[id].active && totalSize(id) < targetSize) {
        int other = freshId(id);
        if (other == -1) break;

        int oldM = remainingM;
        mergeComponents(id, other);

        if (remainingM != oldM) return -2;

        if (!comps[id].active) return -1;

        if (isMixed(id)) {
            resolveMixed(id);
            return -2;
        }
    }

    if (comps[id].active && isMixed(id)) {
        resolveMixed(id);
        return -2;
    }

    return comps[id].active ? id : -1;
}

int chooseBlockSize(int m) {
    int d = 2;
    while (m % d == 0) ++d;
    return d;
}

int countWays() {
    if (remainingM == 0) return 1;

    vector<int> dp(remainingM + 1, 0);
    dp[0] = 1;

    for (int i = 0; i < N; ++i) {
        if (!comps[i].active) continue;

        int a = s0Size(i);
        int b = s1Size(i);

        vector<int> ndp(remainingM + 1, 0);
        for (int t = 0; t <= remainingM; ++t) {
            if (dp[t] == 0) continue;

            if (t + a <= remainingM) {
                ndp[t + a] = min(2, ndp[t + a] + dp[t]);
            }
            if (t + b <= remainingM) {
                ndp[t + b] = min(2, ndp[t + b] + dp[t]);
            }
        }
        dp.swap(ndp);
    }

    return dp[remainingM];
}

bool uniqueAssignment() {
    return countWays() == 1;
}

// Builds one adaptive partition phase using the current remaining count.
// Returns false if remainingM changed during the phase.
bool runPhase() {
    int startM = remainingM;
    int fresh = countFresh();
    if (fresh == 0 || remainingM == 0) return true;

    int d = chooseBlockSize(remainingM);
    int special = -1;

    if (fresh >= remainingM) {
        int id = buildBlock(remainingM);
        if (remainingM != startM) return false;
        if (id >= 0) special = id;
    }

    if (special != -1) {
        fresh = countFresh();
        int remainder = fresh % d;

        if (remainder > 0) {
            int leftBlock = buildBlock(remainder);
            if (remainingM != startM) return false;

            if (leftBlock >= 0) {
                int oldM = remainingM;
                mergeComponents(special, leftBlock);
                if (remainingM != oldM) return false;

                if (comps[special].active && isMixed(special)) {
                    resolveMixed(special);
                    return remainingM == startM;
                }
            }
        }
    }

    while (countFresh() >= d) {
        int id = buildBlock(d);
        (void)id;
        if (remainingM != startM) return false;
    }

    return remainingM == startM;
}

// Performs one comparison to reduce non-uniqueness.
// Returns true if remainingM changed.
bool repairStep() {
    for (int i = 0; i < N; ++i) {
        if (comps[i].active && isMixed(i)) {
            int oldM = remainingM;
            resolveMixed(i);
            return remainingM != oldM;
        }
    }

    vector<int> active;
    for (int i = 0; i < N; ++i) {
        if (comps[i].active) active.push_back(i);
    }

    if (active.size() < 2) {
        exit(0);
    }

    int bestI = -1, bestJ = -1;
    int bestExceed = INT_MAX;

    // First prefer a pair that immediately exceeds remainingM.
    for (int x = 0; x < (int)active.size(); ++x) {
        for (int y = x + 1; y < (int)active.size(); ++y) {
            int sum = totalSize(active[x]) + totalSize(active[y]);
            if (sum > remainingM && sum < bestExceed) {
                bestExceed = sum;
                bestI = active[x];
                bestJ = active[y];
            }
        }
    }

    // Otherwise merge the two largest components.
    if (bestI == -1) {
        sort(active.begin(), active.end(), [&](int a, int b) {
            return totalSize(a) > totalSize(b);
        });
        bestI = active[0];
        bestJ = active[1];
    }

    int oldM = remainingM;
    mergeComponents(bestI, bestJ);

    if (comps[bestI].active && isMixed(bestI)) {
        resolveMixed(bestI);
    }

    return remainingM != oldM;
}

void outputAnswer() {
    vector<int> answer = foundFake;

    if (remainingM > 0) {
        vector<int> ids;
        for (int i = 0; i < N; ++i) {
            if (comps[i].active) ids.push_back(i);
        }

        int C = (int)ids.size();
        vector<vector<unsigned char>> pref(C + 1,
                                           vector<unsigned char>(remainingM + 1, 0));
        pref[0][0] = 1;

        for (int i = 1; i <= C; ++i) {
            int id = ids[i - 1];
            int a = s0Size(id);
            int b = s1Size(id);

            for (int t = 0; t <= remainingM; ++t) {
                int ways = 0;
                if (t >= a && pref[i - 1][t - a]) {
                    ways += pref[i - 1][t - a];
                }
                if (t >= b && pref[i - 1][t - b]) {
                    ways += pref[i - 1][t - b];
                }
                pref[i][t] = (unsigned char)min(2, ways);
            }
        }

        int t = remainingM;
        for (int i = C; i >= 1; --i) {
            int id = ids[i - 1];
            int a = s0Size(id);
            int b = s1Size(id);

            bool canChoose0 = (t >= a && pref[i - 1][t - a] > 0);
            bool canChoose1 = (t >= b && pref[i - 1][t - b] > 0);

            int chosenSide;
            if (canChoose0 && !canChoose1) {
                chosenSide = 0;
                t -= a;
            } else if (canChoose1 && !canChoose0) {
                chosenSide = 1;
                t -= b;
            } else {
                // Since the assignment is unique, this should not occur.
                exit(0);
            }

            for (int coin : comps[id].side[chosenSide]) {
                answer.push_back(coin);
            }
        }
    }

    cout << '!';
    for (int x : answer) {
        cout << ' ' << x;
    }
    cout << '\n' << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N >> M)) return 0;

    remainingM = M;
    foundFake.reserve(M);

    vector<int> coins(N);
    iota(coins.begin(), coins.end(), 1);

    unsigned long long seed =
        chrono::high_resolution_clock::now().time_since_epoch().count();
    rng.seed(seed);
    shuffle(coins.begin(), coins.end(), rng);

    comps.resize(N);
    for (int i = 0; i < N; ++i) {
        comps[i].active = true;
        comps[i].side[0].push_back(coins[i]);
    }

    bool buildMode = true;

    while (true) {
        normalize();

        if (remainingM == 0) break;
        if (uniqueAssignment()) break;

        if (buildMode && countFresh() > 0) {
            bool completed = runPhase();
            if (!completed) {
                buildMode = true;
                continue;
            }
            buildMode = false;
            continue;
        }

        bool changedM = repairStep();
        if (changedM && countFresh() > 0) {
            buildMode = true;
        }
    }

    outputAnswer();
    return 0;
}
