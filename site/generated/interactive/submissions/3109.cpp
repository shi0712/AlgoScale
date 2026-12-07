#include <bits/stdc++.h>
using namespace std;

using ll = long long;

int n;
map<int, ll> pref;
map<ll, int> position;

ll ask(int l, int r) {
    cout << "? " << l << ' ' << r << '\n' << flush;
    ll x;
    if (!(cin >> x) || x < 0) exit(0);
    return x;
}

void add_prefix(int idx, ll value) {
    if (pref.find(idx) != pref.end()) return;
    pref.emplace(idx, value);
    position.emplace(value, idx);
}

ll get_prefix(int idx) {
    auto it = pref.lower_bound(idx);
    if (it != pref.end() && it->first == idx) return it->second;

    int hi = (it == pref.end() ? n : it->first);
    int lo = 0;
    if (it != pref.begin()) {
        auto jt = it;
        --jt;
        lo = jt->first;
    }

    ll value;
    if (idx - lo <= hi - idx) {
        value = pref.at(lo) + ask(lo + 1, idx);
    } else {
        value = pref.at(hi) - ask(idx + 1, hi);
    }

    add_prefix(idx, value);
    return value;
}

int find_split(int l, int r, ll total) {
    ll target = pref.at(l - 1) + total / 2;
    ll step = 1;
    bool binary = false;

    while (true) {
        auto it = position.lower_bound(target);
        if (it != position.end() && it->first == target) return it->second;

        if (it == position.end()) return r;
        if (it == position.begin()) return l - 1;

        int hi = it->second;
        auto jt = it;
        --jt;
        int lo = jt->second;

        if (hi - lo <= 1) return lo;

        if (!binary) {
            bool crossed = false;

            ll xl = lo + step;
            if (xl < hi) {
                ll value = get_prefix(static_cast<int>(xl));
                if (value >= target) crossed = true;
            }

            if (!crossed) {
                ll xr = hi - step;
                if (xr > lo && xr != xl) {
                    ll value = get_prefix(static_cast<int>(xr));
                    if (value >= target) crossed = true;
                }
            }

            if (crossed) {
                binary = true;
            } else {
                step <<= 1;
                if (step >= hi - lo) binary = true;
            }
        } else {
            int mid = lo + (hi - lo) / 2;
            get_prefix(mid);
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n == 1) {
        ll value = ask(1, 1);
        cout << "! " << value << '\n' << flush;
        return 0;
    }

    add_prefix(0, 0);

    ll q = ask(1, n - 1);
    add_prefix(n - 1, q);

    ll total = 1;
    while (total <= q) total <<= 1;
    add_prefix(n, total);

    int l = 1, r = n;

    while (r - l + 1 > 1) {
        int mid = find_split(l, r, total);

        int left_length = mid - l + 1;
        int right_length = r - mid;

        if (left_length <= right_length) {
            r = mid;
        } else {
            l = mid + 1;
        }

        total = pref.at(r) - pref.at(l - 1);
    }

    cout << "! " << pref.at(r) - pref.at(l - 1) << '\n' << flush;
    return 0;
}
