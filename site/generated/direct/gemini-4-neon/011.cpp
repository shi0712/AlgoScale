#include <algorithm>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

using namespace std;

using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u128 evalF(u64 a, u64 b, u64 x, u128 y) {
    return (u128)x * ((u128)2 * a * y + (u128)a * x + (u128)2 * b);
}

inline u128 floor_f(u64 a, u64 b, u128 X, u64 x) {
    u128 num = X - (u128)a * x * x - (u128)2 * b * x;
    return num / ((u128)2 * a * x);
}

// Checks whether f'(u) >= -dy / dx, i.e., dx * (X + a * u^2) <= 2 * a * u^2 * dy
inline bool tangent_flatter(u64 a, u128 X, u64 u, u64 dx, u128 dy) {
    u128 au2 = (u128)a * u * u;
    return (u128)dx * (X + au2) <= (u128)2 * au2 * dy;
}

struct Node {
    u64 bx;
    u128 by;
    u64 sx;
    u128 sy;
    u64 cnt;

    pair<u64, u128> get(u64 j) const {
        return {bx + j * sx, by + (u128)j * sy};
    }

    pair<u64, u128> top() const {
        return get(cnt);
    }
};

bool check_ge_k(u64 n, u64 k, u64 a, u64 b, u128 X) {
    // D1: largest d in [0, n - 1] such that V(n - d, d) <= X
    u64 lo = 0, hi = n;
    while (lo + 1 < hi) {
        u64 mid = lo + (hi - lo) / 2;
        if (evalF(a, b, mid, n - mid) <= X) lo = mid;
        else hi = mid;
    }
    u64 D1 = lo;

    u128 ans = (u128)D1 * n - (u128)D1 * (D1 + 1) / 2;
    if (ans >= k) return true;

    // D2: largest d in [D1, n - 1] such that V(1, d) <= X
    lo = D1;
    hi = n;
    while (lo + 1 < hi) {
        u64 mid = lo + (hi - lo) / 2;
        if (evalF(a, b, mid, 1) <= X) lo = mid;
        else hi = mid;
    }
    u64 D2 = lo;

    if (D2 > 20000002ULL) return true;
    if (D1 >= D2) return ans >= k;

    u64 x = D1;
    u64 direct_end = min(D2, max(D1, 32768ULL));
    while (x < direct_end) {
        ++x;
        ans += floor_f(a, b, X, x);
        if (ans >= k) return true;
    }
    if (x == D2) return ans >= k;

    u128 y = floor_f(a, b, X, x) + 1;

    auto ok = [&](u64 dx, u128 dy) -> bool {
        return x + dx <= D2 && y > dy && evalF(a, b, x + dx, y - dy) > X;
    };

    vector<Node> st;
    st.reserve(64);
    st.push_back({0, 0, 1, 0, 1});
    u64 lx = 0;
    u128 ly = 1;
    bool has_last = true;

    while (x < D2) {
        while (!st.empty()) {
            auto [dx, dy] = st.back().top();
            if (x + dx > D2) {
                st.clear();
                st.push_back({0, 0, 1, 0, 1});
                lx = 0;
                ly = 1;
                has_last = true;
                break;
            }
            if (ok(dx, dy)) break;
            has_last = true;
            if (st.back().cnt == 1) {
                lx = dx;
                ly = dy;
                st.pop_back();
            } else {
                auto [dx1, dy1] = st.back().get(1);
                if (!ok(dx1, dy1)) {
                    lx = dx1;
                    ly = dy1;
                    st.pop_back();
                } else {
                    u64 l = 1, r = st.back().cnt;
                    while (l + 1 < r) {
                        u64 mid = l + (r - l) / 2;
                        auto [mx, my] = st.back().get(mid);
                        if (ok(mx, my)) l = mid;
                        else r = mid;
                    }
                    auto [fx, fy] = st.back().get(l + 1);
                    lx = fx;
                    ly = fy;
                    st.back().cnt = l;
                    break;
                }
            }
        }

        if (has_last) {
            while (true) {
                auto [dx2, dy2] = st.back().top();
                if (x + dx2 + lx > D2 || y <= dy2 + ly) break;

                if (ok(dx2 + lx, dy2 + ly)) {
                    u64 max_k = (lx == 0) ? 0 : (D2 - x - dx2) / lx;
                    u64 l = 1, r = 1;
                    while (true) {
                        u64 nr = r * 2;
                        if ((lx == 0 || nr <= max_k) && ok(dx2 + nr * lx, dy2 + (u128)nr * ly)) {
                            r = nr;
                        } else {
                            break;
                        }
                    }
                    l = r;
                    r = r * 2;
                    while (l + 1 < r) {
                        u64 mid = l + (r - l) / 2;
                        if ((lx == 0 || mid <= max_k) && ok(dx2 + mid * lx, dy2 + (u128)mid * ly)) {
                            l = mid;
                        } else {
                            r = mid;
                        }
                    }
                    st.push_back({dx2, dy2, lx, ly, l});
                } else {
                    if (tangent_flatter(a, X, x + dx2 + lx, dx2, dy2)) {
                        break;
                    }
                    u64 max_k = (D2 - x - lx) / dx2;
                    u64 l = 1, r = 1;
                    while (r < max_k) {
                        u64 nr = min(max_k, r * 2);
                        if (tangent_flatter(a, X, x + nr * dx2 + lx, dx2, dy2) ||
                            ok(nr * dx2 + lx, (u128)nr * dy2 + ly)) {
                            r = nr;
                            break;
                        }
                        l = nr;
                        r = nr;
                    }
                    u64 bl = l, br = r + 1;
                    while (bl + 1 < br) {
                        u64 mid = bl + (br - bl) / 2;
                        if (!ok(mid * dx2 + lx, (u128)mid * dy2 + ly) &&
                            !tangent_flatter(a, X, x + mid * dx2 + lx, dx2, dy2)) {
                            bl = mid;
                        } else {
                            br = mid;
                        }
                    }
                    u64 kk = bl + 1;
                    if (kk <= max_k && ok(kk * dx2 + lx, (u128)kk * dy2 + ly)) {
                        u64 old_lx = lx;
                        u128 old_ly = ly;
                        lx = bl * dx2 + old_lx;
                        ly = (u128)bl * dy2 + old_ly;
                        st.push_back({0, 0, kk * dx2 + old_lx, (u128)kk * dy2 + old_ly, 1});
                    } else {
                        break;
                    }
                }
            }
        }

        auto [dx, dy] = st.back().top();
        u64 max_t = (D2 - x) / dx;
        if (dy > 0) {
            u128 mt = (y - 1) / dy;
            if (mt < max_t) max_t = (u64)mt;
        }
        u64 l = 1, r = max_t + 1;
        while (l + 1 < r) {
            u64 mid = l + (r - l) / 2;
            if (evalF(a, b, x + mid * dx, y - (u128)mid * dy) > X) {
                l = mid;
            } else {
                r = mid;
            }
        }
        u64 t = l;
        u128 step_area = (u128)t * dx * y
                       - (u128)dx * dy * ((u128)t * (t - 1) / 2)
                       - (u128)t * ((u128)dx * dy + dx + dy + 1) / 2;
        ans += step_area;
        if (ans >= k) return true;
        x += t * dx;
        y -= (u128)t * dy;
    }

    return ans >= k;
}

void print_u128(u128 v) {
    if (v == 0) {
        cout << '0';
        return;
    }
    string s;
    while (v > 0) {
        s.push_back(static_cast<char>('0' + (v % 10)));
        v /= 10;
    }
    reverse(s.begin(), s.end());
    cout << s;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    u64 n, k, a, b;
    if (!(cin >> n >> k >> a >> b)) return 0;

    u128 L = 0;
    u64 max_d = min(n - 1, 20000003ULL);
    u128 R = evalF(a, b, max_d, 1);

    while (L < R) {
        u128 mid = L + (R - L) / 2;
        if (check_ge_k(n, k, a, b, mid)) R = mid;
        else L = mid + 1;
    }

    u64 g = std::gcd(static_cast<u64>(L % a), a);
    print_u128(L / g);
    cout << ' ' << (a / g) << '\n';

    return 0;
}
