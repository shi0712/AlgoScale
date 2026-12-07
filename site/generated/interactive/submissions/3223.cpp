#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int m;
    if (!(cin >> m)) return 0;

    int queryCount = 0;

    auto ask = [&](int p, int e) -> int {
        ++queryCount;
        cout << "? " << p << ' ' << e << '\n' << flush;

        int answer;
        if (!(cin >> answer)) exit(0);
        if (answer == -1) exit(0);
        return answer;
    };

    vector<int> singleQuery(m + 1, 0);
    vector<char> isBridge(m + 1, false);

    // G \ {e} is disconnected exactly when e is a bridge.
    for (int e = 1; e <= m; ++e) {
        int answer = ask(0, e);
        singleQuery[e] = queryCount;
        if (answer == 0) isBridge[e] = true;
    }

    // pref[k] is the query removing the first k representatives.
    // Representatives always contain at most one edge from each cycle.
    vector<int> pref(1, 0);
    vector<int> representatives;
    vector<int> cycleOf(m + 1, -1);
    vector<int> cycleLength;

    for (int e = 1; e <= m; ++e) {
        if (isBridge[e]) continue;

        int c = static_cast<int>(representatives.size());

        if (c == 0) {
            int id = static_cast<int>(cycleLength.size());
            cycleLength.push_back(1);
            cycleOf[e] = id;

            representatives.push_back(e);
            pref.push_back(singleQuery[e]);
            continue;
        }

        // If this stays connected, e starts a new cycle (possibly a loop).
        int answer = ask(pref[c], e);

        if (answer == 1) {
            int id = static_cast<int>(cycleLength.size());
            cycleLength.push_back(1);
            cycleOf[e] = id;

            representatives.push_back(e);
            pref.push_back(queryCount);
            continue;
        }

        // e shares its cycle with exactly one representative.
        // Binary-search the prefix containing that representative.
        int low = 1, high = c;
        while (low < high) {
            int mid = (low + high) / 2;
            int result = ask(pref[mid], e);

            if (result == 0) {
                high = mid;
            } else {
                low = mid + 1;
            }
        }

        int representative = representatives[low - 1];
        int id = cycleOf[representative];
        cycleOf[e] = id;
        ++cycleLength[id];
    }

    cout << '!';
    for (int e = 1; e <= m; ++e) {
        if (isBridge[e]) {
            cout << " -1";
        } else {
            int length = cycleLength[cycleOf[e]];
            if (length > 14) {
                cout << " 0";
            } else {
                cout << ' ' << length;
            }
        }
    }
    cout << '\n' << flush;

    int confirmation;
    if (cin >> confirmation) {
        // Both 1 and -1 require immediate termination.
    }
    return 0;
}
