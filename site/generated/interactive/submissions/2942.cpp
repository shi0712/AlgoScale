#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, visible;
    if (!(cin >> n >> visible)) return 0;
    if (visible == -1 || visible == n) return 0;

    auto flipBarrier = [&](int l, int r) -> int {
        cout << l << ' ' << r << '\n' << flush;

        int result;
        if (!(cin >> result) || result == -1) exit(0);
        if (result == n) exit(0);
        return result;
    };

    for (int left = 1; left <= n; ++left) {
        int variableBits = n - left;
        int configurations = 1 << variableBits;
        bool finishedRow = false;

        for (int order = 0; order < configurations; ++order) {
            int before = visible;
            visible = flipBarrier(left, left);

            if (visible > before) {
                finishedRow = true;
                break;
            }

            if (visible < before) {
                visible = flipBarrier(left, left);
                finishedRow = true;
                break;
            }

            if (order + 1 == configurations) break;

            int currentGray = order ^ (order >> 1);
            int nextOrder = order + 1;
            int nextGray = nextOrder ^ (nextOrder >> 1);
            int changedBit = __builtin_ctz(currentGray ^ nextGray);

            visible = flipBarrier(left, left + 1 + changedBit);
        }

        if (!finishedRow) return 0;
    }

    return 0;
}
