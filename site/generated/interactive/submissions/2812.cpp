#include <bits/stdc++.h>
using namespace std;

int n;
unordered_map<int, int> cache;

int query(int x) {
    if (cache.find(x) != cache.end()) return cache[x];
    cout << "? " << x + 1 << endl;
    cout.flush();
    int res;
    cin >> res;
    if (res == -1) exit(0);
    cache[x] = res;
    return res;
}

int cw(int x, long long k) {
    return (x + k) % n;
}
int ccw(int x, long long k) {
    return (x - k % n + n) % n;
}

// Find a point on the minimum plateau, given a start point where f is decreasing in direction 'dir'.
// dir = +1 for clockwise, -1 for counterclockwise.
pair<int, int> find_min_on_ray(int start, int dir) {
    auto g = [&](int x) {
        int nxt = (dir == 1) ? cw(x, 1) : ccw(x, 1);
        return query(nxt) - query(x);
    };

    long long step = 1;
    while (true) {
        int x = (dir == 1) ? cw(start, step) : ccw(start, step);
        if (g(x) < 0) {
            step *= 2;
            if (step > n) step = n;
        } else {
            break;
        }
    }

    long long low = 1, high = step;
    while (low < high) {
        long long mid = (low + high) / 2;
        int x = (dir == 1) ? cw(start, mid) : ccw(start, mid);
        if (g(x) < 0) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }

    int min_pt = (dir == 1) ? cw(start, low) : ccw(start, low);
    int min_val = query(min_pt);
    return {min_pt, min_val};
}

// Find the farthest point from 'start' in direction 'dir' with value 'val'.
// dir = +1 for clockwise, -1 for counterclockwise.
int find_boundary(int start, int val, int dir) {
    long long step = 1;
    while (true) {
        int pt = (dir == 1) ? cw(start, step) : ccw(start, step);
        if (query(pt) == val) {
            step *= 2;
            if (step > n) step = n;
        } else {
            break;
        }
    }

    long long low = step / 2;
    long long high = step;
    while (low < high) {
        long long mid = (low + high + 1) / 2;
        int pt = (dir == 1) ? cw(start, mid) : ccw(start, mid);
        if (query(pt) == val) {
            low = mid;
        } else {
            high = mid - 1;
        }
    }
    return (dir == 1) ? cw(start, low) : ccw(start, low);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    cache.reserve(1000);

    int v0 = query(0);
    int v1 = query(1);
    int vn = query(n - 1);

    int min_pt, min_val;

    // Plateau case: all three initial points have the same value.
    if (v0 == v1 && v0 == vn) {
        long long step = 1;
        int pt = 0, val = v0;
        while (true) {
            pt = cw(0, step);
            val = query(pt);
            if (val == v0) {
                step *= 2;
                if (step > n) step = n;
            } else {
                break;
            }
        }
        if (val > v0) {
            // Minimum plateau
            min_pt = 0;
            min_val = v0;
        } else {
            // Maximum plateau
            int v_pt = val;
            int pt_next = cw(pt, 1);
            int v_next = query(pt_next);
            if (v_next < v_pt) {
                // Still decreasing, continue clockwise
                auto res = find_min_on_ray(pt, 1);
                min_pt = res.first;
                min_val = res.second;
            } else {
                // pt is on the minimum plateau (or the minimum itself)
                min_pt = pt;
                min_val = v_pt;
            }
        }
    } else if (v0 <= v1 && v0 <= vn) {
        // Local minimum (could be on the minimum plateau)
        min_pt = 0;
        min_val = v0;
    } else if (v1 < v0) {
        // Decreasing clockwise
        auto res = find_min_on_ray(0, 1);
        min_pt = res.first;
        min_val = res.second;
    } else {
        // Decreasing counterclockwise
        auto res = find_min_on_ray(0, -1);
        min_pt = res.first;
        min_val = res.second;
    }

    // The minimum value is D = d(A,B). The minimum plateau is the shorter arc.
    // Its endpoints are the two transmitters.
    int right = find_boundary(min_pt, min_val, 1);
    int left  = find_boundary(min_pt, min_val, -1);

    cout << "! " << right + 1 << " " << left + 1 << endl;
    cout.flush();
    return 0;
}
