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
void spawnPassenger() {
    int slot = -1;
    for (int index = 0; index < MAXPASS; index++) {
        if (!pass[index].active) { slot = index; break; }
    }
    if (slot == -1) return;

    int tries = 0;
    while (tries < 1000) {
        tries++;
        int row = rand() % N;
        int column = rand() % N;
        if (board[row][column] != 0) continue;
        if (row == taxiR && column == taxiC) continue;
        if (carAt(row, column) != -1) continue;
        if (waitingPassengerAt(row, column) != -1) continue;
        pass[slot].r = row;
        pass[slot].c = column;
        pass[slot].dr = 0;
        pass[slot].dc = 0;
        pass[slot].waiting = true;
        pass[slot].active = true;
        return;
    }
}

void initGame() {
    cout << "starting new game, " << playerName << endl;
    genBoard();
    placeObstacles();

    taxiR = 0;
    taxiC = 0;
    score = 0;
    dropped = 0;
    tick = 0;
    timeLeft = GAME_TICKS;
    lastTaxiTick = -100;
    pendingR = 0;
    pendingC = 0;
    carriedIndex = -1;
    autoMode = false;
    autoWait = 0;
    overtakeCool = 0;
    totalMoves = 0;

    if (taxiColor == 1) taxiDelay = 3;
    else taxiDelay = 5;

    carDelay = 8;

    if (cars != NULL) { delete[] cars; cars = NULL; }
    if (pass != NULL) { delete[] pass; pass = NULL; }
    cars = new Car[MAXCARS];
    pass = new Passenger[MAXPASS];
    carCount = 0;

    for (int index = 0; index < MAXPASS; index++) {
        pass[index].active = false;
        pass[index].waiting = false;
        pass[index].r = 0; pass[index].c = 0;
        pass[index].dr = 0; pass[index].dc = 0;
    }

    for (int index = 0; index < 5; index++) addCar();
    for (int index = 0; index < 4; index++) spawnPassenger();
}
void checkOvertake(int rowMove, int columnMove) {
    if (overtakeCool > 0) return;
    bool sawCar = false;
    if (columnMove != 0) {
        for (int index = 0; index < carCount; index++) {
            if (cars[index].c == taxiC && (cars[index].r == taxiR - 1 || cars[index].r == taxiR + 1))
                sawCar = true;
        }
    } else {
        for (int index = 0; index < carCount; index++) {
            if (cars[index].r == taxiR && (cars[index].c == taxiC - 1 || cars[index].c == taxiC + 1))
                sawCar = true;
        }
    }
    if (sawCar) {
        score += 1;
        overtakeCool = 20;
    }
}

void tryMovePlayer(int rowMove, int columnMove) {
    lastTaxiTick = tick;
    int newRow = taxiR + rowMove;
    int newColumn = taxiC + columnMove;
    if (newRow < 0 || newRow >= N || newColumn < 0 || newColumn >= N) return;

    if (board[newRow][newColumn] == 1) return;

    if (board[newRow][newColumn] == 2 || board[newRow][newColumn] == 3) {
        if (taxiColor == 0) score -= 2;
        else score -= 4;
        return;
    }

    if (carAt(newRow, newColumn) != -1) {
        if (taxiColor == 0) score -= 3;
        else score -= 2;
        return;
    }

    if (waitingPassengerAt(newRow, newColumn) != -1) {
        score -= 5;
        return;
    }

    taxiR = newRow;
    taxiC = newColumn;
    totalMoves++;
    checkOvertake(rowMove, columnMove);
}

bool pickupPassenger() {
    if (carriedIndex != -1) return false;
    int rowStep[4] = {-1, 1, 0, 0};
    int columnStep[4] = {0, 0, -1, 1};
    for (int direction = 0; direction < 4; direction++) {
        int nearRow = taxiR + rowStep[direction];
        int nearColumn = taxiC + columnStep[direction];
        int passengerIndex = waitingPassengerAt(nearRow, nearColumn);
        if (passengerIndex != -1) {
            pass[passengerIndex].waiting = false;
            carriedIndex = passengerIndex;
            int tries = 0;
            while (tries < 1000) {
                tries++;
                int dropRow = rand() % N;
                int dropColumn = rand() % N;
                if (board[dropRow][dropColumn] != 0) continue;
                if (dropRow == pass[passengerIndex].r && dropColumn == pass[passengerIndex].c) continue;
                pass[passengerIndex].dr = dropRow;
                pass[passengerIndex].dc = dropColumn;
                break;
            }
            if (countWaiting() < 3) spawnPassenger();
            return true;
        }
    }
    return false;
}

void dropPassenger() {
    if (carriedIndex == -1) return;
    int passengerIndex = carriedIndex;
    if (taxiR == pass[passengerIndex].dr && taxiC == pass[passengerIndex].dc) {
        score += 10;
        dropped++;
        pass[passengerIndex].active = false;
        pass[passengerIndex].waiting = false;
        carriedIndex = -1;

        if (dropped % 2 == 0) {
            addCar();
            if (carDelay > 3) carDelay--;
            cout << "speed up! carDelay = " << carDelay << ", cars = " << carCount << endl;
        }
    }
}
int findAutoStep(int &stepRow, int &stepColumn) {
    bool target[20][20];
    bool visited[20][20];
    int previousRow[20][20], previousColumn[20][20];
    int queueRow[400], queueColumn[400];
    int row, column, index;

    for (row = 0; row < N; row++) {
        for (column = 0; column < N; column++) {
            target[row][column] = false;
            visited[row][column] = false;
            previousRow[row][column] = -1;
            previousColumn[row][column] = -1;
        }
    }

    if (carriedIndex != -1) {
        target[pass[carriedIndex].dr][pass[carriedIndex].dc] = true;
    } else {
        for (index = 0; index < MAXPASS; index++) {
            if (pass[index].active && pass[index].waiting) {
                int rowStep[4] = {-1, 1, 0, 0};
                int columnStep[4] = {0, 0, -1, 1};
                for (int direction = 0; direction < 4; direction++) {
                    int nearRow = pass[index].r + rowStep[direction];
                    int nearColumn = pass[index].c + columnStep[direction];
                    if (nearRow < 0 || nearRow >= N || nearColumn < 0 || nearColumn >= N) continue;
                    if (board[nearRow][nearColumn] != 0) continue;
                    target[nearRow][nearColumn] = true;
                }
            }
        }
    }

    int head = 0, tail = 0;
    queueRow[tail] = taxiR; queueColumn[tail] = taxiC; tail++;
    visited[taxiR][taxiC] = true;
    int foundRow = -1, foundColumn = -1;

    int rowStep[4] = {-1, 1, 0, 0};
    int columnStep[4] = {0, 0, -1, 1};
    while (head < tail) {
        row = queueRow[head]; column = queueColumn[head]; head++;
        if (target[row][column] && !(row == taxiR && column == taxiC)) {
            foundRow = row; foundColumn = column;
            break;
        }
        for (int direction = 0; direction < 4; direction++) {
            int newRow = row + rowStep[direction];
            int newColumn = column + columnStep[direction];
            if (newRow < 0 || newRow >= N || newColumn < 0 || newColumn >= N) continue;
            if (visited[newRow][newColumn]) continue;
            if (board[newRow][newColumn] != 0) continue;
            if (carAt(newRow, newColumn) != -1) continue;
            if (waitingPassengerAt(newRow, newColumn) != -1) continue;
            visited[newRow][newColumn] = true;
            previousRow[newRow][newColumn] = row;
            previousColumn[newRow][newColumn] = column;
            queueRow[tail] = newRow; queueColumn[tail] = newColumn; tail++;
        }
    }

    if (foundRow == -1) return 0;

    int currentRow = foundRow, currentColumn = foundColumn;
    while (true) {
        int parentRow = previousRow[currentRow][currentColumn];
        int parentColumn = previousColumn[currentRow][currentColumn];
        if (parentRow == taxiR && parentColumn == taxiC) break;
        if (parentRow < 0 || parentColumn < 0) return 0;
        currentRow = parentRow; currentColumn = parentColumn;
    }
    stepRow = currentRow - taxiR;
    stepColumn = currentColumn - taxiC;
    return 1;
}