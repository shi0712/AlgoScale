#include <bits/stdc++.h>
using namespace std;

using Bitset = vector<uint64_t>;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int r, c;
    if (!(cin >> r >> c)) return 0;
    vector<string> grid(r);
    for (int i = 0; i < r; i++) cin >> grid[i];

    // Directions: 0=up, 1=right, 2=down, 3=left
    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};

    // Enumerate open cells
    vector<pair<int,int>> cell_to_rc; // 1-indexed for output
    vector<vector<int>> cell_id(r, vector<int>(c, -1));
    int N = 0;
    for (int i = 0; i < r; i++) {
        for (int j = 0; j < c; j++) {
            if (grid[i][j] == '.') {
                cell_id[i][j] = N++;
                cell_to_rc.emplace_back(i+1, j+1);
            }
        }
    }

    int M = N * 4; // total states (cell, dir)
    int W = (M + 63) / 64; // words per bitset

    // State properties
    vector<int> state_cell(M);
    vector<int> state_obs(M);
    vector<int> left_trans(M), right_trans(M), step_trans(M);
    vector<char> step_valid(M, 0);

    for (int cid = 0; cid < N; cid++) {
        auto [cr, cc] = cell_to_rc[cid];
        cr--; cc--; // 0-indexed for computation
        for (int dir = 0; dir < 4; dir++) {
            int sid = cid * 4 + dir;
            state_cell[sid] = cid;

            // observation: distance to wall in this direction
            int dist = 0;
            int nr = cr + dr[dir], nc = cc + dc[dir];
            while (nr >= 0 && nr < r && nc >= 0 && nc < c && grid[nr][nc] == '.') {
                dist++;
                nr += dr[dir];
                nc += dc[dir];
            }
            state_obs[sid] = dist;

            // left / right transitions
            left_trans[sid] = cid * 4 + (dir + 3) % 4;
            right_trans[sid] = cid * 4 + (dir + 1) % 4;

            // step transition
            int sr = cr + dr[dir], sc = cc + dc[dir];
            if (sr >= 0 && sr < r && sc >= 0 && sc < c && grid[sr][sc] == '.') {
                step_valid[sid] = 1;
                step_trans[sid] = cell_id[sr][sc] * 4 + dir;
            } else {
                step_valid[sid] = 0;
                step_trans[sid] = -1;
            }
        }
    }

    // Precompute observation bitsets (0..99)
    vector<Bitset> obs_bitset(100, Bitset(W, 0));
    for (int s = 0; s < M; s++) {
        int o = state_obs[s];
        if (o >= 0 && o < 100) {
            obs_bitset[o][s >> 6] |= (1ULL << (s & 63));
        }
    }

    // Step valid bitset
    Bitset step_valid_bitset(W, 0);
    for (int s = 0; s < M; s++) {
        if (step_valid[s]) step_valid_bitset[s >> 6] |= (1ULL << (s & 63));
    }

    // Read initial observation
    int d0;
    cin >> d0;

    // Initial belief bitset
    Bitset initial_bits(W, 0);
    for (int s = 0; s < M; s++) {
        if (state_obs[s] == d0) initial_bits[s >> 6] |= (1ULL << (s & 63));
    }

    // Check if initial belief already has unique position
    int first_cell = -1;
    bool unique = true;
    for (int word_idx = 0; word_idx < W; word_idx++) {
        uint64_t word = initial_bits[word_idx];
        while (word) {
            int bit = __builtin_ctzll(word);
            int state = (word_idx << 6) + bit;
            if (state >= M) break;
            int cell = state_cell[state];
            if (first_cell == -1) first_cell = cell;
            else if (cell != first_cell) { unique = false; break; }
            word &= word - 1;
        }
        if (!unique) break;
    }
    if (unique) {
        auto [rr, cc] = cell_to_rc[first_cell];
        cout << "yes " << rr << " " << cc << "\n";
        cout.flush();
        return 0;
    }

    // --- Belief Space Exploration ---

    // Data structures for belief states
    vector<Bitset> belief_bits;
    vector<int> belief_unique_cell;
    vector<array<vector<pair<int,int>>, 3>> belief_trans;
    vector<array<char, 3>> belief_action_allowed;
    vector<vector<pair<int,int>>> belief_pred;
    vector<array<int, 3>> rem_count;
    vector<int> win;
    vector<int> strategy_action;

    unordered_map<uint64_t, vector<int>> belief_hash_map;

    auto compute_hash = [&](const Bitset& bs) -> uint64_t {
        uint64_t h = 14695981039346656037ULL;
        for (uint64_t w : bs) {
            h ^= w;
            h *= 1099511628211ULL;
        }
        return h;
    };

    function<int(const Bitset&)> get_belief_id = [&](const Bitset& bs) -> int {
        uint64_t h = compute_hash(bs);
        auto& vec = belief_hash_map[h];
        for (int id : vec) {
            if (belief_bits[id] == bs) return id;
        }
        int id = belief_bits.size();
        belief_bits.push_back(bs);
        vec.push_back(id);
        belief_unique_cell.push_back(-2);
        belief_trans.emplace_back();
        belief_action_allowed.push_back({1, 1, 0}); // left, right always allowed; step later
        belief_pred.emplace_back();
        rem_count.push_back({0,0,0});
        win.push_back(0);
        strategy_action.push_back(-1);
        return id;
    };

    int start_id = get_belief_id(initial_bits);
    queue<int> q;
    q.push(start_id);

    // Reusable buffer for child bitsets (100 observations)
    vector<Bitset> child_bits(100, Bitset(W));

    while (!q.empty()) {
        int u = q.front(); q.pop();
        const Bitset& bits = belief_bits[u];

        // Compute unique cell
        int u_first_cell = -1;
        bool u_unique = true;
        for (int word_idx = 0; word_idx < W; word_idx++) {
            uint64_t word = bits[word_idx];
            while (word) {
                int bit = __builtin_ctzll(word);
                int state = (word_idx << 6) + bit;
                if (state >= M) break;
                int cell = state_cell[state];
                if (u_first_cell == -1) u_first_cell = cell;
                else if (cell != u_first_cell) { u_unique = false; break; }
                word &= word - 1;
            }
            if (!u_unique) break;
        }
        belief_unique_cell[u] = u_unique ? u_first_cell : -1;

        // Check if step is allowed for this belief
        bool step_allowed = true;
        for (int i = 0; i < W; i++) {
            if (bits[i] & ~step_valid_bitset[i]) { step_allowed = false; break; }
        }
        belief_action_allowed[u][2] = step_allowed;

        // Process each action
        for (int a = 0; a < 3; a++) {
            if (a == 2 && !step_allowed) continue;

            // Clear child_bits
            for (int o = 0; o < 100; o++) {
                fill(child_bits[o].begin(), child_bits[o].end(), 0);
            }

            // Apply transition and group by observation
            for (int word_idx = 0; word_idx < W; word_idx++) {
                uint64_t word = bits[word_idx];
                while (word) {
                    int bit = __builtin_ctzll(word);
                    int state = (word_idx << 6) + bit;
                    if (state >= M) break;
                    int next_state;
                    if (a == 0) next_state = left_trans[state];
                    else if (a == 1) next_state = right_trans[state];
                    else next_state = step_trans[state];
                    int obs = state_obs[next_state];
                    if (obs >= 0 && obs < 100) {
                        child_bits[obs][next_state >> 6] |= (1ULL << (next_state & 63));
                    }
                    word &= word - 1;
                }
            }

            // Create child belief states
            for (int o = 0; o < 100; o++) {
                bool any = false;
                for (int i = 0; i < W; i++) {
                    if (child_bits[o][i]) { any = true; break; }
                }
                if (!any) continue;
                int v = get_belief_id(child_bits[o]);
                belief_trans[u][a].push_back({o, v});
                belief_pred[v].push_back({u, a});
            }
            rem_count[u][a] = belief_trans[u][a].size();
        }
    }

    // --- Fixpoint: Compute Winning States ---
    queue<int> q_win;
    for (int i = 0; i < (int)belief_bits.size(); i++) {
        if (belief_unique_cell[i] != -1) {
            win[i] = 1;
            q_win.push(i);
        }
    }

    while (!q_win.empty()) {
        int v = q_win.front(); q_win.pop();
        for (auto [u, a] : belief_pred[v]) {
            if (win[u]) continue;
            rem_count[u][a]--;
            if (rem_count[u][a] == 0) {
                win[u] = 1;
                strategy_action[u] = a;
                q_win.push(u);
            }
        }
    }

    // --- Interaction ---
    if (!win[start_id]) {
        cout << "no\n";
        cout.flush();
        return 0;
    }

    int current = start_id;
    while (true) {
        if (belief_unique_cell[current] != -1) {
            int cell = belief_unique_cell[current];
            auto [rr, cc] = cell_to_rc[cell];
            cout << "yes " << rr << " " << cc << "\n";
            cout.flush();
            return 0;
        }
        if (!win[current]) {
            cout << "no\n";
            cout.flush();
            return 0;
        }
        int a = strategy_action[current];
        if (a == 0) cout << "left";
        else if (a == 1) cout << "right";
        else cout << "step";
        cout << "\n";
        cout.flush();

        int d;
        if (!(cin >> d)) return 0;
        if (d == -1) return 0;

        int next = -1;
        for (auto [obs, nxt] : belief_trans[current][a]) {
            if (obs == d) {
                next = nxt;
                break;
            }
        }
        if (next == -1) return 0; // Should not happen
        current = next;
    }

    return 0;
}
