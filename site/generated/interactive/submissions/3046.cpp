#include <bits/stdc++.h>
using namespace std;

int N;
deque<int> belt;
int last_cnt = 0;
vector<int> parent, sz;

int find(int x) {
    if (parent[x] == x) return x;
    return parent[x] = find(parent[x]);
}

void unite(int a, int b) {
    a = find(a);
    b = find(b);
    if (a == b) return;
    if (sz[a] < sz[b]) swap(a, b);
    parent[b] = a;
    sz[a] += sz[b];
}

void push(int id) {
    cout << "+ " << id << '\n' << flush;
    int cnt;
    if (!(cin >> cnt)) exit(0);
    belt.push_back(id);
    last_cnt = cnt;
}

void pop() {
    cout << "-" << '\n' << flush;
    int cnt;
    if (!(cin >> cnt)) exit(0);
    if (!belt.empty()) belt.pop_front();
    last_cnt = cnt;
}

void clear_queue() {
    while (!belt.empty()) {
        pop();
    }
}

vector<int> merge_groups(const vector<int>& A, const vector<int>& B) {
    if (A.empty()) return B;
    if (B.empty()) return A;
    if (A.size() > B.size()) return merge_groups(B, A);

    if (B.size() == 1) {
        int b = B[0];
        push(b);
        int prev = last_cnt;
        vector<int> A1, A2;
        for (int a : A) {
            push(a);
            if (last_cnt == prev) A1.push_back(a);
            else A2.push_back(a);
            prev = last_cnt;
        }
        clear_queue();

        vector<int> res;
        if (!A1.empty()) {
            int a = A1[0];
            unite(a, b);
            res = A2;
            res.push_back(find(a));
        } else {
            res = A;
            res.push_back(b);
        }
        return res;
    }

    int mid = (int)B.size() / 2;
    vector<int> B1(B.begin(), B.begin() + mid);
    vector<int> B2(B.begin() + mid, B.end());

    for (int b : B1) push(b);
    int prev = last_cnt;
    vector<int> A1, A2;
    for (int a : A) {
        push(a);
        if (last_cnt == prev) A1.push_back(a);
        else A2.push_back(a);
        prev = last_cnt;
    }
    clear_queue();

    vector<int> reps1 = merge_groups(A1, B1);
    vector<int> reps2 = merge_groups(A2, B2);
    reps1.insert(reps1.end(), reps2.begin(), reps2.end());
    return reps1;
}

vector<int> solve(int l, int r) {
    if (l == r) return vector<int>{l};
    int mid = (l + r) / 2;
    vector<int> left = solve(l, mid);
    vector<int> right = solve(mid + 1, r);
    return merge_groups(left, right);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> N;
    parent.resize(N + 1);
    sz.assign(N + 1, 1);
    iota(parent.begin(), parent.end(), 0);

    vector<int> reps = solve(1, N);

    unordered_map<int, vector<int>> groups;
    for (int i = 1; i <= N; ++i) {
        groups[find(i)].push_back(i);
    }

    cout << "! " << groups.size() << '\n';
    for (auto& kv : groups) {
        cout << kv.second.size();
        for (int x : kv.second) cout << ' ' << x;
        cout << '\n';
    }
    cout << flush;
    return 0;
}
