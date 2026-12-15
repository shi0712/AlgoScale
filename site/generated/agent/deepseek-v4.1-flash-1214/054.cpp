#include <bits/stdc++.h>
using namespace std;

static constexpr uint32_t MOD = 998244353u;
static uint32_t n_inv;
static uint32_t Rmod; // 2^32 mod MOD (Montgomery representation of 1)

static inline uint32_t mont_reduce(uint64_t x) {
    uint32_t q = (uint32_t)x * n_inv;
    uint64_t t = (x + (uint64_t)q * MOD) >> 32;
    if (t >= MOD) t -= MOD;
    return (uint32_t)t;
}
static inline uint32_t mont_mul(uint32_t a, uint32_t b) {
    return mont_reduce((uint64_t)a * b);
}
static inline uint32_t addmod(uint32_t a, uint32_t b) {
    uint32_t s = a + b;
    if (s >= MOD) s -= MOD;
    return s;
}
static inline uint32_t submod(uint32_t a, uint32_t b) {
    return a >= b ? a - b : a + MOD - b;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if(!(cin>>n)) return 0;
    vector<int> a(n+2), b(n+2);
    for(int i=1;i<=n;i++) cin>>a[i]>>b[i];

    // Montgomery constants for R=2^32
    {
        uint32_t inv = 1;
        for(int i=0;i<5;i++) inv *= 2u - MOD * inv;
        n_inv = (uint32_t)(0u - inv);
        // Rmod = 2^32 mod MOD
        uint64_t r = (1ULL<<32) % MOD;
        Rmod = (uint32_t)r;
    }

    // mirrored graph: positions j=1..n correspond i=n+1-j
    vector<int> am(n+2), bm(n+2);
    for(int j=1;j<=n;j++){
        int i=n+1-j;
        am[j]=n+1-b[i];
        bm[j]=n+1-a[i];
    }

    // offsets for triples (u,w,R): 0<=u<w<=n, w<R<=n+1
    vector<int> off((n+1)*(n+1), 0);
    long long total=0;
    for(int u=0;u<=n-1;u++){
        for(int w=u+1;w<=n;w++){
            off[u*(n+1)+w] = (int)total;
            total += (n+1 - w);
        }
    }
    // total should be n(n+1)(n+2)/6
    vector<uint32_t> F0(total), F1(total);
    auto get_off = [&](int u,int w)->int { return off[u*(n+1)+w]; };

    // Compute F for both graphs by increasing width
    for(int d=1; d<=n; d++){
        for(int g=0; g<2; g++){
            const vector<int>& A = (g==0 ? a : am);
            const vector<int>& B = (g==0 ? b : bm);
            vector<uint32_t>& F  = (g==0 ? F0 : F1);
            vector<uint32_t>& Fm = (g==0 ? F1 : F0);
            for(int u=0; u+d<=n; u++){
                int w=u+d;
                int baseW = get_off(u,w);
                // initialize R=w+1..n+1 to 1 in Montgomery
                uint32_t* arrW = F.data() + baseW;
                int cntR = n+1 - w;
                for(int t=0;t<cntR;t++) arrW[t] = Rmod;
                for(int x=u+1; x<w; x++){
                    if(A[x]<=u) continue;
                    int bx=B[x];
                    if(bx < w) continue;
                    int u2 = n+1-w;
                    int w2 = n+1-x;
                    int R2 = n+1-u;
                    uint32_t gap = Fm[ get_off(u2,w2) + (R2 - (w2+1)) ];
                    if(gap==0) continue;
                    int Rstart = bx+1;
                    int len = (n+1) - Rstart + 1;
                    int baseX = get_off(u,x);
                    uint32_t* pw = F.data() + baseW + (Rstart - (w+1));
                    const uint32_t* px = F.data() + baseX + (Rstart - (x+1));
                    for(int t=0;t<len;t++){
                        uint32_t pr = mont_mul(gap, px[t]);
                        uint32_t s = pw[t] + pr;
                        if(s>=MOD) s-=MOD;
                        pw[t]=s;
                    }
                }
            }
        }
    }

    // SC DP
    vector<vector<uint32_t>> dp(n+2, vector<uint32_t>(n+3, 0));
    for(int M=1;M<=n;M++){
        dp[M][a[M]] = addmod(dp[M][a[M]], Rmod);
    }
    // W table per m
    vector<vector<uint32_t>> W(n+1, vector<uint32_t>(n+3, 0));
    vector<uint32_t> P(n+4);
    vector<uint32_t> S(n+4);
    uint32_t ans = 0;

    for(int m=n; m>=1; m--){
        // add dp[m] to answer
        for(int r=1;r<=n+1;r++){
            ans += dp[m][r];
            if(ans>=MOD) ans-=MOD;
        }
        // prefix sums P
        P[0]=0;
        for(int r=1;r<=n+1;r++){
            uint32_t s = P[r-1] + dp[m][r];
            if(s>=MOD) s-=MOD;
            P[r]=s;
        }
        // clear W rows? only rows c with b[c]<m are written for c<m
        // clear entire W for positions 1..m-1 (and maybe m..n irrelevant)
        for(int c=1;c<m;c++){
            // clear only up to a[c] or n
            uint32_t* row = W[c].data();
            // fill row[0..n+2] zero
            std::fill(row, row+(n+3), 0u);
        }
        for(int c=m-1; c>=1; c--){
            int ac = a[c]; // <= c
            // S[t] t=1..ac
            uint32_t Pc = P[c];
            for(int t=1;t<=ac;t++){
                S[t] = submod(Pc, P[t-1]);
            }
            // loop q right bridges
            for(int q=c+1; q<m; q++){
                if(b[q] >= m) continue;
                int aq = a[q];
                if(aq > c) continue;
                int idxF = get_off(c,q) + (m - (q+1));
                uint32_t coeff = F0[idxF];
                if(coeff==0) continue;
                int lim = ac < aq ? ac : aq;
                const uint32_t* Wq = W[q].data();
                for(int t=1;t<=lim;t++){
                    uint32_t pr = mont_mul(coeff, Wq[t]);
                    uint32_t s = S[t] + pr;
                    if(s>=MOD) s-=MOD;
                    S[t]=s;
                }
            }
            if(b[c] < m){
                uint32_t* Wc = W[c].data();
                for(int t=1;t<=ac;t++) Wc[t]=S[t];
            } else {
                // root candidate b[c]>=m
                for(int s=1;s<=ac;s++){
                    uint32_t nxt = (s+1<=ac ? S[s+1] : 0u);
                    uint32_t exact = submod(S[s], nxt);
                    uint32_t val = dp[c][s] + exact;
                    if(val>=MOD) val-=MOD;
                    dp[c][s]=val;
                }
            }
        }
    }

    // Convert answer from Montgomery representation
    uint32_t out = mont_mul(ans, 1u);
    cout << out << '\n';
    return 0;
}
