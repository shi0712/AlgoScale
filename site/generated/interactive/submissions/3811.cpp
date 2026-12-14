#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> parent, sz;

    explicit DSU(int n) : parent(n + 1), sz(n + 1, 1) {
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (sz[a] < sz[b]) swap(a, b);
        parent[b] = a;
        sz[a] += sz[b];
    }
};

class Solver {
private:
    int N;
    int currentDistinct = 0;
    DSU dsu;

    int readResponse() {
        int x;
        if (!(cin >> x)) exit(0);
        if (x < 0) exit(0);
        return x;
    }

    int pushMineral(int id) {
        cout << "+ " << id << '\n' << flush;
        currentDistinct = readResponse();
        return currentDistinct;
    }

    int popMineral() {
        cout << "-\n" << flush;
        currentDistinct = readResponse();
        return currentDistinct;
    }

    /*
        The queue currently contains exactly the minerals in A, in that order.
        A and B are two lists of pairwise distinct classes of the same size,
        and their classes are known to be in bijection.

        Determines the bijection by a divide-and-conquer process and unites
        corresponding mineral identifiers. The queue is empty afterwards.
    */
    void matchLoaded(const vector<int>& A, const vector<int>& B) {
        int n = (int)A.size();
        if (n == 1) {
            dsu.unite(A[0], B[0]);
            popMineral();
            return;
        }

        int s = n / 2;
        vector<int> S(B.begin(), B.begin() + s);

        for (int x : S) {
            pushMineral(x);
        }

        vector<int> hitA, restA;
        hitA.reserve(s);
        restA.reserve(n - s);

        for (int x : A) {
            int before = currentDistinct;
            popMineral();
            if (currentDistinct == before) {
                hitA.push_back(x);
            } else {
                restA.push_back(x);
            }
        }

        // Queue now contains exactly S.
        matchLoaded(S, hitA);

        vector<int> restB(B.begin() + s, B.end());
        int r = n - s;

        if (r == 1) {
            dsu.unite(restA[0], restB[0]);
        } else {
            // Queue is empty; load one side of the other subproblem.
            for (int x : restA) {
                pushMineral(x);
            }
            matchLoaded(restA, restB);
        }
    }

    /*
        Merges two already internally classified disjoint blocks.
        A and B contain one representative per class in each block.
        Queue must be empty; it is empty on return.
        Returns one representative per resulting class.
    */
    vector<int> mergePartitions(const vector<int>& A, const vector<int>& B) {
        for (int x : A) {
            pushMineral(x);
        }

        vector<char> hitB(B.size(), false);
        for (int i = 0; i < (int)B.size(); ++i) {
            int before = currentDistinct;
            pushMineral(B[i]);
            if (currentDistinct == before) hitB[i] = true;
        }

        vector<int> matchedA, unmatchedA;
        matchedA.reserve(A.size());
        unmatchedA.reserve(A.size());

        for (int x : A) {
            int before = currentDistinct;
            popMineral();
            if (currentDistinct == before) {
                matchedA.push_back(x);
            } else {
                unmatchedA.push_back(x);
            }
        }

        vector<int> matchedB, unmatchedB;
        for (int i = 0; i < (int)B.size(); ++i) {
            if (hitB[i]) matchedB.push_back(B[i]);
            else unmatchedB.push_back(B[i]);
        }

        // Queue currently contains B.
        int t = (int)matchedA.size();

        if (t <= 1) {
            for (int i = 0; i < (int)B.size(); ++i) {
                popMineral();
            }
            if (t == 1) {
                dsu.unite(matchedA[0], matchedB[0]);
            }
        } else {
            // Append matched A representatives; they all match classes in B.
            for (int x : matchedA) {
                pushMineral(x);
            }
            // Remove B, leaving matchedA in the queue.
            for (int i = 0; i < (int)B.size(); ++i) {
                popMineral();
            }
            matchLoaded(matchedA, matchedB);
        }

        vector<int> result;
        result.reserve(unmatchedA.size() + matchedA.size() + unmatchedB.size());
        for (int x : unmatchedA) result.push_back(x);
        for (int x : matchedA) result.push_back(x);
        for (int x : unmatchedB) result.push_back(x);
        return result;
    }

    /*
        Classifies an arbitrary list of minerals using balanced merging.
        Queue must be empty; it is empty on return.
    */
    void classifyList(const vector<int>& V) {
        if (V.empty()) return;

        vector<vector<int>> parts;
        parts.reserve(V.size());
        for (int x : V) parts.push_back({x});

        while (parts.size() > 1) {
            vector<vector<int>> next;
            next.reserve((parts.size() + 1) / 2);

            for (int i = 0; i < (int)parts.size(); i += 2) {
                if (i + 1 == (int)parts.size()) {
                    next.push_back(std::move(parts[i]));
                } else {
                    next.push_back(mergePartitions(parts[i], parts[i + 1]));
                }
            }
            parts.swap(next);
        }
    }

    /*
        Queue currently contains exactly one mineral u (and nothing else).
        Appends elements of R until u's class is found, unites them, and returns
        the matched representative of R. This is used only for terminal work.
    */
    int mapSingleLoaded(int u, const vector<int>& R) {
        for (int x : R) {
            int before = currentDistinct;
            pushMineral(x);
            if (currentDistinct == before) {
                dsu.unite(u, x);
                return x;
            }
        }
        return -1;
    }

    /*
        Q contains pairwise distinct class representatives, all guaranteed to
        occur among the pairwise distinct representatives in R (|Q| <= |R|).
        Queue must be empty. Terminal: if |Q| == 1, the queue may remain nonempty.
    */
    void matchSubset(const vector<int>& Q, const vector<int>& R) {
        int q = (int)Q.size();
        int r = (int)R.size();

        if (q == 1) {
            pushMineral(Q[0]);
            mapSingleLoaded(Q[0], R);
            return;
        }

        if (q == r) {
            for (int x : Q) pushMineral(x);
            matchLoaded(Q, R);
            return;
        }

        // Identify which representatives of R are present in Q.
        for (int x : R) pushMineral(x);
        for (int x : Q) pushMineral(x);

        vector<int> matchedR;
        matchedR.reserve(q);

        for (int x : R) {
            int before = currentDistinct;
            popMineral();
            if (currentDistinct == before) {
                matchedR.push_back(x);
            }
        }

        // Queue now contains Q.
        matchLoaded(Q, matchedR);
    }

    /*
        Assigns every mineral in U to one of the known distinct classes in R
        using the streaming rotation method. Suitable when |R| is small.
        Queue must be empty. This is terminal work.
    */
    void assignByStreaming(const vector<int>& U, const vector<int>& R) {
        struct Entry {
            int id;
            int cls; // -1 for the currently inserted unknown U element
        };

        deque<Entry> belt;
        int r = (int)R.size();

        for (int i = 0; i < r; ++i) {
            pushMineral(R[i]);
            belt.push_back({R[i], i});
        }

        for (int u : U) {
            pushMineral(u);
            belt.push_back({u, -1});

            int matchedClass = -1;

            while (true) {
                Entry e = belt.front();
                belt.pop_front();

                int before = currentDistinct;
                popMineral();

                if (currentDistinct == before) {
                    // Removing this representative did not reduce distinctness:
                    // u has the same class as e.
                    matchedClass = e.cls;
                    break;
                } else {
                    // Non-match; restore the rotated representative.
                    pushMineral(e.id);
                    belt.push_back(e);
                }
            }

            // Replace the unknown marker by the found class.
            for (auto& e : belt) {
                if (e.cls == -1) {
                    e.cls = matchedClass;
                    dsu.unite(u, R[matchedClass]);
                    break;
                }
            }
        }
    }

    void handleU(const vector<int>& U, const vector<int>& R) {
        int m = (int)U.size();
        int r = (int)R.size();

        if (m == 0) return;
        if (r == 1) {
            for (int x : U) dsu.unite(x, R[0]);
            return;
        }

        double lg = log2(max(2, m));
        double qEst = min(m, r);
        double streamEstimate = (double)r + 2.0 * r * m;
        double internalEstimate =
            2.0 * m * (lg + 3.0) +
            2.0 * r +
            4.0 * qEst * (log2(max(2.0, qEst)) + 2.0);

        if (streamEstimate < internalEstimate) {
            assignByStreaming(U, R);
            return;
        }

        /*
            First cheaply test whether all elements of U are distinct or all
            belong to one class. Abort early as soon as neither is possible.
        */
        int distinctSeen = 0;
        bool hadDuplicate = false;
        bool aborted = false;
        int pushed = 0;

        for (int idx = 0; idx < m; ++idx) {
            int before = currentDistinct;
            pushMineral(U[idx]);
            ++pushed;

            bool increased = (currentDistinct > before);

            if (increased) {
                ++distinctSeen;
                if (hadDuplicate && distinctSeen >= 2) {
                    aborted = true;
                    break;
                }
            } else {
                hadDuplicate = true;
                if (distinctSeen >= 2) {
                    aborted = true;
                    break;
                }
            }
        }

        if (!aborted) {
            if (!hadDuplicate) {
                // All elements of U are pairwise distinct.
                if (m == 1) {
                    // Queue already contains this single element.
                    int matched = mapSingleLoaded(U[0], R);
                    if (matched != -1) dsu.unite(U[0], matched);
                    return;
                }

                if (m == r) {
                    // Queue already contains one side of a full bijection.
                    matchLoaded(U, R);
                    return;
                }

                // Clear queue, then map the distinct set to a subset of R.
                for (int i = 0; i < m; ++i) popMineral();
                matchSubset(U, R);
                return;
            }

            if (distinctSeen == 1) {
                // All elements of U belong to one class. Leave one in queue.
                for (int i = 0; i + 1 < m; ++i) popMineral();

                int survivor = U.back();
                int matched = mapSingleLoaded(survivor, R);
                if (matched != -1) {
                    for (int x : U) dsu.unite(x, matched);
                }
                return;
            }
        }

        // Fall back to the general classifier.
        while (pushed > 0) {
            popMineral();
            --pushed;
        }

        classifyList(U);

        vector<int> Q;
        unordered_map<int, char> seen;
        seen.reserve(m * 2 + 1);

        for (int x : U) {
            int root = dsu.find(x);
            if (!seen.count(root)) {
                seen[root] = 1;
                Q.push_back(x);
            }
        }

        matchSubset(Q, R);
    }

    void printAnswer() {
        unordered_map<int, vector<int>> groups;
        groups.reserve(N * 2 + 1);

        for (int i = 1; i <= N; ++i) {
            groups[dsu.find(i)].push_back(i);
        }

        cout << "! " << groups.size() << '\n';
        for (auto& [root, members] : groups) {
            cout << members.size();
            for (int x : members) cout << ' ' << x;
            cout << '\n';
        }
        cout << flush;
    }

public:
    explicit Solver(int n) : N(n), dsu(n) {}

    void solve() {
        vector<char> isFirst(N + 1, false);

        // First pass: enqueue every mineral once and find first occurrences.
        for (int i = 1; i <= N; ++i) {
            int before = currentDistinct;
            pushMineral(i);
            isFirst[i] = (currentDistinct > before);
        }

        int K = currentDistinct;
        int duplicates = N - K;

        // All minerals are pairwise distinct.
        if (K == N) {
            printAnswer();
            return;
        }

        // All minerals have the same class.
        if (K == 1) {
            for (int i = 2; i <= N; ++i) dsu.unite(1, i);
            printAnswer();
            return;
        }

        // Exactly one duplicate: find its original occurrence directly.
        if (duplicates == 1) {
            int duplicatePos = -1;
            for (int i = 1; i <= N; ++i) {
                if (!isFirst[i]) {
                    duplicatePos = i;
                    break;
                }
            }

            for (int i = 1; i <= N; ++i) {
                int before = currentDistinct;
                popMineral();
                if (currentDistinct == before) {
                    dsu.unite(i, duplicatePos);
                    break;
                }
            }

            printAnswer();
            return;
        }

        // Second pass: empty the belt to find last occurrences.
        vector<char> isLast(N + 1, false);
        for (int i = 1; i <= N; ++i) {
            int before = currentDistinct;
            popMineral();
            isLast[i] = (currentDistinct < before);
        }

        vector<int> firsts;
        vector<int> lasts;
        vector<int> middle;

        for (int i = 1; i <= N; ++i) {
            if (isFirst[i] && isLast[i]) {
                // Singleton class.
            } else if (isFirst[i] && !isLast[i]) {
                firsts.push_back(i);
            } else if (!isFirst[i] && isLast[i]) {
                lasts.push_back(i);
            } else {
                middle.push_back(i);
            }
        }

        int C = (int)firsts.size();

        // Match first occurrences to last occurrences.
        if (C == 1) {
            dsu.unite(firsts[0], lasts[0]);
        } else if (C > 1) {
            // Queue is empty; load firsts, then match against lasts.
            for (int x : firsts) pushMineral(x);
            matchLoaded(firsts, lasts);
        }

        // Assign all remaining middle occurrences to known duplicated classes.
        if (!middle.empty()) {
            handleU(middle, firsts);
        }

        printAnswer();
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    cin >> N;

    Solver solver(N);
    solver.solve();
    return 0;
}
