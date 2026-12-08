#include <iostream>
#include "BoardGame_Framework.h"
#include "NumericalBoard.h"
#include "Infinity_Game.h"
using namespace std;

void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_infinity() {
    auto ui = make_shared<InfinityConsoleUI>();
    auto board = make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


int main(){
    int choice = -1;

    while (choice){
        cout << endl;
        cout << "================================" << endl;
        cout << "Welcome to FCAI Board Games Menu" << endl;
        cout << "================================" << endl;
        cout << "1.  SUS" << endl;
        cout << "2.  Four-in-a-row" << endl;
        cout << "3.  5x5 Tic-Tac-Toe" << endl;
        cout << "4.  Word Tic-Tac-Toe" << endl;
        cout << "5.  Misere Tic-Tac-Toe" << endl;
        cout << "6.  Diamond Tic-Tac-Toe" << endl;
        cout << "7.  4x4 Tic-Tac-Toe" << endl;
        cout << "8.  Pyramid Tic-Tac-Toe" << endl;
        cout << "9.  Numerical Tic-Tac-Toe" << endl;
        cout << "10. Infinity Tic-Tac-Toe" << endl;
        cout << "11. Memory Tic-Tac-Toe" << endl;
        cout << "0.  Exit" << endl;
        cout << "Choose a game: ";
        cin >> choice;

        switch (choice) {
            case 1:
                //SUS
                break;
            case 2:
                //Four-in-a-row
                break;
            case 3:
                //5x5 Tic-Tac-Toe
                break;
            case 4:
                //Word Tic-Tac-Toe
                break;
            case 5:
                //Misere Tic-Tac-Toe
                break;
            case 6:
                //Diamond Tic-Tac-Toe
                break;
            case 7:
                //4x4 Tic-Tac-Toe
                break;
            case 8:
                //Pyramid Tic-Tac-Toe
                break;
            case 9:
                play_numerical();
                break;
            case 10:
                play_infinity();
                break;
            case 11:
                //Memory Tic-Tac-Toe
                break;
            case 0:  
                cout << "Goodbye!\n"; 
                break;
            default:
                cout << "Invalid Choice! Please select an option from the menu.";
        }
    }
    return 0;
}