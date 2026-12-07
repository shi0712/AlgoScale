#include <bits/stdc++.h>
using namespace std;

int n;
vector<int> state;
vector<int> refs[2];
long long answerCount = 0;
long long usedLength = 0;
int unknownCount = 0;
bool stopReconstruction = false;
int reconstructionQueries = 0;
int reconstructionLimit = 0;

void markLabel(int i, int species) {
    if (state[i] != -1) return;
    state[i] = species;
    unknownCount--;
    refs[species].push_back(i);
    if (species == 0) answerCount++;
}

void markInterval(int l, int r, int species) {
    for (int i = l; i <= r; i++) markLabel(i, species);
}

int ask(const vector<int>& v) {
    cout << "? " << v.size();
    for (int x : v) cout << ' ' << x;
    cout << '\n' << flush;

    int res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    usedLength += (int)v.size();
    return res;
}

int askRange(int l, int r) {
    vector<int> v;
    v.reserve(r - l + 1);
    for (int i = l; i <= r; i++) v.push_back(i);
    return ask(v);
}

bool canAskReconstruction(int len) {
    if (usedLength + len + 2LL * unknownCount > 100000) {
        stopReconstruction = true;
        return false;
    }
    if (reconstructionQueries >= reconstructionLimit) {
        stopReconstruction = true;
        return false;
    }
    return true;
}

void solveTransitions(int l, int r, int xl, int xr, int transitions) {
    if (stopReconstruction || unknownCount == 0) return;

    if (transitions == 0) {
        markInterval(l, r, xl);
        return;
    }
    if (l == r) return;

    if (transitions == 1) {
        int lo = l, hi = r;
        while (hi - lo > 1 && !stopReconstruction && unknownCount > 0) {
            int mid = (lo + hi) / 2;
            int len = mid - lo + 1;
            if (!canAskReconstruction(len)) break;

            int res = askRange(lo, mid);
            reconstructionQueries++;

            if (res > 0) {
                hi = mid;
            } else {
                markInterval(lo + 1, mid, xl);
                lo = mid;
            }
        }

        if (stopReconstruction) {
            markInterval(l, lo, xl);
            markInterval(hi, r, xr);
            return;
        }
        if (unknownCount == 0) return;

        markInterval(l, hi - 1, xl);
        markInterval(hi, r, xr);
        return;
    }

    int mid = (l + r) / 2;
    int leftLength = mid - l + 1;
    if (!canAskReconstruction(leftLength)) return;

    int leftTransitions = askRange(l, mid);
    reconstructionQueries++;
    int xmid = xl ^ (leftTransitions & 1);

    solveTransitions(l, mid, xl, xmid, leftTransitions);
    if (stopReconstruction || unknownCount == 0) return;

    if (!canAskReconstruction(2)) return;
    int boundary = askRange(mid, mid + 1);
    reconstructionQueries++;

    int xmid1 = xmid ^ boundary;
    int rightTransitions = transitions - leftTransitions - boundary;
    if (rightTransitions < 0) {
        stopReconstruction = true;
        return;
    }

    solveTransitions(mid + 1, r, xmid1, xr, rightTransitions);
}

void solveDefects(int defects) {
    int knownEnd = 0;

    auto markTransitionsUntil = [&](int lastEdge) {
        while (knownEnd <= lastEdge) {
            if (knownEnd < 0 || knownEnd >= n - 1 || state[knownEnd] == -1) {
                stopReconstruction = true;
                return;
            }
            int nextSpecies = state[knownEnd] ^ 1;
            markLabel(knownEnd + 1, nextSpecies);
            knownEnd++;
        }
    };

    int edgeStart = 0;
    int found = 0;

    while (found < defects && !stopReconstruction && unknownCount > 0) {
        if (found == defects - 1) {
            int lo = edgeStart - 1;
            int hi = n - 2;

            while (hi - lo > 1 && !stopReconstruction && unknownCount > 0) {
                int mid = (lo + hi) / 2;
                int len = mid - lo + 1;
                if (!canAskReconstruction(len)) return;

                int res = askRange(lo + 1, mid + 1);
                reconstructionQueries++;
                int edges = mid - lo;

                if (res < edges) {
                    hi = mid;
                } else {
                    markTransitionsUntil(mid);
                    lo = mid;
                }
            }

            if (stopReconstruction || unknownCount == 0) return;

            int e = hi;
            markTransitionsUntil(e - 1);
            if (stopReconstruction || unknownCount == 0) return;

            int species = state[e];
            markLabel(e + 1, species);
            knownEnd = e + 1;
            found++;
            edgeStart = e + 1;
            markTransitionsUntil(n - 2);
            return;
        }

        int left = edgeStart;
        int step = 1;
        int hi = -1;

        while (true) {
            if (left > n - 2) {
                stopReconstruction = true;
                break;
            }

            int q = min(n - 2, left + step - 1);
            int len = q - left + 2;
            if (!canAskReconstruction(len)) break;

            int res = askRange(left, q + 1);
            reconstructionQueries++;
            int edges = q - left + 1;

            if (res < edges) {
                hi = q;
                break;
            }

            markTransitionsUntil(q);
            if (stopReconstruction || unknownCount == 0) break;

            left = q + 1;
            step *= 2;
        }

        if (stopReconstruction || unknownCount == 0 || hi < 0) break;

        int lo = left - 1;
        while (hi - lo > 1 && !stopReconstruction && unknownCount > 0) {
            int mid = (lo + hi) / 2;
            int len = mid - lo + 1;
            if (!canAskReconstruction(len)) break;

            int res = askRange(lo + 1, mid + 1);
            reconstructionQueries++;
            int edges = mid - lo;

            if (res < edges) {
                hi = mid;
            } else {
                markTransitionsUntil(mid);
                lo = mid;
            }
        }

        if (stopReconstruction || unknownCount == 0) break;

        int e = hi;
        markTransitionsUntil(e - 1);
        if (stopReconstruction || unknownCount == 0) break;

        int species = state[e];
        markLabel(e + 1, species);
        knownEnd = e + 1;
        found++;
        edgeStart = e + 1;
    }

    if (!stopReconstruction && found == defects && unknownCount > 0) {
        markTransitionsUntil(n - 2);
    }
}

void runSeparatorStrategy() {
    vector<int> unknown;
    unknown.reserve(unknownCount);
    for (int i = 0; i < n; i++) {
        if (state[i] == -1) unknown.push_back(i);
    }

    while (!unknown.empty()) {
        int type = (refs[0].size() >= refs[1].size() ? 0 : 1);
        int available = (int)refs[type].size();
        int b = min(available, (int)unknown.size());

        vector<int> batch(b);
        for (int j = 0; j < b; j++) {
            batch[j] = unknown.back();
            unknown.pop_back();
        }

        vector<int> query;
        query.reserve(2 * b);
        for (int j = 0; j < b; j++) {
            query.push_back(refs[type][j]);
            query.push_back(batch[j]);
        }

        int res = ask(query);
        int endpointBit = res & 1;
        int different = (res + endpointBit) / 2;

        if (type == 0) {
            answerCount += b - different;
        } else {
            answerCount += different;
        }

        int endpointType = endpointBit ? (type ^ 1) : type;
        refs[endpointType].push_back(batch.back());
    }
}

int ceilLog2(int x) {
    int r = 0;
    while ((1 << r) < x) r++;
    return r;
}

int separatorBound(int a, int b, int u) {
    if (u <= 0) return 0;
    int total = a + b;
    long long processed = 0;
    for (int q = 1; q <= n; q++) {
        processed += (total + q) / 2;
        if (processed >= u) return q;
    }
    return n;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    vector<int> full(n);
    iota(full.begin(), full.end(), 0);
    int transitions = ask(full);

    if (transitions == 0) {
        cout << "! " << n << '\n';
        return 0;
    }
    if (transitions == n - 1) {
        cout << "! " << (n + 1) / 2 << '\n';
        return 0;
    }

    state.assign(n, -1);
    refs[0].clear();
    refs[1].clear();
    answerCount = 1;
    unknownCount = n;
    reconstructionQueries = 0;
    stopReconstruction = false;

    state[0] = 0;
    refs[0].push_back(0);
    unknownCount--;

    int lastSpecies = transitions & 1;
    state[n - 1] = lastSpecies;
    refs[lastSpecies].push_back(n - 1);
    unknownCount--;
    if (lastSpecies == 0) answerCount++;

    int qSeparator = separatorBound((int)refs[0].size(), (int)refs[1].size(), unknownCount);
    int L = ceilLog2(n - 1);
    int defects = (n - 1) - transitions;

    long long transitionBound;
    if (transitions == 1) {
        transitionBound = L;
    } else {
        transitionBound = 2LL * transitions * L;
    }

    long long defectBound;
    if (defects == 1) {
        defectBound = L;
    } else {
        int average = (n + defects - 1) / defects;
        int lr = ceilLog2(average);
        defectBound = 2LL * defects * (lr + 2);
    }

    bool useTransitions = false;
    bool useDefects = false;

    if (transitionBound <= qSeparator &&
        (defectBound > qSeparator || transitionBound <= defectBound)) {
        useTransitions = true;
    } else if (defectBound <= qSeparator) {
        useDefects = true;
    }

    if (useTransitions) {
        reconstructionLimit = (int)transitionBound;
        solveTransitions(0, n - 1, 0, lastSpecies, transitions);
    } else if (useDefects) {
        reconstructionLimit = (int)defectBound;
        solveDefects(defects);
    }

    if (unknownCount > 0) {
        runSeparatorStrategy();
    }

    cout << "! " << answerCount << '\n';
    return 0;
}
