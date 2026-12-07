#include <bits/stdc++.h>
using namespace std;

int n;
vector<int> grp;
bool solvedAll = false;

int ask(int p) {
    cout << "? " << p + 1 << '\n' << flush;
    int r;
    if (!(cin >> r)) exit(0);
    if (r == -1) exit(0);
    return r;
}

void moveDial(int p, int steps) {
    while (steps-- > 0) ask(p);
}

void moveGroup(int steps) {
    for (int p : grp) moveDial(p, steps);
}

void solveUnique(int x, const vector<int>& occ, const vector<int>& D,
                 int pos, const vector<int>& emptyVals) {
    int fillPos = -1;
    int emptyPos = -1;

    if (emptyVals.size() == 1) {
        emptyPos = emptyVals[0];
    } else {
        double bestValue = 1e100;
        for (int i = 0; i < 2; ++i) {
            int a = emptyVals[i];
            int e = emptyVals[1 - i];
            int immediate = (a - pos + n) % n;

            double sum = immediate;
            for (int d : D) {
                int t = (e - d + n) % n;
                int costA = (n - t) + (d - a + n) % n;
                int costB = (int(grp.size()) - 1) * t + (e - a + n) % n;
                sum += min(costA, costB);
            }
            double value = sum / double(D.size());
            if (value < bestValue) {
                bestValue = value;
                fillPos = a;
                emptyPos = e;
            }
        }
        moveDial(x, (fillPos - pos + n) % n);
        pos = fillPos;
    }

    int t = 0;
    while (true) {
        int r = ask(grp[0]);
        ++t;
        if (r == 0) break;
    }

    int groupPos = (emptyPos - t + n) % n;
    int costA = (n - t) + (groupPos - pos + n) % n;
    int costB = (int(grp.size()) - 1) * t + (emptyPos - pos + n) % n;

    if (costA <= costB) {
        moveDial(grp[0], n - t);
        moveDial(x, (groupPos - pos + n) % n);
    } else {
        for (int i = 1; i < (int)grp.size(); ++i) {
            moveDial(grp[i], t);
        }
        moveDial(x, (emptyPos - pos + n) % n);
    }

    grp.push_back(x);
}

void solveCandidate(int x, const vector<int>& occ, vector<int> D, int pos) {
    int shift = 0;

    while (D.size() > 1) {
        vector<char> tested(n, 0);
        int skip = (!occ[pos] ? pos : -1);
        int testedCount = 0;

        for (int v = 0; v < n; ++v) {
            if (!occ[v] && v != skip) {
                tested[v] = 1;
                ++testedCount;
            }
        }

        bool fullCycle = false;
        int moveCost;
        if (testedCount == 0) {
            tested[skip] = 1;
            fullCycle = true;
            moveCost = n;
        } else {
            moveCost = n - 1;
        }

        int bestS = -1;
        int bestCnt = INT_MAX;
        int bestDelta = INT_MAX;
        double bestScore = 1e100;
        int m = (int)grp.size();

        for (int s = 0; s < n; ++s) {
            int cnt = 0;
            for (int d : D) {
                if (!tested[(d + s) % n]) ++cnt;
            }
            if (cnt >= (int)D.size()) continue;

            int delta = (s - shift + n) % n;
            double expectedRemaining =
                double(cnt) * double(cnt) / double(D.size());
            double score = double(m) * delta + moveCost
                         + expectedRemaining * (m + 8.0)
                         + cnt * 1e-7;

            if (bestS == -1 || score < bestScore - 1e-9 ||
                (fabs(score - bestScore) <= 1e-9 &&
                 (cnt < bestCnt ||
                  (cnt == bestCnt && delta < bestDelta)))) {
                bestScore = score;
                bestS = s;
                bestCnt = cnt;
                bestDelta = delta;
            }
        }

        if (bestS == -1) {
            for (int s = 0; s < n; ++s) {
                int cnt = 0;
                for (int d : D) {
                    if (!tested[(d + s) % n]) ++cnt;
                }
                if (cnt < (int)D.size()) {
                    bestS = s;
                    break;
                }
            }
        }

        int delta = (bestS - shift + n) % n;
        moveGroup(delta);
        shift = bestS;

        bool hit = false;
        if (fullCycle) {
            for (int i = 1; i <= n; ++i) {
                pos = (pos + 1) % n;
                int r = ask(x);
                if (i == n && r == 1) hit = true;
            }
        } else {
            for (int i = 1; i < n; ++i) {
                pos = (pos + 1) % n;
                int r = ask(x);
                if (tested[pos] && r == 1) {
                    hit = true;
                    break;
                }
            }
        }

        if (hit) {
            grp.push_back(x);
            return;
        }

        vector<int> nextD;
        for (int d : D) {
            if (!tested[(d + shift) % n]) nextD.push_back(d);
        }
        D.swap(nextD);
    }

    int target = (D[0] + shift) % n;
    moveDial(x, (target - pos + n) % n);
    grp.push_back(x);
}

void processDial(int x) {
    if ((int)grp.size() == n - 1) {
        while (ask(x) != 1) {}
        grp.push_back(x);
        return;
    }

    vector<int> occ(n, 0);
    int pos = 0;
    int ones = 0;

    for (int t = 1; t < n; ++t) {
        int r = ask(x);
        pos = t;
        if (r == 1) {
            occ[t] = 1;
            ++ones;
        }
    }

    if (ones == n - 1) {
        occ[0] = 0;
    } else {
        occ[0] = ask(x);
        pos = 0;
    }

    vector<int> D;
    for (int v = 0; v < n; ++v) {
        if (occ[v]) D.push_back(v);
    }

    if (D.size() == 1) {
        moveDial(x, (D[0] - pos + n) % n);
        grp.push_back(x);
        if (occ.size() == 1) solvedAll = true;
        return;
    }

    vector<int> emptyVals;
    for (int v = 0; v < n; ++v) {
        if (!occ[v] && v != pos) emptyVals.push_back(v);
    }

    if (emptyVals.size() == 1 ||
        (emptyVals.size() == 2 && occ[pos] == 1)) {
        solveUnique(x, occ, D, pos, emptyVals);
        return;
    }

    int g = (int)emptyVals.size();
    if (g > 0 && (int)D.size() > g &&
        (g == 2 || (g <= 10 && (int)D.size() > 2 * g))) {
        int t = 0;
        while (true) {
            int r = ask(grp[0]);
            ++t;
            if (r == 0) break;
        }
        moveDial(grp[0], n - t);

        vector<char> inD(n, 0);
        for (int d : D) inD[d] = 1;

        vector<int> nextD;
        for (int e : emptyVals) {
            int d = (e - t + n) % n;
            if (inD[d]) nextD.push_back(d);
        }
        D.swap(nextD);

        if (D.size() == 1) {
            moveDial(x, (D[0] - pos + n) % n);
            grp.push_back(x);
            return;
        }
    }

    solveCandidate(x, occ, D, pos);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    grp.push_back(0);

    for (int i = 1; i < n; ++i) {
        processDial(i);
        if (solvedAll) break;
    }

    cout << "!\n" << flush;
    return 0;
}
