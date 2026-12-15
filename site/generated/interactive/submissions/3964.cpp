#include <bits/stdc++.h>
using namespace std;

int n;

int ask(const vector<int>& s) {
    cout << "? " << s.size() << '\n';
    for (size_t i = 0; i < s.size(); ++i) {
        if (i) cout << ' ';
        cout << s[i] + 1;
    }
    cout << '\n';
    cout.flush();
    int ans;
    if (!(cin >> ans)) {
        exit(0);
    }
    return ans;
}

int probeDepth = 0;
int nextTryFront = 0, nextTryBack = 0;
int failCntFront = 0, failCntBack = 0;
const long long PROBE_K = 8;

int askWithF(const vector<int>& F, int v, int eF) {
    vector<int> S;
    S.reserve(F.size() + 1);
    S.insert(S.end(), F.begin(), F.end());
    S.push_back(v);
    return ask(S) - eF;
}

void expandSet(const vector<int>& T, long long c, const vector<int>& F, int eF, vector<int>& nextF, bool allowProbe);

void expandBalanced(const vector<int>& T, long long c, const vector<int>& F,
                    int eF, vector<int>& nextF) {
    if (c <= 0) return;
    if (c == (long long)F.size() * (long long)T.size()) {
        for (int v : T) nextF.push_back(v);
        return;
    }
    if (T.size() == 1) {
        nextF.push_back(T[0]);
        return;
    }
    int mid = (int)T.size() / 2;
    vector<int> A(T.begin(), T.begin() + mid);
    vector<int> B(T.begin() + mid, T.end());
    long long cA;
    if (A.size() == 1) {
        vector<int> FA = F;
        FA.push_back(A[0]);
        cA = (long long)ask(FA) - eF;
    } else {
        int eA = ask(A);
        vector<int> FA;
        FA.reserve(F.size() + A.size());
        FA.insert(FA.end(), F.begin(), F.end());
        FA.insert(FA.end(), A.begin(), A.end());
        int eFA = ask(FA);
        cA = (long long)eFA - eF - eA;
    }
    long long cB = c - cA;
    if (cA > 0) expandSet(A, cA, F, eF, nextF, false);
    if (cB > 0) expandSet(B, cB, F, eF, nextF, false);
}

void expandSet(const vector<int>& T, long long c, const vector<int>& F,
               int eF, vector<int>& nextF, bool allowProbe) {
    if (c <= 0) return;
    if (c == (long long)F.size() * (long long)T.size()) {
        for (int v : T) nextF.push_back(v);
        return;
    }
    if (T.size() == 1) {
        nextF.push_back(T[0]);
        return;
    }
    if (allowProbe && c <= PROBE_K) {
        int l = 0, r = (int)T.size() - 1;
        bool frontStop = false, backStop = false;
        bool frontAnySucc = false, backAnySucc = false;
        while (l < r && c > 0) {
            bool frontOk = !frontStop && probeDepth >= nextTryFront;
            bool backOk = !backStop && probeDepth >= nextTryBack;
            if (!frontOk && !backOk) break;
            if (frontOk) {
                int v = T[l];
                int deg = askWithF(F, v, eF);
                if (deg > 0) {
                    nextF.push_back(v);
                    c -= deg;
                    ++l;
                    frontAnySucc = true;
                    failCntFront = 0;
                    nextTryFront = probeDepth;
                    continue;
                } else {
                    frontStop = true;
                    ++l;
                    if (!frontAnySucc) {
                        ++failCntFront;
                        int shift = min(failCntFront - 1, 20);
                        nextTryFront = probeDepth + (1 << shift);
                    }
                    continue;
                }
            }
            if (backOk) {
                int v = T[r];
                int deg = askWithF(F, v, eF);
                if (deg > 0) {
                    nextF.push_back(v);
                    c -= deg;
                    --r;
                    backAnySucc = true;
                    failCntBack = 0;
                    nextTryBack = probeDepth;
                    continue;
                } else {
                    backStop = true;
                    --r;
                    if (!backAnySucc) {
                        ++failCntBack;
                        int shift = min(failCntBack - 1, 20);
                        nextTryBack = probeDepth + (1 << shift);
                    }
                    continue;
                }
            }
        }
        if (c <= 0) return;
        if (l == r) {
            nextF.push_back(T[l]);
            return;
        }
        if (l > r) return;
        vector<int> W(T.begin() + l, T.begin() + r + 1);
        expandBalanced(W, c, F, eF, nextF);
        return;
    }
    expandBalanced(T, c, F, eF, nextF);
}

pair<int,int> findCrossEdge(const vector<int>& A, const vector<int>& B, int c) {
    if (A.size() == 1 && B.size() == 1) {
        return {A[0], B[0]};
    }
    if (A.size() > 1) {
        int mid = (int)A.size() / 2;
        vector<int> A1(A.begin(), A.begin() + mid);
        vector<int> A2(A.begin() + mid, A.end());
        vector<int> S;
        S.reserve(A1.size() + B.size());
        S.insert(S.end(), A1.begin(), A1.end());
        S.insert(S.end(), B.begin(), B.end());
        int c1 = ask(S);
        if (c1 > 0) return findCrossEdge(A1, B, c1);
        return findCrossEdge(A2, B, c - c1);
    } else {
        int mid = (int)B.size() / 2;
        vector<int> B1(B.begin(), B.begin() + mid);
        vector<int> B2(B.begin() + mid, B.end());
        vector<int> S;
        S.reserve(A.size() + B1.size());
        S.insert(S.end(), A.begin(), A.end());
        S.insert(S.end(), B1.begin(), B1.end());
        int c1 = ask(S);
        if (c1 > 0) return findCrossEdge(A, B1, c1);
        return findCrossEdge(A, B2, c - c1);
    }
}

pair<int,int> findEdgeInSet(const vector<int>& T, int c) {
    if (T.size() == 2) {
        return {T[0], T[1]};
    }
    int mid = (int)T.size() / 2;
    vector<int> A(T.begin(), T.begin() + mid);
    vector<int> B(T.begin() + mid, T.end());
    int eA = (A.size() >= 2 ? ask(A) : 0);
    if (eA > 0) return findEdgeInSet(A, eA);
    int eB = (B.size() >= 2 ? ask(B) : 0);
    if (eB > 0) return findEdgeInSet(B, eB);
    return findCrossEdge(A, B, c);
}

int findOneNeighbor(int u, const vector<int>& T) {
    if (T.size() == 1) return T[0];
    int mid = (int)T.size() / 2;
    vector<int> A(T.begin(), T.begin() + mid);
    vector<int> B(T.begin() + mid, T.end());
    long long dA;
    if (A.size() == 1) {
        vector<int> p = {u, A[0]};
        dA = ask(p);
    } else {
        int eA = ask(A);
        vector<int> UA;
        UA.reserve(A.size() + 1);
        UA.insert(UA.end(), A.begin(), A.end());
        UA.push_back(u);
        dA = (long long)ask(UA) - eA;
    }
    if (dA > 0) return findOneNeighbor(u, A);
    return findOneNeighbor(u, B);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (n <= 0) return 0;

    vector<int> layerOf(n, -1);
    vector<vector<int>> layers;
    vector<char> visited(n, 0);

    vector<int> F = {0};
    visited[0] = 1;
    layerOf[0] = 0;
    layers.push_back(F);

    vector<int> U;
    U.reserve(n);
    for (int i = 1; i < n; ++i) U.push_back(i);

    int depth = 0;
    while (!U.empty()) {
        vector<int> nextF;
        if (U.size() == 1) {
            nextF = U;
        } else {
            int eF = (F.size() == 1 ? 0 : ask(F));
            int eU = ask(U);
            vector<int> FU;
            FU.reserve(F.size() + U.size());
            FU.insert(FU.end(), F.begin(), F.end());
            FU.insert(FU.end(), U.begin(), U.end());
            int eFU = ask(FU);
            long long c = (long long)eFU - eF - eU;
            nextF.reserve(U.size());
            probeDepth = depth;
            expandSet(U, c, F, eF, nextF, true);
        }
        ++depth;
        for (int v : nextF) {
            visited[v] = 1;
            layerOf[v] = depth;
        }
        layers.push_back(nextF);
        F = move(nextF);
        vector<int> newU;
        newU.reserve(U.size());
        for (int v : U) {
            if (!visited[v]) newU.push_back(v);
        }
        U = move(newU);
    }

    vector<int> S[2];
    for (int d = 0; d < (int)layers.size(); ++d) {
        for (int v : layers[d]) S[d & 1].push_back(v);
    }

    int e0 = (S[0].size() >= 2 ? ask(S[0]) : 0);
    int monoColor = -1;
    int eM = 0;
    if (e0 > 0) {
        monoColor = 0;
        eM = e0;
    } else {
        int e1 = (S[1].size() >= 2 ? ask(S[1]) : 0);
        if (e1 > 0) {
            monoColor = 1;
            eM = e1;
        }
    }

    if (monoColor == -1) {
        cout << "Y " << S[0].size() << '\n';
        for (size_t i = 0; i < S[0].size(); ++i) {
            if (i) cout << ' ';
            cout << S[0][i] + 1;
        }
        cout << '\n';
        cout.flush();
        return 0;
    }

    auto [a, b] = findEdgeInSet(S[monoColor], eM);

    vector<int> parentMemo(n, -2);
    parentMemo[0] = -1;
    function<int(int)> getParent = [&](int u) -> int {
        if (parentMemo[u] != -2) return parentMemo[u];
        int d = layerOf[u];
        int p = findOneNeighbor(u, layers[d - 1]);
        parentMemo[u] = p;
        return p;
    };

    int x = a, y = b;
    while (layerOf[x] > layerOf[y]) x = getParent(x);
    while (layerOf[y] > layerOf[x]) y = getParent(y);
    while (x != y) {
        x = getParent(x);
        y = getParent(y);
    }
    int lca = x;

    vector<int> leftPath;
    x = a;
    while (x != lca) {
        leftPath.push_back(x);
        x = getParent(x);
    }
    leftPath.push_back(lca);

    vector<int> rightPath;
    y = b;
    while (y != lca) {
        rightPath.push_back(y);
        y = getParent(y);
    }

    vector<int> cycle = leftPath;
    for (int i = (int)rightPath.size() - 1; i >= 0; --i) {
        cycle.push_back(rightPath[i]);
    }

    cout << "N " << cycle.size() << '\n';
    for (size_t i = 0; i < cycle.size(); ++i) {
        if (i) cout << ' ';
        cout << cycle[i] + 1;
    }
    cout << '\n';
    cout.flush();
    return 0;
}
