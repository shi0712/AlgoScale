#include <bits/stdc++.h>
using namespace std;

static vector<vector<int8_t>> comparison_cache;

[[noreturn]] static void terminate_program() {
    cout.flush();
    exit(0);
}

static long long read_response() {
    long long response;
    if (!(cin >> response) || response == -1) {
        terminate_program();
    }
    return response;
}

static bool ask_less(int i, int j) {
    int8_t &cached = comparison_cache[i][j];
    if (cached != -1) {
        return cached == 1;
    }

    cout << "? " << i << ' ' << j << '\n';
    cout.flush();

    bool result = (read_response() == 1);
    cached = result ? 1 : 0;

    if (result) {
        comparison_cache[j][i] = 0;
    }
    return result;
}

static int ask_add(int i, int j) {
    cout << "+ " << i << ' ' << j << '\n';
    cout.flush();
    return static_cast<int>(read_response());
}

static vector<int> merge_sorted(vector<int> a, vector<int> b) {
    if (comparison_cache[b.front()][a.back()] == 0) {
        a.insert(a.end(), b.begin(), b.end());
        return a;
    }

    if (comparison_cache[a.front()][b.back()] == 0) {
        b.insert(b.end(), a.begin(), a.end());
        return b;
    }

    vector<int> result;
    result.reserve(a.size() + b.size());

    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (ask_less(b[j], a[i])) {
            result.push_back(b[j++]);
        } else {
            result.push_back(a[i++]);
        }
    }

    result.insert(result.end(), a.begin() + i, a.end());
    result.insert(result.end(), b.begin() + j, b.end());
    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) {
        return 0;
    }

    comparison_cache.assign(2 * N + 5,
                            vector<int8_t>(2 * N + 5, -1));

    if (N == 1) {
        cout << "!\n";
        cout.flush();
        return 0;
    }

    if (N == 2) {
        ask_add(1, 2);
        cout << "!\n";
        cout.flush();
        return 0;
    }

    if (N == 3) {
        int minimum_label, maximum_label;

        if (ask_less(1, 2)) {
            if (ask_less(3, 1)) {
                minimum_label = 3;
                maximum_label = 2;
            } else {
                minimum_label = 1;
                maximum_label = ask_less(2, 3) ? 3 : 2;
            }
        } else {
            if (ask_less(1, 3)) {
                minimum_label = 2;
                maximum_label = 3;
            } else {
                maximum_label = 1;
                minimum_label = ask_less(3, 2) ? 3 : 2;
            }
        }

        int remaining_label = 6 - minimum_label - maximum_label;
        int sum_label = ask_add(minimum_label, maximum_label);
        ask_add(remaining_label, sum_label);

        cout << "!\n";
        cout.flush();
        return 0;
    }

    multimap<int, vector<int>> runs;

    int first = 1;
    while (first <= N) {
        if (first == N) {
            runs.emplace(1, vector<int>{first});
            break;
        }

        vector<int> run;
        run.push_back(first);
        run.push_back(first + 1);

        bool descending = ask_less(first + 1, first);
        int last = first + 1;

        if (descending) {
            while (last + 1 <= N) {
                if (!ask_less(last + 1, last)) {
                    break;
                }
                run.push_back(++last);
            }
            reverse(run.begin(), run.end());
        } else {
            while (last + 1 <= N) {
                if (ask_less(last + 1, last)) {
                    break;
                }
                run.push_back(++last);
            }
        }

        runs.emplace(static_cast<int>(run.size()), move(run));
        first = last + 1;
    }

    while (runs.size() > 1) {
        auto first_it = runs.begin();
        vector<int> a = move(first_it->second);
        runs.erase(first_it);

        auto second_it = runs.begin();
        vector<int> b = move(second_it->second);
        runs.erase(second_it);

        vector<int> merged = merge_sorted(move(a), move(b));
        runs.emplace(static_cast<int>(merged.size()), move(merged));
    }

    vector<int> ordered = move(runs.begin()->second);

    while (ordered.size() > 1) {
        int minimum_label = ordered.front();
        int maximum_label = ordered.back();

        ordered.erase(ordered.begin());
        ordered.pop_back();

        int sum_label = ask_add(minimum_label, maximum_label);

        if (ordered.empty()) {
            break;
        }

        if (ordered.size() == 1) {
            ordered.push_back(sum_label);
            continue;
        }

        int low = 0;
        int high = static_cast<int>(ordered.size());

        while (low < high) {
            int middle = low + (high - low) / 2;
            if (ask_less(sum_label, ordered[middle])) {
                high = middle;
            } else {
                low = middle + 1;
            }
        }

        ordered.insert(ordered.begin() + low, sum_label);
    }

    cout << "!\n";
    cout.flush();
    return 0;
}
