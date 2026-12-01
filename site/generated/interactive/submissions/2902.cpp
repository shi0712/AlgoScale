#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> parent(n + 1, 1), depth(n + 1, 0);
    vector<vector<int>> children(n + 1), adj(n + 1);

    for (int v = 2; v <= n; ++v) {
        if (!(cin >> parent[v])) return 0;
        depth[v] = depth[parent[v]] + 1;
        children[parent[v]].push_back(v);
        adj[parent[v]].push_back(v);
        adj[v].push_back(parent[v]);
    }

    vector<int> first(n + 1, -1), euler;
    euler.reserve(2 * n - 1);

    vector<pair<int, int>> stack;
    stack.reserve(n);
    stack.push_back({1, 0});
    first[1] = 0;
    euler.push_back(1);

    while (!stack.empty()) {
        int v = stack.back().first;
        int &i = stack.back().second;

        if (i < (int)children[v].size()) {
            int w = children[v][i++];
            first[w] = (int)euler.size();
            euler.push_back(w);
            stack.push_back({w, 0});
        } else {
            stack.pop_back();
            if (!stack.empty()) euler.push_back(stack.back().first);
        }
    }

    const int eulerSize = (int)euler.size();
    vector<int> lg(eulerSize + 1);
    for (int i = 2; i <= eulerSize; ++i) lg[i] = lg[i / 2] + 1;

    const int RMQLOG = lg[eulerSize] + 1;
    vector<vector<int>> rmq(RMQLOG, vector<int>(eulerSize));
    rmq[0] = euler;

    for (int j = 1; j < RMQLOG; ++j) {
        int half = 1 << (j - 1);
        int len = half << 1;
        for (int i = 0; i + len <= eulerSize; ++i) {
            int a = rmq[j - 1][i];
            int b = rmq[j - 1][i + half];
            rmq[j][i] = depth[a] <= depth[b] ? a : b;
        }
    }

    auto lca = [&](int a, int b) {
        int left = first[a], right = first[b];
        if (left > right) swap(left, right);
        int j = lg[right - left + 1];
        int x = rmq[j][left];
        int y = rmq[j][right - (1 << j) + 1];
        return depth[x] <= depth[y] ? x : y;
    };

    auto distanceBetween = [&](int a, int b) {
        int c = lca(a, b);
        return depth[a] + depth[b] - 2 * depth[c];
    };

    int LOG = 1;
    while ((1 << LOG) <= n) ++LOG;

    vector<vector<int>> up(LOG, vector<int>(n + 1, 1));
    for (int v = 1; v <= n; ++v) up[0][v] = parent[v];

    for (int j = 1; j < LOG; ++j) {
        for (int v = 1; v <= n; ++v) {
            up[j][v] = up[j - 1][up[j - 1][v]];
        }
    }

    auto jumpUp = [&](int v, int steps) {
        for (int j = 0; j < LOG; ++j) {
            if (steps & (1 << j)) v = up[j][v];
        }
        return v;
    };

    vector<int> candidates(n);
    iota(candidates.begin(), candidates.end(), 1);

    vector<int> subtreeCount(n + 1);
    vector<int> centerMark(n + 1);
    vector<int> bfsMark(n + 1);
    vector<int> evaluationStamp(n + 1);
    vector<int> cachedValue(n + 1);
    vector<int> cachedRadius(n + 1);

    vector<int> distances;
    distances.reserve(n);

    int centerStamp = 0;
    int bfsStamp = 0;
    int roundStamp = 0;

    mt19937 rng(712367821u);

    while (candidates.size() > 1) {
        const int m = (int)candidates.size();

        fill(subtreeCount.begin(), subtreeCount.end(), 0);
        for (int v : candidates) subtreeCount[v] = 1;
        for (int v = n; v >= 2; --v) {
            subtreeCount[parent[v]] += subtreeCount[v];
        }

        int centroid = 1;
        int centroidValue = m;

        for (int v = 1; v <= n; ++v) {
            int largestPart = m - subtreeCount[v];
            for (int w : children[v]) {
                largestPart = max(largestPart, subtreeCount[w]);
            }
            if (largestPart < centroidValue) {
                centroidValue = largestPart;
                centroid = v;
            }
        }

        vector<int> centers;
        ++centerStamp;

        auto addCenter = [&](int v) {
            if (centerMark[v] != centerStamp) {
                centerMark[v] = centerStamp;
                centers.push_back(v);
            }
        };

        bool exhaustive = (1LL * n * m <= 3000000LL);

        if (exhaustive) {
            centers.reserve(n);
            for (int v = 1; v <= n; ++v) addCenter(v);
        } else {
            addCenter(centroid);
            addCenter(1);

            ++bfsStamp;
            queue<int> q;
            q.push(centroid);
            bfsMark[centroid] = bfsStamp;

            while (!q.empty() && (int)centers.size() < 64) {
                int v = q.front();
                q.pop();
                addCenter(v);

                for (int w : adj[v]) {
                    if (bfsMark[w] != bfsStamp) {
                        bfsMark[w] = bfsStamp;
                        q.push(w);
                    }
                }
            }

            int evenly = min(m, 64);
            for (int i = 0; i < evenly; ++i) {
                int index = (int)(1LL * i * m / evenly);
                addCenter(candidates[index]);
            }

            for (int i = 0; i < 64; ++i) {
                addCenter(candidates[rng() % m]);
            }

            for (int i = 0; i < 64; ++i) {
                int a = candidates[rng() % m];
                int b = candidates[rng() % m];
                addCenter(lca(a, b));
            }

            for (int i = 0; i < 48; ++i) {
                int v = candidates[rng() % m];
                int steps = (int)(rng() % (depth[v] + 1));
                addCenter(jumpUp(v, steps));
            }

            for (int i = 0; i < 16; ++i) {
                addCenter(1 + (int)(rng() % n));
            }

            int a = candidates[0];
            int b = a;
            int farthest = -1;

            for (int v : candidates) {
                int d = distanceBetween(a, v);
                if (d > farthest) {
                    farthest = d;
                    b = v;
                }
            }

            int c = b;
            farthest = -1;

            for (int v : candidates) {
                int d = distanceBetween(b, v);
                if (d > farthest) {
                    farthest = d;
                    c = v;
                }
            }

            int z = lca(b, c);
            int upLength = depth[b] - depth[z];
            int downLength = depth[c] - depth[z];
            int pathLength = upLength + downLength;
            int take = min(pathLength + 1, 96);

            for (int i = 0; i < take; ++i) {
                int position = take == 1 ? 0 :
                    (int)(1LL * i * pathLength / (take - 1));

                int v;
                if (position <= upLength) {
                    v = jumpUp(b, position);
                } else {
                    int fromLca = position - upLength;
                    v = jumpUp(c, downLength - fromLca);
                }
                addCenter(v);
            }
        }

        ++roundStamp;

        auto evaluate = [&](int center) {
            if (evaluationStamp[center] == roundStamp) {
                return pair<int, int>{cachedValue[center],
                                      cachedRadius[center]};
            }

            distances.resize(m);
            for (int i = 0; i < m; ++i) {
                distances[i] = distanceBetween(center, candidates[i]);
            }

            int middle = m / 2;
            nth_element(distances.begin(),
                        distances.begin() + middle,
                        distances.end());

            int medianDistance = distances[middle];
            int strictlyLess = 0;
            int atMost = 0;

            for (int d : distances) {
                strictlyLess += (d < medianDistance);
                atMost += (d <= medianDistance);
            }

            int bestValue = INT_MAX;
            int bestRadius = -1;

            if (strictlyLess > 0 && strictlyLess < m) {
                bestValue = max(strictlyLess, m - strictlyLess);
                bestRadius = medianDistance - 1;
            }

            if (atMost > 0 && atMost < m) {
                int value = max(atMost, m - atMost);
                if (value < bestValue) {
                    bestValue = value;
                    bestRadius = medianDistance;
                }
            }

            evaluationStamp[center] = roundStamp;
            cachedValue[center] = bestValue;
            cachedRadius[center] = bestRadius;
            return pair<int, int>{bestValue, bestRadius};
        };

        const int optimalValue = (m + 1) / 2;
        int bestValue = INT_MAX;
        int bestCenter = -1;
        int bestRadius = -1;

        for (int center : centers) {
            auto [value, radius] = evaluate(center);
            if (radius >= 0 && value < bestValue) {
                bestValue = value;
                bestCenter = center;
                bestRadius = radius;
            }
            if (bestValue == optimalValue) break;
        }

        if (!exhaustive && bestCenter != -1 &&
            bestValue > optimalValue) {
            int current = bestCenter;

            for (int iteration = 0; iteration < 64; ++iteration) {
                int nextCenter = -1;
                int nextValue = bestValue;
                int nextRadius = -1;

                for (int w : adj[current]) {
                    auto [value, radius] = evaluate(w);
                    if (radius >= 0 && value < nextValue) {
                        nextValue = value;
                        nextCenter = w;
                        nextRadius = radius;
                    }
                }

                if (nextCenter == -1) break;

                current = nextCenter;
                bestCenter = nextCenter;
                bestValue = nextValue;
                bestRadius = nextRadius;

                if (bestValue == optimalValue) break;
            }
        }

        if (bestCenter == -1 || bestRadius < 0 ||
            bestRadius > n) {
            bestCenter = candidates[0];
            bestRadius = 0;
        }

        cout << "? " << bestCenter << ' ' << bestRadius << '\n';
        cout.flush();

        int response;
        if (!(cin >> response)) return 0;
        if (response != 0 && response != 1) return 0;

        vector<int> nextCandidates;
        nextCandidates.reserve(m);

        for (int v : candidates) {
            bool inside =
                distanceBetween(bestCenter, v) <= bestRadius;
            if (inside == (response == 1)) {
                nextCandidates.push_back(v);
            }
        }

        if (nextCandidates.empty() ||
            nextCandidates.size() == candidates.size()) {
            return 0;
        }

        candidates.swap(nextCandidates);
    }

    cout << "! " << candidates[0] << '\n';
    cout.flush();
    return 0;
}
