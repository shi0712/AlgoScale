#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    string s(n, 'F');
    cout << s << endl;
    int score;
    cin >> score;
    if (score == n || score == -1) return 0;

    int total_T = n - score;
    int found_T = 0;
    vector<char> ans(n, 'F');

    for (int i = 0; i <= n - 2; ++i) {
        s[i] = 'T';
        cout << s << endl;
        int new_score;
        cin >> new_score;
        if (new_score == n || new_score == -1) return 0;
        if (new_score > score) {
            ans[i] = 'T';
            ++found_T;
        } else {
            ans[i] = 'F';
        }
        score = new_score;
    }

    if (found_T < total_T) {
        ans[n - 1] = 'T';
    } else {
        ans[n - 1] = 'F';
    }

    string final_ans(ans.begin(), ans.end());
    cout << final_ans << endl;
    int final_score;
    cin >> final_score;

    return 0;
}
