#include <bits/stdc++.h>
using namespace std;

int N, M;
vector<int> parent_, parity_, componentSize_, count0_, count1_;

int findRoot(int x) {
    if (parent_[x] == x) return x;
    int p = parent_[x];
    parent_[x] = findRoot(p);
    parity_[x] ^= parity_[p];
    return parent_[x];
}

int ask(int x, int y) {
    cout << "? " << x << ' ' << y << endl;

    int response;
    if (!(cin >> response)) exit(0);
    if (response == -1) exit(0);
    if (response != 0 && response != 1) exit(0);
    return response;
}

void unite(int x, int y, int relation) {
    int rx = findRoot(x);
    int px = parity_[x];
    int ry = findRoot(y);
    int py = parity_[y];

    if (rx == ry) return;

    int rootRelation = px ^ py ^ relation;

    if (componentSize_[rx] < componentSize_[ry]) {
        swap(rx, ry);
    }

    parent_[ry] = rx;
    parity_[ry] = rootRelation;
    componentSize_[rx] += componentSize_[ry];

    if (rootRelation == 0) {
        count0_[rx] += count0_[ry];
        count1_[rx] += count1_[ry];
    } else {
        count0_[rx] += count1_[ry];
        count1_[rx] += count0_[ry];
    }
}

vector<int> getRoots() {
    vector<int> roots;
    roots.reserve(N);

    for (int i = 1; i <= N; ++i) {
        if (findRoot(i) == i) roots.push_back(i);
    }

    return roots;
}

int cappedAdd(int a, int b) {
    return min(2, a + b);
}

bool answerIfUnique() {
    vector<int> roots = getRoots();

    int minimumCounterfeits = 0;
    for (int root : roots) {
        minimumCounterfeits += min(count0_[root], count1_[root]);
    }

    int target = M - minimumCounterfeits;
    if (target < 0) return false;

    int components = static_cast<int>(roots.size());
    vector<int> difference(components);

    for (int i = 0; i < components; ++i) {
        difference[i] = abs(count0_[roots[i]] - count1_[roots[i]]);
    }

    vector<vector<unsigned char>> suffix(
        components + 1,
        vector<unsigned char>(target + 1, 0)
    );
    suffix[components][0] = 1;

    for (int i = components - 1; i >= 0; --i) {
        int delta = difference[i];

        for (int sum = 0; sum <= target; ++sum) {
            int ways = suffix[i + 1][sum];

            if (sum >= delta) {
                ways = cappedAdd(ways, suffix[i + 1][sum - delta]);
            }

            suffix[i][sum] = static_cast<unsigned char>(ways);
        }
    }

    if (suffix[0][target] != 1) return false;

    vector<char> useLargerSide(N + 1, false);
    int remaining = target;

    for (int i = 0; i < components; ++i) {
        int delta = difference[i];

        int skipWays = suffix[i + 1][remaining];
        int takeWays =
            remaining >= delta ? suffix[i + 1][remaining - delta] : 0;

        if (takeWays == 1 && skipWays == 0) {
            useLargerSide[roots[i]] = true;
            remaining -= delta;
        }
    }

    vector<int> answer;
    answer.reserve(M);

    for (int coin = 1; coin <= N; ++coin) {
        int root = findRoot(coin);
        int counterfeitSide;

        if (count0_[root] < count1_[root]) {
            counterfeitSide = useLargerSide[root] ? 1 : 0;
        } else {
            counterfeitSide = useLargerSide[root] ? 0 : 1;
        }

        if (parity_[coin] == counterfeitSide) {
            answer.push_back(coin);
        }
    }

    if (static_cast<int>(answer.size()) != M) exit(0);

    cout << "!";
    for (int coin : answer) {
        cout << ' ' << coin;
    }
    cout << endl;

    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N >> M)) return 0;

    parent_.resize(N + 1);
    parity_.assign(N + 1, 0);
    componentSize_.assign(N + 1, 1);
    count0_.assign(N + 1, 1);
    count1_.assign(N + 1, 0);

    iota(parent_.begin(), parent_.end(), 0);

    vector<int> order(N);
    iota(order.begin(), order.end(), 1);

    uint64_t seed =
        static_cast<uint64_t>(
            chrono::steady_clock::now().time_since_epoch().count()
        );
    mt19937_64 rng(seed);
    shuffle(order.begin(), order.end(), rng);

    int nextCoin = 0;

    while (true) {
        if (answerIfUnique()) return 0;

        if (nextCoin + 1 < N) {
            int x = order[nextCoin++];
            int y = order[nextCoin++];

            int relation = ask(x, y);
            unite(x, y, relation);

            if (relation == 1 && nextCoin < N) {
                int z = order[nextCoin++];
                int secondRelation = ask(x, z);
                unite(x, z, secondRelation);
            }

            continue;
        }

        vector<int> roots = getRoots();
        if (roots.size() < 2) return 0;

        int minimumCounterfeits = 0;
        for (int root : roots) {
            minimumCounterfeits += min(count0_[root], count1_[root]);
        }

        int remaining = max(0, M - minimumCounterfeits);

        int a = -1;
        int b = -1;

        for (int root : roots) {
            if (count0_[root] == count1_[root]) {
                a = root;
                break;
            }
        }

        if (a != -1) {
            pair<int, int> best = {-1, -1};

            for (int root : roots) {
                if (root == a) continue;

                pair<int, int> key = {
                    abs(count0_[root] - count1_[root]),
                    componentSize_[root]
                };

                if (key > best) {
                    best = key;
                    b = root;
                }
            }
        } else {
            vector<tuple<int, int, int>> candidates;

            for (int root : roots) {
                int delta = abs(count0_[root] - count1_[root]);

                if (delta <= remaining) {
                    candidates.emplace_back(
                        delta, componentSize_[root], root
                    );
                }
            }

            sort(candidates.begin(), candidates.end(), greater<>());

            if (candidates.size() >= 2) {
                a = get<2>(candidates[0]);
                b = get<2>(candidates[1]);
            } else {
                a = candidates.empty() ? roots[0] : get<2>(candidates[0]);

                pair<int, int> best = {-1, -1};

                for (int root : roots) {
                    if (root == a) continue;

                    pair<int, int> key = {
                        abs(count0_[root] - count1_[root]),
                        componentSize_[root]
                    };

                    if (key > best) {
                        best = key;
                        b = root;
                    }
                }
            }
        }

        if (a == -1 || b == -1 || a == b) {
            a = roots[0];
            b = roots[1];
        }

        int relation = ask(a, b);
        unite(a, b, relation);
    }
}
