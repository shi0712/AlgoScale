#include <bits/stdc++.h>
using namespace std;

using i128 = __int128_t;

struct Candidate {
    int pos;
    int bit; // last honesty bit: 0 = dishonest, 1 = honest
    int run; // current run length: 1 or 2
};

static i128 abs128(i128 x) {
    return x < 0 ? -x : x;
}

static i128 floorDiv2(i128 x) {
    if (x >= 0) return x / 2;
    return -((-x + 1) / 2);
}

static vector<Candidate> applyAnswer(
    const vector<Candidate>& cur,
    int ql, int qr,
    int z
) {
    vector<Candidate> nxt;
    nxt.reserve(cur.size());

    for (int i = 0; i < (int)cur.size(); ++i) {
        const auto& c = cur[i];
        int q = (i >= ql && i <= qr) ? 1 : 0;
        int hnew = z ^ q;

        if (c.run == 2 && hnew == c.bit) {
            continue;
        }

        int newRun = (hnew == c.bit) ? 2 : 1;
        nxt.push_back({c.pos, hnew, newRun});
    }

    return nxt;
}

static vector<int> applyAnswerExact(
    const vector<int>& cur,
    int ql, int qr,
    int z
) {
    vector<int> nxt;
    nxt.reserve(cur.size());

    for (int i = 0; i < (int)cur.size(); ++i) {
        int code = cur[i];
        int tmp = code - 1;
        int bit = tmp / 2;
        int run = (tmp % 2) + 1;

        int q = (i >= ql && i <= qr) ? 1 : 0;
        int hnew = z ^ q;

        if (run == 2 && hnew == bit) continue;

        int newRun = (hnew == bit) ? 2 : 1;
        int newCode = 2 * hnew + newRun;
        nxt.push_back(newCode);
    }

    return nxt;
}

static bool findExactMove(
    const vector<Candidate>& cand,
    int& outL,
    int& outR
) {
    int m = (int)cand.size();
    if (m <= 2) return false;

    vector<int> state(m);
    for (int i = 0; i < m; ++i) {
        state[i] = 2 * cand[i].bit + cand[i].run;
    }

    auto encode = [](const vector<int>& v) -> unsigned long long {
        unsigned long long code = v.size();
        for (int x : v) code = code * 5ULL + (unsigned long long)x;
        return code;
    };

    unordered_map<unsigned long long, char> memo;
    memo.reserve(1 << 16);

    function<bool(const vector<int>&, int)> canWin =
        [&](const vector<int>& v, int depth) -> bool {
            if ((int)v.size() <= 2) return true;
            if (depth == 0) return false;

            unsigned long long code = encode(v);
            unsigned long long key = (code << 5) | (unsigned long long)depth;

            auto itMemo = memo.find(key);
            if (itMemo != memo.end()) return itMemo->second == 2;

            int k = (int)v.size();

            for (int l = 0; l < k; ++l) {
                for (int r = l; r < k; ++r) {
                    vector<int> ch0 = applyAnswerExact(v, l, r, 0);
                    vector<int> ch1 = applyAnswerExact(v, l, r, 1);

                    bool ok0 = ch0.empty() || canWin(ch0, depth - 1);
                    if (!ok0) continue;

                    bool ok1 = ch1.empty() || canWin(ch1, depth - 1);
                    if (!ok1) continue;

                    memo[key] = 2;
                    return true;
                }
            }

            memo[key] = 1;
            return false;
        };

    int bestDepth = -1;
    for (int d = 1; d <= 10; ++d) {
        if (canWin(state, d)) {
            bestDepth = d;
            break;
        }
    }

    if (bestDepth == -1) return false;

    for (int l = 0; l < m; ++l) {
        for (int r = l; r < m; ++r) {
            vector<int> ch0 = applyAnswerExact(state, l, r, 0);
            vector<int> ch1 = applyAnswerExact(state, l, r, 1);

            bool ok0 = ch0.empty() || canWin(ch0, bestDepth - 1);
            if (!ok0) continue;

            bool ok1 = ch1.empty() || canWin(ch1, bestDepth - 1);
            if (!ok1) continue;

            outL = l;
            outR = r;
            return true;
        }
    }

    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    const int MAXF = 125;
    vector<i128> fib(MAXF + 1, 0);
    fib[0] = 0;
    fib[1] = 1;
    for (int i = 2; i <= MAXF; ++i) {
        fib[i] = fib[i - 1] + fib[i - 2];
    }

    vector<Candidate> cand;
    cand.reserve(n);

    // First query: full interval. It cannot eliminate anyone, but initializes
    // every candidate's last honesty bit.
    {
        cout << "? 1 " << n << endl;
        int raised;
        if (!(cin >> raised)) return 0;
        if (raised == -1) return 0;

        int z = (raised == n) ? 1 : 0;
        int bit = z ^ 1; // q = 1 for the full interval

        cand.reserve(n);
        for (int pos = 1; pos <= n; ++pos) {
            cand.push_back({pos, bit, 1});
        }
    }

    int remainingHorizon = 99; // batch horizon is 100 including the first query

    while ((int)cand.size() > 2) {
        int m = (int)cand.size();

        int qlIdx = 0, qrIdx = 0;
        bool haveQuery = false;

        // For small remaining sets, solve exactly by minimax.
        if (m <= 6) {
            haveQuery = findExactMove(cand, qlIdx, qrIdx);
        }

        if (!haveQuery) {
            if (remainingHorizon <= 0) remainingHorizon = 100;
            int R = remainingHorizon;

            vector<i128> delta(m);
            i128 total = 0;
            i128 sumF0 = 0;

            for (int i = 0; i < m; ++i) {
                i128 F0, F1;
                const auto& c = cand[i];

                if (c.run == 2) {
                    int allowed = 1 - c.bit;
                    i128 w = fib[R + 1];
                    F0 = (allowed == 0 ? w : 0);
                    F1 = (allowed == 1 ? w : 0);
                } else {
                    i128 sameWeight = fib[R];
                    i128 flipWeight = fib[R + 1];

                    if (c.bit == 0) {
                        F0 = sameWeight;
                        F1 = flipWeight;
                    } else {
                        F0 = flipWeight;
                        F1 = sameWeight;
                    }
                }

                total += F0 + F1;
                sumF0 += F0;
                delta[i] = F1 - F0;
            }

            set<pair<i128, int>> prefSet;
            prefSet.insert({0, 0});

            i128 prefix = 0;
            i128 bestErr = -1;
            int bestI = 0;
            int bestJ = 1;

            for (int j = 1; j <= m; ++j) {
                prefix += delta[j - 1];

                // We want a previous prefix value Pi such that
                // 2 * (sumF0 + prefix - Pi) is close to total.
                i128 numerator = 2 * (prefix + sumF0) - total;
                i128 floorV = floorDiv2(numerator);
                i128 ceilV = floorV;
                if (numerator != 2 * floorV) ++ceilV;

                auto it = prefSet.lower_bound({ceilV, -1});

                auto checkIt = [&](set<pair<i128, int>>::iterator iter) {
                    if (iter == prefSet.end()) return;
                    i128 Pi = iter->first;
                    int idx = iter->second;
                    i128 subSum = prefix - Pi;
                    i128 err = abs128(2 * (sumF0 + subSum) - total);

                    if (bestErr < 0 || err < bestErr) {
                        bestErr = err;
                        bestI = idx;
                        bestJ = j;
                    }
                };

                checkIt(it);
                if (it != prefSet.begin()) {
                    auto itPrev = prev(it);
                    checkIt(itPrev);
                }

                prefSet.insert({prefix, j});
            }

            qlIdx = bestI;
            qrIdx = bestJ - 1;
            haveQuery = true;
        }

        int L = cand[qlIdx].pos;
        int Rpos = cand[qrIdx].pos;
        long long len = (long long)Rpos - L + 1;

        cout << "? " << L << ' ' << Rpos << endl;

        long long raised;
        if (!(cin >> raised)) return 0;
        if (raised == -1) return 0;

        int z = (raised == len) ? 1 : 0;

        cand = applyAnswer(cand, qlIdx, qrIdx, z);

        if (remainingHorizon > 0) --remainingHorizon;
    }

    if ((int)cand.size() >= 1) {
        cout << "! " << cand[0].pos << endl;
        int ok;
        if (!(cin >> ok)) return 0;
        if (ok == -1) return 0;

        if (ok == 0 && (int)cand.size() >= 2) {
            cout << "! " << cand[1].pos << endl;
            int ok2;
            if (!(cin >> ok2)) return 0;
            if (ok2 == -1) return 0;
        }
    }

    cout << "#" << endl;
    return 0;
}
