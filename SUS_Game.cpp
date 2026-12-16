#include "SUS_Game.h"


SUSBoard::SUSBoard() : bgf::Board<char>(3,3,' '){
    scoreS = 0;
    scoreU = 0;
}

bool SUSBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if(!in_bounds(x,y)){
        return false;
    }
    if(board[x][y] != ' '){
        return false;
    }

    int before = count_sus();
    board[x][y] = symbol;
    n_moves++;
    int after = count_sus() - before;

    if (symbol == 'S'){
        scoreS = scoreS + after;
    }
    else{
        scoreU = scoreU + after;
    }

    return true;
}

int SUSBoard::count_sus(){
    int count = 0;

    for(int i = 0; i < 3; i++){
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S'){
            count++;
        }
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S'){
            count++;
        }
    }

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S'){
            count++;
    }
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S'){
            count++;
    }

    return count;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9){
        return false;
    }
    if (player.get_symbol() == 'S'){
        return scoreS > scoreU;
    }
    else {
        return scoreU > scoreS;
    }
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9){
        return false;
    }
    if (player.get_symbol() == 'S'){
        return scoreS < scoreU;
    }
    else {
        return scoreU < scoreS;
    }
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && scoreS == scoreU;
    
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++){
        for(int j = 0; j < 3; j++){
            if(board[i][j] == ' '){
                moves.push_back(bgf::Move<char>(i,j,symbol));
            }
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

array<shared_ptr<bgf::Player<char>>,2> SUSConsoleUI::setup_players() {
    string name1, name2;
    int choice1 = 0, choice2 = 0;

    cout << "Enter Player 1 (S) name: ";
    cin >> name1;
    while (choice1 != 1 && choice1 != 2){
        cout << "Choose type for Player 1 (1: Human, 2: Computer): ";
        cin >> choice1;
    }
    cout << "Enter Player 2 (U) name: ";
    cin >> name2;
    while (choice2 != 1 && choice2 != 2){
        cout << "Choose type for Player 2 (1: Human, 2: Computer): ";
        cin >> choice2;
    }
    
    return {make_player(name1, 'S', choice1), make_player(name2, 'U', choice2)};
}

optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;

    cout << player.get_name() << ", enter row and column: ";
    cin >> row >> col;

    return bgf::Move<char>(row, col, player.get_symbol());
}