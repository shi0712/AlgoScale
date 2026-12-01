#include <bits/stdc++.h>
using namespace std;

using ll = long long;

static int n;
static vector<int> adj[1005], children[1005], preorder;
static int parentNode[1005], chunkIndex[1005];
static ll pathSum[1005];
static bool inChunk[1005];

static ll querySum(const vector<pair<int, ll>>& nodes) {
    ll k = 0;
    for (auto [u, count] : nodes) k += count;

    string output = "? 1 " + to_string(k);
    for (auto [u, count] : nodes) {
        string token = " " + to_string(u);
        for (ll i = 0; i < count; ++i) output += token;
    }
    output += '\n';

    fwrite(output.data(), 1, output.size(), stdout);
    fflush(stdout);

    ll result;
    if (scanf("%lld", &result) != 1) exit(0);
    return result;
}

static void queryFlip(int u) {
    string output = "? 2 " + to_string(u) + "\n";
    fwrite(output.data(), 1, output.size(), stdout);
    fflush(stdout);
}

struct RootClass {
    int branch;
    ll sigma;
    int representative;
    vector<int> candidates;
};

static vector<ll> assignWeights(const vector<RootClass>& classes) {
    int d = (int)classes.size();
    vector<int> bySign[2];
    int rootClass = -1;

    for (int i = 0; i < d; ++i) {
        if (classes[i].branch == -1) {
            rootClass = i;
        } else {
            bySign[classes[i].sigma > 0 ? 0 : 1].push_back(i);
        }
    }

    for (int s = 0; s < 2; ++s) {
        sort(bySign[s].begin(), bySign[s].end(), [&](int x, int y) {
            return classes[x].candidates.size() >
                   classes[y].candidates.size();
        });
    }

    int rootSign = -1;
    if (rootClass != -1) {
        rootSign = classes[rootClass].sigma > 0 ? 0 : 1;
    }

    vector<ll> answer;
    int maximumBins = min(60, max(1, d));

    for (int bins = maximumBins; bins >= 1 && answer.empty(); --bins) {
        for (int shift = 1; shift >= 0 && answer.empty(); --shift) {
            if (shift == 1 && rootClass == -1) continue;

            vector<ll> weight(d, 0);
            ll cost = 0;

            for (int sign = 0; sign < 2; ++sign) {
                if (bySign[sign].empty()) continue;

                int usedBins = min((int)bySign[sign].size(), bins);
                vector<ll> load(usedBins, 0);
                vector<int> count(usedBins, 0);
                vector<vector<int>> bucket(usedBins);

                for (int index : bySign[sign]) {
                    int best = 0;
                    for (int j = 1; j < usedBins; ++j) {
                        if (load[j] < load[best] ||
                            (load[j] == load[best] &&
                             count[j] < count[best])) {
                            best = j;
                        }
                    }
                    load[best] += classes[index].candidates.size();
                    ++count[best];
                    bucket[best].push_back(index);
                }

                vector<int> order(usedBins);
                iota(order.begin(), order.end(), 0);
                sort(order.begin(), order.end(), [&](int x, int y) {
                    return count[x] > count[y];
                });

                int base = (shift == 1 && sign == rootSign) ? 1 : 0;
                for (int rank = 0; rank < usedBins; ++rank) {
                    int bucketIndex = order[rank];
                    ll w = rank + base;
                    for (int index : bucket[bucketIndex]) {
                        weight[index] = w;
                    }
                    cost += w * count[bucketIndex];
                }
            }

            if (cost == 0) {
                int index = -1;
                if (!bySign[0].empty()) index = bySign[0][0];
                else if (!bySign[1].empty()) index = bySign[1][0];

                if (index != -1) {
                    weight[index] = 1;
                    cost = 1;
                }
            }

            if (1 <= cost && cost <= n) answer = weight;
        }
    }

    if (answer.empty()) {
        answer.assign(d, 0);
        for (int i = 0; i < d; ++i) {
            if (classes[i].branch != -1) {
                answer[i] = 1;
                break;
            }
        }
    }

    return answer;
}

int main() {
    if (scanf("%d", &n) != 1) return 0;

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        if (scanf("%d %d", &u, &v) != 2) return 0;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    {
        vector<char> visited(n + 1, false);
        vector<int> stack = {1};
        visited[1] = true;

        while (!stack.empty()) {
            int u = stack.back();
            stack.pop_back();
            preorder.push_back(u);

            for (int v : adj[u]) {
                if (visited[v]) continue;
                visited[v] = true;
                parentNode[v] = u;
                children[u].push_back(v);
                stack.push_back(v);
            }
        }
    }

    const ll conway[13] = {
        0, 1, 2, 4, 7, 13, 24, 44, 84, 161, 309, 594, 1143
    };

    vector<vector<ll>> distinctSubsetWeights(13);

    for (int size = 1; size <= 12; ++size) {
        vector<ll> weights;
        for (int i = 1; i <= size; ++i) {
            weights.push_back(conway[size] - conway[size - i]);
        }

        sort(weights.begin(), weights.end());
        bool valid = !weights.empty() && weights[0] > 0;

        if (valid) {
            int masks = 1 << size;
            vector<ll> sums(masks);

            for (int mask = 0; mask < masks; ++mask) {
                ll sum = 0;
                for (int bit = 0; bit < size; ++bit) {
                    if (mask & (1 << bit)) sum += weights[bit];
                }
                sums[mask] = sum;
            }

            sort(sums.begin(), sums.end());
            for (int i = 1; i < masks; ++i) {
                if (sums[i] == sums[i - 1]) {
                    valid = false;
                    break;
                }
            }
        }

        if (valid) distinctSubsetWeights[size] = weights;
    }

    pathSum[1] = querySum({{1, 1}});

    int position = 1;
    while (position < n) {
        int remaining = n - position;
        int selectedSize = 0;
        vector<ll> selectedWeights;

        for (int size = min(12, remaining);
             size >= 1 && selectedSize == 0;
             --size) {
            for (int j = 0; j < size; ++j) {
                int u = preorder[position + j];
                inChunk[u] = true;
                chunkIndex[u] = j;
            }

            vector<vector<ll>> candidates;
            if (!distinctSubsetWeights[size].empty()) {
                candidates.push_back(distinctSubsetWeights[size]);
            }

            vector<ll> powers(size);
            for (int j = 0; j < size; ++j) powers[j] = 1LL << j;
            candidates.push_back(powers);

            for (const vector<ll>& increasing : candidates) {
                vector<ll> coefficient(size);
                for (int j = 0; j < size; ++j) {
                    coefficient[size - 1 - j] = increasing[j];
                }

                bool valid = true;
                ll totalMultiplicity = 0;

                for (int j = 0; j < size && valid; ++j) {
                    int u = preorder[position + j];
                    ll multiplicity = coefficient[j];

                    for (int child : children[u]) {
                        if (inChunk[child]) {
                            multiplicity -= coefficient[chunkIndex[child]];
                        }
                    }

                    if (multiplicity < 0) {
                        valid = false;
                    } else {
                        totalMultiplicity += multiplicity;
                    }
                }

                if (valid && 1 <= totalMultiplicity &&
                    totalMultiplicity <= n) {
                    selectedSize = size;
                    selectedWeights = coefficient;
                    break;
                }
            }

            if (selectedSize == 0) {
                for (int j = 0; j < size; ++j) {
                    inChunk[preorder[position + j]] = false;
                }
            }
        }

        int size = selectedSize;
        vector<pair<int, ll>> queryNodes;
        ll knownPart = 0;

        for (int j = 0; j < size; ++j) {
            int u = preorder[position + j];
            ll multiplicity = selectedWeights[j];

            for (int child : children[u]) {
                if (inChunk[child]) {
                    multiplicity -= selectedWeights[chunkIndex[child]];
                }
            }

            if (multiplicity > 0) {
                queryNodes.push_back({u, multiplicity});
            }

            if (!inChunk[parentNode[u]]) {
                knownPart += selectedWeights[j] * pathSum[parentNode[u]];
            }
        }

        ll response = querySum(queryNodes);
        ll target = response - knownPart;

        int decodedMask = -1;
        int masks = 1 << size;

        for (int mask = 0; mask < masks; ++mask) {
            ll sum = 0;
            for (int j = 0; j < size; ++j) {
                sum += (mask & (1 << j))
                    ? selectedWeights[j]
                    : -selectedWeights[j];
            }

            if (sum == target) {
                decodedMask = mask;
                break;
            }
        }

        if (decodedMask == -1) return 0;

        for (int j = 0; j < size; ++j) {
            int u = preorder[position + j];
            ll difference = (decodedMask & (1 << j)) ? 1 : -1;
            pathSum[u] = pathSum[parentNode[u]] + difference;
        }

        for (int j = 0; j < size; ++j) {
            inChunk[preorder[position + j]] = false;
        }

        position += size;
    }

    vector<int> rootCandidates;
    for (int u = 1; u <= n; ++u) {
        if (abs(pathSum[u]) == 1) {
            rootCandidates.push_back(u);
        }
    }

    while (rootCandidates.size() > 1) {
        vector<char> isCandidate(n + 1, false);
        for (int u : rootCandidates) isCandidate[u] = true;

        vector<int> subtreeCandidates(n + 1, 0);
        for (int i = n - 1; i >= 0; --i) {
            int u = preorder[i];
            subtreeCandidates[u] += isCandidate[u];
            if (u != 1) {
                subtreeCandidates[parentNode[u]] += subtreeCandidates[u];
            }
        }

        int candidateCount = (int)rootCandidates.size();
        int separator = -1;
        int bestLargestClass = INT_MAX;
        int bestClassCount = INT_MAX;

        for (int u = 1; u <= n; ++u) {
            int largestClass = 0;
            int classCount = 0;

            if (isCandidate[u]) {
                largestClass = 1;
                ++classCount;
            }

            for (int child : children[u]) {
                if (subtreeCandidates[child] > 0) {
                    largestClass =
                        max(largestClass, subtreeCandidates[child]);
                    ++classCount;
                }
            }

            if (u != 1) {
                int upper = candidateCount - subtreeCandidates[u];
                if (upper > 0) {
                    largestClass = max(largestClass, upper);
                    ++classCount;
                }
            }

            if (classCount < 2) continue;

            if (largestClass < bestLargestClass ||
                (largestClass == bestLargestClass &&
                 classCount < bestClassCount)) {
                bestLargestClass = largestClass;
                bestClassCount = classCount;
                separator = u;
            }
        }

        if (separator == -1) return 0;

        int x = separator;
        int degree = (int)adj[x].size();

        vector<int> branch(n + 1, -2);
        vector<vector<int>> branchVertices(degree);
        branch[x] = -1;

        for (int branchIndex = 0; branchIndex < degree; ++branchIndex) {
            int start = adj[x][branchIndex];
            if (branch[start] != -2) continue;

            vector<int> queue = {start};
            branch[start] = branchIndex;

            for (size_t head = 0; head < queue.size(); ++head) {
                int u = queue[head];
                branchVertices[branchIndex].push_back(u);

                for (int v : adj[u]) {
                    if (branch[v] == -2) {
                        branch[v] = branchIndex;
                        queue.push_back(v);
                    }
                }
            }
        }

        vector<vector<int>> candidatesByBranch(degree);
        for (int candidate : rootCandidates) {
            if (candidate != x) {
                candidatesByBranch[branch[candidate]].push_back(candidate);
            }
        }

        vector<RootClass> classes;

        for (int branchIndex = 0; branchIndex < degree; ++branchIndex) {
            if (candidatesByBranch[branchIndex].empty()) continue;

            int representative = adj[x][branchIndex];
            RootClass c;
            c.branch = branchIndex;
            c.sigma = pathSum[x] - pathSum[representative];
            c.representative = representative;
            c.candidates = move(candidatesByBranch[branchIndex]);
            classes.push_back(move(c));
        }

        if (isCandidate[x]) {
            RootClass c;
            c.branch = -1;
            c.sigma = pathSum[x];
            c.representative = -1;
            c.candidates = {x};
            classes.push_back(move(c));
        }

        if (classes.size() < 2) return 0;

        queryFlip(x);

        while (classes.size() > 1) {
            vector<ll> weights = assignWeights(classes);
            ll totalWeight = 0;
            for (ll weight : weights) totalWeight += weight;

            vector<pair<int, ll>> queryNodes;
            ll oldResponse = 0;

            for (int i = 0; i < (int)classes.size(); ++i) {
                if (weights[i] == 0) continue;
                if (classes[i].representative == -1) return 0;

                queryNodes.push_back({
                    classes[i].representative, weights[i]
                });
                oldResponse +=
                    weights[i] * pathSum[classes[i].representative];
            }

            if (queryNodes.empty()) return 0;

            ll newResponse = querySum(queryNodes);
            ll change = newResponse - oldResponse;

            vector<RootClass> remaining;
            for (int i = 0; i < (int)classes.size(); ++i) {
                ll predicted =
                    -2 * classes[i].sigma *
                    (totalWeight - weights[i]);

                if (predicted == change) {
                    remaining.push_back(move(classes[i]));
                }
            }

            if (remaining.empty() ||
                remaining.size() == classes.size()) {
                return 0;
            }

            classes = move(remaining);
        }

        RootClass selected = move(classes[0]);

        if (selected.branch == -1) {
            ll delta = 2 * pathSum[x];
            for (int u = 1; u <= n; ++u) {
                pathSum[u] -= delta;
            }
            rootCandidates = {x};
        } else {
            ll oldValueAtX =
                pathSum[x] - pathSum[selected.representative];
            ll delta = 2 * oldValueAtX;

            vector<char> inRootComponent(n + 1, false);
            for (int u : branchVertices[selected.branch]) {
                inRootComponent[u] = true;
            }

            for (int u = 1; u <= n; ++u) {
                if (!inRootComponent[u]) {
                    pathSum[u] -= delta;
                }
            }

            rootCandidates = move(selected.candidates);
        }
    }

    if (rootCandidates.empty()) return 0;
    int root = rootCandidates[0];

    vector<int> finalParent(n + 1, 0);
    vector<int> order = {root};
    vector<char> visited(n + 1, false);
    visited[root] = true;

    for (size_t head = 0; head < order.size(); ++head) {
        int u = order[head];
        for (int v : adj[u]) {
            if (visited[v]) continue;
            visited[v] = true;
            finalParent[v] = u;
            order.push_back(v);
        }
    }

    string answer = "!";
    for (int u = 1; u <= n; ++u) {
        ll value = (u == root)
            ? pathSum[u]
            : pathSum[u] - pathSum[finalParent[u]];

        if (value != 1 && value != -1) return 0;
        answer += " " + to_string(value);
    }
    answer += '\n';

    fwrite(answer.data(), 1, answer.size(), stdout);
    fflush(stdout);
    return 0;
}
