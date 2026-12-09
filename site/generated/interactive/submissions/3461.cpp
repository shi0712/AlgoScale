#include <bits/stdc++.h>
using namespace std;

struct State {
    int s[3];
    int val[5]; // 0: e3, 1: e2, 2: e1, 3: u, 4: v
    int new_u, new_v;
};

struct Node {
    int p = -1, q = -1;
    int lt = -1, gt = -1;
    int state_id = -1;
};

vector<State> states;
vector<Node> tree_nodes;
vector<pair<int, int>> pairs_list;

int build_tree(uint32_t mask, int max_depth) {
    int cnt = __builtin_popcount(mask);
    if (cnt == 1) {
        Node leaf;
        leaf.state_id = __builtin_ctz(mask);
        tree_nodes.push_back(leaf);
        return (int)tree_nodes.size() - 1;
    }
    if (max_depth == 0 || cnt > (1 << max_depth)) {
        return -1;
    }

    int limit = 1 << (max_depth - 1);
    for (auto [p, q] : pairs_list) {
        uint32_t m_lt = 0;
        uint32_t tmp = mask;
        while (tmp) {
            int i = __builtin_ctz(tmp);
            tmp &= tmp - 1;
            if (states[i].val[p] < states[i].val[q]) {
                m_lt |= (1u << i);
            }
        }
        uint32_t m_gt = mask ^ m_lt;
        if (m_lt == 0 || m_gt == 0) continue;
        if (__builtin_popcount(m_lt) > limit || __builtin_popcount(m_gt) > limit) continue;

        int saved_size = (int)tree_nodes.size();
        int left = build_tree(m_lt, max_depth - 1);
        if (left == -1) {
            tree_nodes.resize(saved_size);
            continue;
        }
        int right = build_tree(m_gt, max_depth - 1);
        if (right == -1) {
            tree_nodes.resize(saved_size);
            continue;
        }

        Node node;
        node.p = p;
        node.q = q;
        node.lt = left;
        node.gt = right;
        tree_nodes.push_back(node);
        return (int)tree_nodes.size() - 1;
    }
    return -1;
}

bool ask_lt(int i, int j) {
    cout << "? " << i << " " << j << "\n";
    cout.flush();
    string resp;
    if (!(cin >> resp)) {
        exit(0);
    }
    if (resp == "<") return true;
    if (resp == ">") return false;
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "! 1\n";
        cout.flush();
        return 0;
    }

    for (int s0 = 0; s0 < 3; ++s0) {
        for (int s1 = 0; s1 < 3; ++s1) {
            for (int s2 = 0; s2 < 3; ++s2) {
                State st;
                st.s[0] = s0;
                st.s[1] = s1;
                st.s[2] = s2;
                int x = 0, y = 1;
                auto apply = [&](int s, int z) {
                    if (s == 0) {
                        int res = x;
                        x = y;
                        y = z;
                        return res;
                    } else if (s == 1) {
                        int res = y;
                        y = z;
                        return res;
                    } else {
                        return z;
                    }
                };
                st.val[0] = apply(s0, 2);
                st.val[1] = apply(s1, 3);
                st.val[2] = apply(s2, 4);
                st.val[3] = x;
                st.val[4] = y;
                for (int k = 0; k < 5; ++k) {
                    if (st.val[k] == 0) st.new_u = k;
                    if (st.val[k] == 1) st.new_v = k;
                }
                states.push_back(st);
            }
        }
    }

    for (int p = 0; p < 5; ++p) {
        for (int q = p + 1; q < 5; ++q) {
            if (p == 3 && q == 4) continue;
            pairs_list.emplace_back(p, q);
        }
    }

    int root = build_tree((1u << 27) - 1, 5);

    vector<int> slots(n + 1, 0);
    int u_idx, v_idx;

    if (ask_lt(n - 1, n)) {
        slots[n - 1] = 0;
        u_idx = n - 1;
        v_idx = n;
    } else {
        slots[n - 1] = 1;
        u_idx = n;
        v_idx = n - 1;
    }

    int cur = n - 2;
    while (cur >= 3) {
        int idx[5] = {cur - 2, cur - 1, cur, u_idx, v_idx};
        int node_id = root;
        while (tree_nodes[node_id].state_id == -1) {
            const Node& nd = tree_nodes[node_id];
            if (ask_lt(idx[nd.p], idx[nd.q])) {
                node_id = nd.lt;
            } else {
                node_id = nd.gt;
            }
        }
        const State& st = states[tree_nodes[node_id].state_id];
        slots[cur - 2] = st.s[0];
        slots[cur - 1] = st.s[1];
        slots[cur] = st.s[2];
        u_idx = idx[st.new_u];
        v_idx = idx[st.new_v];
        cur -= 3;
    }

    while (cur >= 1) {
        if (ask_lt(cur, u_idx)) {
            slots[cur] = 0;
            v_idx = u_idx;
            u_idx = cur;
        } else if (ask_lt(cur, v_idx)) {
            slots[cur] = 1;
            v_idx = cur;
        } else {
            slots[cur] = 2;
        }
        --cur;
    }

    vector<int> a(n + 1);
    int x = 1, y = 2;
    for (int i = 1; i <= n - 2; ++i) {
        int z = i + 2;
        if (slots[i] == 0) {
            a[i] = x;
            x = y;
            y = z;
        } else if (slots[i] == 1) {
            a[i] = y;
            y = z;
        } else {
            a[i] = z;
        }
    }
    if (slots[n - 1] == 0) {
        a[n - 1] = x;
        a[n] = y;
    } else {
        a[n - 1] = y;
        a[n] = x;
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) {
        cout << " " << a[i];
    }
    cout << "\n";
    cout.flush();

    return 0;
}
