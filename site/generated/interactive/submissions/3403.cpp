#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n) || n <= 0) {
        return 0;
    }

    map<pair<int, int>, long long> cache;
    auto ask = [&](int l, int r) -> long long {
        auto it = cache.find({l, r});
        if (it != cache.end()) return it->second;
        cout << "? " << l << ' ' << r << '\n';
        cout.flush();
        long long res;
        if (!(cin >> res) || res == -1) {
            exit(0);
        }
        return cache[{l, r}] = res;
    };

    auto get_lb = [](int len, long long s) -> long long {
        return s / static_cast<long long>(bit_floor(static_cast<unsigned long long>(len)));
    };

    auto get_ub = [](int len, long long s) -> long long {
        return static_cast<long long>(bit_floor(static_cast<unsigned long long>(s - len + 1)));
    };

    long long best = 0;

    auto solve = [&](auto& self, int l, int r, long long s) -> void {
        int len = r - l + 1;
        long long ub = get_ub(len, s);
        if (ub <= best) return;

        long long lb = get_lb(len, s);
        if (lb == ub) {
            best = max(best, lb);
            return;
        }

        long long half = s / 2;
        int lo = static_cast<int>(max<long long>(l, static_cast<long long>(r) - half));
        int hi = static_cast<int>(min<long long>(r - 1, static_cast<long long>(l) + half - 1));
        int split = -1;

        while (lo <= hi) {
            long long cur_ub = max({lb, get_ub(lo - l + 1, half), get_ub(r - hi, half)});
            if (cur_ub <= best) return;

            int mid = lo + (hi - lo) / 2;
            long long pref = ask(l, mid);
            if (pref == half) {
                split = mid;
                break;
            } else if (pref < half) {
                lo = mid + 1;
            } else {
                hi = mid - 1;
            }
        }

        if (split == -1) {
            best = max(best, lb);
            return;
        }

        int len1 = split - l + 1;
        int len2 = r - split;
        if (len1 <= len2) {
            self(self, l, split, half);
            self(self, split + 1, r, half);
        } else {
            self(self, split + 1, r, half);
            self(self, l, split, half);
        }
    };

    long long total = ask(1, n);
    solve(solve, 1, n, total);

    cout << "! " << best << '\n';
    cout.flush();
    return 0;
}
