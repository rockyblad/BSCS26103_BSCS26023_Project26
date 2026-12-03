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

void generateSeed();
void welcome();
void inputMode( int &mode);
void clearInputStream();
int main () {
    generateSeed();
    welcome();
    int mode = 0;
    inputMode(mode);
}

void generateSeed() {
    srand(static_cast<unsigned int>(time(nullptr)));  //Random seed generated using the user's computer's time
}
void welcome() {
    cout << "===============================================" << endl;
    cout << "          PROJECT 26 BY RAY AND MIH" << endl;
    cout << "===============================================" << endl;
    cout << "Reach 15 points before uncovering all the cells on the grid to win." << endl;
    cout << "Each cell may countain 0-4 points, or a bomb (-4 points)" << endl;
}
void inputMode(int &mode) {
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
void clearInputStream() {
    cin.clear();
    cin.ignore(10000, '\n');
}