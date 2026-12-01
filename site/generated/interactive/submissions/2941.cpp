#include <bits/stdc++.h>
using namespace std;

int n;

int query(int p) {
    cout << "? " << p << '\n';
    cout.flush();

    int response;
    if (!(cin >> response) || response == -1) {
        exit(0);
    }
    if (response != 0 && response != 1) {
        exit(0);
    }
    return response;
}

bool matchesGroup(const vector<int>& group, int candidate) {
    int k = static_cast<int>(group.size());
    int leader = group[0];

    int limit = (k == 1 ? n - 1 : n - k + 1);

    for (int moved = 1; moved <= limit; ++moved) {
        query(leader);
        int response = query(candidate);

        if (response == 0) {
            for (int step = moved; step < n; ++step) {
                query(leader);
            }
            return false;
        }
    }

    int restorePairCost = 2 * (n - limit);
    int advanceGroupCost = (k - 1) * limit;

    if (restorePairCost <= advanceGroupCost) {
        for (int step = limit; step < n; ++step) {
            query(leader);
        }
        for (int step = limit; step < n; ++step) {
            query(candidate);
        }
    } else {
        for (int i = 1; i < k; ++i) {
            for (int step = 0; step < limit; ++step) {
                query(group[i]);
            }
        }
    }

    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) {
        return 0;
    }

    vector<int> group{1};
    vector<bool> inGroup(n + 1, false);
    inGroup[1] = true;

    while (static_cast<int>(group.size()) < n) {
        bool collisionFound = false;

        for (int step = 0; step < n && !collisionFound; ++step) {
            int response = query(group[0]);

            for (int i = 1; i < static_cast<int>(group.size()); ++i) {
                query(group[i]);
            }

            collisionFound = (response == 1);
        }

        if (!collisionFound) {
            return 0;
        }

        vector<int> candidates;
        for (int p = 1; p <= n; ++p) {
            if (!inGroup[p]) {
                candidates.push_back(p);
            }
        }

        int selected = -1;

        for (int i = 0; i < static_cast<int>(candidates.size()); ++i) {
            if (i + 1 == static_cast<int>(candidates.size())) {
                selected = candidates[i];
                break;
            }

            if (matchesGroup(group, candidates[i])) {
                selected = candidates[i];
                break;
            }
        }

        if (selected == -1) {
            return 0;
        }

        inGroup[selected] = true;
        group.push_back(selected);
    }

    cout << "!\n";
    cout.flush();
    return 0;
}
