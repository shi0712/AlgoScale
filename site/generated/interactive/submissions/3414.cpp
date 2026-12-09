#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    const int N = 2 * n + 1;
    const int TOTAL = N * N;

    constexpr int DX[4] = {0, 0, -1, 1};
    constexpr int DY[4] = {-1, 1, 0, 0};
    constexpr char DCH[4] = {'^', 'v', '<', '>'};

    auto dir_idx = [](char c) -> int {
        if (c == '^') return 0;
        if (c == 'v') return 1;
        if (c == '<') return 2;
        if (c == '>') return 3;
        return -1;
    };

    vector<char> grid(TOTAL, '?');
    int cx = n, cy = n;
    const int center_idx = cy * N + cx;
    grid[center_idx] = '^';

    vector<uint8_t> in_cstar(TOTAL, 1);
    in_cstar[center_idx] = 0;

    auto step_dir = [&](int d) {
        int nx = cx + DX[d];
        int ny = cy + DY[d];
        if (nx < 0 || nx >= N || ny < 0 || ny >= N) exit(0);
        cout << DCH[d] << '\n';
        cout.flush();

        string resp;
        if (!(cin >> resp)) exit(0);
        cx = nx;
        cy = ny;
        int idx = cy * N + cx;
        if (resp == "G") exit(0);
        if (resp.size() != 1 || (resp[0] != '.' && dir_idx(resp[0]) == -1)) exit(0);
        grid[idx] = resp[0];
        in_cstar[idx] = 0;
    };

    auto move_to = [&](int tx, int ty) {
        while (cx != tx || cy != ty) {
            int best_d = -1;
            int best_pri = -1;
            for (int d = 0; d < 4; ++d) {
                int nx = cx + DX[d];
                int ny = cy + DY[d];
                if (nx < 0 || nx >= N || ny < 0 || ny >= N) continue;
                if (abs(tx - nx) + abs(ty - ny) >= abs(tx - cx) + abs(ty - cy)) continue;
                int nidx = ny * N + nx;
                int pri = (grid[nidx] == '?') ? (in_cstar[nidx] ? 2 : 1) : 0;
                if (pri > best_pri) {
                    best_pri = pri;
                    best_d = d;
                }
            }
            if (best_d == -1) exit(0);
            step_dir(best_d);
        }
    };

    auto next_cell = [&](int u) -> int {
        int d = dir_idx(grid[u]);
        if (d == -1) return -1;
        int nx = (u % N) + DX[d];
        int ny = (u / N) + DY[d];
        if (nx < 0 || nx >= N || ny < 0 || ny >= N) return -1;
        return ny * N + nx;
    };

    auto has_known_pred = [&](int v) -> bool {
        if (v == center_idx) return true;
        int vx = v % N, vy = v / N;
        for (int d = 0; d < 4; ++d) {
            int wx = vx + DX[d];
            int wy = vy + DY[d];
            if (wx < 0 || wx >= N || wy < 0 || wy >= N) continue;
            int w = wy * N + wx;
            if (grid[w] != '?' && grid[w] != '.' && next_cell(w) == v) {
                return true;
            }
        }
        return false;
    };

    vector<int> cstar;
    cstar.reserve(TOTAL - 1);
    for (int i = 0; i < TOTAL; ++i) {
        if (in_cstar[i]) cstar.push_back(i);
    }

    vector<int> comp_id(TOTAL, -1);
    vector<uint8_t> vis_b(TOTAL, 0);
    vector<int> bfs_q;
    bfs_q.reserve(TOTAL);

    int out_cstar = 0;

    auto refine_cstar = [&]() {
        while (true) {
            vector<int> valid;
            valid.reserve(cstar.size());
            for (int u : cstar) {
                if (grid[u] == '?' && in_cstar[u]) {
                    comp_id[u] = -1;
                    valid.push_back(u);
                } else {
                    in_cstar[u] = 0;
                    comp_id[u] = -1;
                }
            }
            cstar.swap(valid);
            if (cstar.empty()) exit(0);

            vector<vector<int>> comps;
            vector<int> b_vis;

            for (int start : cstar) {
                if (comp_id[start] != -1) continue;
                int cid = (int)comps.size();
                comps.emplace_back();
                auto& comp = comps.back();
                bfs_q.clear();
                bfs_q.push_back(start);
                comp_id[start] = cid;

                for (size_t head = 0; head < bfs_q.size(); ++head) {
                    int u = bfs_q[head];
                    comp.push_back(u);
                    int ux = u % N, uy = u / N;
                    for (int d = 0; d < 4; ++d) {
                        int vx = ux + DX[d];
                        int vy = uy + DY[d];
                        if (vx < 0 || vx >= N || vy < 0 || vy >= N) continue;
                        int v = vy * N + vx;
                        if (grid[v] == '?') {
                            if (in_cstar[v] && comp_id[v] == -1) {
                                comp_id[v] = cid;
                                bfs_q.push_back(v);
                            }
                        } else if (grid[v] != '.') {
                            if (!vis_b[v]) {
                                vis_b[v] = 1;
                                b_vis.push_back(v);
                            }
                        }
                    }
                }
            }

            if (comps.size() == 1) {
                out_cstar = 0;
                for (int v : b_vis) {
                    if (!has_known_pred(v)) {
                        int vx = v % N, vy = v / N;
                        bool has_outside = false, has_inside = false;
                        for (int d = 0; d < 4; ++d) {
                            int ux = vx + DX[d];
                            int uy = vy + DY[d];
                            if (ux < 0 || ux >= N || uy < 0 || uy >= N) continue;
                            int u = uy * N + ux;
                            if (grid[u] == '?') {
                                if (in_cstar[u]) has_inside = true;
                                else has_outside = true;
                            }
                        }
                        if (has_inside && !has_outside) out_cstar++;
                    }
                }
                for (int v : b_vis) vis_b[v] = 0;
                for (int u : cstar) comp_id[u] = -1;
                return;
            }

            int probe_u = -1;
            int best_probe_score = INT_MAX;

            for (int v : b_vis) {
                if (has_known_pred(v)) continue;
                int vx = v % N, vy = v / N;
                int lbls[4], u_cand[4], m = 0;
                for (int d = 0; d < 4; ++d) {
                    int ux = vx + DX[d];
                    int uy = vy + DY[d];
                    if (ux < 0 || ux >= N || uy < 0 || uy >= N) continue;
                    int u = uy * N + ux;
                    if (grid[u] == '?') {
                        lbls[m] = in_cstar[u] ? comp_id[u] : -1;
                        u_cand[m] = u;
                        ++m;
                    }
                }
                bool distinct = false;
                for (int i = 1; i < m; ++i) {
                    if (lbls[i] != lbls[0]) distinct = true;
                }
                if (distinct) {
                    for (int i = 0; i < m; ++i) {
                        int dist = abs((u_cand[i] % N) - cx) + abs((u_cand[i] / N) - cy);
                        int score = (lbls[i] == -1 ? 0 : 100000) + dist;
                        if (score < best_probe_score) {
                            best_probe_score = score;
                            probe_u = u_cand[i];
                        }
                    }
                }
            }

            if (probe_u != -1) {
                for (int v : b_vis) vis_b[v] = 0;
                for (int u : cstar) comp_id[u] = -1;
                move_to(probe_u % N, probe_u / N);
                continue;
            }

            int k = (int)comps.size();
            vector<int> balance(k, 0);
            vector<int> out_cnt(k, 0);

            for (int v : b_vis) {
                int w = next_cell(v);
                if (w != -1 && grid[w] == '?' && in_cstar[w]) {
                    balance[comp_id[w]]++;
                }
                if (!has_known_pred(v)) {
                    int vx = v % N, vy = v / N;
                    int lbl = -1;
                    for (int d = 0; d < 4; ++d) {
                        int ux = vx + DX[d];
                        int uy = vy + DY[d];
                        if (ux < 0 || ux >= N || uy < 0 || uy >= N) continue;
                        int u = uy * N + ux;
                        if (grid[u] == '?') {
                            lbl = in_cstar[u] ? comp_id[u] : -1;
                            break;
                        }
                    }
                    if (lbl >= 0) {
                        balance[lbl]--;
                        out_cnt[lbl]++;
                    }
                }
            }

            int chosen = 0;
            for (int c = 0; c < k; ++c) {
                if (balance[c] == 1) {
                    chosen = c;
                    break;
                }
            }

            for (int v : b_vis) vis_b[v] = 0;
            for (int u : cstar) {
                if (comp_id[u] != chosen) in_cstar[u] = 0;
                comp_id[u] = -1;
            }
            out_cstar = out_cnt[chosen];
            cstar = std::move(comps[chosen]);
            return;
        }
    };

    auto est_rem_cost = [](long long area, int w, int h) -> double {
        if (area <= 0) return 0.0;
        double dw = max(1, w), dh = max(1, h);
        double ew = min(dw, sqrt((double)area * dw / dh));
        double eh = min(dh, sqrt((double)area * dh / dw));
        return 2.0 * min(ew, eh) + 1.5 * max(ew, eh);
    };

    struct CutPlan {
        bool valid = false;
        bool is_vert = true;
        int line_coord = 0;
        int seg_a = 0;
        int seg_b = 0;
        int sweep_cost = INT_MAX;
        double total_score = 1e18;
    };

    auto choose_cut = [&]() -> CutPlan {
        int min_x = N, max_x = -1, min_y = N, max_y = -1;
        for (int u : cstar) {
            int x = u % N, y = u / N;
            min_x = min(min_x, x);
            max_x = max(max_x, x);
            min_y = min(min_y, y);
            max_y = max(max_y, y);
        }
        int W = max_x - min_x + 1;
        int H = max_y - min_y + 1;
        long long total_area = (long long)cstar.size();

        vector<int> cnt_col(W, 0), min_yc(W, N), max_yc(W, -1);
        vector<int> cnt_row(H, 0), min_xr(H, N), max_xr(H, -1);

        for (int u : cstar) {
            int x = u % N, y = u / N;
            int ix = x - min_x;
            int iy = y - min_y;
            cnt_col[ix]++;
            min_yc[ix] = min(min_yc[ix], y);
            max_yc[ix] = max(max_yc[ix], y);

            cnt_row[iy]++;
            min_xr[iy] = min(min_xr[iy], x);
            max_xr[iy] = max(max_xr[iy], x);
        }

        CutPlan best;

        if (W == 1) {
            best.valid = true;
            best.is_vert = true;
            best.line_coord = min_x;
            best.seg_a = min_yc[0];
            best.seg_b = max_yc[0];
            best.sweep_cost = abs(cx - min_x) + min(abs(cy - best.seg_a), abs(cy - best.seg_b)) + (best.seg_b - best.seg_a);
            best.total_score = best.sweep_cost;
            return best;
        }
        if (H == 1) {
            best.valid = true;
            best.is_vert = false;
            best.line_coord = min_y;
            best.seg_a = min_xr[0];
            best.seg_b = max_xr[0];
            best.sweep_cost = abs(cy - min_y) + min(abs(cx - best.seg_a), abs(cx - best.seg_b)) + (best.seg_b - best.seg_a);
            best.total_score = best.sweep_cost;
            return best;
        }

        vector<int> pref_min_y(W), pref_max_y(W), suff_min_y(W), suff_max_y(W);
        for (int i = 0; i < W; ++i) {
            pref_min_y[i] = (i == 0) ? min_yc[i] : min(pref_min_y[i - 1], min_yc[i]);
            pref_max_y[i] = (i == 0) ? max_yc[i] : max(pref_max_y[i - 1], max_yc[i]);
        }
        for (int i = W - 1; i >= 0; --i) {
            suff_min_y[i] = (i == W - 1) ? min_yc[i] : min(suff_min_y[i + 1], min_yc[i]);
            suff_max_y[i] = (i == W - 1) ? max_yc[i] : max(suff_max_y[i + 1], max_yc[i]);
        }

        long long left_area = 0;
        for (int ix = 0; ix < W; ++ix) {
            long long right_area = total_area - left_area - cnt_col[ix];
            if (cnt_col[ix] > 0 && (left_area > 0 || right_area > 0)) {
                int x0 = min_x + ix;
                int ya = min_yc[ix], yb = max_yc[ix];
                int cost = abs(cx - x0) + min(abs(cy - ya), abs(cy - yb)) + (yb - ya);
                int h1 = (ix > 0) ? (pref_max_y[ix - 1] - pref_min_y[ix - 1] + 1) : 1;
                int h2 = (ix + 1 < W) ? (suff_max_y[ix + 1] - suff_min_y[ix + 1] + 1) : 1;
                double r1 = est_rem_cost(left_area, ix, h1);
                double r2 = est_rem_cost(right_area, W - 1 - ix, h2);
                double sc = cost + max(r1, r2);
                if (sc < best.total_score) {
                    best = {true, true, x0, ya, yb, cost, sc};
                }
            }
            left_area += cnt_col[ix];
        }

        vector<int> pref_min_x(H), pref_max_x(H), suff_min_x(H), suff_max_x(H);
        for (int i = 0; i < H; ++i) {
            pref_min_x[i] = (i == 0) ? min_xr[i] : min(pref_min_x[i - 1], min_xr[i]);
            pref_max_x[i] = (i == 0) ? max_xr[i] : max(pref_max_x[i - 1], max_xr[i]);
        }
        for (int i = H - 1; i >= 0; --i) {
            suff_min_x[i] = (i == H - 1) ? min_xr[i] : min(suff_min_x[i + 1], min_xr[i]);
            suff_max_x[i] = (i == H - 1) ? max_xr[i] : max(suff_max_x[i + 1], max_xr[i]);
        }

        long long top_area = 0;
        for (int iy = 0; iy < H; ++iy) {
            long long bot_area = total_area - top_area - cnt_row[iy];
            if (cnt_row[iy] > 0 && (top_area > 0 || bot_area > 0)) {
                int y0 = min_y + iy;
                int xa = min_xr[iy], xb = max_xr[iy];
                int cost = abs(cy - y0) + min(abs(cx - xa), abs(cx - xb)) + (xb - xa);
                int w1 = (iy > 0) ? (pref_max_x[iy - 1] - pref_min_x[iy - 1] + 1) : 1;
                int w2 = (iy + 1 < H) ? (suff_max_x[iy + 1] - suff_min_x[iy + 1] + 1) : 1;
                double r1 = est_rem_cost(top_area, w1, iy);
                double r2 = est_rem_cost(bot_area, w2, H - 1 - iy);
                double sc = cost + max(r1, r2);
                if (sc < best.total_score) {
                    best = {true, false, y0, xa, xb, cost, sc};
                }
            }
            top_area += cnt_row[iy];
        }

        return best;
    };

    auto find_best_tail = [&]() -> int {
        vector<int> tails;
        for (int u : cstar) {
            int ux = u % N, uy = u / N;
            for (int d = 0; d < 4; ++d) {
                int vx = ux + DX[d];
                int vy = uy + DY[d];
                if (vx < 0 || vx >= N || vy < 0 || vy >= N) continue;
                int v = vy * N + vx;
                if (grid[v] != '?' && grid[v] != '.' && next_cell(v) == u) {
                    tails.push_back(v);
                }
            }
        }
        sort(tails.begin(), tails.end());
        tails.erase(unique(tails.begin(), tails.end()), tails.end());
        if (tails.empty()) return -1;

        if (tails.size() >= 2) {
            vector<int> non_root;
            for (int t : tails) {
                int cur_v = t;
                bool is_root = false;
                while (true) {
                    if (cur_v == center_idx) {
                        is_root = true;
                        break;
                    }
                    int vx = cur_v % N, vy = cur_v / N;
                    int prev_v = -1;
                    for (int d = 0; d < 4; ++d) {
                        int wx = vx + DX[d];
                        int wy = vy + DY[d];
                        if (wx < 0 || wx >= N || wy < 0 || wy >= N) continue;
                        int w = wy * N + wx;
                        if (grid[w] != '?' && grid[w] != '.' && next_cell(w) == cur_v) {
                            prev_v = w;
                            break;
                        }
                    }
                    if (prev_v == -1) break;
                    cur_v = prev_v;
                }
                if (!is_root) non_root.push_back(t);
            }
            if (!non_root.empty()) tails.swap(non_root);
        }

        int best_t = tails[0];
        int best_dist = abs((best_t % N) - cx) + abs((best_t / N) - cy);
        for (int t : tails) {
            int dist = abs((t % N) - cx) + abs((t / N) - cy);
            if (dist < best_dist) {
                best_dist = dist;
                best_t = t;
            }
        }
        return best_t;
    };

    bool first_iter = true;

    while (true) {
        refine_cstar();
        CutPlan plan = choose_cut();
        int est_cut = plan.valid ? plan.sweep_cost : (int)cstar.size();

        int tail = find_best_tail();
        if (tail != -1) {
            int tx = tail % N, ty = tail / N;
            int d_transit = abs(tx - cx) + abs(ty - cy);
            int budget = 0;
            if (first_iter) {
                budget = max(1, (int)(0.35 * n));
            } else if (out_cstar == 0 && (int)cstar.size() <= max(32, 2 * est_cut)) {
                budget = (int)cstar.size() + d_transit;
            } else if (d_transit + 4 <= (int)(0.25 * est_cut)) {
                budget = (int)(0.2 * est_cut);
            }

            first_iter = false;

            if (budget > 0) {
                move_to(tx, ty);
                int steps_left = max(1, budget - d_transit);
                while (steps_left > 0) {
                    int cur_idx = cy * N + cx;
                    int nxt = next_cell(cur_idx);
                    if (nxt == -1 || grid[nxt] != '?') break;
                    int d = dir_idx(grid[cur_idx]);
                    step_dir(d);
                    steps_left--;
                }
                refine_cstar();
                plan = choose_cut();
            }
        } else {
            first_iter = false;
        }

        if (!plan.valid) {
            int u = cstar[0];
            move_to(u % N, u / N);
            continue;
        }

        if (plan.is_vert) {
            int x0 = plan.line_coord;
            int ya = plan.seg_a, yb = plan.seg_b;
            if (abs(cy - ya) <= abs(cy - yb)) {
                move_to(x0, ya);
                move_to(x0, yb);
            } else {
                move_to(x0, yb);
                move_to(x0, ya);
            }
        } else {
            int y0 = plan.line_coord;
            int xa = plan.seg_a, xb = plan.seg_b;
            if (abs(cx - xa) <= abs(cx - xb)) {
                move_to(xa, y0);
                move_to(xb, y0);
            } else {
                move_to(xb, y0);
                move_to(xa, y0);
            }
        }
    }

    return 0;
}
