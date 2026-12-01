#include <bits/stdc++.h>
using namespace std;

using ll = long long;
constexpr ll MAX_SCORE = 1'000'000'000LL;

ll ask(int i, int j, int k) {
    cout << "? " << i << ' ' << j << ' ' << k << '\n' << flush;

    ll response;
    if (!(cin >> response) || response < 0) exit(0);
    return response;
}

ll floor_div(ll a, ll b) {
    ll q = a / b;
    if (a % b != 0 && ((a < 0) != (b < 0))) --q;
    return q;
}

ll ceil_div(ll a, ll b) {
    ll q = a / b;
    if (a % b != 0 && ((a < 0) == (b < 0))) ++q;
    return q;
}

struct Query {
    int a, b, c;
    ll answer;
};

bool solve_bootstrap(const vector<Query>& queries, vector<ll>& result) {
    constexpr int M = 5;

    vector<int> permutation = {0, 1, 2, 3, 4};
    set<vector<ll>> candidates;
    bool has_unresolved_candidate = false;

    do {
        int rank_of[M];
        for (int rank = 0; rank < M; ++rank)
            rank_of[permutation[rank]] = rank;

        vector<vector<pair<int, ll>>> graph(M);

        for (const Query& query : queries) {
            int low = min({
                rank_of[query.a],
                rank_of[query.b],
                rank_of[query.c]
            });
            int high = max({
                rank_of[query.a],
                rank_of[query.b],
                rank_of[query.c]
            });

            graph[low].push_back({high, query.answer});
            graph[high].push_back({low, query.answer});
        }

        vector<int> component(M, -1);
        vector<int> sign(M);
        vector<ll> offset(M);

        vector<char> fixed;
        vector<ll> fixed_parameter;

        int component_count = 0;
        bool feasible = true;

        for (int start = 0; start < M && feasible; ++start) {
            if (component[start] != -1) continue;

            int id = component_count++;
            fixed.push_back(false);
            fixed_parameter.push_back(0);

            component[start] = id;
            sign[start] = 1;
            offset[start] = 0;

            vector<int> stack = {start};

            while (!stack.empty() && feasible) {
                int u = stack.back();
                stack.pop_back();

                for (auto [v, sum] : graph[u]) {
                    if (component[v] == -1) {
                        component[v] = id;
                        sign[v] = -sign[u];
                        offset[v] = sum - offset[u];
                        stack.push_back(v);
                    } else {
                        int coefficient = sign[u] + sign[v];

                        if (coefficient == 0) {
                            if (offset[u] + offset[v] != sum) {
                                feasible = false;
                                break;
                            }
                        } else {
                            ll numerator = sum - offset[u] - offset[v];

                            if (numerator % coefficient != 0) {
                                feasible = false;
                                break;
                            }

                            ll parameter = numerator / coefficient;
                            int cid = component[u];

                            if (fixed[cid] &&
                                fixed_parameter[cid] != parameter) {
                                feasible = false;
                                break;
                            }

                            fixed[cid] = true;
                            fixed_parameter[cid] = parameter;
                        }
                    }
                }
            }
        }

        if (!feasible) continue;

        int free_components = 0;
        for (int id = 0; id < component_count; ++id)
            free_components += !fixed[id];

        if (free_components >= 2) {
            has_unresolved_candidate = true;
            continue;
        }

        ll coefficient[M], constant[M];

        for (int rank = 0; rank < M; ++rank) {
            int id = component[rank];

            if (fixed[id]) {
                coefficient[rank] = 0;
                constant[rank] =
                    static_cast<ll>(sign[rank]) * fixed_parameter[id]
                    + offset[rank];
            } else {
                coefficient[rank] = sign[rank];
                constant[rank] = offset[rank];
            }
        }

        ll lower = -4'000'000'000LL;
        ll upper = 4'000'000'000LL;
        bool valid = true;

        auto add_less_equal = [&](ll a, ll b) {
            if (a == 0) {
                if (b < 0) valid = false;
            } else if (a > 0) {
                upper = min(upper, floor_div(b, a));
            } else {
                lower = max(lower, ceil_div(-b, -a));
            }
        };

        for (int rank = 0; rank < M; ++rank) {
            add_less_equal(-coefficient[rank], constant[rank]);
            add_less_equal(
                coefficient[rank],
                MAX_SCORE - constant[rank]
            );
        }

        for (int rank = 0; rank + 1 < M; ++rank) {
            add_less_equal(
                coefficient[rank] - coefficient[rank + 1],
                constant[rank + 1] - constant[rank]
            );
        }

        if (!valid || lower > upper) continue;

        if (free_components == 1 && lower < upper) {
            has_unresolved_candidate = true;
            continue;
        }

        ll parameter = (free_components == 1 ? lower : 0);
        vector<ll> candidate(M);

        for (int rank = 0; rank < M; ++rank) {
            ll value =
                coefficient[rank] * parameter + constant[rank];
            candidate[permutation[rank]] = value;
        }

        candidates.insert(candidate);

    } while (next_permutation(permutation.begin(), permutation.end()));

    if (!candidates.empty()) result = *candidates.begin();

    return !has_unresolved_candidate && candidates.size() == 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> order(n);
    iota(order.begin(), order.end(), 1);

    uint64_t seed =
        chrono::steady_clock::now().time_since_epoch().count();
    seed ^= static_cast<uint64_t>(random_device{}()) << 32;
    seed ^= static_cast<uint64_t>(random_device{}());

    mt19937_64 rng(seed);
    shuffle(order.begin(), order.end(), rng);

    static constexpr int query_order[10][3] = {
        {0, 1, 2},
        {2, 3, 4},
        {1, 3, 4},
        {0, 2, 4},
        {0, 1, 3},
        {1, 2, 4},
        {0, 2, 3},
        {0, 3, 4},
        {1, 2, 3},
        {0, 1, 4}
    };

    vector<ll> bootstrap_values(5);
    vector<Query> bootstrap_queries;
    bool bootstrap_solved = false;

    ll first_answer = ask(order[0], order[1], order[2]);
    bootstrap_queries.push_back({0, 1, 2, first_answer});

    if (first_answer == 0 || first_answer == 2 * MAX_SCORE) {
        ll anchor = first_answer / 2;

        bootstrap_values[0] = anchor;
        bootstrap_values[1] = anchor;
        bootstrap_values[2] = anchor;

        ll combined = ask(order[2], order[3], order[4]);

        if (combined == 2 * anchor) {
            bootstrap_values[3] = anchor;
            bootstrap_values[4] = anchor;
        } else {
            ll value3 =
                ask(order[0], order[1], order[3]) - anchor;
            bootstrap_values[3] = value3;

            if (anchor == 0) {
                ll maximum = combined;
                if (value3 < maximum) {
                    bootstrap_values[4] = maximum;
                } else {
                    bootstrap_values[4] =
                        ask(order[0], order[1], order[4]) - anchor;
                }
            } else {
                ll minimum = combined - anchor;
                if (value3 > minimum) {
                    bootstrap_values[4] = minimum;
                } else {
                    bootstrap_values[4] =
                        ask(order[0], order[1], order[4]) - anchor;
                }
            }
        }

        bootstrap_solved = true;
    } else {
        bootstrap_solved =
            solve_bootstrap(bootstrap_queries, bootstrap_values);

        for (int q = 1; q < 10 && !bootstrap_solved; ++q) {
            int a = query_order[q][0];
            int b = query_order[q][1];
            int c = query_order[q][2];

            ll response = ask(order[a], order[b], order[c]);
            bootstrap_queries.push_back({a, b, c, response});

            bootstrap_solved =
                solve_bootstrap(bootstrap_queries, bootstrap_values);
        }
    }

    if (!bootstrap_solved) return 0;

    vector<ll> score(n + 1);
    for (int i = 0; i < 5; ++i)
        score[order[i]] = bootstrap_values[i];

    vector<int> processed;
    map<ll, int> first_with_score;

    int equal_a = -1;
    int equal_b = -1;

    auto add_processed = [&](int index) {
        processed.push_back(index);

        auto it = first_with_score.find(score[index]);
        if (it != first_with_score.end()) {
            if (equal_a == -1) {
                equal_a = it->second;
                equal_b = index;
            }
        } else {
            first_with_score[score[index]] = index;
        }
    };

    for (int i = 0; i < 5; ++i)
        add_processed(order[i]);

    for (int position = 5; position < n; ++position) {
        int current = order[position];

        if (equal_a != -1) {
            ll response = ask(equal_a, equal_b, current);
            score[current] = response - score[equal_a];
            add_processed(current);
            continue;
        }

        vector<int> sorted = processed;
        sort(sorted.begin(), sorted.end(), [&](int x, int y) {
            if (score[x] != score[y])
                return score[x] < score[y];
            return x < y;
        });

        int best = 0;
        for (int i = 1; i + 1 < static_cast<int>(sorted.size()); ++i) {
            ll current_gap =
                score[sorted[i + 1]] - score[sorted[i]];
            ll best_gap =
                score[sorted[best + 1]] - score[sorted[best]];

            if (current_gap < best_gap)
                best = i;
        }

        int lower_anchor = sorted[best];
        int upper_anchor = sorted[best + 1];

        ll anchor_sum =
            score[lower_anchor] + score[upper_anchor];
        ll response =
            ask(lower_anchor, upper_anchor, current);

        if (response < anchor_sum) {
            score[current] = response - score[upper_anchor];
        } else if (response > anchor_sum) {
            score[current] = response - score[lower_anchor];
        } else if (best + 2 < static_cast<int>(sorted.size())) {
            int outside = sorted[best + 2];
            ll second_response =
                ask(current, upper_anchor, outside);
            score[current] = second_response - score[outside];
        } else {
            int outside = sorted[best - 1];
            ll second_response =
                ask(outside, lower_anchor, current);
            score[current] = second_response - score[outside];
        }

        add_processed(current);
    }

    cout << '!';
    for (int i = 1; i <= n; ++i)
        cout << ' ' << score[i];
    cout << '\n' << flush;

    return 0;
}
