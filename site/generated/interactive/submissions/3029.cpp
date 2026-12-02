#include <bits/stdc++.h>
using namespace std;

int ask(const vector<int>& seq) {
    cout << "? " << seq.size();
    for (int x : seq) cout << ' ' << x;
    cout << '\n' << flush;
    int res;
    cin >> res;
    return res;
}

void answer(int x) {
    cout << "! " << x << '\n' << flush;
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    cin >> n;

    auto half_est = [&]() { return n / 2; };

    auto sqrt_est = [&]() {
        int best_total = INT_MAX;
        for (int q = 1; q <= n - 1; ++q) {
            int r = (q + 2) / 2;
            int rem = n - 1 - q;
            int total;
            if (rem <= 0) total = q;
            else if (r <= 1) total = INT_MAX;
            else total = q + (rem + r - 2) / (r - 1);
            best_total = min(best_total, total);
        }
        return best_total;
    };

    if (half_est() <= sqrt_est()) {
        int totalB = 0;
        for (int i = 1; i <= n - 1; i += 2) {
            if (i + 1 <= n - 1) {
                int res = ask({i, 0, i + 1});
                totalB += res;
            } else {
                int res = ask({0, i});
                totalB += res;
            }
        }
        answer(n - totalB);
    } else {
        int best_q = 1, best_total = INT_MAX;
        for (int q = 1; q <= n - 1; ++q) {
            int r = (q + 2) / 2;
            int rem = n - 1 - q;
            int total;
            if (rem <= 0) total = q;
            else if (r <= 1) total = INT_MAX;
            else total = q + (rem + r - 2) / (r - 1);
            if (total < best_total) {
                best_total = total;
                best_q = q;
            }
        }
        int q = best_q;
        int a = 1, b = 0;
        vector<int> knownA = {0}, knownB;
        for (int i = 1; i <= q; ++i) {
            int res = ask({0, i});
            if (res == 1) {
                ++b;
                knownB.push_back(i);
            } else {
                ++a;
                knownA.push_back(i);
            }
        }
        int r = max(a, b);
        int totalA = a;
        vector<int> remaining;
        for (int i = q + 1; i <= n - 1; ++i) remaining.push_back(i);

        if (r <= 1) {
            for (int v : remaining) {
                int res = ask({0, v});
                if (res == 0) ++totalA;
            }
        } else if (b >= a) {
            const vector<int>& refs = knownB;
            for (size_t start = 0; start < remaining.size(); start += r - 1) {
                size_t end = min(start + (size_t)(r - 1), remaining.size());
                vector<int> chunk(remaining.begin() + start, remaining.begin() + end);
                int m = (int)chunk.size();
                vector<int> seq;
                for (int j = 0; j < m; ++j) {
                    seq.push_back(refs[j]);
                    seq.push_back(chunk[j]);
                }
                seq.push_back(refs[m]);
                int res = ask(seq);
                totalA += res / 2;
            }
        } else {
            const vector<int>& refs = knownA;
            for (size_t start = 0; start < remaining.size(); start += r - 1) {
                size_t end = min(start + (size_t)(r - 1), remaining.size());
                vector<int> chunk(remaining.begin() + start, remaining.begin() + end);
                int m = (int)chunk.size();
                vector<int> seq;
                for (int j = 0; j < m; ++j) {
                    seq.push_back(refs[j]);
                    seq.push_back(chunk[j]);
                }
                seq.push_back(refs[m]);
                int res = ask(seq);
                int numB = res / 2;
                totalA += m - numB;
            }
        }
        answer(totalA);
    }
    return 0;
}
