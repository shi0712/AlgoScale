#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    cin >> n;
    if (n == 2) {
        cout << "! 1 2" << endl;
        return 0;
    }
    
    vector<pair<int, int>> responses;
    for (int i = 0; i < n; ++i) {
        cout << "? 1" << endl;
        cout.flush();
        int v, u;
        cin >> v >> u;
        if (v == 0 && u == 0) break;
        responses.emplace_back(v, u);
    }
    
    deque<int> dq;
    for (auto it = responses.rbegin(); it != responses.rend(); ++it) {
        int v = it->first;
        int u = it->second;
        if (u == 0) {
            dq.push_back(v);
        } else {
            if (!dq.empty() && dq.front() == u) {
                dq.push_back(v);
            } else if (!dq.empty() && dq.back() == u) {
                dq.push_front(v);
            } else {
                // According to the theorem, u should always be at one of the ends.
                // If not, we fall back to pushing back (should not happen in valid tests).
                dq.push_back(v);
            }
        }
    }
    
    cout << "! ";
    for (size_t i = 0; i < dq.size(); ++i) {
        if (i) cout << ' ';
        cout << dq[i];
    }
    cout << endl;
    cout.flush();
    return 0;
}
