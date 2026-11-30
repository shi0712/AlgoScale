#include <bits/stdc++.h>
using namespace std;

double query(int x1, int y1, int x2, int y2) {
    cout << "query " << x1 << ' ' << y1 << ' ' << x2 << ' ' << y2 << endl;
    cout.flush();
    double res;
    if (!(cin >> res)) exit(0);
    if (res < 0) exit(0);
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    const double EPS = 1e-3;
    
    // Find the smallest y where the horizontal chord is positive.
    int lo = 0, hi = 100000;
    double len = 0;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        len = query(0, mid, 100000, mid);
        if (len > EPS) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    int y_min = lo;
    // The last query may not have been at y_min; query it to get the exact chord length.
    len = query(0, y_min, 100000, y_min);
    
    // At y_min the distance to the center is exactly r-1.
    // Chord length L = 2 * sqrt(r^2 - (r-1)^2) = 2 * sqrt(2r - 1).
    double halfL = len / 2.0;
    int r = (int)round((halfL * halfL + 1.0) / 2.0);
    int y0 = y_min + r - 1;
    
    // Find the smallest x where the vertical chord is positive.
    lo = 0; hi = 100000;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        len = query(mid, 0, mid, 100000);
        if (len > EPS) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    int x_min = lo;
    int x0 = x_min + r - 1;
    
    cout << "answer " << x0 << ' ' << y0 << ' ' << r << endl;
    cout.flush();
    return 0;
}
