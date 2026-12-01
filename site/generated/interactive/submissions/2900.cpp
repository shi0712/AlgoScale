#include <bits/stdc++.h>
using namespace std;

int main() {
    long long cnt;
    if (!(cin >> cnt) || cnt < 0) return 0;

    constexpr long long FULL = (1LL << 30) - 1;

    if (cnt == 29) {
        long long x = (1LL << 29) - 1;
        cout << "- " << x << endl;

        long long next_cnt;
        if (!(cin >> next_cnt) || next_cnt < 0) return 0;

        int zero_bit = 29 - static_cast<int>(next_cnt);
        if (zero_bit < 0 || zero_bit >= 30) return 0;

        cout << "! " << (FULL - (1LL << zero_bit)) << endl;
        return 0;
    }

    long long answer = 0;
    long long total_subtracted = 0;
    int first_unknown = 0;

    while (cnt > 0) {
        if (cnt == 30 - first_unknown) {
            answer += (1LL << 30) - (1LL << first_unknown);
            break;
        }

        long long target = answer + (1LL << first_unknown);
        long long x = target - total_subtracted;

        cout << "- " << x << endl;

        long long next_cnt;
        if (!(cin >> next_cnt) || next_cnt < 0) return 0;

        long long position =
            first_unknown + next_cnt - cnt + 1;

        if (position < first_unknown || position >= 30) return 0;

        answer += 1LL << position;
        --cnt;
        first_unknown = static_cast<int>(position) + 1;
        total_subtracted = target;
    }

    cout << "! " << answer << endl;
    return 0;
}
