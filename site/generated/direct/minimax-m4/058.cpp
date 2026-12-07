#include <bits/stdc++.h>
using namespace std;

class FastInput {
    static constexpr size_t BUFFER_SIZE = 1 << 20;
    char buffer[BUFFER_SIZE];
    size_t position = 0;
    size_t length = 0;

    inline char nextChar() {
        if (position == length) {
            length = fread(buffer, 1, BUFFER_SIZE, stdin);
            position = 0;
            if (length == 0) return 0;
        }
        return buffer[position++];
    }

public:
    template <typename T>
    bool read(T& value) {
        char c = nextChar();

        while (c < '0' || c > '9') {
            if (c == 0) return false;
            c = nextChar();
        }

        value = 0;
        while (c >= '0' && c <= '9') {
            value = value * 10 + static_cast<T>(c - '0');
            c = nextChar();
        }
        return true;
    }
};

constexpr int MAX_A = 1'000'000;

static int geCount[MAX_A + 2];
static int differenceArray[MAX_A + 2];
static FastInput input;

int main() {
    int N, Q;
    if (!input.read(N)) return 0;
    input.read(Q);

    int A = 0;
    long long totalPieces = 0;

    for (int i = 0; i < N; ++i) {
        int x;
        input.read(x);
        ++geCount[x];
        A = max(A, x);
        totalPieces += x;
    }

    // geCount[x] becomes the number of topping types with at least x pieces.
    for (int x = A - 1; x >= 1; --x) {
        geCount[x] += geCount[x + 1];
    }

    // Mark all feasible K < A.
    for (int tastiness = 1; tastiness <= A; ++tastiness) {
        int fullGroups = 0;

        // Sum floor(a_i / tastiness), capped at A.
        for (int x = tastiness; x <= A; x += tastiness) {
            fullGroups += geCount[x];
            if (fullGroups >= A) {
                fullGroups = A;
                break;
            }
        }

        int lower = (A + tastiness - 1) / tastiness;
        int upper = fullGroups;

        if (lower <= upper) {
            ++differenceArray[lower];
            --differenceArray[upper + 1];
        }
    }

    for (int k = 1; k <= A; ++k) {
        differenceArray[k] += differenceArray[k - 1];
    }

    constexpr size_t OUTPUT_BUFFER_SIZE = 1 << 20;
    static char outputBuffer[OUTPUT_BUFFER_SIZE];
    size_t outputPosition = 0;

    auto flushOutput = [&]() {
        if (outputPosition != 0) {
            fwrite(outputBuffer, 1, outputPosition, stdout);
            outputPosition = 0;
        }
    };

    for (int query = 0; query < Q; ++query) {
        long long K;
        input.read(K);

        bool possible;
        if (K > totalPieces) {
            possible = false;
        } else if (K >= A) {
            possible = true;
        } else {
            possible = differenceArray[static_cast<int>(K)] > 0;
        }

        if (outputPosition + 4 > OUTPUT_BUFFER_SIZE) {
            flushOutput();
        }

        if (possible) {
            outputBuffer[outputPosition++] = 'Y';
            outputBuffer[outputPosition++] = 'E';
            outputBuffer[outputPosition++] = 'S';
            outputBuffer[outputPosition++] = '\n';
        } else {
            outputBuffer[outputPosition++] = 'N';
            outputBuffer[outputPosition++] = 'O';
            outputBuffer[outputPosition++] = '\n';
        }
    }

    flushOutput();
    return 0;
}
