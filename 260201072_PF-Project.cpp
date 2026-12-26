// Name: Amir Hamza
// Student ID: 260201072
// Section: CS07-B

#include "util.h"
#include <iostream>
#include <string>
#include <cstdlib>
using namespace std;

extern const int N;
extern const int CELL;
extern const int BX;
extern const int BY;
extern const int GAME_TICKS;
extern const int MAXPASS;
extern const int MAXCARS;

extern int board[20][20];

struct Car {
    int r, c;
    int dr, dc;
    int col;
    int moveCount;
};

struct Passenger {
    int r, c;
    int dr, dc;
    bool waiting;
    bool active;
};

extern Car* cars;
extern Passenger* pass;
extern int carCount;
extern int carriedIndex;

extern const int OVER;
extern int state;

extern int taxiR;
extern int taxiC;
extern int taxiColor;
extern string playerName;
extern int score;
extern int dropped;
extern int tick;
extern int timeLeft;
extern int lastTaxiTick;
extern int pendingR, pendingC;
extern bool autoMode;
extern int autoWait;
extern int carDelay;
extern int taxiDelay;
extern int overtakeCool;
extern int totalMoves;

void genBoard();
void placeObstacles();
void addCar();
int carAt(int row, int column);
void updateLeaderboard(string playerNameText, int finalScore);

inline int cellX(int column) { return BX + column * CELL; }
inline int cellY(int row) { return BY + (N - 1 - row) * CELL; }

int waitingPassengerAt(int row, int column) {
    for (int index = 0; index < MAXPASS; index++) {
        if (pass[index].active && pass[index].waiting && pass[index].r == row && pass[index].c == column) return index;
    }
    return -1;
}

int countWaiting() {
    int total = 0;
    for (int index = 0; index < MAXPASS; index++)
        if (pass[index].active && pass[index].waiting) total++;
    return total;
}

bool canWalkCell(int row, int column) {
    if (row < 0 || row >= N || column < 0 || column >= N) return false;
    if (board[row][column] != 0) return false;
    if (carAt(row, column) != -1) return false;
    if (waitingPassengerAt(row, column) != -1) return false;
    return true;
}
