#include <bits/stdc++.h>
using namespace std;

int n, k;
bool mark[1005];

char query(int c) {
    cout << "? " << c << endl;
    char ch;
    cin >> ch;
    if (ch == -1) exit(0);
    return ch;
}

void reset() {
    cout << "R" << endl;
}

void intersect_R(const vector<int>& C, const vector<int>& R) {
    if (C.empty() || R.empty()) return;
    if ((int)C.size() + (int)R.size() <= k) {
        reset();
        for (int c : C) query(c);
        for (int r : R) {
            char ans = query(r);
            if (ans == 'Y') mark[r] = true;
        }
        return;
    }
    vector<int> R1;
    reset();
    for (int c : C) query(c);
    for (int r : R) {
        char ans = query(r);
        if (ans == 'Y') {
            mark[r] = true;
            R1.push_back(r);
        }
    }
    vector<int> C1;
    reset();
    for (int r : R) query(r);
    for (int c : C) {
        char ans = query(c);
        if (ans == 'Y') C1.push_back(c);
    }
    vector<int> R_rem;
    for (int r : R) {
        bool found = false;
        for (int r1 : R1) {
            if (r1 == r) { found = true; break; }
        }
        if (!found) R_rem.push_back(r);
    }
    intersect_R(C1, R_rem);
}

int main() {
    cin >> n >> k;
    vector<int> S;
    int B = n / k;
    for (int i = 0; i < B; i++) {
        int L = i * k + 1;
        int R_idx = L + k - 1;
        reset();
        vector<int> R;
        for (int c = L; c <= R_idx; c++) {
            char ans = query(c);
            if (ans == 'N') R.push_back(c);
        }
        for (int r : R) mark[r] = false;
        int d = R.size();
        if (d < k) {
            int chunk_size = k - d;
            for (int j = 0; j < (int)S.size(); j += chunk_size) {
                vector<int> C;
                for (int t = j; t < min((int)S.size(), j + chunk_size); t++) C.push_back(S[t]);
                reset();
                for (int c : C) query(c);
                for (int r : R) {
                    char ans = query(r);
                    if (ans == 'Y') mark[r] = true;
                }
            }
        } else {
            int chunk_size = k;
            for (int j = 0; j < (int)S.size(); j += chunk_size) {
                vector<int> C;
                for (int t = j; t < min((int)S.size(), j + chunk_size); t++) C.push_back(S[t]);
                intersect_R(C, R);
            }
        }
        for (int r : R) {
            if (!mark[r]) S.push_back(r);
        }
    }
    cout << "! " << S.size() << endl;
    return 0;
}
