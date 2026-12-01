#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <ctime>

using namespace sf;
using namespace std;

// Game states
const int MENU = 0;
const int PLAYING = 1;
const int SCORES = 2;
const int LEVELS = 3;
const int WIN = 4;
const int GAME_OVER = 5;

struct LevelBtn {
    RectangleShape shape;
    Texture texture;
    string levelPath;
};

// Shared game variables (accessible by handleInput, updateGame, drawGame, and main)
int r = 0, c = 0;
vector<vector<int>> bricks;
int scoretxt = 0, lives = 3, option = MENU, level = 1, ballstate = 0;
float paddleX = 250.f, ballX = paddleX + 44.f, ballY = 638.f;
RectangleShape paddle({ 100.f, 14.f });
CircleShape ball(6.f);
RectangleShape bonus({ 24.f, 18.f });

bool bonusActive = false;
int bonusType = 0; // 0 = extra life (+), 1 = wide paddle (W)
int wideTimer = 0; // 600 frames = 10 seconds
bool noSaveMsg = false;

const float BRICK_W = 60.f, BRICK_H = 25.f;
const float BRICKS_Y = 100.f;
const float HUD_H = 50.f;
Color colors[4] = {
    Color(25, 25, 45), // 0: no brick
    Color::Green,      // 1: one hit left
    Color::Yellow,     // 2: two hits left
    Color::Red         // 3: three hits left
};

RectangleShape brick({ BRICK_W - 2, BRICK_H - 2 });

// Game sounds
SoundBuffer brickBuffer;
Sound brickSound(brickBuffer);

SoundBuffer gameOverBuffer;
Sound gameOverSound(gameOverBuffer);

SoundBuffer paddleBuffer;
Sound paddleSound(paddleBuffer);

SoundBuffer lifeLostBuffer;
Sound lifeLostSound(lifeLostBuffer);

SoundBuffer menuBuffer;
Sound menuSound(menuBuffer);

float speed = 5.0f;
Vector2f velocity(0.0f, 0.0f);

// Score and lives text
Font font;
Text scoreText(font, "Score: 0", 24);
Text livesText(font, "Lives: 3", 24);
Text bonusText(font, "+", 15);
Text noSaveText(font, "No saved game", 22);
Text gameOverText(font, "GAME OVER", 48);
Text finalScoreText(font, "Final Score: 0", 30);
Text enterMenuText(font, "Press Enter for Menu", 24);

// Game Menu textures, sprites, and buttons
Texture playbtn, levelbtn, scorebtn, exitbtn, bgTexture, logoTexture, conbtn, wintexture, retrytexture, nxtlvltexture;
Sprite logo(logoTexture);
RectangleShape background({ 600.f, 700.f });
RectangleShape play({ 200.f, 50.f }), continuebtn({ 200.f, 50.f }), scores({ 200.f, 50.f }), levels({ 200.f, 50.f }), exit_btn({ 200.f, 50.f }), retrybtn({ 175.f, 60.f }), nxtlvlbtn({ 175.f, 60.f });
Sprite winSprite(wintexture);
Text winscr(font, "000", 36);
LevelBtn lvlBtns[5];

void directcalc(FloatRect& objectBounds, FloatRect& ballBounds, Vector2f& velocity, float speed) {
    float objectCenter = objectBounds.position.x + objectBounds.size.x / 2.f;
    float ballCenter = ballBounds.position.x + ballBounds.size.x / 2.f;

    float hitOffset = (ballCenter - objectCenter) / (objectBounds.size.x / 2.f);
    hitOffset = clamp(hitOffset, -1.f, 1.f);

    float maxAngle = 60.f * (3.14159265f / 180.f);
    float angle = hitOffset * maxAngle;

    velocity.x = speed * sin(angle);
    //for top bottom brick =1 
    // for left right brick = 2
    if (velocity.y < 0.f)
    {
        velocity.y = speed * cos(angle);
    }
    else
    {

        velocity.y = -speed * cos(angle);
    }
}

void scoresave(int playerscr) {
    int score = 0;
    ifstream scorefile("scores/scores.txt");
    scorefile >> score;
    cout << "Current high score: " << score << endl;
    scorefile.close();
    if (score < playerscr)
    {
        cout << "New high score: " << playerscr << endl;
        ofstream output("scores/scores.txt");
        if (!output.is_open()) {
            cout << "Failed to open scores file" << endl;
            return;
        }
        output << playerscr << endl;
        output.close();
    }

}

bool levelload(int lvl, int& r, int& c, vector<vector<int>>& bricks) {

    string levelFile = "Levels/level" + to_string(lvl) + ".txt";
    ifstream bricksdata(levelFile);

    if (!bricksdata.is_open()) {
        cout << "Failed to load bricks data" << endl;
        return false;
    }

    bricksdata >> r >> c;

    bricks.assign(r, vector<int>(c));

    for (int rows = 0; rows < r; rows++)
    {
        for (int cols = 0; cols < c; cols++)
        {
            bricksdata >> bricks[rows][cols];
        }
    }
    return true;
}

void resetter() {
    bonusActive = false;
    wideTimer = 0;
    ballstate = 0;
    // Reset score
    scoretxt = 0;
    // Reset lives
    lives = 3;

    // Reset paddle
    paddleX = 250.f;
    paddle.setSize({ 100.f, 14.f });
    //setting strings 
    scoreText.setString("Score: " + to_string(scoretxt));
    livesText.setString("Lives: " + to_string(lives));
    //reseting ball and paddle positions
    ballX = paddleX + 44.f;
    ballY = 638.f;
    ball.setPosition({ ballX, ballY });
    paddle.setPosition({ paddleX, 650.f });
    // Reload the selected level
    levelload(level, r, c, bricks);

}

bool wincondition(int r, int c, vector<vector<int>>& bricks) {
    for (int rows = 0; rows < r; rows++)
    {
        for (int cols = 0; cols < c; cols++)
        {
            if (bricks[rows][cols] > 0)
            {
                return false;
            }
        }
    }
    return true;
}

bool loadsavegame(int& lives, int& level, int& scoretxt, int& r, int& c, vector<vector<int>>& bricks) {

    ifstream savefile("savegame.txt");
    if (!savefile.is_open()) {
        cout << "Failed to load saved game data" << endl;
        return false;
    }

    string line;
    if (!getline(savefile, line)) {
        savefile.close();
        return false;
    }

    istringstream header(line);
    if (!(header >> scoretxt >> lives) || lives <= 0) {
        savefile.close();
        return false;
    }

    vector<vector<int>> loadedBricks;
    level = 1;

    while (getline(savefile, line)) {
        istringstream rowStream(line);
        vector<int> rowValues;
        int val;
        while (rowStream >> val) {
            rowValues.push_back(val);
        }
        if (rowValues.size() > 1) {
            loadedBricks.push_back(rowValues);
        }
        else if (rowValues.size() == 1) {
            level = rowValues[0];
        }
    }

    savefile.close();

    if (loadedBricks.empty()) {
        return false;
    }

    r = static_cast<int>(loadedBricks.size());
    c = static_cast<int>(loadedBricks[0].size());
    bricks = loadedBricks;
    return true;
}

// 1. INPUT: Read window events, button clicks, and paddle movement keys
void handleInput(RenderWindow& window) {
    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
            window.close();

        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
        {
            if (option == PLAYING && keyPressed->code == Keyboard::Key::Space && !ballstate)
            {
                ballstate = 1;
                velocity.y = -speed;
                velocity.x = (rand() % 2 == 0) ? -3.f : 3.f;
            }
            else if (option == PLAYING && keyPressed->code == Keyboard::Key::Escape)
            {
                ofstream savefile("savegame.txt");
                if (savefile.is_open())
                {
                    savefile << scoretxt << " " << lives << endl;
                    for (int i = 0; i < r; i++)
                    {
                        for (int j = 0; j < c; j++)
                        {
                            savefile << bricks[i][j] << " ";
                        }
                        savefile << endl;
                    }
                    savefile << level << endl;
                    savefile.close();
                    cout << "Game saved successfully." << endl;
                    velocity = { 0.f, 0.f };
                    option = MENU;
                    ballstate = 0;
                    bonusActive = false;
                    wideTimer = 0;
                    paddle.setSize({ 100.f, 14.f });
                }
                else
                {
                    cout << "Failed to save game." << endl;
                }
            }
            else if ((option == WIN || option == GAME_OVER) && keyPressed->code == Keyboard::Key::Enter)
            {
                option = MENU;
            }
            else if (keyPressed->code == Keyboard::Key::Escape && option != MENU && option != PLAYING)
            {
                option = MENU;
            }
        }

        if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (mousePressed->button == Mouse::Button::Left)
            {
                Vector2f mousePos = window.mapPixelToCoords(mousePressed->position);
                if (option == MENU && play.getGlobalBounds().contains(mousePos))
                {
                    noSaveMsg = false;
                    resetter();
                    velocity = { 0.f, 0.f };

                    option = PLAYING;
                }
                else if (option == MENU && scores.getGlobalBounds().contains(mousePos))
                {
                    noSaveMsg = false;
                    option = SCORES;
                }
                else if (option == WIN && retrybtn.getGlobalBounds().contains(mousePos))
                {
                    option = PLAYING;
                    velocity = { 0.f, 0.f };
                    resetter();
                }
                else if (option == WIN && nxtlvlbtn.getGlobalBounds().contains(mousePos))
                {
                    if (level < 5)
                    {
                        level++;
                    }
                    else {
                        level = 1;
                    }
                    resetter();
                    velocity = { 0.f, 0.f };
                    option = PLAYING;
                }
                else if (option == MENU && continuebtn.getGlobalBounds().contains(mousePos))
                {
                    if (loadsavegame(lives, level, scoretxt, r, c, bricks))
                    {
                        noSaveMsg = false;
                        scoreText.setString("Score: " + to_string(scoretxt));
                        livesText.setString("Lives: " + to_string(lives));
                        paddleX = 250.f;
                        paddle.setSize({ 100.f, 14.f });
                        paddle.setPosition({ paddleX, 650.f });
                        ballX = paddleX + 44.f;
                        ballY = 638.f;
                        ball.setPosition({ ballX, ballY });
                        velocity = { 0.f, 0.f };
                        ballstate = 0;
                        bonusActive = false;
                        wideTimer = 0;
                        option = PLAYING;
                    }
                    else
                    {
                        noSaveMsg = true;
                        cout << "No saved game found. Please start a new game." << endl;
                    }
                }
                else if (option == MENU && levels.getGlobalBounds().contains(mousePos))
                {
                    noSaveMsg = false;
                    option = LEVELS; // Open levels screen
                }
                else if ((option == MENU || option == SCORES) && exit_btn.getGlobalBounds().contains(mousePos))
                {
                    if (option == SCORES)
                    {
                        option = MENU;
                    }
                    else {
                        window.close();
                    }
                }
                else if (option == LEVELS)
                {
                    for (int i = 0; i < 5; i++)
                    {
                        if (lvlBtns[i].shape.getGlobalBounds().contains(mousePos))
                        {
                            if (levelload(i + 1, r, c, bricks))
                            {
                                level = i + 1;
                                cout << "level " << level << " loaded successfully." << endl;
                                option = MENU;
                            }
                        }
                    }
                }
            }
        }
    }

    if (option == PLAYING && (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))) {
        paddleX = paddleX - 8;
        if (paddleX < 0.f)
        {
            paddleX = 0.f;
        }
        paddle.setPosition({ (float)paddleX, 650.f });
        if (!ballstate)
        {
            ballX = paddleX + (paddle.getSize().x - 12.f) / 2.f;
            ballY = 638.f;
            ball.setPosition({ ballX, ballY });
        }
    }
    if (option == PLAYING && (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))) {
        paddleX = paddleX + 8;
        if (paddleX + paddle.getSize().x > 600.f)
        {
            paddleX = 600.f - paddle.getSize().x;
        }
        paddle.setPosition({ (float)paddleX, 650.f });
        if (!ballstate)
        {
            ballX = paddleX + (paddle.getSize().x - 12.f) / 2.f;
            ballY = 638.f;
            ball.setPosition({ ballX, ballY });
        }
    }
}

// 2. UPDATE: Move ball, check brick/paddle/wall collisions, update power-ups, score, lives, and win/loss
void updateGame() {
    switch (option) {
    case MENU:
    {
        if (menuSound.getStatus() != Sound::Status::Playing)
        {
            menuSound.play();
        }
        break;
    }

    case PLAYING:
    {
        menuSound.stop();

        // Wide paddle 10-second timer (600 frames at 60 FPS)
        if (wideTimer > 0)
        {
            wideTimer--;
            if (wideTimer == 0)
            {
                paddle.setSize({ 100.f, 14.f });
            }
        }

        // Move ball in two steps (X first, then Y) and check 4 corners against bricks
        if (ballstate)
        {
            bool brickHitThisFrame[20][20] = { false };

            // Step 1: X movement
            ballX += velocity.x;
            if (ballX < 0.f || ballX + 12.f > 600.f)
            {
                ballX -= velocity.x;
                velocity.x = -velocity.x;
            }
            else
            {
                float cornersX[4] = { ballX, ballX + 11.9f, ballX, ballX + 11.9f };
                float cornersY[4] = { ballY, ballY, ballY + 11.9f, ballY + 11.9f };
                bool hitX = false;

                for (int k = 0; k < 4; k++)
                {
                    float cx = cornersX[k];
                    float cy = cornersY[k];
                    if (cy >= BRICKS_Y && cy < BRICKS_Y + r * BRICK_H && cx >= 0.f && cx < c * BRICK_W)
                    {
                        int row = static_cast<int>(cy - BRICKS_Y) / static_cast<int>(BRICK_H);
                        int col = static_cast<int>(cx) / static_cast<int>(BRICK_W);
                        if (row >= 0 && row < r && col >= 0 && col < c && bricks[row][col] > 0)
                        {
                            hitX = true;
                            if (!brickHitThisFrame[row][col])
                            {
                                brickHitThisFrame[row][col] = true;
                                bricks[row][col]--;
                                if (bricks[row][col] == 0)
                                {
                                    scoretxt += 50;
                                    // Create power-up bonus (0 = extra life '+', 1 = wide paddle 'W')
                                    if (!bonusActive && rand() % 5 == 0)
                                    {
                                        bonus.setPosition({ col * BRICK_W + 18.f, BRICKS_Y + row * BRICK_H + 2.f });
                                        bonusType = rand() % 2;
                                        if (bonusType == 0)
                                        {
                                            bonus.setFillColor(Color::Green);
                                            bonusText.setString("+");
                                        }
                                        else
                                        {
                                            bonus.setFillColor(Color::Cyan);
                                            bonusText.setString("W");
                                        }
                                        bonusActive = true;
                                    }
                                }
                                else
                                {
                                    scoretxt += 10;
                                }
                                scoreText.setString("Score: " + to_string(scoretxt));
                                if (brickSound.getStatus() != Sound::Status::Playing)
                                {
                                    brickSound.play();
                                }
                            }
                        }
                    }
                }

                if (hitX)
                {
                    ballX -= velocity.x;
                    velocity.x = -velocity.x;
                }
            }

            // Step 2: Y movement
            ballY += velocity.y;
            if (ballY < HUD_H)
            {
                ballY -= velocity.y;
                velocity.y = -velocity.y;
            }
            else
            {
                float cornersX[4] = { ballX, ballX + 11.9f, ballX, ballX + 11.9f };
                float cornersY[4] = { ballY, ballY, ballY + 11.9f, ballY + 11.9f };
                bool hitY = false;

                for (int k = 0; k < 4; k++)
                {
                    float cx = cornersX[k];
                    float cy = cornersY[k];
                    if (cy >= BRICKS_Y && cy < BRICKS_Y + r * BRICK_H && cx >= 0.f && cx < c * BRICK_W)
                    {
                        int row = static_cast<int>(cy - BRICKS_Y) / static_cast<int>(BRICK_H);
                        int col = static_cast<int>(cx) / static_cast<int>(BRICK_W);
                        if (row >= 0 && row < r && col >= 0 && col < c && bricks[row][col] > 0)
                        {
                            hitY = true;
                            if (!brickHitThisFrame[row][col])
                            {
                                brickHitThisFrame[row][col] = true;
                                bricks[row][col]--;
                                if (bricks[row][col] == 0)
                                {
                                    scoretxt += 50;
                                    // Create power-up bonus (0 = extra life '+', 1 = wide paddle 'W')
                                    if (!bonusActive && rand() % 5 == 0)
                                    {
                                        bonus.setPosition({ col * BRICK_W + 18.f, BRICKS_Y + row * BRICK_H + 2.f });
                                        bonusType = rand() % 2;
                                        if (bonusType == 0)
                                        {
                                            bonus.setFillColor(Color::Green);
                                            bonusText.setString("+");
                                        }
                                        else
                                        {
                                            bonus.setFillColor(Color::Cyan);
                                            bonusText.setString("W");
                                        }
                                        bonusActive = true;
                                    }
                                }
                                else
                                {
                                    scoretxt += 10;
                                }
                                scoreText.setString("Score: " + to_string(scoretxt));
                                if (brickSound.getStatus() != Sound::Status::Playing)
                                {
                                    brickSound.play();
                                }
                            }
                        }
                    }
                }

                if (hitY)
                {
                    ballY -= velocity.y;
                    velocity.y = -velocity.y;
                }
            }

            ball.setPosition({ ballX, ballY });
        }

        FloatRect paddleBounds = paddle.getGlobalBounds();
        FloatRect ballBounds = ball.getGlobalBounds();

        // Power-up bonus movement
        if (bonusActive)
        {
            bonus.move({ 0.f, 3.f });
            bonusText.setPosition({ bonus.getPosition().x + 5.f, bonus.getPosition().y - 1.f });

            FloatRect bonusBounds = bonus.getGlobalBounds();
            paddleBounds = paddle.getGlobalBounds();

            // Check if paddle catches bonus
            if (paddleBounds.findIntersection(bonusBounds))
            {
                if (bonusType == 0)
                {
                    lives++;
                    livesText.setString("Lives: " + to_string(lives));
                }
                else
                {
                    paddle.setSize({ 150.f, 14.f });
                    wideTimer = 600;
                    if (paddleX + 150.f > 600.f)
                    {
                        paddleX = 450.f;
                        paddle.setPosition({ paddleX, 650.f });
                    }
                }

                bonusActive = false;
            }

            // Remove bonus if it reaches bottom
            if (bonus.getPosition().y > 700.f)
            {
                bonusActive = false;
            }
        }

        // Window boundary checks for paddle
        if (paddleBounds.position.x < 0.f)
        {
            paddleX = 0.f;
            paddle.setPosition({ paddleX, 650.f });
        }
        if (paddleBounds.position.x + paddleBounds.size.x > 600.f)
        {
            paddleX = 600.f - paddleBounds.size.x;
            paddle.setPosition({ paddleX, 650.f });
        }

        if (ballY >= 700.f)
        {
            if (lives > 1)
            {
                lifeLostSound.stop();
                lifeLostSound.play();

                lives--;
                livesText.setString("Lives: " + to_string(lives));
                paddleX = 250.f;
                paddle.setSize({ 100.f, 14.f });
                wideTimer = 0;
                paddle.setPosition({ paddleX, 650.f });
                ballX = paddleX + 44.f;
                ballY = 638.f;
                ball.setPosition({ ballX, ballY });
                velocity = { 0.f, 0.f };
                ballstate = 0;
                bonusActive = false;
            }
            else
            {
                gameOverSound.play();
                scoresave(scoretxt);
                ofstream clearfile("savegame.txt", ios::trunc);
                clearfile.close();
                finalScoreText.setString("Final Score: " + to_string(scoretxt));
                option = GAME_OVER;
                scoretxt = 0;
                lives = 3;
                wideTimer = 0;
                paddle.setSize({ 100.f, 14.f });
                levelload(level, r, c, bricks);
                ballstate = 0;
                bonusActive = false;
            }
        }

        float ballCenterY = ballBounds.position.y + ballBounds.size.y / 2.f;
        float paddleCenterY = paddleBounds.position.y + paddleBounds.size.y / 2.f;

        if (paddleBounds.findIntersection(ballBounds))
        {
            // Only bounce if the ball is moving downward and hasn't already dropped below the paddle's midpoint
            if (velocity.y > 0.f && ballCenterY <= paddleCenterY)
            {
                if (paddleSound.getStatus() != Sound::Status::Playing)
                {
                    paddleSound.play();
                }

                // Snap the ball cleanly onto the top surface of the paddle so it never sinks or double-triggers
                ballY = paddleBounds.position.y - ballBounds.size.y;
                ball.setPosition({ ballX, ballY });
                directcalc(paddleBounds, ballBounds, velocity, speed);
            }
        }

        if (wincondition(r, c, bricks))
        {
            scoresave(scoretxt);
            ofstream clearfile("savegame.txt", ios::trunc);
            clearfile.close();
            winscr.setString(to_string(scoretxt));
            option = WIN;
        }
        break;
    }

    default:
        break;
    }
}

// 3. DRAW: Clear window, render active state shapes/sprites/text, and display
void drawGame(RenderWindow& window) {
    window.clear();
    switch (option) {
    case MENU:
    {
        window.draw(background);
        window.draw(logo);
        window.draw(levels);
        window.draw(exit_btn);
        window.draw(scores);
        window.draw(play);
        window.draw(continuebtn);
        if (noSaveMsg)
        {
            window.draw(noSaveText);
        }
        break;
    }

    case PLAYING:
    {
        window.draw(background);

        // Draw bricks
        for (int rows = 0; rows < r; rows++)
        {
            for (int cols = 0; cols < c; cols++)
            {
                if (bricks[rows][cols] > 0)
                {
                    brick.setFillColor(colors[bricks[rows][cols]]);
                    brick.setOutlineThickness(1.5f);      // White border thickness
                    brick.setOutlineColor(Color::White);
                    brick.setPosition({ cols * BRICK_W + 1, BRICKS_Y + rows * BRICK_H + 1 });
                    window.draw(brick);
                }
            }
        }

        if (bonusActive)
        {
            window.draw(bonus);
            window.draw(bonusText);
        }

        window.draw(paddle);
        window.draw(ball);
        window.draw(scoreText);
        window.draw(livesText);
        break;
    }

    case SCORES:
    {
        int score = 0;
        ifstream scoresFile("scores/scores.txt");
        if (scoresFile.is_open()) {
            scoresFile >> score;
            scoresFile.close();
        }

        window.draw(background);

        Text scoresTitle(font, "Highest score: ", 36);
        scoresTitle.setPosition({ 80.f, 150.f });

        Text plyrscr(font, to_string(score), 36);
        plyrscr.setPosition({ 360.f, 150.f });

        window.draw(scoresTitle);
        window.draw(plyrscr);
        window.draw(exit_btn);
        break;
    }

    case LEVELS:
    {
        window.draw(background);
        for (int i = 0; i < 5; i++)
        {
            window.draw(lvlBtns[i].shape);
        }
        break;
    }

    case WIN:
    {
        window.draw(background);
        window.draw(winSprite);
        window.draw(winscr);
        window.draw(retrybtn);
        window.draw(nxtlvlbtn);
        window.draw(enterMenuText);
        break;
    }

    case GAME_OVER:
    {
        window.draw(background);
        window.draw(gameOverText);
        window.draw(finalScoreText);
        window.draw(enterMenuText);
        break;
    }

    default:
    {
        break;
    }
    }
    window.display();
}

int main() {
    srand(static_cast<unsigned int>(time(0)));

    levelload(level, r, c, bricks);
    paddle.setPosition({ paddleX, 650.f });
    ball.setPosition({ ballX, ballY });

    // Main window
    RenderWindow window(VideoMode({ 600, 700 }), "Block Buster");
    window.setFramerateLimit(60);

    //Game sounds
    // for brick sound
    if (!brickBuffer.loadFromFile("Sounds/brick.wav"))
    {
        cout << "Brick sound failed to load!" << endl;
    }

    // for game over sound
    if (!gameOverBuffer.loadFromFile("Sounds/game over.mp3"))
    {
        cout << "Game Over sound failed to load!" << endl;
    }

    // for paddle sound
    if (!paddleBuffer.loadFromFile("Sounds/paddle.wav"))
    {
        cout << "Paddle sound failed to load!" << endl;
    }

    // for life lost sound
    if (!lifeLostBuffer.loadFromFile("Sounds/life lost.mp3"))
    {
        cout << "Life lost sound failed to load!" << endl;
    }

    // for main menu music
    if (!menuBuffer.loadFromFile("Sounds/Main menu.mp3"))
    {
        cout << "Main menu sound failed to load!" << endl;
    }
    menuSound.setLooping(true);

    //score and lives text
    if (!font.openFromFile("C:\\Windows\\Fonts\\arial.ttf"))
    {
        cout << "Failed to load font" << endl;
        return -1;
    }
    scoreText.setPosition({ 10.f, 10.f });
    livesText.setPosition({ 490.f, 10.f });
    bonusText.setFillColor(Color::Black);
    noSaveText.setFillColor(Color::Red);
    noSaveText.setPosition({ 225.f, 610.f });
    gameOverText.setFillColor(Color::Red);
    gameOverText.setPosition({ 155.f, 220.f });
    finalScoreText.setPosition({ 200.f, 300.f });
    enterMenuText.setFillColor(Color::Yellow);
    enterMenuText.setPosition({ 185.f, 540.f });

    // Game Menu 
    if (!nxtlvltexture.loadFromFile("images/nxtlvlbtn.jpg"))
    {
        cout << "Failed to load play button texture" << endl;
        return -1;
    }
    if (!retrytexture.loadFromFile("images/retrybtn.jpg"))
    {
        cout << "Failed to load play button texture" << endl;
        return -1;
    }
    if (!playbtn.loadFromFile("images/play.jpg")) {
        cout << "Failed to load play button texture" << endl;
        return -1;
    }
    if (!levelbtn.loadFromFile("images/levels.jpg")) {
        cout << "Failed to load level button texture" << endl;
        return -1;
    }
    if (!scorebtn.loadFromFile("images/scores.jpg")) {
        cout << "Failed to load scores button texture" << endl;
        return -1;
    }
    if (!exitbtn.loadFromFile("images/exit.jpg")) {
        cout << "Failed to load exit button texture" << endl;
        return -1;
    }
    if (!bgTexture.loadFromFile("images/bg.jpg")) {
        cout << "Failed to load background texture" << endl;
        return -1;
    }
    if (!logoTexture.loadFromFile("images/logo.png"))
    {
        cout << "Failed to load logo" << endl;
        return -1;
    }
    if (!conbtn.loadFromFile("images/continue.jpg"))
    {
        cout << "Failed to load continue button texture" << endl;
        return -1;
    }

    logo.setTexture(logoTexture, true);
    logo.setScale({ 0.30f, 0.30f });
    logo.setPosition({ 70.f, 30.f });

    background.setPosition({ 0.f, 0.f });
    background.setTexture(&bgTexture);

    play.setPosition({ 200.f, 300.f });
    play.setTexture(&playbtn);
    continuebtn.setPosition({ 200.f, 360.f });
    continuebtn.setTexture(&conbtn);
    scores.setPosition({ 200.f, 420.f });
    scores.setTexture(&scorebtn);
    levels.setPosition({ 200.f, 480.f });
    levels.setTexture(&levelbtn);
    exit_btn.setPosition({ 200.f, 540.f });
    exit_btn.setTexture(&exitbtn);
    retrybtn.setPosition({ 220.f, 380.f });
    retrybtn.setTexture(&retrytexture);
    nxtlvlbtn.setPosition({ 220.f, 440.f });
    nxtlvlbtn.setTexture(&nxtlvltexture);

    if (!wintexture.loadFromFile("images/windialog.jpg")) {
        cout << "Failed to load win texture" << endl;
        return -1;
    }
    wintexture.setSmooth(true);
    (void)wintexture.generateMipmap();

    winSprite.setTexture(wintexture, true);

    // Scale uniformly using the height so the aspect ratio never stretches
    Vector2u texSize = wintexture.getSize();
    float targetHeight = 560.f; // Fits as a centered dialog inside 600x700
    float scale = targetHeight / static_cast<float>(texSize.y);
    winSprite.setScale({ scale, scale });

    // Round to whole pixels so OpenGL doesn't blur edges across sub-pixels
    float posX = std::round((600.f - texSize.x * scale) / 2.f);
    float posY = std::round((700.f - texSize.y * scale) / 2.f);
    winSprite.setPosition({ posX, posY });
    winscr.setPosition({ 275.f, 325.f });

    for (int i = 0; i < 5; i++) {
        if (!lvlBtns[i].texture.loadFromFile("images/level" + to_string(i + 1) + ".jpg")) {
            cout << "Failed to load level " << i + 1 << " button texture" << endl;
            return -1;
        }

        lvlBtns[i].shape.setSize({ 200.f, 50.f });
        lvlBtns[i].shape.setPosition({ 200.f, 150.f + i * 90.f });
        lvlBtns[i].shape.setTexture(&lvlBtns[i].texture);
        lvlBtns[i].levelPath = "Levels/level" + to_string(i + 1) + ".txt";
    }

    // Main game loop
    while (window.isOpen()) {
        handleInput(window);
        updateGame();
        drawGame(window);
    }

    return 0;
}