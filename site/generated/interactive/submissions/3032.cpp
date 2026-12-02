#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    auto ask = [&](int idx) -> char {
        cout << "? " << idx << '\n' << flush;
        char c;
        if (!(cin >> c)) exit(0);
        if (c == 'E') exit(0);
        return c;
    };

    auto reset = [&]() {
        cout << "R\n" << flush;
    };

    // Largest block size for which one whole previous block still fits in
    // memory together with the already queried prefix of the current block.
    int b = (k + 1) / 2;
    int m = n / b;

    vector<char> duplicate(n + 1, 0);

    for (int cur = 1; cur < m; ++cur) {
        int curL = cur * b + 1;
        int curR = cur * b + b;

        for (int prev = 0; prev < cur; ++prev) {
            int prevL = prev * b + 1;
            int prevR = prev * b + b;

            reset();

            // Querying a whole previous block from a clean memory also
            // reveals duplicates inside that block.
            for (int i = prevL; i <= prevR; ++i) {
                if (ask(i) == 'Y') duplicate[i] = 1;
            }

            // The current block is checked against this previous block and
            // against its own already-queried prefix.
            for (int i = curL; i <= curR; ++i) {
                if (ask(i) == 'Y') duplicate[i] = 1;
            }
        }
    }

    int ans = 0;
    for (int i = 1; i <= n; ++i) {
        if (!duplicate[i]) ++ans;
    }

    cout << "! " << ans << '\n' << flush;
    return 0;
}
