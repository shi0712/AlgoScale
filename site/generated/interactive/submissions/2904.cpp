#include <bits/stdc++.h>
using namespace std;

static constexpr int MAXN = 112;

int N;
long long distMemo[MAXN][MAXN];
bool distKnown[MAXN][MAXN];

long long queryDistance(int a, int b) {
    if (a == b) return 0;
    if (distKnown[a][b]) return distMemo[a][b];

    cout << "? " << a << ' ' << b << endl;

    long long result;
    if (!(cin >> result) || result < 0) exit(0);

    distKnown[a][b] = distKnown[b][a] = true;
    distMemo[a][b] = distMemo[b][a] = result;
    return result;
}

int parentSet[MAXN];
vector<int> members[MAXN];
bitset<MAXN> knownDifferent[MAXN];

vector<long long> distanceFromA;
long long hubPosition;

int findSet(int x) {
    if (parentSet[x] == x) return x;
    return parentSet[x] = findSet(parentSet[x]);
}

void initializeRelations() {
    for (int i = 0; i < N; ++i) {
        parentSet[i] = i;
        members[i].clear();
        members[i].push_back(i);
        knownDifferent[i].reset();
    }
}

bool sameHubComponent(int a, int b) {
    int ra = findSet(a);
    int rb = findSet(b);

    if (ra == rb) return true;
    if (knownDifferent[a][b]) return false;

    long long da = distanceFromA[a] - hubPosition;
    long long db = distanceFromA[b] - hubPosition;
    bool same = queryDistance(a, b) < da + db;

    if (same) {
        bitset<MAXN> differences =
            knownDifferent[a] | knownDifferent[b];

        if (members[ra].size() < members[rb].size())
            swap(ra, rb);

        parentSet[rb] = ra;
        for (int x : members[rb])
            members[ra].push_back(x);
        members[rb].clear();

        bitset<MAXN> mergedMembers;
        for (int x : members[ra])
            mergedMembers.set(x);

        for (int x : members[ra])
            knownDifferent[x] = differences;

        for (int x = 0; x < N; ++x)
            if (differences[x])
                knownDifferent[x] |= mergedMembers;
    } else {
        bitset<MAXN> leftMembers, rightMembers;

        for (int x : members[ra]) leftMembers.set(x);
        for (int x : members[rb]) rightMembers.set(x);

        for (int x : members[ra])
            knownDifferent[x] |= rightMembers;
        for (int x : members[rb])
            knownDifferent[x] |= leftMembers;
    }

    return same;
}

bool hasOversizedComponent(const vector<int>& towns, int limit) {
    initializeRelations();

    int size = static_cast<int>(towns.size());
    vector<pair<int, int>> equalPairs;
    vector<pair<int, int>> unequalPairs;

    for (int i = 0; i + 1 < size; i += 2) {
        int a = towns[i];
        int b = towns[i + 1];

        if (sameHubComponent(a, b))
            equalPairs.emplace_back(a, b);
        else
            unequalPairs.emplace_back(a, b);
    }

    int leftover = (size & 1) ? towns.back() : -1;

    vector<pair<int, int>> weighted;
    for (auto [a, b] : equalPairs)
        weighted.emplace_back(a, 2);
    if (leftover != -1)
        weighted.emplace_back(leftover, 1);

    int candidate = -1;
    int balance = 0;

    for (auto [town, weight] : weighted) {
        if (balance == 0) {
            candidate = town;
            balance = weight;
        } else if (sameHubComponent(candidate, town)) {
            balance += weight;
        } else if (balance > weight) {
            balance -= weight;
        } else if (balance < weight) {
            candidate = town;
            balance = weight - balance;
        } else {
            balance = 0;
        }
    }

    if (candidate == -1 || balance == 0)
        return false;

    int confirmed = 0;
    int undecided = size;

    auto decision = [&]() {
        if (confirmed > limit) return 1;
        if (confirmed + undecided <= limit) return -1;
        return 0;
    };

    for (auto [a, b] : equalPairs) {
        int state = decision();
        if (state != 0) return state == 1;

        bool belongs =
            a == candidate || b == candidate ||
            sameHubComponent(candidate, a);

        undecided -= 2;
        if (belongs) confirmed += 2;
    }

    for (auto [a, b] : unequalPairs) {
        int state = decision();
        if (state != 0) return state == 1;

        bool firstBelongs =
            a == candidate || sameHubComponent(candidate, a);

        --undecided;

        if (firstBelongs) {
            ++confirmed;
            --undecided;
        } else {
            state = decision();
            if (state != 0) return state == 1;

            bool secondBelongs =
                b == candidate || sameHubComponent(candidate, b);

            --undecided;
            if (secondBelongs) ++confirmed;
        }
    }

    if (leftover != -1) {
        int state = decision();
        if (state != 0) return state == 1;

        bool belongs =
            leftover == candidate ||
            sameHubComponent(candidate, leftover);

        --undecided;
        if (belongs) ++confirmed;
    }

    return confirmed > limit;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    vector<long long> distanceFromZero(N, 0);
    distanceFromA.assign(N, 0);

    for (int i = 1; i < N; ++i)
        distanceFromZero[i] = queryDistance(0, i);

    int A = 1;
    for (int i = 2; i < N; ++i) {
        if (distanceFromZero[i] > distanceFromZero[A])
            A = i;
    }

    for (int i = 0; i < N; ++i)
        distanceFromA[i] = queryDistance(A, i);

    long long diameter = 0;
    for (long long distance : distanceFromA)
        diameter = max(diameter, distance);

    vector<long long> projection(N);
    for (int i = 0; i < N; ++i) {
        projection[i] =
            (distanceFromA[i] + distanceFromA[0] -
             distanceFromZero[i]) / 2;
    }

    long long radius = LLONG_MAX;
    for (long long position : projection)
        radius = min(radius, max(position, diameter - position));

    vector<long long> hubs;
    for (long long position : projection) {
        if (max(position, diameter - position) != radius)
            continue;

        if (find(hubs.begin(), hubs.end(), position) == hubs.end())
            hubs.push_back(position);
    }

    int limit = N / 2;
    bool balancedHubExists = false;
    vector<long long> difficultHubs;

    for (long long position : hubs) {
        int leftCount = 0;
        int rightCount = 0;
        int centeredCount = 0;

        for (long long projectedPosition : projection) {
            if (projectedPosition < position)
                ++leftCount;
            else if (projectedPosition > position)
                ++rightCount;
            else
                ++centeredCount;
        }

        if (leftCount > limit || rightCount > limit)
            continue;

        if (centeredCount <= limit) {
            balancedHubExists = true;
            break;
        }

        difficultHubs.push_back(position);
    }

    if (!balancedHubExists) {
        for (long long position : difficultHubs) {
            hubPosition = position;

            vector<int> centeredTowns;
            for (int i = 0; i < N; ++i) {
                if (projection[i] == position)
                    centeredTowns.push_back(i);
            }

            if (!hasOversizedComponent(centeredTowns, limit)) {
                balancedHubExists = true;
                break;
            }
        }
    }

    cout << "! " << (balancedHubExists ? radius : -radius) << endl;
    return 0;
}
