#include <bits/stdc++.h>
using namespace std;

struct Solver {
    struct Query {
        array<int, 3> idx;
        int answer;
    };

    int n;
    int R[5][5][5]{};
    vector<int> known, active, pos;
    vector<vector<int>> candidates;
    vector<Query> history;
    map<array<int, 3>, int> asked;
    vector<int> representatives;
    vector<char> used;
    int knownCount[5]{};
    int representativeCount[5]{};

    explicit Solver(int n_) : n(n_), known(n + 1, 0), pos(n + 1, -1), used(n + 1, 0) {
        for (int a = 1; a <= 4; ++a) {
            for (int b = 1; b <= 4; ++b) {
                for (int c = 1; c <= 4; ++c) {
                    int x[3] = {a, b, c};
                    sort(x, x + 3);
                    int value = 0;
                    if (x[0] == 1 && x[1] == 1 && x[2] == 1) value = 3;
                    else if (x[0] == 1 && x[1] == 2 && x[2] == 2) value = 15;
                    else if (x[0] == 1 && x[1] == 3 && x[2] == 3) value = 35;
                    else if (x[0] == 2 && x[1] == 2 && x[2] == 2) value = 48;
                    else if (x[0] == 2 && x[1] == 2 && x[2] == 3) value = 63;
                    else if (x[0] == 2 && x[1] == 3 && x[2] == 3) value = 128;
                    else if (x[0] == 2 && x[1] == 3 && x[2] == 4) value = 135;
                    else if (x[0] == 3 && x[1] == 3 && x[2] == 3) value = 243;
                    else if (x[0] == 3 && x[1] == 3 && x[2] == 4) value = 320;
                    else if (x[0] == 3 && x[1] == 4 && x[2] == 4) value = 495;
                    else if (x[0] == 4 && x[1] == 4 && x[2] == 4) value = 768;
                    R[a][b][c] = value;
                }
            }
        }
        candidates.assign(1, vector<int>());
    }

    void rebuildPositions() {
        fill(pos.begin(), pos.end(), -1);
        for (int i = 0; i < (int)active.size(); ++i) pos[active[i]] = i;
    }

    int label(const vector<int>& candidate, int index) const {
        if (known[index] != 0) return known[index];
        return candidate[pos[index]];
    }

    bool consistent(const vector<int>& candidate) const {
        for (const Query& q : history) {
            int a = label(candidate, q.idx[0]);
            int b = label(candidate, q.idx[1]);
            int c = label(candidate, q.idx[2]);
            if (R[a][b][c] != q.answer) return false;
        }
        return true;
    }

    void deduplicate() {
        sort(candidates.begin(), candidates.end());
        candidates.erase(unique(candidates.begin(), candidates.end()), candidates.end());
    }

    void filterCandidates() {
        vector<vector<int>> next;
        next.reserve(candidates.size());
        for (const vector<int>& candidate : candidates) {
            if (consistent(candidate)) next.push_back(candidate);
        }
        candidates.swap(next);
        deduplicate();
    }

    void extend(const vector<int>& newIndices) {
        int k = (int)newIndices.size();
        int total = 1;
        for (int i = 0; i < k; ++i) total *= 4;

        vector<vector<int>> next;
        next.reserve(candidates.size() * (size_t)total);
        for (const vector<int>& candidate : candidates) {
            vector<int> current = candidate;
            current.resize(candidate.size() + k);
            for (int mask = 0; mask < total; ++mask) {
                int x = mask;
                for (int j = 0; j < k; ++j) {
                    current[candidate.size() + j] = (x % 4) + 1;
                    x /= 4;
                }
                next.push_back(current);
            }
        }

        for (int index : newIndices) {
            active.push_back(index);
            used[index] = 1;
        }
        rebuildPositions();
        candidates.swap(next);
        filterCandidates();
    }

    void normalize() {
        while (!candidates.empty()) {
            bool changed = false;
            for (int p = 0; p < (int)active.size(); ++p) {
                int value = candidates[0][p];
                bool same = true;
                for (const vector<int>& candidate : candidates) {
                    if (candidate[p] != value) {
                        same = false;
                        break;
                    }
                }
                if (!same) continue;

                int index = active[p];
                known[index] = value;
                ++knownCount[value];
                if (representativeCount[value] < 2) {
                    representatives.push_back(index);
                    ++representativeCount[value];
                }

                active.erase(active.begin() + p);
                for (vector<int>& candidate : candidates) {
                    candidate.erase(candidate.begin() + p);
                }
                rebuildPositions();
                deduplicate();
                changed = true;
                break;
            }
            if (!changed) break;
        }
    }

    int ask(array<int, 3> triple) {
        sort(triple.begin(), triple.end());
        auto it = asked.find(triple);
        if (it != asked.end()) return it->second;

        cout << "? " << triple[0] << ' ' << triple[1] << ' ' << triple[2] << '\n' << flush;
        int answer;
        if (!(cin >> answer) || answer < 0) exit(0);
        asked[triple] = answer;
        history.push_back({triple, answer});
        return answer;
    }

    void doQuery(const array<int, 3>& triple) {
        ask(triple);
        filterCandidates();
    }

    bool varies(const array<int, 3>& triple) const {
        if (candidates.empty()) return false;
        int first = R[label(candidates[0], triple[0])]
                      [label(candidates[0], triple[1])]
                      [label(candidates[0], triple[2])];
        for (const vector<int>& candidate : candidates) {
            int value = R[label(candidate, triple[0])]
                          [label(candidate, triple[1])]
                          [label(candidate, triple[2])];
            if (value != first) return true;
        }
        return false;
    }

    void force(const array<int, 3>& triple) {
        array<int, 3> t = triple;
        sort(t.begin(), t.end());
        if (asked.count(t)) return;
        if (!varies(t)) return;
        doQuery(t);
    }

    bool isPerfectPair(int a, int b) const {
        bool seen[769]{};
        for (int c = 1; c <= 4; ++c) {
            int value = R[a][b][c];
            if (seen[value]) return false;
            seen[value] = true;
        }
        return true;
    }

    bool hasPerfectPair() const {
        for (int a = 1; a <= 4; ++a) {
            for (int b = a; b <= 4; ++b) {
                if (!isPerfectPair(a, b)) continue;
                if (a == b) {
                    if (knownCount[a] >= 2) return true;
                } else {
                    if (knownCount[a] >= 1 && knownCount[b] >= 1) return true;
                }
            }
        }
        return false;
    }

    bool chooseQuery(array<int, 3>& best) const {
        vector<int> pool = active;
        pool.insert(pool.end(), representatives.begin(), representatives.end());
        sort(pool.begin(), pool.end());

        bool found = false;
        int bestMaximum = INT_MAX;
        int bestDistinct = -1;
        int bestActive = -1;

        int m = (int)pool.size();
        for (int i = 0; i < m; ++i) {
            for (int j = i + 1; j < m; ++j) {
                for (int k = j + 1; k < m; ++k) {
                    array<int, 3> triple = {pool[i], pool[j], pool[k]};
                    sort(triple.begin(), triple.end());

                    int activeCount = 0;
                    for (int index : triple) {
                        if (pos[index] != -1) ++activeCount;
                    }
                    if (activeCount == 0) continue;
                    if (asked.count(triple)) continue;

                    int counts[769]{};
                    int maximum = 0;
                    int distinct = 0;
                    for (const vector<int>& candidate : candidates) {
                        int value = R[label(candidate, triple[0])]
                                      [label(candidate, triple[1])]
                                      [label(candidate, triple[2])];
                        if (counts[value]++ == 0) ++distinct;
                        maximum = max(maximum, counts[value]);
                    }
                    if (maximum == (int)candidates.size()) continue;

                    bool better = false;
                    if (!found || maximum < bestMaximum) better = true;
                    else if (maximum == bestMaximum && distinct > bestDistinct) better = true;
                    else if (maximum == bestMaximum && distinct == bestDistinct &&
                             activeCount > bestActive) better = true;

                    if (better) {
                        found = true;
                        best = triple;
                        bestMaximum = maximum;
                        bestDistinct = distinct;
                        bestActive = activeCount;
                    }
                }
            }
        }
        return found;
    }

    bool directPerfectQuery(array<int, 3>& triple) const {
        if (active.empty()) return false;
        for (int i = 0; i < (int)representatives.size(); ++i) {
            for (int j = i + 1; j < (int)representatives.size(); ++j) {
                int a = representatives[i];
                int b = representatives[j];
                if (isPerfectPair(known[a], known[b])) {
                    triple = {a, b, active[0]};
                    sort(triple.begin(), triple.end());
                    return true;
                }
            }
        }
        return false;
    }

    bool addBatch(int amount) {
        vector<int> indices;
        for (int i = 1; i <= n && (int)indices.size() < amount; ++i) {
            if (!used[i]) indices.push_back(i);
        }
        if (indices.empty()) return false;
        extend(indices);
        normalize();
        if (indices.size() == 3) force({indices[0], indices[1], indices[2]});
        return true;
    }

    int batchSize() const {
        if (candidates.size() > 200000) return 1;
        if (candidates.size() > 20000) return 2;
        return 3;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    Solver solver(n);

    vector<int> initial;
    for (int i = 1; i <= n && (int)initial.size() < 5; ++i) initial.push_back(i);
    solver.extend(initial);
    solver.normalize();
    solver.force({1, 2, 3});

    bool ambiguous = false;

    while (true) {
        solver.normalize();
        if (solver.hasPerfectPair()) break;

        array<int, 3> triple;
        if (solver.chooseQuery(triple)) {
            solver.doQuery(triple);
            continue;
        }

        if (solver.addBatch(solver.batchSize())) continue;

        if (solver.candidates.size() == 1) {
            solver.normalize();
            break;
        }
        ambiguous = true;
        break;
    }

    if (!ambiguous) {
        while (true) {
            solver.normalize();
            if (solver.active.empty()) {
                if (!solver.addBatch(solver.batchSize())) break;
                continue;
            }

            array<int, 3> triple;
            if (!solver.chooseQuery(triple)) {
                if (!solver.directPerfectQuery(triple)) {
                    ambiguous = true;
                    break;
                }
            }
            solver.doQuery(triple);
        }
    }

    solver.normalize();

    if (ambiguous) {
        cout << "! -1\n" << flush;
        return 0;
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) cout << ' ' << solver.known[i];
    cout << '\n' << flush;
    return 0;
}
