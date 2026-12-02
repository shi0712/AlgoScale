#include <bits/stdc++.h>
using namespace std;

char beatMove(char opp) {
    if (opp == 'R') return 'P';
    if (opp == 'P') return 'S';
    return 'R';
}

char getOppMove(int strategy, int round, const vector<char>& myMoves) {
    if (strategy == 0) return 'R'; // A: Always Rock
    if (strategy == 1) return 'P'; // B: Always Paper
    if (strategy == 2) return 'S'; // C: Always Scissors
    if (strategy == 3) return "RPS"[(round-1)%3]; // D: RPS cycle
    if (strategy == 4) return "RSP"[(round-1)%3]; // E: RSP cycle
    // strategy == 5: F: Beat last
    if (round == 1) return 'R';
    char prev = myMoves[round-2];
    if (prev == 'R') return 'P';
    if (prev == 'P') return 'S';
    return 'R';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int round = 0;
    vector<char> myMoves;
    vector<bool> roundWin;
    bool known = false;
    int strategy = -1;
    int winStreak = 0;
    
    while (winStreak < 10) {
        round++;
        char myMove;
        if (known) {
            char opp = getOppMove(strategy, round, myMoves);
            myMove = beatMove(opp);
        } else {
            if (round == 1) myMove = 'R';
            else if (round == 2) myMove = 'P';
            else if (round == 3) myMove = 'R';
            else if (round == 4) {
                if (roundWin[2]) myMove = 'P';
                else myMove = 'S';
            } else myMove = 'R';
        }
        
        cout << myMove << endl;
        string response;
        cin >> response;
        if (!cin) break;
        
        myMoves.push_back(myMove);
        bool win = (response == "player");
        roundWin.push_back(win);
        if (win) winStreak++;
        else winStreak = 0;
        
        if (!known) {
            if (round == 1) {
                if (win) { strategy = 2; known = true; } // C
            } else if (round == 2) {
                if (win) { strategy = 0; known = true; } // A
            } else if (round == 4) {
                if (roundWin[2]) { // {D,F}
                    if (win) strategy = 3; // D
                    else strategy = 5;     // F
                } else { // {B,E}
                    if (win) strategy = 1; // B
                    else strategy = 4;     // E
                }
                known = true;
            }
        }
    }
    
    return 0;
}
