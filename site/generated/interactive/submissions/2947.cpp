#include <bits/stdc++.h>
using namespace std;

int ask_less(int a, int b) {
    if (a == b) return 0;
    cout << "? " << a << " " << b << endl;
    int ans;
    cin >> ans;
    if (ans == -1) exit(0);
    return ans;
}

bool less_than(int a, int b) {
    return ask_less(a, b) == 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N;
    cin >> N;
    vector<int> v(N);
    iota(v.begin(), v.end(), 1);
    sort(v.begin(), v.end(), less_than);
    while (v.size() > 1) {
        int i = v.front();
        int j = v.back();
        cout << "+ " << i << " " << j << endl;
        int new_id;
        cin >> new_id;
        if (new_id == -1) return 0;
        v.erase(v.begin());
        v.pop_back();
        auto it = lower_bound(v.begin(), v.end(), new_id, less_than);
        v.insert(it, new_id);
    }
    cout << "!" << endl;
    return 0;
}
