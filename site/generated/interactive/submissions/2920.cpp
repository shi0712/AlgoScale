#include <bits/stdc++.h>
using namespace std;

static int N, W;
static constexpr int PROPAGATION_WINDOW = 32;

static vector<uint64_t> unusedSwitches;
static vector<uint64_t> queryMask;
static vector<uint64_t> candidates;
static vector<uint64_t> baselineWrong;
static vector<unsigned char> hasFact;
static vector<int> doorOfSwitch;
static vector<char> outputBuffer;

static mt19937_64 rng(
    chrono::steady_clock::now().time_since_epoch().count()
);

[[noreturn]] static void terminateNow() {
    exit(0);
}

static int readReply() {
    int reply;
    if (scanf("%d", &reply) != 1) terminateNow();
    return reply;
}

static inline bool bitAt(const vector<uint64_t>& bits, int index) {
    return (bits[index >> 6] >> (index & 63)) & 1ULL;
}

static inline bool factBit(int door, int switchIndex) {
    size_t offset = (size_t)door * W;
    return (baselineWrong[offset + (switchIndex >> 6)]
            >> (switchIndex & 63)) & 1ULL;
}

static inline void setMaskBit(int index, bool value) {
    uint64_t bit = 1ULL << (index & 63);
    if (value) queryMask[index >> 6] |= bit;
    else queryMask[index >> 6] &= ~bit;
}

static int performQuery() {
    for (int w = 0; w < W; ++w) {
        uint64_t x = queryMask[w];
        while (x) {
            int b = __builtin_ctzll(x);
            x &= x - 1;
            int s = (w << 6) + b;
            if (s < N) outputBuffer[2 + s] ^= 1;
        }
    }

    fwrite(outputBuffer.data(), 1, outputBuffer.size(), stdout);
    fflush(stdout);

    for (int w = 0; w < W; ++w) {
        uint64_t x = queryMask[w];
        while (x) {
            int b = __builtin_ctzll(x);
            x &= x - 1;
            int s = (w << 6) + b;
            if (s < N) outputBuffer[2 + s] ^= 1;
        }
    }

    return readReply();
}

static int performSingleFlipQuery(int switchIndex) {
    outputBuffer[2 + switchIndex] ^= 1;
    fwrite(outputBuffer.data(), 1, outputBuffer.size(), stdout);
    fflush(stdout);
    outputBuffer[2 + switchIndex] ^= 1;
    return readReply();
}

[[noreturn]] static void printAnswer() {
    string answer;
    answer.reserve((size_t)N * 7 + 16);
    answer += "! ";

    for (int s = 0; s < N; ++s)
        answer += outputBuffer[2 + s];

    for (int s = 0; s < N; ++s) {
        answer += ' ';
        answer += to_string(doorOfSwitch[s]);
    }

    answer += '\n';
    fwrite(answer.data(), 1, answer.size(), stdout);
    fflush(stdout);
    exit(0);
}

static void addFact(int door, bool observedClosed) {
    size_t offset = (size_t)door * W;

    if (!hasFact[door]) {
        hasFact[door] = 1;

        for (int w = 0; w < W; ++w) {
            candidates[offset + w] = unusedSwitches[w];
            baselineWrong[offset + w] =
                observedClosed ? ~queryMask[w] : queryMask[w];
        }
        return;
    }

    for (int w = 0; w < W; ++w) {
        uint64_t queryWrong =
            baselineWrong[offset + w] ^ queryMask[w];
        uint64_t compatible =
            observedClosed ? queryWrong : ~queryWrong;

        candidates[offset + w] &=
            unusedSwitches[w] & compatible;
    }
}

static vector<int> collectCandidates(int door) {
    vector<int> result;
    size_t offset = (size_t)door * W;

    for (int w = 0; w < W; ++w) {
        candidates[offset + w] &= unusedSwitches[w];

        uint64_t x = candidates[offset + w];
        while (x) {
            int b = __builtin_ctzll(x);
            x &= x - 1;
            int s = (w << 6) + b;
            if (s < N) result.push_back(s);
        }
    }

    return result;
}

static void makeRandomMask() {
    for (int w = 0; w < W; ++w)
        queryMask[w] = rng() & unusedSwitches[w];
}

static void makeBalancedMask(int door, vector<int>& possible) {
    makeRandomMask();
    shuffle(possible.begin(), possible.end(), rng);

    int closedCount = (int)possible.size() / 2;

    for (int i = 0; i < (int)possible.size(); ++i) {
        int s = possible[i];
        bool predictedClosed = i < closedCount;
        bool shouldFlip = factBit(door, s) ^ predictedClosed;
        setMaskBit(s, shouldFlip);
    }
}

[[noreturn]] static void handleAllOpen() {
    for (int w = 0; w < W; ++w) {
        uint64_t x = queryMask[w];
        while (x) {
            int b = __builtin_ctzll(x);
            x &= x - 1;
            int s = (w << 6) + b;
            if (s < N) outputBuffer[2 + s] ^= 1;
        }
    }

    vector<unsigned char> assignedDoor(N, 0);
    for (int s = 0; s < N; ++s) {
        if (doorOfSwitch[s] != -1)
            assignedDoor[doorOfSwitch[s]] = 1;
    }

    vector<int> candidateCount(N, 0);
    vector<int> switchDegree(N, 0);

    for (int door = 0; door < N; ++door) {
        if (assignedDoor[door]) continue;

        size_t offset = (size_t)door * W;

        for (int w = 0; w < W; ++w) {
            if (hasFact[door]) {
                uint64_t compatible =
                    ~(baselineWrong[offset + w] ^ queryMask[w]);
                candidates[offset + w] &=
                    unusedSwitches[w] & compatible;
            } else {
                candidates[offset + w] = unusedSwitches[w];
            }

            uint64_t x = candidates[offset + w];
            candidateCount[door] += __builtin_popcountll(x);

            while (x) {
                int b = __builtin_ctzll(x);
                x &= x - 1;
                int s = (w << 6) + b;
                if (s < N) ++switchDegree[s];
            }
        }

        if (candidateCount[door] == 0) terminateNow();
    }

    vector<vector<int>> reverseCandidates(N);
    for (int s = 0; s < N; ++s)
        reverseCandidates[s].reserve(switchDegree[s]);

    for (int door = 0; door < N; ++door) {
        if (assignedDoor[door]) continue;

        size_t offset = (size_t)door * W;
        for (int w = 0; w < W; ++w) {
            uint64_t x = candidates[offset + w];
            while (x) {
                int b = __builtin_ctzll(x);
                x &= x - 1;
                int s = (w << 6) + b;
                if (s < N) reverseCandidates[s].push_back(door);
            }
        }
    }

    vector<int> activeDegree = switchDegree;
    queue<int> singletonDoors;

    int remaining = 0;
    for (int w = 0; w < W; ++w)
        remaining += __builtin_popcountll(unusedSwitches[w]);

    for (int door = 0; door < N; ++door) {
        if (!assignedDoor[door] && candidateCount[door] == 1)
            singletonDoors.push(door);
    }

    auto findOnlyCandidate = [&](int door) -> int {
        size_t offset = (size_t)door * W;

        for (int w = 0; w < W; ++w) {
            uint64_t x =
                candidates[offset + w] & unusedSwitches[w];
            if (x) return (w << 6) + __builtin_ctzll(x);
        }

        return -1;
    };

    auto assignPair = [&](int s, int door) {
        if (s < 0 || s >= N || door < 0 || door >= N)
            terminateNow();
        if (assignedDoor[door] || !bitAt(unusedSwitches, s))
            terminateNow();

        size_t offset = (size_t)door * W;
        if (((candidates[offset + (s >> 6)] >> (s & 63)) & 1ULL) == 0)
            terminateNow();

        assignedDoor[door] = 1;
        doorOfSwitch[s] = door;

        for (int w = 0; w < W; ++w) {
            uint64_t x =
                candidates[offset + w] & unusedSwitches[w];

            while (x) {
                int b = __builtin_ctzll(x);
                x &= x - 1;
                int t = (w << 6) + b;
                if (t < N) --activeDegree[t];
            }
        }

        unusedSwitches[s >> 6] &= ~(1ULL << (s & 63));
        --remaining;

        for (int otherDoor : reverseCandidates[s]) {
            if (assignedDoor[otherDoor]) continue;

            size_t otherOffset = (size_t)otherDoor * W;
            uint64_t bit = 1ULL << (s & 63);
            uint64_t& word =
                candidates[otherOffset + (s >> 6)];

            if (word & bit) {
                word &= ~bit;
                --candidateCount[otherDoor];

                if (candidateCount[otherDoor] == 0)
                    terminateNow();
                if (candidateCount[otherDoor] == 1)
                    singletonDoors.push(otherDoor);
            }
        }
    };

    while (remaining > 0) {
        bool progressed = false;

        while (!singletonDoors.empty()) {
            int door = singletonDoors.front();
            singletonDoors.pop();

            if (assignedDoor[door] || candidateCount[door] != 1)
                continue;

            int s = findOnlyCandidate(door);
            if (s == -1) terminateNow();

            assignPair(s, door);
            progressed = true;
        }

        if (remaining == 0) break;

        if (remaining == 1) {
            int s = -1;
            int door = -1;

            for (int i = 0; i < N; ++i) {
                if (bitAt(unusedSwitches, i)) {
                    s = i;
                    break;
                }
            }

            for (int d = 0; d < N; ++d) {
                if (!assignedDoor[d]) {
                    door = d;
                    break;
                }
            }

            assignPair(s, door);
            continue;
        }

        if (progressed) continue;

        int chosenSwitch = -1;
        int bestDegree = -1;

        for (int s = 0; s < N; ++s) {
            if (bitAt(unusedSwitches, s)
                && activeDegree[s] > bestDegree) {
                bestDegree = activeDegree[s];
                chosenSwitch = s;
            }
        }

        if (chosenSwitch == -1) terminateNow();

        int door = performSingleFlipQuery(chosenSwitch);
        if (door < 0 || door >= N || assignedDoor[door])
            terminateNow();

        assignPair(chosenSwitch, door);
    }

    printAnswer();
}

int main() {
    if (scanf("%d", &N) != 1) return 0;

    W = (N + 63) / 64;

    unusedSwitches.assign(W, 0);
    queryMask.assign(W, 0);
    candidates.assign((size_t)N * W, 0);
    baselineWrong.assign((size_t)N * W, 0);
    hasFact.assign(N, 0);
    doorOfSwitch.assign(N, -1);

    for (int s = 0; s < N; ++s)
        unusedSwitches[s >> 6] |= 1ULL << (s & 63);

    outputBuffer.resize(N + 3);
    outputBuffer[0] = '?';
    outputBuffer[1] = ' ';
    for (int s = 0; s < N; ++s)
        outputBuffer[2 + s] = '0';
    outputBuffer[N + 2] = '\n';

    for (int door = 0; door < N; ++door) {
        if (!hasFact[door]) {
            makeRandomMask();
            int reply = performQuery();

            if (reply == -1) handleAllOpen();
            if (reply < door || reply >= N) terminateNow();

            addFact(door, reply == door);

            if (reply > door) {
                int last = min(reply, door + PROPAGATION_WINDOW);
                for (int later = door + 1; later <= last; ++later)
                    addFact(later, later == reply);
            }
        }

        vector<int> possible = collectCandidates(door);
        if (possible.empty()) terminateNow();

        while (possible.size() > 1) {
            makeBalancedMask(door, possible);
            int reply = performQuery();

            if (reply == -1) handleAllOpen();
            if (reply < door || reply >= N) terminateNow();

            addFact(door, reply == door);

            if (reply > door) {
                int last = min(reply, door + PROPAGATION_WINDOW);
                for (int later = door + 1; later <= last; ++later)
                    addFact(later, later == reply);
            }

            possible = collectCandidates(door);
            if (possible.empty()) terminateNow();
        }

        int controllingSwitch = possible[0];

        if (factBit(door, controllingSwitch))
            outputBuffer[2 + controllingSwitch] ^= 1;

        doorOfSwitch[controllingSwitch] = door;
        unusedSwitches[controllingSwitch >> 6] &=
            ~(1ULL << (controllingSwitch & 63));
    }

    printAnswer();
}
