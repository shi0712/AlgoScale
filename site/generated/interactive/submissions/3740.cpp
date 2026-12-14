#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    const int N = n - 1;

    auto finish = [&](int x, int y) {
        cout << "! " << x << ' ' << y << '\n' << flush;
        int response;
        if (cin >> response) {
            if (response == -1) exit(0);
        }
        exit(0);
    };

    auto query = [&](int i, int j) -> int {
        cout << "? " << i << ' ' << j << '\n' << flush;
        int response;
        if (!(cin >> response) || response == -1) exit(0);
        return response;
    };

    // state:
    // 0: no processed index can be zero
    // 1: only index a can be zero among processed indices
    // 2: only indices a and b can be zero among processed indices,
    //    and g = gcd(p[a], p[b]) is known
    int state = 0;
    int a = -1, b = -1, g = 0;

    int i = 1;
    while (i <= n) {
        int remaining = n - i + 1;

        // Candidate zero positions among processed indices plus all remaining
        // untouched indices already form a valid answer set of size at most 2.
        if (state + remaining <= 2) {
            vector<int> cand;
            if (state >= 1) cand.push_back(a);
            if (state == 2) cand.push_back(b);
            for (int j = i; j <= n; ++j) cand.push_back(j);

            if (cand.size() == 1) {
                finish(cand[0], cand[0]);
            } else {
                finish(cand[0], cand[1]);
            }
        }

        if (state == 0) {
            // This index is now the only possible zero among processed indices.
            state = 1;
            a = i;
            ++i;
            continue;
        }

        if (state == 1) {
            int v = query(a, i);

            // If v > (n-1)/2, two distinct positive multiples of v cannot exist.
            if (2 * v > N) finish(a, i);

            state = 2;
            b = i;
            g = v;
            ++i;
            continue;
        }

        // state == 2
        int c = i;
        int v = query(a, c);
        if (2 * v > N) finish(a, c);

        if (g != v) {
            if (g % v == 0) {
                // v divides g: c cannot be zero; keep (a,b).
            } else if (v % g == 0) {
                // g divides v: b cannot be zero; keep (a,c).
                b = c;
                g = v;
            } else {
                // Neither divides the other: only a can still be zero.
                state = 1;
                b = -1;
                g = 0;
            }
        } else {
            // g == v: a cannot be zero.
            int u = g;
            int remainingAfter = n - c;

            if (remainingAfter == 0) {
                // No future positions remain, so b or c must be zero.
                finish(b, c);
            }

            if (2 * u > N) {
                // Being zero would require another distinct positive multiple of u.
                state = 0;
                a = b = -1;
                g = 0;
            } else {
                int w = query(b, c);
                if (2 * w > N) finish(b, c);

                if (w % u == 0 && w > u) {
                    // Only b and c can be zero; their queried gcd is w.
                    int oldB = b;
                    a = oldB;
                    b = c;
                    g = w;
                    state = 2;
                } else {
                    state = 0;
                    a = b = -1;
                    g = 0;
                }
            }
        }

        ++i;
    }

    if (state == 1) {
        finish(a, a);
    } else if (state == 2) {
        finish(a, b);
    }

    // This point is unreachable for a valid permutation.
    finish(1, 1);
}
