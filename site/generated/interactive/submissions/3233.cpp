#include <bits/stdc++.h>
using namespace std;

struct Cand {
    int type = 0;
    array<int, 3> f{};
    array<int, 6> seq{};
    int len = 0;
    int init0 = 0, init1 = 0;
};

enum {
    CONST,
    RESP_PLAYER,
    RESP_AI,
    PERIOD,
    OUTCOME,
    PLAYER2,
    REL_OUTCOME,
    PLAYER_OUTCOME
};

static inline int loseTo(int m) { return (m + 2) % 3; }
static inline int beat(int a) { return (a + 1) % 3; }

static inline int resultCode(int our, int ai) {
    return (ai - our + 3) % 3; // 0 tie, 1 ai wins, 2 we win
}

static int computeMove(const Cand& c, const vector<int>& moves, int i, int aiPrev) {
    switch (c.type) {
        case CONST:
            return c.f[0];
        case RESP_PLAYER:
            return i == 0 ? c.init0 : c.f[moves[i - 1]];
        case RESP_AI:
            return i == 0 ? c.init0 : c.f[aiPrev];
        case PERIOD:
            return c.seq[i % c.len];
        case OUTCOME:
            return i == 0 ? c.init0
                          : c.f[resultCode(moves[i - 1], aiPrev)];
        case PLAYER2:
            if (i == 0) return c.init0;
            if (i == 1) return c.init1;
            return c.f[moves[i - 2]];
        case REL_OUTCOME:
            if (i == 0) return c.init0;
            return (aiPrev + c.f[resultCode(moves[i - 1], aiPrev)]) % 3;
        case PLAYER_OUTCOME:
            if (i == 0) return c.init0;
            return (moves[i - 1] +
                    c.f[resultCode(moves[i - 1], aiPrev)]) % 3;
    }
    return 0;
}

static int nextMove(const Cand& c, const vector<int>& moves) {
    int aiPrev = 0;
    for (int i = 0; i < (int)moves.size(); ++i) {
        aiPrev = computeMove(c, moves, i, aiPrev);
    }
    return computeMove(c, moves, (int)moves.size(), aiPrev);
}

static bool consistent(const Cand& c, const vector<int>& moves,
                       const vector<int>& results) {
    int aiPrev = 0;
    for (int i = 0; i < (int)moves.size(); ++i) {
        int a = computeMove(c, moves, i, aiPrev);
        bool win = (a == loseTo(moves[i]));
        if (win != (results[i] == 1)) return false;
        aiPrev = a;
    }
    return true;
}

static vector<Cand> buildCore() {
    vector<Cand> v;

    for (int c = 0; c < 3; ++c) {
        Cand x;
        x.type = CONST;
        x.f[0] = c;
        v.push_back(x);
    }

    // Copy, counter, and deliberately losing responses.
    for (int delta = 0; delta < 3; ++delta) {
        for (int init = 0; init < 3; ++init) {
            Cand x;
            x.type = RESP_PLAYER;
            x.init0 = init;
            for (int j = 0; j < 3; ++j) x.f[j] = (j + delta) % 3;
            v.push_back(x);
        }
    }

    // All six 3-cycles.
    array<int, 3> p = {0, 1, 2};
    do {
        Cand x;
        x.type = PERIOD;
        x.len = 3;
        for (int i = 0; i < 3; ++i) x.seq[i] = p[i];
        v.push_back(x);
    } while (next_permutation(p.begin(), p.end()));

    return v;
}

static vector<Cand> buildBroad() {
    vector<Cand> v;

    for (int c = 0; c < 3; ++c) {
        Cand x;
        x.type = CONST;
        x.f[0] = c;
        v.push_back(x);
    }

    // Every response to the player's previous move.
    // Every response to the AI's previous move.
    // Every response to the previous result.
    for (int code = 0; code < 27; ++code) {
        array<int, 3> f{};
        int z = code;
        for (int j = 0; j < 3; ++j) {
            f[j] = z % 3;
            z /= 3;
        }
        for (int init = 0; init < 3; ++init) {
            Cand a;
            a.type = RESP_PLAYER;
            a.f = f;
            a.init0 = init;
            v.push_back(a);

            Cand b;
            b.type = RESP_AI;
            b.f = f;
            b.init0 = init;
            v.push_back(b);

            Cand c;
            c.type = OUTCOME;
            c.f = f;
            c.init0 = init;
            v.push_back(c);
        }
    }

    // All periods up to 6.
    for (int len = 2; len <= 6; ++len) {
        int total = 1;
        for (int i = 0; i < len; ++i) total *= 3;
        for (int code = 0; code < total; ++code) {
            Cand x;
            x.type = PERIOD;
            x.len = len;
            int z = code;
            for (int i = 0; i < len; ++i) {
                x.seq[i] = z % 3;
                z /= 3;
            }
            v.push_back(x);
        }
    }

    // Responses to the player's move two rounds ago.
    for (int delta = 0; delta < 3; ++delta) {
        for (int a = 0; a < 3; ++a) {
            for (int b = 0; b < 3; ++b) {
                Cand x;
                x.type = PLAYER2;
                x.init0 = a;
                x.init1 = b;
                for (int j = 0; j < 3; ++j) x.f[j] = (j + delta) % 3;
                v.push_back(x);
            }
        }
    }

    // Result-dependent relative responses.
    for (int code = 0; code < 27; ++code) {
        array<int, 3> f{};
        int z = code;
        for (int j = 0; j < 3; ++j) {
            f[j] = z % 3;
            z /= 3;
        }
        for (int init = 0; init < 3; ++init) {
            Cand a;
            a.type = REL_OUTCOME;
            a.f = f;
            a.init0 = init;
            v.push_back(a);

            Cand b;
            b.type = PLAYER_OUTCOME;
            b.f = f;
            b.init0 = init;
            v.push_back(b);
        }
    }

    return v;
}

class Solver {
public:
    explicit Solver(const vector<Cand>& library) : lib(library) {}

    int forcedMove(const vector<int>& cands, const vector<int>& moves,
                   int streak) const {
        int need = 10 - streak;
        if (need <= 0) return 0;
        if (cands.empty()) return -1;

        vector<int> tmp = moves;
        int first = -1;

        for (int step = 0; step < need; ++step) {
            int pred = -1;
            for (int id : cands) {
                int a = nextMove(lib[id], tmp);
                if (pred == -1) pred = a;
                else if (pred != a) return -1;
            }
            int m = beat(pred);
            if (first == -1) first = m;
            tmp.push_back(m);
        }
        return first;
    }

    int chooseExact(const vector<int>& cands, const vector<int>& moves,
                    int streak, int maxDepth = 22) {
        int fm = forcedMove(cands, moves, streak);
        if (fm >= 0) return fm;

        int lower = 10 - streak;
        for (int d = lower; d <= maxDepth; ++d) {
            nodes = 0;
            aborted = false;

            if (solve(cands, moves, streak, d)) {
                string key = makeKey(cands, moves, streak);
                auto it = choice.find(key);
                if (it != choice.end()) return it->second;

                array<Part, 3> parts;
                for (int m = 0; m < 3; ++m) partition(cands, moves, m, parts[m]);
                vector<int> order = moveOrder(cands, moves, streak, parts);

                for (int m : order) {
                    vector<int> nm = moves;
                    nm.push_back(m);
                    bool ok = true;

                    if (!parts[m].w.empty()) {
                        if (!solve(parts[m].w, nm, min(9, streak + 1), d - 1))
                            ok = false;
                    }
                    if (ok && !parts[m].n.empty()) {
                        if (!solve(parts[m].n, nm, 0, d - 1)) ok = false;
                    }
                    if (ok) return m;
                }
            }
            if (aborted) break;
        }
        return -1;
    }

    int greedyChoose(const vector<int>& cands, const vector<int>& moves,
                     int streak) const {
        int fm = forcedMove(cands, moves, streak);
        if (fm >= 0) return fm;

        int prev = moves.empty() ? -1 : moves.back();
        vector<int> order;
        if (prev != -1) order.push_back(prev);
        for (int m : {1, 0, 2}) {
            if (m != prev) order.push_back(m);
        }

        double bestWorst = 1e100;
        int bestWin = -1, bestBalance = INT_MAX, bestRank = INT_MAX;
        int bestMove = 1;

        for (int rank = 0; rank < 3; ++rank) {
            int m = order[rank];
            Part p;
            partition(cands, moves, m, p);

            vector<int> nm = moves;
            nm.push_back(m);

            int winStreak = min(9, streak + 1);
            bool wf = p.w.empty() || forcedMove(p.w, nm, winStreak) >= 0;
            bool nf = p.n.empty() || forcedMove(p.n, nm, 0) >= 0;
            if (wf && nf) return m;

            auto estimate = [&](const vector<int>& branch, int ns) -> double {
                if (branch.empty()) return 0.0;
                int need = 10 - ns;
                if (forcedMove(branch, nm, ns) >= 0) return double(need);
                double identify = 0.0;
                if (branch.size() > 1) {
                    identify = ceil(log((double)branch.size()) / log(1.5));
                }
                return identify + need;
            };

            double worst = max(estimate(p.w, winStreak), estimate(p.n, 0));
            int balance = max((int)p.w.size(), (int)p.n.size());

            if (worst < bestWorst - 1e-9 ||
                (fabs(worst - bestWorst) < 1e-9 &&
                 ((int)p.w.size() > bestWin ||
                  ((int)p.w.size() == bestWin &&
                   (balance < bestBalance ||
                    (balance == bestBalance && rank < bestRank)))))) {
                bestWorst = worst;
                bestWin = (int)p.w.size();
                bestBalance = balance;
                bestRank = rank;
                bestMove = m;
            }
        }
        return bestMove;
    }

private:
    struct Part {
        vector<int> w, n;
    };

    struct Memo {
        int succ = 1000000;
        int fail = -1;
    };

    const vector<Cand>& lib;
    unordered_map<string, Memo> memo;
    unordered_map<string, int> choice;
    long long nodes = 0;
    bool aborted = false;
    static constexpr long long NODE_LIMIT = 2000000;

    static string makeKey(const vector<int>& cands,
                          const vector<int>& moves, int streak) {
        string s;
        s.reserve(cands.size() * 2 + moves.size() + 8);
        auto put16 = [&](int x) {
            s.push_back(char(x & 255));
            s.push_back(char((x >> 8) & 255));
        };
        put16((int)cands.size());
        for (int id : cands) put16(id);
        s.push_back(char(moves.size()));
        for (int m : moves) s.push_back(char(m));
        s.push_back(char(streak));
        return s;
    }

    void partition(const vector<int>& cands, const vector<int>& moves,
                   int m, Part& out) const {
        out.w.clear();
        out.n.clear();
        int winningAi = loseTo(m);
        for (int id : cands) {
            int a = nextMove(lib[id], moves);
            if (a == winningAi) out.w.push_back(id);
            else out.n.push_back(id);
        }
    }

    vector<int> moveOrder(const vector<int>& cands, const vector<int>& moves,
                          int streak, const array<Part, 3>& parts) const {
        int prev = moves.empty() ? -1 : moves.back();
        struct Info {
            int m;
            bool both;
            int win;
            int balance;
            int base;
        };
        vector<Info> info;
        array<int, 3> baseOrder = {1, 0, 2};

        for (int bi = 0; bi < 3; ++bi) {
            int m = baseOrder[bi];
            const Part& p = parts[m];
            bool wf = p.w.empty();
            bool nf = p.n.empty();

            if (!wf || !nf) {
                vector<int> nm = moves;
                nm.push_back(m);
                if (!wf) wf = forcedMove(p.w, nm, min(9, streak + 1)) >= 0;
                if (!nf) nf = forcedMove(p.n, nm, 0) >= 0;
            }

            info.push_back({m, wf && nf, (int)p.w.size(),
                            max((int)p.w.size(), (int)p.n.size()), bi});
        }

        sort(info.begin(), info.end(), [&](const Info& a, const Info& b) {
            if (a.both != b.both) return a.both > b.both;
            bool ap = (a.m == prev), bp = (b.m == prev);
            if (ap != bp) return ap > bp;
            if (a.win != b.win) return a.win > b.win;
            if (a.balance != b.balance) return a.balance < b.balance;
            return a.base < b.base;
        });

        vector<int> order;
        for (auto& x : info) order.push_back(x.m);
        return order;
    }

    bool solve(const vector<int>& cands, const vector<int>& moves,
               int streak, int depth) {
        if (streak >= 10) return true;
        int need = 10 - streak;
        if (depth < need) return false;

        string key = makeKey(cands, moves, streak);
        auto it = memo.find(key);
        if (it != memo.end()) {
            if (it->second.succ <= depth) return true;
            if (it->second.fail >= depth) return false;
        }

        int fm = forcedMove(cands, moves, streak);
        if (fm >= 0) {
            Memo& e = memo[key];
            e.succ = min(e.succ, need);
            return true;
        }

        if (depth == need) {
            memo[key].fail = max(memo[key].fail, depth);
            return false;
        }

        if (nodes >= NODE_LIMIT) {
            aborted = true;
            return false;
        }
        ++nodes;

        array<Part, 3> parts;
        for (int m = 0; m < 3; ++m) partition(cands, moves, m, parts[m]);
        vector<int> order = moveOrder(cands, moves, streak, parts);

        for (int m : order) {
            if (aborted) return false;

            vector<int> nm = moves;
            nm.push_back(m);
            bool ok = true;

            if (!parts[m].w.empty()) {
                if (!solve(parts[m].w, nm, min(9, streak + 1), depth - 1))
                    ok = false;
            }
            if (ok && !parts[m].n.empty()) {
                if (!solve(parts[m].n, nm, 0, depth - 1)) ok = false;
            }

            if (ok) {
                Memo& e = memo[key];
                e.succ = min(e.succ, depth);
                choice[key] = m;
                return true;
            }
        }

        if (aborted) return false;
        memo[key].fail = max(memo[key].fail, depth);
        return false;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<Cand> core = buildCore();
    vector<Cand> broad = buildBroad();

    const vector<Cand>* lib = &core;
    vector<int> cands(core.size());
    iota(cands.begin(), cands.end(), 0);

    vector<int> moves;
    vector<int> results;
    int streak = 0;
    bool broadMode = false;

    unique_ptr<Solver> solver = make_unique<Solver>(*lib);

    auto play = [&](int m) -> bool {
        const char name[3] = {'R', 'P', 'S'};
        cout << name[m] << '\n' << flush;

        string response;
        if (!(cin >> response)) return false;
        if (response != "player" && response != "ai") return false;

        int r = (response == "player");
        int winningAi = loseTo(m);
        vector<int> nextCands;
        nextCands.reserve(cands.size());

        for (int id : cands) {
            int a = nextMove((*lib)[id], moves);
            if ((a == winningAi) == (r == 1)) nextCands.push_back(id);
        }

        moves.push_back(m);
        results.push_back(r);
        cands.swap(nextCands);

        if (r) ++streak;
        else streak = 0;
        return true;
    };

    // A balanced opening: it immediately exploits the common initial rock,
    // and repeating it gives a particularly informative second observation.
    if (!play(1)) return 0;
    if (!play(1)) return 0;

    auto switchToBroad = [&]() {
        if (broadMode) return;
        broadMode = true;
        lib = &broad;
        cands.clear();
        for (int i = 0; i < (int)broad.size(); ++i) {
            if (consistent(broad[i], moves, results)) cands.push_back(i);
        }
        solver = make_unique<Solver>(*lib);
    };

    while (streak < 10) {
        if (cands.empty()) {
            if (!broadMode) switchToBroad();
            if (cands.empty()) {
                // Safety net; normally the broad library always retains
                // the actual strategy.
                mt19937 rng((unsigned)chrono::high_resolution_clock::now()
                                .time_since_epoch().count());
                const char name[3] = {'R', 'P', 'S'};
                while (streak < 10) {
                    int m = (int)(rng() % 3);
                    cout << name[m] << '\n' << flush;
                    string response;
                    if (!(cin >> response)) return 0;
                    if (response != "player" && response != "ai") return 0;
                    if (response == "player") ++streak;
                    else streak = 0;
                }
                return 0;
            }
        }

        int m = solver->forcedMove(cands, moves, streak);
        if (m < 0) {
            if (cands.size() <= 40) {
                m = solver->chooseExact(cands, moves, streak, 22);
            }
            if (m < 0) m = solver->greedyChoose(cands, moves, streak);
        }

        if (!play(m)) return 0;
    }

    return 0;
}
