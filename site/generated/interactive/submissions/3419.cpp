#include <bits/stdc++.h>
using namespace std;

static bool black[1005][1005];

struct WallInfo {
    int d = 0;
    int white_cnt = 0;
    int bx = -1;
    int by = -1;
};

// type: 0 = Left (x = coord < rx), 1 = Right (x = coord > rx),
//       2 = Bottom (y = coord < ry), 3 = Top (y = coord > ry)
WallInfo eval_wall(int type, int coord, int perp_lo, int perp_hi, int rx, int ry) {
    WallInfo info;
    if (type == 0) info.d = rx - coord;
    else if (type == 1) info.d = coord - rx;
    else if (type == 2) info.d = ry - coord;
    else info.d = coord - ry;

    if (info.d <= 0) return info;

    int best_dist = INT_MAX;
    int best_adj = -1;

    if (type == 0 || type == 1) {
        int lo = max(perp_lo, ry - info.d);
        int hi = min(perp_hi, ry + info.d);
        for (int y = lo; y <= hi; ++y) {
            if (!black[coord][y]) {
                ++info.white_cnt;
                int dist = abs(coord - rx) + abs(y - ry);
                int adj = (y - 1 >= perp_lo && black[coord][y - 1]) +
                          (y + 1 <= perp_hi && black[coord][y + 1]);
                if (dist < best_dist || (dist == best_dist && adj > best_adj)) {
                    best_dist = dist;
                    best_adj = adj;
                    info.bx = coord;
                    info.by = y;
                }
            }
        }
    } else {
        int lo = max(perp_lo, rx - info.d);
        int hi = min(perp_hi, rx + info.d);
        for (int x = lo; x <= hi; ++x) {
            if (!black[x][coord]) {
                ++info.white_cnt;
                int dist = abs(x - rx) + abs(coord - ry);
                int adj = (x - 1 >= perp_lo && black[x - 1][coord]) +
                          (x + 1 <= perp_hi && black[x + 1][coord]);
                if (dist < best_dist || (dist == best_dist && adj > best_adj)) {
                    best_dist = dist;
                    best_adj = adj;
                    info.bx = x;
                    info.by = coord;
                }
            }
        }
    }
    return info;
}

pair<int, pair<int, int>> solve_exact(int x1, int x2, int y1, int y2, int rx, int ry, bool escape_is_loss) {
    int W = x2 - x1 + 1;
    int H = y2 - y1 + 1;
    int N = W * H;
    vector<pair<int, int>> free_cells;
    vector<int> fidx(N, -1);
    for (int y = y1; y <= y2; ++y) {
        for (int x = x1; x <= x2; ++x) {
            int id = (y - y1) * W + (x - x1);
            if (!black[x][y]) {
                fidx[id] = (int)free_cells.size();
                free_cells.push_back({x, y});
            }
        }
    }
    int F = (int)free_cells.size();
    int start_pos = (ry - y1) * W + (rx - x1);
    const uint8_t INF = 250;
    vector<uint8_t> memo((1 << F) * N, 255);

    auto is_black = [&](int mask, int id) -> bool {
        int fi = fidx[id];
        return fi == -1 || ((mask >> fi) & 1);
    };

    int root_best_c = 0;

    auto dfs = [&](auto& self, int mask, int pos, bool is_root) -> uint8_t {
        uint8_t& res = memo[mask * N + pos];
        if (!is_root && res != 255) return res;

        uint8_t best = INF;
        int px = pos % W;
        int py = pos / W;

        for (int c = 0; c < F; ++c) {
            if ((mask >> c) & 1) continue;
            int nmask = mask | (1 << c);
            uint8_t worst = 0;

            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    int nx = px + dx;
                    int ny = py + dy;
                    if (nx < 0 || nx >= W || ny < 0 || ny >= H) {
                        if (escape_is_loss && (x1 + nx >= 1) && (y1 + ny >= 1)) {
                            worst = INF;
                            break;
                        }
                        continue;
                    }
                    int npos = ny * W + nx;
                    if (is_black(nmask, npos)) continue;
                    uint8_t val = self(self, nmask, npos, false);
                    if (val > worst) worst = val;
                    if (worst >= INF || (best < INF && worst + 1 >= best)) break;
                }
                if (worst >= INF || (best < INF && worst + 1 >= best)) break;
            }

            if (worst < INF && worst + 1 < best) {
                best = worst + 1;
                if (is_root) root_best_c = c;
                if (best == 1) break;
            }
        }
        if (!is_root) res = best;
        return best;
    };

    uint8_t val = dfs(dfs, 0, start_pos, true);
    if (val >= INF) return {INF, {-1, -1}};
    return {val, free_cells[root_best_c]};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    for (int i = 0; i <= 1004; ++i) {
        black[0][i] = true;
        black[i][0] = true;
    }

    int sx, sy;
    if (!(cin >> sx >> sy)) return 0;
    if (sx <= 0 || sy <= 0) return 0;

    int rx = sx, ry = sy;

    bool use_early_exact = false;
    if (sx <= 4 && sy <= 4) {
        auto res = solve_exact(1, 4, 1, 4, rx, ry, true);
        if (res.first < 250) {
            use_early_exact = true;
        }
    }

    int W0 = min(999, 2 * sx + sy + 3);
    int H0 = min(999, sx + 2 * sy + 3);

    int xmin = 1, xmax = W0 - 1;
    int ymin = 1, ymax = H0 - 1;
    bool phase1 = true;

    // In-progress bisecting wall: type in {0,1,2,3}, or -1 if none
    int b_type = -1;
    int b_coord = -1;

    while (true) {
        int mx = -1, my = -1;

        if (use_early_exact) {
            auto res = solve_exact(1, 4, 1, 4, rx, ry, true);
            mx = res.second.first;
            my = res.second.second;
        } else if (phase1) {
            WallInfo r_info = eval_wall(1, xmax + 1, ymin, ymax, rx, ry);
            WallInfo t_info = eval_wall(3, ymax + 1, xmin, xmax, rx, ry);
            int mr = r_info.d - r_info.white_cnt;
            int mt = t_info.d - t_info.white_cnt;
            if (mr >= 1 && mt >= 1) {
                phase1 = false;
            } else {
                bool pick_r = false;
                if (mr < 1 && mt >= 1) pick_r = true;
                else if (mt < 1 && mr >= 1) pick_r = false;
                else pick_r = (mr <= mt);

                if (pick_r && r_info.bx != -1) {
                    mx = r_info.bx;
                    my = r_info.by;
                } else if (t_info.bx != -1) {
                    mx = t_info.bx;
                    my = t_info.by;
                }
            }
        }

        if (!use_early_exact && !phase1 && mx == -1) {
            int wbox = xmax - xmin + 1;
            int hbox = ymax - ymin + 1;

            if (wbox * hbox <= 16) {
                // Ensure all 4 boundary walls are completely sealed before exact DP
                int best_dist = INT_MAX;
                if (xmin - 1 >= 1) {
                    for (int y = ymin; y <= ymax; ++y) {
                        if (!black[xmin - 1][y]) {
                            int dist = abs((xmin - 1) - rx) + abs(y - ry);
                            if (dist < best_dist) { best_dist = dist; mx = xmin - 1; my = y; }
                        }
                    }
                }
                if (xmax + 1 <= 1000) {
                    for (int y = ymin; y <= ymax; ++y) {
                        if (!black[xmax + 1][y]) {
                            int dist = abs((xmax + 1) - rx) + abs(y - ry);
                            if (dist < best_dist) { best_dist = dist; mx = xmax + 1; my = y; }
                        }
                    }
                }
                if (ymin - 1 >= 1) {
                    for (int x = xmin; x <= xmax; ++x) {
                        if (!black[x][ymin - 1]) {
                            int dist = abs(x - rx) + abs((ymin - 1) - ry);
                            if (dist < best_dist) { best_dist = dist; mx = x; my = ymin - 1; }
                        }
                    }
                }
                if (ymax + 1 <= 1000) {
                    for (int x = xmin; x <= xmax; ++x) {
                        if (!black[x][ymax + 1]) {
                            int dist = abs(x - rx) + abs((ymax + 1) - ry);
                            if (dist < best_dist) { best_dist = dist; mx = x; my = ymax + 1; }
                        }
                    }
                }

                if (mx == -1) {
                    auto res = solve_exact(xmin, xmax, ymin, ymax, rx, ry, false);
                    mx = res.second.first;
                    my = res.second.second;
                }
            } else {
                // Phase 2: Maintain active walls first, then bisect
                WallInfo walls[4] = {
                    eval_wall(0, xmin - 1, ymin, ymax, rx, ry),
                    eval_wall(1, xmax + 1, ymin, ymax, rx, ry),
                    eval_wall(2, ymin - 1, xmin, xmax, rx, ry),
                    eval_wall(3, ymax + 1, xmin, xmax, rx, ry)
                };

                int urgent_idx = -1;
                int urgent_m = 2;
                int urgent_d = INT_MAX;
                for (int i = 0; i < 4; ++i) {
                    if (walls[i].white_cnt == 0 || walls[i].bx == -1) continue;
                    int m = walls[i].d - walls[i].white_cnt;
                    if (m <= 1) {
                        if (m < urgent_m || (m == urgent_m && walls[i].d < urgent_d)) {
                            urgent_m = m;
                            urgent_d = walls[i].d;
                            urgent_idx = i;
                        }
                    }
                }

                if (urgent_idx != -1) {
                    mx = walls[urgent_idx].bx;
                    my = walls[urgent_idx].by;
                } else {
                    // Check if current bisecting wall is valid and whether it promoted or was crossed
                    if (b_type != -1) {
                        bool crossed = false;
                        if (b_type == 0 && (rx <= b_coord || b_coord < xmin)) crossed = true;
                        if (b_type == 1 && (rx >= b_coord || b_coord > xmax)) crossed = true;
                        if (b_type == 2 && (ry <= b_coord || b_coord < ymin)) crossed = true;
                        if (b_type == 3 && (ry >= b_coord || b_coord > ymax)) crossed = true;
                        if (crossed) {
                            b_type = -1;
                        } else {
                            int plo = (b_type <= 1) ? ymin : xmin;
                            int phi = (b_type <= 1) ? ymax : xmax;
                            WallInfo binfo = eval_wall(b_type, b_coord, plo, phi, rx, ry);
                            if (binfo.d >= 1 && binfo.d - binfo.white_cnt >= 1) {
                                // Promote bisecting wall!
                                if (b_type == 0) xmin = b_coord + 1;
                                else if (b_type == 1) xmax = b_coord - 1;
                                else if (b_type == 2) ymin = b_coord + 1;
                                else if (b_type == 3) ymax = b_coord - 1;
                                b_type = -1;
                            }
                        }
                    }

                    // Re-check if box is now small enough for Phase 3
                    if ((xmax - xmin + 1) * (ymax - ymin + 1) <= 16) {
                        continue;
                    }

                    if (b_type == -1) {
                        wbox = xmax - xmin + 1;
                        hbox = ymax - ymin + 1;
                        if (wbox >= hbox) {
                            int left_w = rx - xmin;
                            int right_w = xmax - rx;
                            if (left_w <= right_w && rx + 1 <= xmax) {
                                b_type = 1;
                                b_coord = rx + 1;
                            } else if (rx - 1 >= xmin) {
                                b_type = 0;
                                b_coord = rx - 1;
                            } else {
                                b_type = 1;
                                b_coord = rx + 1;
                            }
                        } else {
                            int bot_h = ry - ymin;
                            int top_h = ymax - ry;
                            if (bot_h <= top_h && ry + 1 <= ymax) {
                                b_type = 3;
                                b_coord = ry + 1;
                            } else if (ry - 1 >= ymin) {
                                b_type = 2;
                                b_coord = ry - 1;
                            } else {
                                b_type = 3;
                                b_coord = ry + 1;
                            }
                        }
                    }

                    int plo = (b_type <= 1) ? ymin : xmin;
                    int phi = (b_type <= 1) ? ymax : xmax;
                    WallInfo binfo = eval_wall(b_type, b_coord, plo, phi, rx, ry);
                    if (binfo.bx != -1) {
                        mx = binfo.bx;
                        my = binfo.by;
                    }
                }
            }
        }

        if (mx < 1 || mx > 1000 || my < 1 || my > 1000 || black[mx][my]) {
            mx = rx;
            my = ry;
        }

        black[mx][my] = true;
        cout << mx << ' ' << my << '\n' << flush;

        int nx, ny;
        if (!(cin >> nx >> ny)) return 0;
        if (nx <= 0 || ny <= 0) return 0;
        rx = nx;
        ry = ny;
    }

    return 0;
}
