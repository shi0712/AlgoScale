#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    auto do_query = [&](int x1, int y1, int x2, int y2) -> double {
        cout << "query " << x1 << " " << y1 << " " << x2 << " " << y2 << endl;
        double L;
        if (!(cin >> L)) {
            exit(0);
        }
        return L;
    };

    // Step 1: find a horizontal line that intersects the disk.
    // Query y = 199, 398, ..., 99898 (502 lines).
    // These cover every integer cy in [100, 99900] within distance <= 99 < r.
    int y0 = -1;
    double L0 = 0.0;
    for (int i = 1; i <= 502; ++i) {
        int y = 199 * i;
        double L = do_query(0, y, 100000, y);
        if (L > 0.0) {
            y0 = y;
            L0 = L;
            break;
        }
    }
    if (y0 == -1) {
        return 0;
    }

    // Step 2: find a second positive horizontal line and solve cy, r.
    int cy = 0, r = 0;
    double A0 = (L0 / 2.0) * (L0 / 2.0);
    double L1 = do_query(0, y0 + 1, 100000, y0 + 1);
    if (L1 > 0.0) {
        double A1 = (L1 / 2.0) * (L1 / 2.0);
        double d = (A1 - A0 + 1.0) / 2.0;
        int d_int = (int)round(d);
        cy = y0 + d_int;
        double r2 = A0 + (double)d_int * d_int;
        r = (int)round(sqrt(r2));
    } else {
        double L2 = do_query(0, y0 - 1, 100000, y0 - 1);
        double A1 = (L2 / 2.0) * (L2 / 2.0);
        double d = (A0 - A1 + 1.0) / 2.0;
        int d_int = (int)round(d);
        cy = y0 - 1 + d_int;
        double r2 = A1 + (double)d_int * d_int;
        r = (int)round(sqrt(r2));
    }

    // Step 3: use one slanted line to determine cx.
    // Line: y = 0.0005 * x + c, with c = cy + round(r/2) - 25.
    // This line is guaranteed to intersect the disk for every valid cx,
    // and the distance from the center to the line stays in a safe range.
    int K = (int)round(r / 2.0) - 25;
    int c = cy + K;
    double Ls = do_query(0, c, 100000, c + 50);
    double d_slant2 = (double)r * r - (Ls / 2.0) * (Ls / 2.0);
    if (d_slant2 < 0.0) d_slant2 = 0.0;
    double d_slant = sqrt(d_slant2);
    double S = sqrt(0.0005 * 0.0005 + 1.0);
    double cx_float = (d_slant * S - K) / 0.0005;
    int cx = (int)round(cx_float);

    cout << "answer " << cx << " " << cy << " " << r << endl;

    return 0;
}
