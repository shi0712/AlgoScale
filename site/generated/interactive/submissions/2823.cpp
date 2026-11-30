#include <bits/stdc++.h>
using namespace std;

long long n;

long long ask(long long l, long long r) {
    cout << "xor " << l << " " << r << endl;
    long long res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res;
}

vector<long long> solve(long long l, long long r, long long V) {
    if (r - l + 1 <= 60) {
        vector<long long> ans;
        for (long long x = l; x <= r; ++x) {
            long long res = ask(x, x);
            if (res != 0) ans.push_back(res);
        }
        return ans;
    }
    long long mid = (l + r) / 2;
    long long X = ask(l, mid);
    long long Y = V ^ X;
    if (X == 0 && Y == 0) {
        auto left_ans = solve(l, mid, 0);
        if (!left_ans.empty()) return left_ans;
        return solve(mid + 1, r, 0);
    } else if (X == 0) {
        return solve(mid + 1, r, Y);
    } else if (Y == 0) {
        return solve(l, mid, X);
    } else {
        auto left_ans = solve(l, mid, X);
        auto right_ans = solve(mid + 1, r, Y);
        left_ans.insert(left_ans.end(), right_ans.begin(), right_ans.end());
        return left_ans;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    cin >> n;
    long long T = ask(1, n);
    vector<long long> ans = solve(1, n, T);
    sort(ans.begin(), ans.end());
    cout << "ans " << ans[0] << " " << ans[1] << " " << ans[2] << endl;
    return 0;
}
