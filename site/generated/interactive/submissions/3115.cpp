#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int sx, sy;
    if (!(cin >> sx >> sy)) return 0;

    vector<unsigned char> used(1001 * 1001, 0);

    auto put = [&](int x, int y) {
        if (x < 1 || x > 1000 || y < 1 || y > 1000) return;
        if (used[x * 1001 + y]) return;
        used[x * 1001 + y] = 1;

        cout << x << ' ' << y << '\n' << flush;

        int nx, ny;
        if (!(cin >> nx >> ny)) exit(0);
        if (nx == 0 && ny == 0) exit(0);
        if (nx < 0 || ny < 0) exit(0);
    };

    int x = 1, y = 1;

    auto moveRight = [&](int target) {
        while (x < target) put(++x, y);
    };
    auto moveUp = [&](int target) {
        while (y < target) put(x, ++y);
    };
    auto moveLeft = [&](int target) {
        while (x > target) put(--x, y);
    };
    auto moveDown = [&](int target) {
        while (y > target) put(x, --y);
    };

    vector<int> bounds;
    for (int len = 20;; len = min(1000, len * 2)) {
        bounds.push_back(len);
        if (len == 1000) break;
    }

    int bottom = 1;
    for (int len : bounds) {
        moveRight(len);
        moveUp(len);
        moveLeft(1);
        moveDown(bottom + 2);
        bottom += 2;
    }

    int inner = 998;
    while (inner > bottom + 1) {
        moveRight(inner);
        moveUp(inner);
        moveLeft(1);
        moveDown(bottom + 2);
        bottom += 2;
        inner -= 4;
    }

    for (int yy = 1; yy <= 1000; ++yy) {
        for (int xx = 1; xx <= 1000; ++xx) {
            put(xx, yy);
        }
    }

    return 0;
}
