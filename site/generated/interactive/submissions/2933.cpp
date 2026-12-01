#include <bits/stdc++.h>
using namespace std;

int n;

vector<unordered_map<int, int>> edges;
vector<unordered_set<int>> labels;
vector<long long> label_lcm;
vector<char> state; // 0 = unprocessed, 1 = candidate, 2 = eliminated
vector<int> candidates;

[[noreturn]] void terminate_now() {
    exit(0);
}

int read_integer() {
    int value;
    if (scanf("%d", &value) != 1) terminate_now();
    if (value == -1) terminate_now();
    return value;
}

int query(int i, int j) {
    printf("? %d %d\n", i, j);
    fflush(stdout);

    int result = read_integer();
    if (result <= 0) terminate_now();
    return result;
}

[[noreturn]] void answer(int x, int y) {
    printf("! %d %d\n", x, y);
    fflush(stdout);

    read_integer();
    terminate_now();
}

long long capped_lcm(long long a, long long b) {
    long long value = a / std::gcd(a, b) * b;
    return min(value, static_cast<long long>(n) + 1);
}

void rebuild_candidates(int i, int j) {
    vector<int> next;
    next.reserve(candidates.size() + 2);

    for (int v : candidates) {
        if (state[v] == 1) next.push_back(v);
    }

    if (state[i] == 1 &&
        find(next.begin(), next.end(), i) == next.end()) {
        next.push_back(i);
    }

    if (state[j] == 1 &&
        find(next.begin(), next.end(), j) == next.end()) {
        next.push_back(j);
    }

    candidates.swap(next);
}

void process_query(int i, int j, int g) {
    bool eliminate_i = labels[i].count(g);
    bool eliminate_j = labels[j].count(g);

    if (!eliminate_i && g % label_lcm[j] != 0) {
        eliminate_i = true;
    }
    if (!eliminate_j && g % label_lcm[i] != 0) {
        eliminate_j = true;
    }

    bool use_i = edges[i].size() <= edges[j].size();
    const auto& smaller = use_i ? edges[i] : edges[j];
    const auto& larger = use_i ? edges[j] : edges[i];

    for (const auto& [v, first_label] : smaller) {
        if (v == i || v == j) continue;

        auto it = larger.find(v);
        if (it == larger.end()) continue;

        int label_iv = use_i ? first_label : it->second;
        int label_jv = use_i ? it->second : first_label;

        if (std::gcd(g, label_iv) != label_jv) {
            eliminate_i = true;
        }
        if (std::gcd(g, label_jv) != label_iv) {
            eliminate_j = true;
        }
    }

    vector<int> additionally_eliminated;

    for (int v : candidates) {
        if (v == i || v == j) continue;

        auto vi = edges[v].find(i);
        auto vj = edges[v].find(j);

        bool impossible = false;

        if (vi != edges[v].end() && vj != edges[v].end()) {
            impossible = (std::gcd(vi->second, vj->second) != g);
        } else if (vi != edges[v].end()) {
            impossible = (vi->second % g != 0);
        } else if (vj != edges[v].end()) {
            impossible = (vj->second % g != 0);
        }

        if (impossible) additionally_eliminated.push_back(v);
    }

    edges[i][j] = g;
    edges[j][i] = g;
    labels[i].insert(g);
    labels[j].insert(g);

    label_lcm[i] = capped_lcm(label_lcm[i], g);
    label_lcm[j] = capped_lcm(label_lcm[j], g);

    if (label_lcm[i] > n - 1LL) answer(i, i);
    if (label_lcm[j] > n - 1LL) answer(j, j);

    if (eliminate_i) state[i] = 2;
    if (eliminate_j) state[j] = 2;

    for (int v : additionally_eliminated) {
        state[v] = 2;
    }

    if (state[i] == 0) state[i] = 1;
    if (state[j] == 0) state[j] = 1;

    rebuild_candidates(i, j);
}

bool apply_free_elimination() {
    int size = static_cast<int>(candidates.size());

    for (int center_index = 0; center_index < size; ++center_index) {
        int center = candidates[center_index];

        for (int a_index = 0; a_index < size; ++a_index) {
            if (a_index == center_index) continue;

            int a = candidates[a_index];
            auto ca = edges[center].find(a);
            if (ca == edges[center].end()) continue;

            for (int b_index = a_index + 1; b_index < size; ++b_index) {
                if (b_index == center_index) continue;

                int b = candidates[b_index];
                auto cb = edges[center].find(b);
                if (cb == edges[center].end()) continue;

                int first = ca->second;
                int second = cb->second;
                int eliminated;

                if (first > second) {
                    eliminated = b;
                } else if (second > first) {
                    eliminated = a;
                } else {
                    eliminated = center;
                }

                state[eliminated] = 2;
                candidates.erase(
                    find(candidates.begin(), candidates.end(), eliminated)
                );
                return true;
            }
        }
    }

    return false;
}

int main() {
    n = read_integer();

    edges.assign(n + 1, {});
    labels.assign(n + 1, {});
    label_lcm.assign(n + 1, 1);
    state.assign(n + 1, 0);

    vector<int> order(n);
    iota(order.begin(), order.end(), 1);

    uint64_t seed =
        chrono::steady_clock::now().time_since_epoch().count();
    shuffle(order.begin(), order.end(), mt19937_64(seed));

    int next_vertex = 0;

    while (static_cast<int>(candidates.size()) + (n - next_vertex) > 2) {
        while (apply_free_elimination()) {}

        if (static_cast<int>(candidates.size()) + (n - next_vertex) <= 2) {
            break;
        }

        if (candidates.empty()) {
            int i = order[next_vertex++];
            int j = order[next_vertex++];

            int g = query(i, j);

            if (2LL * g > n - 1LL) {
                answer(i, j);
            }

            process_query(i, j, g);
            continue;
        }

        if (candidates.size() <= 2) {
            int chosen = candidates.front();

            for (int v : candidates) {
                if (label_lcm[v] > label_lcm[chosen]) {
                    chosen = v;
                }
            }

            int fresh = order[next_vertex++];
            int g = query(chosen, fresh);

            if (2LL * g > n - 1LL) {
                answer(chosen, fresh);
            }

            process_query(chosen, fresh, g);
            continue;
        }

        int query_i = -1;
        int query_j = -1;
        long long best_lcm = -1;

        for (int center : candidates) {
            bool has_neighbor = false;

            for (int v : candidates) {
                if (v != center && edges[center].count(v)) {
                    has_neighbor = true;
                    break;
                }
            }

            if (!has_neighbor) continue;

            for (int v : candidates) {
                if (v != center && !edges[center].count(v)) {
                    if (label_lcm[center] > best_lcm) {
                        best_lcm = label_lcm[center];
                        query_i = center;
                        query_j = v;
                    }
                    break;
                }
            }
        }

        if (query_i == -1) {
            for (int a = 0; a < static_cast<int>(candidates.size()); ++a) {
                for (int b = a + 1;
                     b < static_cast<int>(candidates.size()); ++b) {
                    if (!edges[candidates[a]].count(candidates[b])) {
                        query_i = candidates[a];
                        query_j = candidates[b];
                        break;
                    }
                }
                if (query_i != -1) break;
            }
        }

        if (query_i == -1) terminate_now();

        int g = query(query_i, query_j);

        if (2LL * g > n - 1LL) {
            answer(query_i, query_j);
        }

        process_query(query_i, query_j, g);
    }

    vector<int> result = candidates;

    while (next_vertex < n) {
        result.push_back(order[next_vertex++]);
    }

    if (result.empty()) terminate_now();
    if (result.size() == 1) answer(result[0], result[0]);

    answer(result[0], result[1]);
}
