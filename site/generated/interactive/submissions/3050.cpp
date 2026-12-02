#include <bits/stdc++.h>
using namespace std;

class FastOutput {
    static const int BUFSIZE = 1 << 20;
    char buf[BUFSIZE];
    int idx;
public:
    FastOutput() : idx(0) {}
    ~FastOutput() { flush(); }
    void flush() {
        if (idx) {
            fwrite(buf, 1, idx, stdout);
            fflush(stdout);
            idx = 0;
        }
    }
    void push(char c) {
        if (idx == BUFSIZE) flush();
        buf[idx++] = c;
    }
    void writeInt(int x) {
        if (x == 0) { push('0'); return; }
        char s[12];
        int n = 0;
        while (x) { s[n++] = '0' + x % 10; x /= 10; }
        while (n--) push(s[n]);
    }
    void writeQuery(int k, const vector<int>& R, int skip) {
        push('?'); push(' '); writeInt(k);
        for (int j = 0; j < (int)R.size(); ++j) {
            if (j != skip) {
                push(' '); writeInt(R[j]);
            }
        }
        push('\n'); flush();
    }
    void writeAnswer(const vector<int>& p) {
        push('!');
        for (int i = 1; i < (int)p.size(); ++i) { push(' '); writeInt(p[i]); }
        push('\n'); flush();
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    cin >> n;
    if (n == 2) {
        cout << "! 1 2" << endl;
        return 0;
    }
    vector<int> p(n + 1, 0);
    vector<int> R(n);
    iota(R.begin(), R.end(), 1);
    FastOutput out;

    // Step 1: determine relative parity of every position.
    // same[i] = 1 if p_i has the same parity as p_1, else 0.
    vector<int> same(n + 1, 0);
    same[1] = 1;
    for (int i = 2; i <= n; ++i) {
        out.push('?'); out.push(' '); out.writeInt(2);
        out.push(' '); out.writeInt(1);
        out.push(' '); out.writeInt(i);
        out.push('\n'); out.flush();
        int A;
        cin >> A;
        if (A == -1) return 0;
        same[i] = A;
    }

    int a = 1, b = n;
    while (R.size() > 2) {
        int N = (int)R.size();
        int pos1 = -1, pos2 = -1;
        for (int i = 0; i < N; ++i) {
            out.writeQuery(N - 1, R, i);
            int A;
            cin >> A;
            if (A == -1) return 0;
            if (A == 1) {
                if (pos1 == -1) pos1 = R[i];
                else pos2 = R[i];
            }
        }
        // Assign a and b to pos1 and pos2 based on parity.
        // We assume p_1 is odd, so same[i] == 1 means assumed odd.
        int odd_val = (a % 2 == 1) ? a : b;
        int even_val = (a % 2 == 1) ? b : a;
        if (same[pos1]) {
            p[pos1] = odd_val;
            p[pos2] = even_val;
        } else {
            p[pos1] = even_val;
            p[pos2] = odd_val;
        }
        vector<int> newR;
        for (int x : R) {
            if (x != pos1 && x != pos2) newR.push_back(x);
        }
        R = newR;
        ++a; --b;
    }

    if (R.size() == 2) {
        int x = R[0], y = R[1];
        int odd_val = (a % 2 == 1) ? a : b;
        int even_val = (a % 2 == 1) ? b : a;
        if (same[x]) {
            p[x] = odd_val;
            p[y] = even_val;
        } else {
            p[x] = even_val;
            p[y] = odd_val;
        }
    }

    // If the result is the complement, flip it back using p1 <= n/2.
    if (p[1] > n / 2) {
        for (int i = 1; i <= n; ++i) {
            p[i] = n + 1 - p[i];
        }
    }

    out.writeAnswer(p);
    return 0;
}
