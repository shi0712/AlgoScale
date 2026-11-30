#include <bits/stdc++.h>
using namespace std;

bool lessThan(int i, int j) {
    cout << "? " << i << " " << j << endl;
    int resp;
    cin >> resp;
    if (resp == -1) exit(0);
    return resp == 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int N;
    if (!(cin >> N)) return 0;
    
    vector<int> active;
    active.reserve(2 * N);
    
    // Insert initial numbers 1..N in sorted order using binary insertion
    for (int i = 1; i <= N; ++i) {
        int lo = 0, hi = (int)active.size();
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (lessThan(i, active[mid])) {
                hi = mid;
            } else {
                lo = mid + 1;
            }
        }
        active.insert(active.begin() + lo, i);
    }
    
    while (active.size() > 1) {
        int i = active.front();   // current minimum
        int j = active.back();    // current maximum
        
        cout << "+ " << i << " " << j << endl;
        int new_label;
        cin >> new_label;
        if (new_label == -1) return 0;
        
        // Remove the two numbers that were added
        active.erase(active.begin());
        active.pop_back();
        
        // Insert the new number in sorted order
        int lo = 0, hi = (int)active.size();
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (lessThan(new_label, active[mid])) {
                hi = mid;
            } else {
                lo = mid + 1;
            }
        }
        active.insert(active.begin() + lo, new_label);
    }
    
    cout << "!" << endl;
    return 0;
}
