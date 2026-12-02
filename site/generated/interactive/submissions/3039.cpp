#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int m;
    if (!(cin >> m)) return 0;
    
    vector<int> chain = {0};
    vector<int> rep = {0};
    vector<vector<int>> groups;
    vector<int> rep_to_group(m + 1, -1);
    vector<int> ans(m + 1, -2);
    
    int qid = 1;
    
    for (int e = 1; e <= m; ++e) {
        int current_qid = qid;
        cout << "? " << chain.back() << " " << e << endl;
        int res;
        if (!(cin >> res)) return 0;
        qid++;
        
        if (res == 1) {
            chain.push_back(current_qid);
            rep.push_back(e);
            groups.push_back({e});
            rep_to_group[e] = (int)groups.size() - 1;
        } else {
            int low = 0, high = (int)chain.size() - 1;
            while (low < high) {
                int mid = (low + high) / 2;
                cout << "? " << chain[mid] << " " << e << endl;
                int r;
                if (!(cin >> r)) return 0;
                qid++;
                if (r == 0) {
                    high = mid;
                } else {
                    low = mid + 1;
                }
            }
            int j = low;
            if (j == 0) {
                ans[e] = -1;
            } else {
                int r = rep[j];
                int g = rep_to_group[r];
                groups[g].push_back(e);
            }
        }
    }
    
    for (int g = 0; g < (int)groups.size(); ++g) {
        int sz = groups[g].size();
        int val = (sz <= 14) ? sz : 0;
        for (int edge : groups[g]) {
            ans[edge] = val;
        }
    }
    
    cout << "!";
    for (int e = 1; e <= m; ++e) {
        cout << " " << ans[e];
    }
    cout << endl;
    
    int conf;
    if (!(cin >> conf)) return 0;
    return 0;
}
