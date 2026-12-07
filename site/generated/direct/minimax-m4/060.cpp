#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using u128 = unsigned __int128;

static ll ceil_div(ll a, ll b) {
    return (a - 1) / b + 1;
}

static ll ceil_div_u128(u128 a, ll b) {
    return static_cast<ll>((a - 1) / static_cast<u128>(b) + 1);
}

static ll floor_sqrt_ratio(u128 numerator, ll denominator) {
    u128 limit = numerator / static_cast<u128>(denominator);
    ll lo = 0;
    ll hi = 1000000000000000000LL;

    while (lo < hi) {
        ll mid = lo + (hi - lo + 1) / 2;
        u128 square = static_cast<u128>(mid) * static_cast<u128>(mid);
        if (square <= limit) {
            lo = mid;
        } else {
            hi = mid - 1;
        }
    }
    return lo;
}

static ll minimum_segments(ll h, ll w, ll s) {
    ll pmax = min(h, s);

    auto value = [&](ll p) -> ll {
        ll horizontal = ceil_div(h, p);
        ll q = s / p;
        if (q > w) {
            q = w;
        }
        ll vertical = ceil_div(w, q);
        return horizontal + vertical;
    };

    ll best = LLONG_MAX;

    auto consider = [&](ll p) {
        best = min(best, value(p));
    };

    ll p0 = floor_sqrt_ratio(static_cast<u128>(h) * static_cast<u128>(s), w);
    ll q0 = floor_sqrt_ratio(static_cast<u128>(w) * static_cast<u128>(s), h);

    auto add_p = [&](ll p) {
        p = max(1LL, min(pmax, p));
        consider(p);
    };

    add_p(1);
    add_p(pmax);
    add_p(p0 - 1);
    add_p(p0);
    add_p(p0 + 1);
    add_p(s / w);

    ll qmax = min(w, s);

    auto add_q = [&](ll q) {
        q = max(1LL, min(qmax, q));
        add_p(s / q);
    };

    add_q(1);
    add_q(qmax);
    add_q(q0 - 1);
    add_q(q0);
    add_q(q0 + 1);

    auto block = [&](ll p) -> pair<ll, ll> {
        ll a = ceil_div(h, p);
        ll left_a = ceil_div(h, a);
        ll right_a = (a == 1 ? h : (h - 1) / (a - 1));

        ll q = s / p;
        ll left_q;
        ll right_q;

        if (q >= w) {
            left_q = 1;
            right_q = s / w;
        } else {
            left_q = s / (q + 1) + 1;
            right_q = s / q;
        }

        ll left = max({1LL, left_a, left_q});
        ll right = min({pmax, right_a, right_q});
        return {left, right};
    };

    auto lower_bound_block = [&](ll left, ll right) -> ll {
        ll horizontal = ceil_div(h, right);
        ll vertical = ceil_div_u128(
            static_cast<u128>(w) * static_cast<u128>(left), s
        );
        return horizontal + vertical;
    };

    auto continuous_ge = [&](ll p, ll bound) -> bool {
        u128 base = static_cast<u128>(h / p);
        u128 wp = static_cast<u128>(w) * static_cast<u128>(p);
        base += wp / static_cast<u128>(s);

        if (base >= static_cast<u128>(bound)) {
            return true;
        }

        u128 difference = static_cast<u128>(bound) - base;
        if (difference >= 2) {
            return false;
        }

        u128 lhs = static_cast<u128>(h % p) * static_cast<u128>(s)
                 + (wp % static_cast<u128>(s)) * static_cast<u128>(p);
        u128 rhs = static_cast<u128>(p) * static_cast<u128>(s);
        return lhs >= rhs;
    };

    ll pivot = max(1LL, min(pmax, p0));
    auto [pivot_left, pivot_right] = block(pivot);
    consider(pivot);

    ll left_p = pivot_left - 1;
    ll right_p = pivot_right + 1;
    bool has_left = left_p >= 1;
    bool has_right = right_p <= pmax;

    while ((has_left || has_right) && best > 2) {
        if (has_left) {
            auto [left, right] = block(left_p);

            if (continuous_ge(right, best)) {
                has_left = false;
            } else {
                if (lower_bound_block(left, right) < best) {
                    consider(left);
                }
                left_p = left - 1;
                if (left_p < 1) {
                    has_left = false;
                }
            }
        }

        if (has_right) {
            auto [left, right] = block(right_p);

            if (continuous_ge(left, best)) {
                has_right = false;
            } else {
                if (lower_bound_block(left, right) < best) {
                    consider(left);
                }
                right_p = right + 1;
                if (right_p > pmax) {
                    has_right = false;
                }
            }
        }
    }

    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;

    while (t--) {
        ll h, w, s;
        cin >> h >> w >> s;

        if (static_cast<u128>(s) >=
            static_cast<u128>(h) * static_cast<u128>(w)) {
            cout << 0 << '\n';
            continue;
        }

        if (h < w) {
            swap(h, w);
        }

        cout << minimum_segments(h, w, s) - 2 << '\n';
    }

    return 0;
}
