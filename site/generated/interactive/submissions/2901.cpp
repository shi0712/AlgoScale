#include <bits/stdc++.h>
using namespace std;

static int n, sideLen;
static int px = 0, py = 0;
static vector<unsigned char> field;

static size_t id(int x, int y) {
    return static_cast<size_t>(y + n) * sideLen + (x + n);
}

static unsigned char getCell(int x, int y) {
    return field[id(x, y)];
}

static void setCell(int x, int y, unsigned char value) {
    field[id(x, y)] = value;
}

[[noreturn]] static void finish() {
    exit(0);
}

static void step(int dx, int dy) {
    int nx = px + dx;
    int ny = py + dy;

    if (nx < -n || nx > n || ny < -n || ny > n)
        finish();

    char command;
    if (dy == 1) command = '^';
    else if (dy == -1) command = 'v';
    else if (dx == -1) command = '<';
    else command = '>';

    putchar(command);
    putchar('\n');
    fflush(stdout);

    px = nx;
    py = ny;

    int response;
    do {
        response = getchar();
        if (response == EOF) finish();
    } while (isspace(response));

    if (response == 'G')
        finish();

    if (response == '.' || response == '^' || response == '<' ||
        response == 'v' || response == '>') {
        setCell(px, py, static_cast<unsigned char>(response));
    } else {
        finish();
    }
}

static void travelXY(int tx, int ty) {
    while (px < tx) step(1, 0);
    while (px > tx) step(-1, 0);
    while (py < ty) step(0, 1);
    while (py > ty) step(0, -1);
}

static void travelYX(int tx, int ty) {
    while (py < ty) step(0, 1);
    while (py > ty) step(0, -1);
    while (px < tx) step(1, 0);
    while (px > tx) step(-1, 0);
}

static void scanVerticalCut(int cutX, int lowY, int highY) {
    int startY, endY, direction;

    if (abs(py - lowY) < abs(py - highY)) {
        startY = lowY;
        endY = highY;
        direction = 1;
    } else {
        startY = highY;
        endY = lowY;
        direction = -1;
    }

    int leftX = cutX - 1;
    int rightX = cutX;
    int column =
        (abs(px - leftX) <= abs(px - rightX)) ? leftX : rightX;

    travelXY(column, startY);

    for (int y = startY;; y += direction) {
        int other = (column == leftX) ? rightX : leftX;

        if (getCell(other, y) == 0) {
            step(other - column, 0);
            column = other;
        }

        if (y == endY)
            break;

        step(0, direction);
    }
}

static void scanHorizontalCut(int cutY, int lowX, int highX) {
    int startX, endX, direction;

    if (abs(px - lowX) < abs(px - highX)) {
        startX = lowX;
        endX = highX;
        direction = 1;
    } else {
        startX = highX;
        endX = lowX;
        direction = -1;
    }

    int lowerY = cutY - 1;
    int upperY = cutY;
    int row =
        (abs(py - lowerY) <= abs(py - upperY)) ? lowerY : upperY;

    travelYX(startX, row);

    for (int x = startX;; x += direction) {
        int other = (row == lowerY) ? upperY : lowerY;

        if (getCell(x, other) == 0) {
            step(0, other - row);
            row = other;
        }

        if (x == endX)
            break;

        step(direction, 0);
    }
}

static bool pointsTo(int x, int y, int dx, int dy) {
    unsigned char mark = getCell(x, y);

    if (dy == 1) return mark == '^';
    if (dy == -1) return mark == 'v';
    if (dx == -1) return mark == '<';
    return mark == '>';
}

static int crossingParity(int x1, int x2, int y1, int y2) {
    int parity = 0;

    if (x1 > -n) {
        for (int y = y1; y <= y2; ++y) {
            if (pointsTo(x1, y, -1, 0) ||
                pointsTo(x1 - 1, y, 1, 0)) {
                parity ^= 1;
            }
        }
    }

    if (x2 < n) {
        for (int y = y1; y <= y2; ++y) {
            if (pointsTo(x2, y, 1, 0) ||
                pointsTo(x2 + 1, y, -1, 0)) {
                parity ^= 1;
            }
        }
    }

    if (y1 > -n) {
        for (int x = x1; x <= x2; ++x) {
            if (pointsTo(x, y1, 0, -1) ||
                pointsTo(x, y1 - 1, 0, 1)) {
                parity ^= 1;
            }
        }
    }

    if (y2 < n) {
        for (int x = x1; x <= x2; ++x) {
            if (pointsTo(x, y2, 0, 1) ||
                pointsTo(x, y2 + 1, 0, -1)) {
                parity ^= 1;
            }
        }
    }

    return parity;
}

int main() {
    if (scanf("%d", &n) != 1)
        return 0;

    sideLen = 2 * n + 1;
    field.assign(static_cast<size_t>(sideLen) * sideLen, 0);
    setCell(0, 0, '^');

    int x1 = -n, x2 = n;
    int y1 = -n, y2 = n;

    while (x1 < x2 || y1 < y2) {
        int width = x2 - x1;
        int height = y2 - y1;
        bool splitVertically;

        if (width > height) {
            splitVertically = true;
        } else if (height > width) {
            splitVertically = false;
        } else {
            int cutX = x1 + (width + 1) / 2;
            int verticalDistance =
                min(abs(px - (cutX - 1)), abs(px - cutX)) +
                min(abs(py - y1), abs(py - y2));

            int cutY = y1 + (height + 1) / 2;
            int horizontalDistance =
                min(abs(py - (cutY - 1)), abs(py - cutY)) +
                min(abs(px - x1), abs(px - x2));

            splitVertically = verticalDistance <= horizontalDistance;
        }

        if (splitVertically) {
            int cutX = x1 + (x2 - x1 + 1) / 2;
            scanVerticalCut(cutX, y1, y2);

            int parity = crossingParity(cutX, x2, y1, y2);
            int startInside =
                (cutX <= 0 && 0 <= x2 && y1 <= 0 && 0 <= y2);

            if (parity ^ startInside)
                x1 = cutX;
            else
                x2 = cutX - 1;
        } else {
            int cutY = y1 + (y2 - y1 + 1) / 2;
            scanHorizontalCut(cutY, x1, x2);

            int parity = crossingParity(x1, x2, cutY, y2);
            int startInside =
                (x1 <= 0 && 0 <= x2 && cutY <= 0 && 0 <= y2);

            if (parity ^ startInside)
                y1 = cutY;
            else
                y2 = cutY - 1;
        }
    }

    travelXY(x1, y1);
    return 0;
}
