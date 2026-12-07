#include <bits/stdc++.h>
using namespace std;

constexpr int MAXN = 1024;

int n, k;
vector<bitset<MAXN>> known;
bitset<MAXN> activeBits, recentBits;
deque<int> recent;
long long missingPairs = 0;
int activeCount = 0;

bool ask(int index) {
    cout << "? " << index + 1 << endl;
    string response;
    if (!(cin >> response)) exit(0);
    if (response == "Y") return true;
    if (response == "N") return false;
    exit(0);
}

void resetMemory() {
    cout << "R" << endl;
    recent.clear();
    recentBits.reset();
}

void markDifferent(int x, int y) {
    if (x == y || !activeBits[x] || !activeBits[y] || known[x][y]) return;
    known[x].set(y);
    known[y].set(x);
    --missingPairs;
}

void markDifferent(int x, const bitset<MAXN>& candidates) {
    for (int y = 0; y < n; ++y) {
        if (candidates[y]) markDifferent(x, y);
    }
}

void activate(int x) {
    activeBits.set(x);
    missingPairs += activeCount;
    ++activeCount;
}

void deactivate(int x) {
    bitset<MAXN> unknown = activeBits & ~known[x];
    missingPairs -= static_cast<long long>(unknown.count());
    activeBits.reset(x);
    --activeCount;

    for (int y = 0; y < n; ++y) {
        if (activeBits[y]) known[y].reset(x);
    }
    known[x].reset();
}

void pushRecent(int x) {
    recent.push_back(x);
    recentBits.set(x);
    if (static_cast<int>(recent.size()) > k) {
        recentBits.reset(recent.front());
        recent.pop_front();
    }
}

int chooseNext() {
    int best = -1;
    int bestGain = -1;
    int bestDegree = -1;

    for (int i = 0; i < n; ++i) {
        if (!activeBits[i] || recentBits[i]) continue;

        int gain = static_cast<int>((recentBits & ~known[i]).count());
        int degree = static_cast<int>((activeBits & ~known[i]).count());

        if (gain > bestGain || (gain == bestGain && degree > bestDegree)) {
            best = i;
            bestGain = gain;
            bestDegree = degree;
        }
    }
    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n >> k)) return 0;
    known.assign(n, bitset<MAXN>());

    for (int i = 0; i < n; ++i) {
        bool same = ask(i);
        if (!same) {
            activate(i);
            markDifferent(i, recentBits & activeBits);
        }
        pushRecent(i);
    }

    while (missingPairs > 0) {
        int x = chooseNext();
        if (x == -1) {
            resetMemory();
            continue;
        }

        bool same = ask(x);
        if (same) {
            deactivate(x);
            resetMemory();
        } else {
            markDifferent(x, recentBits);
            pushRecent(x);
        }
    }

    cout << "! " << activeCount << endl;
    return 0;
}
