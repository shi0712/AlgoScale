#include <bits/stdc++.h>
using namespace std;

static int n;
static int curVis;

// Transition bit sequences of Hamiltonian paths on the hypercube {0,1}^L,
// starting at 0, whose first L toggles are bits 0,1,...,L-1 (so all-ones is
// visited at step L).  Bit k corresponds to the prefix interval [l, r-k].
static const string PATHS[11] = {
    "",
    "0",
    "010",
    "0121012",
    "012321013231303",
    "0123432341013234323130324340434",
    "012345434521014241404342141041424145043404314342101310140301030",
    "0123456545634565452101626160636216106162616406360631636210131016030103050164634641232426423246260634363146434642343634313436343",
    "012345676567456765632101727170737217107172717407017574764745474370747671701676127071707371707175747074760705070470757073570747075042404720242026424042474240424174727470747274737472747074727476070507047075707375707574757075727574757075747573757475707574757",
    "0123456787678567876745868587585658532101727170737217107172717407017574764745474845474546454745437074878087850807080480878086040804070408040580848087080408028707370780370306303730346867686386878680878387868783878503080307030803068083808708030804878087838780878608070803808780818670727073727072747073757075727570757375707576272527247275727375707535752757370757074075727570725272357525758020502040205020305250540502050754505452545054530504050250545056545354505453545254535450545354570504050350545052545054535450545",
    "012345678987896789878569796986967696432101828180838218108182818408018381808182818081838180818584282382848281848284838482848084838481848384828483848184838486085808518584101510180501050385808581858085840805080180858082858485808584858185848580858485830805080480858081858085848580858701868568642526252825262523828482852824282624282425242824218682868386828684254282452565254282452535828582428268284858285808363835838683848683868586838681484648458486848386848685868486823438343634383435838483863834383186838684868386853836383483868389013878678756768676384858486476484674757476484674713545358353435375354535835343536858385848583858738353834838583808676865868786815857585685878583565856575658565185868587585658541516151815161517151615181516151381858186181518171518151615181512878487808784878187848780878487830807080480878081878087848780878501080107010801048081808708010803878087818780878408070801808780860103010801030107010301080103010580818083080108070108010301080104878087818780878308070801808780850108010701080103808180870801080"
};

static inline int doFlip(int i, int j) {
    cout << (i + 1) << ' ' << (j + 1) << '\n' << flush;
    int nv;
    if (!(cin >> nv)) {
        _Exit(0);
    }
    int d = nv - curVis;
    curVis = nv;
    if (curVis == n) {
        _Exit(0);
    }
    return d;
}

static bool visCell[10];

// Resolve the visibility of all cells in [a,b], knowing that before the just
// performed flip all these cells were invisible, and now exactly d of them
// became visible. May still deactivate redundant active singletons while
// scanning, which only increases visibility (and updates curVis).
static void resolveVisibleInInterval(int a, int b, int d) {
    int expected = d;
    int fv = 0, fi = 0;
    int len = b - a + 1;
    for (int pos = 0; pos < len; ++pos) {
        int cell = a + pos;
        if (fv == expected) {
            for (int q = cell; q <= b; ++q) visCell[q] = false;
            break;
        }
        if (fi == len - expected) {
            for (int q = cell; q <= b; ++q) visCell[q] = true;
            break;
        }
        int dc = doFlip(cell, cell);
        if (dc == -1) {
            // Was visible; undo activation and keep it visible.
            doFlip(cell, cell);
            visCell[cell] = true;
            ++fv;
        } else if (dc == 1) {
            // Was an invisible cell covered only by its active singleton;
            // the singleton is now off and the cell is visible.
            visCell[cell] = true;
            ++fv;
            ++expected;
        } else {
            // Remains invisible; restore the singleton state.
            doFlip(cell, cell);
            visCell[cell] = false;
            ++fi;
        }
    }
}

// Query the number of visible cells in [a,b] without changing the state
// (except that if [a,b] itself is an essential active barrier, we keep the
// beneficial deactivation and resolve the interval). If resolved==true,
// visCell[a..b] is fully known afterwards.
static int queryRangeCount(int a, int b, bool &resolved) {
    int d = doFlip(a, b);
    if (d > 0) {
        resolveVisibleInInterval(a, b, d);
        int c = 0;
        for (int i = a; i <= b; ++i) if (visCell[i]) ++c;
        resolved = true;
        return c;
    }
    // Restore the interval state.
    doFlip(a, b);
    resolved = false;
    return (d < 0 ? -d : 0);
}

// Fill visCell[a..b], given that exactly c cells in this range are currently
// visible and none of their visCell values are known yet.
static void resolveMapRange(int a, int b, int c) {
    int len = b - a + 1;
    if (c == 0) {
        for (int i = a; i <= b; ++i) visCell[i] = false;
        return;
    }
    if (c == len) {
        for (int i = a; i <= b; ++i) visCell[i] = true;
        return;
    }
    int mid = (a + b) >> 1;
    bool resolved = false;
    int cLeft = queryRangeCount(a, mid, resolved);
    if (resolved) {
        // Before the query, the whole left interval was invisible (it was an
        // active barrier), so all original c visible cells are in the right.
        resolveMapRange(mid + 1, b, c);
    } else {
        resolveMapRange(a, mid, cLeft);
        resolveMapRange(mid + 1, b, c - cLeft);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (!(cin >> curVis)) return 0;
    if (curVis == n) return 0;

    // Determine the initial visibility map.
    if (curVis == 0) {
        for (int i = 0; i < n; ++i) visCell[i] = false;
    } else {
        resolveMapRange(0, n - 1, curVis);
    }

    while (curVis < n) {
        // Find the leftmost maximal block of invisible cells.
        int l = -1, r = -1;
        for (int i = 0; i < n; ++i) {
            if (!visCell[i]) {
                l = i;
                r = i;
                while (r + 1 < n && !visCell[r + 1]) ++r;
                break;
            }
        }
        if (l == -1) break;

        int L = r - l + 1;
        const string &seq = PATHS[L];
        for (char ch : seq) {
            int k = ch - '0';
            int a = l, b = r - k;
            int d = doFlip(a, b);
            if (d > 0) {
                resolveVisibleInInterval(a, b, d);
                break;
            }
        }
    }
    return 0;
}
