#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int r, c;
    cin >> r >> c;
    vector<string> grid(r);
    for (int i = 0; i < r; ++i) cin >> grid[i];

    vector<vector<int>> cell_id(r, vector<int>(c, -1));
    int N_cells = 0;
    for (int i = 0; i < r; ++i)
        for (int j = 0; j < c; ++j)
            if (grid[i][j] == '.')
                cell_id[i][j] = N_cells++;

    if (N_cells == 0) return 0;

    int dr[4] = {-1, 0, 1, 0};
    int dc[4] = {0, 1, 0, -1};

    int N = N_cells * 4;
    vector<int> out(N);
    vector<int> nextL(N), nextR(N), nextF(N, -1);
    vector<int> cell_of_state(N), dir_of_state(N);

    vector<array<int,4>> dist(N_cells);
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            if (cell_id[i][j] == -1) continue;
            int id = cell_id[i][j];
            for (int d = 0; d < 4; ++d) {
                int ni = i + dr[d], nj = j + dc[d];
                int cnt = 0;
                while (ni >= 0 && ni < r && nj >= 0 && nj < c && grid[ni][nj] == '.') {
                    cnt++;
                    ni += dr[d];
                    nj += dc[d];
                }
                dist[id][d] = cnt;
            }
        }
    }

    vector<array<int,4>> next_cell(N_cells);
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            if (cell_id[i][j] == -1) continue;
            int id = cell_id[i][j];
            for (int d = 0; d < 4; ++d) {
                int ni = i + dr[d], nj = j + dc[d];
                if (ni >= 0 && ni < r && nj >= 0 && nj < c && grid[ni][nj] == '.')
                    next_cell[id][d] = cell_id[ni][nj];
                else
                    next_cell[id][d] = -1;
            }
        }
    }

    for (int id = 0; id < N_cells; ++id) {
        for (int d = 0; d < 4; ++d) {
            int s = id * 4 + d;
            cell_of_state[s] = id;
            dir_of_state[s] = d;
            out[s] = dist[id][d];
            int nd = (d + 3) % 4;
            nextL[s] = id * 4 + nd;
            nd = (d + 1) % 4;
            nextR[s] = id * 4 + nd;
            if (out[s] > 0) {
                int nid = next_cell[id][d];
                nextF[s] = nid * 4 + d;
            }
        }
    }

    vector<int> prevL(N), prevR(N), prevF(N, -1);
    for (int s = 0; s < N; ++s) {
        prevL[s] = nextR[s];
        prevR[s] = nextL[s];
    }
    for (int s = 0; s < N; ++s) {
        if (nextF[s] != -1) {
            prevF[nextF[s]] = s;
        }
    }

    // Hopcroft's algorithm
    vector<vector<int>> init_blocks(100);
    for (int s = 0; s < N; ++s) {
        init_blocks[out[s]].push_back(s);
    }
    vector<vector<int>> blocks;
    blocks.reserve(N);
    for (int v = 0; v < 100; ++v) {
        if (!init_blocks[v].empty()) {
            blocks.push_back(move(init_blocks[v]));
        }
    }
    int K = blocks.size();
    vector<int> block_id(N);
    vector<int> pos_in_block(N);
    for (int i = 0; i < K; ++i) {
        for (int j = 0; j < (int)blocks[i].size(); ++j) {
            int s = blocks[i][j];
            block_id[s] = i;
            pos_in_block[s] = j;
        }
    }
    vector<char> inW(K, 1);
    queue<int> W;
    for (int i = 0; i < K; ++i) W.push(i);

    vector<int> inX(N, 0);
    int curX = 0;
    vector<vector<int>> parts(N);

    while (!W.empty()) {
        int A_id = W.front(); W.pop();
        inW[A_id] = 0;
        vector<int>& A = blocks[A_id];
        for (int c = 0; c < 3; ++c) {
            curX++;
            vector<int> X_list;
            X_list.reserve(A.size());
            for (int s : A) {
                int p = -1;
                if (c == 0) p = prevL[s];
                else if (c == 1) p = prevR[s];
                else p = prevF[s];
                if (p != -1) X_list.push_back(p);
            }
            if (X_list.empty()) continue;
            vector<int> used_blocks;
            for (int t : X_list) {
                int Y = block_id[t];
                if (parts[Y].empty()) used_blocks.push_back(Y);
                parts[Y].push_back(t);
            }
            for (int Y_id : used_blocks) {
                vector<int>& Y = blocks[Y_id];
                vector<int>& part1 = parts[Y_id];
                if (part1.size() == Y.size()) {
                    part1.clear();
                    continue;
                }
                int new_id = blocks.size();
                blocks.push_back(vector<int>());
                inW.push_back(0);
                for (int s : part1) {
                    int idx = pos_in_block[s];
                    int last = blocks[Y_id].back();
                    blocks[Y_id][idx] = last;
                    pos_in_block[last] = idx;
                    blocks[Y_id].pop_back();
                    blocks[new_id].push_back(s);
                    block_id[s] = new_id;
                    pos_in_block[s] = blocks[new_id].size() - 1;
                }
                bool y_in_W = inW[Y_id];
                if (y_in_W) {
                    inW[Y_id] = 0;
                    inW[new_id] = 1;
                    W.push(Y_id);
                    W.push(new_id);
                } else {
                    if (blocks[Y_id].size() <= blocks[new_id].size()) {
                        inW[Y_id] = 1;
                        W.push(Y_id);
                    } else {
                        inW[new_id] = 1;
                        W.push(new_id);
                    }
                }
                part1.clear();
            }
        }
    }

    K = blocks.size();
    vector<int> out_class(K);
    vector<pair<int,int>> pos_class(K, {-1,-1});
    vector<array<int,3>> next_class(K);

    vector<pair<int,int>> cell_pos(N_cells);
    for (int i = 0; i < r; ++i)
        for (int j = 0; j < c; ++j)
            if (cell_id[i][j] != -1)
                cell_pos[cell_id[i][j]] = {i+1, j+1};

    for (int C = 0; C < K; ++C) {
        out_class[C] = out[blocks[C][0]];
        int pos_r = -1, pos_c = -1;
        bool unique = true;
        for (int s : blocks[C]) {
            int cell = cell_of_state[s];
            auto [ri, ci] = cell_pos[cell];
            if (pos_r == -1) {
                pos_r = ri; pos_c = ci;
            } else if (pos_r != ri || pos_c != ci) {
                unique = false;
                break;
            }
        }
        if (unique) pos_class[C] = {pos_r, pos_c};
        else pos_class[C] = {-1, -1};

        int s0 = blocks[C][0];
        next_class[C][0] = block_id[nextL[s0]];
        next_class[C][1] = block_id[nextR[s0]];
        if (out_class[C] == 0) next_class[C][2] = -1;
        else next_class[C][2] = block_id[nextF[s0]];
    }

    int d;
    cin >> d;
    vector<int> B;
    for (int C = 0; C < K; ++C) {
        if (out_class[C] == d) B.push_back(C);
    }
    if (B.empty()) {
        cout << "no" << endl;
        return 0;
    }

    deque<vector<int>> history;
    history.push_back(B);

    vector<int> mark(K, 0);
    int curMark = 0;
    int steps = 0;
    const int MAX_STEPS = 20000;

    while (true) {
        // Check if all classes in B have the same position
        bool all_same_pos = true;
        pair<int,int> first_pos = {-1,-1};
        for (int C : B) {
            if (pos_class[C].first == -1) { all_same_pos = false; break; }
            if (first_pos.first == -1) first_pos = pos_class[C];
            else if (pos_class[C] != first_pos) { all_same_pos = false; break; }
        }
        if (all_same_pos) {
            cout << "yes " << first_pos.first << " " << first_pos.second << endl;
            return 0;
        }

        int best_action = -1;
        int best_max = INT_MAX;
        for (int a = 0; a < 3; ++a) {
            if (a == 2 && d == 0) continue;
            int cnt[100] = {0};
            for (int C : B) {
                int C2 = next_class[C][a];
                if (C2 != -1) cnt[out_class[C2]]++;
            }
            int max_size = 0;
            for (int v = 0; v < 100; ++v) {
                if (cnt[v] > max_size) max_size = cnt[v];
            }
            if (max_size < best_max || (max_size == best_max && a > best_action)) {
                best_max = max_size;
                best_action = a;
            }
        }

        if (best_action == 0) cout << "left" << endl;
        else if (best_action == 1) cout << "right" << endl;
        else cout << "step" << endl;

        steps++;
        if (steps > MAX_STEPS) {
            cout << "no" << endl;
            return 0;
        }
        // Apply action, keeping B sorted
        curMark++;
        for (int C : B) {
            int C2 = next_class[C][best_action];
            if (C2 != -1) mark[C2] = curMark;
        }
        B.clear();
        for (int C2 = 0; C2 < K; ++C2) {
            if (mark[C2] == curMark) B.push_back(C2);
        }

        if (!(cin >> d)) return 0;
        vector<int> filtered;
        for (int C : B) {
            if (out_class[C] == d) filtered.push_back(C);
        }
        B = move(filtered);

        if (B.empty()) {
            cout << "no" << endl;
            return 0;
        }

        bool found = false;
        for (const auto& v : history) {
            if (v.size() == B.size()) {
                bool same = true;
                for (size_t i = 0; i < v.size(); ++i) {
                    if (v[i] != B[i]) { same = false; break; }
                }
                if (same) { found = true; break; }
            }
        }
        if (found) {
            cout << "no" << endl;
            return 0;
        }
        history.push_back(B);
        if (history.size() > 100) history.pop_front();
    }

    return 0;
}
