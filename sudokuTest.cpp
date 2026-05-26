#include <gtest/gtest.h>
#include <iostream>
#include<regex>
#include<vector>


struct Square{
    int value;
    bool modifiable;
};

struct Row{
    Square squares[9];
};

struct Grid{
    Row rows[9];
};

struct Coordinate{
    int row;
    int column;
};

struct Move{
    Square square;
    Coordinate coordiante;
};

struct MovesList{
    Move move;
    MovesList* nextMove;
};

struct Level{
    int levelNumber;
    Grid grid;
    MovesList* movesListHead = nullptr;
};

enum GameMenuActions{
    GetCoordinate,
    PutNumber,
    Reset,
    Undo,
    Hint,
    Menu,
    Quit,
    InvalidGameAction
};

Square getSquare(const Grid& grid, const Coordinate& coordinate){
    return grid.rows[coordinate.row].squares[coordinate.column];
}

void addToMovesList(const Grid& grid, Level& level, const Coordinate& coordinate){
    
    Move newMove;
    newMove.square = getSquare(grid, coordinate);
    newMove.coordiante = coordinate;
    
    MovesList* newNode = new MovesList();
    newNode->move = newMove;
    newNode->nextMove = nullptr;
    
    // If the moves list head is null, assign the newly created node to the head
    if(!level.movesListHead){
        level.movesListHead = newNode;
    }else{
        // If the moves list head is not null, find the last element(tail)
        MovesList* tail = level.movesListHead;
        while(tail->nextMove){
            tail = tail->nextMove;
        }

        // If the last move is the same as the new move, do NOT add the new move
        if(!(newNode->move.coordiante.row == tail->move.coordiante.row &&
                newNode->move.coordiante.column == tail->move.coordiante.column &&
                newNode->move.square.value == tail->move.square.value)){
            
            /*
            The last move in the list and the new move are not the same
            so add the move to the list.
            */
            tail->nextMove = newNode;

        }
        
    }
    
}

void setSquare(Grid& grid, Level& level, const Coordinate& coordinate, int value, bool modifiable, bool addToMovesHistory){
    try{
        if(value > -1 && value < 10){    
            grid.rows[coordinate.row].squares[coordinate.column].value = value;
            grid.rows[coordinate.row].squares[coordinate.column].modifiable = modifiable;
           
            if(addToMovesHistory && modifiable) addToMovesList(grid, level, coordinate);

        }else{
            throw(value);
        }
        
    }catch(int invalidValue){
        std::cout << "Sudoku square cannot have '" << invalidValue << "' as a value.\n";
    }
}

void popMovesList(Level& level){
    
    // Return the function and do nothing if the moves list is empty
    if (!level.movesListHead) return;

    // If there is only one element in the list
    if (!level.movesListHead->nextMove) {
        delete level.movesListHead;
        level.movesListHead = nullptr;
        return;
    }

    // If there is more than one element in the list
    MovesList* prev = nullptr;
    MovesList* tail = level.movesListHead;
    while (tail->nextMove) {
        prev = tail;
        tail = tail->nextMove;
    }

    // Deleting the tail
    if (prev) {
        delete prev->nextMove;
        prev->nextMove = nullptr;
    }
}

Grid applyMoves(Level& level, Grid& grid){
    
    MovesList* curMove = level.movesListHead;
    grid = level.grid;

    while(curMove) {
        setSquare(grid, level, curMove->move.coordiante, curMove->move.square.value,
          curMove->move.square.modifiable, false);

        curMove = curMove->nextMove;
    }
    
    return grid;
}

void undo(Grid& grid, Level& level){
    if(level.movesListHead){
        grid = level.grid; 
        popMovesList(level);
        applyMoves(level, grid);
    }else{
        std::cout << "No moves left to undo!\n";
    }

}

// The defines below are the ansi codes for beginning and closing an underlined section
#define UNDERLINE "\033[4m"
#define CLOSEUNDERLINE "\033[0m"
void printGrid(const Grid& grid){

    std::cout << "\nBoard:\n-The underlined numbers cannot be changed\n-Value '0' represents an empty square\n\n";
    std::string rowSeperator = "   -";
    for(int i = 0; i < 20; i++){
        if(i == 5 || i == 13) rowSeperator += " ";
        else rowSeperator+= "-";
    } 

    std::string columnSeperator = "| ";

    std::cout <<  "   1 2 3   4 5 6   7 8 9\n\n";
    
    for(int i = 0; i < 9; i++){
        std::cout <<  std::to_string(i+1) + "  ";
        for(int j = 0; j < 9; j++){
            Coordinate coordinate = {i, j}; 
            if(!getSquare(grid, coordinate).modifiable) std::cout << UNDERLINE
             << getSquare(grid, coordinate).value << CLOSEUNDERLINE << " ";
            else std::cout << getSquare(grid, coordinate).value << " ";
            if(j % 3 == 2 && j < 8){
                std::cout <<  columnSeperator;
            }
            
        }
        std::cout << "\n";
        if(i % 3 == 2 && i < 8) std::cout <<  rowSeperator << "\n";    
    }
    std::cout << "\n";

    std::string msg = "Choose an option or enter a square's coordinates:\n";
    msg += "- Stick to the follwing format when entering square coordinates: <row><column>\n";
    msg += "- \'undo\' to undo your last move\n";
    msg += "- \'reset\' to reset the board(you can NOT undo a reset)\n";
    msg += "- \'hint<row><column>\' to reset the board\n";
    msg += "- \'menu\' to go back to the main menu\n";
    msg += "- \'q\' to close the game\n";

    std::cout << msg;
}

GameMenuActions parseGameMenuOptions(const std::string& input){
    
    std::regex numberReg("^\\s*[1-9] ?[1-9]\\s*$");
    if (std::regex_match(input, numberReg)) return GetCoordinate;

    std::regex resetReg("^\\s*[Rr][Ee][Ss][Ee][Tt]\\s*$");
    if (std::regex_match(input, resetReg)) return Reset;

    std::regex undoReg("^\\s*[Uu][Nn][Dd][Oo]\\s*$");
    if (std::regex_match(input, undoReg)) return Undo;

    std::regex hintReg("^\\s*[Hh][Ii][Nn][Tt] ?\\d ?\\d\\s*$");
    if (std::regex_match(input, hintReg)) return Hint;

    std::regex backReg("^\\s*[Mm][Ee][Nn][Uu]\\s*$");
    if (std::regex_match(input, backReg)) return Menu;

    std::regex exitReg("^\\s*[Qq]\\s*$");
    if (std::regex_match(input, exitReg)) return Quit;

    return InvalidGameAction;
}

GameMenuActions parsePutNumberMenu(const std::string& input){
    std::regex numberReg("^\\s*\\d\\s*$");
    if (std::regex_match(input, numberReg)) return PutNumber;

    std::regex backReg("^\\s*[Bb]\\s*$");
    if (std::regex_match(input, backReg)) return Menu;

    std::regex quitReg("^\\s*[Qq]\\s*$");
    if (std::regex_match(input, quitReg)) return Quit;

    return InvalidGameAction;
}

void reset(Level& level, Grid& grid){
    grid = level.grid;
    level.movesListHead = nullptr;
    applyMoves(level, grid);
}

void printGameMenu(Grid& curGrid, Level levels[], int levelIndex);
void printPutNumberMenu(Grid& curGrid, Level levels[], int levelIndex, Coordinate coordinate){
    
    std::string msg = "Enter a number from 1-9 to put in square(" +
        std::to_string(coordinate.row + 1) + "," + std::to_string(coordinate.column + 1) + "):\n";
    msg += "- Enter '0' to remove a number from a square\n";
    msg += "- \'b\' to go back to the previous menu\n";
    msg += "- \'q\' to close the game\n";

        std::cout << msg;
        std::cout << "> ";

        std::string input;
        std::getline(std::cin, input);
    
        switch (parsePutNumberMenu(input))
        {
        case PutNumber:
            setSquare(curGrid, levels[levelIndex], coordinate, std::stoi(input), true, true);
            printGameMenu(curGrid, levels, levelIndex);
            break;

        case Menu:
            return;
            break;

        case Quit:
            exit(0);
            break;

        case InvalidGameAction:
            std::cout << "Invalid option!\n";
            printPutNumberMenu(curGrid, levels, levelIndex, coordinate);
        default:
            std::cout << "invalid option\n";
            break;
        }
    
    
}

Coordinate parseCoordinates(const std::string& input){
    Coordinate coordinate;

    coordinate.row = input[0] - '0';
    coordinate.row--;

    coordinate.column = input[1] - '0';
    coordinate.column--;

    return coordinate;
}

bool checkRows(const Grid& grid){
    for (int i = 0; i < 9; i++){
        bool isRepeated[9] = {false};
        for(int j = 0; j < 9; j++){
            Coordinate coordinate = {i, j};
            int value = getSquare(grid, coordinate).value ;
            if(isRepeated[value - 1]) return false;
            else isRepeated[value - 1] = true;
        }
    }
    return true;
}

bool checkColumns(const Grid& grid){
    for (int i = 0; i < 9; i++){
        bool isRepeated[9] = {false};
        for(int j = 0; j < 9; j++){
            Coordinate coordinate = {j, i};
            int value = getSquare(grid, coordinate).value ;
            if(isRepeated[value - 1]) return false;
            else isRepeated[value - 1] = true;
        }
    }
    return true;
}

bool checkBlocks(const Grid& grid){
    // Iterating over each 3*3 block
    for(int i = 0; i < 3; i++){
        for(int j = 0; j < 3; j++){
            bool isRepeated[9] = {false};
            int startRow = i * 3;
            int startCol = j * 3;

            // Iterating over each square of the block
            for(int row = 0; row < 3; row++){
                for(int col = 0; col < 3; col++){
                    Coordinate coordiante = {startRow + row, startCol + col};
                    int value = getSquare(grid, coordiante).value;
                    if(isRepeated[value - 1]) return false;
                    else isRepeated[value - 1] = true;
                }
            }

        }
    }
    return true;
}

bool isGridSolved(const Grid& grid){
    for(Square square: grid.rows->squares){
        if(square.value == 0) return false;
    }
    return checkRows(grid) && checkColumns(grid) && checkBlocks(grid);
}

std::vector<int> getPossibleValues(const Grid& grid, const Coordinate& coordinate){

    bool isNumberRepeated[9] = {false};
    
    int row = coordinate.row;
    int col = coordinate.column;

    for(int i = 0; i < 9; i++){ 
        Coordinate coordinateRow = {i, col};
        int rowIterator = getSquare(grid, coordinateRow).value;
        
        Coordinate coordinateCol = {row, i};
        int colIterator = getSquare(grid, coordinateCol).value;

        if(rowIterator > 0 && rowIterator < 10) isNumberRepeated[rowIterator - 1] = true; 
        if(colIterator > 0 && colIterator < 10) isNumberRepeated[colIterator - 1] = true; 
    }

    int startRow = std::floor(row / 3) * 3;
    int startCol = std::floor(col / 3) * 3;

    for (int i = startRow; i < startRow + 3; i++) {
        for (int j = startCol; j < startCol + 3; j++) {
            Coordinate coordinate = {i, j};
            int value = getSquare(grid, coordinate).value;

            if (value > 0 && value < 10) {
                isNumberRepeated[value - 1] = true;
            }
        }
    }

    std::vector<int> values;
    for(int i = 0; i < 9; i++){
        if(!isNumberRepeated[i]) values.push_back(i+1);
    }
    
    return values;
}

void printHint(const Level& level, const Grid& grid, const Coordinate& coordinate){

    std::vector<int> solutions = getPossibleValues(grid, coordinate);
    std::cout << "The possible values: ";
    for(auto i: solutions){
        std::cout << i << " ";
    }
    std::cout << "\n";
}

void printMainMenu(Level levels[], int size);
void printGameMenu(Grid& curGrid, Level levels[], int levelIndex){
    
    Level level = levels[levelIndex];

    printGrid(curGrid);

    while(true) {    
        
        if(isGridSolved(curGrid)){
            std::cout << "-------------------------------------\n" <<
                "You solved puzzle #" << levelIndex + 1 << "!\n" <<
                "-------------------------------------\n"; 
            reset(level, curGrid);
            printMainMenu(levels, 10);
        }

        std::cout << "> ";
        std::string input;
        std::getline(std::cin, input);

        input.erase(std::remove_if(input.begin(), input.end(), ::isspace), input.end());
    
        switch (parseGameMenuOptions(input))
        {
            case GetCoordinate:{
                
                Coordinate coordinate = parseCoordinates(input);
                if(getSquare(curGrid, coordinate).modifiable){
                    printPutNumberMenu(curGrid, levels, levelIndex, coordinate);
                    

                } else {
                    std::cout << "WARNING! The value (" <<  getSquare(curGrid, coordinate).value <<
                    ") in square(" << coordinate.row + 1 << "," << coordinate.column + 1 <<  ") is not modifiable!\n\n";
                }
                break;
            }
            case Reset:
                reset(level, curGrid);
                printGrid(curGrid);
                break;

            case Undo:
                undo(curGrid, level);
                printGrid(curGrid);
                break;

            case Hint:{
                Coordinate coordinate = parseCoordinates(input.substr(4, 2));
                if(getSquare(curGrid, coordinate).modifiable){
                    printHint(level, curGrid, coordinate);
                    //printGrid(curGrid);
                } else {
                    std::cout << "WARNING! The value (" <<  getSquare(curGrid, coordinate).value <<
                    ") in square(" << coordinate.row + 1 << "," << coordinate.column + 1 <<  ") is not modifiable!\n\n";
                }
                break;
            }

            case Menu:
                printMainMenu(levels, 10);
                break;

            case Quit:
                exit(0);
                break;

            case InvalidGameAction:
                std::cout << "invalid option!\n";
                break;
            default:
                std::cout << "invalid option\n";
                break;
        }
    }
    std::cout << "out of the while\n";
}

int parseMainMenuOptions(const std::string& input){
    try{
        std::regex reg("([0-9]|10)");

        if(std::regex_match(input, reg)){
            return std::stoi(input);
        }
    }catch (std::invalid_argument const& e) {
        
    }
    return -1;
}

void printMainMenu(Level levels[], int size){
    
    std::string msg = "Select a level(1 - 10):\n";
    
    for(int i = 0; i < size; i++){
        msg += std::to_string(i + 1) + ") Level " + std::to_string(i + 1) + "\n";
    }
    msg += "0) Exit\n";
    std::cout << msg;
    
    std::string input;
    std::cout << "> ";

    std::getline(std::cin, input);
    input.erase(std::remove_if(input.begin(), input.end(), ::isspace), input.end());
    
    if(parseMainMenuOptions(input) != -1){

        if(!parseMainMenuOptions(input)) exit(0);
        
        int levelIndex = std::stoi(input) - 1;
        Grid& curGrid = levels[levelIndex].grid;
        if(!levels[levelIndex].movesListHead) applyMoves(levels[levelIndex], curGrid); 

        if(isGridSolved(curGrid)) reset(levels[levelIndex], curGrid);
        
        printGameMenu(curGrid, levels, levelIndex);
        printMainMenu(levels, size);
    } else {
        std::cout << "Invalid option!\n";
        printMainMenu(levels, size);
    }
    
}

Grid generateGrid(const int squares[9][9], Level& level){
    Grid grid;
    for(int i = 0; i < 9; i++){
        for(int j = 0; j < 9; j++){
            Coordinate coordinate = {i, j};
            setSquare(grid, level, coordinate, squares[i][j], squares[i][j] ? false: true, false);
        }
    }
    return grid;
}

void loadLevels(Level levels[], int size){

    //All the sudoku puzzles have been taken from sudoku.com
    int grid0[9][9] = {
      {5, 3, 4, 6, 7, 8, 9, 1, 2},
      {6, 7, 2, 1, 9, 5, 3, 4, 8},
      {1, 9, 8, 3, 4, 2, 5, 6, 7},

      {8, 5, 9, 7, 6, 1, 4, 2, 3},
      {4, 2, 6, 8, 5, 3, 7, 9, 1},
      {7, 1, 3, 9, 2, 4, 8, 5, 6},

      {9, 6, 1, 5, 3, 7, 2, 8, 4},
      {2, 8, 7, 4, 1, 9, 6, 3, 5},
      {3, 4, 5, 2, 8, 6, 1, 0, 0}
    };
    levels[0].grid = generateGrid(grid0, levels[0]);
    
    int grid1[9][9] = {
      {0, 3, 4, 6, 7, 8, 9, 1, 2},
      {6, 0, 2, 1, 9, 5, 3, 4, 8},
      {1, 9, 8, 3, 4, 2, 5, 6, 7},

      {8, 5, 9, 7, 6, 1, 4, 2, 3},
      {4, 2, 6, 8, 5, 3, 7, 9, 1},
      {7, 1, 3, 9, 2, 4, 8, 5, 6},

      {9, 6, 1, 5, 3, 7, 2, 8, 4},
      {2, 8, 7, 4, 1, 9, 6, 3, 5},
      {3, 4, 5, 2, 8, 6, 1, 0, 0}
    };

    levels[1].grid = generateGrid(grid1, levels[1]);
    
    int grid2[9][9] = {
      {0, 8, 0, 6, 0, 7, 0, 0, 1},
      {6, 1, 0, 5, 9, 0, 8, 0, 0},
      {2, 0, 0, 0, 0, 3, 6, 4, 0},

      {0, 0, 0, 1, 0, 5, 4, 0, 0},
      {0, 0, 0, 0, 6, 0, 2, 0, 8},
      {0, 0, 0, 0, 4, 8, 0, 0, 3},

      {0, 7, 0, 4, 0, 1, 9, 0, 2},
      {0, 2, 9, 7, 3, 6, 1, 0, 0},
      {0, 6, 1, 9, 0, 2, 0, 7, 4},
    };
    levels[2].grid = generateGrid(grid2, levels[2]);

    int grid3[9][9] = {
      {9, 0, 3, 0, 0, 8, 4, 0, 0},
      {0, 5, 0, 1, 0, 7, 0, 0, 3},
      {6, 8, 7, 3, 0, 2, 9, 0, 0},

      {0, 0, 0, 6, 0, 0, 0, 0, 0},
      {5, 3, 8, 2, 0, 0, 0, 0, 0},
      {1, 0, 2, 0, 0, 4, 0, 9, 0},

      {3, 0, 0, 9, 0, 6, 0, 7, 0},
      {7, 2, 6, 8, 5, 1, 0, 4, 0},
      {0, 0, 0, 4, 0, 3, 2, 5, 0},
    };
    levels[3].grid = generateGrid(grid3, levels[3]);

    int grid4[9][9] = {
      {0, 0, 6, 0, 1, 0, 0, 8, 4},
      {0, 0, 8, 0, 9, 4, 0, 0, 0},
      {9, 4, 0, 0, 0, 0, 6, 1, 3},

      {0, 0, 1, 4, 0, 9, 8, 0, 2},
      {0, 0, 0, 2, 8, 0, 7, 0, 5},
      {4, 8, 0, 0, 3, 0, 0, 0, 6},

      {5, 1, 4, 9, 0, 6, 0, 0, 8},
      {3, 0, 0, 0, 0, 8, 4, 0, 9},
      {0, 0, 0, 0, 4, 7, 0, 6, 0},
    };
    levels[4].grid = generateGrid(grid4, levels[4]);

    int grid5[9][9] = {
      {0, 9, 3, 0, 7, 4, 0, 0, 5},
      {5, 0, 0, 8, 0, 0, 0, 9, 1},
      {8, 0, 7, 1, 0, 0, 0, 4, 3},

      {0, 0, 9, 0, 0, 1, 5, 8, 6},
      {0, 0, 2, 0, 0, 5, 4, 0, 0},
      {3, 5, 8, 0, 0, 7, 0, 1, 0},

      {4, 3, 0, 0, 0, 8, 6, 2, 0},
      {0, 0, 0, 0, 0, 0, 0, 0, 0},
      {9, 8, 1, 0, 0, 2, 3, 7, 0}
    };
    levels[5].grid = generateGrid(grid5, levels[5]);

    int grid6[9][9] = {
      {7, 8, 0, 3, 4, 0, 9, 6, 5},
      {4, 5, 0, 8, 1, 9, 0, 2, 3},
      {2, 9, 0, 0, 0, 0, 1, 0, 0},

      {0, 0, 4, 9, 0, 7, 0, 5, 0},
      {0, 3, 0, 0, 0, 0, 6, 0, 0},
      {0, 1, 5, 2, 3, 0, 0, 0, 0},

      {0, 0, 9, 0, 7, 0, 0, 0, 0},
      {0, 4, 0, 0, 0, 0, 0, 3, 7},
      {0, 0, 0, 1, 0, 3, 4, 0, 6},
    };
    levels[6].grid = generateGrid(grid6, levels[6]);
    
    int grid7[9][9] = {
      {0, 3, 0, 0, 7, 0, 0, 8, 5},
      {5, 9, 8, 0, 6, 2, 7, 0, 4},
      {7, 0, 0, 0, 0, 0, 0, 0, 0},

      {4, 2, 0, 9, 0, 0, 0, 6, 8},
      {6, 0, 0, 2, 5, 4, 0, 9, 0},
      {0, 0, 5, 0, 8, 0, 3, 0, 2},

      {8, 0, 7, 0, 4, 0, 0, 2, 6},
      {0, 0, 9, 7, 0, 0, 0, 0, 0},
      {2, 0, 0, 8, 0, 0, 4, 7, 3},
    };
    levels[7].grid = generateGrid(grid7, levels[7]);

    int grid8[9][9] = {
      {5, 6, 0, 0, 1, 0, 0, 0, 0},
      {0, 0, 0, 7, 0, 0, 9, 1, 0},
      {1, 0, 0, 0, 5, 2, 0, 0, 3},

      {8, 5, 0, 6, 0, 0, 0, 0, 0},
      {9, 0, 0, 0, 0, 0, 0, 7, 1},
      {4, 0, 0, 0, 0, 0, 2, 0, 0},

      {6, 0, 0, 9, 0, 4, 0, 3, 2},
      {7, 0, 0, 0, 0, 1, 5, 0, 0},
      {2, 0, 0, 0, 3, 0, 0, 6, 4},
    };
    levels[8].grid = generateGrid(grid8, levels[8]);

    int grid9[9][9] = {
      {0, 0, 8, 0, 0, 0, 5, 0, 0},
      {0, 6, 3, 0, 0, 0, 0, 0, 9},
      {4, 1, 5, 0, 0, 9, 0, 7, 0},

      {0, 0, 0, 1, 3, 0, 0, 8, 0},
      {8, 0, 0, 9, 0, 0, 2, 0, 7},
      {0, 0, 0, 0, 0, 0, 6, 0, 0},

      {0, 5, 0, 6, 0, 0, 8, 3, 0},
      {0, 0, 0, 8, 1, 0, 0, 0, 0},
      {2, 0, 4, 3, 0, 7, 1, 9, 0},
    };
    levels[9].grid = generateGrid(grid9, levels[9]);

    for(int i = 0; i < 10; i ++){
      applyMoves(levels[i], levels[i].grid);
    }
}


//Tests about parsing the user's inputs in the main menu
TEST(sudokuTest, parse_mainmenu_test1) {
  std::string input = "2";
  ASSERT_EQ(2, parseMainMenuOptions(input));
}  
TEST(sudokuTest, parse_mainmenu_test2) {
  std::string input = "test";
  ASSERT_EQ(-1, parseMainMenuOptions(input));
}

//Tests about parsing the user's inputs in the game menu
TEST(sudokuTest, parse_gamemenu_test1) {
  std::string input = "11";
  ASSERT_EQ(GetCoordinate, parseGameMenuOptions(input));
}
TEST(sudokuTest, parse_gamemenu_test2) {
  std::string input = "menu";
  ASSERT_EQ(Menu, parseGameMenuOptions(input));
}
TEST(sudokuTest, parse_gamemenu_test3) {
  std::string input = "q";
  ASSERT_EQ(Quit, parseGameMenuOptions(input));
}
TEST(sudokuTest, parse_gamemenu_test4) {
  std::string input = "test";
  ASSERT_EQ(InvalidGameAction, parseGameMenuOptions(input));
}

//Tests about parsing the user's inputs in the put number menu
TEST(sudokuTest, parse_put_number_menu_test1) {
  std::string input = "1";
  ASSERT_EQ(PutNumber, parsePutNumberMenu(input));
}

//Tests about changing the value of a square
TEST(sudokuTest, set_square_test1) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[0];
  Coordinate coordinate = {8, 8};
  
  int value = 9;

  setSquare(level.grid, level, coordinate, value, true, true);
  Square square = getSquare(level.grid, coordinate);

  ASSERT_EQ(value, square.value);
}
TEST(sudokuTest, set_square_test2) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[0];
  Coordinate coordinate = {8, 8};
  
  int value = 9;

  setSquare(level.grid, level, coordinate, value, false, true);
  Square square = getSquare(level.grid, coordinate);

  ASSERT_EQ(false, square.modifiable);
}

//Tests related to the undo function
TEST(sudokuTest, undo_grid_test1) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[0];
  Grid grid = level.grid;
  Coordinate coordinate = {8, 8};
  
  Square oldSquare = getSquare(grid, coordinate);

  int value = 9;

  setSquare(grid, level, coordinate, value, true, true);

  undo(grid, level);

  Square newSquare = getSquare(grid, coordinate);

  ASSERT_EQ(newSquare.value, oldSquare.value);
}

TEST(sudokuTest, undo_grid_test2) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[1];
  Grid grid = level.grid;
  Coordinate coordinate1 = {8, 8};
  
  Square oldSquare = getSquare(grid, coordinate1);

  int value1 = 9;

  setSquare(grid, level, coordinate1, value1, true, true);

  Coordinate coordinate2 = {0, 0};
  
  int value2 = 1;

  setSquare(grid, level, coordinate2, value2, true, true);
  
  undo(grid, level);
  undo(grid, level);
  
  Square newSquare = getSquare(grid, coordinate1);

  ASSERT_EQ(newSquare.value, oldSquare.value);
}

//Test that examines the reset feature
TEST(sudokuTest, reset_grid_test) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[1];
  Grid grid = level.grid;
  
  Coordinate coordinate1 = {8, 8};
  Coordinate coordinate2 = {0, 0};
  Square oldSquare1 = getSquare(grid, coordinate1);
  Square oldSquare2 = getSquare(grid, coordinate2);
  int value1 = 9;
  int value2 = 1;

  setSquare(grid, level, coordinate1, value1, true, true);  
  setSquare(grid, level, coordinate2, value2, true, true);
  
  reset(level, grid);
  
  Square newSquare1 = getSquare(grid, coordinate1);
  Square newSquare2 = getSquare(grid, coordinate2);

  ASSERT_EQ(newSquare1.value, oldSquare1.value);
  ASSERT_EQ(newSquare2.value, oldSquare2.value);
}

//Test that examines whether a grid is solved or not
TEST(sudokuTest, is_grid_solved_test1) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[1];
  Grid grid = level.grid;
  
  Coordinate coordinate1 = {8, 8};
  Coordinate coordinate2 = {0, 0};
  int value1 = 9;
  int value2 = 1;

  setSquare(grid, level, coordinate1, value1, true, true);  
  setSquare(grid, level, coordinate2, value2, true, true);

  ASSERT_EQ(isGridSolved(grid), false);
}
TEST(sudokuTest, is_grid_solved_test2) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[0];
  Grid grid = level.grid;
  
  Coordinate coordinate1 = {8, 7};
  Coordinate coordinate2 = {8, 8};
  int value1 = 7;
  int value2 = 9;

  setSquare(grid, level, coordinate1, value1, true, true);  
  setSquare(grid, level, coordinate2, value2, true, true);
  Coordinate c = {0, 0};
  ASSERT_EQ(checkBlocks(grid), true);
  ASSERT_EQ(checkRows(grid), true);
  ASSERT_EQ(checkColumns(grid), true);
  ASSERT_EQ(isGridSolved(grid), true);
}

//Tests related to the hint feature
TEST(sudokuTest, hint_test1) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[0];
  Grid grid = level.grid;
  
  Coordinate coordinate1 = {8, 7};
  Coordinate coordinate2 = {8, 8};
  int value1 = 7;
  int value2 = 9;

  std::vector hints1 = getPossibleValues(grid, coordinate1);
  std::vector hints2 = getPossibleValues(grid, coordinate2);

  ASSERT_EQ(hints1.size(), 1);
  ASSERT_EQ(hints1[0], value1);

  ASSERT_EQ(hints2.size(), 1);
  ASSERT_EQ(hints2[0], value2);
}
TEST(sudokuTest, hint_test2) {
  Level levels[10];
  loadLevels(levels, 10);
  Level level = levels[2];
  Grid grid = level.grid;
  
  Coordinate coordinate = {8, 4};
  std::vector values = {5, 8};

  std::vector hints = getPossibleValues(grid, coordinate);

  ASSERT_EQ(values.size(), hints.size());
  for(int i = 0; i < values.size(); i++){
    ASSERT_EQ(values[i], hints[i]);
  }
}