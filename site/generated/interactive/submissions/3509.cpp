#include <bits/stdc++.h>
using namespace std;

struct Group {
    int rep;
    vector<int> members;
};

int belt_len = 0;
int global_K = -1;

int do_push(int id) {
    cout << "+ " << id << "\n" << flush;
    int res;
    if (!(cin >> res) || res == -1) {
        exit(0);
    }
    belt_len++;
    return res;
}

int do_pop() {
    cout << "-\n" << flush;
    int res;
    if (!(cin >> res) || res == -1) {
        exit(0);
    }
    if (belt_len > 0) {
        belt_len--;
    }
    return res;
}

void clear_belt() {
    while (belt_len > 0) {
        do_pop();
    }
}

vector<Group> merge_groups(vector<Group> A, vector<Group> B, bool known_in_A) {
    if (B.empty()) return A;
    if (A.empty()) return B;

    if (known_in_A && B.size() == 1) {
        if (A.size() == 1) {
            for (int x : B[0].members) A[0].members.push_back(x);
            return A;
        }
        clear_belt();
        do_push(B[0].rep);
        int cur = 1;
        int matched = (int)A.size() - 1;
        for (int i = 0; i + 1 < (int)A.size(); i++) {
            int c = do_push(A[i].rep);
            if (c == cur) {
                matched = i;
                break;
            }
            cur = c;
        }
        for (int x : B[0].members) A[matched].members.push_back(x);
        return A;
    }

    if (!known_in_A && A.size() > B.size()) {
        swap(A, B);
    }

    if (A.size() == 1) {
        clear_belt();
        do_push(A[0].rep);
        int cur = 1;
        int matched = -1;
        for (int i = 0; i < (int)B.size(); i++) {
            int c = do_push(B[i].rep);
            if (c == cur) {
                matched = i;
                break;
            }
            cur = c;
        }
        vector<Group> res = move(A);
        for (int i = 0; i < (int)B.size(); i++) {
            if (i == matched) {
                for (int x : B[i].members) res[0].members.push_back(x);
            } else {
                res.push_back(move(B[i]));
            }
        }
        return res;
    }

    int mid = (int)A.size() / 2;
    vector<Group> A1(make_move_iterator(A.begin()), make_move_iterator(A.begin() + mid));
    vector<Group> A2(make_move_iterator(A.begin() + mid), make_move_iterator(A.end()));

    clear_belt();
    for (const auto& g : A1) {
        do_push(g.rep);
    }
    int cur = (int)A1.size();

    vector<Group> B1, B2;
    for (int i = 0; i < (int)B.size(); i++) {
        if (B1.size() == A1.size()) {
            for (int j = i; j < (int)B.size(); j++) B2.push_back(move(B[j]));
            break;
        }
        if (known_in_A && B2.size() == A2.size()) {
            for (int j = i; j < (int)B.size(); j++) B1.push_back(move(B[j]));
            break;
        }
        int c = do_push(B[i].rep);
        if (c == cur) {
            B1.push_back(move(B[i]));
        } else {
            B2.push_back(move(B[i]));
            cur = c;
        }
    }

    vector<Group> M1 = merge_groups(move(A1), move(B1), true);
    vector<Group> M2 = merge_groups(move(A2), move(B2), known_in_A);
    M1.insert(M1.end(), make_move_iterator(M2.begin()), make_move_iterator(M2.end()));
    return M1;
}

vector<Group> solve(const vector<int>& S) {
    int m = (int)S.size();
    if (m == 0) return {};
    if (m == 1) return {{S[0], {S[0]}}};
    if (m == 2) {
        clear_belt();
        do_push(S[0]);
        int c = do_push(S[1]);
        if (c == 1) {
            return {{S[0], {S[0], S[1]}}};
        } else {
            return {{S[0], {S[0]}}, {S[1], {S[1]}}};
        }
    }

    if (global_K != -1 && m > 3 * global_K) {
        int mid = m / 2;
        vector<int> S1(S.begin(), S.begin() + mid);
        vector<int> S2(S.begin() + mid, S.end());
        return merge_groups(solve(S1), solve(S2), false);
    }

    clear_belt();
    vector<Group> R;
    vector<int> U_rem;
    int cur = 0;
    for (int x : S) {
        int c = do_push(x);
        if (c > cur) {
            R.push_back({x, {x}});
            cur = c;
        } else {
            if (R.size() == 1) {
                R[0].members.push_back(x);
            } else {
                U_rem.push_back(x);
            }
        }
    }

    int k = (int)R.size();
    if (global_K == -1) {
        global_K = k;
    }

    if (k == 1 || k == m || U_rem.empty()) {
        return R;
    }

    if (k == 2) {
        clear_belt();
        do_push(R[0].rep);
        int cur_idx = 0;
        int len = 1;
        for (int x : U_rem) {
            int c = do_push(x);
            len++;
            if (c == 1) {
                R[cur_idx].members.push_back(x);
            } else {
                R[1 - cur_idx].members.push_back(x);
                while (len > 1) {
                    do_pop();
                    len--;
                }
                cur_idx = 1 - cur_idx;
            }
        }
        return R;
    }

    if (k * 2 >= (int)U_rem.size()) {
        vector<Group> RU = solve(U_rem);
        return merge_groups(move(R), move(RU), true);
    } else {
        int mid = (int)U_rem.size() / 2;
        vector<int> U1(U_rem.begin(), U_rem.begin() + mid);
        vector<int> U2(U_rem.begin() + mid, U_rem.end());
        vector<Group> RU = merge_groups(solve(U1), solve(U2), false);
        return merge_groups(move(R), move(RU), true);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N) || N <= 0) {
        return 0;
    }

    vector<int> all(N);
    iota(all.begin(), all.end(), 1);
    vector<Group> ans = solve(all);

    cout << "! " << ans.size() << "\n";
    for (const auto& g : ans) {
        cout << g.members.size();
        for (int x : g.members) {
            cout << " " << x;
        }
        cout << "\n";
    }
    cout << flush;

    return 0;
}
