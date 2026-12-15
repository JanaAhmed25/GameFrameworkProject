#include <iostream>
#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"
#include "FourByFour_Game.h"
#include "five_by_five.h"
#include "MemoryXO_Game.h"
#include "Misère_Game.h"
#include "word_tic_tac.h"
#include "NumericalBoard.h"
#include "Infinity_Game.h"
#include "Diamond_Game.h"
#include "Pyramid_Game.h"
using namespace std;

template <class T, class BoardType, class UIType>
void play_game() {
    auto ui = make_shared<UIType>();
    auto board = make_shared<BoardType>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game(board, players, ui);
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
                play_game<char,SUSBoard,SUSConsoleUI>();
                break;
            case 2:
                play_game<char, FourInRowBoard, FourInRowConsoleUI>();
                break;
            case 3:
                play_game<char, FiveByFiveBoard, FiveByFiveConsoleUI>();
                break;
            case 4:
                play_game<char, WordBoard, WordConsoleUI>();
                break;
            case 5:
                play_game<char, MisèreBoard, MisèreConsoleUI>();
                break;
            case 6:
                play_game<char, DiamondBoard, DiamondConsoleUI>();
                break;
            case 7:
                play_game<char, FourByFourBoard, FourByFourUI>();
                break;
            case 8:
                play_game<char, PyramidBoard, PyramidUI>();
                break;
            case 9:
                play_game<int, NumericalBoard, NumericalConsoleUI>();
                break;
            case 10:
                play_game<char, InfinityBoard, InfinityConsoleUI>();
                break;
            case 11:
                play_game<char, MemoryXOBoard, MemoryXOUI>();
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