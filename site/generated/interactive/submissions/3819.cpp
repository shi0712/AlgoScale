#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto terminate_now = []() {
        exit(0);
    };

    auto query_sum = [&](int l, int r) -> int64 {
        cout << "? " << l << " " << r << '\n' << flush;
        int64 res;
        if (!(cin >> res)) terminate_now();
        if (res == -1) terminate_now();
        return res;
    };

    int64 total = query_sum(1, n);

    if (n == 1) {
        cout << "! " << total << '\n' << flush;
        return 0;
    }

    // The maximum is a power of two and is at least S / n.
    int64 lower_bound = 1;
    while (lower_bound * (int64)n < total) {
        lower_bound <<= 1;
    }

    int64 best = 0;

    auto update_best = [&](int64 v) {
        if (v > best) best = v;
    };

    function<void(int, int, int64)> solve = [&](int l, int r, int64 sum) {
        int len = r - l + 1;

        if (len == 1) {
            update_best(sum);
            return;
        }

        // Since every element is a positive power of two and len > 1,
        // no element can exceed sum / 2.
        if (sum / 2 <= best) return;

        // No element above the global lower bound can be needed here.
        if (sum / 2 < lower_bound) return;

        // For short intervals, directly determine the elements using len-1 queries.
        if (len <= 8) {
            int64 used = 0;
            for (int i = l; i < r; ++i) {
                int64 v = query_sum(i, i);
                update_best(v);
                used += v;
            }
            int64 last = sum - used;
            update_best(last);
            return;
        }

        int64 target = sum / 2;

        // Locate the first position whose prefix sum reaches target.
        int lo = l;
        int hi = r - 1;

        // If all entries are at least 1, the right side must contain at most
        // target elements, and the left side must contain at most target elements.
        lo = max<int64>(lo, (int64)r - target + 1);
        hi = (int)min<int64>(hi, (int64)l + target - 1);

        int boundary = -1;
        int crossing = -1;

        while (lo <= hi) {
            int mid = lo + (hi - lo) / 2;
            int64 left_sum = query_sum(l, mid);

            if (left_sum == target) {
                boundary = mid;
                break;
            } else if (left_sum < target) {
                lo = mid + 1;
            } else {
                hi = mid - 1;
            }
        }

        if (boundary != -1) {
            int left_len = boundary - l + 1;
            int right_len = r - boundary;

            // Search the side with smaller length first; it has the higher
            // average and is more likely to contain a large element.
            if (left_len <= right_len) {
                solve(l, boundary, target);
                if (target / 2 > best) {
                    solve(boundary + 1, r, target);
                }
            } else {
                solve(boundary + 1, r, target);
                if (target / 2 > best) {
                    solve(l, boundary, target);
                }
            }
        } else {
            // The half-sum boundary was crossed but not hit. The crossing
            // element can provide a useful lower bound.
            crossing = lo;
            if (crossing >= l && crossing <= r) {
                int64 v = query_sum(crossing, crossing);
                update_best(v);
            }
        }
    };

    solve(1, n, total);

    cout << "! " << best << '\n' << flush;
    return 0;
}
