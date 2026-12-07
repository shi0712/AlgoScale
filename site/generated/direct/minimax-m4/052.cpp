#include <bits/stdc++.h>
using namespace std;

using ll = long long;

const ll NEG = -(1LL << 60);

class FastScanner {
    static constexpr size_t BUFFER_SIZE = 1 << 20;
    char buffer[BUFFER_SIZE];
    size_t pos = 0, len = 0;

    char nextChar() {
        if (pos == len) {
            len = fread(buffer, 1, BUFFER_SIZE, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buffer[pos++];
    }

public:
    bool readInt(int &x) {
        char c = nextChar();
        while (c && c <= ' ') c = nextChar();
        if (!c) return false;

        x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = nextChar();
        }
        return true;
    }
};

struct Item {
    array<int, 11> w{};
};

/*
    Adds one weight class to a knapsack DP.

    f[c] is the value of choosing exactly c items from this class.
    The caller provides f in concave form, so the optimal transition
    index is monotone and can be found with divide and conquer.
*/
vector<ll> addGroup(const vector<ll> &oldDP, int p,
                    const vector<ll> &f, int K) {
    int m = static_cast<int>(f.size()) - 1;
    if (m == 0) return oldDP;

    vector<ll> newDP(K + 1, NEG);

    for (int rem = 0; rem < p && rem <= K; ++rem) {
        int len = (K - rem) / p + 1;

        vector<ll> a(len);
        for (int q = 0; q < len; ++q) {
            a[q] = oldDP[rem + p * q];
        }

        auto solve = [&](auto &self, int left, int right,
                         int optLeft, int optRight) -> void {
            if (left > right) return;

            int mid = (left + right) / 2;

            int lo = max(optLeft, mid - m);
            int hi = min(optRight, mid);

            if (lo > hi) {
                lo = max(0, mid - m);
                hi = min(len - 1, mid);
            }

            ll best = NEG;
            int bestPos = lo;

            for (int j = lo; j <= hi; ++j) {
                ll value = a[j] + f[mid - j];
                if (value > best) {
                    best = value;
                    bestPos = j;
                }
            }

            if (best < NEG / 2) best = NEG;
            newDP[rem + p * mid] = best;

            self(self, left, mid - 1, optLeft, bestPos);
            self(self, mid + 1, right, bestPos, optRight);
        };

        solve(solve, 0, len - 1, 0, len - 1);
    }

    return newDP;
}

int main() {
    FastScanner fs;

    int n, k;
    if (!fs.readInt(n)) return 0;
    fs.readInt(k);

    vector<Item> items[11];

    ll totalPower = 0;
    ll fullBonus = 0;

    for (int i = 0; i < n; ++i) {
        int p;
        fs.readInt(p);

        Item x;
        x.w.fill(0);
        for (int j = 1; j <= p; ++j) {
            fs.readInt(x.w[j]);
        }

        items[p].push_back(x);
        totalPower += p;
        fullBonus += x.w[p];
    }

    if (totalPower <= k) {
        printf("%lld\n", fullBonus);
        return 0;
    }

    if (k == 0) {
        printf("0\n");
        return 0;
    }

    /*
        Sort every weight class by full bonus.
        Then choosing c normal items from a class means taking
        the c largest full bonuses.
    */
    for (int p = 1; p <= 10; ++p) {
        sort(items[p].begin(), items[p].end(),
             [p](const Item &a, const Item &b) {
                 return a.w[p] > b.w[p];
             });
    }

    vector<ll> fullPrefix[11];
    vector<ll> normalFunction[11];

    for (int p = 1; p <= 10; ++p) {
        int cnt = static_cast<int>(items[p].size());

        fullPrefix[p].assign(cnt + 1, 0);
        for (int i = 0; i < cnt; ++i) {
            fullPrefix[p][i + 1] =
                fullPrefix[p][i] + items[p][i].w[p];
        }

        int cap = min(cnt, k / p);
        normalFunction[p].assign(fullPrefix[p].begin(),
                                 fullPrefix[p].begin() + cap + 1);
    }

    vector<ll> base(k + 1, NEG);
    base[0] = 0;

    /*
        pre[p]  = DP using classes 1..p-1
        suff[p] = DP using classes p..10
    */
    vector<vector<ll>> pre(12), suff(12);

    pre[1] = base;
    for (int p = 1; p <= 10; ++p) {
        pre[p + 1] = addGroup(pre[p], p, normalFunction[p], k);
    }

    suff[11] = base;
    for (int p = 10; p >= 1; --p) {
        suff[p] = addGroup(suff[p + 1], p, normalFunction[p], k);
    }

    /*
        An exact fill of k is possible without any partial item.
    */
    ll answer = 0;
    if (pre[11][k] > NEG / 2) {
        answer = pre[11][k];
    }

    /*
        Try every possible weight class p for the partial item.
        D_p is the normal knapsack DP excluding the whole class p.
    */
    for (int p = 2; p <= 10; ++p) {
        if (items[p].empty()) continue;

        vector<ll> withoutP;

        if (p <= 5) {
            withoutP = suff[p + 1];
            for (int g = 1; g < p; ++g) {
                withoutP = addGroup(withoutP, g, normalFunction[g], k);
            }
        } else {
            withoutP = pre[p];
            for (int g = p + 1; g <= 10; ++g) {
                withoutP = addGroup(withoutP, g, normalFunction[g], k);
            }
        }

        int cnt = static_cast<int>(items[p].size());

        for (int r = 1; r < p && r <= k; ++r) {
            int target = k - r;

            /*
                suffix[c] = max partial bonus among items with index >= c
                in the endpoint-sorted order.
            */
            vector<ll> suffix(cnt + 1, NEG);
            for (int i = cnt - 1; i >= 0; --i) {
                suffix[i] = max(suffix[i + 1],
                                static_cast<ll>(items[p][i].w[r]));
            }

            ll bestDifference = NEG;
            int limit = min(cnt - 1, target / p);

            for (int c = 0; c <= limit; ++c) {
                /*
                    Choose c normal items and one partial item from class p.

                    If the partial item is after the first c endpoint values,
                    the normal value is prefix[c].

                    Otherwise, remove it from the first c+1 endpoint values,
                    giving prefix[c+1] - endpointValue + partialValue.
                */
                ll endpoint = items[p][c].w[p];
                ll partial = items[p][c].w[r];

                bestDifference = max(bestDifference, partial - endpoint);

                ll option1 = fullPrefix[p][c] + suffix[c + 1];
                ll option2 = fullPrefix[p][c + 1] + bestDifference;
                ll specialValue = max(option1, option2);

                int remainingWeight = target - p * c;
                if (withoutP[remainingWeight] <= NEG / 2) continue;

                answer = max(answer,
                             withoutP[remainingWeight] + specialValue);
            }
        }
    }

    printf("%lld\n", answer);
    return 0;
}
