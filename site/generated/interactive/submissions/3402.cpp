#include <bits/stdc++.h>
using namespace std;

// Moves: 0 = R, 1 = P, 2 = S
// beats(x) = (x + 1) % 3, loses_to(x) = (x + 2) % 3
// Player move m beats AI move a iff a == (m + 2) % 3.

static inline char move_to_char(int m) {
    return "RPS"[m];
}

struct History {
    vector<int> pm;  // player moves
    vector<int> res; // 1 = player won, 0 = ai won/tied
};

struct Strategy {
    int tier;
    double weight;
    int type;
    // type 0: Symmetric memory-1: init = p0, dW = p1, dT = p2, dL = p3
    // type 1: Frequency-based: mode = p0 (0=beat_max, 1=copy_max, 2=lose_max, 3=beat_min),
    //         tie_mode = p1 (0..5 static perms, 6=most_recent, 7=least_recent),
    //         init_override = p2 (-1 = use tie_mode, 0..2 = fixed round 1 move)
    // type 2: Periodic: period = p0, pattern encoded in p1 (base 3)
    // type 3: General memory-1 f(m_{t-1}): init = p0, f(0)=p1, f(1)=p2, f(2)=p3
    // type 4: Markov-1: tie_perm = p0 (0..5), fallback = p1 (0=static, 1=beat_last, 2=global_freq),
    //         init0 = p2, init1 = p3 (-1 = use fallback)
    // type 5: Sliding-window beat-max: window = p0, tie_perm = p1
    // type 6: Lag-2 reactive: shift = p0 (0=copy, 1=beat, 2=lose), init0 = p1, init1 = p2
    // type 7: K-loss-shift: k = p0, shift = p1 (1 or 2), init = p2, strict_win = p3
    int p0, p1, p2, p3;
};

static const int PERMS[6][3] = {
    {0, 1, 2}, {0, 2, 1}, {1, 0, 2},
    {1, 2, 0}, {2, 0, 1}, {2, 1, 0}
};

struct SimState {
    int last_ai = 0;
    int cnt[3] = {0, 0, 0};
    int last_seen[3] = {-1, -1, -1};
    int trans[3][3] = {{0}};
    int loss_streak = 0;
    int t = 0;
};

int predict_move(const Strategy& st, const SimState& ss, const vector<int>& pm) {
    int t = ss.t;
    if (st.type == 0) {
        if (t == 0) return st.p0;
        int prev_p = pm[t - 1];
        int prev_a = ss.last_ai;
        int delta;
        if (prev_a == (prev_p + 1) % 3) delta = st.p1;
        else if (prev_a == prev_p) delta = st.p2;
        else delta = st.p3;
        return (prev_a + delta) % 3;
    } else if (st.type == 1) {
        if (t == 0 && st.p2 != -1) return st.p2;
        int mode = st.p0;
        int tm = st.p1;
        int chosen = 0;
        bool find_min = (mode == 3);
        if (tm < 6) {
            chosen = PERMS[tm][0];
            for (int i = 1; i < 3; ++i) {
                int c = PERMS[tm][i];
                if (!find_min) {
                    if (ss.cnt[c] > ss.cnt[chosen]) chosen = c;
                } else {
                    if (ss.cnt[c] < ss.cnt[chosen]) chosen = c;
                }
            }
        } else if (tm == 6) {
            chosen = 0;
            for (int c = 1; c < 3; ++c) {
                bool better = !find_min ? (ss.cnt[c] > ss.cnt[chosen]) : (ss.cnt[c] < ss.cnt[chosen]);
                bool tied = (ss.cnt[c] == ss.cnt[chosen]);
                if (better || (tied && ss.last_seen[c] > ss.last_seen[chosen])) chosen = c;
            }
        } else {
            chosen = 0;
            for (int c = 1; c < 3; ++c) {
                bool better = !find_min ? (ss.cnt[c] > ss.cnt[chosen]) : (ss.cnt[c] < ss.cnt[chosen]);
                bool tied = (ss.cnt[c] == ss.cnt[chosen]);
                if (better || (tied && ss.last_seen[c] < ss.last_seen[chosen])) chosen = c;
            }
        }
        if (mode == 0 || mode == 3) return (chosen + 1) % 3;
        if (mode == 1) return chosen;
        return (chosen + 2) % 3;
    } else if (st.type == 2) {
        int idx = t % st.p0;
        int pat = st.p1;
        for (int i = 0; i < idx; ++i) pat /= 3;
        return pat % 3;
    } else if (st.type == 3) {
        if (t == 0) return st.p0;
        int prev_p = pm[t - 1];
        if (prev_p == 0) return st.p1;
        if (prev_p == 1) return st.p2;
        return st.p3;
    } else if (st.type == 4) {
        if (t == 0) return st.p2;
        if (t == 1 && st.p3 != -1) return st.p3;
        int prev_p = pm[t - 1];
        int perm = st.p0;
        int best = PERMS[perm][0];
        int maxv = ss.trans[prev_p][best];
        for (int i = 1; i < 3; ++i) {
            int c = PERMS[perm][i];
            if (ss.trans[prev_p][c] > maxv) {
                maxv = ss.trans[prev_p][c];
                best = c;
            }
        }
        if (maxv > 0) return (best + 1) % 3;
        if (st.p1 == 0) return (PERMS[perm][0] + 1) % 3;
        if (st.p1 == 1) return (prev_p + 1) % 3;
        int gb = PERMS[perm][0];
        for (int i = 1; i < 3; ++i) {
            int c = PERMS[perm][i];
            if (ss.cnt[c] > ss.cnt[gb]) gb = c;
        }
        return (gb + 1) % 3;
    } else if (st.type == 5) {
        int W = st.p0;
        int perm = st.p1;
        int wcnt[3] = {0, 0, 0};
        for (int i = max(0, t - W); i < t; ++i) wcnt[pm[i]]++;
        int best = PERMS[perm][0];
        for (int i = 1; i < 3; ++i) {
            int c = PERMS[perm][i];
            if (wcnt[c] > wcnt[best]) best = c;
        }
        return (best + 1) % 3;
    } else if (st.type == 6) {
        if (t == 0) return st.p1;
        if (t == 1) return st.p2;
        return (pm[t - 2] + st.p0) % 3;
    } else {
        if (t == 0) return st.p2;
        if (ss.loss_streak >= st.p0) return (ss.last_ai + st.p1) % 3;
        return ss.last_ai;
    }
}

void advance_state(const Strategy& st, SimState& ss, int pm_cur, int ai_cur, int prev_pm) {
    if (st.type == 4 && ss.t >= 1) {
        ss.trans[prev_pm][pm_cur]++;
    }
    if (st.type == 7) {
        bool lost = (pm_cur == (ai_cur + 1) % 3);
        bool tie = (pm_cur == ai_cur);
        if (lost || (st.p3 == 1 && tie)) {
            ss.loss_streak++;
        } else {
            ss.loss_streak = 0;
        }
        if (ss.loss_streak > st.p0) ss.loss_streak = 1;
    }
    ss.last_ai = ai_cur;
    ss.cnt[pm_cur]++;
    ss.last_seen[pm_cur] = ss.t;
    ss.t++;
}

struct ActiveHyp {
    int id;
    SimState state;
};

vector<Strategy> all_strats;

void build_strategies() {
    auto add = [&](int tier, double weight, int type, int p0, int p1, int p2, int p3) {
        all_strats.push_back({tier, weight, type, p0, p1, p2, p3});
    };

    // Tier 0: Family-weighted core classic RPS strategies
    auto tier0_weight = [](int dW, int dT, int dL) -> double {
        if (dW == 0 && dT == 0 && dL == 0) return 1.0 / 3.0;  // Constant
        if (dW == 1 && dT == 1 && dL == 1) return 1.0 / 6.0;  // Cyclic +1
        if (dW == 2 && dT == 2 && dL == 2) return 1.0 / 6.0;  // Cyclic -1
        if (dW == 2 && dT == 0 && dL == 1) return 1.0 / 3.0;  // Copy last
        if (dW == 0 && dT == 1 && dL == 2) return 1.0 / 3.0;  // Beat last
        if (dW == 1 && dT == 2 && dL == 0) return 1.0 / 3.0;  // Lose to last
        if (dW == 0 && dT == 0 && (dL == 1 || dL == 2)) return 1.0 / 12.0; // WSLS ai-stay
        if (dW == 0 && dT == 1 && dL == 1) return 1.0 / 12.0; // WSLS win-stay +1
        if (dW == 0 && dT == 2 && dL == 2) return 1.0 / 12.0; // WSLS win-stay -1
        return 0.0;
    };

    for (int dW = 0; dW < 3; ++dW)
        for (int dT = 0; dT < 3; ++dT)
            for (int dL = 0; dL < 3; ++dL) {
                double w = tier0_weight(dW, dT, dL);
                for (int init = 0; init < 3; ++init) {
                    if (w > 0.0) add(0, w, 0, init, dW, dT, dL);
                    else add(1, 1.0 / 51.0, 0, init, dW, dT, dL);
                }
            }

    // Beat player's most frequent move (6 static tie-breaks) -> Tier 0
    for (int perm = 0; perm < 6; ++perm) {
        add(0, 1.0 / 6.0, 1, 0, perm, -1, 0);
    }

    // Tier 1: Additional frequency variants, Period 2/3/6, Markov-1
    for (int perm = 0; perm < 6; ++perm) {
        for (int init = 0; init < 3; ++init) {
            if (init != (PERMS[perm][0] + 1) % 3)
                add(1, 1.0 / 12.0, 1, 0, perm, init, 0);
        }
        add(1, 1.0 / 6.0, 1, 1, perm, -1, 0);
        add(1, 1.0 / 6.0, 1, 2, perm, -1, 0);
        add(1, 1.0 / 6.0, 1, 3, perm, -1, 0);
    }
    for (int init = 0; init < 3; ++init) {
        add(1, 1.0 / 6.0, 1, 0, 6, init, 0);
        add(1, 1.0 / 6.0, 1, 0, 7, init, 0);
    }

    for (int a = 0; a < 3; ++a)
        for (int b = 0; b < 3; ++b)
            if (a != b)
                add(1, 1.0 / 6.0, 2, 2, a + 3 * b, 0, 0);

    for (int a = 0; a < 3; ++a)
        for (int b = 0; b < 3; ++b)
            for (int c = 0; c < 3; ++c) {
                if (a == b && b == c) continue;
                if (b == (a + 1) % 3 && c == (b + 1) % 3) continue;
                if (b == (a + 2) % 3 && c == (b + 2) % 3) continue;
                add(1, 1.0 / 18.0, 2, 3, a + 3 * b + 9 * c, 0, 0);
            }

    for (int start = 0; start < 3; ++start) {
        for (int dir : {1, 2}) {
            int s[6];
            for (int i = 0; i < 6; ++i) s[i] = (start + (i / 2) * dir) % 3;
            for (int rot = 0; rot < 2; ++rot) {
                int pat = 0, p3 = 1;
                for (int i = 0; i < 6; ++i) {
                    pat += s[(i + rot) % 6] * p3;
                    p3 *= 3;
                }
                add(1, 1.0 / 12.0, 2, 6, pat, 0, 0);
            }
        }
    }

    for (int perm = 0; perm < 6; ++perm) {
        for (int fb = 0; fb < 3; ++fb) {
            for (int init = 0; init < 3; ++init) {
                add(1, 1.0 / 54.0, 4, perm, fb, init, -1);
                add(1, 1.0 / 54.0, 4, perm, fb, init, init);
            }
        }
    }

    // Tier 2: General memory-1 f(m_{t-1}), sliding window freq, lag-2, K-loss-shift
    for (int f0 = 0; f0 < 3; ++f0)
        for (int f1 = 0; f1 < 3; ++f1)
            for (int f2 = 0; f2 < 3; ++f2) {
                if (f0 == f1 && f1 == f2) continue;
                if (f1 == (f0 + 1) % 3 && f2 == (f1 + 1) % 3) continue;
                for (int init = 0; init < 3; ++init)
                    add(2, 1.0 / 63.0, 3, init, f0, f1, f2);
            }

    for (int W : {3, 4, 5})
        for (int perm = 0; perm < 6; ++perm)
            add(2, 1.0 / 18.0, 5, W, perm, 0, 0);

    for (int sh = 0; sh < 3; ++sh)
        for (int i0 = 0; i0 < 3; ++i0)
            for (int i1 = 0; i1 < 3; ++i1)
                add(2, 1.0 / 27.0, 6, sh, i0, i1, 0);

    for (int k : {2, 3})
        for (int sh : {1, 2})
            for (int init = 0; init < 3; ++init)
                for (int sw : {0, 1})
                    add(2, 1.0 / 24.0, 7, k, sh, init, sw);
}

double eval_state(const vector<ActiveHyp>& hyps, vector<int>& pm, int streak, int depth) {
    if (streak >= 10) return 0.0;
    int n = (int)hyps.size();
    if (n == 0) return 15.0;
    if (n == 1) return (double)(10 - streak);

    double wsum[3] = {0.0, 0.0, 0.0};
    double wtot = 0.0;
    int cnt[3] = {0, 0, 0};
    vector<int> preds(n);
    for (int i = 0; i < n; ++i) {
        preds[i] = predict_move(all_strats[hyps[i].id], hyps[i].state, pm);
        cnt[preds[i]]++;
        double w = all_strats[hyps[i].id].weight;
        wsum[preds[i]] += w;
        wtot += w;
    }

    for (int a = 0; a < 3; ++a) {
        if (cnt[a] == n) {
            int m = (a + 1) % 3;
            vector<ActiveHyp> nxt = hyps;
            int prev_pm = pm.empty() ? 0 : pm.back();
            for (int i = 0; i < n; ++i) {
                advance_state(all_strats[nxt[i].id], nxt[i].state, m, a, prev_pm);
            }
            pm.push_back(m);
            double val = 1.0 + eval_state(nxt, pm, streak + 1, depth);
            pm.pop_back();
            return val;
        }
    }

    if (depth == 0) {
        int best_a = 0;
        if (wsum[1] > wsum[best_a]) best_a = 1;
        if (wsum[2] > wsum[best_a]) best_a = 2;
        double p = wsum[best_a] / wtot;
        double win_rem = (10.0 - (streak + 1)) + (cnt[best_a] > 1 ? 0.6 * log2((double)cnt[best_a]) : 0.0);
        double lose_rem = 10.0 + ((n - cnt[best_a]) > 1 ? 0.9 * log2((double)(n - cnt[best_a])) : 0.0);
        return 1.0 + p * win_rem + (1.0 - p) * lose_rem;
    }

    double best_val = 1e9;
    int prev_pm = pm.empty() ? 0 : pm.back();
    for (int m = 0; m < 3; ++m) {
        int beaten_a = (m + 2) % 3;
        if (cnt[beaten_a] == 0) continue;
        vector<ActiveHyp> w_set, l_set;
        w_set.reserve(cnt[beaten_a]);
        l_set.reserve(n - cnt[beaten_a]);
        for (int i = 0; i < n; ++i) {
            ActiveHyp h = hyps[i];
            advance_state(all_strats[h.id], h.state, m, preds[i], prev_pm);
            if (preds[i] == beaten_a) w_set.push_back(h);
            else l_set.push_back(h);
        }
        pm.push_back(m);
        double p = wsum[beaten_a] / wtot;
        double val = 1.0 + p * eval_state(w_set, pm, streak + 1, depth - 1)
                         + (1.0 - p) * eval_state(l_set, pm, 0, depth - 1);
        pm.pop_back();
        if (val < best_val) best_val = val;
    }
    return best_val;
}

int choose_move_from_hyps(const vector<ActiveHyp>& hyps, vector<int>& pm, int streak) {
    int n = (int)hyps.size();
    double wsum[3] = {0.0, 0.0, 0.0};
    double wtot = 0.0;
    int cnt[3] = {0, 0, 0};
    vector<int> preds(n);
    for (int i = 0; i < n; ++i) {
        preds[i] = predict_move(all_strats[hyps[i].id], hyps[i].state, pm);
        cnt[preds[i]]++;
        double w = all_strats[hyps[i].id].weight;
        wsum[preds[i]] += w;
        wtot += w;
    }
    for (int a = 0; a < 3; ++a) {
        if (cnt[a] == n) return (a + 1) % 3;
    }

    int depth = (n <= 16) ? 6 : (n <= 40 ? 5 : (n <= 120 ? 2 : 1));
    double best_val = 1e9;
    int best_m = 0;
    int prev_pm = pm.empty() ? 0 : pm.back();
    for (int m = 0; m < 3; ++m) {
        int beaten_a = (m + 2) % 3;
        if (cnt[beaten_a] == 0) continue;
        vector<ActiveHyp> w_set, l_set;
        w_set.reserve(cnt[beaten_a]);
        l_set.reserve(n - cnt[beaten_a]);
        for (int i = 0; i < n; ++i) {
            ActiveHyp h = hyps[i];
            advance_state(all_strats[h.id], h.state, m, preds[i], prev_pm);
            if (preds[i] == beaten_a) w_set.push_back(h);
            else l_set.push_back(h);
        }
        pm.push_back(m);
        double p = wsum[beaten_a] / wtot;
        double val = 1.0 + p * eval_state(w_set, pm, streak + 1, depth - 1)
                         + (1.0 - p) * eval_state(l_set, pm, 0, depth - 1);
        pm.pop_back();
        if (val < best_val) {
            best_val = val;
            best_m = m;
        }
    }
    return best_m;
}

int fallback_move(const History& hist) {
    int t = (int)hist.pm.size();
    for (int P = 1; P <= min(t, 30); ++P) {
        vector<int> mask(P, 7);
        bool ok = true;
        for (int i = 0; i < t; ++i) {
            int beaten_a = (hist.pm[i] + 2) % 3;
            int allowed = hist.res[i] ? (1 << beaten_a) : (7 ^ (1 << beaten_a));
            mask[i % P] &= allowed;
            if (mask[i % P] == 0) {
                ok = false;
                break;
            }
        }
        if (ok) {
            int msk = mask[t % P];
            for (int a = 0; a < 3; ++a) {
                if (msk & (1 << a)) return (a + 1) % 3;
            }
        }
    }
    for (int len = min(t, 4); len >= 1; --len) {
        int msk = 7;
        bool found = false;
        for (int i = t - 1 - len; i >= 0; --i) {
            bool match = true;
            for (int k = 0; k < len; ++k) {
                if (hist.pm[i + k] != hist.pm[t - len + k]) {
                    match = false;
                    break;
                }
            }
            if (match) {
                int beaten_a = (hist.pm[i + len] + 2) % 3;
                int allowed = hist.res[i + len] ? (1 << beaten_a) : (7 ^ (1 << beaten_a));
                if ((msk & allowed) != 0) {
                    msk &= allowed;
                    found = true;
                }
            }
        }
        if (found && msk != 7) {
            for (int a = 0; a < 3; ++a) {
                if (msk & (1 << a)) return (a + 1) % 3;
            }
        }
    }
    uint32_t h = (uint32_t)t * 2654435761u;
    return (int)((h >> 16) % 3);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    build_strategies();
    vector<ActiveHyp> active;
    active.reserve(all_strats.size());
    for (int i = 0; i < (int)all_strats.size(); ++i) {
        active.push_back({i, SimState()});
    }

    History hist;
    int streak = 0;

    while (streak < 10) {
        int min_tier = 1e9;
        for (const auto& h : active) {
            min_tier = min(min_tier, all_strats[h.id].tier);
        }

        int m = 0;
        if (min_tier < 1e8) {
            vector<ActiveHyp> tier_hyps;
            for (const auto& h : active) {
                if (all_strats[h.id].tier == min_tier) tier_hyps.push_back(h);
            }
            m = choose_move_from_hyps(tier_hyps, hist.pm, streak);
        } else {
            m = fallback_move(hist);
        }

        cout << move_to_char(m) << '\n';
        cout.flush();

        string resp;
        if (!(cin >> resp)) return 0;
        int won = -1;
        if (resp == "player") won = 1;
        else if (resp == "ai") won = 0;
        else return 0;

        if (won) streak++;
        else streak = 0;

        int prev_pm = hist.pm.empty() ? 0 : hist.pm.back();
        int beaten_a = (m + 2) % 3;

        vector<ActiveHyp> next_active;
        next_active.reserve(active.size());
        for (auto& h : active) {
            int pred = predict_move(all_strats[h.id], h.state, hist.pm);
            bool consistent = won ? (pred == beaten_a) : (pred != beaten_a);
            if (consistent) {
                advance_state(all_strats[h.id], h.state, m, pred, prev_pm);
                next_active.push_back(h);
            }
        }
        active.swap(next_active);

        hist.pm.push_back(m);
        hist.res.push_back(won);
    }

    return 0;
}
