#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    map<array<int, 3>, int64> memo;

    auto ask = [&](int a, int b, int c) -> int64 {
        array<int, 3> key{a, b, c};
        sort(key.begin(), key.end());

        auto it = memo.find(key);
        if (it != memo.end()) return it->second;

        cout << "? " << key[0] << ' ' << key[1] << ' ' << key[2] << '\n' << flush;

        int64 response;
        cin >> response;
        if (response == -1) exit(0);

        memo[key] = response;
        return response;
    };

    auto answer = [&](int a, int b) {
        cout << "! " << a << ' ' << b << '\n' << flush;
        exit(0);
    };

    vector<int64> responses(n + 1);
    int64 maxResponse = -1;
    int maxIndex = -1;
    bool allEqual = true;
    int64 firstResponse = -1;

    for (int k = 3; k <= n; ++k) {
        int64 current = ask(1, 2, k);
        responses[k] = current;

        if (k == 3) {
            firstResponse = current;
        } else if (current != firstResponse) {
            allEqual = false;
        }

        if (current > maxResponse) {
            maxResponse = current;
            maxIndex = k;
        }
    }

    if (allEqual) {
        // All answers to (1,2,k) are equal.
        int m = n - 2;
        int last = 3;
        int pairedEnd = n;

        if (m % 2 == 1) {
            pairedEnd = n - 1;
            last = n;
        }

        for (int k = 3; k + 1 <= pairedEnd; k += 2) {
            int64 current = ask(1, k, k + 1);
            if (current > firstResponse) {
                answer(k, k + 1);
            }
        }

        if (m % 2 == 1) {
            int partner = 3;
            int64 current = ask(1, last, partner);
            if (current > firstResponse) {
                answer(last, partner);
            }
        }

        answer(1, 2);
    }

    // maxIndex is guaranteed to be either a global minimum or a global maximum.
    int p = maxIndex;

    vector<int> remaining;
    remaining.reserve(n - 1);
    for (int i = 1; i <= n; ++i) {
        if (i != p) remaining.push_back(i);
    }

    int64 best = -1;
    int bestA = -1, bestB = -1;

    int ptr = 0;
    int sz = static_cast<int>(remaining.size());

    while (ptr + 1 < sz) {
        int a = remaining[ptr];
        int b = remaining[ptr + 1];
        int64 current = ask(p, a, b);

        if (current > best) {
            best = current;
            bestA = a;
            bestB = b;
        }
        ptr += 2;
    }

    if (ptr < sz) {
        int singleton = remaining[ptr];
        int partner = remaining[0];
        int64 current = ask(p, singleton, partner);

        if (current > best) {
            best = current;
            bestA = singleton;
            bestB = partner;
        }
    }

    // {p, bestA, bestB} contains both a global minimum and a global maximum.
    // One more comparison with an arbitrary fourth index determines whether
    // bestA or bestB is the opposite extreme to p.
    int removeIndex = bestA;
    int keepIndex = bestB;
    int fourth = -1;

    // Prefer an already cached query if possible.
    for (int r = 1; r <= n && fourth == -1; ++r) {
        if (r == p || r == bestA || r == bestB) continue;

        array<int, 3> key1{p, bestB, r};
        sort(key1.begin(), key1.end());
        if (memo.find(key1) != memo.end()) {
            removeIndex = bestA;
            keepIndex = bestB;
            fourth = r;
            break;
        }

        array<int, 3> key2{p, bestA, r};
        sort(key2.begin(), key2.end());
        if (memo.find(key2) != memo.end()) {
            removeIndex = bestB;
            keepIndex = bestA;
            fourth = r;
            break;
        }
    }

    if (fourth == -1) {
        for (int r = 1; r <= n; ++r) {
            if (r != p && r != bestA && r != bestB) {
                fourth = r;
                break;
            }
        }
    }

    int64 check = ask(p, keepIndex, fourth);

    if (check < best) {
        answer(p, removeIndex);
    } else {
        answer(p, keepIndex);
    }

    return 0;
}
