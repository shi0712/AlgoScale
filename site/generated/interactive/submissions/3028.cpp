#include <bits/stdc++.h>
using namespace std;

long long N, Xstart, Ystart;

bool ask(long long x, long long y) {
    if (x < 1 || x > N || y < 1 || y > N) return false;
    cout << "? " << x << " " << y << endl;
    string s;
    if (!(cin >> s)) exit(0);
    return s == "true";
}

// axis: 0 = vary x, 1 = vary y. dir: +1 or -1.
long long first_false_axis(long long x, long long y, int axis, int dir) {
    long long d = 1;
    long long q = -1;
    while (true) {
        long long nx = x, ny = y;
        if (axis == 0) nx = x + dir * d;
        else ny = y + dir * d;
        if (nx < 1 || nx > N || ny < 1 || ny > N) {
            q = (d > N) ? N : d;
            break;
        }
        if (!ask(nx, ny)) {
            q = d;
            break;
        }
        d *= 2;
        if (d > N) {
            q = N;
            break;
        }
    }
    if (q == 1) return 1;
    long long p = q / 2;
    long long lo = p, hi = q;
    while (lo < hi) {
        long long mid = (lo + hi) / 2;
        long long nx = x, ny = y;
        if (axis == 0) nx = x + dir * mid;
        else ny = y + dir * mid;
        bool is_false;
        if (nx < 1 || nx > N || ny < 1 || ny > N) is_false = true;
        else is_false = !ask(nx, ny);
        if (is_false) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

// Find smallest d > d_start with red on the given axis.
long long first_red_after_axis(long long x, long long y, long long d_start, int axis, int dir) {
    long long offset = 1;
    long long q_offset = -1;
    while (true) {
        long long d = d_start + offset;
        long long nx = x, ny = y;
        if (axis == 0) nx = x + dir * d;
        else ny = y + dir * d;
        if (nx < 1 || nx > N || ny < 1 || ny > N) return -1;
        if (ask(nx, ny)) {
            q_offset = offset;
            break;
        }
        offset *= 2;
        if (d > N) return -1;
    }
    long long p_offset = (q_offset == 1) ? 0 : q_offset / 2;
    long long lo = d_start + p_offset;
    long long hi = d_start + q_offset;
    while (lo < hi) {
        long long mid = (lo + hi) / 2;
        long long nx = x, ny = y;
        if (axis == 0) nx = x + dir * mid;
        else ny = y + dir * mid;
        bool is_red;
        if (nx < 1 || nx > N || ny < 1 || ny > N) is_red = false;
        else is_red = ask(nx, ny);
        if (is_red) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> N >> Xstart >> Ystart;

    long long l_x = first_false_axis(Xstart, Ystart, 0, -1);
    long long r_x = first_false_axis(Xstart, Ystart, 0, +1);

    long long M, u;
    if (l_x > 1 && r_x > 1) {
        M = l_x + r_x - 1;
        u = l_x - 1;
    } else {
        long long d_red = first_red_after_axis(Xstart, Ystart, l_x, 0, -1);
        if (d_red != -1) {
            M = d_red - l_x;
            u = l_x - 1;
        } else {
            d_red = first_red_after_axis(Xstart, Ystart, r_x, 0, +1);
            M = d_red - r_x;
            u = M - r_x;
        }
    }

    bool q1 = ask(Xstart + 2 * M, Ystart);
    bool q2 = ask(Xstart - 2 * M, Ystart);
    long long j;
    if (q1 && q2) {
        j = 2;
    } else if (q1 && !q2) {
        bool q3 = ask(Xstart + 4 * M, Ystart);
        j = q3 ? 0 : 1;
    } else if (!q1 && q2) {
        bool q4 = ask(Xstart - 4 * M, Ystart);
        j = q4 ? 4 : 3;
    } else {
        j = 2;
    }

    bool p1 = ask(Xstart, Ystart + 2 * M);
    bool p2 = ask(Xstart, Ystart - 2 * M);
    long long i;
    if (p1 && p2) {
        i = 2;
    } else if (p1 && !p2) {
        bool p3 = ask(Xstart, Ystart + 4 * M);
        i = p3 ? 0 : 1;
    } else if (!p1 && p2) {
        bool p4 = ask(Xstart, Ystart - 4 * M);
        i = p4 ? 4 : 3;
    } else {
        i = 2;
    }

    long long v;
    if (i == 4) {
        long long D = first_false_axis(Xstart, Ystart, 1, -1);
        v = D - 1;
    } else {
        long long U = first_false_axis(Xstart, Ystart, 1, +1);
        v = M - U;
    }

    long long h = (M - 1) / 2;
    long long Cx = Xstart + (2 - j) * M + h - u;
    long long Cy = Ystart + (2 - i) * M + h - v;

    cout << "! " << Cx << " " << Cy << endl;
    return 0;
}
