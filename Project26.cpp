//Project 26 by MIH (Dumbical) and Ray (rockyblatd)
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
void computeHints(Cell** grid, int size, int* rowPts, int* rowBombs, int* colPts, int* colBombs);
void displayBoard(Cell** grid, int size, int* rowPts, int* rowBombs, int* colPts, int* colBombs, int score, int moveCount);
bool checkWin(int score);
bool checkLoss(Cell** grid, int size);
void revealAllCells(Cell** grid, int size);
void playGame(Cell** grid, int size);
void giveDeductionHint(Cell** grid, int size, int* rowPts, int* rowBombs, int* colPts, int* colBombs);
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
        cout << endl << "Random " << size << "x" << size << " board generated successfully!" << endl;
    }
    else {
        while (!loadBoardFromFile(grid, size)) {
            cout << "Please try again." << endl;
        }
        cout << endl << "Test " << size << "x" << size << " board loaded successfully!" << endl;
    }
    playGame(grid, size);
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
        cout << "Select Mode:" << endl;
        cout << "  1. Random Board" << endl;
        cout << "  2. Load Test Layout from File" << endl;
        cout << "Choice (1 or 2): ";
        if (!(cin >> mode) || (mode != 1 && mode != 2)) {
            cout << "Invalid input. Please enter 1 or 2." << endl;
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
            cout << "Invalid size. Must be between " << minGrid << " and " << maxGrid << "." << endl;
            size = 0;
            clearInputStream();
        }
    }
    return size;
}

//Dynamically allocates a 2D array of Cells (size x size) and initializes each cell to empty/hidden
Cell** allocateGrid(int size) {
    Cell** grid = new Cell * [size];
    for (int i = 0; i < size; i++) {
        grid[i] = new Cell[size];
        for (int j = 0; j < size; j++) {
            grid[i][j] = { 0, false, false };
        }
    }
    return grid;
}

//Free the dynamically allocated 2D grid from memory
void freeGrid(Cell** grid, int size) {
    if (!grid) return;
    for (int i = 0; i < size; i++) {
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
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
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
    if (!fin) {
        cout << "Error: Could not open file '" << filename << "'." << endl;
        return false;
    }
    int fileSize = 0;
    if (!(fin >> fileSize) || fileSize < minGrid || fileSize > maxGrid) {
        cout << "Error: Grid size in file must be between " << minGrid << " and " << maxGrid << "." << endl;
        fin.close();
        return false;
    }
    Cell** tempGrid = allocateGrid(fileSize);
    int positivePointsTotal = 0;
    for (int i = 0; i < fileSize; i++) {
        for (int j = 0; j < fileSize; j++) {
            string token;
            if (!(fin >> token)) {
                cout << "Error: Not enough cell values in file for a " << fileSize << "x" << fileSize << " grid." << endl;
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
                // Validate single-digit point value between 0 and 4 without any extra headers
                if (token.length() != 1 || token[0] < '0' || token[0] > '4') {
                    cout << "Error: Invalid cell token '" << token << "' (use 0-4 for points, B or -4 for bomb)." << endl;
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
        cout << "Error: Too many cell values in file for a " << fileSize << "x" << fileSize << " grid." << endl;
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

//Computes total positive points and bomb count for every row and column
void computeHints(Cell** grid, int size, int* rowPts, int* rowBombs, int* colPts, int* colBombs) {
    for (int i = 0; i < size; i++) {
        rowPts[i] = 0;
        rowBombs[i] = 0;
        colPts[i] = 0;
        colBombs[i] = 0;
    }
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            if (grid[r][c].isBomb) {
                rowBombs[r]++;
                colBombs[c]++;
            }
            else {
                rowPts[r] += grid[r][c].value;
                colPts[c] += grid[r][c].value;
            }
        }
    }
}

//Displays the status bar, grid and hint table
void displayBoard(Cell** grid, int size, int* rowPts, int* rowBombs, int* colPts, int* colBombs, int score, int moveCount) {
    cout << endl << "===============================================" << endl;
    cout << " SCORE: " << score << " / " << targetScore << "   |   MOVES: " << moveCount << endl;
    cout << "===============================================" << endl;
    // Column Headers
    cout << "     ";
    for (int c = 0; c < size; c++) {
        if (c + 1 < 10) cout << " C" << (c + 1) << " ";
        else cout << "C" << (c + 1) << " ";
    }
    cout << " | Row Hints" << endl;
    // Top Border
    cout << "    +";
    for (int c = 0; c < size; c++) cout << "---+";
    cout << "-------------" << endl;
    // Grid Rows + Row Hints
    for (int r = 0; r < size; r++) {
        if (r + 1 < 10) cout << " R" << (r + 1) << " |";
        else cout << "R" << (r + 1) << " |";
        for (int c = 0; c < size; c++) {
            if (!grid[r][c].uncovered) {
                cout << " ? |";
            }
            else if (grid[r][c].isBomb) {
                cout << " B |";
            }
            else {
                cout << " " << grid[r][c].value << " |";
            }
        }
        cout << " R" << (r + 1) << ": " << rowPts[r] << "P " << rowBombs[r] << "B" << endl;
        cout << "    +";
        for (int c = 0; c < size; c++) cout << "---+";
        cout << endl;
    }
    // Column Hint Table
    cout << endl << "Column Hints:" << endl;
    for (int c = 0; c < size; c++) {
        cout << "  C" << (c + 1) << ": " << colPts[c] << "P " << colBombs[c] << "B";
        if ((c + 1) % 4 == 0 || c == size - 1) cout << endl;
        else cout << "   | ";
    }
}


//Main Game
void playGame(Cell** grid, int size) {
    int* rowPts = new int[size];
    int* rowBombs = new int[size];
    int* colPts = new int[size];
    int* colBombs = new int[size];
    computeHints(grid, size, rowPts, rowBombs, colPts, colBombs);
    int score = 0;
    int moveCount = 0;
    int uncoveredCount = 0;
    int totalCells = size * size;
    time_t startTime = time(nullptr); // Start game timer
    while (true) {
        displayBoard(grid, size, rowPts, rowBombs, colPts, colBombs, score, moveCount);
        // Win Condition
        if (checkWin(score)) {
            int elapsedSeconds = static_cast<int>(difftime(time(nullptr), startTime));
            revealAllCells(grid, size);
            cout << endl << ">>> FULL BOARD REVEAL <<<" << endl;
            displayBoard(grid, size, rowPts, rowBombs, colPts, colBombs, score, moveCount);
            cout << endl << ">>> VICTORY! You reached " << targetScore << " points!" << endl;
            cout << "Final Score: " << score << " | Moves: " << moveCount << " | Time Taken: " << elapsedSeconds << "s" << endl;
            break;
        }
        //Loss Condition
        if (checkLoss(grid, size) || uncoveredCount == totalCells) {
            int elapsedSeconds = static_cast<int>(difftime(time(nullptr), startTime));
            revealAllCells(grid, size);
            cout << endl << "====FULL BOARD REVEAL====" << endl;
            displayBoard(grid, size, rowPts, rowBombs, colPts, colBombs, score, moveCount);
            if (checkLoss(grid, size)) {
                cout << endl << ">>> GAME OVER! You uncovered all the bombs!" << endl;
            }
            else {
                cout << endl << ">>> GAME OVER! All cells uncovered with fewer than " << targetScore << " points." << endl;
            }
            cout << "Final Score: " << score << " | Moves: " << moveCount << " | Time Taken: " << elapsedSeconds << "s" << endl;
            break;
        }
        // Loss Condition (entire grid uncovered with fewer than 15 points)
        if (uncoveredCount == totalCells) {
            int elapsedSeconds = static_cast<int>(difftime(time(nullptr), startTime));
            revealAllCells(grid, size);
            cout << endl << ">>> FULL BOARD REVEAL <<<" << endl;
            displayBoard(grid, size, rowPts, rowBombs, colPts, colBombs, score, moveCount);
            cout << endl << ">>> GAME OVER! All cells uncovered with fewer than " << targetScore << " points." << endl;
            cout << "Final Score: " << score << " | Moves: " << moveCount << " | Time Taken: " << elapsedSeconds << "s" << endl;
            break;
        }
        cout << endl << "Enter row and col (e.g., 1 2), 'hint', or 0 to quit: ";
        string input;
        cin >> input;
        if (input == "0" || input == "quit" || input == "QUIT") {
            int elapsedSeconds = static_cast<int>(difftime(time(nullptr), startTime));
            revealAllCells(grid, size);
            cout << endl << ">>> FULL BOARD REVEAL <<<" << endl;
            displayBoard(grid, size, rowPts, rowBombs, colPts, colBombs, score, moveCount);
            cout << endl << "Game quit by player." << endl;
            cout << "Final Score: " << score << " | Moves: " << moveCount << " | Time Taken: " << elapsedSeconds << "s" << endl;
            break;
        }
        if (input == "hint" || input == "HINT") {
            giveDeductionHint(grid, size, rowPts, rowBombs, colPts, colBombs);
            clearInputStream();
            continue;
        }
        bool isNumber = !input.empty();
        for (size_t i = 0; i < input.length(); i++) {
            if (input[i] < '0' || input[i] > '9') {
                isNumber = false;
                break;
            }
        }
        if (!isNumber || input.length() > 2) {
            cout << "Invalid input. Enter row & column numbers, 'hint', or 0 to quit." << endl;
            clearInputStream();
            continue;
        }
        int r = 0, c = 0;
        for (size_t i = 0; i < input.length(); i++) {
            r = r * 10 + (input[i] - '0');
        }
        if (!(cin >> c)) {
            cout << "Invalid column input. Please enter both row and column numbers." << endl;
            clearInputStream();
            continue;
        }
        clearInputStream();
        // Bounds validation (1-based coordinates)
        if (r < 1 || r > size || c < 1 || c > size) {
            cout << "Out of bounds! Choose row and column between 1 and " << size << "." << endl;
            continue;
        }
        int rowIndex = r - 1;
        int colIndex = c - 1;
        // Already uncovered check
        if (grid[rowIndex][colIndex].uncovered) {
            cout << "Cell (" << r << ", " << c << ") is already uncovered. Choose another cell." << endl;
            continue;
        }
        // Uncover cell and update state
        grid[rowIndex][colIndex].uncovered = true;
        uncoveredCount++;
        moveCount++;
        score += grid[rowIndex][colIndex].value;
        if (grid[rowIndex][colIndex].isBomb) {
            cout << endl << ">>> BOOM! You hit a bomb at (" << r << ", " << c << ")! (" << bombPenalty << " points)" << endl;
        }
        else if (grid[rowIndex][colIndex].value == 1) {
            cout << endl << ">>> ACE! You found +" << grid[rowIndex][colIndex].value << " points at (" << r << ", " << c << ")!" << endl;
        }
        else if (grid[rowIndex][colIndex].value == 2) {
            cout << endl << ">>> BRACE! You found +" << grid[rowIndex][colIndex].value << " points at (" << r << ", " << c << ")!" << endl;
        }
        else if (grid[rowIndex][colIndex].value == 3) {
            cout << endl << ">>> HAT-TRICK! You found +" << grid[rowIndex][colIndex].value << " points at (" << r << ", " << c << ")!" << endl;
        }
        else if (grid[rowIndex][colIndex].value == 4) {
            cout << endl << ">>> JACKPOT! You found +" << grid[rowIndex][colIndex].value << " points at (" << r << ", " << c << ")!" << endl;
        }
        else {
            cout << endl << ">>> Hole. You found an empty cell at (" << r << ", " << c << "). (+0 points)" << endl;
        }
    }

    delete[] rowPts;
    delete[] rowBombs;
    delete[] colPts;
    delete[] colBombs;
}

//Checks if the player has reached the target score to win
bool checkWin(int score) {
    if (score >= targetScore) {
        return true;
    }
    else {
        return false;
    }
}

//Reveals all cells on the grid at the end of the game
void revealAllCells(Cell** grid, int size) {
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            grid[r][c].uncovered = true;
        }
    }
}

//Checks if all bombs on the grid have been uncovered, leading to a defeat
bool checkLoss(Cell** grid, int size) {
    int totalBombs = 0;
    int uncoveredBombs = 0;

    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            if (grid[r][c].isBomb) {
                totalBombs++;
                if (grid[r][c].uncovered) {
                    uncoveredBombs++;
                }
            }
        }
    }
    return (totalBombs > 0 && uncoveredBombs == totalBombs);
}

//Hint for bombs
void giveDeductionHint(Cell** grid, int size, int* rowPts, int* rowBombs, int* colPts, int* colBombs) {
    //Check all rows
    for (int r = 0; r < size; r++) {
        int hidecount = 0, uncoveredBombs = 0, uncoveredPts = 0;
        int firstHiddenCol = -1;
        for (int c = 0; c < size; c++) {
            if (!grid[r][c].uncovered) {
                hidecount++;
                if (firstHiddenCol == -1) firstHiddenCol = c;
            }
            else if (grid[r][c].isBomb) uncoveredBombs++;
            else uncoveredPts += grid[r][c].value;
        }
        if (hidecount == 0) continue;
        int remBombs = rowBombs[r] - uncoveredBombs;
        int remPts = rowPts[r] - uncoveredPts;
        if (remBombs == 0) {
            cout << ">>> HINT: Cell (" << (r + 1) << ", " << (firstHiddenCol + 1) << ") has no bombs  (Row " << (r + 1) << " has 0 bombs remaining)." << endl;
            return;
        }
        if (remBombs == hidecount) {
            cout << ">>> HINT: Cell (" << (r + 1) << ", " << (firstHiddenCol + 1) << ") has a bomb (Row " << (r + 1) << " has " << remBombs << " bomb(s) left across " << hidecount << " hidden cell(s))." << endl;
            return;
        }
        if (remPts == hidecount * 4) {
            cout << ">>> HINT: Cell (" << (r + 1) << ", " << (firstHiddenCol + 1) << ") has no bombs  (Row " << (r + 1) << " needs " << remPts << " points across " << hidecount << " hidden cell(s), so all must be 4s)." << endl;
            return;
        }
    }
    //Check all columns
    for (int c = 0; c < size; c++) {
        int hiddenCount = 0, uncoveredBombs = 0, uncoveredPts = 0;
        int firstHiddenRow = -1;
        for (int r = 0; r < size; r++) {
            if (!grid[r][c].uncovered) {
                hiddenCount++;
                if (firstHiddenRow == -1) firstHiddenRow = r;
            }
            else if (grid[r][c].isBomb)  uncoveredBombs++;
            else  uncoveredPts += grid[r][c].value;
        }
        if (hiddenCount == 0) continue;
        int remBombs = colBombs[c] - uncoveredBombs;
        int remPts = colPts[c] - uncoveredPts;
        if (remBombs == 0) {
            cout << ">>> HINT: Cell (" << (firstHiddenRow + 1) << ", " << (c + 1) << ") has no bomb (Column " << (c + 1) << " has 0 bombs remaining)." << endl;
            return;
        }
        if (remBombs == hiddenCount) {
            cout << ">>> HINT: Cell (" << (firstHiddenRow + 1) << ", " << (c + 1) << ") has a bomb (Column " << (c + 1) << " has " << remBombs << " bomb(s) left across " << hiddenCount << " hidden cell(s))." << endl;
            return;
        }
        if (remPts == hiddenCount * 4) {
            cout << ">>> HINT: Cell (" << (firstHiddenRow + 1) << ", " << (c + 1) << ") has no bomb  (Column " << (c + 1) << " needs " << remPts << " points across " << hiddenCount << " hidden cell(s), so all must be 4s)." << endl;
            return;
        }
    }
    cout << ">>> HINT: No cell can be proven safe or a bomb right now." << endl;
}
//Flushing
void clearInputStream() {
    cin.clear();
    cin.ignore(10000, '\n');
}