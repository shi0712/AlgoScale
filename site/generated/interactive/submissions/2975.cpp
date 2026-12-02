#include <bits/stdc++.h>
using namespace std;

double query(int x1, int y1, int x2, int y2) {
    cout << "query " << x1 << " " << y1 << " " << x2 << " " << y2 << endl;
    double L;
    cin >> L;
    if (L < 0) exit(0);
    return L;
}

int main() {
    vector<pair<int, double>> pos;
    // Query horizontal lines to find cy and r.
    // Spacing 199 guarantees a positive length for any r >= 100.
    for (int i = 0; i <= 501; ++i) {
        int y = 102 + 199 * i;
        double L = query(0, y, 100000, y);
        if (L > 1e-9) {
            pos.push_back({y, L});
        }
    }
    // Ensure we have at least two positive measurements.
    if (pos.size() < 2) {
        if (pos.empty()) {
            // Should never happen with the chosen covering.
            return 0;
        }
        int y0 = pos[0].first;
        double L0 = pos[0].second;
        double L1 = query(0, y0 + 1, 100000, y0 + 1);
        if (L1 > 1e-9) {
            pos.push_back({y0 + 1, L1});
        } else {
            double L2 = query(0, y0 - 1, 100000, y0 - 1);
            pos.push_back({y0 - 1, L2});
        }
    }
    // Use the first and last positive measurements to solve for cy and r.
    int y1 = pos.front().first;
    double L1 = pos.front().second;
    int y2 = pos.back().first;
    double L2 = pos.back().second;
    double a = L1 / 2.0;
    double b = L2 / 2.0;
    double cy_est = (y1 + y2) / 2.0 + (b * b - a * a) / (2.0 * (y2 - y1));
    int cy = (int)round(cy_est);
    double r_est = sqrt((cy - y1) * (cy - y1) + a * a);
    int r = (int)round(r_est);

    // Query a slanted line to find cx.
    // Line: y = cy + (r / 100000) * x, from (0, cy) to (100000, cy + r).
    double L = query(0, cy, 100000, cy + r);
    double d = sqrt((double)r * r - (L / 2.0) * (L / 2.0));
    double cx_est = d * sqrt((double)r * r + 100000.0 * 100000.0) / r;
    int cx = (int)round(cx_est);

    cout << "answer " << cx << " " << cy << " " << r << endl;
    return 0;
}
