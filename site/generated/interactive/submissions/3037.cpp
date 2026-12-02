#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    int s = max(1, k / 2);
    int m = (n + s - 1) / s;
    int ans = 0;

    auto query = [&](int idx) -> string {
        cout << "? " << idx << endl;
        string resp;
        cin >> resp;
        if (!cin || resp == "E") exit(0);
        return resp;
    };

    auto reset = [&]() {
        cout << "R" << endl;
    };

    for (int j = 0; j < m; ++j) {
        int start = j * s + 1;
        int end = min(n, (j + 1) * s);

        if (j == 0) {
            reset();
            for (int i = start; i <= end; ++i) {
                string resp = query(i);
                if (resp == "N") ++ans;
            }
        } else {
            vector<bool> isNew(end - start + 1, true);

            for (int l = 0; l < j; ++l) {
                int lstart = l * s + 1;
                int lend = min(n, (l + 1) * s);

                reset();
                for (int i = lstart; i <= lend; ++i) {
                    query(i);
                }

                for (int idx = 0; idx <= end - start; ++idx) {
                    if (!isNew[idx]) continue;
                    int i = start + idx;
                    string resp = query(i);
                    if (resp == "Y") isNew[idx] = false;
                }
            }

            for (int idx = 0; idx <= end - start; ++idx) {
                if (isNew[idx]) ++ans;
            }
        }
    }

    cout << "! " << ans << endl;
    return 0;
}
