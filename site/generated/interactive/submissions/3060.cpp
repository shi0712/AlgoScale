#include <bits/stdc++.h>
using namespace std;

static int N;
static vector<vector<int>> lessCache;

static int askLess(int a, int b) {
    if (a == b) return 0;
    int &cached = lessCache[a][b];
    if (cached != -1) return cached;
    cout << "? " << a << ' ' << b << '\n' << flush;
    int ans;
    if (!(cin >> ans)) exit(0);
    if (ans == -1) exit(0);
    cached = ans;
    return ans;
}

static int readInt() {
    int x;
    if (!(cin >> x)) exit(0);
    if (x == -1) exit(0);
    return x;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;
    lessCache.assign(2 * N + 5, vector<int>(2 * N + 5, -1));

    if (N == 2) {
        cout << "+ 1 2\n" << flush;
        (void)readInt();
        cout << "!\n" << flush;
        return 0;
    }

    vector<int> board;
    board.reserve(N);
    for (int label = 1; label <= N; ++label) {
        int pos = lower_bound(board.begin(), board.end(), label,
                              [&](int a, int b) {
                                  return askLess(a, b) == 1;
                              }) - board.begin();
        board.insert(board.begin() + pos, label);
    }

    while (board.size() > 1) {
        int mn = board.front();
        int mx = board.back();

        cout << "+ " << mn << ' ' << mx << '\n' << flush;
        int newLabel = readInt();

        if (board.size() == 2) {
            board.clear();
            board.push_back(newLabel);
            break;
        }

        board.erase(board.begin());
        board.pop_back();

        if (board.size() == 1) {
            board.push_back(newLabel);
        } else {
            int pos = lower_bound(board.begin(), board.end(), newLabel,
                              [&](int a, int b) {
                                  return askLess(a, b) == 1;
                              }) - board.begin();
            board.insert(board.begin() + pos, newLabel);
        }
    }

    cout << "!\n" << flush;
    return 0;
}
