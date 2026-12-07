#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n)) return 0;
    if (!(cin >> k)) return 0;
    if (k == 1) return 0;

    int cur = k;
    const int R = 1;
    int rpos = 0;

    auto norm = [&](int x) {
        x %= n;
        if (x < 0) x += n;
        return x;
    };

    auto rotate = [&](int i, int j) -> int {
        cout << i << ' ' << j << '\n' << flush;
        int x;
        if (!(cin >> x)) exit(0);
        if (x == -1) exit(0);
        cur = x;
        if (cur == 1) exit(0);
        return x;
    };

    auto move_r = [&](int coord) {
        int j = norm(coord - rpos);
        if (j == 0) return;
        rotate(R, j);
        rpos = coord;
    };

    mt19937 rng(123456789);

    vector<int> ord;
    for (int x = 1; x < n; ++x) ord.push_back(x);
    shuffle(ord.begin(), ord.end(), rng);

    vector<int> support;
    bool known = false;
    int low_value = 0;

    for (int c : ord) {
        move_r(c);

        if (!known) {
            if (cur == k + 1) {
                known = true;
                low_value = k;
                support.push_back(0);
            } else if (cur == k - 1) {
                known = true;
                low_value = k - 1;
                support.push_back(c);
            }
        } else if (cur == low_value) {
            support.push_back(c);
        }

        if (known && support.size() >= 2) break;
    }

    int p = 0;
    int q = -1;
    if (!support.empty()) p = support[0];
    if (support.size() >= 2) q = support[1];

    move_r(p);
    int base = cur;

    vector<int> eord;
    for (int x = 0; x < n; ++x) {
        if (x != p && x != q) eord.push_back(x);
    }
    shuffle(eord.begin(), eord.end(), rng);

    int e = -1;
    int f = -1;

    for (int c : eord) {
        move_r(c);
        if (cur > base) {
            if (e == -1) {
                e = c;
                if (cur == n) break;
            } else {
                f = c;
                break;
            }
        }
    }

    if (e == -1) {
        e = eord.empty() ? norm(p + 1) : eord[0];
    }
    move_r(e);

    vector<int> occ, emp;
    auto add = [&](vector<int>& v, int x) {
        if (x < 0 || x == e) return;
        if (find(v.begin(), v.end(), x) != v.end()) return;
        v.push_back(x);
    };

    add(occ, p);
    if (q != -1) add(occ, q);
    if (f != -1) add(occ, f);

    if (f != -1) add(emp, f);
    add(emp, p);
    if (q != -1) add(emp, q);

    vector<int> rest;
    for (int x = 0; x < n; ++x) {
        if (x != e && x != p && x != q && x != f) rest.push_back(x);
    }
    shuffle(rest.begin(), rest.end(), rng);

    for (int x : rest) {
        add(occ, x);
        add(emp, x);
    }

    auto test_e = [&](const vector<int>& order) -> bool {
        int before = cur;
        for (int d : order) {
            move_r(d);
            int diff = cur - before;

            if (diff == 1) return true;
            if (diff == -1) {
                move_r(e);
                return false;
            }
            if (before == n) return true;

            move_r(e);
            before = cur;
        }
        return false;
    };

    vector<int> wheels;
    for (int i = 1; i <= n; ++i) {
        if (i != R) wheels.push_back(i);
    }
    shuffle(wheels.begin(), wheels.end(), rng);

    for (int i : wheels) {
        int tpos = 0;
        int low = cur;
        int low_seen = 0;
        bool found = false;

        for (int pass = 0; pass < 2 && !found; ++pass) {
            vector<int> order;

            if (pass == 0) {
                order.push_back(0);
                vector<int> v;
                for (int x = 1; x < n; ++x) v.push_back(x);
                shuffle(v.begin(), v.end(), rng);
                order.insert(order.end(), v.begin(), v.end());
            } else {
                order.resize(n);
                iota(order.begin(), order.end(), 0);
                shuffle(order.begin(), order.end(), rng);
            }

            for (int c : order) {
                int j = norm(c - tpos);
                if (j != 0) {
                    rotate(i, j);
                    tpos = c;
                }

                if (cur < low) low = cur;

                if (pass == 0) {
                    if (cur != low) continue;
                    ++low_seen;
                }

                const vector<int>& ds =
                    (pass == 0 && low_seen == 1) ? emp : occ;

                if (test_e(ds)) {
                    rotate(i, norm(p - e));
                    move_r(e);
                    found = true;
                    break;
                }
            }
        }
    }

    int final_shift = norm(e - p);
    for (int i : wheels) rotate(i, final_shift);

    return 0;
}
