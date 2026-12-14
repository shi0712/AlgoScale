#include <bits/stdc++.h>
using namespace std;

class FastScanner {
    static constexpr int BUF_SIZE = 1 << 20;
    char buf[BUF_SIZE];
    int ptr = 0, len = 0;

    char getChar() {
        if (ptr >= len) {
            len = (int)fread(buf, 1, BUF_SIZE, stdin);
            ptr = 0;
            if (len == 0) return 0;
        }
        return buf[ptr++];
    }

public:
    int nextInt() {
        char c;
        do c = getChar(); while (c && c <= ' ');
        int sign = 1;
        if (c == '-') {
            sign = -1;
            c = getChar();
        }
        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return x * sign;
    }

    string nextString() {
        char c;
        do c = getChar(); while (c && c <= ' ');
        string s;
        while (c > ' ') {
            s.push_back(c);
            c = getChar();
        }
        return s;
    }
};

int main() {
    FastScanner fs;

    int n = fs.nextInt();
    string s = fs.nextString();

    vector<unsigned char> col(n);
    int cntLime = 0, cntGray = 0, cntBlue = 0;

    for (int i = 0; i < n; ++i) {
        int x = fs.nextInt();
        col[i] = (unsigned char)x;
        if (x == 0) ++cntLime;
        else if (x == 1) ++cntGray;
        else ++cntBlue;
    }

    // P = gray + blue: obtained by removing lime.
    // Q = lime + blue: obtained by removing gray.
    int M = cntGray + cntBlue;
    int N = cntLime + cntBlue;

    if ((M & 1) || (N & 1)) {
        printf("-1\n");
        return 0;
    }

    int M2 = M / 2;
    int N2 = N / 2;

    /*
        Feasibility check.

        Let z be the total number of blue brackets chosen as '('.
        For a fixed z, choosing the first z blue brackets as '(' maximizes
        every blue prefix count simultaneously, so it is enough to check
        this choice.
    */
    int low = 0;
    low = max(low, M2 - cntGray);
    low = max(low, N2 - cntLime);

    int high = cntBlue;
    high = min(high, M2);
    high = min(high, N2);

    bool possible = (low <= high);

    int pRank = 0, pBlue = 0;
    int qRank = 0, qBlue = 0;

    for (int i = 0; i < n && possible; ++i) {
        int c = col[i];

        if (c == 1 || c == 2) { // gray or blue: belongs to P
            ++pRank;
            if (c == 2) ++pBlue;

            int grayInPrefix = pRank - pBlue;
            int need = (pRank + 1) / 2; // ceil(pRank / 2)
            int reqBlue = need - grayInPrefix;

            if (reqBlue > pBlue) {
                possible = false;
                break;
            }
            low = max(low, reqBlue);

            // z <= pBlue + M/2 - ceil(pRank/2)
            high = min(high, pBlue + M2 - need);

            if (low > high) {
                possible = false;
                break;
            }
        }

        if (c == 0 || c == 2) { // lime or blue: belongs to Q
            ++qRank;
            if (c == 2) ++qBlue;

            int limeInPrefix = qRank - qBlue;
            int need = (qRank + 1) / 2;
            int reqBlue = need - limeInPrefix;

            if (reqBlue > qBlue) {
                possible = false;
                break;
            }
            low = max(low, reqBlue);

            // z <= qBlue + N/2 - ceil(qRank/2)
            high = min(high, qBlue + N2 - need);

            if (low > high) {
                possible = false;
                break;
            }
        }
    }

    if (!possible) {
        printf("-1\n");
        return 0;
    }

    /*
        Min-cost flow dual DP.

        Potentials for P-nodes are nondecreasing.
        Potentials for Q-nodes are nonincreasing.

        All edge costs are +/-1, so there is an optimal integral dual solution
        with potentials in [-3, 3]. We use [-4, 4] for safety.
    */
    constexpr int K = 9;
    constexpr int OFFSET = 4;

    int dp[2][K][K];
    int temp[K][K];

    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j)
            dp[0][i][j] = 0;

    int cur = 0;
    pRank = 0;
    qRank = 0;

    int originalOpens = 0;
    for (char ch : s) if (ch == '(') ++originalOpens;

    for (int pos = 0; pos < n; ++pos) {
        int color = col[pos];
        int coeff = (s[pos] == '(' ? -1 : 1); // cost coefficient for choosing '('
        int nxt = cur ^ 1;

        if (color == 1) {
            // Gray: advances only P.
            ++pRank;
            int localP[K];

            for (int i = 0; i < K; ++i) {
                int v = i - OFFSET;
                int val = 0;
                if (pRank & 1) val -= v;

                int penalty = -v - coeff;
                if (penalty > 0) val -= penalty;

                localP[i] = val;
            }

            for (int j = 0; j < K; ++j) {
                int best = -1000000000;
                for (int i = 0; i < K; ++i) {
                    best = max(best, dp[cur][i][j]);
                    dp[nxt][i][j] = best + localP[i];
                }
            }
        } else if (color == 0) {
            // Lime: advances only Q.
            ++qRank;
            int localQ[K];

            for (int j = 0; j < K; ++j) {
                int v = j - OFFSET;
                int val = 0;
                if (qRank & 1) val += v;

                int penalty = v - coeff;
                if (penalty > 0) val -= penalty;

                localQ[j] = val;
            }

            for (int i = 0; i < K; ++i) {
                int best = -1000000000;
                for (int j = K - 1; j >= 0; --j) {
                    best = max(best, dp[cur][i][j]);
                    dp[nxt][i][j] = best + localQ[j];
                }
            }
        } else {
            // Blue: advances both P and Q.
            ++pRank;
            ++qRank;

            // First take suffix maximum over j.
            for (int i = 0; i < K; ++i) {
                temp[i][K - 1] = dp[cur][i][K - 1];
                for (int j = K - 2; j >= 0; --j) {
                    temp[i][j] = max(dp[cur][i][j], temp[i][j + 1]);
                }
            }

            // Then prefix maximum over i.
            int prevBest[K];
            for (int j = 0; j < K; ++j) prevBest[j] = -1000000000;

            for (int i = 0; i < K; ++i) {
                int vp = i - OFFSET;
                int baseP = (pRank & 1) ? -vp : 0;

                for (int j = 0; j < K; ++j) {
                    prevBest[j] = max(prevBest[j], temp[i][j]);

                    int vq = j - OFFSET;
                    int local = baseP + ((qRank & 1) ? vq : 0);

                    int penalty = vq - vp - coeff;
                    if (penalty > 0) local -= penalty;

                    dp[nxt][i][j] = prevBest[j] + local;
                }
            }
        }

        cur = nxt;
    }

    int bestDual = -1000000000;
    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j)
            bestDual = max(bestDual, dp[cur][i][j]);

    int answer = originalOpens + bestDual;
    printf("%d\n", answer);
    return 0;
}
