#include <bits/stdc++.h>
using namespace std;

using ll = long long;

static int N;
static ll memoDist[115][115];
static vector<ll> distFromA;

static ll askDistance(int u, int v) {
    if (u == v) return 0;
    if (memoDist[u][v] != -1) return memoDist[u][v];

    cout << "? " << u << " " << v << '\n' << flush;

    ll d;
    if (!(cin >> d) || d < 0) {
        exit(0);
    }

    memoDist[u][v] = memoDist[v][u] = d;
    return d;
}

static bool sameBranchAt(ll c, int u, int v) {
    ll hu = distFromA[u] - c;
    ll hv = distFromA[v] - c;
    ll d = askDistance(u, v);
    return d < hu + hv;
}

// Returns true iff some single branch at c contains more than T leaves.
static bool hasBranchLargerThan(const vector<int>& leaves, ll c, int T) {
    const int m = static_cast<int>(leaves.size());

    // Each bucket holds a certified group whose size is a power of two.
    vector<pair<int, int>> buckets(16, {-1, 0});

    for (int leaf : leaves) {
        pair<int, int> cur = {leaf, 1};
        int level = 0;
        bool carrying = true;

        while (carrying) {
            if (level >= static_cast<int>(buckets.size())) {
                buckets.resize(buckets.size() * 2, {-1, 0});
            }

            if (buckets[level].first == -1) {
                buckets[level] = cur;
                carrying = false;
                break;
            }

            pair<int, int> other = buckets[level];
            buckets[level] = {-1, 0};

            if (sameBranchAt(c, cur.first, other.first)) {
                cur.second += other.second;
                if (cur.second > T) return true;
                ++level;
            } else {
                // Equal-sized certified groups of different branches cancel.
                carrying = false;
                break;
            }
        }
    }

    vector<pair<int, int>> tokens;
    for (const auto& b : buckets) {
        if (b.first != -1) tokens.push_back(b);
    }

    // Combine the few remaining power-of-two tokens.
    while (tokens.size() > 1) {
        auto x = tokens.back();
        tokens.pop_back();
        auto y = tokens.back();
        tokens.pop_back();

        if (sameBranchAt(c, x.first, y.first)) {
            int w = x.second + y.second;
            if (w > T) return true;
            tokens.push_back({x.first, w});
        } else {
            if (x.second > y.second) {
                tokens.push_back({x.first, x.second - y.second});
            } else if (y.second > x.second) {
                tokens.push_back({y.first, y.second - x.second});
            }
        }
    }

    if (tokens.empty()) return false;

    int candidate = tokens[0].first;
    int residual = tokens[0].second;

    if (residual > T) return true;

    int cancelledPairs = (m - residual) / 2;

    // Every canceled pair consists of two different branches, so any single
    // branch can contribute at most one leaf from each canceled pair.
    if (cancelledPairs + residual <= T) return false;

    // Only the residual candidate branch can possibly exceed T.
    int count = 0;
    int processed = 0;

    for (int leaf : leaves) {
        ++processed;

        if (leaf == candidate) {
            ++count;
        } else if (sameBranchAt(c, candidate, leaf)) {
            ++count;
        }

        if (count > T) return true;
        if (count + (m - processed) <= T) return false;
    }

    return count > T;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            memoDist[i][j] = -1;
        }
        memoDist[i][i] = 0;
    }

    // First sweep: find a farthest leaf from town 0.
    for (int i = 1; i < N; ++i) {
        askDistance(0, i);
    }

    int a = 0;
    for (int i = 1; i < N; ++i) {
        if (memoDist[0][i] > memoDist[0][a]) {
            a = i;
        }
    }

    // Second sweep: distances from a to every town.
    distFromA.assign(N, 0);
    for (int i = 0; i < N; ++i) {
        distFromA[i] = askDistance(a, i);
    }

    // Pick a farthest leaf from a as b. Prefer 0 on ties, since all distances
    // from 0 are already known.
    int b = -1;
    ll diameter = -1;

    for (int i = 0; i < N; ++i) {
        if (distFromA[i] > diameter) {
            diameter = distFromA[i];
            b = i;
        } else if (distFromA[i] == diameter && i == 0) {
            b = 0;
        }
    }

    const ll D = diameter;

    vector<char> exactProjection(N, false);
    vector<ll> projection(N, -1);

    ll bestOffset = (1LL << 60);

    auto recordProjection = [&](int town, ll dB) {
        ll numerator = distFromA[town] + D - dB;
        ll y = numerator / 2;
        exactProjection[town] = true;
        projection[town] = y;

        ll offset = llabs(2 * y - D);
        if (offset < bestOffset) bestOffset = offset;
    };

    // Reuse already known distances from b.
    for (int i = 0; i < N; ++i) {
        if (i == a || i == b) continue;
        if (memoDist[b][i] != -1) {
            recordProjection(i, memoDist[b][i]);
        }
    }

    auto intervalFor = [&](int town) -> pair<ll, ll> {
        // For projection y of this leaf onto the diameter:
        // ceil(dist(a,i)/2) <= y <= dist(a,i)-1, and 1 <= y <= D-1.
        ll lo = (distFromA[town] + 1) / 2;
        ll hi = distFromA[town] - 1;

        lo = max(lo, 1LL);
        hi = min(hi, D - 1);

        if (lo > hi) {
            lo = 1;
            hi = D - 1;
        }
        return {lo, hi};
    };

    // Query b-distances only for leaves that could still affect the closest
    // internal diameter vertex to the midpoint.
    while (true) {
        int pick = -1;
        ll minimumPossibleOffset = (1LL << 60);

        for (int i = 0; i < N; ++i) {
            if (i == a || i == b || exactProjection[i]) continue;

            auto [lo, hi] = intervalFor(i);
            ll low2 = 2 * lo;
            ll high2 = 2 * hi;

            ll possibleOffset;
            if (D < low2) {
                possibleOffset = low2 - D;
            } else if (D > high2) {
                possibleOffset = D - high2;
            } else {
                possibleOffset = 0;
            }

            if (possibleOffset < minimumPossibleOffset) {
                minimumPossibleOffset = possibleOffset;
                pick = i;
            }
        }

        if (pick == -1) break;
        if (bestOffset != (1LL << 60) && minimumPossibleOffset > bestOffset) {
            break;
        }

        ll dB = askDistance(b, pick);
        recordProjection(pick, dB);
    }

    // All distinct optimal internal vertices on the diameter.
    vector<ll> candidateCenters;
    for (int i = 0; i < N; ++i) {
        if (i == a || i == b || !exactProjection[i]) continue;
        if (llabs(2 * projection[i] - D) == bestOffset) {
            candidateCenters.push_back(projection[i]);
        }
    }

    sort(candidateCenters.begin(), candidateCenters.end());
    candidateCenters.erase(
        unique(candidateCenters.begin(), candidateCenters.end()),
        candidateCenters.end()
    );

    const int T = N / 2;

    struct CandidateInfo {
        ll c;
        int leftCount;
        int rightCount;
        int equalCount;
        vector<int> equalLeaves;
        bool impossible = false;
        bool needsBranchCheck = false;
    };

    vector<CandidateInfo> infos;

    for (ll c : candidateCenters) {
        CandidateInfo info;
        info.c = c;
        info.leftCount = 0;
        info.rightCount = 0;
        info.equalCount = 0;

        for (int i = 0; i < N; ++i) {
            ll y;

            if (i == a) {
                y = 0;
            } else if (i == b) {
                y = D;
            } else if (exactProjection[i]) {
                y = projection[i];
            } else {
                auto [lo, hi] = intervalFor(i);

                if (hi < c) {
                    ++info.leftCount;
                    continue;
                } else if (lo > c) {
                    ++info.rightCount;
                    continue;
                } else {
                    // Safety fallback; normally this cannot be reached.
                    ll dB = askDistance(b, i);
                    recordProjection(i, dB);
                    y = projection[i];
                }
            }

            if (y < c) {
                ++info.leftCount;
            } else if (y > c) {
                ++info.rightCount;
            } else {
                ++info.equalCount;
                info.equalLeaves.push_back(i);
            }
        }

        if (info.leftCount > T || info.rightCount > T) {
            info.impossible = true;
        } else if (info.equalCount > T) {
            info.needsBranchCheck = true;
        }

        infos.push_back(move(info));
    }

    bool balancedFound = false;

    // First handle candidates that are obviously balanced.
    for (const auto& info : infos) {
        if (info.impossible) continue;
        if (!info.needsBranchCheck) {
            balancedFound = true;
            break;
        }
    }

    // Then check the remaining candidates.
    if (!balancedFound) {
        for (const auto& info : infos) {
            if (info.impossible || !info.needsBranchCheck) continue;

            bool hasTooLargeBranch =
                hasBranchLargerThan(info.equalLeaves, info.c, T);

            if (!hasTooLargeBranch) {
                balancedFound = true;
                break;
            }
        }
    }

    ll c0 = candidateCenters.front();
    ll R = max(c0, D - c0);
    ll answer = balancedFound ? R : -R;

    cout << "! " << answer << '\n' << flush;
    return 0;
}
