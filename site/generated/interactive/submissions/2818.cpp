#include <bits/stdc++.h>
using namespace std;
using ll = long long;

ll N;
map<pair<ll, ll>, bool> cache;

bool ask(ll x, ll y) {
    if (x < 1 || x > N || y < 1 || y > N) return false;
    auto key = make_pair(x, y);
    if (cache.count(key)) return cache[key];
    cout << "? " << x << " " << y << endl;
    cout.flush();
    string resp;
    if (!(cin >> resp)) exit(0);
    if (resp == "true") {
        cache[key] = true;
        return true;
    } else if (resp == "false") {
        cache[key] = false;
        return false;
    } else {
        exit(0);
    }
}

ll find_left(ll x0, ll y) {
    if (x0 == 1) return 1;
    ll step = 1;
    while (true) {
        ll x = x0 - step;
        if (x < 1) return 1;
        if (!ask(x, y)) break;
        step <<= 1;
    }
    ll low = x0 - step;                 // false
    ll high = (step == 1) ? x0 : x0 - step / 2; // true
    while (high - low > 1) {
        ll mid = (low + high) / 2;
        if (ask(mid, y)) high = mid;
        else low = mid;
    }
    return high;
}

ll find_right(ll x0, ll y) {
    if (x0 == N) return N;
    ll step = 1;
    while (true) {
        ll x = x0 + step;
        if (x > N) return N;
        if (!ask(x, y)) break;
        step <<= 1;
    }
    ll low = (step == 1) ? x0 : x0 + step / 2; // true
    ll high = x0 + step;                       // false
    while (high - low > 1) {
        ll mid = (low + high) / 2;
        if (ask(mid, y)) low = mid;
        else high = mid;
    }
    return low;
}

ll find_bottom(ll y0, ll x) {
    if (y0 == 1) return 1;
    ll step = 1;
    while (true) {
        ll y = y0 - step;
        if (y < 1) return 1;
        if (!ask(x, y)) break;
        step <<= 1;
    }
    ll low = y0 - step;
    ll high = (step == 1) ? y0 : y0 - step / 2;
    while (high - low > 1) {
        ll mid = (low + high) / 2;
        if (ask(x, mid)) high = mid;
        else low = mid;
    }
    return high;
}

ll find_top(ll y0, ll x) {
    if (y0 == N) return N;
    ll step = 1;
    while (true) {
        ll y = y0 + step;
        if (y > N) return N;
        if (!ask(x, y)) break;
        step <<= 1;
    }
    ll low = (step == 1) ? y0 : y0 + step / 2;
    ll high = y0 + step;
    while (high - low > 1) {
        ll mid = (low + high) / 2;
        if (ask(x, mid)) low = mid;
        else high = mid;
    }
    return low;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    ll X0, Y0;
    cin >> N >> X0 >> Y0;

    ll X_left = find_left(X0, Y0);
    ll X_right = find_right(X0, Y0);
    ll M = X_right - X_left + 1;

    ll Y_bottom = find_bottom(Y0, X0);
    ll Y_top = find_top(Y0, X0);
    // M should equal Y_top - Y_bottom + 1

    // Cardinal 2M queries
    bool L2 = ask(X_left - 2 * M, Y_bottom);
    bool R2 = ask(X_left + 2 * M, Y_bottom);
    bool D2 = ask(X_left, Y_bottom - 2 * M);
    bool U2 = ask(X_left, Y_bottom + 2 * M);

    int i = -1, j = -1;

    if (L2 && R2 && U2 && D2) {
        i = 2; j = 2;
    } else if (R2 && U2 && !L2 && !D2) {
        // (0,0) or (1,1)
        bool R4 = ask(X_left + 4 * M, Y_bottom);
        if (R4) { i = 0; j = 0; }
        else { i = 1; j = 1; }
    } else if (R2 && D2 && !L2 && !U2) {
        // (0,4) or (1,3)
        bool R4 = ask(X_left + 4 * M, Y_bottom);
        if (R4) { i = 0; j = 4; }
        else { i = 1; j = 3; }
    } else if (L2 && U2 && !R2 && !D2) {
        // (4,0) or (3,1)
        bool L4 = ask(X_left - 4 * M, Y_bottom);
        if (L4) { i = 4; j = 0; }
        else { i = 3; j = 1; }
    } else if (L2 && D2 && !R2 && !U2) {
        // (4,4) or (3,3)
        bool L4 = ask(X_left - 4 * M, Y_bottom);
        if (L4) { i = 4; j = 4; }
        else { i = 3; j = 3; }
    } else if (R2 && U2 && D2 && !L2) {
        i = 0; j = 2;
    } else if (L2 && R2 && U2 && !D2) {
        i = 2; j = 0;
    } else if (L2 && R2 && D2 && !U2) {
        i = 2; j = 4;
    } else if (L2 && U2 && D2 && !R2) {
        i = 4; j = 2;
    } else {
        // Should not happen
        i = 2; j = 2;
    }

    ll center_x = X_left + (2 - i) * M + (M - 1) / 2;
    ll center_y = Y_bottom + (2 - j) * M + (M - 1) / 2;

    cout << "! " << center_x << " " << center_y << endl;
    cout.flush();
    return 0;
}
