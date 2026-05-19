#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <algorithm>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <atomic>
#include <mutex>

using namespace std;
using namespace chrono;

// ======================================================
// ENUMS
// ======================================================

enum PieceType {
    EMPTY,
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING
};

enum Color {
    NONE,
    WHITE,
    BLACK
};

// ======================================================
// STRUCTS
// ======================================================

struct Piece {
    PieceType type;
    Color color;
};

struct Move {
    int fromRow, fromCol;
    int toRow, toCol;
};

// ======================================================
// GLOBALS
// ======================================================

Piece board[8][8];

vector<string> moveHistory;

bool vsAI = false;

Color humanColor = WHITE;
Color aiColor = BLACK;

int aiDepth = 2;

atomic<int> whiteTime(300);
atomic<int> blackTime(300);

atomic<bool> gameRunning(true);

mutex boardMutex;

// ======================================================
// UTILITY
// ======================================================

bool isInsideBoard(int row, int col) {

    return row >= 0 &&
           row < 8 &&
           col >= 0 &&
           col < 8;
}

Color oppositeColor(Color c) {

    return (c == WHITE)
           ? BLACK
           : WHITE;
}

// ======================================================
// PIECE DISPLAY
// ======================================================

char pieceToChar(Piece piece) {

    if(piece.type == EMPTY)
        return '.';

    char c = '.';

    switch(piece.type) {

        case PAWN:   c = 'p'; break;
        case KNIGHT: c = 'n'; break;
        case BISHOP: c = 'b'; break;
        case ROOK:   c = 'r'; break;
        case QUEEN:  c = 'q'; break;
        case KING:   c = 'k'; break;

        default:
            c = '.';
    }

    if(piece.color == WHITE)
        c = toupper(c);

    return c;
}

// ======================================================
// CLEAR SCREEN
// ======================================================

void clearScreen() {

    cout << "\033[2J\033[1;1H";
}

// ======================================================
// DISPLAY CLOCKS
// ======================================================

void displayClocks() {

    cout << "WHITE TIME: ";

    cout << setw(2)
         << setfill('0')
         << whiteTime / 60;

    cout << ":";

    cout << setw(2)
         << setfill('0')
         << whiteTime % 60;

    cout << endl;

    cout << "BLACK TIME: ";

    cout << setw(2)
         << setfill('0')
         << blackTime / 60;

    cout << ":";

    cout << setw(2)
         << setfill('0')
         << blackTime % 60;

    cout << endl << endl;
}

// ======================================================
// DISPLAY MOVE HISTORY
// ======================================================

void displayMoveHistory() {

    cout << "MOVE HISTORY\n";
    cout << "============\n";

    for(size_t i = 0; i < moveHistory.size(); i++) {

        if(i % 2 == 0) {

            cout << (i / 2) + 1 << ". ";
        }

        cout << moveHistory[i] << " ";

        if(i % 2 == 1)
            cout << endl;
    }

    cout << endl;
}

// ======================================================
// DISPLAY BOARD
// ======================================================

void displayBoard() {

    cout << "\n";

    cout << "      a   b   c   d   e   f   g   h\n";


    for(int row = 0; row < 8; row++) {

        cout << " " << 8 - row << "  ";

        for(int col = 0; col < 8; col++) {

            cout << "| "
                 << pieceToChar(board[row][col])
                 << " ";
        }

        cout << "|  " << 8 - row << "\n";


    }

    cout << "      a   b   c   d   e   f   g   h\n";
}

// ======================================================
// REFRESH SCREEN
// ======================================================

void refreshScreen() {

    clearScreen();

    cout << "=========== CHESS ENGINE ===========\n\n";

    displayClocks();

    displayBoard();

    cout << endl;

    displayMoveHistory();

    cout.flush();
}

// ======================================================
// INITIALIZE BOARD
// ======================================================

void initializeBoard() {

    for(int row = 0; row < 8; row++) {

        for(int col = 0; col < 8; col++) {

            board[row][col] =
                {EMPTY, NONE};
        }
    }

    // BLACK

    board[0][0] = {ROOK, BLACK};
    board[0][1] = {KNIGHT, BLACK};
    board[0][2] = {BISHOP, BLACK};
    board[0][3] = {QUEEN, BLACK};
    board[0][4] = {KING, BLACK};
    board[0][5] = {BISHOP, BLACK};
    board[0][6] = {KNIGHT, BLACK};
    board[0][7] = {ROOK, BLACK};

    for(int i = 0; i < 8; i++) {

        board[1][i] = {PAWN, BLACK};
    }

    // WHITE

    board[7][0] = {ROOK, WHITE};
    board[7][1] = {KNIGHT, WHITE};
    board[7][2] = {BISHOP, WHITE};
    board[7][3] = {QUEEN, WHITE};
    board[7][4] = {KING, WHITE};
    board[7][5] = {BISHOP, WHITE};
    board[7][6] = {KNIGHT, WHITE};
    board[7][7] = {ROOK, WHITE};

    for(int i = 0; i < 8; i++) {

        board[6][i] = {PAWN, WHITE};
    }
}

// ======================================================
// FIND KING
// ======================================================

void findKing(
    Color side,
    int &kr,
    int &kc
) {

    for(int r = 0; r < 8; r++) {

        for(int c = 0; c < 8; c++) {

            if(board[r][c].type == KING &&
               board[r][c].color == side) {

                kr = r;
                kc = c;
                return;
            }
        }
    }
}

// ======================================================
// ATTACK DETECTION
// ======================================================

bool isSquareAttacked(
    int row,
    int col,
    Color attacker
) {

    for(int r = 0; r < 8; r++) {

        for(int c = 0; c < 8; c++) {

            Piece piece = board[r][c];

            if(piece.color != attacker)
                continue;

            int rd = row - r;
            int cd = col - c;

            // Pawn

            if(piece.type == PAWN) {

                int dir =
                    (attacker == WHITE)
                    ? -1
                    : 1;

                if(rd == dir &&
                   abs(cd) == 1)

                    return true;
            }

            // Knight

            if(piece.type == KNIGHT) {

                if((abs(rd) == 2 &&
                    abs(cd) == 1) ||

                   (abs(rd) == 1 &&
                    abs(cd) == 2))

                    return true;
            }

            // King

            if(piece.type == KING) {

                if(abs(rd) <= 1 &&
                   abs(cd) <= 1)

                    return true;
            }

            // Rook / Queen

            if(piece.type == ROOK ||
               piece.type == QUEEN) {

                if(rd == 0 || cd == 0) {

                    int rs =
                        (rd == 0)
                        ? 0
                        : (rd > 0 ? 1 : -1);

                    int cs =
                        (cd == 0)
                        ? 0
                        : (cd > 0 ? 1 : -1);

                    int rr = r + rs;
                    int cc = c + cs;

                    bool blocked = false;

                    while(rr != row ||
                          cc != col) {

                        if(board[rr][cc].type != EMPTY) {

                            blocked = true;
                            break;
                        }

                        rr += rs;
                        cc += cs;
                    }

                    if(!blocked)
                        return true;
                }
            }

            // Bishop / Queen

            if(piece.type == BISHOP ||
               piece.type == QUEEN) {

                if(abs(rd) == abs(cd)) {

                    int rs =
                        (rd > 0) ? 1 : -1;

                    int cs =
                        (cd > 0) ? 1 : -1;

                    int rr = r + rs;
                    int cc = c + cs;

                    bool blocked = false;

                    while(rr != row &&
                          cc != col) {

                        if(board[rr][cc].type != EMPTY) {

                            blocked = true;
                            break;
                        }

                        rr += rs;
                        cc += cs;
                    }

                    if(!blocked)
                        return true;
                }
            }
        }
    }

    return false;
}

// ======================================================
// CHECK DETECTION
// ======================================================

bool isKingInCheck(Color side) {

    int kr, kc;

    findKing(side, kr, kc);

    return isSquareAttacked(
        kr,
        kc,
        oppositeColor(side)
    );
}

// ======================================================
// PSEUDO LEGAL MOVE
// ======================================================

bool isPseudoLegalMove(
    Move move,
    Color turn
) {

    if(!isInsideBoard(move.fromRow, move.fromCol) ||
       !isInsideBoard(move.toRow, move.toCol))

        return false;

    Piece piece =
        board[move.fromRow][move.fromCol];

    Piece target =
        board[move.toRow][move.toCol];

    if(piece.color != turn)
        return false;

    if(target.color == turn)
        return false;

    int rd =
        move.toRow - move.fromRow;

    int cd =
        move.toCol - move.fromCol;

    // Pawn

    if(piece.type == PAWN) {

        int dir =
            (turn == WHITE)
            ? -1
            : 1;

        if(cd == 0 &&
           rd == dir &&
           target.type == EMPTY)

            return true;

        if(cd == 0 &&
           rd == 2 * dir &&
           target.type == EMPTY) {

            if(turn == WHITE &&
               move.fromRow == 6 &&
               board[5][move.fromCol].type == EMPTY)

                return true;

            if(turn == BLACK &&
               move.fromRow == 1 &&
               board[2][move.fromCol].type == EMPTY)

                return true;
        }

        if(abs(cd) == 1 &&
           rd == dir &&
           target.type != EMPTY &&
           target.color != turn)

            return true;
    }

    // Knight

    if(piece.type == KNIGHT) {

        if((abs(rd) == 2 &&
            abs(cd) == 1) ||

           (abs(rd) == 1 &&
            abs(cd) == 2))

            return true;
    }

    // King

    if(piece.type == KING) {

        if(abs(rd) <= 1 &&
           abs(cd) <= 1) {

            if(!isSquareAttacked(
                move.toRow,
                move.toCol,
                oppositeColor(turn)
            ))

                return true;
        }
    }

    // Sliding pieces

    int rs = 0;
    int cs = 0;

    bool valid = false;

    // Bishop

    if(piece.type == BISHOP &&
       abs(rd) == abs(cd)) {

        rs = (rd > 0) ? 1 : -1;
        cs = (cd > 0) ? 1 : -1;

        valid = true;
    }

    // Rook

    if(piece.type == ROOK &&
       (rd == 0 || cd == 0)) {

        rs =
            (rd == 0)
            ? 0
            : (rd > 0 ? 1 : -1);

        cs =
            (cd == 0)
            ? 0
            : (cd > 0 ? 1 : -1);

        valid = true;
    }

    // Queen

    if(piece.type == QUEEN) {

        if(abs(rd) == abs(cd)) {

            rs = (rd > 0) ? 1 : -1;
            cs = (cd > 0) ? 1 : -1;

            valid = true;
        }

        else if(rd == 0 || cd == 0) {

            rs =
                (rd == 0)
                ? 0
                : (rd > 0 ? 1 : -1);

            cs =
                (cd == 0)
                ? 0
                : (cd > 0 ? 1 : -1);

            valid = true;
        }
    }

    if(valid) {

        int rr = move.fromRow + rs;
        int cc = move.fromCol + cs;

        while(rr != move.toRow ||
              cc != move.toCol) {

            if(board[rr][cc].type != EMPTY)
                return false;

            rr += rs;
            cc += cs;
        }

        return true;
    }

    return false;
}

// ======================================================
// KING SAFETY
// ======================================================

bool moveLeavesKingInCheck(
    Move move,
    Color side
) {

    Piece moving =
        board[move.fromRow][move.fromCol];

    Piece captured =
        board[move.toRow][move.toCol];

    board[move.toRow][move.toCol] =
        moving;

    board[move.fromRow][move.fromCol] =
        {EMPTY, NONE};

    bool check =
        isKingInCheck(side);

    board[move.fromRow][move.fromCol] =
        moving;

    board[move.toRow][move.toCol] =
        captured;

    return check;
}

// ======================================================
// LEGAL MOVE
// ======================================================

bool isLegalMove(
    Move move,
    Color side
) {

    if(!isPseudoLegalMove(move, side))
        return false;

    if(moveLeavesKingInCheck(move, side))
        return false;

    return true;
}

// ======================================================
// MAKE MOVE
// ======================================================

void makeMove(Move move) {

    board[move.toRow][move.toCol] =
        board[move.fromRow][move.fromCol];

    board[move.fromRow][move.fromCol] =
        {EMPTY, NONE};
}

// ======================================================
// GENERATE LEGAL MOVES
// ======================================================

vector<Move> generateLegalMoves(
    Color side
) {

    vector<Move> moves;

    for(int fr = 0; fr < 8; fr++) {

        for(int fc = 0; fc < 8; fc++) {

            if(board[fr][fc].color != side)
                continue;

            for(int tr = 0; tr < 8; tr++) {

                for(int tc = 0; tc < 8; tc++) {

                    Move m;

                    m.fromRow = fr;
                    m.fromCol = fc;
                    m.toRow = tr;
                    m.toCol = tc;

                    if(isLegalMove(m, side))
                        moves.push_back(m);
                }
            }
        }
    }

    return moves;
}

// ======================================================
// EVALUATION
// ======================================================

int pieceValue(PieceType t) {

    switch(t) {

        case PAWN:   return 100;
        case KNIGHT: return 320;
        case BISHOP: return 330;
        case ROOK:   return 500;
        case QUEEN:  return 900;
        case KING:   return 20000;

        default:
            return 0;
    }
}

int evaluateBoard() {

    int score = 0;

    for(int r = 0; r < 8; r++) {

        for(int c = 0; c < 8; c++) {

            Piece p = board[r][c];

            int value =
                pieceValue(p.type);

            if(p.color == BLACK)
                score += value;

            else if(p.color == WHITE)
                score -= value;
        }
    }

    return score;
}

// ======================================================
// MINIMAX
// ======================================================

int minimax(
    int depth,
    int alpha,
    int beta,
    bool maximizing
) {

    if(depth == 0)
        return evaluateBoard();

    Color side =
        maximizing ? BLACK : WHITE;

    vector<Move> moves =
        generateLegalMoves(side);

    if(moves.empty()) {

        if(isKingInCheck(side)) {

            return maximizing
                   ? -100000
                   : 100000;
        }

        return 0;
    }

    if(maximizing) {

        int best =
            numeric_limits<int>::min();

        for(Move m : moves) {

            Piece captured =
                board[m.toRow][m.toCol];

            makeMove(m);

            int eval =
                minimax(
                    depth - 1,
                    alpha,
                    beta,
                    false
                );

            board[m.fromRow][m.fromCol] =
                board[m.toRow][m.toCol];

            board[m.toRow][m.toCol] =
                captured;

            best = max(best, eval);

            alpha = max(alpha, eval);

            if(beta <= alpha)
                break;
        }

        return best;
    }

    else {

        int best =
            numeric_limits<int>::max();

        for(Move m : moves) {

            Piece captured =
                board[m.toRow][m.toCol];

            makeMove(m);

            int eval =
                minimax(
                    depth - 1,
                    alpha,
                    beta,
                    true
                );

            board[m.fromRow][m.fromCol] =
                board[m.toRow][m.toCol];

            board[m.toRow][m.toCol] =
                captured;

            best = min(best, eval);

            beta = min(beta, eval);

            if(beta <= alpha)
                break;
        }

        return best;
    }
}

// ======================================================
// AI MOVE
// ======================================================

Move getBestMove() {

    vector<Move> moves =
        generateLegalMoves(aiColor);

    if(moves.empty())
        return {-1,-1,-1,-1};

    Move bestMove = moves[0];

    int bestScore =
        numeric_limits<int>::min();

    for(Move m : moves) {

        Piece captured =
            board[m.toRow][m.toCol];

        makeMove(m);

        int score =
            minimax(
                aiDepth - 1,
                -1000000,
                 1000000,
                false
            );

        board[m.fromRow][m.fromCol] =
            board[m.toRow][m.toCol];

        board[m.toRow][m.toCol] =
            captured;

        if(score > bestScore) {

            bestScore = score;
            bestMove = m;
        }
    }

    return bestMove;
}

// ======================================================
// MOVE INPUT
// ======================================================

Move getPlayerMove() {

    string from, to;

    cout << "\nEnter move (e2 e4): ";

    cin >> from >> to;

    Move move;

    move.fromCol = from[0] - 'a';
    move.fromRow = 8 - (from[1] - '0');

    move.toCol = to[0] - 'a';
    move.toRow = 8 - (to[1] - '0');

    return move;
}

// ======================================================
// CLOCK THREAD
// ======================================================

void clockThread(Color &turn) {

    while(gameRunning) {

        this_thread::sleep_for(seconds(1));

        if(turn == WHITE)
            whiteTime--;
        else
            blackTime--;



        if(whiteTime <= 0 ||
           blackTime <= 0) {

            gameRunning = false;
            break;
        }
    }
}


// ======================================================
// MAIN
// ======================================================

int main() {

    srand(time(0));

    initializeBoard();

    cout << "====KNIGHT LIFE====\n";
    cout << "Let's Chess it out:\n";
    cout << "1. Human vs Human\n";
    cout << "2. Human vs AI\n\n";

    int mode;
    cin >> mode;

    if(mode == 2) {

        vsAI = true;

        cout << "\nChoose Difficulty\n";
        cout << "1. Easy\n";
        cout << "2. Medium\n";
        cout << "3. Hard\n";
        cout << "4. Expert\n\n";

        int d;
        cin >> d;

        if(d == 1) aiDepth = 1;
        if(d == 2) aiDepth = 2;
        if(d == 3) aiDepth = 3;
        if(d == 4) aiDepth = 4;

        cout << "\nChoose Color\n";
        cout << "1. White\n";
        cout << "2. Black\n";
        cout << "3. Random\n\n";

        int col;
        cin >> col;

        if(col == 1)
            humanColor = WHITE;

        else if(col == 2)
            humanColor = BLACK;

        else {

            humanColor =
                (rand() % 2 == 0)
                ? WHITE
                : BLACK;
        }

        aiColor =
            oppositeColor(humanColor);
    }

    cout << "\nChoose Time Control\n";
    cout << "1. 1 minute\n";
    cout << "2. 3 minutes\n";
    cout << "3. 5 minutes\n";
    cout << "4. 10 minutes\n";
    cout << "5. 15 minutes\n";
    cout << "6. 30 minutes\n";
    cout << "7. 90 minutes\n\n";

    int tc;
    cin >> tc;

    switch(tc) {

        case 1:
            whiteTime = blackTime = 60;
            break;

        case 2:
            whiteTime = blackTime = 180;
            break;

        case 3:
            whiteTime = blackTime = 300;
            break;

        case 4:
            whiteTime = blackTime = 600;
            break;

        case 5:
            whiteTime = blackTime = 900;
            break;

        case 6:
            whiteTime = blackTime = 1800;
            break;

        case 7:
            whiteTime = blackTime = 5400;
            break;
    }

    Color turn = WHITE;

    thread timer(clockThread, ref(turn));

    while(gameRunning) {

        refreshScreen();

        if(turn == WHITE)
            cout << "WHITE TO MOVE\n";
        else
            cout << "BLACK TO MOVE\n";

        Move move;

        // ==================================================
        // AI TURN
        // ==================================================

        if(vsAI &&
           turn == aiColor) {

            cout << "\nAI THINKING...\n";

            move = getBestMove();

            this_thread::sleep_for(
                milliseconds(500)
            );
        }

        // ==================================================
        // HUMAN TURN
        // ==================================================

        else {

            move = getPlayerMove();
        }

        // ==================================================
        // LEGAL MOVE
        // ==================================================

        if(isLegalMove(move, turn)) {

            makeMove(move);

            string notation;

            notation +=
                char('a' + move.fromCol);

            notation +=
                char('8' - move.fromRow);

            notation +=
                char('a' + move.toCol);

            notation +=
                char('8' - move.toRow);

            moveHistory.push_back(notation);

            Color opponent =
                oppositeColor(turn);

            vector<Move> legal =
                generateLegalMoves(opponent);

            // ==============================================
            // CHECKMATE / STALEMATE
            // ==============================================

            if(legal.empty()) {

                refreshScreen();

                if(isKingInCheck(opponent)) {

                    cout << "\nCHECKMATE!\n";

                    if(turn == WHITE)
                        cout << "WHITE WINS!\n";
                    else
                        cout << "BLACK WINS!\n";
                }

                else {

                    cout << "\nSTALEMATE!\n";
                }

                break;
            }

            // ==============================================
            // CHECK
            // ==============================================

            if(isKingInCheck(opponent)) {

                refreshScreen();

                cout << "\nCHECK!\n";

                this_thread::sleep_for(
                    milliseconds(800)
                );
            }

            turn = opponent;
        }

        // ==================================================
        // ILLEGAL MOVE
        // ==================================================

        else {

            refreshScreen();

            cout << "\nILLEGAL MOVE!\n";

            this_thread::sleep_for(
                milliseconds(1200)
            );
        }

        // ==================================================
        // TIMEOUT
        // ==================================================

        if(whiteTime <= 0) {

            refreshScreen();

            cout << "\nWHITE LOST ON TIME!\n";
            cout << "BLACK WINS!\n";

            break;
        }

        if(blackTime <= 0) {

            refreshScreen();

            cout << "\nBLACK LOST ON TIME!\n";
            cout << "WHITE WINS!\n";

            break;
        }
    }

    gameRunning = false;

    timer.join();

    return 0;
}