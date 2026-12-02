#include <bits/stdc++.h>
using namespace std;

int n;

int path_sum(int R, const vector<int>& a, int x) {
    if (R == 1) {
        if (x == 1) return a[1];
        return a[1] + a[x];
    } else {
        if (x == R) return a[R];
        if (x == 1) return a[R] + a[1];
        return a[R] + a[1] + a[x];
    }
}

int query1(int k, const vector<int>& nodes) {
    cout << "? 1 " << k;
    for (int u : nodes) cout << ' ' << u;
    cout << endl;
    int resp;
    if (!(cin >> resp)) exit(0);
    return resp;
}

void toggle(int u) {
    cout << "? 2 " << u << endl;
}

void output_answer(const vector<int>& a) {
    cout << "!";
    for (int i = 1; i <= n; ++i) cout << ' ' << a[i];
    cout << endl;
}

void solve_large() {
    int m = n - 1;
    vector<int> leaves;
    for (int u = 2; u <= n; ++u) leaves.push_back(u);

    int F = query1(m, leaves);
    vector<int> a(n + 1, 0);
    int prev = F;
    int root_known = 0;

    for (int u = 2; u <= n - 1; ++u) {
        toggle(u);
        int R = query1(m, leaves);
        int delta = R - prev;
        if (abs(delta) == 2 * m) {
            root_known = u;
            a[u] = -delta / (2 * m);
        } else {
            a[u] = -delta / 2;
        }
        prev = R;
    }

    int known_sum = 0;
    for (int u = 2; u <= n - 1; ++u) known_sum += a[u];

    int av = 0, a1 = 0;
    bool found = false;
    for (int cand_av : {1, -1}) {
        for (int cand_a1 : {1, -1}) {
            vector<int> roots;
            if (root_known) roots.push_back(root_known);
            else roots = {1, n};

            for (int r : roots) {
                int ar = (r == n) ? cand_av : a[r];
                int pred;
                if (r == 1) {
                    pred = m * cand_a1 + known_sum + cand_av;
                } else {
                    pred = (m - 1) * (ar + cand_a1) + known_sum + cand_av;
                }
                if (pred == F) {
                    av = cand_av;
                    a1 = cand_a1;
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
        if (found) break;
    }

    a[n] = av;
    a[1] = a1;

    vector<int> final = a;
    for (int u = 2; u <= n - 1; ++u) final[u] = -final[u];
    output_answer(final);
}

void solve_small() {
    vector<tuple<int, array<int, 4>>> cand;
    for (int R = 1; R <= n; ++R) {
        vector<int> cur;
        function<void(int)> gen = [&](int idx) {
            if (idx == n + 1) {
                array<int, 4> arr{};
                for (int i = 1; i <= n; ++i) arr[i] = cur[i - 1];
                cand.emplace_back(R, arr);
                return;
            }
            for (int v : {1, -1}) {
                cur.push_back(v);
                gen(idx + 1);
                cur.pop_back();
            }
        };
        gen(1);
    }

    auto do_query = [&](int u) -> int {
        int resp = query1(1, {u});
        vector<tuple<int, array<int, 4>>> next;
        for (auto& [R, arr] : cand) {
            vector<int> av(n + 1);
            for (int i = 1; i <= n; ++i) av[i] = arr[i];
            if (path_sum(R, av, u) == resp) next.emplace_back(R, arr);
        }
        cand.swap(next);
        return resp;
    };

    auto do_query_all = [&]() -> int {
        vector<int> nodes;
        for (int i = 1; i <= n; ++i) nodes.push_back(i);
        int resp = query1(n, nodes);
        vector<tuple<int, array<int, 4>>> next;
        for (auto& [R, arr] : cand) {
            vector<int> av(n + 1);
            for (int i = 1; i <= n; ++i) av[i] = arr[i];
            int sum = 0;
            for (int x = 1; x <= n; ++x) sum += path_sum(R, av, x);
            if (sum == resp) next.emplace_back(R, arr);
        }
        cand.swap(next);
        return resp;
    };

    auto do_toggle = [&](int u) {
        toggle(u);
        for (auto& [R, arr] : cand) {
            arr[u] = -arr[u];
        }
    };

    if (n == 2) {
        do_query(2);
        bool same = true;
        for (auto& [R, arr] : cand) {
            if (arr[1] != get<1>(cand[0])[1] || arr[2] != get<1>(cand[0])[2]) {
                same = false;
                break;
            }
        }
        if (!same) do_query(1);
    } else {
        int r3 = do_query(3);
        if (r3 == 3 || r3 == -3) {
            // already determined
        } else if (r3 == 2 || r3 == -2 || r3 == 0) {
            int r2 = do_query(2);
            if (r3 == 0 && r2 == 0) do_query(1);
        } else if (r3 == 1 || r3 == -1) {
            do_toggle(2);
            do_query_all();
        }
    }

    vector<int> ans(n + 1);
    for (int i = 1; i <= n; ++i) ans[i] = get<1>(cand[0])[i];
    output_answer(ans);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
    }

    if (n == 2 || n == 3) solve_small();
    else solve_large();

    return 0;
}
