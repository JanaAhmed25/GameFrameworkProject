#include "FourInRow_Game.h"

FourInRowBoard::FourInRowBoard() : bgf::Board<char>(6,7,' '){}

bool FourInRowBoard::update_board(const bgf::Move<char>& move){
    int y = move.get_y();
    char symbol = move.get_symbol();

    if(y < 0 || y >= 7){
        return false;
    }

    for (int x = 5; x >= 0; x--){
        if (board[x][y] == ' '){
            board[x][y] = symbol;
            n_moves++;
            return true;
        }
    }
    
    return false;
}

bool FourInRowBoard::has_four(char symbol) const {
    for(int i = 0; i < 6; i++){
        for(int j = 0; j < 4; j++){
            if(board[i][j] == symbol && board[i][j+1] == symbol && board[i][j+2] == symbol && board[i][j+3] == symbol){
                return true;
            }
        }
    }

    for (int i = 0; i < 3; i++){
        for(int j = 0; j < 7; j++){
            if(board[i][j] == symbol && board[i+1][j] == symbol && board[i+2][j] == symbol && board[i+3][j] == symbol){
                return true;
            }
        }
    }

    for (int i = 0; i < 3; i++){
        for(int j = 0; j < 4; j++){
            if(board[i][j] == symbol && board[i+1][j+1] == symbol && board[i+2][j+2] == symbol && board[i+3][j+3] == symbol){
                return true;
            }
        }
    }

    for (int i = 0; i < 3; i++){
        for(int j = 3; j < 7; j++){
            if(board[i][j] == symbol && board[i+1][j-1] == symbol && board[i+2][j-2] == symbol && board[i+3][j-3] == symbol){
                return true;
            }
        }
    }

    return false;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !has_four(player.get_symbol());
}

vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int j = 0; j < 7; j++){
        if (board[0][j] == ' '){
            moves.push_back(bgf::Move<char>(0, j, symbol));
        }
    }

    return moves;
}

static shared_ptr<bgf::Player<char>> make_player(string name, char symbol, int choice){
    if (choice == 1){
        return make_shared<bgf::Player<char>>(name,symbol,bgf::PlayerType::HUMAN); 
    }
    return make_shared<bgf::RandomPlayer<char>>(name,symbol);
}

array<shared_ptr<bgf::Player<char>>,2> FourInRowConsoleUI::setup_players() {
    string name1, name2;
    int choice1 = 0, choice2 = 0;

    cout << "Enter Player 1 (X) name: ";
    cin >> name1;
    while (choice1 != 1 && choice1 != 2){
        cout << "Choose type for Player 1 (1: Human, 2: Computer): ";
        cin >> choice1;
    }
    
    cout << "Enter Player 2 (O) name: ";
    cin >> name2;
    while (choice2 != 1 && choice2 != 2){
        cout << "Choose type for Player 2 (1: Human, 2: Computer): ";
        cin >> choice2;
    }
    
    return {make_player(name1, 'X', choice1), make_player(name2, 'O', choice2)};
}

optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;

    cout << player.get_name() << ", enter column (0 to 6): ";
    cin >> col;

    return bgf::Move<char>(0, col, player.get_symbol());
}