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

    auto query = [&](int c) -> bool {
        cout << "? " << c << "\n" << flush;
        char res;
        if (!(cin >> res) || res == 'E') {
            exit(0);
        }
        return res == 'Y';
    };

    auto reset = [&]() {
        cout << "R\n" << flush;
    };

    vector<bool> alive(n + 1, true);

    int B = max(1, k / 2);
    int M = n / B;

    bool first_path = true;
    for (int s = 0; s < M / 2; ++s) {
        bool queried_in_path = false;
        for (int step = 0; step < M; ++step) {
            int b;
            if (step == 0) {
                b = s;
            } else if (step % 2 == 1) {
                b = (s + (step + 1) / 2) % M;
            } else {
                b = (s - step / 2 + M) % M;
            }

            int start = b * B + 1;
            int end = start + B - 1;
            for (int c = start; c <= end; ++c) {
                if (!alive[c]) continue;
                if (!queried_in_path) {
                    if (!first_path) {
                        reset();
                    }
                    first_path = false;
                    queried_in_path = true;
                }
                if (query(c)) {
                    alive[c] = false;
                }
            }
        }
    }

    int d = 0;
    for (int i = 1; i <= n; ++i) {
        if (alive[i]) ++d;
    }

    cout << "! " << d << "\n" << flush;
    return 0;
}
