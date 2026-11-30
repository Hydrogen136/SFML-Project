// =====================================================================
//  CANDY CRUSH  -  CS1002 Programming Fundamentals, Fall 2026
//  Language: C++   Library: SFML 3 only
//
//  Team:  Member 1 - Abdul Moiz Khan
//         Member 2 - Bisma Fatma
//         Member 3 - Mehruz Shehzad
// =====================================================================

#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <optional>
#include <string>
using namespace std;

// ---------------------------------------------------------------------
//  CONSTANTS
// ---------------------------------------------------------------------
const int   ROWS = 8;
const int   COLS = 8;
const float CELL = 70.f;                 // one cell is 70 x 70 pixels
const float BOARD_X = 20.f;              // top-left corner of the board
const float BOARD_Y = 100.f;
const int   WINDOW_W = 600;
const int   WINDOW_H = 680;
const int   HUD_HEIGHT = 80;             // strip at the top of the window
const int   POINTS_PER_CANDY = 10;       // chains included
const int   NUM_CANDY_TYPES = 6;         // candies are 1..6, 0 = empty

const char* LEVEL_FILE = "level.txt";
const char* SAVE_FILE = "savegame.txt";

// Game states (Feature 7)
const int MENU = 0;
const int PLAYING = 1;
const int GAME_OVER = 2;                 // used for both "GAME OVER" and "YOU WIN"

// Menu options (Feature 7)
const int MENU_NEW_GAME = 0;
const int MENU_CONTINUE = 1;
const int MENU_EXIT = 2;
const int MENU_OPTION_COUNT = 3;

// Keys that handleInput() can report
const int KEY_NONE = 0;
const int KEY_ESCAPE = 1;
const int KEY_ENTER = 2;
const int KEY_UP = 3;
const int KEY_DOWN = 4;

// Bonus: 5 seconds at 60 frames per second
const int HINT_AFTER_FRAMES = 300;

// ---------------------------------------------------------------------
//  GLOBAL VARIABLES
// ---------------------------------------------------------------------
int  board[ROWS][COLS];                  // 0 = empty, 1..6 = candy colour
bool marked[ROWS][COLS];                 // Feature 4: which candies are part of a match

int  score = 0;
int  moves = 0;                          // moves left
int  target = 0;                         // target score
int  selRow = -1, selCol = -1;           // selected candy, -1 = nothing selected

int  gameState = MENU;
int  menuChoice = MENU_NEW_GAME;
bool showNoSaveMsg = false;
bool levelError = false;
bool playerWon = false;
bool exitRequested = false;

// Filled by handleInput() every frame, used by updateGame()
bool clicked = false;
int  clickX = 0, clickY = 0;
int  pressedKey = KEY_NONE;

// Bonus (Hint and Shuffle)
int  idleFrames = 0;
bool hintActive = false;
int  hintR1 = 0, hintC1 = 0, hintR2 = 0, hintC2 = 0;
bool shuffling = false;

sf::Font gFont;                          // loaded once in main()

// ---------------------------------------------------------------------
//  FUNCTION PROTOTYPES
// ---------------------------------------------------------------------
// Feature 1
void handleInput(sf::RenderWindow& window);
void updateGame();
void drawGame(sf::RenderWindow& window);
// Feature 2
bool loadLevel();
// Feature 3
bool cellFromClick(int x, int y, int& row, int& col);
void handleBoardClick(int x, int y);
bool trySwap(int r1, int c1, int r2, int c2);
// Feature 4
int  findMatches();
// Feature 5
void removeMarked();
void dropCandies();
void refillBoard();
void resolveChain();
// Feature 6
void checkWinLose();
// Feature 7
void startNewGame();
void updateMenu();
void updatePlaying();
void updateGameOver();
// Feature 8
void saveGame();
bool loadGame();
void clearSave();
// Bonus
bool findWorkingSwap(int& r1, int& c1, int& r2, int& c2);
void shuffleBoard();
// Drawing helpers
void drawText(sf::RenderWindow& window, const string& str, float x, float y,
    unsigned int size, sf::Color color, bool centered = false);
void drawHUD(sf::RenderWindow& window);
void drawBoard(sf::RenderWindow& window);
void drawMenu(sf::RenderWindow& window);
void drawEndScreen(sf::RenderWindow& window);


// =====================================================================
//  main()
// =====================================================================
int main()
{
    srand((unsigned)time(0));

    if (!gFont.openFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        cout << "Could not load the font C:/Windows/Fonts/arial.ttf" << endl;
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode({ WINDOW_W, WINDOW_H }), "Candy Crush");
    window.setFramerateLimit(60);

    // THE GAME LOOP: input -> update -> draw, 60 times every second
    while (window.isOpen())
    {
        handleInput(window);
        updateGame();
        drawGame(window);

        if (exitRequested)
            window.close();
    }
    return 0;
}


// =====================================================================
//  FEATURE 1 : GAME WINDOW AND GAME LOOP
// =====================================================================
void handleInput(sf::RenderWindow& window)
{
    clicked = false;
    pressedKey = KEY_NONE;

    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
        }
        else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (mouse->button == sf::Mouse::Button::Left)
            {
                clickX = mouse->position.x;
                clickY = mouse->position.y;
                clicked = true;
            }
        }
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            if (key->code == sf::Keyboard::Key::Escape)     pressedKey = KEY_ESCAPE;
            else if (key->code == sf::Keyboard::Key::Enter) pressedKey = KEY_ENTER;
            else if (key->code == sf::Keyboard::Key::Up)    pressedKey = KEY_UP;
            else if (key->code == sf::Keyboard::Key::Down)  pressedKey = KEY_DOWN;
        }
    }
}

void updateGame()
{
    switch (gameState)
    {
    case MENU:      updateMenu();      break;
    case PLAYING:   updatePlaying();   break;
    case GAME_OVER: updateGameOver();  break;
    }
}

void drawGame(sf::RenderWindow& window)
{
    window.clear(sf::Color(15, 15, 35));

    switch (gameState)
    {
    case MENU:
        drawMenu(window);
        break;
    case PLAYING:
        drawHUD(window);
        drawBoard(window);
        if (shuffling)
            drawText(window, "Shuffling...", WINDOW_W / 2.f, 40, 28, sf::Color::White, true);
        break;
    case GAME_OVER:
        drawEndScreen(window);
        break;
    }

    window.display();
}


// =====================================================================
//  FEATURE 2 : BOARD FROM A TEXT FILE
// =====================================================================
bool loadLevel()
{
    ifstream fin(LEVEL_FILE);
    if (!fin.is_open())
    {
        return false;                    // menu shows the error message
    }

    int fileRows, fileCols, fileMoves, fileTarget;
    fin >> fileRows >> fileCols >> fileMoves >> fileTarget;

    // header must be readable and match our board size
    if (fin.fail() || fileRows != ROWS || fileCols != COLS ||
        fileMoves <= 0 || fileTarget <= 0)
    {
        return false;
    }

    // read into a temporary board first, so a bad file cannot ruin board[][]
    int temp[ROWS][COLS];
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            fin >> temp[r][c];
            if (fin.fail() || temp[r][c] < 0 || temp[r][c] > NUM_CANDY_TYPES)
            {
                return false;            // missing or invalid number
            }
        }
    }
    fin.close();

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = temp[r][c];

    moves = fileMoves;
    target = fileTarget;
    return true;
}


// =====================================================================
//  FEATURE 3 : SELECTING AND SWAPPING
// =====================================================================

// Turns pixels into a cell. Returns false if the click is outside the board.
bool cellFromClick(int x, int y, int& row, int& col)
{
    // click is outside the board, so say false
    if (x < BOARD_X || x >= BOARD_X + COLS * CELL)
    {
        return false;
    }
    if (y < BOARD_Y || y >= BOARD_Y + ROWS * CELL)
    {
        return false;
    }

    // click is inside the board, so find which cell it is
    col = (int)((x - BOARD_X) / CELL);
    row = (int)((y - BOARD_Y) / CELL);

    return true;
}

void handleBoardClick(int x, int y)
{
    int row, col;

    // if the click is not on the board, do nothing
    if (cellFromClick(x, y, row, col) == false)
    {
        return;
    }

    // empty cells cannot be selected
    if (board[row][col] == 0)
    {
        return;
    }

    // first click, nothing is selected yet
    if (selRow == -1)
    {
        selRow = row;
        selCol = col;
        return;
    }

    // how far is the new candy from the selected one?
    int rowDistance = row - selRow;
    int colDistance = col - selCol;

    if (rowDistance < 0)
        rowDistance = -rowDistance;

    if (colDistance < 0)
        colDistance = -colDistance;

    if (rowDistance + colDistance == 1)
    {
        // it is a neighbour (up, down, left or right), so try to swap
        int oldRow = selRow;
        int oldCol = selCol;

        // nothing stays selected after a swap
        selRow = -1;
        selCol = -1;

        trySwap(oldRow, oldCol, row, col);
    }
    else
    {
        // not a neighbour, so select this candy instead
        selRow = row;
        selCol = col;
    }
}

bool trySwap(int r1, int c1, int r2, int c2)
{
    // swap the two candies
    int temp = board[r1][c1];
    board[r1][c1] = board[r2][c2];
    board[r2][c2] = temp;

    // no match made, so swap them back (this does not use a move)
    if (findMatches() == 0)
    {
        temp = board[r1][c1];
        board[r1][c1] = board[r2][c2];
        board[r2][c2] = temp;
        return false;
    }

    // good swap, it uses exactly one move
    moves--;

    // remove, drop and refill until there are no more matches
    resolveChain();

    // check if the player won or lost
    checkWinLose();

    return true;
}


// =====================================================================
//  FEATURE 4 : FINDING MATCHES
// =====================================================================
int findMatches()
{
    // clear marked[][]
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            marked[r][c] = false;

    // rows: three in a row
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c <= COLS - 3; c++)
        {
            if (board[r][c] != 0 &&
                board[r][c] == board[r][c + 1] &&
                board[r][c] == board[r][c + 2])
            {
                marked[r][c] = true;
                marked[r][c + 1] = true;
                marked[r][c + 2] = true;
            }
        }
    }

    // columns: three in a column
    for (int c = 0; c < COLS; c++)
    {
        for (int r = 0; r <= ROWS - 3; r++)
        {
            if (board[r][c] != 0 &&
                board[r][c] == board[r + 1][c] &&
                board[r][c] == board[r + 2][c])
            {
                marked[r][c] = true;
                marked[r + 1][c] = true;
                marked[r + 2][c] = true;
            }
        }
    }

    // count the marked candies
    int count = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (marked[r][c])
                count++;

    return count;
}


// =====================================================================
//  FEATURE 5 : CLEARING, FALLING AND REFILLING
// =====================================================================
void removeMarked()
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            if (marked[r][c])
            {
                board[r][c] = 0;
                score += POINTS_PER_CANDY;
            }
        }
    }
}

void dropCandies()
{
    for (int c = 0; c < COLS; c++)
    {
        int writeRow = ROWS - 1;
        for (int r = ROWS - 1; r >= 0; r--)
        {
            if (board[r][c] != 0)
            {
                board[writeRow][c] = board[r][c];
                if (writeRow != r)
                {
                    board[r][c] = 0;
                }
                writeRow--;
            }
        }
        // everything above writeRow is empty
        for (int r = writeRow; r >= 0; r--)
        {
            board[r][c] = 0;
        }
    }
}

void refillBoard()
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (board[r][c] == 0)
                board[r][c] = rand() % NUM_CANDY_TYPES + 1;
}

void resolveChain()
{
    while (findMatches() > 0)
    {
        removeMarked();
        dropCandies();
        refillBoard();
    }
}


// =====================================================================
//  FEATURE 6 : SCORE, MOVES AND WINNING
// =====================================================================
void checkWinLose()
{
    // player wins if target is reached
    if (score >= target)
    {
        playerWon = true;
        clearSave();
        gameState = GAME_OVER;
    }
    // target not reached and no moves left the player loses
    else if (moves <= 0)
    {
        playerWon = false;
        clearSave();
        gameState = GAME_OVER;
    }
}


// =====================================================================
//  FEATURE 7 : MENU AND GAME STATES
// =====================================================================
void startNewGame()
{
    score = 0;
    selRow = selCol = -1;

    // if level file loads, start playing; otherwise stay on the menu
    if (loadLevel())
    {
        levelError = false;
        gameState = PLAYING;
    }
    else
    {
        levelError = true;
    }
}

void updateMenu()
{
    // delete old messages when the user presses a key
    if (pressedKey != KEY_NONE)
    {
        showNoSaveMsg = false;
        levelError = false;
    }

    // move up
    if (pressedKey == KEY_UP && menuChoice > 0)
    {
        menuChoice--;
    }

    // move down
    if (pressedKey == KEY_DOWN && menuChoice < MENU_OPTION_COUNT - 1)
    {
        menuChoice++;
    }

    // enter pressed, do what is selected
    if (pressedKey == KEY_ENTER)
    {
        if (menuChoice == MENU_NEW_GAME)
        {
            startNewGame();
        }
        else if (menuChoice == MENU_CONTINUE)
        {
            // if there is no save, show the message
            if (loadGame() == false)
            {
                showNoSaveMsg = true;
            }
        }
        else if (menuChoice == MENU_EXIT)
        {
            exitRequested = true;
        }
    }
}

void updatePlaying()
{
    // if the user clicks, let the board handle it
    if (clicked == true)
    {
        handleBoardClick(clickX, clickY);
    }
    // Esc saves the game and goes back to the menu
    // (only if the click did not just end the game)
    else if (pressedKey == KEY_ESCAPE)
    {
        saveGame();
        gameState = MENU;
    }

    // TODO (Bonus): hint timer and shuffle check
}

void updateGameOver()
{
    if (pressedKey == KEY_ENTER)
    {
        gameState = MENU;
    }
}


// =====================================================================
//  FEATURE 8 : SAVE AND CONTINUE
// =====================================================================
void saveGame()
{
    ofstream fout(SAVE_FILE);
    if (!fout.is_open())
    {
        return;
    }

    // score, moves left, target
    fout << score << " " << moves << " " << target << endl;

    // the board
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            fout << board[r][c];
            if (c < COLS - 1)
            {
                fout << " ";
            }
        }
        fout << endl;
    }
    fout.close();
}

bool loadGame()
{
    ifstream fin(SAVE_FILE);

    // no file means no saved game
    if (!fin.is_open())
    {
        return false;
    }

    int savedScore, savedMoves, savedTarget;
    fin >> savedScore >> savedMoves >> savedTarget;

    // an empty file makes this fail
    if (fin.fail())
    {
        return false;
    }

    // read into a temporary array first, so a bad file cannot damage the board
    int temp[ROWS][COLS];
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            fin >> temp[r][c];
            if (fin.fail() || temp[r][c] < 0 || temp[r][c] > NUM_CANDY_TYPES)
            {
                return false;
            }
        }
    }
    fin.close();

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = temp[r][c];

    score = savedScore;
    moves = savedMoves;
    target = savedTarget;

    // nothing is selected after Continue
    selRow = -1;
    selCol = -1;
    gameState = PLAYING;

    return true;
}

void clearSave()
{
    ofstream fout(SAVE_FILE);            // opening for writing empties the file
    fout.close();
}


// =====================================================================
//  BONUS : HINT AND SHUFFLE  (still TODO)
// =====================================================================
bool findWorkingSwap(int& r1, int& c1, int& r2, int& c2)
{
    // TODO (Bonus): try every swap with the right and down neighbour.
    return false;
}

void shuffleBoard()
{
    // TODO (Bonus): refill randomly until no matches and a swap works.
}


// =====================================================================
//  DRAWING  -  ALREADY DONE
// =====================================================================
void drawText(sf::RenderWindow& window, const string& str, float x, float y,
    unsigned int size, sf::Color color, bool centered)
{
    sf::Text text(gFont, str, size);
    text.setFillColor(color);
    if (centered)
    {
        sf::FloatRect b = text.getLocalBounds();
        text.setOrigin({ b.position.x + b.size.x / 2.f, 0.f });
    }
    text.setPosition({ x, y });
    window.draw(text);
}

void drawHUD(sf::RenderWindow& window)
{
    sf::RectangleShape panel({ WINDOW_W - 40.f, HUD_HEIGHT - 20.f });
    panel.setPosition({ 20.f, 10.f });
    panel.setFillColor(sf::Color(25, 25, 55));
    panel.setOutlineThickness(2.f);
    panel.setOutlineColor(sf::Color(90, 90, 150));
    window.draw(panel);

    float third = WINDOW_W / 3.f;
    sf::Color label(150, 150, 190);

    drawText(window, "SCORE", third * 0.5f, 16, 14, label, true);
    drawText(window, to_string(score), third * 0.5f, 36, 26, sf::Color::White, true);

    drawText(window, "MOVES", third * 1.5f, 16, 14, label, true);
    drawText(window, to_string(moves), third * 1.5f, 36, 26, sf::Color::Yellow, true);

    drawText(window, "TARGET", third * 2.5f, 16, 14, label, true);
    drawText(window, to_string(target), third * 2.5f, 36, 26, sf::Color::Green, true);
}

void drawBoard(sf::RenderWindow& window)
{
    sf::Color colors[7] = {
        sf::Color(25, 25, 45),           // 0: empty
        sf::Color::Red,                  // 1
        sf::Color(255, 150, 0),          // 2: orange
        sf::Color::Yellow,               // 3
        sf::Color::Green,                // 4
        sf::Color::Blue,                 // 5
        sf::Color(170, 90, 255)          // 6: purple
    };

    sf::RectangleShape square({ CELL, CELL });
    square.setOutlineThickness(1.f);
    square.setOutlineColor(sf::Color(60, 60, 100));

    sf::CircleShape candy(28.f);
    sf::CircleShape shine(5.f);
    shine.setFillColor(sf::Color(255, 255, 255, 170));

    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            float x = BOARD_X + c * CELL;
            float y = BOARD_Y + r * CELL;

            square.setPosition({ x, y });
            square.setFillColor((r + c) % 2 == 0 ? sf::Color(30, 30, 60) : sf::Color(22, 22, 48));
            window.draw(square);

            bool isHint = hintActive &&
                ((r == hintR1 && c == hintC1) || (r == hintR2 && c == hintC2));
            if (isHint)
            {
                sf::RectangleShape glow({ CELL - 6.f, CELL - 6.f });
                glow.setPosition({ x + 3.f, y + 3.f });
                glow.setFillColor(sf::Color::Transparent);
                glow.setOutlineThickness(3.f);
                glow.setOutlineColor(sf::Color::Yellow);
                window.draw(glow);
            }

            int type = board[r][c];
            if (type >= 1 && type <= NUM_CANDY_TYPES)
            {
                candy.setFillColor(colors[type]);
                candy.setPosition({ x + 7.f, y + 7.f });

                if (r == selRow && c == selCol)
                {
                    candy.setOutlineThickness(4.f);
                    candy.setOutlineColor(sf::Color::White);
                }
                else
                {
                    candy.setOutlineThickness(0.f);
                }
                window.draw(candy);

                shine.setPosition({ x + 20.f, y + 18.f });
                window.draw(shine);
            }
        }
    }
}

void drawMenu(sf::RenderWindow& window)
{
    drawText(window, "CANDY CRUSH", WINDOW_W / 2.f, 120, 56, sf::Color(255, 90, 130), true);
    drawText(window, "Programming Fundamentals Project", WINDOW_W / 2.f, 195, 18,
        sf::Color(150, 150, 190), true);

    const char* options[MENU_OPTION_COUNT] = { "New Game", "Continue", "Exit" };
    for (int i = 0; i < MENU_OPTION_COUNT; i++)
    {
        bool chosen = (i == menuChoice);
        string line = chosen ? string("> ") + options[i] + " <" : string(options[i]);
        drawText(window, line, WINDOW_W / 2.f, 290.f + i * 60.f, 34,
            chosen ? sf::Color::Yellow : sf::Color::White, true);
    }

    if (showNoSaveMsg)
        drawText(window, "No saved game", WINDOW_W / 2.f, 500, 24, sf::Color(255, 120, 120), true);
    if (levelError)
        drawText(window, "Error: level.txt not found", WINDOW_W / 2.f, 540, 24,
            sf::Color(255, 120, 120), true);

    drawText(window, "Up / Down to choose, Enter to select", WINDOW_W / 2.f, 620, 16,
        sf::Color(150, 150, 190), true);
}

void drawEndScreen(sf::RenderWindow& window)
{
    if (playerWon)
        drawText(window, "YOU WIN", WINDOW_W / 2.f, 200, 64, sf::Color::Green, true);
    else
        drawText(window, "GAME OVER", WINDOW_W / 2.f, 200, 64, sf::Color(255, 80, 80), true);

    drawText(window, "Final score: " + to_string(score), WINDOW_W / 2.f, 320, 32,
        sf::Color::White, true);
    drawText(window, "Press Enter", WINDOW_W / 2.f, 420, 26, sf::Color::Yellow, true);
}