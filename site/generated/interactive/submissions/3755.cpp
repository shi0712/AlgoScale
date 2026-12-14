#include <bits/stdc++.h>
using namespace std;

struct Event {
    int expires;                 // Door position of the first mismatch
    vector<uint64_t> bits;       // Switch assignment used in the query
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    const int W = (N + 63) / 64;

    auto query = [&](const string& s) -> int {
        string out;
        out.reserve(N + 4);
        out += "? ";
        out += s;
        out += '\n';

        cout.write(out.data(), static_cast<streamsize>(out.size()));
        cout.flush();

        int x;
        if (!(cin >> x)) exit(0);
        if (x == -1) return N;       // All doors open
        if (x < 0 || x >= N) exit(0);
        return x;
    };

    vector<int> correct(N, -1);      // Correct position of each switch
    vector<int> doorSwitch(N, -1);   // Switch controlling each door
    vector<int> switchDoor(N, -1);   // Door controlled by each switch

    vector<int> remaining;
    remaining.reserve(N);
    for (int i = 0; i < N; ++i) remaining.push_back(i);

    auto printAnswer = [&]() {
        string s(N, '0');
        for (int i = 0; i < N; ++i) {
            if (correct[i] == 1) s[i] = '1';
        }

        string out;
        out.reserve(4 + N + N * 6);
        out += "! ";
        out += s;
        for (int i = 0; i < N; ++i) {
            out += ' ';
            out += to_string(switchDoor[i]);
        }
        out += '\n';

        cout.write(out.data(), static_cast<streamsize>(out.size()));
        cout.flush();
        exit(0);
    };

    // Called after receiving -1: the current query assignment matches every
    // remaining switch's correct position. With correct positions known,
    // singleton mismatch queries recover the remaining wiring.
    auto finishWithKnownCurrent = [&](const string& current) {
        for (int j : remaining) {
            correct[j] = current[j] - '0';
        }

        int m = static_cast<int>(remaining.size());

        for (int idx = 0; idx + 1 < m; ++idx) {
            int j = remaining[idx];

            string q(N, '0');
            for (int k = 0; k < N; ++k) {
                if (correct[k] == 1) q[k] = '1';
            }
            q[j] = (q[j] == '0' ? '1' : '0');

            int pos = query(q); // Only switch j mismatches, so pos is its door.
            if (pos >= N) exit(0);

            doorSwitch[pos] = j;
            switchDoor[j] = pos;
        }

        int lastSwitch = remaining.back();
        int lastDoor = -1;
        for (int pos = 0; pos < N; ++pos) {
            if (doorSwitch[pos] == -1) {
                lastDoor = pos;
                break;
            }
        }
        if (lastDoor == -1) exit(0);

        doorSwitch[lastDoor] = lastSwitch;
        switchDoor[lastSwitch] = lastDoor;

        printAnswer();
    };

    vector<Event> active;
    active.reserve(256);

    for (int r = 0; r < N; ++r) {
        // Events whose first mismatch was before r give no information
        // about door r or any later door.
        active.erase(
            remove_if(active.begin(), active.end(),
                      [r](const Event& e) { return e.expires < r; }),
            active.end()
        );

        vector<pair<int, unsigned char>> candidates;

        if (active.empty()) {
            // No prior constraints: query all remaining switches as 0.
            // The response determines the correct position of door r's switch.
            string q(N, '0');
            for (int j = 0; j < N; ++j) {
                if (correct[j] == 1) q[j] = '1';
            }

            int resp = query(q);

            if (resp == N) {
                finishWithKnownCurrent(q);
            }

            unsigned char color = (resp == r ? 1 : 0);

            candidates.reserve(remaining.size());
            for (int j : remaining) {
                candidates.emplace_back(j, color);
            }

            if (resp > r) {
                Event ev;
                ev.expires = resp;
                ev.bits.assign(W, 0);
                for (int j = 0; j < N; ++j) {
                    if (q[j] == '1') {
                        ev.bits[j >> 6] |= (1ULL << (j & 63));
                    }
                }
                active.push_back(std::move(ev));
            }
        } else {
            // Every active event gives a required color for the switch at
            // door r. If events disagree for a switch, it cannot be here.
            vector<uint64_t> required(W);
            vector<uint64_t> allowed(W, ~0ULL);

            bool invert = (active[0].expires == r);
            for (int w = 0; w < W; ++w) {
                required[w] = active[0].bits[w] ^ (invert ? ~0ULL : 0ULL);
            }

            for (size_t e = 1; e < active.size(); ++e) {
                bool inv = (active[e].expires == r);
                for (int w = 0; w < W; ++w) {
                    uint64_t v = active[e].bits[w] ^ (inv ? ~0ULL : 0ULL);
                    allowed[w] &= ~(required[w] ^ v);
                }
            }

            candidates.reserve(remaining.size());
            for (int j : remaining) {
                if ((allowed[j >> 6] >> (j & 63)) & 1ULL) {
                    unsigned char b =
                        static_cast<unsigned char>((required[j >> 6] >> (j & 63)) & 1ULL);
                    candidates.emplace_back(j, b);
                }
            }
        }

        // Binary-search the switch at door r among the remaining candidates.
        while (candidates.size() > 1) {
            int split = static_cast<int>(candidates.size() / 2);

            string q(N, '0');
            for (int j = 0; j < N; ++j) {
                if (correct[j] == 1) q[j] = '1';
            }

            // First split candidates are selected: set the switch so that
            // they would match; set the rest so that they would mismatch.
            for (int idx = 0; idx < static_cast<int>(candidates.size()); ++idx) {
                int sw = candidates[idx].first;
                int b = candidates[idx].second;
                if (idx < split) {
                    q[sw] = static_cast<char>('0' + b);
                } else {
                    q[sw] = static_cast<char>('0' + (1 - b));
                }
            }

            int resp = query(q);

            if (resp == N) {
                finishWithKnownCurrent(q);
            }

            vector<pair<int, unsigned char>> nextCandidates;
            if (resp == r) {
                // Door r mismatched, so the switch is outside the selected half.
                nextCandidates.assign(candidates.begin() + split, candidates.end());
            } else {
                // Door r matched, so the switch is in the selected half.
                nextCandidates.assign(candidates.begin(), candidates.begin() + split);

                Event ev;
                ev.expires = resp;
                ev.bits.assign(W, 0);
                for (int j = 0; j < N; ++j) {
                    if (q[j] == '1') {
                        ev.bits[j >> 6] |= (1ULL << (j & 63));
                    }
                }
                active.push_back(std::move(ev));
            }

            candidates.swap(nextCandidates);
        }

        if (candidates.empty()) exit(0);

        int sw = candidates[0].first;
        int col = candidates[0].second;

        correct[sw] = col;
        doorSwitch[r] = sw;
        switchDoor[sw] = r;

        auto it = find(remaining.begin(), remaining.end(), sw);
        if (it != remaining.end()) remaining.erase(it);
    }

    printAnswer();
    return 0;
}
