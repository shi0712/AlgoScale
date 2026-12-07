#include <bits/stdc++.h>
using namespace std;

int N;
vector<vector<int>> distMatrix;

void setDistance(int i, int j, int value) {
    distMatrix[i][j] = value;
    distMatrix[j][i] = value;
}

int ask(int i, int j) {
    if (i == j) return 0;
    if (distMatrix[i][j] != -1) return distMatrix[i][j];

    cout << "? " << i << ' ' << j << endl;
    int value;
    if (!(cin >> value) || value < 0) {
        exit(0);
    }
    setDistance(i, j, value);
    return value;
}

bool tryInfer(int u, int v) {
    for (int p = 0; p < N; ++p) {
        if (p == u || p == v) continue;
        for (int q = p + 1; q < N; ++q) {
            if (q == u || q == v) continue;

            int pq = distMatrix[p][q];
            int pu = distMatrix[p][u];
            int qu = distMatrix[q][u];
            int pv = distMatrix[p][v];
            int qv = distMatrix[q][v];
            if (pq < 0 || pu < 0 || qu < 0 || pv < 0 || qv < 0) continue;

            long long s2 = (long long)pu + qv;
            long long s3 = (long long)pv + qu;
            if (s2 == s3) continue;

            long long value = max(s2, s3) - pq;
            if (value < 1 || value > 1000000) continue;

            setDistance(u, v, (int)value);
            return true;
        }
    }
    return false;
}

int getDistance(int i, int j) {
    if (i == j) return 0;
    if (distMatrix[i][j] != -1) return distMatrix[i][j];
    if (tryInfer(i, j)) return distMatrix[i][j];
    return ask(i, j);
}

void inferAll(int rounds) {
    for (int round = 0; round < rounds; ++round) {
        bool changed = false;
        for (int i = 0; i < N; ++i) {
            for (int j = i + 1; j < N; ++j) {
                if (distMatrix[i][j] == -1 && tryInfer(i, j)) {
                    changed = true;
                }
            }
        }
        if (!changed) break;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    distMatrix.assign(N, vector<int>(N, -1));
    for (int i = 0; i < N; ++i) distMatrix[i][i] = 0;

    vector<int> fromZero(N, 0);
    for (int i = 1; i < N; ++i) {
        fromZero[i] = ask(0, i);
    }

    int a = 1;
    for (int i = 2; i < N; ++i) {
        if (fromZero[i] > fromZero[a]) a = i;
    }

    for (int i = 0; i < N; ++i) {
        if (i != a) ask(a, i);
    }

    int b = 0;
    for (int i = 0; i < N; ++i) {
        if (i == a) continue;
        if (distMatrix[a][i] > distMatrix[a][b]) b = i;
    }

    inferAll(3);

    vector<long long> dA(N), dB(N);
    for (int i = 0; i < N; ++i) {
        dA[i] = distMatrix[a][i];
        dB[i] = getDistance(b, i);
    }

    inferAll(3);

    long long D = distMatrix[a][b];

    vector<long long> coordinate(N), height(N);
    map<long long, vector<int>> groups;

    for (int i = 0; i < N; ++i) {
        coordinate[i] = (dA[i] + D - dB[i]) / 2;
        height[i] = (dA[i] + dB[i] - D) / 2;
        groups[coordinate[i]].push_back(i);
    }

    vector<long long> internalCoordinates;
    for (const auto &entry : groups) {
        if (entry.first != 0 && entry.first != D) {
            internalCoordinates.push_back(entry.first);
        }
    }

    vector<long long> hubs;
    long long bestDifference = LLONG_MAX;
    for (long long c : internalCoordinates) {
        long long difference = llabs(2 * c - D);
        if (difference < bestDifference) {
            bestDifference = difference;
            hubs.clear();
            hubs.push_back(c);
        } else if (difference == bestDifference) {
            hubs.push_back(c);
        }
    }

    long long R = LLONG_MAX;
    for (long long c : hubs) {
        R = min(R, max(c, D - c));
    }

    long long limit = N / 2;

    auto sameComponent = [&](int x, int y) -> bool {
        long long throughHub = height[x] + height[y];
        return (long long)getDistance(x, y) < throughHub;
    };

    auto balanced = [&](long long c) -> bool {
        long long leftCount = 0;
        long long rightCount = 0;
        for (int i = 0; i < N; ++i) {
            if (coordinate[i] < c) ++leftCount;
            if (coordinate[i] > c) ++rightCount;
        }

        if (leftCount > limit || rightCount > limit) return false;

        auto it = groups.find(c);
        if (it == groups.end()) return true;

        const vector<int> &vertices = it->second;
        if ((long long)vertices.size() <= limit) return true;

        int candidate = vertices[0];
        int balance = 1;

        for (size_t i = 1; i < vertices.size(); ++i) {
            int x = vertices[i];
            if (sameComponent(candidate, x)) {
                ++balance;
            } else {
                --balance;
                if (balance == 0) {
                    candidate = x;
                    balance = 1;
                }
            }
        }

        long long count = 0;
        long long remaining = (long long)vertices.size();

        for (int x : vertices) {
            --remaining;
            if (x == candidate || sameComponent(candidate, x)) {
                ++count;
            }
            if (count > limit) return false;
            if (count + remaining <= limit) return true;
        }

        return true;
    };

    bool hasBalancedHub = false;
    for (long long c : hubs) {
        if (balanced(c)) {
            hasBalancedHub = true;
            break;
        }
    }

    cout << "! " << (hasBalancedHub ? R : -R) << endl;
    return 0;
}
