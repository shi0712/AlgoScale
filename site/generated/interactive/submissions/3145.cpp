#include <bits/stdc++.h>
using namespace std;

struct Entry {
    int id;
    int group;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    mt19937 rng(0x9E3779B9u);
    vector<int> order(N);
    iota(order.begin(), order.end(), 1);
    shuffle(order.begin(), order.end(), rng);

    vector<vector<int>> groups;
    vector<int> representative;
    vector<int> frequency;
    vector<int> lastSeen;
    vector<int> priority;

    using Key = tuple<int, int, int, int>;
    set<Key> pool;
    deque<Entry> belt;

    int distinct = 0;

    auto add = [&](int id) -> int {
        cout << "+ " << id << '\n' << flush;
        int response;
        if (!(cin >> response) || response < 0) exit(0);
        return response;
    };

    auto removeOldest = [&]() -> int {
        cout << "-\n" << flush;
        int response;
        if (!(cin >> response) || response < 0) exit(0);
        return response;
    };

    auto poolKey = [&](int g) -> Key {
        return Key(-frequency[g], -lastSeen[g], priority[g], g);
    };

    auto putInPool = [&](const Entry& e) {
        representative[e.group] = e.id;
        pool.insert(poolKey(e.group));
    };

    int step = 0;
    uniform_int_distribution<int> priorityDistribution(0, 1000000000);

    auto makeGroup = [&](int x) {
        int g = static_cast<int>(groups.size());
        groups.push_back(vector<int>{x});
        representative.push_back(x);
        frequency.push_back(1);
        lastSeen.push_back(step);
        priority.push_back(priorityDistribution(rng));

        for (auto& e : belt) {
            if (e.group == -1) {
                e.group = g;
                break;
            }
        }
    };

    for (int x : order) {
        ++step;

        int before = distinct;
        int response = add(x);
        distinct = response;
        belt.push_back({x, -1});

        if (response == before) {
            int found = -1;

            while (true) {
                Entry e = belt.front();
                int oldDistinct = distinct;
                belt.pop_front();

                int after = removeOldest();
                distinct = after;

                if (after == oldDistinct) {
                    found = e.group;
                    break;
                }

                putInPool(e);
            }

            int remaining = static_cast<int>(belt.size()) - 1;
            if (remaining > 0) {
                int maxFrequency = 0;
                for (const auto& e : belt) {
                    if (e.group != -1) {
                        maxFrequency = max(maxFrequency, frequency[e.group]);
                    }
                }

                if (frequency[found] >= 2 &&
                    frequency[found] > maxFrequency &&
                    remaining <= 16 * frequency[found]) {
                    while (belt.front().group != -1) {
                        Entry e = belt.front();
                        belt.pop_front();
                        distinct = removeOldest();
                        putInPool(e);
                    }
                }
            }

            groups[found].push_back(x);
            ++frequency[found];
            lastSeen[found] = step;
            representative[found] = x;

            for (auto& e : belt) {
                if (e.group == -1) {
                    e.group = found;
                    break;
                }
            }
        } else {
            if (pool.empty()) {
                makeGroup(x);
                continue;
            }

            int found = -1;

            while (!pool.empty()) {
                auto it = pool.begin();
                int g = get<3>(*it);
                pool.erase(it);

                int id = representative[g];
                int oldDistinct = distinct;
                int after = add(id);
                distinct = after;
                belt.push_back({id, g});

                if (after == oldDistinct) {
                    found = g;
                    break;
                }
            }

            if (found == -1) {
                makeGroup(x);
                continue;
            }

            while (belt.size() > 1) {
                Entry e = belt.front();
                belt.pop_front();
                distinct = removeOldest();
                if (e.group != -1) {
                    putInPool(e);
                }
            }

            Entry chosen = belt.front();
            groups[found].push_back(x);
            ++frequency[found];
            lastSeen[found] = step;
            representative[found] = chosen.id;
        }
    }

    cout << "! " << groups.size() << '\n';
    for (const auto& group : groups) {
        cout << group.size();
        for (int id : group) {
            cout << ' ' << id;
        }
        cout << '\n';
    }
    cout << flush;
    return 0;
}
