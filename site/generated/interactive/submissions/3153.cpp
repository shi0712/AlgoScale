#include <bits/stdc++.h>
using namespace std;

struct Code {
    unsigned long long bits;
    int len;
};

struct Item {
    long long delta;
    int len;
    unsigned long long bits;
};

struct ItemCmp {
    bool operator()(const Item& a, const Item& b) const {
        if (a.delta != b.delta) return a.delta > b.delta;
        if (a.len != b.len) return a.len > b.len;
        return a.bits > b.bits;
    }
};

struct TrieNode {
    int child[2];
    int owner;
    int req;
};

struct Plan {
    vector<Code> codes;
    int maxLen;
    long long score;
};

static int N;
static vector<char> knownSw;
static vector<char> requiredPos;
static vector<int> doorOf;
static vector<char> usedDoor;

static vector<Code> codeOf;
static vector<unsigned long long> fullCode;
static vector<int> lenOf;
static vector<int> firstOneOf;
static vector<int> costOf;
static vector<array<int, 2>> pathNode;

static vector<TrieNode> trie;
static vector<string> queries;
static vector<int> response;
static multiset<int> firstOnes;
static long long currentCost;
static int maxLen;
static int nextBit;

static mt19937 rng(0xC0FFEE);
static string outputBuffer;

static int pathCost(unsigned long long bits, int len) {
    int ones = __builtin_popcountll(bits);
    return max(ones, len - ones);
}

static long long expansionDelta(unsigned long long bits, int len) {
    if (bits == 0) {
        return pathCost(1ULL << len, len + 1);
    }
    return (long long)pathCost(bits, len + 1)
         + (long long)pathCost(bits | (1ULL << len), len + 1)
         - (long long)pathCost(bits, len);
}

static vector<Code> makeGreedyCodes(int need) {
    const int LIMIT = 60;
    priority_queue<Item, vector<Item>, ItemCmp> pq;
    pq.push({expansionDelta(0, 1), 1, 0ULL});

    int valid = 0;
    while (valid < need) {
        if (pq.empty()) return {};
        Item cur = pq.top();
        pq.pop();

        if (cur.len >= LIMIT) return {};

        int nl = cur.len + 1;
        unsigned long long b0 = cur.bits;
        unsigned long long b1 = cur.bits | (1ULL << cur.len);

        pq.push({expansionDelta(b0, nl), nl, b0});
        pq.push({expansionDelta(b1, nl), nl, b1});
        ++valid;
    }

    vector<Code> result;
    while (!pq.empty()) {
        Item cur = pq.top();
        pq.pop();
        if (cur.bits != 0) result.push_back({cur.bits, cur.len});
    }
    return result;
}

static vector<Code> makeFixedCodes(int need) {
    int len = 2;
    while ((1ULL << (len - 1)) - 1 < (unsigned long long)need) ++len;

    vector<Code> result;
    result.reserve(need);
    for (int i = 1; i <= need; ++i) {
        result.push_back({(unsigned long long)i << 1, len});
    }
    return result;
}

static bool addPath(vector<TrieNode>& tr, unsigned long long bits, int len, int owner, int req) {
    int v = 0;
    for (int t = 0; t < len; ++t) {
        if (tr[v].owner != -1) return false;
        int b = (int)((bits >> t) & 1ULL);
        if (tr[v].child[b] == -1) {
            tr[v].child[b] = (int)tr.size();
            tr.push_back({{-1, -1}, -1, -1});
        }
        v = tr[v].child[b];
    }
    if (tr[v].owner != -1) return false;
    if (tr[v].child[0] != -1 || tr[v].child[1] != -1) return false;
    tr[v].owner = owner;
    tr[v].req = req;
    return true;
}

static bool validCodes(const vector<Code>& codes) {
    vector<TrieNode> tr(1, {{-1, -1}, -1, -1});
    for (int i = 0; i < (int)codes.size(); ++i) {
        const Code& c = codes[i];
        unsigned long long mask = (1ULL << c.len) - 1ULL;
        unsigned long long comp = mask ^ c.bits;
        if (!addPath(tr, c.bits, c.len, i, 0)) return false;
        if (!addPath(tr, comp, c.len, i, 1)) return false;
    }
    return true;
}

static Plan makePlanFromCodes(vector<Code> codes) {
    Plan p;
    p.codes = move(codes);
    p.maxLen = 0;
    for (const Code& c : p.codes) p.maxLen = max(p.maxLen, c.len);

    long long sum = 0;
    for (const Code& c : p.codes) {
        unsigned long long full = c.bits;
        int ones = __builtin_popcountll(c.bits);
        int zeros = c.len - ones;
        for (int t = c.len; t < p.maxLen; ++t) {
            int bit = (ones <= zeros) ? 1 : 0;
            if (bit) {
                full |= (1ULL << t);
                ++ones;
            } else {
                ++zeros;
            }
        }
        sum += max(ones, zeros);
    }
    p.score = sum + p.maxLen;
    return p;
}

static Plan makeFixedPlan(int need) {
    return makePlanFromCodes(makeFixedCodes(need));
}

static Plan makePlan(int need) {
    vector<Code> greedy = makeGreedyCodes(need);
    Plan best;
    bool have = false;

    if (!greedy.empty() && validCodes(greedy)) {
        best = makePlanFromCodes(move(greedy));
        have = true;
    }

    Plan fixed = makeFixedPlan(need);
    if (!have || fixed.score < best.score) best = move(fixed);
    return best;
}

static int ask(const string& s) {
    outputBuffer.clear();
    outputBuffer.reserve(s.size() + 3);
    outputBuffer += "? ";
    outputBuffer += s;
    outputBuffer += '\n';
    fwrite(outputBuffer.data(), 1, outputBuffer.size(), stdout);
    fflush(stdout);

    int r;
    if (scanf("%d", &r) != 1) exit(0);
    if (r == -1) return N;
    return r;
}

static void startPlan(Plan plan) {
    if (!validCodes(plan.codes)) plan = makeFixedPlan((int)plan.codes.size());

    vector<int> remaining;
    remaining.reserve(N);
    for (int i = 0; i < N; ++i) {
        if (!knownSw[i]) remaining.push_back(i);
    }

    shuffle(remaining.begin(), remaining.end(), rng);
    shuffle(plan.codes.begin(), plan.codes.end(), rng);

    maxLen = plan.maxLen;
    codeOf.assign(N, Code{0, 0});
    fullCode.assign(N, 0);
    lenOf.assign(N, 0);
    firstOneOf.assign(N, 0);
    costOf.assign(N, 0);
    pathNode.assign(N, array<int, 2>{-1, -1});

    trie.clear();
    trie.push_back({{-1, -1}, -1, -1});
    firstOnes.clear();
    currentCost = 0;

    for (int j = 0; j < (int)remaining.size(); ++j) {
        int sw = remaining[j];
        Code c = plan.codes[j];

        codeOf[sw] = c;
        lenOf[sw] = c.len;
        firstOneOf[sw] = __builtin_ctzll(c.bits);

        unsigned long long full = c.bits;
        int ones = __builtin_popcountll(c.bits);
        int zeros = c.len - ones;
        for (int t = c.len; t < maxLen; ++t) {
            int bit = (ones <= zeros) ? 1 : 0;
            if (bit) {
                full |= (1ULL << t);
                ++ones;
            } else {
                ++zeros;
            }
        }
        fullCode[sw] = full;
        costOf[sw] = max(ones, zeros);
        currentCost += costOf[sw];

        unsigned long long mask = (1ULL << c.len) - 1ULL;
        unsigned long long comp = mask ^ c.bits;

        int n0 = (int)trie.size();
        int n1 = (int)trie.size();

        {
            int v = 0;
            for (int t = 0; t < c.len; ++t) {
                int b = (int)((c.bits >> t) & 1ULL);
                if (trie[v].child[b] == -1) {
                    trie[v].child[b] = (int)trie.size();
                    trie.push_back({{-1, -1}, -1, -1});
                }
                v = trie[v].child[b];
            }
            n0 = v;
            trie[v].owner = sw;
            trie[v].req = 0;
        }

        {
            int v = 0;
            for (int t = 0; t < c.len; ++t) {
                int b = (int)((comp >> t) & 1ULL);
                if (trie[v].child[b] == -1) {
                    trie[v].child[b] = (int)trie.size();
                    trie.push_back({{-1, -1}, -1, -1});
                }
                v = trie[v].child[b];
            }
            n1 = v;
            trie[v].owner = sw;
            trie[v].req = 1;
        }

        pathNode[sw] = {n0, n1};
        firstOnes.insert(firstOneOf[sw]);
    }

    queries.assign(maxLen, string(N, '0'));
    for (int t = 0; t < maxLen; ++t) {
        for (int i = 0; i < N; ++i) {
            if (knownSw[i]) {
                queries[t][i] = requiredPos[i];
            } else {
                queries[t][i] = (char)('0' + (int)((fullCode[i] >> t) & 1ULL));
            }
        }
    }

    response.assign(maxLen, N);
    nextBit = 0;
}

static void solveLast() {
    int sw = -1;
    for (int i = 0; i < N; ++i) {
        if (!knownSw[i]) {
            sw = i;
            break;
        }
    }

    int d = -1;
    for (int i = 0; i < N; ++i) {
        if (!usedDoor[i]) {
            d = i;
            break;
        }
    }

    string s(N, '0');
    for (int i = 0; i < N; ++i) {
        if (knownSw[i]) s[i] = requiredPos[i];
    }
    s[sw] = '0';

    int r = ask(s);
    requiredPos[sw] = (r == N) ? '0' : '1';
    doorOf[sw] = d;
    usedDoor[d] = 1;
    knownSw[sw] = 1;
}

static void finish() {
    outputBuffer.clear();
    outputBuffer += "! ";
    for (int i = 0; i < N; ++i) outputBuffer += requiredPos[i];
    for (int i = 0; i < N; ++i) {
        outputBuffer += ' ';
        outputBuffer += to_string(doorOf[i]);
    }
    outputBuffer += '\n';
    fwrite(outputBuffer.data(), 1, outputBuffer.size(), stdout);
    fflush(stdout);
}

int main() {
    if (scanf("%d", &N) != 1) return 0;

    knownSw.assign(N, 0);
    requiredPos.assign(N, '0');
    doorOf.assign(N, -1);
    usedDoor.assign(N, 0);

    int remaining = N;

    if (remaining == 1) {
        solveLast();
        finish();
        return 0;
    }

    startPlan(makePlan(remaining));

    while (remaining > 1) {
        int maxFirst = *firstOnes.rbegin();
        while (nextBit <= maxFirst) {
            response[nextBit] = ask(queries[nextBit]);
            ++nextBit;
        }

        int j = N;
        for (int t = 0; t < nextBit; ++t) j = min(j, response[t]);

        if (j == N) {
            startPlan(makeFixedPlan(remaining));
            continue;
        }

        int node = 0;
        int sw = -1;
        int reqBit = -1;
        bool bad = false;

        for (int t = 0; t < nextBit; ++t) {
            int b = (response[t] == j) ? 1 : 0;
            if (trie[node].child[b] == -1) {
                bad = true;
                break;
            }
            node = trie[node].child[b];
            if (trie[node].owner != -1) {
                sw = trie[node].owner;
                reqBit = trie[node].req;
                break;
            }
        }

        if (bad) {
            startPlan(makeFixedPlan(remaining));
            continue;
        }

        if (sw == -1) {
            if (nextBit >= maxLen) {
                startPlan(makeFixedPlan(remaining));
                continue;
            }
            response[nextBit] = ask(queries[nextBit]);
            ++nextBit;
            continue;
        }

        knownSw[sw] = 1;
        requiredPos[sw] = (char)('0' + reqBit);
        doorOf[sw] = j;
        usedDoor[j] = 1;

        trie[pathNode[sw][0]].owner = -1;
        trie[pathNode[sw][1]].owner = -1;

        auto it = firstOnes.find(firstOneOf[sw]);
        if (it != firstOnes.end()) firstOnes.erase(it);
        currentCost -= costOf[sw];
        --remaining;

        if (remaining == 1) {
            solveLast();
            break;
        }

        if (remaining % 16 == 0) {
            Plan candidate = makePlan(remaining);
            if (candidate.score + 4 < currentCost) {
                startPlan(move(candidate));
                continue;
            }
        }

        for (int t = 0; t < maxLen; ++t) {
            queries[t][sw] = requiredPos[sw];
        }

        vector<int> active;
        for (int t = 0; t < nextBit; ++t) {
            if (response[t] == j) active.push_back(t);
        }
        for (int t : active) {
            response[t] = ask(queries[t]);
        }
    }

    finish();
    return 0;
}
