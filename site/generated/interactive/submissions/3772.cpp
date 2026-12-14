#include <bits/stdc++.h>
using namespace std;

struct Candidate {
    int tier = 2;
    long long weight = 1;

    enum Type {
        CONSTANT,
        PERIODIC,
        LAST_FUNC,
        LAST_SHIFT,
        LAST2_SHIFT,
        FREQUENCY,
        TIME_LAST_SHIFT,
        WSLS
    } type;

    int a = 0, b = 0, c = 0, d = 0;
    array<int, 3> f{0, 0, 0};
    array<int, 3> perm{0, 1, 2};
    vector<int> seq;
};

static int predict(const Candidate& cand, const vector<int>& history) {
    int t = (int)history.size();

    switch (cand.type) {
        case Candidate::CONSTANT:
            return cand.a;

        case Candidate::PERIODIC:
            return cand.seq[t % (int)cand.seq.size()];

        case Candidate::LAST_FUNC:
            if (t == 0) return cand.a;
            return cand.f[history.back()];

        case Candidate::LAST_SHIFT:
            if (t == 0) return cand.a;
            return (history.back() + cand.b) % 3;

        case Candidate::LAST2_SHIFT:
            if (t < 2) return cand.a;
            return (history[t - 2] + cand.b) % 3;

        case Candidate::FREQUENCY: {
            if (t == 0) return cand.b;

            int cnt[3] = {0, 0, 0};
            for (int x : history) ++cnt[x];

            int best = -1;
            int chosen = -1;
            for (int x : cand.perm) {
                if (cnt[x] > best) {
                    best = cnt[x];
                    chosen = x;
                }
            }
            return (chosen + cand.a) % 3;
        }

        case Candidate::TIME_LAST_SHIFT:
            if (t == 0) return cand.a;
            return (history.back() +
                    cand.seq[(t - 1) % (int)cand.seq.size()]) % 3;

        case Candidate::WSLS: {
            // a = initial move, b = delta, c = mode
            int own = cand.a;

            for (int i = 0; i < t; ++i) {
                int player = history[i];

                bool playerWon = (player == (own + 1) % 3);
                bool aiWon = (own == (player + 1) % 3);
                bool tied = (player == own);

                bool shift = false;
                if (cand.c == 0) {
                    shift = playerWon;                  // change after losing
                } else if (cand.c == 1) {
                    shift = !aiWon;                     // change unless winning
                } else if (cand.c == 2) {
                    shift = aiWon;                      // change after winning
                } else {
                    shift = playerWon || aiWon;         // change unless tied
                }

                if (shift) own = (own + cand.b) % 3;
                (void)tied;
            }
            return own;
        }
    }

    return 0;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<Candidate> candidates;

    auto addConstant = [&](int move, int tier, long long weight) {
        Candidate c;
        c.type = Candidate::CONSTANT;
        c.a = move;
        c.tier = tier;
        c.weight = weight;
        candidates.push_back(c);
    };

    auto addLastShift = [&](int shift, int initial, int tier, long long weight) {
        Candidate c;
        c.type = Candidate::LAST_SHIFT;
        c.a = initial;
        c.b = shift;
        c.tier = tier;
        c.weight = weight;
        candidates.push_back(c);
    };

    auto addPeriodic = [&](const vector<int>& seq, int tier, long long weight) {
        Candidate c;
        c.type = Candidate::PERIODIC;
        c.seq = seq;
        c.tier = tier;
        c.weight = weight;
        candidates.push_back(c);
    };

    auto addFrequency = [&](int shift, int initial, const array<int, 3>& perm,
                            int tier, long long weight) {
        Candidate c;
        c.type = Candidate::FREQUENCY;
        c.a = shift;
        c.b = initial;
        c.perm = perm;
        c.tier = tier;
        c.weight = weight;
        candidates.push_back(c);
    };

    // Tier 1: the most standard simple deterministic strategies.
    addConstant(0, 1, 20);
    addConstant(1, 1, 20);
    addConstant(2, 1, 20);

    // Copy and counter the player's previous move, starting with Rock.
    addLastShift(0, 0, 1, 20);
    addLastShift(1, 0, 1, 20);

    // Forward and reverse Rock-Paper-Scissors cycles, starting with Rock.
    addPeriodic({0, 1, 2}, 1, 20);
    addPeriodic({0, 2, 1}, 1, 5);

    // Some lower-weight common alternatives.
    addLastShift(2, 0, 1, 3);
    addFrequency(1, 0, array<int, 3>{0, 1, 2}, 1, 5);

    // Tier 2: broad deterministic simple strategies.
    for (int d = 0; d < 3; ++d) {
        for (int k = 0; k < 3; ++k) {
            if (!((d == 0) && (k == 0 || k == 1 || k == 2))) {
                addLastShift(k, d, 2, 1);
            }
        }
    }

    // All functions of the player's immediately preceding move.
    for (int code = 0; code < 27; ++code) {
        int x = code;
        array<int, 3> f{};
        for (int i = 0; i < 3; ++i) {
            f[i] = x % 3;
            x /= 3;
        }
        for (int d = 0; d < 3; ++d) {
            Candidate c;
            c.type = Candidate::LAST_FUNC;
            c.a = d;
            c.f = f;
            c.tier = 2;
            c.weight = 1;
            candidates.push_back(c);
        }
    }

    // Frequency-based strategies with all tie-breaking orders.
    array<int, 3> basePerm{0, 1, 2};
    do {
        for (int shift = 0; shift < 3; ++shift) {
            for (int initial = 0; initial < 3; ++initial) {
                addFrequency(shift, initial, basePerm, 2, 1);
            }
        }
    } while (next_permutation(basePerm.begin(), basePerm.end()));

    // All periodic sequences of periods 2 through 6.
    for (int p = 2; p <= 6; ++p) {
        int total = 1;
        for (int i = 0; i < p; ++i) total *= 3;

        for (int code = 0; code < total; ++code) {
            int x = code;
            vector<int> seq(p);
            for (int i = 0; i < p; ++i) {
                seq[i] = x % 3;
                x /= 3;
            }
            addPeriodic(seq, 2, 1);
        }
    }

    // Response depending on the player's move two rounds ago.
    for (int d = 0; d < 3; ++d) {
        for (int k = 0; k < 3; ++k) {
            Candidate c;
            c.type = Candidate::LAST2_SHIFT;
            c.a = d;
            c.b = k;
            c.tier = 2;
            c.weight = 1;
            candidates.push_back(c);
        }
    }

    // Time-varying shifts applied to the player's preceding move.
    for (int p = 2; p <= 3; ++p) {
        int total = 1;
        for (int i = 0; i < p; ++i) total *= 3;

        for (int code = 0; code < total; ++code) {
            int x = code;
            vector<int> seq(p);
            for (int i = 0; i < p; ++i) {
                seq[i] = x % 3;
                x /= 3;
            }

            Candidate c;
            c.type = Candidate::TIME_LAST_SHIFT;
            c.a = 0;
            c.seq = seq;
            c.tier = 2;
            c.weight = 1;
            candidates.push_back(c);
        }
    }

    // Win-stay / lose-shift style strategies.
    for (int d = 0; d < 3; ++d) {
        for (int delta = 1; delta <= 2; ++delta) {
            for (int mode = 0; mode < 4; ++mode) {
                Candidate c;
                c.type = Candidate::WSLS;
                c.a = d;
                c.b = delta;
                c.c = mode;
                c.tier = 2;
                c.weight = 1;
                candidates.push_back(c);
            }
        }
    }

    vector<char> alive(candidates.size(), 1);
    vector<int> history;
    int streak = 0;

    for (int round = 0; ; ++round) {
        bool hasTier1 = false;
        bool hasAny = false;

        for (size_t i = 0; i < candidates.size(); ++i) {
            if (!alive[i]) continue;
            hasAny = true;
            if (candidates[i].tier == 1) {
                hasTier1 = true;
                break;
            }
        }

        int chosenTier = hasTier1 ? 1 : 2;
        long long score[3] = {0, 0, 0};
        vector<int> predictions(candidates.size(), -1);

        if (hasAny) {
            for (size_t i = 0; i < candidates.size(); ++i) {
                if (!alive[i]) continue;
                int p = predict(candidates[i], history);
                predictions[i] = p;

                if (candidates[i].tier == chosenTier) {
                    score[p] += candidates[i].weight;
                }
            }
        }

        int target = 0; // Opponent move we try to beat.
        if (hasAny) {
            target = 0;
            for (int x = 1; x < 3; ++x) {
                if (score[x] > score[target]) target = x;
            }
        } else {
            // Fallback if no modeled deterministic strategy remains.
            target = round % 3;
        }

        // Beat target: Rock(0)->Paper(1), Paper(1)->Scissors(2),
        // Scissors(2)->Rock(0).
        int ourMove = (target + 1) % 3;
        static const char outChar[3] = {'R', 'P', 'S'};

        cout << outChar[ourMove] << '\n' << flush;

        string response;
        if (!(cin >> response)) return 0;

        if (response == "-1") return 0;

        bool won;
        if (response == "player") {
            won = true;
        } else if (response == "ai") {
            won = false;
        } else {
            return 0;
        }

        // Since our move beats exactly one opponent move (target),
        // a win means the actual opponent move was target.
        if (hasAny) {
            for (size_t i = 0; i < candidates.size(); ++i) {
                if (!alive[i]) continue;
                bool predictedEqualTarget = (predictions[i] == target);
                if (predictedEqualTarget != won) {
                    alive[i] = 0;
                }
            }
        }

        history.push_back(ourMove);

        if (won) {
            ++streak;
            if (streak >= 10) return 0;
        } else {
            streak = 0;
        }
    }
}
