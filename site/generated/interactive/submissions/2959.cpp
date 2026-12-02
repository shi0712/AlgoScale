#include <bits/stdc++.h>
#include <unistd.h>
using namespace std;

int main() {
    // Read n (only needed to consume the initial input; not used for movement logic)
    char buf[16];
    int i = 0;
    while (true) {
        ssize_t r = read(0, &buf[i], 1);
        if (r <= 0) return 0;
        if (buf[i] == '\n') {
            buf[i] = '\0';
            break;
        }
        ++i;
    }

    // The central cell has a footprint pointing north, so the first move is north.
    char out[2] = {'^', '\n'};
    write(1, out, 2);

    char c;
    while (true) {
        ssize_t r = read(0, &c, 1);
        if (r <= 0) break;          // judge closed the stream
        if (c == 'G') break;        // reached the treasure
        // Otherwise c is one of '^', '<', 'v', '>' – the next direction to follow.
        out[0] = c;
        out[1] = '\n';
        write(1, out, 2);
    }
    return 0;
}
