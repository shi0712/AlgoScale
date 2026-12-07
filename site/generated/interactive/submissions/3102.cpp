#include <bits/stdc++.h>
using namespace std;

struct SegmentTree {
    static constexpr int NEG = -1000000000;

    int n;
    vector<int> mx, lazy;

    explicit SegmentTree(int n) : n(n), mx(4 * n + 5, NEG), lazy(4 * n + 5, 0) {}

    void apply(int v, int delta) {
        mx[v] += delta;
        lazy[v] += delta;
    }

    void push(int v) {
        if (lazy[v] != 0) {
            apply(v * 2, lazy[v]);
            apply(v * 2 + 1, lazy[v]);
            lazy[v] = 0;
        }
    }

    void pull(int v) {
        mx[v] = max(mx[v * 2], mx[v * 2 + 1]);
    }

    void assign(int v, int l, int r, int pos, int value) {
        if (l == r) {
            mx[v] = value;
            lazy[v] = 0;
            return;
        }
        push(v);
        int m = (l + r) / 2;
        if (pos <= m) assign(v * 2, l, m, pos, value);
        else assign(v * 2 + 1, m + 1, r, pos, value);
        pull(v);
    }

    void assign(int pos, int value) {
        assign(1, 0, n, pos, value);
    }

    void add(int v, int l, int r, int ql, int qr, int delta) {
        if (ql <= l && r <= qr) {
            apply(v, delta);
            return;
        }
        push(v);
        int m = (l + r) / 2;
        if (ql <= m) add(v * 2, l, m, ql, qr, delta);
        if (qr > m) add(v * 2 + 1, m + 1, r, ql, qr, delta);
        pull(v);
    }

    void add(int l, int r, int delta) {
        add(1, 0, n, l, r, delta);
    }

    int get(int v, int l, int r, int pos) {
        if (l == r) return mx[v];
        push(v);
        int m = (l + r) / 2;
        if (pos <= m) return get(v * 2, l, m, pos);
        return get(v * 2 + 1, m + 1, r, pos);
    }

    int get(int pos) {
        return get(1, 0, n, pos);
    }

    int first_ge(int v, int l, int r, int value) {
        if (mx[v] < value) return -1;
        if (l == r) return l;
        push(v);
        int m = (l + r) / 2;
        int result = first_ge(v * 2, l, m, value);
        if (result != -1) return result;
        return first_ge(v * 2 + 1, m + 1, r, value);
    }

    int first_ge(int value) {
        return first_ge(1, 0, n, value);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, t;
    if (!(cin >> n >> t)) return 0;

    SegmentTree seg(n);
    set<int> known;

    auto raw_mark = [&](int pos, int value) {
        auto result = known.insert(pos);
        if (result.second) seg.assign(pos, value);
    };

    auto fill_between = [&](int left, int right, int left_value, int right_value) {
        if (left + 1 >= right) return;
        int difference = right_value - left_value;
        if (difference == 0) {
            for (int pos = left + 1; pos < right; ++pos) raw_mark(pos, left_value);
        } else if (difference == right - left) {
            for (int pos = left + 1; pos < right; ++pos) {
                raw_mark(pos, left_value + (pos - left));
            }
        }
    };

    auto mark = [&](int pos, int value) {
        if (known.find(pos) != known.end()) return;
        raw_mark(pos, value);

        auto it = known.find(pos);

        if (it != known.begin()) {
            auto before = prev(it);
            int left = *before;
            fill_between(left, pos, seg.get(left), value);
        }

        auto after = next(it);
        if (after != known.end()) {
            int right = *after;
            fill_between(pos, right, value, seg.get(right));
        }
    };

    auto ask_prefix = [&](int pos) {
        cout << "? 1 " << pos << endl;
        int sum;
        if (!(cin >> sum) || sum < 0) exit(0);
        int zeros = pos - sum;
        mark(pos, zeros);
        return zeros;
    };

    mark(0, 0);

    for (int round = 0; round < t; ++round) {
        int k;
        if (!(cin >> k)) return 0;

        int answer = -1;

        while (true) {
            int upper = seg.first_ge(k);
            int lower;
            bool has_upper = upper != -1;

            if (has_upper) {
                auto it = known.lower_bound(upper);
                lower = *prev(it);
            } else {
                lower = *known.rbegin();
                upper = n;
            }

            int left_pos = lower + 1;
            int right_pos = upper;

            if (left_pos >= right_pos) {
                answer = right_pos;
                break;
            }

            int lower_zeros = seg.get(lower);
            int length = right_pos - left_pos + 1;

            if (has_upper) {
                int upper_zeros = seg.get(upper);
                int total_zeros = upper_zeros - lower_zeros;
                int needed = k - lower_zeros;

                if (total_zeros == length) {
                    answer = left_pos + needed - 1;
                    break;
                }

                long double expected =
                    (left_pos - 1) +
                    (long double)needed * (length + 1) / (total_zeros + 1);

                long long candidate = (long long)floor(expected);
                candidate = max<long long>(left_pos, min<long long>(right_pos - 1, candidate));
                int p = (int)candidate;

                int margin = length / 8;
                int low = left_pos + margin;
                int high = right_pos - 1 - margin;
                if (low <= high) p = max(low, min(high, p));

                ask_prefix(p);
            } else {
                long double density = (long double)(lower_zeros + 1) / (lower + 2);
                density = max(density, (long double)1 / (n + 2));
                density = min(density, (long double)1);

                long double expected =
                    (left_pos - 1) + (long double)(k - lower_zeros) / density;

                long long candidate = (long long)floor(expected);
                candidate = max<long long>(left_pos, min<long long>(right_pos - 1, candidate));
                int p = (int)candidate;

                int margin = length / 8;
                int low = left_pos + margin;
                int high = right_pos - 1 - margin;
                if (low <= high) p = max(low, min(high, p));

                ask_prefix(p);
            }
        }

        mark(answer - 1, k - 1);
        mark(answer, k);
        seg.add(answer, n, -1);

        cout << "! " << answer << endl;
    }

    return 0;
}
