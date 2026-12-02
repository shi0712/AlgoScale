#include <bits/stdc++.h>
using namespace std;

int n;
vector<vector<int>> treeAdj;

int ask(const vector<int>& s) {
    cout << "? " << s.size() << '\n';
    for (size_t i = 0; i < s.size(); ++i) {
        if (i) cout << ' ';
        cout << s[i];
    }
    cout << '\n';
    cout.flush();
    int x;
    cin >> x;
    if (!cin) exit(0);
    return x;
}

void answerY(const vector<int>& side) {
    cout << "Y " << side.size() << '\n';
    for (size_t i = 0; i < side.size(); ++i) {
        if (i) cout << ' ';
        cout << side[i];
    }
    cout << '\n';
    cout.flush();
}

void answerN(const vector<int>& cyc) {
    cout << "N " << cyc.size() << '\n';
    for (size_t i = 0; i < cyc.size(); ++i) {
        if (i) cout << ' ';
        cout << cyc[i];
    }
    cout << '\n';
    cout.flush();
}

pair<int,int> find_cross_edge(const vector<int>& A, const vector<int>& B) {
    if (A.size() == 1 && B.size() == 1) {
        return {A[0], B[0]};
    }
    if (A.size() > 1) {
        int mid = (int)A.size() / 2;
        vector<int> A1(A.begin(), A.begin() + mid);
        vector<int> A2(A.begin() + mid, A.end());
        vector<int> q;
        q.reserve(A1.size() + B.size());
        q.insert(q.end(), A1.begin(), A1.end());
        q.insert(q.end(), B.begin(), B.end());
        int val = ask(q);
        if (val > 0) return find_cross_edge(A1, B);
        return find_cross_edge(A2, B);
    } else {
        int mid = (int)B.size() / 2;
        vector<int> B1(B.begin(), B.begin() + mid);
        vector<int> B2(B.begin() + mid, B.end());
        vector<int> q;
        q.reserve(A.size() + B1.size());
        q.insert(q.end(), A.begin(), A.end());
        q.insert(q.end(), B1.begin(), B1.end());
        int val = ask(q);
        if (val > 0) return find_cross_edge(A, B1);
        return find_cross_edge(A, B2);
    }
}

pair<int,int> find_edge_inside(const vector<int>& S) {
    if (S.size() == 2) {
        return {S[0], S[1]};
    }
    int mid = (int)S.size() / 2;
    vector<int> A(S.begin(), S.begin() + mid);
    vector<int> B(S.begin() + mid, S.end());

    int eA = ask(A);
    if (eA > 0) return find_edge_inside(A);

    int eB = ask(B);
    if (eB > 0) return find_edge_inside(B);

    return find_cross_edge(A, B);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (n == 1) {
        answerY({1});
        return 0;
    }

    vector<int> T;
    vector<int> O;
    T.push_back(1);
    for (int i = 2; i <= n; ++i) O.push_back(i);

    int eT = 0;
    treeAdj.assign(n + 1, {});

    while (!O.empty()) {
        vector<int> X = O;
        bool haveTV = false;
        int eTV = -1;
        while (X.size() > 1) {
            int mid = (int)X.size() / 2;
            vector<int> X1(X.begin(), X.begin() + mid);
            vector<int> X2(X.begin() + mid, X.end());

            vector<int> q;
            q.reserve(T.size() + X1.size());
            q.insert(q.end(), T.begin(), T.end());
            q.insert(q.end(), X1.begin(), X1.end());
            int eTX1 = ask(q);

            int cut;
            if (X1.size() == 1) {
                cut = eTX1 - eT;
            } else if (eTX1 == eT) {
                cut = 0;
            } else {
                int eX1 = ask(X1);
                cut = eTX1 - eT - eX1;
            }

            if (cut > 0) {
                X = X1;
                if (X1.size() == 1) {
                    haveTV = true;
                    eTV = eTX1;
                }
            } else {
                X = X2;
            }
        }

        int v = X[0];

        if (!haveTV) {
            vector<int> qTV;
            qTV.reserve(T.size() + 1);
            qTV.insert(qTV.end(), T.begin(), T.end());
            qTV.push_back(v);
            eTV = ask(qTV);
        }
        eT = eTV;

        vector<int> Y = T;
        while (Y.size() > 1) {
            int mid = (int)Y.size() / 2;
            vector<int> Y1(Y.begin(), Y.begin() + mid);
            vector<int> Y2(Y.begin() + mid, Y.end());

            vector<int> qY;
            qY.reserve(Y1.size() + 1);
            qY.insert(qY.end(), Y1.begin(), Y1.end());
            qY.push_back(v);
            int eY1v = ask(qY);

            int f1;
            if (Y1.size() == 1) {
                f1 = eY1v;
            } else if (eY1v == 0) {
                f1 = 0;
            } else {
                int eY1 = ask(Y1);
                f1 = eY1v - eY1;
            }

            if (f1 > 0) Y = Y1;
            else Y = Y2;
        }

        int u = Y[0];
        treeAdj[u].push_back(v);
        treeAdj[v].push_back(u);

        O.erase(find(O.begin(), O.end(), v));
        T.push_back(v);
    }

    vector<int> color(n + 1, -1);
    vector<int> st;
    st.push_back(1);
    color[1] = 0;
    while (!st.empty()) {
        int u = st.back();
        st.pop_back();
        for (int w : treeAdj[u]) {
            if (color[w] == -1) {
                color[w] = color[u] ^ 1;
                st.push_back(w);
            }
        }
    }

    vector<int> A, B;
    for (int i = 1; i <= n; ++i) {
        if (color[i] == 0) A.push_back(i);
        else B.push_back(i);
    }

    int eA = ask(A);
    int eB = -1;
    if (eA == 0 && !B.empty()) {
        eB = ask(B);
    }

    if (eA == 0 && eB == 0) {
        answerY(A);
        return 0;
    }

    vector<int> S;
    if (eA > 0) S = A;
    else S = B;

    auto [x, y] = find_edge_inside(S);

    vector<int> par(n + 1, -1);
    queue<int> qu;
    qu.push(x);
    par[x] = x;
    while (!qu.empty()) {
        int u = qu.front();
        qu.pop();
        if (u == y) break;
        for (int w : treeAdj[u]) {
            if (par[w] == -1) {
                par[w] = u;
                qu.push(w);
            }
        }
    }

    vector<int> path;
    for (int cur = y;; cur = par[cur]) {
        path.push_back(cur);
        if (cur == x) break;
    }
    reverse(path.begin(), path.end());

    answerN(path);
    return 0;
}
