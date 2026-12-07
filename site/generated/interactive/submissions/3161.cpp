#include <bits/stdc++.h>
using namespace std;

const int INF = 1000000000;

int N, M, GMAX;
vector<int> memo;

size_t stateIndex(int K, int G, int a, int b, int known) {
    return (((((size_t)K * (GMAX + 1) + G) * (M + 1) + a) * (M + 1) + b) * 2 + known);
}

int solve(int K, int G, int a, int b, int known);

int futureCost(int K, int G) {
    if (K < 0 || G < 0) return INF;
    if (K == 0 || G == 0) return 0;
    return solve(K, G, 1, 0, 1);
}

int addCost(int K, int G, int a, int b, int known) {
    int result = INF;

    bool canSame = (K - a > 0) || (G - a > 0);
    bool canDifferent = (G - b > 0) || (K - b > 0);

    if (canSame) {
        result = max(result, 1 + solve(K, G, a + 1, b, known));
    }
    if (canDifferent) {
        result = max(result, 1 + solve(K, G, a, b + 1, known));
    }
    return result;
}

int anchorCost(int K, int G, int a, int b) {
    int first = futureCost(K - a, G - b);
    int second = futureCost(K - b, G - a);
    return 1 + max(first, second);
}

int solve(int K, int G, int a, int b, int known) {
    if (K < 0 || G < 0) return INF;

    bool first = (a <= K && b <= G);
    bool second = (b <= K && a <= G);

    if (!first && !second) return INF;

    if (first != second) {
        if (first) return futureCost(K - a, G - b);
        return futureCost(K - b, G - a);
    }

    if (K == 0 || G == 0) return INF;

    size_t id = stateIndex(K, G, a, b, known);
    if (memo[id] != -1) return memo[id];

    int add = addCost(K, G, a, b, known);
    int anchor = INF;
    if (known) anchor = anchorCost(K, G, a, b);

    return memo[id] = min(add, anchor);
}

bool ask(int x, int y, int &response) {
    cout << "? " << x << ' ' << y << '\n' << flush;
    if (!(cin >> response)) return false;
    if (response != 0 && response != 1) return false;
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N >> M)) return 0;

    GMAX = N - M;
    memo.assign((size_t)(M + 1) * (GMAX + 1) * (M + 1) * (M + 1) * 2, -1);

    vector<int> remaining(N);
    iota(remaining.begin(), remaining.end(), 1);

    vector<int> fake(N + 1, -1);
    vector<int> sameClass, differentClass;

    int K = M;
    int G = N - M;

    bool active = false;
    bool known = false;
    int pivot = -1;
    int knownCoin = -1;

    auto resolve = [&](bool sameClassFake) {
        int a = (int)sameClass.size();
        int b = (int)differentClass.size();

        for (int x : sameClass) fake[x] = sameClassFake ? 1 : 0;
        for (int x : differentClass) fake[x] = sameClassFake ? 0 : 1;

        if (sameClassFake) {
            K -= a;
            G -= b;
        } else {
            K -= b;
            G -= a;
        }

        if (!known) {
            known = true;
            knownCoin = sameClass[0];
        }

        active = false;
        sameClass.clear();
        differentClass.clear();
        pivot = -1;
    };

    while (true) {
        if (!active) {
            if (K == 0 || G == 0) break;

            pivot = remaining.back();
            remaining.pop_back();
            sameClass.assign(1, pivot);
            differentClass.clear();
            active = true;
        }

        int a = (int)sameClass.size();
        int b = (int)differentClass.size();

        bool first = (a <= K && b <= G);
        bool second = (b <= K && a <= G);

        if (!first && !second) return 0;

        if (first != second) {
            resolve(first);
            continue;
        }

        int add = addCost(K, G, a, b, known ? 1 : 0);
        int anchor = known ? anchorCost(K, G, a, b) : INF;

        bool useAnchor = known && anchor < add;
        if (!useAnchor && add >= INF && known) useAnchor = true;

        if (useAnchor) {
            int response;
            if (!ask(pivot, knownCoin, response)) return 0;

            int pivotType = fake[knownCoin] ^ response;
            resolve(pivotType == 1);
            continue;
        }

        if (remaining.empty()) return 0;

        int x = remaining.back();
        remaining.pop_back();

        int response;
        if (!ask(pivot, x, response)) return 0;

        if (response == 0) sameClass.push_back(x);
        else differentClass.push_back(x);
    }

    int remainingType = (K == 0 ? 0 : 1);
    for (int x : remaining) fake[x] = remainingType;

    cout << "!";
    for (int i = 1; i <= N; ++i) {
        if (fake[i] == 1) cout << ' ' << i;
    }
    cout << '\n' << flush;

    return 0;
}
