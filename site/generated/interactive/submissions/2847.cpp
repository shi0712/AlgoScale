#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> sorted;
    sorted.reserve(n);
    string resp;

    for (int i = 1; i <= n; ++i) {
        if (sorted.empty()) {
            sorted.push_back(i);
            continue;
        }
        int low = 0, high = (int)sorted.size() - 1;
        while (low <= high) {
            int mid = (low + high) / 2;
            cout << "? " << i << ' ' << sorted[mid] << '\n';
            cout.flush();
            if (!(cin >> resp)) return 0;
            if (resp == "<") {
                high = mid - 1;
            } else if (resp == ">") {
                low = mid + 1;
            } else if (!resp.empty() && resp[0] == '-') {
                return 0; // judge returned -1 or closed stream
            } else {
                return 0; // unexpected response
            }
        }
        sorted.insert(sorted.begin() + low, i);
    }

    vector<int> ans(n + 1);
    for (int rank = 0; rank < n; ++rank) {
        ans[sorted[rank]] = rank + 1;
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << ans[i];
    }
    cout << '\n';
    cout.flush();

    return 0;
}
