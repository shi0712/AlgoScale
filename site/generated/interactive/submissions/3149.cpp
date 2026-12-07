#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using Code = vector<vector<int>>;

static void stop_program() {
    exit(0);
}

static ll ask_one(const vector<int>& nodes, bool minus_one_possible) {
    cout << "? 1 " << nodes.size();
    for (int v : nodes) cout << ' ' << v;
    cout << endl;
    if (!cout) stop_program();

    ll x;
    if (!(cin >> x)) stop_program();
    if (x == -1 && !minus_one_possible) stop_program();
    return x;
}

static void toggle_vertex(int v) {
    cout << "? 2 " << v << endl;
    if (!cout) stop_program();
}

static vector<int> make_weights(int cnt) {
    vector<int> w(cnt);
    for (int i = 0; i < cnt; i++) w[i] = (1 << i);
    return w;
}

static bool decode_signed(ll target, const vector<int>& w, vector<int>& result) {
    int cnt = (int)w.size();
    int total = (1 << cnt);
    for (int mask = 0; mask < total; mask++) {
        ll sum = 0;
        for (int i = 0; i < cnt; i++) {
            if ((mask >> i) & 1) sum += w[i];
            else sum -= w[i];
        }
        if (sum == target) {
            result.assign(cnt, -1);
            for (int i = 0; i < cnt; i++) {
                if ((mask >> i) & 1) result[i] = 1;
            }
            return true;
        }
    }
    return false;
}

static bool decode_subset(ll target, const vector<int>& w, vector<int>& result) {
    int cnt = (int)w.size();
    int total = (1 << cnt);
    for (int mask = 0; mask < total; mask++) {
        ll sum = 0;
        for (int i = 0; i < cnt; i++) {
            if ((mask >> i) & 1) sum += w[i];
        }
        if (sum == target) {
            result.assign(cnt, 0);
            for (int i = 0; i < cnt; i++) {
                if ((mask >> i) & 1) result[i] = 1;
            }
            return true;
        }
    }
    return false;
}

static bool code_structurally_valid(const Code& code, int n) {
    if (code.empty()) return false;
    int d = (int)code[0].size();
    vector<ll> sums(d, 0);
    set<ll> keys;

    for (const auto& v : code) {
        ll key = 0;
        for (int x : v) {
            if (x < 0 || x >= 16) return false;
            key = key * 16 + x;
            sums[0] += 0;
        }
        for (int j = 0; j < d; j++) sums[j] += v[j];
        if (!keys.insert(key).second) return false;
    }

    for (int j = 0; j < d; j++) {
        if (sums[j] > n) return false;
    }
    return true;
}

static bool fix_code_parity(Code& code, int n) {
    int d = (int)code[0].size();

    for (int j = 0; j < d; j++) {
        ll sum = 0;
        for (const auto& v : code) sum += v[j];
        if (sum % 2 == 0) continue;

        bool changed = false;
        for (int i = 0; i < (int)code.size(); i++) {
            code[i][j]++;
            if (code_structurally_valid(code, n)) {
                changed = true;
                break;
            }
            code[i][j]--;
        }
        if (!changed) return false;
    }

    if (!code_structurally_valid(code, n)) return false;
    for (int j = 0; j < d; j++) {
        ll sum = 0;
        for (const auto& v : code) sum += v[j];
        if (sum % 2 != 0) return false;
    }
    return true;
}

static Code make_code_six(int m, int n) {
    const int D = 6;
    vector<vector<array<int, D>>> bucket(8);
    array<int, D> current{};
    int target = 0;

    function<void(int, int)> generate = [&](int pos, int remaining) {
        if (pos == D - 1) {
            current[pos] = remaining;
            bucket[target].push_back(current);
            return;
        }
        for (int x = 0; x <= remaining; x++) {
            current[pos] = x;
            generate(pos + 1, remaining - x);
        }
    };

    for (int s = 0; s <= 7; s++) {
        target = s;
        generate(0, s);
    }

    vector<array<int, D>> chosen;
    array<ll, D> sums{};

    for (int s = 0; s <= 7 && (int)chosen.size() < m; s++) {
        auto& candidates = bucket[s];
        while (!candidates.empty() && (int)chosen.size() < m) {
            int best = -1;
            ll best_max = LLONG_MAX;
            ll best_square = LLONG_MAX;

            for (int i = 0; i < (int)candidates.size(); i++) {
                ll mx = 0;
                ll square = 0;
                for (int j = 0; j < D; j++) {
                    ll z = sums[j] + candidates[i][j];
                    mx = max(mx, z);
                    square += z * z;
                }
                if (mx < best_max || (mx == best_max && square < best_square)) {
                    best = i;
                    best_max = mx;
                    best_square = square;
                }
            }

            chosen.push_back(candidates[best]);
            for (int j = 0; j < D; j++) sums[j] += candidates[best][j];
            candidates[best] = candidates.back();
            candidates.pop_back();
        }
    }

    if ((int)chosen.size() < m) return Code();

    Code code(m, vector<int>(D));
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < D; j++) code[i][j] = chosen[i][j];
    }

    if (!fix_code_parity(code, n)) return Code();
    return code;
}

static Code make_code_ternary(int m, int n) {
    int d = 0;
    ll power = 1;
    while (power < m) {
        power *= 3;
        d++;
    }

    Code code(m, vector<int>(d));
    for (int i = 0; i < m; i++) {
        int x = i;
        for (int j = 0; j < d; j++) {
            code[i][j] = x % 3;
            x /= 3;
        }
    }

    if (!fix_code_parity(code, n)) return Code();
    return code;
}

static Code make_code_binary(int m, int n) {
    int d = 0;
    while ((1LL << d) < m) d++;

    Code code(m, vector<int>(d));
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < d; j++) {
            code[i][j] = (i >> j) & 1;
        }
    }

    if (!fix_code_parity(code, n)) return Code();
    return code;
}

static Code make_code(int m, int n) {
    if (m <= 1) return Code();

    Code code = make_code_six(m, n);
    if (!code.empty()) return code;

    code = make_code_ternary(m, n);
    if (!code.empty()) return code;

    code = make_code_binary(m, n);
    return code;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    for (int i = 0; i < n - 1; i++) {
        int u, v;
        if (!(cin >> u >> v)) return 0;
    }

    vector<int> leaves;
    for (int v = 2; v <= n; v++) leaves.push_back(v);

    int first_count = 0;
    while ((1LL << (first_count + 1)) + 1 <= n) first_count++;

    int max_group = 0;
    while ((1LL << (max_group + 1)) - 1 <= n) max_group++;

    vector<int> path_value(n + 1, 0);

    vector<int> first_query;
    first_query.push_back(1);
    first_query.push_back(1);
    vector<int> first_weights = make_weights(first_count);
    for (int i = 0; i < first_count; i++) {
        for (int t = 0; t < first_weights[i]; t++) {
            first_query.push_back(leaves[i]);
        }
    }

    ll first_response = ask_one(first_query, first_count > 0);

    bool root_is_one = false;
    int base_value = 0;
    bool decoded = false;
    vector<int> signs;
    vector<int> bits;

    ll first_sum = 0;
    for (int w : first_weights) first_sum += w;

    for (int candidate : {1, -1}) {
        ll residual = first_response - 1LL * candidate * (first_sum + 2);
        if (decode_signed(residual, first_weights, signs)) {
            root_is_one = true;
            base_value = candidate;
            for (int i = 0; i < first_count; i++) {
                path_value[leaves[i]] = base_value + signs[i];
            }
            decoded = true;
            break;
        }
    }

    if (!decoded) {
        if (decode_signed(first_response, first_weights, signs)) {
            base_value = 0;
            for (int i = 0; i < first_count; i++) {
                path_value[leaves[i]] = signs[i];
            }
            decoded = true;
        }
    }

    if (!decoded) {
        ll residual = first_response - (4 + first_sum);
        if (residual >= 0 && residual % 2 == 0 &&
            decode_subset(residual / 2, first_weights, bits)) {
            base_value = 2;
            for (int i = 0; i < first_count; i++) {
                path_value[leaves[i]] = 1 + 2 * bits[i];
            }
            decoded = true;
        }
    }

    if (!decoded) {
        ll residual = first_response + 4 + first_sum;
        if (residual <= 0 && residual % 2 == 0 &&
            decode_subset(-residual / 2, first_weights, bits)) {
            base_value = -2;
            for (int i = 0; i < first_count; i++) {
                path_value[leaves[i]] = -1 - 2 * bits[i];
            }
            decoded = true;
        }
    }

    if (!decoded) stop_program();

    int position = first_count;
    while (position < (int)leaves.size()) {
        int count = min(max_group, (int)leaves.size() - position);
        vector<int> weights = make_weights(count);
        vector<int> query;

        for (int i = 0; i < count; i++) {
            for (int t = 0; t < weights[i]; t++) {
                query.push_back(leaves[position + i]);
            }
        }

        ll response = ask_one(query, !root_is_one);
        ll sum_weights = 0;
        for (int w : weights) sum_weights += w;

        bool ok = false;
        if (root_is_one) {
            ll residual = response - 1LL * base_value * sum_weights;
            if (decode_signed(residual, weights, signs)) {
                for (int i = 0; i < count; i++) {
                    path_value[leaves[position + i]] = base_value + signs[i];
                }
                ok = true;
            }
        } else if (base_value == 0) {
            if (decode_signed(response, weights, signs)) {
                for (int i = 0; i < count; i++) {
                    path_value[leaves[position + i]] = signs[i];
                }
                ok = true;
            }
        } else if (base_value == 2) {
            ll residual = response - sum_weights;
            if (residual >= 0 && residual % 2 == 0 &&
                decode_subset(residual / 2, weights, bits)) {
                for (int i = 0; i < count; i++) {
                    path_value[leaves[position + i]] = 1 + 2 * bits[i];
                }
                ok = true;
            }
        } else {
            ll residual = response + sum_weights;
            if (residual <= 0 && residual % 2 == 0 &&
                decode_subset(-residual / 2, weights, bits)) {
                for (int i = 0; i < count; i++) {
                    path_value[leaves[position + i]] = -1 - 2 * bits[i];
                }
                ok = true;
            }
        }

        if (!ok) stop_program();
        position += count;
    }

    vector<int> answer(n + 1, 1);
    int root = 1;
    bool toggled_one = false;

    if (root_is_one) {
        answer[1] = base_value;
        for (int v : leaves) answer[v] = path_value[v] - base_value;
    } else {
        vector<int> candidates;
        for (int v : leaves) {
            if (base_value == 0 ||
                (base_value == 2 && path_value[v] == 1) ||
                (base_value == -2 && path_value[v] == -1)) {
                candidates.push_back(v);
            }
        }

        if (candidates.empty()) stop_program();

        if (candidates.size() == 1) {
            root = candidates[0];
        } else {
            toggle_vertex(1);
            toggled_one = true;

            Code code = make_code((int)candidates.size(), n);
            if (code.empty()) stop_program();

            int dimensions = (int)code[0].size();
            vector<ll> totals(dimensions, 0);
            vector<ll> observed(dimensions, 0);
            vector<int> active;

            for (int j = 0; j < dimensions; j++) {
                vector<int> query;
                ll base = 0;
                ll total = 0;

                for (int i = 0; i < (int)candidates.size(); i++) {
                    int multiplicity = code[i][j];
                    if (multiplicity <= 0) continue;
                    total += multiplicity;
                    base += 1LL * multiplicity * path_value[candidates[i]];
                    query.insert(query.end(), multiplicity, candidates[i]);
                }

                if (total == 0) continue;

                ll response = ask_one(query, false);
                ll difference = response - base;
                if (difference < 0) difference = -difference;
                if (difference % 2 != 0) stop_program();

                totals[j] = total;
                observed[j] = difference / 2;
                active.push_back(j);
            }

            root = -1;
            for (int i = 0; i < (int)candidates.size(); i++) {
                bool matches = true;
                for (int j : active) {
                    if (observed[j] != totals[j] - code[i][j]) {
                        matches = false;
                        break;
                    }
                }
                if (matches) {
                    root = candidates[i];
                    break;
                }
            }

            if (root == -1) stop_program();
        }

        if (base_value == 0) {
            answer[1] = toggled_one ? path_value[root] : -path_value[root];
            for (int v : leaves) answer[v] = path_value[v];
        } else if (base_value == 2) {
            answer[1] = toggled_one ? -1 : 1;
            for (int v : leaves) {
                if (path_value[v] == 3) {
                    answer[v] = 1;
                } else {
                    answer[v] = (v == root ? 1 : -1);
                }
            }
        } else {
            answer[1] = toggled_one ? 1 : -1;
            for (int v : leaves) {
                if (path_value[v] == -3) {
                    answer[v] = -1;
                } else {
                    answer[v] = (v == root ? -1 : 1);
                }
            }
        }
    }

    cout << "!";
    for (int v = 1; v <= n; v++) cout << ' ' << answer[v];
    cout << endl;
    return 0;
}
