#include <bits/stdc++.h>
using namespace std;

int n, h;

int ask(int x) {
    cout << "? " << x << '\n' << flush;
    int d;
    cin >> d;
    if (!cin) exit(0);
    return d;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    h = (n - 1) / 2;

    vector<int> init = {1, h + 1, n};
    vector<int> pts, bvals;

    for (int x : init) {
        int v = (ask(x) <= h);
        pts.push_back(x);
        bvals.push_back(v);

        bool has0 = false, has1 = false;
        for (int val : bvals) {
            if (val == 0) has0 = true;
            else has1 = true;
        }
        if (has0 && has1) break;
    }

    int bestLen = INT_MAX;
    int p0 = -1;

    for (int i = 0; i < (int)pts.size(); ++i) {
        for (int j = 0; j < (int)pts.size(); ++j) {
            if (bvals[i] == 0 && bvals[j] == 1) {
                int len = (pts[j] - pts[i]) % n;
                if (len < 0) len += n;
                if (len == 0) len = n;
                if (len < bestLen) {
                    bestLen = len;
                    p0 = pts[i];
                }
            }
        }
    }

    int lo = 0, hi = bestLen;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        int x = (int)(((long long)p0 - 1 + mid) % n) + 1;
        int v = (ask(x) <= h);
        if (v == 1) hi = mid;
        else lo = mid + 1;
    }

    int start = (int)(((long long)p0 - 1 + lo) % n) + 1;

    int pos = (int)(((long long)start - 1 + h) % n) + 1;
    int vpos = (ask(pos) <= h);
    int L = vpos ? h + 1 : h;

    int end = (int)(((long long)start - 1 + L - 1) % n) + 1;
    int mid = (int)(((long long)start - 1 + (L - 1) / 2) % n) + 1;
    int s = ask(mid);

    int e = (L - s - 1) / 2;
    int A = (int)(((long long)start - 1 + e) % n) + 1;
    long long bpos = ((long long)end - 1 - e) % n;
    if (bpos < 0) bpos += n;
    int B = (int)bpos + 1;

    cout << "! " << A << " " << B << '\n' << flush;
    return 0;
}
