#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    int blockSize, blocks;
    if (k == 1) {
        blockSize = 1;
        blocks = n;
    } else {
        blockSize = k / 2;
        blocks = n / blockSize;
    }

    const int paths = blocks / 2;

    vector<char> active(n + 1, true);
    int activeCount = n;

    auto ask = [&](int cafe) -> int {
        cout << "? " << cafe << '\n' << flush;
        string response;
        if (!(cin >> response)) return -1;

        if (response == "Y") return 1;
        if (response == "N") return 0;
        return -1;
    };

    for (int path = 0; path < paths && activeCount > 1; ++path) {
        if (path > 0) {
            cout << "R\n" << flush;
        }

        vector<int> order;
        order.reserve(blocks);

        auto addMod = [&](int x) {
            x %= blocks;
            if (x < 0) x += blocks;
            order.push_back(x);
        };

        int start = path;
        addMod(start);

        for (int j = 1; j <= paths - 1; ++j) {
            addMod(start - j);
            addMod(start + j);
        }

        addMod(start - paths);

        for (int blockIndex : order) {
            if (activeCount <= 1) break;

            int first = blockIndex * blockSize + 1;
            int last = first + blockSize;

            for (int cafe = first; cafe < last && activeCount > 1; ++cafe) {
                if (!active[cafe]) continue;

                int answer = ask(cafe);
                if (answer < 0) return 0;

                if (answer == 1) {
                    active[cafe] = false;
                    --activeCount;
                }
            }
        }
    }

    cout << "! " << activeCount << '\n' << flush;
    return 0;
}
