#include <bits/stdc++.h>
using namespace std;

int n;

bool askOmit(const vector<int>& omit) {
    vector<char> omitted(n + 1, false);
    for (int x : omit) omitted[x] = true;

    int k = n - (int)omit.size();
    cout << "? " << k;
    for (int i = 1; i <= n; ++i) {
        if (!omitted[i]) cout << ' ' << i;
    }
    cout << '\n' << flush;

    int res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res == 1;
}

bool askSubset(const vector<int>& subset) {
    cout << "? " << subset.size();
    for (int x : subset) cout << ' ' << x;
    cout << '\n' << flush;

    int res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res == 1;
}

void solveSmall() {
    struct Perm {
        array<unsigned char, 8> p{};
    };

    vector<Perm> candidates;
    array<unsigned char, 8> p{};
    iota(p.begin(), p.begin() + n, 1);

    do {
        if (p[0] <= n / 2) {
            Perm cur;
            cur.p = p;
            candidates.push_back(cur);
        }
    } while (next_permutation(p.begin(), p.begin() + n));

    int masks = 1 << n;
    vector<int> pc(masks, 0);
    for (int mask = 1; mask < masks; ++mask) {
        pc[mask] = pc[mask >> 1] + (mask & 1);
    }

    while (candidates.size() > 1) {
        int m = (int)candidates.size();
        vector<int> yes(masks, 0);
        int sums[256];

        for (const auto& cur : candidates) {
            sums[0] = 0;
            for (int mask = 1; mask < masks; ++mask) {
                int b = __builtin_ctz((unsigned)mask);
                sums[mask] = sums[mask & (mask - 1)] + cur.p[b];
                if (sums[mask] % pc[mask] == 0) {
                    ++yes[mask];
                }
            }
        }

        int bestMask = -1;
        int bestScore = INT_MAX;
        for (int mask = 1; mask < masks; ++mask) {
            int k = pc[mask];
            if (k < 2 || k == n) continue;
            int y = yes[mask];
            if (y == 0 || y == m) continue;

            int score = max(y, m - y);
            if (score < bestScore) {
                bestScore = score;
                bestMask = mask;
            }
        }

        // Remaining permutations are indistinguishable.
        if (bestMask == -1) break;

        vector<int> subset;
        for (int i = 0; i < n; ++i) {
            if (bestMask & (1 << i)) subset.push_back(i + 1);
        }

        bool response = askSubset(subset);

        vector<Perm> next;
        next.reserve(candidates.size());

        for (const auto& cur : candidates) {
            int sum = 0;
            for (int i = 0; i < n; ++i) {
                if (bestMask & (1 << i)) sum += cur.p[i];
            }
            bool predicted = (sum % (int)subset.size() == 0);
            if (predicted == response) next.push_back(cur);
        }

        candidates.swap(next);
    }

    cout << "!";
    for (int i = 0; i < n; ++i) cout << ' ' << (int)candidates[0].p[i];
    cout << '\n' << flush;
}

void solveLarge() {
    vector<int> posValue(n + 1, 0);
    vector<int> valuePos(n + 1, 0);

    int first = 0, second = 0;
    for (int i = 1; i <= n && second == 0; ++i) {
        if (askOmit({i})) {
            if (first == 0) first = i;
            else second = i;
        }
    }

    // Arbitrarily choose one of the two globally complementary orientations.
    posValue[first] = 1;
    valuePos[1] = first;
    posValue[second] = n;
    valuePos[n] = second;

    auto locate = [&](int target, const vector<int>& fillerValues) {
        if (valuePos[target] != 0) return;

        vector<int> base;
        base.reserve(fillerValues.size());
        for (int v : fillerValues) base.push_back(valuePos[v]);

        for (int i = 1; i <= n; ++i) {
            if (posValue[i] != 0) continue;

            vector<int> omit = base;
            omit.push_back(i);

            if (askOmit(omit)) {
                posValue[i] = target;
                valuePos[target] = i;
                return;
            }
        }
    };

    int mid = n / 2;

    locate(mid,     {n});
    locate(mid + 1, {1});
    locate(2,       {mid});
    locate(n - 1,   {mid + 1});
    locate(n - 2,   {2, mid, n});
    locate(3,       {2, n - 2});
    locate(n - 3,   {2, mid + 1, n});
    locate(4,       {1, n - 2});
    locate(5,       {1, n - 3});
    locate(6,       {1, 2, 3, n - 2});
    locate(7,       {1, 2, 3, n - 3});
    locate(n - 4,   {1, 2, 4, 7});
    locate(8,       {1, 2, 3, n - 4});

    // For every k <= 8 and every residue a, construct k-1 known
    // positions whose values sum to -a modulo k.
    vector<int> filler[9][8];

    for (int k = 2; k <= 8; ++k) {
        int total = k * (k + 1) / 2;
        for (int a = 0; a < k; ++a) {
            int rem = (total + a) % k;
            int omittedValue = (rem == 0 ? k : rem);

            for (int v = 1; v <= k; ++v) {
                if (v != omittedValue) {
                    filler[k][a].push_back(valuePos[v]);
                }
            }
        }
    }

    for (int i = 1; i <= n; ++i) {
        if (posValue[i] != 0) continue;

        vector<int> candidates;
        for (int v = 1; v <= n; ++v) {
            if (valuePos[v] == 0) candidates.push_back(v);
        }

        while (candidates.size() > 1) {
            int bestK = -1;
            int bestA = -1;
            int bestScore = INT_MAX;
            int sz = (int)candidates.size();

            for (int k = 2; k <= 8; ++k) {
                for (int a = 0; a < k; ++a) {
                    int yes = 0;
                    for (int v : candidates) {
                        if (v % k == a) ++yes;
                    }

                    if (yes == 0 || yes == sz) continue;

                    int score = max(yes, sz - yes);
                    if (score < bestScore) {
                        bestScore = score;
                        bestK = k;
                        bestA = a;
                    }
                }
            }

            vector<int> subset = filler[bestK][bestA];
            subset.push_back(i);
            bool response = askSubset(subset);

            vector<int> next;
            next.reserve(candidates.size());

            for (int v : candidates) {
                bool predicted = (v % bestK == bestA);
                if (predicted == response) next.push_back(v);
            }

            candidates.swap(next);
        }

        posValue[i] = candidates[0];
        valuePos[candidates[0]] = i;
    }

    if (posValue[1] > n / 2) {
        for (int i = 1; i <= n; ++i) {
            posValue[i] = n + 1 - posValue[i];
        }
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) cout << ' ' << posValue[i];
    cout << '\n' << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n <= 8) solveSmall();
    else solveLarge();

    return 0;
}
