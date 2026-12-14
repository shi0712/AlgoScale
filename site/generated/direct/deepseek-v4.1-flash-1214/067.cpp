#include <algorithm>
#include <climits>
#include <iostream>
#include <vector>

using namespace std;

using int64 = long long;

struct Player {
    int64 ability;
    bool junior;
};

struct State {
    int boundary;   // maximum player index that may still be used
    int64 value;    // sum of abilities of already selected pairs
};

struct Stream {
    const vector<State>* source = nullptr;
    int pos = 0;
    int orientation = 0;

    bool done = true;
    int nextBoundary = -1;
    int64 nextValue = 0;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    int64 d;
    cin >> n >> m >> d;

    vector<int64> limits(n);
    for (int i = 0; i < n; ++i) cin >> limits[i];
    sort(limits.begin(), limits.end());

    vector<Player> players(m);
    for (int i = 0; i < m; ++i) {
        int64 e;
        int type;
        cin >> e >> type;
        players[i] = {e, type == 1};
    }

    sort(players.begin(), players.end(),
         [](const Player& a, const Player& b) {
             return a.ability < b.ability;
         });

    /*
     * C[k] = number of players whose ability is at most limits[k-1].
     * We use 1-based indices for players and matches.
     */
    vector<int> C(n + 1, 0);
    for (int k = 1; k <= n; ++k) {
        C[k] = int(upper_bound(
                       players.begin(), players.end(), limits[k - 1],
                       [](int64 value, const Player& p) {
                           return value < p.ability;
                       }) -
                   players.begin());
    }

    // If fewer than 2k players are available for the first k matches,
    // no solution can exist.
    for (int k = 1; k <= n; ++k) {
        if (C[k] < 2 * k) {
            for (int t = 0; t <= 2 * n; ++t) {
                if (t) cout << ' ';
                cout << -1;
            }
            cout << '\n';
            return 0;
        }
    }

    // Players above limits[n-1] can never be used.
    m = C[n];
    players.resize(m);

    // Convert to 1-based arrays.
    vector<int64> ability(m + 1);
    vector<char> isJunior(m + 1, 0);
    for (int i = 1; i <= m; ++i) {
        ability[i] = players[i - 1].ability;
        isJunior[i] = players[i - 1].junior ? 1 : 0;
    }

    /*
     * predJ[i], predS[i] are the nearest juniors/seniors strictly before i.
     */
    vector<int> predJ(m + 1, 0), predS(m + 1, 0);
    int lastJ = 0, lastS = 0;

    for (int i = 1; i <= m; ++i) {
        predJ[i] = lastJ;
        predS[i] = lastS;
        if (isJunior[i]) lastJ = i;
        else lastS = i;
    }

    /*
     * Orientations:
     *   0: partner senior, endpoint senior   -> SS, 0 juniors
     *   1: partner junior, endpoint senior   -> JS, 1 junior
     *   2: partner senior, endpoint junior   -> SJ, 1 junior
     *   3: partner junior, endpoint junior   -> JJ, 2 juniors
     *
     * lastValid[o][x] is the largest endpoint <= x valid for orientation o.
     */
    constexpr int ORIENTATIONS = 4;
    vector<vector<int>> lastValid(ORIENTATIONS, vector<int>(m + 1, 0));
    int latest[ORIENTATIONS] = {0, 0, 0, 0};

    auto validPartner = [&](int endpoint, int partner) -> bool {
        return partner > 0 && ability[endpoint] - ability[partner] <= d;
    };

    for (int i = 1; i <= m; ++i) {
        if (!isJunior[i]) {
            // Endpoint is senior.
            if (validPartner(i, predS[i])) latest[0] = i; // SS
            if (validPartner(i, predJ[i])) latest[1] = i; // JS
        } else {
            // Endpoint is junior.
            if (validPartner(i, predS[i])) latest[2] = i; // SJ
            if (validPartner(i, predJ[i])) latest[3] = i; // JJ
        }

        for (int o = 0; o < ORIENTATIONS; ++o) {
            lastValid[o][i] = latest[o];
        }
    }

    auto partnerOf = [&](int orientation, int endpoint) -> int {
        if (orientation == 0 || orientation == 2) {
            return predS[endpoint];
        }
        return predJ[endpoint];
    };

    /*
     * DP from the largest match downwards.
     *
     * cur[j] is the Pareto frontier of states after choosing some number
     * of the largest matches and using exactly j juniors.
     *
     * A state (boundary, value) dominates (boundary', value') if
     * boundary >= boundary' and value >= value', for the same j.
     *
     * Inside each frontier, states are sorted by decreasing boundary,
     * and their values are strictly increasing.
     */
    const int MAX_J = 2 * n;
    vector<vector<State>> cur(MAX_J + 1), nxt(MAX_J + 1);

    cur[0].push_back({C[n], 0});

    auto advanceStream = [&](Stream& s, int capCurrent, int capPrevious,
                             bool isLastMatch, int minimumBoundary) {
        while (s.pos < int(s.source->size())) {
            const State& st = (*s.source)[s.pos++];

            int x = min(st.boundary, capCurrent);
            int endpoint = lastValid[s.orientation][x];

            if (endpoint == 0) {
                // Future states have no larger boundary, so they cannot
                // contain a valid endpoint either.
                s.done = true;
                return;
            }

            int partner = partnerOf(s.orientation, endpoint);
            int newBoundary;

            if (isLastMatch) {
                newBoundary = 0;
            } else {
                newBoundary = min(partner - 1, capPrevious);
                if (newBoundary < minimumBoundary) {
                    s.done = true;
                    return;
                }
            }

            s.nextBoundary = newBoundary;
            s.nextValue = st.value + ability[endpoint] + ability[partner];
            s.done = false;
            return;
        }

        s.done = true;
    };

    for (int selectedUpper = 0; selectedUpper < n; ++selectedUpper) {
        int k = n - selectedUpper; // match index (1-based)
        bool isLastMatch = (k == 1);

        for (auto& v : nxt) v.clear();

        int usedPairsNow = selectedUpper;
        int maxJNow = 2 * usedPairsNow;
        int maxJNext = 2 * (usedPairsNow + 1);

        int capCurrent = C[k];
        int capPrevious = (k > 1 ? C[k - 1] : 0);
        int minimumBoundary = (k > 1 ? 2 * (k - 1) : 0);

        bool anyState = false;

        for (int targetJ = 0; targetJ <= maxJNext; ++targetJ) {
            Stream streams[4];
            int streamCount = 0;

            auto addStream = [&](int sourceJ, int orientation) {
                if (sourceJ < 0 || sourceJ > maxJNow) return;
                if (cur[sourceJ].empty()) return;

                Stream& s = streams[streamCount++];
                s.source = &cur[sourceJ];
                s.pos = 0;
                s.orientation = orientation;
                s.done = true;
            };

            // 0 additional juniors: SS
            addStream(targetJ, 0);

            // 1 additional junior: JS or SJ
            addStream(targetJ - 1, 1);
            addStream(targetJ - 1, 2);

            // 2 additional juniors: JJ
            addStream(targetJ - 2, 3);

            if (streamCount == 0) continue;

            for (int i = 0; i < streamCount; ++i) {
                advanceStream(streams[i], capCurrent, capPrevious,
                              isLastMatch, minimumBoundary);
            }

            vector<State>& out = nxt[targetJ];
            int64 bestSeen = LLONG_MIN / 4;

            // Merge the at most four streams, all sorted by decreasing
            // boundary. Equal boundaries are combined before pruning.
            while (true) {
                int maxBoundary = -1;

                for (int i = 0; i < streamCount; ++i) {
                    if (!streams[i].done) {
                        maxBoundary = max(maxBoundary, streams[i].nextBoundary);
                    }
                }

                if (maxBoundary < 0) break;

                int64 bestAtThisBoundary = LLONG_MIN / 4;

                for (int i = 0; i < streamCount; ++i) {
                    while (!streams[i].done &&
                           streams[i].nextBoundary == maxBoundary) {
                        bestAtThisBoundary =
                            max(bestAtThisBoundary, streams[i].nextValue);
                        advanceStream(streams[i], capCurrent, capPrevious,
                                      isLastMatch, minimumBoundary);
                    }
                }

                // Dominated by a state with a larger boundary and at least
                // as large a value.
                if (bestAtThisBoundary > bestSeen) {
                    out.push_back({maxBoundary, bestAtThisBoundary});
                    bestSeen = bestAtThisBoundary;
                    anyState = true;
                }
            }
        }

        cur.swap(nxt);

        if (!anyState) {
            for (int t = 0; t <= 2 * n; ++t) {
                if (t) cout << ' ';
                cout << -1;
            }
            cout << '\n';
            return 0;
        }
    }

    for (int t = 0; t <= 2 * n; ++t) {
        if (t) cout << ' ';

        if (cur[t].empty()) {
            cout << -1;
        } else {
            int64 answer = LLONG_MIN / 4;
            for (const State& st : cur[t]) {
                answer = max(answer, st.value);
            }
            cout << answer;
        }
    }
    cout << '\n';

    return 0;
}
