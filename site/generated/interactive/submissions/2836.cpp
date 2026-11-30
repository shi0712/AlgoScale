#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    // The first step is always north from the center.
    cout << '^' << '\n' << flush;

    char response;
    while (cin >> response) {
        if (response == 'G') break;          // Treasure found.
        // Otherwise response is the footprint direction: ^, <, v, or >.
        cout << response << '\n' << flush;   // Follow the footprint.
    }
    return 0;
}
