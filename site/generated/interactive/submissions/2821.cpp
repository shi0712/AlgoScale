#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int N;
    if (!(cin >> N)) return 0;
    
    vector<int> perm(N, -1);       // door controlled by each switch
    vector<int> correct(N, -1);    // correct position of each switch (0 or 1)
    vector<bool> known(N, false);  // whether we have determined this switch
    string base(N, '0');           // base query: known switches set correctly, unknown set to 0
    
    vector<int> U(N);              // list of unknown switch indices
    iota(U.begin(), U.end(), 0);
    vector<int> pos(N);            // position of each switch in U (or -1 if known)
    iota(pos.begin(), pos.end(), 0);
    
    auto query = [&](const string& s) -> int {
        cout << "? " << s << endl;
        cout.flush();
        int res;
        if (!(cin >> res)) exit(0);
        return res;
    };
    
    int L = 0; // next door index to assign
    while (!U.empty()) {
        int r = query(base); // all unknown to 0, known to their correct bits
        
        if (r == -1) {
            // All remaining switches are bit 0.
            for (int d = L; d < N; ++d) {
                vector<int> cand = U;
                while (cand.size() > 1) {
                    int mid = cand.size() / 2;
                    vector<int> A(cand.begin(), cand.begin() + mid);
                    vector<int> B(cand.begin() + mid, cand.end());
                    string q = base;
                    for (int i : B) q[i] = '1';
                    int res = query(q);
                    if (res == d) cand = B;
                    else cand = A;
                }
                int sw = cand[0];
                perm[sw] = d;
                correct[sw] = 0;
                known[sw] = true;
                base[sw] = '0';
                // remove sw from U
                int idx = pos[sw];
                int last = U.back();
                U[idx] = last;
                pos[last] = idx;
                U.pop_back();
                pos[sw] = -1;
            }
            break;
        } else {
            // r is the smallest door among bit-1 switches in U.
            // Doors L .. r-1 are bit 0, door r is bit 1.
            for (int d = L; d < r; ++d) {
                vector<int> cand = U;
                while (cand.size() > 1) {
                    int mid = cand.size() / 2;
                    vector<int> A(cand.begin(), cand.begin() + mid);
                    vector<int> B(cand.begin() + mid, cand.end());
                    string q = base;
                    for (int i : B) q[i] = '1';
                    int res = query(q);
                    if (res == d) cand = B;
                    else cand = A;
                }
                int sw = cand[0];
                perm[sw] = d;
                correct[sw] = 0;
                known[sw] = true;
                base[sw] = '0';
                int idx = pos[sw];
                int last = U.back();
                U[idx] = last;
                pos[last] = idx;
                U.pop_back();
                pos[sw] = -1;
            }
            // Process the bit-1 door r
            int d = r;
            vector<int> cand = U;
            while (cand.size() > 1) {
                int mid = cand.size() / 2;
                vector<int> A(cand.begin(), cand.begin() + mid);
                vector<int> B(cand.begin() + mid, cand.end());
                string q = base;
                for (int i : B) q[i] = '1';
                int res = query(q);
                if (res == d) cand = A;
                else cand = B;
            }
            int sw = cand[0];
            perm[sw] = d;
            correct[sw] = 1;
            known[sw] = true;
            base[sw] = '1';
            int idx = pos[sw];
            int last = U.back();
            U[idx] = last;
            pos[last] = idx;
            U.pop_back();
            pos[sw] = -1;
            L = r + 1;
        }
    }
    
    string s_out;
    for (int i = 0; i < N; ++i) s_out += char('0' + correct[i]);
    cout << "! " << s_out;
    for (int i = 0; i < N; ++i) cout << " " << perm[i];
    cout << endl;
    cout.flush();
    return 0;
}
