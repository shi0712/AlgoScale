#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    auto reset = [&]() {
        cout << "R\n" << flush;
    };

    auto ask = [&](int idx) -> char {
        cout << "? " << idx + 1 << '\n' << flush;
        string s;
        if (!(cin >> s)) exit(0);
        if (s == "E" || s == "-1" || s[0] == '-') exit(0);
        if (s[0] != 'Y' && s[0] != 'N') exit(0);
        return s[0];
    };

    const int blocks = n / k;
    vector<vector<int>> alive(blocks);

    // Remove duplicates inside each block.
    for (int b = 0; b < blocks; ++b) {
        if (k == 1) {
            alive[b].push_back(b * k);
            continue;
        }

        reset();
        for (int j = 0; j < k; ++j) {
            int cafe = b * k + j;
            if (ask(cafe) == 'N') {
                alive[b].push_back(cafe);
            }
        }
    }

    // Compare each block with all earlier blocks.
    for (int b = 1; b < blocks; ++b) {
        for (int a = 0; a < b && !alive[b].empty(); ++a) {
            if (alive[a].empty()) continue;

            const vector<int> A = alive[a];
            const vector<int> B = alive[b];
            const int p = (int)A.size();
            const int q = (int)B.size();

            vector<char> dead(q, false);

            // First pass: A in forward order, then B in forward order.
            reset();
            for (int x : A) ask(x);

            vector<char> firstAnswer(q);
            for (int t = 0; t < q; ++t) {
                firstAnswer[t] = ask(B[t]);
                if (firstAnswer[t] == 'Y') dead[t] = true;
            }

            // Items not completely compared against all of A in the first pass.
            vector<int> need;
            int maxPrefix = 0;

            for (int t = 0; t < q; ++t) {
                if (dead[t]) continue;

                // Before B[t], the memory contains p + t previous queries.
                // If this exceeds k, the first (p + t - k) items of A were missed.
                int missingPrefix = p + t - k;
                if (missingPrefix > 0) {
                    need.push_back(t);
                    maxPrefix = max(maxPrefix, missingPrefix);
                }
            }

            if (!need.empty()) {
                // Second pass: the needed prefix of A in reverse order,
                // then the remaining B items in reverse order.
                reset();
                for (int i = maxPrefix - 1; i >= 0; --i) {
                    ask(A[i]);
                }

                for (auto it = need.rbegin(); it != need.rend(); ++it) {
                    int t = *it;
                    if (ask(B[t]) == 'Y') {
                        dead[t] = true;
                    }
                }
            }

            vector<int> remaining;
            remaining.reserve(q);
            for (int t = 0; t < q; ++t) {
                if (!dead[t]) remaining.push_back(B[t]);
            }
            alive[b].swap(remaining);
        }
    }

    int answer = 0;
    for (const auto& block : alive) {
        answer += (int)block.size();
    }

    cout << "! " << answer << '\n' << flush;
    return 0;
}
