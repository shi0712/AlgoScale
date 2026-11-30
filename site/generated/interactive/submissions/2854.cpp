#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    vector<pair<int, int>> vertices(n);
    for (int i = 0; i < n; ++i) {
        cin >> vertices[i].first >> vertices[i].second;
    }

    // Collect distinct x-coordinates
    set<int> x_set;
    for (auto &v : vertices) x_set.insert(v.first);
    vector<int> xs(x_set.begin(), x_set.end());

    // If all vertices share the same x, area is zero.
    if (xs.size() <= 1) {
        cout << "! 0 1" << endl;
        return 0;
    }

    long double total_area = 0;
    for (size_t i = 0; i + 1 < xs.size(); ++i) {
        int x1 = xs[i];
        int x2 = xs[i + 1];
        int p = x1 + x2;      // numerator for midpoint x = (x1 + x2)/2
        int q = 2;             // denominator

        cout << "? " << p << ' ' << q << endl;

        string r_str, s_str;
        if (!(cin >> r_str >> s_str)) return 0;

        // Convert strings to long double safely (handles very large integers).
        long double r = 0, s = 0;
        for (char c : r_str) r = r * 10 + (c - '0');
        for (char c : s_str) s = s * 10 + (c - '0');

        long double len = r / s;
        total_area += (x2 - x1) * len;
    }

    // Area is total_area. It is always a multiple of 1/2.
    long double area2 = total_area * 2.0;
    long long area2_int = llround(area2);

    if (area2_int % 2 == 0) {
        cout << "! " << (area2_int / 2) << " 1" << endl;
    } else {
        cout << "! " << area2_int << " 2" << endl;
    }
    return 0;
}
