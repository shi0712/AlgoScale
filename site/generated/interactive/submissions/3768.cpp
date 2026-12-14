#include <bits/stdc++.h>
using namespace std;

int n;
int cx = 0, cy = 0;
char curSym = '^';

vector<vector<int>> verticalCrossings;
vector<vector<int>> horizontalCrossings;

[[noreturn]] void terminateNow() {
    exit(0);
}

void step(char dir) {
    cout << dir << '\n' << flush;

    string response;
    if (!(cin >> response) || response.empty()) terminateNow();
    if (response == "-1" || response == "G") terminateNow();

    curSym = response[0];

    if (dir == '^') ++cy;
    else if (dir == 'v') --cy;
    else if (dir == '<') --cx;
    else if (dir == '>') ++cx;
}

void goTo(int tx, int ty, bool xFirst) {
    if (xFirst) {
        while (cx != tx) step(cx < tx ? '>' : '<');
        while (cy != ty) step(cy < ty ? '^' : 'v');
    } else {
        while (cy != ty) step(cy < ty ? '^' : 'v');
        while (cx != tx) step(cx < tx ? '>' : '<');
    }
}

int verticalParity(int cut, int yLo, int yHi) {
    if (cut < -n || cut >= n || yLo > yHi) return 0;
    const auto &v = verticalCrossings[cut + n];
    auto first = lower_bound(v.begin(), v.end(), yLo);
    auto last = upper_bound(v.begin(), v.end(), yHi);
    return int((last - first) & 1);
}

int horizontalParity(int cut, int xLo, int xHi) {
    if (cut < -n || cut >= n || xLo > xHi) return 0;
    const auto &v = horizontalCrossings[cut + n];
    auto first = lower_bound(v.begin(), v.end(), xLo);
    auto last = upper_bound(v.begin(), v.end(), xHi);
    return int((last - first) & 1);
}

// Scans the vertical cut between columns cut and cut+1, for rows yLo..yHi.
void scanVertical(int cut, int yLo, int yHi) {
    int startX = (cx <= cut ? cut : cut + 1);
    int startY = max(yLo, min(yHi, cy));

    // Move perpendicular to the scanned columns before entering one of them.
    goTo(startX, startY, false);

    vector<int> events;

    auto record = [&]() {
        if (cx == cut && curSym == '>') {
            events.push_back(cy);
        } else if (cx == cut + 1 && curSym == '<') {
            events.push_back(cy);
        }
    };

    record();

    // Traverse the starting column to the top.
    while (cy < yHi) {
        step('^');
        record();
    }

    // Switch to the other column at the top.
    int otherX = (cx == cut ? cut + 1 : cut);
    step(otherX > cx ? '>' : '<');
    record();

    // Traverse the other column to the bottom.
    while (cy > yLo) {
        step('v');
        record();
    }

    // Finish any unvisited part of the starting column.
    if (startY > yLo) {
        step(startX > cx ? '>' : '<');
        record();

        while (cy < startY - 1) {
            step('^');
            record();
        }
    }

    sort(events.begin(), events.end());
    verticalCrossings[cut + n] = move(events);
}

// Scans the horizontal cut between rows cut and cut+1, for columns xLo..xHi.
void scanHorizontal(int cut, int xLo, int xHi) {
    int startY = (cy <= cut ? cut : cut + 1);
    int startX = max(xLo, min(xHi, cx));

    // Move perpendicular to the scanned rows before entering one of them.
    goTo(startX, startY, true);

    vector<int> events;

    auto record = [&]() {
        if (cy == cut && curSym == '^') {
            events.push_back(cx);
        } else if (cy == cut + 1 && curSym == 'v') {
            events.push_back(cx);
        }
    };

    record();

    // Traverse the starting row to the left.
    while (cx > xLo) {
        step('<');
        record();
    }

    // Switch to the other row at the left end.
    int otherY = (cy == cut ? cut + 1 : cut);
    step(otherY > cy ? '^' : 'v');
    record();

    // Traverse the other row to the right.
    while (cx < xHi) {
        step('>');
        record();
    }

    // Finish any unvisited part of the starting row.
    if (startX < xHi) {
        step(startY > cy ? '^' : 'v');
        record();

        while (cx > startX + 1) {
            step('<');
            record();
        }
    }

    sort(events.begin(), events.end());
    horizontalCrossings[cut + n] = move(events);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    verticalCrossings.resize(2 * n);
    horizontalCrossings.resize(2 * n);

    int xLo = -n, xHi = n;
    int yLo = -n, yHi = n;

    while (xLo != xHi || yLo != yHi) {
        int width = xHi - xLo + 1;
        int height = yHi - yLo + 1;

        bool splitVertically;
        if (width == 1) splitVertically = false;
        else if (height == 1) splitVertically = true;
        else splitVertically = (width >= height);

        if (splitVertically) {
            int cut = xLo + (xHi - xLo) / 2;

            scanVertical(cut, yLo, yHi);

            int crossingParity = 0;
            crossingParity ^= verticalParity(xLo - 1, yLo, yHi);
            crossingParity ^= verticalParity(cut, yLo, yHi);
            crossingParity ^= horizontalParity(yLo - 1, xLo, cut);
            crossingParity ^= horizontalParity(yHi, xLo, cut);

            bool startInside = (xLo <= 0 && 0 <= cut && yLo <= 0 && 0 <= yHi);
            bool treasureInLeftHalf = startInside ^ bool(crossingParity);

            if (treasureInLeftHalf) {
                xHi = cut;
            } else {
                xLo = cut + 1;
            }
        } else {
            int cut = yLo + (yHi - yLo) / 2;

            scanHorizontal(cut, xLo, xHi);

            int crossingParity = 0;
            crossingParity ^= horizontalParity(yLo - 1, xLo, xHi);
            crossingParity ^= horizontalParity(cut, xLo, xHi);
            crossingParity ^= verticalParity(xLo - 1, yLo, cut);
            crossingParity ^= verticalParity(xHi, yLo, cut);

            bool startInside = (xLo <= 0 && 0 <= xHi && yLo <= 0 && 0 <= cut);
            bool treasureInBottomHalf = startInside ^ bool(crossingParity);

            if (treasureInBottomHalf) {
                yHi = cut;
            } else {
                yLo = cut + 1;
            }
        }
    }

    goTo(xLo, yLo, true);
    return 0;
}
