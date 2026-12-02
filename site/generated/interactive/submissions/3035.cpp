#include <bits/stdc++.h>
using namespace std;

int f(int a, int b, int c) {
    int x[3] = {a,b,c};
    sort(x,x+3);
    if (x[0]+x[1] <= x[2]) return 0;
    long long A=x[0], B=x[1], C=x[2];
    return 2*A*A*B*B + 2*B*B*C*C + 2*C*C*A*A - A*A*A*A - B*B*B*B - C*C*C*C;
}

map<vector<int>, vector<vector<int>>> mp3, mp4, mp5;

vector<int> compute_sig(const vector<int>& arr) {
    int n = arr.size();
    vector<int> sig;
    for (int i=0;i<n;i++)
        for (int j=i+1;j<n;j++)
            for (int k=j+1;k<n;k++)
                sig.push_back(f(arr[i],arr[j],arr[k]));
    return sig;
}

void precompute(int n, map<vector<int>, vector<vector<int>>>& mp) {
    vector<int> arr(n);
    function<void(int)> gen = [&](int idx) {
        if (idx == n) {
            mp[compute_sig(arr)].push_back(arr);
            return;
        }
        for (int v=1; v<=4; v++) {
            arr[idx]=v;
            gen(idx+1);
        }
    };
    gen(0);
}

int query(int i, int j, int k) {
    cout << "? " << i << " " << j << " " << k << endl;
    int r;
    cin >> r;
    if (!cin) exit(0);
    return r;
}

void answer(const vector<int>& a) {
    cout << "!";
    for (int i=1;i<(int)a.size();i++) cout << " " << a[i];
    cout << endl;
}

void answer_neg() {
    cout << "! -1" << endl;
}

int get_val_general(int r, int a, int b) {
    for (int x=1; x<=4; x++) {
        if (f(a,b,x) == r) return x;
    }
    return -1;
}

bool is_unique(const vector<int>& a) {
    int n = a.size()-1;
    int k = 0;
    set<int> s;
    for (int i=1;i<=n;i++) {
        if (a[i] != 1) { k++; s.insert(a[i]); }
    }
    if (k == 0) return true;
    if (k >= 4) return true;
    if ((int)s.size() == k) return false;
    return true;
}

map<int, vector<int>> pos_map = {
    {3, {1,1,1}}, {15, {1,2,2}}, {35, {1,3,3}}, {63, {1,4,4}},
    {48, {2,2,2}}, {193, {2,2,3}}, {128, {2,3,3}}, {135, {2,3,4}},
    {240, {2,4,4}}, {243, {3,3,3}}, {320, {3,3,4}}, {471, {3,4,4}}, {768, {4,4,4}}
};

map<int, vector<int>> pos_map_non1 = {
    {48, {2,2,2}}, {63, {2,2,3}}, {128, {2,3,3}}, {135, {2,3,4}},
    {240, {2,4,4}}, {243, {3,3,3}}, {320, {3,3,4}}, {495, {3,4,4}}, {768, {4,4,4}}
};

tuple<int,int,int> find_duplicate(const vector<int>& T, int p) {
    vector<int> U = {T[0], T[1], T[2], T[3]};
    for (int i = 0; i < 4; i++) {
        for (int j = i+1; j < 4; j++) {
            int r = query(U[i], U[j], p);
            if (r == 15 || r == 35 || r == 63) {
                int val = (r==15?2: r==35?3:4);
                return {U[i], U[j], val};
            }
        }
    }
    return {-1,-1,-1};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    precompute(3, mp3);
    precompute(4, mp4);
    precompute(5, mp5);
    
    int n;
    cin >> n;
    
    if (n == 3) {
        int r = query(1,2,3);
        vector<int> sig = {r};
        auto it = mp3.find(sig);
        if (it != mp3.end() && it->second.size() == 1) {
            vector<int> a = it->second[0];
            vector<int> b(a.size()+1);
            for (int i=0;i<(int)a.size();i++) b[i+1]=a[i];
            answer(b);
        } else {
            answer_neg();
        }
        return 0;
    }
    
    if (n == 4) {
        vector<int> sig;
        sig.push_back(query(1,2,3));
        sig.push_back(query(1,2,4));
        sig.push_back(query(1,3,4));
        sig.push_back(query(2,3,4));
        auto it = mp4.find(sig);
        if (it != mp4.end() && it->second.size() == 1) {
            vector<int> a = it->second[0];
            vector<int> b(a.size()+1);
            for (int i=0;i<(int)a.size();i++) b[i+1]=a[i];
            answer(b);
        } else {
            answer_neg();
        }
        return 0;
    }
    
    // n >= 5
    vector<int> sig5;
    for (int i=1;i<=5;i++)
        for (int j=i+1;j<=5;j++)
            for (int k=j+1;k<=5;k++)
                sig5.push_back(query(i,j,k));
    
    auto it = mp5.find(sig5);
    if (it == mp5.end()) {
        answer_neg();
        return 0;
    }
    vector<vector<int>> L = it->second;
    
    vector<int> P;
    for (int i=0;i<5;i++) {
        if (L[0][i] != 1) P.push_back(i);
    }
    
    int p = -1, q = -1;
    bool hasUniversal = false;
    int u = -1, v = -1;
    
    if (L.size() == 1) {
        vector<int> A = L[0];
        for (int i=0;i<5;i++) {
            for (int j=i+1;j<5;j++) {
                int a = A[i], b = A[j];
                if ((a==2&&b==2)||(a==2&&b==3)||(a==3&&b==3)||(a==3&&b==4)||(a==4&&b==4)) {
                    hasUniversal = true;
                    u = i; v = j;
                    break;
                }
            }
            if (hasUniversal) break;
        }
        if (hasUniversal) {
            vector<int> full(1, 0);
            for (int i=0;i<5;i++) full.push_back(A[i]);
            for (int k=6; k<=n; k++) {
                int r = query(u+1, v+1, k);
                full.push_back(get_val_general(r, A[u], A[v]));
            }
            if (is_unique(full)) answer(full);
            else answer_neg();
            return 0;
        } else {
            for (int i=0;i<5;i++) {
                if (A[i] == 1) {
                    if (p == -1) p = i;
                    else if (q == -1) q = i;
                }
            }
        }
    } else {
        for (int i=0;i<5;i++) {
            if (find(P.begin(), P.end(), i) == P.end()) {
                if (p == -1) p = i;
                else if (q == -1) q = i;
            }
        }
    }
    
    int p1 = p+1, q1 = q+1;
    
    vector<int> P1;
    for (int x : P) P1.push_back(x+1);
    
    vector<int> S;
    int break_k = n+1;
    for (int k=6; k<=n; k++) {
        int r = query(p1, q1, k);
        if (r != 3) {
            S.push_back(k);
            if ((int)P.size() + (int)S.size() >= 4) {
                break_k = k;
                break;
            }
        }
    }
    
    vector<int> full(n+1, 1);
    
    if (break_k == n+1) {
        vector<int> all_non1 = P1;
        for (int x : S) all_non1.push_back(x);
        int m = all_non1.size();
        if (m == 0) {
            answer(full);
            return 0;
        } else if (m == 1) {
            answer_neg();
            return 0;
        } else if (m == 2) {
            int x = all_non1[0], y = all_non1[1];
            int r = query(x, y, p1);
            if (r == 15 || r == 35 || r == 63) {
                int val = (r==15?2: r==35?3:4);
                full[x] = full[y] = val;
                if (is_unique(full)) answer(full);
                else answer_neg();
            } else {
                answer_neg();
            }
            return 0;
        } else {
            int x = all_non1[0], y = all_non1[1], z = all_non1[2];
            int r = query(x, y, z);
            if (r == 0) {
                int q1 = query(x, y, p1);
                if (q1 == 15) { full[x]=full[y]=2; full[z]=4; }
                else {
                    int q2 = query(x, z, p1);
                    if (q2 == 15) { full[x]=full[z]=2; full[y]=4; }
                    else { full[y]=full[z]=2; full[x]=4; }
                }
                if (is_unique(full)) answer(full);
                else answer_neg();
            } else {
                vector<int> M;
                if (r == 0) {
                    M = {2,2,4};
                } else {
                    M = pos_map_non1[r];
                }
                if (M[0] != M[1] && M[1] != M[2]) {
                    answer_neg();
                } else {
                    int q1 = query(x, y, p1);
                    int eq_val = -1;
                    int eq1=-1, eq2=-1;
                    if (q1 == 15 || q1 == 35 || q1 == 63) {
                        eq_val = (q1==15?2: q1==35?3:4);
                        eq1 = x; eq2 = y;
                    } else {
                        int q2 = query(x, z, p1);
                        if (q2 == 15 || q2 == 35 || q2 == 63) {
                            eq_val = (q2==15?2: q2==35?3:4);
                            eq1 = x; eq2 = z;
                        } else {
                            int q3 = query(y, z, p1);
                            eq_val = (q3==15?2: q3==35?3:4);
                            eq1 = y; eq2 = z;
                        }
                    }
                    int other = -1;
                    for (int val : M) {
                        if (val != eq_val) { other = val; break; }
                    }
                    if (other == -1) other = eq_val;
                    int third = -1;
                    if (eq1 != x && eq2 != x) third = x;
                    else if (eq1 != y && eq2 != y) third = y;
                    else third = z;
                    full[eq1] = eq_val;
                    full[eq2] = eq_val;
                    full[third] = other;
                    if (is_unique(full)) answer(full);
                    else answer_neg();
                }
            }
            return 0;
        }
    } else {
        vector<int> all_non1 = P1;
        for (int x : S) all_non1.push_back(x);
        auto [u_dup, v_dup, dup_val] = find_duplicate(all_non1, p1);
        for (int pos : all_non1) {
            int r = query(u_dup, v_dup, pos);
            full[pos] = get_val_general(r, dup_val, dup_val);
        }
        for (int k=break_k+1; k<=n; k++) {
            int r = query(u_dup, v_dup, k);
            full[k] = get_val_general(r, dup_val, dup_val);
        }
        if (is_unique(full)) answer(full);
        else answer_neg();
        return 0;
    }
}
