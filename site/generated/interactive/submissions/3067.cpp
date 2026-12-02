#include <bits/stdc++.h>
using namespace std;

int n;
vector<vector<int>> h_adj;

bool is_forbidden(int a, int b) {
    if (a == 0 || b == 0) return false;
    return binary_search(h_adj[a].begin(), h_adj[a].end(), b);
}

pair<int,int> ask(int d) {
    cout << "? " << d << endl;
    int v, u;
    cin >> v >> u;
    return {v,u};
}

void insert_vertex(int v, vector<int>& avail, int& head, int& tail, vector<int>& prev, vector<int>& next) {
    for (int left : avail) {
        int right = (left == 0) ? head : next[left];
        if (left != 0 && is_forbidden(v, left)) continue;
        if (right != 0 && is_forbidden(v, right)) continue;
        if (left == 0) {
            prev[v] = 0;
            next[v] = head;
            if (head != 0) prev[head] = v;
            head = v;
            if (tail == 0) tail = v;
        } else {
            right = next[left];
            next[left] = v;
            prev[v] = left;
            next[v] = right;
            if (right != 0) prev[right] = v;
            else tail = v;
        }
        avail.push_back(v);
        return;
    }
    int left = tail;
    next[left] = v;
    prev[v] = left;
    next[v] = 0;
    tail = v;
    avail.push_back(v);
}

int main() {
    cin >> n;
    if (n == 2) {
        cout << "! 1 2" << endl;
        return 0;
    }
    vector<int> removed_order;
    vector<int> recorded_u;
    vector<bool> removed(n+1, false);
    int remaining = n;
    vector<pair<int,int>> edges;
    while (remaining >= 2) {
        int d = remaining - 2;
        if (d < 0) d = 0;
        auto [v,u] = ask(d);
        if (v == 0) break;
        removed_order.push_back(v);
        recorded_u.push_back(u);
        removed[v] = true;
        remaining--;
        if (u != 0) edges.push_back({v,u});
    }
    h_adj.assign(n+1, {});
    for (auto [a,b] : edges) {
        if (a == 0 || b == 0) continue;
        h_adj[a].push_back(b);
        h_adj[b].push_back(a);
    }
    for (int i = 1; i <= n; ++i) {
        sort(h_adj[i].begin(), h_adj[i].end());
        h_adj[i].erase(unique(h_adj[i].begin(), h_adj[i].end()), h_adj[i].end());
    }
    vector<int> S;
    for (int i = 1; i <= n; ++i) if (!removed[i]) S.push_back(i);
    vector<int> order_S;
    if (S.size() > 1) {
        vector<int> pos(n+1, -1);
        for (int i = 0; i < (int)S.size(); ++i) pos[S[i]] = i;
        while (!S.empty()) {
            auto [v,u] = ask(0);
            if (v == 0) break;
            order_S.push_back(v);
            if (u != 0) edges.push_back({v,u});
            int idx = pos[v];
            int last = S.back();
            S[idx] = last;
            pos[last] = idx;
            S.pop_back();
            pos[v] = -1;
        }
        for (auto [a,b] : edges) {
            if (a == 0 || b == 0) continue;
            h_adj[a].push_back(b);
            h_adj[b].push_back(a);
        }
        for (int i = 1; i <= n; ++i) {
            sort(h_adj[i].begin(), h_adj[i].end());
            h_adj[i].erase(unique(h_adj[i].begin(), h_adj[i].end()), h_adj[i].end());
        }
    } else if (S.size() == 1) {
        order_S = S;
    }
    vector<int> prev(n+1, 0), next(n+1, 0);
    int head = 0, tail = 0;
    vector<int> avail;
    for (int i = (int)removed_order.size()-1; i >= 0; --i) {
        int v = removed_order[i];
        if (head == 0) {
            head = tail = v;
            prev[v] = next[v] = 0;
            avail.push_back(0);
            avail.push_back(v);
        } else {
            insert_vertex(v, avail, head, tail, prev, next);
        }
    }
    for (int i = (int)order_S.size()-1; i >= 0; --i) {
        int s = order_S[i];
        if (head == 0) {
            head = tail = s;
            prev[s] = next[s] = 0;
            avail.push_back(0);
            avail.push_back(s);
        } else {
            insert_vertex(s, avail, head, tail, prev, next);
        }
    }
    vector<int> path;
    int cur = head;
    while (cur != 0) {
        path.push_back(cur);
        cur = next[cur];
    }
    cout << "!";
    for (int x : path) cout << " " << x;
    cout << endl;
    return 0;
}
