#include <bits/stdc++.h>
using namespace std;

int n;

int ask(int pos) {
    cout << "? " << pos + 1 << '\n';
    cout.flush();
    int r;
    if (!(cin >> r)) exit(0);
    if (r == -1) exit(0);
    return r;
}

void advance(int pos, int steps) {
    for (int i = 0; i < steps; ++i) ask(pos);
}

bool good(const vector<char>& occ, int hole) {
    vector<char> full = occ;
    full[hole] = 1;

    unordered_set<string> seen;
    seen.reserve(4 * n + 20);

    for (int c = 0; c < n; ++c) {
        if (!occ[c]) continue;

        string same(n, '0'), single(n, '0');
        for (int k = 1; k <= n; ++k) {
            int v = (c + k) % n;
            same[k - 1] = full[v] ? '1' : '0';
            single[k - 1] = (full[v] && v != c) ? '1' : '0';
        }

        if (!seen.insert(same).second) return false;
        if (!seen.insert(single).second) return false;
    }
    return true;
}

bool chooseHole(int marker, const vector<char>& occ, int& markerValue,
                const vector<char>& banned) {
    int best = -1;
    int bestDistance = n + 1;

    for (int x = 0; x < n; ++x) {
        if (occ[x] || banned[x]) continue;
        if (!good(occ, x)) continue;
        int d = (x - markerValue + n) % n;
        if (d < bestDistance) {
            bestDistance = d;
            best = x;
        }
    }

    if (best == -1) return false;

    advance(marker, bestDistance);
    markerValue = best;
    return true;
}

bool findMarker(int& marker, vector<char>& occ, int& markerValue) {
    int tries = min(n, 8);

    for (int attempt = 0; attempt < tries; ++attempt) {
        marker = attempt;

        while (ask(marker) != 0) {
        }

        markerValue = 0;
        occ.assign(n, 0);

        for (int k = 1; k <= n; ++k) {
            int r = ask(marker);
            occ[k % n] = (r == 1);
        }

        vector<char> banned(n, 0);
        if (chooseHole(marker, occ, markerValue, banned)) return true;

        int target = -1;
        for (int x = 0; x < n; ++x) {
            if (occ[x]) {
                target = x;
                break;
            }
        }
        if (target == -1) return false;

        int d = (target - markerValue + n) % n;
        advance(marker, d);
    }

    return false;
}

void finish(const vector<int>& value) {
    int best = 0;
    long long bestCost = LLONG_MAX;

    for (int target = 0; target < n; ++target) {
        long long cost = 0;
        for (int v : value) {
            int d = target - v;
            if (d < 0) d += n;
            cost += d;
        }
        if (cost < bestCost) {
            bestCost = cost;
            best = target;
        }
    }

    for (int i = 0; i < n; ++i) {
        int d = best - value[i];
        if (d < 0) d += n;
        advance(i, d);
    }

    cout << "!" << '\n';
    cout.flush();
    exit(0);
}

void fallback() {
    for (int i = 0; i < n; ++i) {
        while (ask(i) != 0) {
        }
    }

    int marker = 0;
    ask(marker);

    vector<int> value(n);
    value[marker] = 1;

    for (int i = 1; i < n; ++i) {
        vector<int> zeros;
        for (int k = 1; k <= n; ++k) {
            if (ask(i) == 0) zeros.push_back(k);
        }

        if (zeros.size() == 1) {
            value[i] = 1;
        } else {
            int holeStep = -1;
            for (int k : zeros) {
                if (k != n) {
                    holeStep = k;
                    break;
                }
            }
            if (holeStep == -1) holeStep = n;
            value[i] = (n - holeStep) % n;
        }
    }

    finish(value);
}

struct Candidate {
    int value;
    bool unique;
    string pattern;
};

bool smartSolve() {
    int marker, markerValue;
    vector<char> occ;

    if (!findMarker(marker, occ, markerValue)) return false;

    vector<int> value(n, -1);
    value[marker] = markerValue;

    for (int q = 0; q < n; ++q) {
        if (q == marker) continue;

        vector<char> banned(n, 0);
        bool resolved = false;

        for (int attempt = 0; attempt < n; ++attempt) {
            if (!chooseHole(marker, occ, markerValue, banned)) return false;
            banned[markerValue] = 1;
            value[marker] = markerValue;

            vector<char> full = occ;
            full[markerValue] = 1;

            vector<Candidate> candidates;
            for (int c = 0; c < n; ++c) {
                if (!occ[c]) continue;

                string same(n, '0'), single(n, '0');
                for (int k = 1; k <= n; ++k) {
                    int v = (c + k) % n;
                    same[k - 1] = full[v] ? '1' : '0';
                    single[k - 1] = (full[v] && v != c) ? '1' : '0';
                }

                candidates.push_back({c, false, same});
                candidates.push_back({c, true, single});
            }

            vector<int> alive(candidates.size());
            iota(alive.begin(), alive.end(), 0);

            int steps = 0;
            while (steps < n && alive.size() > 1) {
                int r = ask(q);
                ++steps;
                char bit = (r == 1 ? '1' : '0');

                vector<int> next;
                for (int id : alive) {
                    if (candidates[id].pattern[steps - 1] == bit) {
                        next.push_back(id);
                    }
                }
                alive.swap(next);
            }

            if (alive.empty()) return false;
            if (alive.size() > 1) continue;

            const Candidate& chosen = candidates[alive[0]];
            value[q] = (chosen.value + steps) % n;

            vector<char> other = occ;
            if (chosen.unique) other[chosen.value] = 0;

            for (int s = 1; s <= steps; ++s) {
                int oldValue = (chosen.value + s - 1) % n;
                int newValue = (chosen.value + s) % n;
                if (!other[oldValue]) occ[oldValue] = 0;
                if (!other[newValue]) occ[newValue] = 1;
            }

            resolved = true;
            break;
        }

        if (!resolved) return false;
    }

    finish(value);
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (!smartSolve()) fallback();
    return 0;
}
