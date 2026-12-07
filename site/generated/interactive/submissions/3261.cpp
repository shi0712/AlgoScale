#include <bits/stdc++.h>
using namespace std;

struct Asked {
    int a, b, c, r;
};

int n;
vector<Asked> asked;
unordered_map<uint64_t, int> queryCache;

int responseTable[4][4][4];
const int responseValues[10] = {0, 3, 15, 35, 63, 128, 135, 240, 320, 495};
uint16_t supportTable[10][3][4];

int getResponseId(int r) {
    for (int i = 0; i < 10; ++i) {
        if (responseValues[i] == r) return i;
    }
    return -1;
}

int triangleResponse(int a, int b, int c) {
    int x[3] = {a + 1, b + 1, c + 1};
    sort(x, x + 3);
    if (x[0] + x[1] <= x[2]) return 0;
    long long a2 = 1LL * x[0] * x[0];
    long long b2 = 1LL * x[1] * x[1];
    long long c2 = 1LL * x[2] * x[2];
    long long ans = 2 * (a2 * b2 + b2 * c2 + c2 * a2)
                  - (a2 * a2 + b2 * b2 + c2 * c2);
    return (int)ans;
}

void initializeTables() {
    for (int a = 0; a < 4; ++a) {
        for (int b = 0; b < 4; ++b) {
            for (int c = 0; c < 4; ++c) {
                responseTable[a][b][c] = triangleResponse(a, b, c);
            }
        }
    }

    memset(supportTable, 0, sizeof(supportTable));
    for (int rid = 0; rid < 10; ++rid) {
        int wanted = responseValues[rid];
        for (int a = 0; a < 4; ++a) {
            for (int b = 0; b < 4; ++b) {
                for (int c = 0; c < 4; ++c) {
                    if (responseTable[a][b][c] != wanted) continue;
                    supportTable[rid][0][a] |= uint16_t(1u << (b * 4 + c));
                    supportTable[rid][1][b] |= uint16_t(1u << (a * 4 + c));
                    supportTable[rid][2][c] |= uint16_t(1u << (a * 4 + b));
                }
            }
        }
    }
}

uint64_t encodeTriple(int a, int b, int c) {
    return ((uint64_t)a * n + b) * n + c;
}

int askQuery(int a, int b, int c) {
    if (a > b) swap(a, b);
    if (b > c) swap(b, c);
    if (a > b) swap(a, b);

    uint64_t key = encodeTriple(a, b, c);
    auto it = queryCache.find(key);
    if (it != queryCache.end()) return it->second;

    cout << "? " << a + 1 << ' ' << b + 1 << ' ' << c + 1 << '\n';
    cout.flush();

    int r;
    if (!(cin >> r)) exit(0);
    if (r == -1) exit(0);

    queryCache[key] = r;
    asked.push_back({a, b, c, r});
    return r;
}

struct Constraint {
    int a, b, c;
    int rid;
};

class Solver {
public:
    int variables;
    vector<Constraint> constraints;
    vector<vector<int>> incident;
    vector<int> inQueue;
    int stamp = 0;

    const vector<vector<uint8_t>>* blocked = nullptr;

    Solver(int vars, const vector<Asked>& q) : variables(vars) {
        constraints.reserve(q.size());
        incident.assign(variables, {});
        for (const auto& x : q) {
            int rid = getResponseId(x.r);
            if (rid < 0) continue;
            int id = (int)constraints.size();
            constraints.push_back({x.a, x.b, x.c, rid});
            incident[x.a].push_back(id);
            incident[x.b].push_back(id);
            incident[x.c].push_back(id);
        }
        inQueue.assign(constraints.size(), 0);
    }

    bool hasSupport(const Constraint& c, int pos, int value,
                    const vector<uint8_t>& dom) {
        int ids[3] = {c.a, c.b, c.c};
        uint16_t mask = supportTable[c.rid][pos][value];

        if (pos == 0) {
            int db = dom[c.b], dc = dom[c.c];
            for (int b = 0; b < 4; ++b) {
                if (!(db & (1 << b))) continue;
                for (int d = 0; d < 4; ++d) {
                    if ((dc & (1 << d)) && (mask & (1u << (b * 4 + d)))) {
                        return true;
                    }
                }
            }
        } else if (pos == 1) {
            int da = dom[c.a], dc = dom[c.c];
            for (int a = 0; a < 4; ++a) {
                if (!(da & (1 << a))) continue;
                for (int d = 0; d < 4; ++d) {
                    if ((dc & (1 << d)) && (mask & (1u << (a * 4 + d)))) {
                        return true;
                    }
                }
            }
        } else {
            int da = dom[c.a], db = dom[c.b];
            for (int a = 0; a < 4; ++a) {
                if (!(da & (1 << a))) continue;
                for (int b = 0; b < 4; ++b) {
                    if ((db & (1 << b)) && (mask & (1u << (a * 4 + b)))) {
                        return true;
                    }
                }
            }
        }
        (void)ids;
        return false;
    }

    bool propagate(vector<uint8_t>& dom, vector<int>& q) {
        ++stamp;
        auto add = [&](int id) {
            if (inQueue[id] != stamp) {
                inQueue[id] = stamp;
                q.push_back(id);
            }
        };

        for (int id : q) {
            if (inQueue[id] != stamp) {
                inQueue[id] = stamp;
                q.push_back(id);
            }
        }
        q.clear();

        for (int id = 0; id < (int)constraints.size(); ++id) add(id);

        size_t head = 0;
        while (head < q.size()) {
            int id = q[head++];
            const Constraint& c = constraints[id];
            int ids[3] = {c.a, c.b, c.c};

            for (int pos = 0; pos < 3; ++pos) {
                int v = ids[pos];
                uint8_t oldDomain = dom[v];
                uint8_t newDomain = oldDomain;

                for (int value = 0; value < 4; ++value) {
                    if (!(oldDomain & (1 << value))) continue;
                    if (!hasSupport(c, pos, value, dom)) {
                        newDomain &= uint8_t(~(1 << value));
                    }
                }

                if (newDomain == 0) return false;
                if (newDomain != oldDomain) {
                    dom[v] = newDomain;
                    for (int nid : incident[v]) add(nid);
                }
            }
        }
        return true;
    }

    int findBranchVariable(const vector<uint8_t>& dom, int hint) const {
        for (int i = hint; i < variables; ++i) {
            if (dom[i] & (dom[i] - 1)) return i;
        }
        for (int i = 0; i < hint; ++i) {
            if (dom[i] & (dom[i] - 1)) return i;
        }
        return -1;
    }

    bool dfs(vector<uint8_t> dom, vector<int> q, vector<int> alive,
             int hint, vector<uint8_t>& result) {
        if (!propagate(dom, q)) return false;

        int var = findBranchVariable(dom, hint);
        if (var == -1) {
            vector<uint8_t> candidate(variables);
            for (int i = 0; i < variables; ++i) {
                candidate[i] = uint8_t(__builtin_ctz((unsigned)dom[i]));
            }

            if (blocked != nullptr) {
                for (const auto& b : *blocked) {
                    if (b == candidate) return false;
                }
            }

            result = move(candidate);
            return true;
        }

        vector<pair<int, int>> order;
        for (int value = 0; value < 4; ++value) {
            if (!(dom[var] & (1 << value))) continue;
            int killed = 0;
            for (int t : alive) {
                if ((*blocked)[t][var] != value) ++killed;
            }
            order.push_back({-killed, value});
        }
        sort(order.begin(), order.end());

        for (auto [negKilled, value] : order) {
            (void)negKilled;
            vector<uint8_t> nextDom = dom;
            nextDom[var] = uint8_t(1 << value);

            vector<int> nextQueue = incident[var];
            vector<int> nextAlive;
            nextAlive.reserve(alive.size());
            for (int t : alive) {
                if ((*blocked)[t][var] == value) nextAlive.push_back(t);
            }

            if (dfs(move(nextDom), move(nextQueue), move(nextAlive),
                    var + 1, result)) {
                return true;
            }
        }
        return false;
    }

    bool solveAvoid(const vector<vector<uint8_t>>& blockedAssignments,
                    vector<uint8_t>& result) {
        blocked = &blockedAssignments;
        vector<uint8_t> dom(variables, 15);
        vector<int> q;
        if (!propagate(dom, q)) return false;

        vector<int> alive(blockedAssignments.size());
        iota(alive.begin(), alive.end(), 0);
        return dfs(move(dom), {}, move(alive), 0, result);
    }
};

bool findDifference(const vector<uint8_t>& A, const vector<uint8_t>& B,
                    array<int, 3>& difference) {
    int count[16] = {};
    vector<array<int, 3>> samples(16);
    int sampleCount[16] = {};

    for (int i = 0; i < n; ++i) {
        int cat = (A[i] << 2) | B[i];
        ++count[cat];
        if (sampleCount[cat] < 3) {
            samples[cat][sampleCount[cat]++] = i;
        }
    }

    for (int x = 0; x < 16; ++x) {
        for (int y = x; y < 16; ++y) {
            for (int z = y; z < 16; ++z) {
                int needed;
                if (x == z) needed = 3;
                else if (x == y || y == z) needed = 2;
                else needed = 1;

                if (count[x] < ((x == y || x == z) ? 1 : 0)) continue;
                if (needed == 3 && count[x] < 3) continue;
                if (needed == 2) {
                    if (x == y && count[x] < 2) continue;
                    if (y == z && count[y] < 2) continue;
                }
                if (x != y && count[y] == 0) continue;
                if (x != z && count[z] == 0) continue;

                array<int, 3> ids;
                if (x == y && y == z) {
                    ids = {samples[x][0], samples[x][1], samples[x][2]};
                } else if (x == y) {
                    ids = {samples[x][0], samples[x][1], samples[z][0]};
                } else if (y == z) {
                    ids = {samples[x][0], samples[y][0], samples[y][1]};
                } else {
                    ids = {samples[x][0], samples[y][0], samples[z][0]};
                }

                int ra = responseTable[A[ids[0]]][A[ids[1]]][A[ids[2]]];
                int rb = responseTable[B[ids[0]]][B[ids[1]]][B[ids[2]]];
                if (ra != rb) {
                    difference = ids;
                    return true;
                }
            }
        }
    }
    return false;
}

void printAssignment(const vector<uint8_t>& a) {
    cout << "!";
    for (int i = 0; i < n; ++i) cout << ' ' << int(a[i]) + 1;
    cout << '\n';
    cout.flush();
}

void printImpossible() {
    cout << "! -1\n";
    cout.flush();
}

void solveSmall() {
    vector<Asked> all;
    for (const auto& q : asked) all.push_back(q);

    vector<uint8_t> uniqueAssignment;
    int solutionCount = 0;
    int total = 1;
    for (int i = 0; i < n; ++i) total *= 4;

    for (int code = 0; code < total; ++code) {
        int x = code;
        vector<uint8_t> a(n);
        for (int i = 0; i < n; ++i) {
            a[i] = uint8_t(x & 3);
            x >>= 2;
        }

        bool ok = true;
        for (const auto& q : all) {
            if (responseTable[a[q.a]][a[q.b]][a[q.c]] != q.r) {
                ok = false;
                break;
            }
        }

        if (ok) {
            ++solutionCount;
            uniqueAssignment = a;
            if (solutionCount > 1) break;
        }
    }

    if (solutionCount == 1) printAssignment(uniqueAssignment);
    else printImpossible();
}

void solveLarge() {
    while (true) {
        Solver solver(n, asked);
        vector<uint8_t> A;
        if (!solver.solveAvoid({}, A)) {
            printImpossible();
            return;
        }

        vector<vector<uint8_t>> blocked;
        blocked.push_back(A);

        while (true) {
            vector<uint8_t> B;
            if (!solver.solveAvoid(blocked, B)) {
                if (blocked.size() == 1) printAssignment(A);
                else printImpossible();
                return;
            }

            array<int, 3> diff;
            if (!findDifference(A, B, diff)) {
                blocked.push_back(move(B));
                continue;
            }

            askQuery(diff[0], diff[1], diff[2]);
            break;
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    initializeTables();

    if (n <= 5) {
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                for (int k = j + 1; k < n; ++k) {
                    askQuery(i, j, k);
                }
            }
        }
        solveSmall();
        return 0;
    }

    for (int i = 0; i < 5; ++i) {
        for (int j = i + 1; j < 5; ++j) {
            for (int k = j + 1; k < 5; ++k) {
                askQuery(i, j, k);
            }
        }
    }

    int pos = 5;
    while (pos + 2 < n) {
        askQuery(pos, pos + 1, pos + 2);
        askQuery(0, 1, pos);
        pos += 3;
    }

    if (pos < n) {
        askQuery(0, 1, pos);
        if (pos + 1 < n) askQuery(0, 1, pos + 1);
    }

    solveLarge();
    return 0;
}
