#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int r, c;
    cin >> r >> c;
    vector<string> grid(r);
    for (int i = 0; i < r; ++i) cin >> grid[i];

    // Assign ids to open cells
    vector<vector<int>> id(r, vector<int>(c, -1));
    int N = 0;
    vector<int> cell_r, cell_c;
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            if (grid[i][j] == '.') {
                id[i][j] = N++;
                cell_r.push_back(i);
                cell_c.push_back(j);
            }
        }
    }

    // Directions: 0=up, 1=right, 2=down, 3=left
    int dr[4] = {-1, 0, 1, 0};
    int dc[4] = {0, 1, 0, -1};

    // ray[i][d] = distance to next wall in direction d from cell i
    vector<array<int,4>> ray(N);
    for (int i = 0; i < N; ++i) {
        for (int d = 0; d < 4; ++d) {
            int cnt = 0;
            int nr = cell_r[i] + dr[d];
            int nc = cell_c[i] + dc[d];
            while (nr >= 0 && nr < r && nc >= 0 && nc < c && grid[nr][nc] == '.') {
                cnt++;
                nr += dr[d];
                nc += dc[d];
            }
            ray[i][d] = cnt;
        }
    }

    int total_states = N * 4 + 1;
    int ERROR = N * 4;
    vector<int> obs(total_states);
    vector<array<int,3>> trans(total_states);

    for (int i = 0; i < N; ++i) {
        for (int d = 0; d < 4; ++d) {
            int st = i * 4 + d;
            obs[st] = ray[i][d];
            // L
            trans[st][0] = i * 4 + (d + 3) % 4;
            // R
            trans[st][1] = i * 4 + (d + 1) % 4;
            // S
            if (ray[i][d] > 0) {
                int nr = cell_r[i] + dr[d];
                int nc = cell_c[i] + dc[d];
                int nid = id[nr][nc];
                trans[st][2] = nid * 4 + d;
            } else {
                trans[st][2] = ERROR;
            }
        }
    }
    obs[ERROR] = -1;
    trans[ERROR][0] = trans[ERROR][1] = trans[ERROR][2] = ERROR;

    // Compute equivalence classes (DFA minimization)
    vector<int> cls(total_states);
    for (int i = 0; i < total_states; ++i) {
        cls[i] = (obs[i] == -1 ? 0 : obs[i] + 1);
    }

    while (true) {
        unordered_map<long long, int> mp;
        mp.reserve(total_states * 2);
        vector<int> new_cls(total_states);
        for (int i = 0; i < total_states; ++i) {
            long long key = ((long long)cls[i] << 48) |
                            ((long long)cls[trans[i][0]] << 32) |
                            ((long long)cls[trans[i][1]] << 16) |
                            (long long)cls[trans[i][2]];
            auto it = mp.find(key);
            if (it == mp.end()) {
                int id = mp.size();
                mp[key] = id;
                new_cls[i] = id;
            } else {
                new_cls[i] = it->second;
            }
        }
        if (new_cls == cls) break;
        cls = new_cls;
    }

    int num_classes = 0;
    for (int i = 0; i < total_states; ++i) {
        num_classes = max(num_classes, cls[i] + 1);
    }

    // Class info
    vector<int> rep(num_classes, -1);
    for (int i = 0; i < total_states; ++i) {
        int C = cls[i];
        if (rep[C] == -1) rep[C] = i;
    }
    vector<int> obs_class(num_classes);
    for (int C = 0; C < num_classes; ++C) {
        obs_class[C] = obs[rep[C]];
    }
    vector<bool> is_good(num_classes, true);
    vector<int> pos(num_classes, -1);
    for (int i = 0; i < total_states; ++i) {
        int C = cls[i];
        int cell = i / 4;
        if (pos[C] == -1) pos[C] = cell;
        else if (pos[C] != cell) is_good[C] = false;
    }
    for (int C = 0; C < num_classes; ++C) {
        if (pos[C] == -1) is_good[C] = false;
    }

    vector<array<int,3>> trans_class(num_classes);
    for (int C = 0; C < num_classes; ++C) {
        int st = rep[C];
        trans_class[C][0] = cls[trans[st][0]];
        trans_class[C][1] = cls[trans[st][1]];
        trans_class[C][2] = cls[trans[st][2]];
    }

    // Classes by observation
    vector<vector<int>> classes_by_obs(100);
    for (int C = 0; C < num_classes; ++C) {
        int o = obs_class[C];
        if (o >= 0 && o <= 99) {
            classes_by_obs[o].push_back(C);
        }
    }

    // Interaction
    int d;
    if (!(cin >> d)) return 0;
    if (d == -1) return 0;
    vector<int> S = classes_by_obs[d];

    vector<int> mark(num_classes, -1);
    int cur_iter = 0;

    while (true) {
        // Goal check
        bool has_good = false, has_multi = false;
        int P = -1;
        bool conflict = false;
        for (int C : S) {
            if (is_good[C]) {
                has_good = true;
                if (P == -1) P = pos[C];
                else if (P != pos[C]) conflict = true;
            } else {
                has_multi = true;
            }
        }
        if (!has_multi && !conflict && P != -1) {
            int r = P / c + 1;
            int col = P % c + 1;
            cout << "yes " << r << " " << col << endl;
            return 0;
        } else if (has_multi && !has_good) {
            cout << "no" << endl;
            return 0;
        }

        // Choose action (greedy: minimize worst-case next belief size)
        int best_action = -1;
        int best_max = INT_MAX;
        for (int a = 0; a < 3; ++a) {
            if (a == 2 && d == 0) continue;
            cur_iter++;
            int group_count[100] = {0};
            vector<int> used_obs;
            for (int C : S) {
                int C2 = trans_class[C][a];
                int o = obs_class[C2];
                if (mark[C2] != cur_iter) {
                    mark[C2] = cur_iter;
                    if (group_count[o] == 0) used_obs.push_back(o);
                    group_count[o]++;
                }
            }
            int max_sz = 0;
            for (int o : used_obs) {
                if (group_count[o] > max_sz) max_sz = group_count[o];
            }
            if (max_sz < best_max) {
                best_max = max_sz;
                best_action = a;
            }
        }
        if (best_action == -1) best_action = 0; // fallback

        // Output action
        if (best_action == 0) {
            cout << "left" << endl;
        } else if (best_action == 1) {
            cout << "right" << endl;
        } else {
            cout << "step" << endl;
        }
        cout.flush();

        // Read next observation
        if (!(cin >> d)) return 0;
        if (d == -1) return 0;

        // Update belief set
        vector<int> new_S;
        cur_iter++;
        for (int C : S) {
            int C2 = trans_class[C][best_action];
            if (obs_class[C2] == d) {
                if (mark[C2] != cur_iter) {
                    mark[C2] = cur_iter;
                    new_S.push_back(C2);
                }
            }
        }
        S = move(new_S);
    }

    return 0;
}
