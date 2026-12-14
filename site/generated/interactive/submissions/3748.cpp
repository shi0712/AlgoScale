#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    static int descRank[2005];
    static int invSuffix[2005];

    for (int r = 1; r <= n; ++r) {
        int m = r - 1;
        int t = 0;

        if (m > 0) {
            int cand[2005], nextCand[2005];
            int s = m + 1;
            for (int i = 0; i < s; ++i) cand[i] = i;

            while (s > 1) {
                int lowerPos[2005];
                int ptr = 0;
                for (int x = 0; x <= m + 1; ++x) {
                    while (ptr < s && cand[ptr] < x) ++ptr;
                    lowerPos[x] = ptr;
                }

                const int K = (s + 63) >> 6;
                uint64_t bits[35] = {};
                uint64_t bestBits[35] = {};

                int cnt = 0;
                for (int j = 0; j < s; ++j) {
                    if (cand[j] & 1) {
                        bits[j >> 6] |= (1ULL << (j & 63));
                        ++cnt;
                    }
                }

                int bestL = -1;
                int bestScore = INT_MAX;

                if (cnt > 0 && cnt < s) {
                    bestScore = abs(2 * cnt - s);
                    bestL = 1;
                    for (int k = 0; k < K; ++k) bestBits[k] = bits[k];
                }

                const int theoreticalBest = (s & 1);

                for (int l = 2; l <= m && bestScore > theoreticalBest; ++l) {
                    int threshold = descRank[l - 1];
                    int j0 = lowerPos[threshold];

                    if (j0 < s) {
                        int startWord = j0 >> 6;
                        int offset = j0 & 63;
                        int onesBefore = 0;

                        uint64_t lastMask = (s & 63)
                            ? ((1ULL << (s & 63)) - 1ULL)
                            : ~0ULL;

                        for (int k = startWord; k < K; ++k) {
                            uint64_t mask = (k == startWord)
                                ? (~0ULL << offset)
                                : ~0ULL;
                            if (k == K - 1) mask &= lastMask;

                            onesBefore += __builtin_popcountll(bits[k] & mask);
                            bits[k] ^= mask;
                        }

                        cnt += (s - j0) - 2 * onesBefore;
                    }

                    if (cnt > 0 && cnt < s) {
                        int score = abs(2 * cnt - s);
                        if (score < bestScore) {
                            bestScore = score;
                            bestL = l;
                            for (int k = 0; k < K; ++k) bestBits[k] = bits[k];
                        }
                    }
                }

                cout << "? " << bestL << ' ' << r << '\n' << flush;

                int response;
                if (!(cin >> response) || response < 0) return 0;

                int needed = response ^ invSuffix[bestL];

                int ns = 0;
                for (int j = 0; j < s; ++j) {
                    int value = int((bestBits[j >> 6] >> (j & 63)) & 1ULL);
                    if (value == needed) nextCand[ns++] = cand[j];
                }

                s = ns;
                for (int j = 0; j < s; ++j) cand[j] = nextCand[j];
            }

            t = cand[0];
        }

        int cumulative = 0;
        for (int i = m; i >= 1; --i) {
            if (descRank[i] <= t) cumulative ^= 1;
            invSuffix[i] ^= cumulative;
        }
        invSuffix[r] = 0;

        for (int i = 1; i <= m; ++i) {
            if (descRank[i] > t) ++descRank[i];
        }
        descRank[r] = t + 1;
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << (n + 1 - descRank[i]);
    }
    cout << '\n' << flush;

    return 0;
}
