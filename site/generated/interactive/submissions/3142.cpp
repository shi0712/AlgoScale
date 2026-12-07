#include <bits/stdc++.h>
using namespace std;

struct FenwickLL {
    int n;
    vector<long long> f;

    explicit FenwickLL(int n = 0) : n(n), f(n + 1, 0) {}

    void add(int i, long long v) {
        for (++i; i <= n; i += i & -i) f[i] += v;
    }

    long long sum(int i) const {
        long long s = 0;
        for (; i > 0; i -= i & -i) s += f[i];
        return s;
    }

    int lower_bound(long long target) const {
        int idx = 0;
        long long acc = 0;
        int step = 1;
        while ((step << 1) <= n) step <<= 1;
        for (; step > 0; step >>= 1) {
            int nxt = idx + step;
            if (nxt <= n && acc + f[nxt] < target) {
                idx = nxt;
                acc += f[nxt];
            }
        }
        return idx;
    }
};

struct FenwickD {
    int n;
    vector<double> f;

    explicit FenwickD(int n = 0) : n(n), f(n + 1, 0.0) {}

    void add(int i, double v) {
        for (++i; i <= n; i += i & -i) f[i] += v;
    }

    double sum(int i) const {
        double s = 0.0;
        for (; i > 0; i -= i & -i) s += f[i];
        return s;
    }
};

struct Base {
    int qid;
    int prefix;
    int single;
};

struct Result {
    bool isNew;
    int cls;
    int qid;
    int directQid;
};

struct Solver {
    int m;
    int qcnt = 0;
    int bridges = 0;

    vector<int> chainNode;
    vector<int> classCount;
    vector<int> classOf;
    vector<int> singleNode;

    set<pair<int, int>> countSet;

    FenwickLL fw;
    FenwickD fl;

    explicit Solver(int m_)
        : m(m_), fw(m_), fl(m_), classOf(m_ + 1, -1) {
        chainNode.push_back(0);
    }

    int ask(int parent, int edge, int &answer) {
        cout << "? " << parent << ' ' << edge << '\n' << flush;
        int id = ++qcnt;
        if (!(cin >> answer)) exit(0);
        if (answer == -1) exit(0);
        return id;
    }

    double combineEntropy(long long sum, double logSum, long long extra) {
        if (extra > 0) {
            sum += extra;
            logSum += (double)extra * log2((double)extra);
        }
        if (sum <= 0) return 0.0;
        double h = log2((double)sum) - logSum / (double)sum;
        if (h < 0.0) h = 0.0;
        return h;
    }

    double entropyRange(int lo, int hi, long long extra) {
        long long s = fw.sum(hi) - fw.sum(lo);
        double l = fl.sum(hi) - fl.sum(lo);
        return combineEntropy(s, l, extra);
    }

    double entropyExcept(int c, long long extra) {
        int k = (int)classCount.size();
        long long wc = classCount[c] + 1;
        long long s = fw.sum(k) - wc;
        double l = fl.sum(k) - (double)wc * log2((double)wc);
        return combineEntropy(s, l, extra);
    }

    void setSingle(int c, int qid) {
        if (singleNode[c] == -1) singleNode[c] = qid;
    }

    void addClass(int edge, int qid, int directQid) {
        int c = (int)classCount.size();
        classCount.push_back(1);
        classOf[edge] = c;
        singleNode.push_back(-1);

        fw.add(c, 2);
        fl.add(c, 2.0 * log2(2.0));
        countSet.insert({1, c});

        chainNode.push_back(qid);

        if (directQid != -1) setSingle(c, directQid);
    }

    void addMember(int edge, int c, int directQid) {
        classOf[edge] = c;

        int oldCount = classCount[c];
        countSet.erase({oldCount, c});
        classCount[c] = oldCount + 1;
        countSet.insert({oldCount + 1, c});

        fw.add(c, 1);

        double oldWeight = (double)(oldCount + 1);
        double newWeight = (double)(oldCount + 2);
        fl.add(c, newWeight * log2(newWeight) - oldWeight * log2(oldWeight));

        if (directQid != -1) setSingle(c, directQid);
    }

    Base chooseBase() {
        int k = (int)classCount.size();
        long long wB = 1LL + bridges;
        long long wN = 1LL + k;
        long long totalClass = fw.sum(k);
        double total = (double)(wB + wN + totalClass);

        Base best{0, 0, -1};
        double bestCost = 1e100;

        auto consider = [&](int qid, int prefix, int single,
                            long long sumW, double hNo, double hYes,
                            bool needDirect) {
            long long noW = wB + sumW;
            long long yesW = wN + totalClass - sumW;

            double pNo = (double)noW / total;
            double pYes = (double)yesW / total;

            double cost = 1.0;
            if (needDirect) cost += pNo;
            if (noW > 0) {
                cost += pNo * ((double)sumW / (double)noW) * hNo;
            }
            cost += pYes * hYes;

            if (cost < bestCost - 1e-12) {
                bestCost = cost;
                best = {qid, prefix, single};
            }
        };

        vector<int> candidates;
        auto addCandidate = [&](int x) {
            if (x < 0) x = 0;
            if (x > k) x = k;
            candidates.push_back(x);
        };

        if (k <= 40) {
            for (int i = 0; i <= k; ++i) addCandidate(i);
        } else {
            addCandidate(0);
            addCandidate(k);
            addCandidate(1);
            addCandidate(k - 1);

            for (int num = 1; num <= 9; ++num) {
                long long target =
                    (long long)((long double)totalClass * (long double)num / 10.0L);
                int pos = fw.lower_bound(target);
                addCandidate(pos - 1);
                addCandidate(pos);
                addCandidate(pos + 1);
            }
        }

        sort(candidates.begin(), candidates.end());
        candidates.erase(unique(candidates.begin(), candidates.end()),
                          candidates.end());

        for (int i : candidates) {
            long long sumW = fw.sum(i);
            double hNo = entropyRange(0, i, 0);
            double hYes = entropyRange(i, k, wN);
            consider(chainNode[i], i, -1, sumW, hNo, hYes, i != 0);
        }

        int seen = 0;
        for (auto it = countSet.rbegin(); it != countSet.rend() && seen < 64; ++it) {
            ++seen;
            int c = it->second;
            if (singleNode[c] == -1) continue;

            long long wc = classCount[c] + 1;
            double hYes = 1.0 + entropyExcept(c, wN);
            consider(singleNode[c], -1, c, wc, 0.0, hYes, true);
        }

        return best;
    }

    int chooseMid(int lo, int hi, bool unknown) {
        long long left = fw.sum(lo);
        long long right = fw.sum(hi);
        long long total = right - left;
        if (unknown) total += 1LL + (long long)classCount.size();

        long long target = left + total / 2;
        int mid = fw.lower_bound(target);

        if (mid <= lo) mid = lo + 1;
        if (unknown) {
            if (mid > hi) mid = hi;
        } else {
            if (mid >= hi) mid = hi - 1;
        }
        return mid;
    }

    Result searchCyclic(int edge, int lo, int hi, bool unknown,
                        int knownQid, int directQid) {
        int k = (int)classCount.size();

        while (true) {
            if (unknown) {
                if (lo == k) {
                    if (knownQid == -1) {
                        int response;
                        int qid = ask(chainNode[k], edge, response);
                        if (response == 1) {
                            return {true, -1, qid, directQid};
                        }
                        hi = k;
                        unknown = false;
                        knownQid = qid;
                        continue;
                    }
                    return {true, -1, knownQid, directQid};
                }

                int mid = chooseMid(lo, k, true);
                int response;
                int qid = ask(chainNode[mid], edge, response);

                if (response == 1) {
                    lo = mid;
                    knownQid = qid;
                    if (mid == k) return {true, -1, qid, directQid};
                } else {
                    hi = mid;
                    unknown = false;
                }
            } else {
                if (hi - lo <= 1) {
                    return {false, lo, -1, directQid};
                }

                int mid = chooseMid(lo, hi, false);
                int response;
                int qid = ask(chainNode[mid], edge, response);

                if (response == 1) {
                    lo = mid;
                } else {
                    hi = mid;
                }
            }
        }
    }

    void run() {
        vector<int> order(m);
        iota(order.begin(), order.end(), 1);

        mt19937 rng(1234567);
        shuffle(order.begin(), order.end(), rng);

        for (int edge : order) {
            Base base = chooseBase();

            int response;
            int qid = ask(base.qid, edge, response);
            int k = (int)classCount.size();

            if (response == 1) {
                Result result;
                if (base.single != -1) {
                    result = searchCyclic(edge, 0, k, true, -1, -1);
                } else {
                    int directQid = (base.qid == 0 ? qid : -1);
                    result = searchCyclic(edge, base.prefix, k, true, qid, directQid);
                }

                if (result.isNew) {
                    addClass(edge, result.qid, result.directQid);
                } else {
                    addMember(edge, result.cls, result.directQid);
                }
            } else {
                if (base.qid == 0) {
                    ++bridges;
                    continue;
                }

                int directResponse;
                int directQid = ask(0, edge, directResponse);

                if (directResponse == 0) {
                    ++bridges;
                    continue;
                }

                if (base.single != -1) {
                    addMember(edge, base.single, directQid);
                } else {
                    Result result =
                        searchCyclic(edge, 0, base.prefix, false, directQid, directQid);
                    addMember(edge, result.cls, result.directQid);
                }
            }
        }
    }

    void finish() {
        cout << '!';
        for (int edge = 1; edge <= m; ++edge) {
            int c = classOf[edge];
            if (c == -1) {
                cout << " -1";
            } else {
                int length = classCount[c];
                cout << ' ' << (length <= 14 ? length : 0);
            }
        }
        cout << '\n' << flush;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int m;
    if (!(cin >> m)) return 0;

    Solver solver(m);
    solver.run();
    solver.finish();

    int verdict;
    if (!(cin >> verdict)) return 0;
    if (verdict == -1) return 0;
    return 0;
}
