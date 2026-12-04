//Project 26 by MIH and Ray
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

struct Cell { //Each cell contains its points, if it's a bomb and if it's been uncovered by the player
    int value;
    bool isBomb;
    bool uncovered;
};

const int minGrid = 4, maxGrid = 15;
const int targetScore = 15;
const int bombPenalty = -4;

void generateSeed();
void welcome();
void inputMode(int& mode);
int inputGridSize();
Cell** allocateGrid(int size);
void freeGrid(Cell** grid, int size);
void generateRandomBoard(Cell** grid, int size);
bool loadBoardFromFile(Cell**& grid, int& size);
void clearInputStream();

int main() {
    generateSeed();
    welcome();
    int mode = 0;
    inputMode(mode);
    int size = 0;
    Cell** grid = nullptr;
    if (mode == 1) {
        size = inputGridSize();
        grid = allocateGrid(size);
        generateRandomBoard(grid, size);
        cout << "\nRandom " << size << "x" << size << " board generated successfully!\n";
    }
    else {
        while (!loadBoardFromFile(grid, size)) {
            cout << "Please try again.\n";
        }
        cout << "\nTest " << size << "x" << size << " board loaded successfully!\n";
    }
    freeGrid(grid, size);
    return 0;
}
//Generates a seed that will be used for the board randomizer
void generateSeed() {
    srand(static_cast<unsigned int>(time(nullptr)));  //Random seed generated using the user's computer's time
}
//Welcome and Title Screen
void welcome() {
    cout << "===============================================" << endl;
    cout << "          PROJECT 26 BY RAY AND MIH" << endl;
    cout << "===============================================" << endl;
    cout << "Reach 15 points before uncovering all the cells on the grid to win." << endl;
    cout << "Each cell may contain 0-4 points, or a bomb (-4 points)" << endl;
}
//Input the gamemode from the user
void inputMode(int& mode) {
    while (mode == 0) {
        cout << "Select Mode:\n";
        cout << "  1. Random Board\n";
        cout << "  2. Load Test Layout from File\n";
        cout << "Choice (1 or 2): ";

        if (!(cin >> mode) || (mode != 1 && mode != 2)) {
            cout << "Invalid input. Please enter 1 or 2.\n";
            mode = 0; // Reset so the loop continues
            clearInputStream();
        }
    }
}
//Input Grid size from the player
int inputGridSize() {
    int size = 0;
    while (size < minGrid || size > maxGrid) {
        cout << "Enter grid size (" << minGrid << " to " << maxGrid << "): ";
        if (!(cin >> size) || size < minGrid || size > maxGrid) {
            cout << "Invalid size. Must be between " << minGrid << " and " << maxGrid << ".\n";
            size = 0;
            clearInputStream();
        }
    }
    return size;
}
//Dynamically allocates a 2D array of Cells (size x size) and initializes each cell to empty/hidden
Cell** allocateGrid(int size) {
    Cell** grid = new Cell * [size];
    for (int i = 0; i < size; ++i) {
        grid[i] = new Cell[size];
        for (int j = 0; j < size; ++j) {
            grid[i][j] = { 0, false, false };
        }
    }
    return grid;
}
//Empty the grid for new game
void freeGrid(Cell** grid, int size) {
    if (!grid) return;
    for (int i = 0; i < size; ++i) {
        delete[] grid[i];
    }
    delete[] grid;
}
//Generate a board with random points and bombs
void generateRandomBoard(Cell** grid, int size) {
    int totalCells = size * size;
    int minBombs = size / 2;
    int maxBombs = totalCells / 4; // Cap bombs at 25% of grid
    int numBombs = minBombs + (rand() % (maxBombs - minBombs + 1));
    int placedBombs = 0;
    while (placedBombs < numBombs) {
        int r = rand() % size;
        int c = rand() % size;
        if (!grid[r][c].isBomb) {
            grid[r][c].isBomb = true;
            grid[r][c].value = bombPenalty;
            placedBombs++;
        }
    }
    // Place random points
    int positivePointsTotal = 0;
    for (int i = 0; i < size; ++i) {
        for (int j = 0; j < size; ++j) {
            if (!grid[i][j].isBomb && (rand() % 100 < 45)) {
                int pts = 1 + (rand() % 4);
                grid[i][j].value = pts;
                positivePointsTotal += pts;
            }
        }
    }
    //Ensure at least 18 positive points exist so 15 is always reachable
    while (positivePointsTotal < targetScore + 3) {
        int r = rand() % size;
        int c = rand() % size;
        if (!grid[r][c].isBomb && grid[r][c].value < 4) {
            grid[r][c].value++;
            positivePointsTotal++;
        }
    }
}
//Load a board of the player's choice using a file
bool loadBoardFromFile(Cell**& grid, int& size) {
    string filename;
    cout << "Enter test layout filename: ";
    cin >> filename;
    ifstream fin(filename);
    if (!fin.is_open()) {
        cout << "Error: Could not open file '" << filename << "'.\n";
        return false;
    }
    int fileSize = 0;
    if (!(fin >> fileSize) || fileSize < minGrid || fileSize > maxGrid) {
        cout << "Error: Grid size in file must be between " << minGrid << " and " << maxGrid << ".\n";
        fin.close();
        return false;
    }
    Cell** tempGrid = allocateGrid(fileSize);
    int positivePointsTotal = 0;
    for (int i = 0; i < fileSize; ++i) {
        for (int j = 0; j < fileSize; ++j) {
            string token;
            if (!(fin >> token)) {
                cout << "Error: Not enough cell values in file for a " << fileSize << "x" << fileSize << " grid.\n";
                freeGrid(tempGrid, fileSize);
                fin.close();
                return false;
            }

            if (token == "B" || token == "b" || token == "-4") {
                tempGrid[i][j].isBomb = true;
                tempGrid[i][j].value = bombPenalty;
                tempGrid[i][j].uncovered = false;
            }
            else {
                // Validate single-digit point value between 0 and 4 without extra headers
                if (token.length() != 1 || token[0] < '0' || token[0] > '4') {
                    cout << "Error: Invalid cell token '" << token << "' (use 0-4 for points, B or -4 for bomb).\n";
                    freeGrid(tempGrid, fileSize);
                    fin.close();
                    return false;
                }
                int pts = token[0] - '0';
                tempGrid[i][j].isBomb = false;
                tempGrid[i][j].value = pts;
                tempGrid[i][j].uncovered = false;
                positivePointsTotal += pts;
            }
        }
    }
    // Check if extra trailing tokens exist in file
    string extra;
    if (fin >> extra) {
        cout << "Error: Too many cell values in file for a " << fileSize << "x" << fileSize << " grid.\n";
        freeGrid(tempGrid, fileSize);
        fin.close();
        return false;
    }
    fin.close();
    if (positivePointsTotal < targetScore) {
        cout << "Error: Test board only has " << positivePointsTotal
            << " total points (minimum " << targetScore << " required to win).\n";
        freeGrid(tempGrid, fileSize);
        return false;
    }
    size = fileSize;
    grid = tempGrid;
    return true;
}
//Flushing
void clearInputStream() {
    cin.clear();
    cin.ignore(10000, '\n');
}