#include <bits/stdc++.h>
using namespace std;

long long query(int i, int j, int k) {
    cout << "? " << i << " " << j << " " << k << endl;
    cout.flush();
    long long res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res;
}

vector<long long> solve5(const map<tuple<int,int,int>, long long>& S) {
    vector<int> base = {0,1,2,3,4}; // indices 0..4 correspond to problems 1..5
    do {
        int rank[5];
        for (int k=0; k<5; ++k) rank[base[k]] = k;
        
        auto get_sum = [&](int i, int j, int k) -> long long {
            int a = i+1, b = j+1, c = k+1;
            if (a > b) swap(a,b);
            if (a > c) swap(a,c);
            if (b > c) swap(b,c);
            auto it = S.find({a,b,c});
            if (it == S.end()) return -1;
            return it->second;
        };
        
        long long A = get_sum(base[0], base[1], base[2]);
        long long B = get_sum(base[0], base[1], base[3]);
        long long C = get_sum(base[0], base[1], base[4]);
        long long D = get_sum(base[1], base[2], base[3]);
        long long E = get_sum(base[1], base[2], base[4]);
        long long F = get_sum(base[2], base[3], base[4]);
        
        if ((A + C - F) % 2 != 0) continue;
        long long x0 = (A + C - F) / 2;
        long long x2 = A - x0;
        long long x4 = C - x0;
        long long x3 = B - x0;
        if (D - B != E - C) continue;
        long long x1 = D - x3;
        
        long long x[5] = {x0, x1, x2, x3, x4};
        bool ok = true;
        for (int k=0; k<4; ++k) if (x[k] > x[k+1]) { ok = false; break; }
        for (int k=0; k<5; ++k) if (x[k] < 0 || x[k] > 1000000000) { ok = false; break; }
        if (!ok) continue;
        
        for (const auto& entry : S) {
            int i = get<0>(entry.first) - 1;
            int j = get<1>(entry.first) - 1;
            int k = get<2>(entry.first) - 1;
            int a = min({rank[i], rank[j], rank[k]});
            int b = max({rank[i], rank[j], rank[k]});
            long long expected = x[a] + x[b];
            if (expected != entry.second) { ok = false; break; }
        }
        if (ok) {
            vector<long long> val(6);
            for (int i=0; i<5; ++i) val[i+1] = x[rank[i]];
            return val;
        }
    } while (next_permutation(base.begin(), base.end()));
    
    cerr << "Error: cannot solve first 5 elements" << endl;
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    cin >> n;
    vector<long long> ans(n+1);
    
    if (n == 5) {
        map<tuple<int,int,int>, long long> S;
        for (int i=1; i<=3; ++i)
            for (int j=i+1; j<=4; ++j)
                for (int k=j+1; k<=5; ++k)
                    S[{i,j,k}] = query(i, j, k);
        vector<long long> val = solve5(S);
        for (int i=1; i<=5; ++i) ans[i] = val[i];
    } else {
        map<tuple<int,int,int>, long long> S;
        for (int i=1; i<=3; ++i)
            for (int j=i+1; j<=4; ++j)
                for (int k=j+1; k<=5; ++k)
                    S[{i,j,k}] = query(i, j, k);
        vector<long long> val = solve5(S);
        for (int i=1; i<=5; ++i) ans[i] = val[i];
        
        vector<pair<long long,int>> vp;
        for (int i=1; i<=5; ++i) vp.push_back({val[i], i});
        sort(vp.begin(), vp.end());
        
        long long A = vp[0].first, B = vp[2].first, C = vp[4].first;
        int iA = vp[0].second, iB = vp[2].second, iC = vp[4].second;
        
        for (int i=6; i<=n; ++i) {
            long long S1 = query(iA, iB, i);
            if (S1 != A + B) {
                if (S1 < A + B) ans[i] = S1 - B;
                else ans[i] = S1 - A;
            } else {
                long long S2 = query(iB, iC, i);
                if (S2 != B + C) ans[i] = S2 - C;
                else ans[i] = B;
            }
        }
    }
    
    cout << "!";
    for (int i=1; i<=n; ++i) cout << " " << ans[i];
    cout << endl;
    cout.flush();
    return 0;
}
