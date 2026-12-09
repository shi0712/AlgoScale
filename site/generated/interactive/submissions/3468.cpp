#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, M;
    if (!(cin >> N >> M)) return 0;

    vector<int> p(N);
    iota(p.begin(), p.end(), 1);
    mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count());
    shuffle(p.begin(), p.end(), rng);

    auto ask = [&](int x, int y) -> int {
        cout << "? " << x << " " << y << "\n" << flush;
        int res;
        if (!(cin >> res) || res == -1) exit(0);
        return res;
    };

    vector<int> counterfeits;
    counterfeits.reserve(M);
    int genuine = -1;
    int idx = 0;

    while (true) {
        int rem_c = M - (int)counterfeits.size();
        int rem_u = N - idx;
        if (rem_c == 0) {
            break;
        }
        if (rem_u == rem_c) {
            while (idx < N) {
                counterfeits.push_back(p[idx++]);
            }
            break;
        }

        if (genuine == -1) {
            int r = p[idx++];
            vector<int> A = {r}, B;
            while ((int)A.size() <= rem_c && (int)B.size() <= rem_c) {
                int u = p[idx++];
                if (ask(r, u) == 0) {
                    A.push_back(u);
                } else {
                    B.push_back(u);
                }
            }
            if ((int)A.size() > rem_c) {
                genuine = A[0];
                for (int x : B) counterfeits.push_back(x);
            } else {
                genuine = B[0];
                for (int x : A) counterfeits.push_back(x);
            }
        } else {
            int r = p[idx++];
            vector<int> A = {r};
            while ((int)A.size() <= rem_c) {
                int u = p[idx++];
                if (ask(r, u) == 0) {
                    A.push_back(u);
                } else {
                    if (ask(genuine, r) == 0) {
                        counterfeits.push_back(u);
                    } else {
                        for (int x : A) counterfeits.push_back(x);
                    }
                    break;
                }
            }
        }
    }

    cout << "!";
    for (int x : counterfeits) {
        cout << " " << x;
    }
    cout << "\n" << flush;

    return 0;
}
