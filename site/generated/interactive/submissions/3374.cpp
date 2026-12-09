#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, t;
    if (!(cin >> n >> t)) {
        return 0;
    }

    int B = 1;
    while (2LL * B <= n && 2LL * B * t < n) {
        B *= 2;
    }

    int M = (n + B - 1) / B;
    vector<int> zeros(4 * M + 5, -1);
    vector<int8_t> known_val(n + 2, -1);

    auto block_L = [&](int b) -> int {
        return b * B + 1;
    };
    auto block_R = [&](int b) -> int {
        return min(n, (b + 1) * B);
    };

    auto query = [&](int l, int r) -> int {
        cout << "? " << l << ' ' << r << '\n';
        cout.flush();
        int sum;
        if (!(cin >> sum) || sum == -1) {
            exit(0);
        }
        return sum;
    };

    auto set_node_zeros = [&](auto& self, int node, int bl, int br, int z) -> void {
        if (zeros[node] != -1) {
            return;
        }
        zeros[node] = z;
        int L = block_L(bl);
        int R = block_R(br);
        int len = R - L + 1;
        if (z != 0 && z != len) {
            return;
        }
        if (bl == br) {
            int8_t v = (z == 0) ? 1 : 0;
            for (int i = L; i <= R; ++i) {
                known_val[i] = v;
            }
            return;
        }
        int bm = (bl + br) / 2;
        int lc = node * 2;
        int rc = node * 2 + 1;
        if (z == 0) {
            self(self, lc, bl, bm, 0);
            self(self, rc, bm + 1, br, 0);
        } else {
            int lenL = block_R(bm) - block_L(bl) + 1;
            int lenR = block_R(br) - block_L(bm + 1) + 1;
            self(self, lc, bl, bm, lenL);
            self(self, rc, bm + 1, br, lenR);
        }
    };

    auto solve_in_block = [&](auto& self, int L, int R, int Z, int k) -> int {
        while (L <= R && known_val[L] != -1) {
            if (known_val[L] == 0) {
                if (k == 1) {
                    return L;
                }
                --k;
                if (Z != -1) {
                    --Z;
                }
            }
            ++L;
        }

        while (L <= R && Z != -1 && known_val[R] != -1) {
            if (known_val[R] == 0) {
                if (k == Z) {
                    return R;
                }
                --Z;
            }
            --R;
        }

        if (L == R) {
            known_val[L] = 0;
            return L;
        }

        int kz = 0, unk = 0;
        for (int i = L; i <= R; ++i) {
            if (known_val[i] == 0) {
                ++kz;
            } else if (known_val[i] == -1) {
                ++unk;
            }
        }

        if (Z != -1) {
            if (Z - kz == 0) {
                for (int i = L; i <= R; ++i) {
                    if (known_val[i] == -1) {
                        known_val[i] = 1;
                    }
                }
            } else if (Z - kz == unk) {
                for (int i = L; i <= R; ++i) {
                    if (known_val[i] == -1) {
                        known_val[i] = 0;
                    }
                }
            }
            if (Z - kz == 0 || Z - kz == unk) {
                int cnt = 0;
                for (int i = L; i <= R; ++i) {
                    if (known_val[i] == 0) {
                        if (++cnt == k) {
                            return i;
                        }
                    }
                }
            }
        }

        int target_unk = max(1, unk / 2);
        int mid = L, cur_unk = 0;
        for (int i = L; i < R; ++i) {
            if (known_val[i] == -1) {
                ++cur_unk;
            }
            if (cur_unk == target_unk) {
                mid = i;
                break;
            }
        }

        int sum = query(L, mid);
        int ZL = (mid - L + 1) - sum;
        int ZR = (Z == -1) ? -1 : (Z - ZL);

        int kzL = 0, unkL = 0;
        for (int i = L; i <= mid; ++i) {
            if (known_val[i] == 0) {
                ++kzL;
            } else if (known_val[i] == -1) {
                ++unkL;
            }
        }
        if (ZL - kzL == 0) {
            for (int i = L; i <= mid; ++i) {
                if (known_val[i] == -1) {
                    known_val[i] = 1;
                }
            }
        } else if (ZL - kzL == unkL) {
            for (int i = L; i <= mid; ++i) {
                if (known_val[i] == -1) {
                    known_val[i] = 0;
                }
            }
        }

        if (ZR != -1) {
            int kzR = 0, unkR = 0;
            for (int i = mid + 1; i <= R; ++i) {
                if (known_val[i] == 0) {
                    ++kzR;
                } else if (known_val[i] == -1) {
                    ++unkR;
                }
            }
            if (ZR - kzR == 0) {
                for (int i = mid + 1; i <= R; ++i) {
                    if (known_val[i] == -1) {
                        known_val[i] = 1;
                    }
                }
            } else if (ZR - kzR == unkR) {
                for (int i = mid + 1; i <= R; ++i) {
                    if (known_val[i] == -1) {
                        known_val[i] = 0;
                    }
                }
            }
        }

        if (k <= ZL) {
            return self(self, L, mid, ZL, k);
        } else {
            return self(self, mid + 1, R, ZR, k - ZL);
        }
    };

    auto descend = [&](auto& self, int node, int bl, int br, int k) -> int {
        if (bl == br) {
            int ans = solve_in_block(solve_in_block, block_L(bl), block_R(br), zeros[node], k);
            known_val[ans] = 1;
            if (zeros[node] != -1) {
                --zeros[node];
            }
            return ans;
        }

        int bm = (bl + br) / 2;
        int lc = node * 2;
        int rc = node * 2 + 1;

        if (zeros[lc] == -1) {
            if (zeros[node] != -1 && zeros[rc] != -1) {
                set_node_zeros(set_node_zeros, lc, bl, bm, zeros[node] - zeros[rc]);
            } else {
                int L = block_L(bl);
                int R = block_R(bm);
                int sum = query(L, R);
                set_node_zeros(set_node_zeros, lc, bl, bm, (R - L + 1) - sum);
            }
        }

        if (zeros[node] != -1 && zeros[rc] == -1) {
            set_node_zeros(set_node_zeros, rc, bm + 1, br, zeros[node] - zeros[lc]);
        } else if (zeros[node] == -1 && zeros[rc] != -1) {
            set_node_zeros(set_node_zeros, node, bl, br, zeros[lc] + zeros[rc]);
        }

        int ans;
        if (k <= zeros[lc]) {
            ans = self(self, lc, bl, bm, k);
        } else {
            ans = self(self, rc, bm + 1, br, k - zeros[lc]);
        }

        if (zeros[node] != -1) {
            --zeros[node];
        } else if (zeros[lc] != -1 && zeros[rc] != -1) {
            zeros[node] = zeros[lc] + zeros[rc];
        }
        return ans;
    };

    for (int round = 0; round < t; ++round) {
        int k;
        if (!(cin >> k) || k == -1) {
            return 0;
        }
        int ans = descend(descend, 1, 0, M - 1, k);
        cout << "! " << ans << '\n';
        cout.flush();
    }

    return 0;
}
