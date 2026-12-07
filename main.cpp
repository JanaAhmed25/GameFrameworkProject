#include <iostream>
using namespace std;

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
                //Numerical Tic-Tac-Toe
                break;
            case 10:
                //Infinity Tic-Tac-Toe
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