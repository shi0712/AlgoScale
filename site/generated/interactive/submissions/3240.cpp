#include <bits/stdc++.h>
using namespace std;

struct Candidate {
    int x;
    int st; // last two lie bits: 0=00, 1=01, 2=10, 3=11
};

int n;
int hist = 0;
vector<Candidate> cand;
long long fib[60];

int askInterval(int l, int r) {
    cout << "? " << l << ' ' << r << '\n' << flush;
    int hands;
    if (!(cin >> hands)) exit(0);
    if (hands == -1) exit(0);

    int len = r - l + 1;
    if (hands == len) return 1;
    if (hands == len - 1) return 0;
    exit(0);
}

void applyQuery(int l, int r, int b) {
    vector<Candidate> nc;
    nc.reserve(cand.size());

    for (const auto &c : cand) {
        int a = (c.x >= l && c.x <= r) ? 0 : 1;
        int d = b ^ a;

        if (hist == 0) {
            nc.push_back({c.x, d});
        } else if (hist == 1) {
            nc.push_back({c.x, (c.st << 1) | d});
        } else {
            if (c.st == 0 && d == 0) continue;
            if (c.st == 3 && d == 1) continue;
            int ns = ((c.st & 1) << 1) | d;
            nc.push_back({c.x, ns});
        }
    }

    cand.swap(nc);
    if (hist < 2) ++hist;
}

string stateString() {
    string s;
    s.reserve(cand.size());
    for (const auto &c : cand) s.push_back(char('0' + c.st));
    return s;
}

string transformState(const string &s, int l, int r, int response) {
    string out;
    out.reserve(s.size());

    for (int i = 0; i < (int)s.size(); ++i) {
        int st = s[i] - '0';
        int a = (i >= l && i <= r) ? 0 : 1;
        int d = response ^ a;

        if (st == 0 && d == 0) continue;
        if (st == 3 && d == 1) continue;

        int ns = ((st & 1) << 1) | d;
        out.push_back(char('0' + ns));
    }
    return out;
}

struct SmallSolver {
    unordered_map<string, bool> memo;

    bool can(const string &s, int depth) {
        if (s.size() <= 2) return true;
        if (depth <= 0) return false;

        string key = to_string(depth) + ":" + s;
        auto it = memo.find(key);
        if (it != memo.end()) return it->second;

        int len = (int)s.size();
        for (int i = 0; i < len; ++i) {
            for (int j = i; j < len; ++j) {
                string n0 = transformState(s, i, j, 0);
                string n1 = transformState(s, i, j, 1);

                if (n0.empty() && n1.empty()) continue;

                bool ok = true;
                if (!n0.empty() && !can(n0, depth - 1)) ok = false;
                if (!n1.empty() && !can(n1, depth - 1)) ok = false;

                if (ok) {
                    memo[key] = true;
                    return true;
                }
            }
        }

        memo[key] = false;
        return false;
    }

    int minDepth(const string &s) {
        for (int d = 0; d <= 12; ++d) {
            if (can(s, d)) return d;
        }
        return 100;
    }

    bool playDepth(int depth) {
        while (cand.size() > 2) {
            if (depth <= 0) return false;

            string s = stateString();
            int len = (int)s.size();
            bool found = false;
            int bi = -1, bj = -1;

            for (int i = 0; i < len && !found; ++i) {
                for (int j = i; j < len; ++j) {
                    string n0 = transformState(s, i, j, 0);
                    string n1 = transformState(s, i, j, 1);

                    if (n0.empty() && n1.empty()) continue;

                    bool ok = true;
                    if (!n0.empty() && !can(n0, depth - 1)) ok = false;
                    if (!n1.empty() && !can(n1, depth - 1)) ok = false;

                    if (ok) {
                        bi = i;
                        bj = j;
                        found = true;
                        break;
                    }
                }
            }

            if (!found) return false;

            int response = askInterval(cand[bi].x, cand[bj].x);
            applyQuery(cand[bi].x, cand[bj].x, response);
            --depth;
        }

        return cand.size() <= 2;
    }
};

pair<int, int> chooseInterval(int t) {
    long long A = fib[t + 1];
    long long B = fib[t - 1];

    long long base0 = 0, base1 = 0;
    vector<long long> delta(cand.size());

    for (int i = 0; i < (int)cand.size(); ++i) {
        int st = cand[i].st;
        if (st == 0) {
            base1 += A;
            delta[i] = A;
        } else if (st == 3) {
            base0 += A;
            delta[i] = -A;
        } else if (st == 1) {
            base0 += B;
            delta[i] = B;
        } else {
            base1 += B;
            delta[i] = -B;
        }
    }

    long long total = base0 + base1;
    long long bestScore = LLONG_MAX;
    int bestL = cand.front().x;
    int bestR = cand.back().x;

    auto consider = [&](int l, int r, long long sum) {
        long long h0 = base0 + sum;
        long long h1 = total - h0;
        long long score = max(h0, h1);
        if (score < bestScore) {
            bestScore = score;
            bestL = l;
            bestR = r;
        }
    };

    int N = (int)cand.size();

    if (N <= 250) {
        for (int i = 0; i < N; ++i) {
            long long sum = 0;
            for (int j = i; j < N; ++j) {
                sum += delta[j];
                consider(cand[i].x, cand[j].x, sum);
            }
        }
    } else {
        long long sum = 0;
        for (int i = 0; i < N; ++i) {
            sum += delta[i];
            consider(1, cand[i].x, sum);
        }

        sum = 0;
        for (int i = N - 1; i >= 0; --i) {
            sum += delta[i];
            consider(cand[i].x, n, sum);
        }
    }

    return {bestL, bestR};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    fib[0] = 0;
    fib[1] = 1;
    for (int i = 2; i < 60; ++i) fib[i] = fib[i - 1] + fib[i - 2];

    cand.reserve(n);
    for (int i = 1; i <= n; ++i) cand.push_back({i, 0});

    hist = 0;

    int response = askInterval(1, n / 2);
    applyQuery(1, n / 2, response);

    int l2 = n / 4 + 1;
    int r2 = n - n / 4;
    response = askInterval(l2, r2);
    applyQuery(l2, r2, response);

    int N = (int)cand.size();
    int mixed = 0;
    for (const auto &c : cand) {
        if (c.st == 1 || c.st == 2) ++mixed;
    }

    int t = 52;
    for (int k = 1; k <= 52; ++k) {
        __int128 lhs = (__int128)fib[k + 1] * N + (__int128)fib[k] * mixed;
        __int128 rhs = (__int128)2 * ((__int128)1 << k);
        if (lhs <= rhs) {
            t = k;
            break;
        }
    }

    SmallSolver smallSolver;
    smallSolver.memo.reserve(20000);

    while (cand.size() > 2) {
        if (cand.size() <= 6) {
            string s = stateString();
            int d = smallSolver.minDepth(s);

            if (d <= 12 && (d <= t || t == 0)) {
                if (smallSolver.playDepth(d)) break;
                t = 2;
            }
        }

        if (t == 0) t = 2;

        auto [l, r] = chooseInterval(t);
        response = askInterval(l, r);
        applyQuery(l, r, response);
        --t;
    }

    for (const auto &c : cand) {
        cout << "! " << c.x << '\n' << flush;

        int result;
        if (!(cin >> result)) return 0;
        if (result == -1) return 0;
        if (result == 1) break;
    }

    cout << "#\n" << flush;
    return 0;
}
