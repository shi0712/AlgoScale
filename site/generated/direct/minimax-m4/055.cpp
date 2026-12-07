#include <bits/stdc++.h>
using namespace std;

struct Run {
    int l, r;
    char c;
};

struct Candidate {
    int r;
    int weight;
    int next;
    bool needLeft;
    bool needRight;
};

struct Value {
    int score;
    int count;
};

static inline bool better(const Value& a, const Value& b) {
    if (a.score != b.score) return a.score > b.score;
    return a.count > b.count;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        string s;
        int K;
        cin >> s >> K;

        const int n = (int)s.size();
        const int N = n + K;

        vector<Run> runs;
        for (int i = 0; i < n;) {
            int j = i;
            while (j < n && s[j] == s[i]) ++j;
            runs.push_back({i, j - 1, s[i]});
            i = j;
        }

        vector<int> head(N, -1);
        vector<Candidate> candidates;
        candidates.reserve(6 * (int)runs.size() + K);

        auto addCandidate = [&](int l, int r, int weight,
                                bool needLeft, bool needRight) {
            candidates.push_back({r, weight, head[l], needLeft, needRight});
            head[l] = (int)candidates.size() - 1;
        };

        auto addBlock = [&](int l, int r, char target) {
            bool needLeft = (l > 0 && s[l - 1] == target);
            bool needRight = (r + 1 < n && s[r + 1] == target);
            addCandidate(l, r, r - l + 1, needLeft, needRight);
        };

        const int m = (int)runs.size();

        // Blocks consisting of a double run and one adjacent character.
        for (int i = 0; i < m; ++i) {
            int len = runs[i].r - runs[i].l + 1;
            if (len != 2) continue;

            if (i + 1 < m) {
                addBlock(runs[i].l, runs[i + 1].l, runs[i].c);
            }
            if (i > 0) {
                addBlock(runs[i - 1].r, runs[i].r, runs[i].c);
            }
        }

        // Blocks formed by a singleton run between equal-character runs.
        for (int i = 1; i + 1 < m; ++i) {
            int middleLength = runs[i].r - runs[i].l + 1;
            if (middleLength != 1) continue;
            if (runs[i - 1].c != runs[i + 1].c) continue;

            char target = runs[i - 1].c;

            int leftChoices =
                (runs[i - 1].r - runs[i - 1].l + 1 == 2) ? 2 : 1;
            int rightChoices =
                (runs[i + 1].r - runs[i + 1].l + 1 == 2) ? 2 : 1;

            for (int a = 0; a < leftChoices; ++a) {
                // a = 0: suffix of length one, a = 1: the whole run.
                int l = (a == 0) ? runs[i - 1].r : runs[i - 1].l;

                for (int b = 0; b < rightChoices; ++b) {
                    // b = 0: prefix of length one, b = 1: the whole run.
                    int r = (b == 0) ? runs[i + 1].l : runs[i + 1].r;
                    addBlock(l, r, target);
                }
            }
        }

        // Artificial zero-score blocks after the original string.
        for (int j = 0; j < K; ++j) {
            addCandidate(n + j, n + j, 0, false, false);
        }

        vector<Value> end0(N), end1(N);

        auto runDP = [&](int lambda) -> Value {
            const int NEG = -1000000000;

            for (Value& v : end0) v = {NEG, -1};
            for (Value& v : end1) v = {NEG, -1};

            // Best sequence whose last block does not need a right neighbor
            // and ends before the current start position.
            Value prefix0{0, 0};
            Value answer{0, 0};

            for (int l = 0; l < N; ++l) {
                if (l > 0 && end0[l - 1].score != NEG &&
                    better(end0[l - 1], prefix0)) {
                    prefix0 = end0[l - 1];
                }

                for (int id = head[l]; id != -1; id = candidates[id].next) {
                    const Candidate& c = candidates[id];

                    Value predecessor;

                    if (c.needLeft) {
                        // The previous block must end exactly at l - 1.
                        // A block needing its right neighbor would create
                        // a circular dependency, so only end0 is allowed.
                        if (l == 0 || end0[l - 1].score == NEG) continue;
                        predecessor = end0[l - 1];
                    } else {
                        predecessor = prefix0;

                        // A block needing its right neighbor can be followed
                        // only by a block starting immediately after it.
                        if (l > 0 && end1[l - 1].score != NEG &&
                            better(end1[l - 1], predecessor)) {
                            predecessor = end1[l - 1];
                        }
                    }

                    Value current{
                        predecessor.score + c.weight - lambda,
                        predecessor.count + 1
                    };

                    Value& destination = c.needRight ? end1[c.r] : end0[c.r];

                    if (destination.score == NEG || better(current, destination)) {
                        destination = current;
                    }

                    if (!c.needRight && better(current, answer)) {
                        answer = current;
                    }
                }
            }

            return answer;
        };

        // The useful penalty range is small because every real block has
        // weight at most five. Dummy blocks have weight zero.
        const int LOW = -5;
        const int HIGH = 5;

        array<Value, 11> cache;
        array<bool, 11> seen{};

        auto getValue = [&](int lambda) -> Value {
            int index = lambda - LOW;
            if (!seen[index]) {
                cache[index] = runDP(lambda);
                seen[index] = true;
            }
            return cache[index];
        };

        int low = LOW;
        int high = HIGH;

        while (low < high) {
            int mid = low + (high - low + 1) / 2;
            if (getValue(mid).count >= K) {
                low = mid;
            } else {
                high = mid - 1;
            }
        }

        Value result = getValue(low);
        long long answer = result.score + 1LL * low * K;

        cout << answer << '\n';
    }

    return 0;
}
