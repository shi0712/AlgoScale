#include <bits/stdc++.h>
using namespace std;

int n;
long long T;
vector<int> p;
vector<bool> used;

int query(const vector<int>& ind) {
    cout << "? " << ind.size();
    for (int x : ind) cout << " " << x;
    cout << endl;
    cout.flush();
    int res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

int query_complement(const vector<int>& excluded) {
    vector<bool> ex(n + 1, false);
    for (int x : excluded) ex[x] = true;
    vector<int> q;
    q.reserve(n - excluded.size());
    for (int i = 1; i <= n; i++) if (!ex[i]) q.push_back(i);
    return query(q);
}

int find_value(int i) {
    vector<int> candidates;
    for (int v = 1; v <= n; v++) if (!used[v]) candidates.push_back(v);
    sort(candidates.begin(), candidates.end());

    while (candidates.size() > 1) {
        // Try complement with single known (t=1)
        int best_split = 0;
        int best_k = -1;
        vector<int> best_S;
        bool perfect_found = false;

        for (int k = 1; k <= n; k++) if (p[k] != 0) {
            int x = p[k];
            int m = n - 2;
            int r = (T - x) % m;
            if (r < 0) r += m;
            vector<int> S;
            for (int v = r; v <= n; v += m) if (!used[v]) S.push_back(v);
            if (S.empty()) continue;
            int cnt = S.size();
            if (cnt == 1) {
                int res = query_complement({i, k});
                if (res == 1) {
                    return S[0];
                } else {
                    candidates.erase(remove(candidates.begin(), candidates.end(), S[0]), candidates.end());
                    perfect_found = true;
                    break;
                }
            } else if (cnt < (int)candidates.size()) {
                if (cnt > best_split) {
                    best_split = cnt;
                    best_k = k;
                    best_S = S;
                }
            }
        }
        if (perfect_found) continue;

        if (best_split > 0) {
            int res = query_complement({i, best_k});
            if (res == 1) {
                vector<int> new_cand;
                for (int v : candidates) if (binary_search(best_S.begin(), best_S.end(), v)) new_cand.push_back(v);
                candidates = move(new_cand);
            } else {
                vector<int> new_cand;
                for (int v : candidates) if (!binary_search(best_S.begin(), best_S.end(), v)) new_cand.push_back(v);
                candidates = move(new_cand);
            }
            continue;
        }

        // Try parity query (set t=1)
        bool has_odd = false, has_even = false;
        for (int v : candidates) {
            if (v % 2 == 1) has_odd = true;
            else has_even = true;
        }
        if (has_odd && has_even) {
            int k_parity = -1;
            for (int k = 1; k <= n; k++) if (p[k] != 0 && p[k] % 2 == 1) { k_parity = k; break; }
            if (k_parity == -1) for (int k = 1; k <= n; k++) if (p[k] != 0) { k_parity = k; break; }
            int res = query({k_parity, i});
            if (res == 1) {
                vector<int> new_cand;
                for (int v : candidates) if (v % 2 == p[k_parity] % 2) new_cand.push_back(v);
                candidates = move(new_cand);
            } else {
                vector<int> new_cand;
                for (int v : candidates) if (v % 2 != p[k_parity] % 2) new_cand.push_back(v);
                candidates = move(new_cand);
            }
            continue;
        }

        // Try complement with pairs (t=2)
        best_split = 0;
        best_S.clear();
        pair<int,int> best_pair = {-1,-1};
        perfect_found = false;

        for (int k1 = 1; k1 <= n; k1++) if (p[k1] != 0) {
            for (int k2 = k1 + 1; k2 <= n; k2++) if (p[k2] != 0) {
                int x1 = p[k1], x2 = p[k2];
                int m = n - 3;
                int r = (T - x1 - x2) % m;
                if (r < 0) r += m;
                vector<int> S;
                for (int v = r; v <= n; v += m) if (!used[v]) S.push_back(v);
                if (S.empty()) continue;
                int cnt = S.size();
                if (cnt == 1) {
                    int res = query_complement({i, k1, k2});
                    if (res == 1) return S[0];
                    else {
                        candidates.erase(remove(candidates.begin(), candidates.end(), S[0]), candidates.end());
                        perfect_found = true;
                        break;
                    }
                } else if (cnt < (int)candidates.size()) {
                    if (cnt > best_split) {
                        best_split = cnt;
                        best_S = S;
                        best_pair = {k1, k2};
                    }
                }
            }
            if (perfect_found) break;
        }
        if (perfect_found) continue;

        if (best_split > 0) {
            int res = query_complement({i, best_pair.first, best_pair.second});
            if (res == 1) {
                vector<int> new_cand;
                for (int v : candidates) if (binary_search(best_S.begin(), best_S.end(), v)) new_cand.push_back(v);
                candidates = move(new_cand);
            } else {
                vector<int> new_cand;
                for (int v : candidates) if (!binary_search(best_S.begin(), best_S.end(), v)) new_cand.push_back(v);
                candidates = move(new_cand);
            }
            continue;
        }

        // Try set with pairs (t=2, mod 3)
        best_split = 0;
        best_S.clear();
        best_pair = {-1,-1};
        int best_r = -1;

        for (int k1 = 1; k1 <= n; k1++) if (p[k1] != 0) {
            for (int k2 = k1 + 1; k2 <= n; k2++) if (p[k2] != 0) {
                int x1 = p[k1], x2 = p[k2];
                int m = 3;
                int r = (-(x1 + x2)) % m;
                if (r < 0) r += m;
                int cnt = 0;
                vector<int> S;
                for (int v : candidates) if (v % m == r) { cnt++; S.push_back(v); }
                if (cnt == 0 || cnt == (int)candidates.size()) continue;
                if (cnt > best_split) {
                    best_split = cnt;
                    best_S = S;
                    best_pair = {k1, k2};
                    best_r = r;
                }
            }
        }
        if (best_split > 0) {
            int res = query({best_pair.first, best_pair.second, i});
            if (res == 1) {
                candidates = move(best_S);
            } else {
                vector<int> new_cand;
                for (int v : candidates) if (v % 3 != best_r) new_cand.push_back(v);
                candidates = move(new_cand);
            }
            continue;
        }

        // Fallback: use all known indices (complement of K ∪ {i})
        vector<int> known;
        for (int k = 1; k <= n; k++) if (p[k] != 0) known.push_back(k);
        if (!known.empty()) {
            int sum_known = 0;
            for (int k : known) sum_known += p[k];
            int m = n - known.size() - 1;
            if (m >= 1) {
                int r = (T - sum_known) % m;
                if (r < 0) r += m;
                vector<int> S;
                for (int v = r; v <= n; v += m) if (!used[v]) S.push_back(v);
                if (!S.empty() && S.size() < candidates.size()) {
                    vector<int> excluded = known;
                    excluded.push_back(i);
                    int res = query_complement(excluded);
                    if (res == 1) {
                        vector<int> new_cand;
                        for (int v : candidates) if (binary_search(S.begin(), S.end(), v)) new_cand.push_back(v);
                        candidates = move(new_cand);
                    } else {
                        vector<int> new_cand;
                        for (int v : candidates) if (!binary_search(S.begin(), S.end(), v)) new_cand.push_back(v);
                        candidates = move(new_cand);
                    }
                    continue;
                }
            }
        }

        // Should never happen for n <= 800
        cerr << "Failed to determine value for index " << i << endl;
        exit(1);
    }
    return candidates[0];
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    T = 1LL * n * (n + 1) / 2;
    p.assign(n + 1, 0);
    used.assign(n + 1, false);

    // Step 1: Find indices of 1 and n using size n-1 queries
    vector<int> extremes;
    for (int i = 1; i <= n; i++) {
        int res = query_complement({i});
        if (res == 1) extremes.push_back(i);
    }
    if (extremes.size() != 2) {
        return 1;
    }
    p[extremes[0]] = 1;
    p[extremes[1]] = n;
    used[1] = true;
    used[n] = true;

    // Step 2: Determine remaining values
    for (int i = 1; i <= n; i++) {
        if (p[i] == 0) {
            int val = find_value(i);
            p[i] = val;
            used[val] = true;
        }
    }

    // Ensure p[1] <= n/2
    if (p[1] > n / 2) {
        for (int i = 1; i <= n; i++) {
            p[i] = n + 1 - p[i];
        }
    }

    // Output answer
    cout << "!";
    for (int i = 1; i <= n; i++) {
        cout << " " << p[i];
    }
    cout << endl;
    cout.flush();

    return 0;
}
