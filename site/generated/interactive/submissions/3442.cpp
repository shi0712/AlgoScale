#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 2) {
        cout << "! 1 2" << endl;
        return 0;
    }

    vector<char> is_rem(n + 1, 1);
    int k = n;
    int max_rem = n;

    auto remove_from_rem = [&](int v) {
        is_rem[v] = 0;
        k--;
        while (max_rem > 0 && !is_rem[max_rem]) max_rem--;
    };

    auto query = [&](int d) -> pair<int, int> {
        cout << "? " << d << endl;
        int v, u;
        if (!(cin >> v >> u) || v < 0 || u < 0) exit(0);
        return {v, u};
    };

    vector<int> removal_time(n + 1, 0);
    vector<int> u_forbid(n + 1, 0);
    int timer = 0;

    vector<int> univ;
    map<int, vector<int>> deg1_by_u;
    set<int> multi_u;

    struct Chain {
        int anchor;
        vector<int> w_list;
        int y_head;
    };
    vector<Chain> chains;
    set<pair<int, int>> chains_by_y;

    auto add_deg1 = [&](int u, int v) {
        auto &vec = deg1_by_u[u];
        vec.push_back(v);
        if (vec.size() == 2) multi_u.insert(u);
    };

    auto pop_deg1 = [&](int u) -> int {
        auto it = deg1_by_u.find(u);
        int v = it->second.back();
        it->second.pop_back();
        if (it->second.size() == 1) multi_u.erase(u);
        else if (it->second.empty()) deg1_by_u.erase(it);
        return v;
    };

    auto upgrade_shields_for_removed = [&](int x) {
        auto it = deg1_by_u.find(x);
        if (it != deg1_by_u.end()) {
            for (int v : it->second) {
                univ.push_back(v);
            }
            multi_u.erase(x);
            deg1_by_u.erase(it);
        }
    };

    bool no_isolated = false;
    vector<int> final_clique_extra;

    while (k > 2) {
        int max_y_head = chains_by_y.empty() ? 0 : chains_by_y.rbegin()->first;
        bool can_query_zero = false;
        if (max_y_head > max_rem) can_query_zero = true;
        else if (!univ.empty()) can_query_zero = true;
        else if (deg1_by_u.size() >= 2) can_query_zero = true;
        else if (!deg1_by_u.empty() && deg1_by_u.begin()->first < max_y_head) can_query_zero = true;

        if (can_query_zero) {
            auto [w, y] = query(0);
            if (w == 0) break;
            remove_from_rem(w);
            no_isolated = false;

            if (y == 0) {
                final_clique_extra.push_back(w);
                break;
            }

            auto it_chain = chains_by_y.upper_bound({w, INT_MAX});
            if (it_chain != chains_by_y.end()) {
                int cid = it_chain->second;
                chains_by_y.erase(it_chain);
                chains[cid].w_list.push_back(w);
                chains[cid].y_head = y;
                chains_by_y.insert({y, cid});
                upgrade_shields_for_removed(w);
            } else {
                int shield = -1;
                if (!multi_u.empty()) {
                    auto it = multi_u.rbegin();
                    if (*it == w) ++it;
                    if (it != multi_u.rend()) {
                        shield = pop_deg1(*it);
                    }
                }
                if (shield == -1 && !deg1_by_u.empty()) {
                    auto it = deg1_by_u.rbegin();
                    if (it->first == w) ++it;
                    if (it != deg1_by_u.rend()) {
                        shield = pop_deg1(it->first);
                    }
                }
                if (shield == -1) {
                    shield = univ.back();
                    univ.pop_back();
                }
                int cid = (int)chains.size();
                chains.push_back({shield, {w}, y});
                chains_by_y.insert({y, cid});
                upgrade_shields_for_removed(w);
            }
        } else {
            bool probe_isolated = (k >= 4 && !no_isolated && deg1_by_u.size() == 1 && deg1_by_u.begin()->second.size() >= 2);
            if (probe_isolated) {
                auto [v, u] = query(k - 1);
                if (v == 0) {
                    no_isolated = true;
                    continue;
                }
                remove_from_rem(v);
                removal_time[v] = ++timer;
                u_forbid[v] = 0;
                univ.push_back(v);
                upgrade_shields_for_removed(v);
                continue;
            }

            int old_k = k;
            auto [v, u] = query(k - 2);
            if (v == 0) break;
            remove_from_rem(v);
            if (u == 0 && old_k <= 4) {
                final_clique_extra.push_back(v);
                break;
            }
            removal_time[v] = ++timer;
            u_forbid[v] = u;
            if (u == 0) {
                univ.push_back(v);
            } else {
                add_deg1(u, v);
            }
            upgrade_shields_for_removed(v);
        }
    }

    deque<int> P;
    for (int v : final_clique_extra) P.push_back(v);
    for (int i = 1; i <= n; i++) {
        if (is_rem[i]) P.push_back(i);
    }

    for (int v : univ) {
        chains.push_back({v, {}, 0});
    }
    for (auto &[u, vec] : deg1_by_u) {
        for (int v : vec) {
            chains.push_back({v, {}, 0});
        }
    }

    sort(chains.begin(), chains.end(), [&](const Chain &a, const Chain &b) {
        return removal_time[a.anchor] > removal_time[b.anchor];
    });

    for (const auto &c : chains) {
        int v = c.anchor;
        if (P.front() != u_forbid[v]) {
            P.push_front(v);
            for (int w : c.w_list) P.push_front(w);
        } else {
            P.push_back(v);
            for (int w : c.w_list) P.push_back(w);
        }
    }

    cout << "!";
    for (int v : P) cout << ' ' << v;
    cout << endl;
    return 0;
}
