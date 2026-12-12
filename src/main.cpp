
#include "raylib.h"
#include <deque>
#include <vector>
#include <string>
#include <algorithm>
#include <array>
#include <utility> // for std::pair

// Screen settings
static const int SCREEN_W = 1000;
static const int SCREEN_H = 700;

// Right Panel (score and controls)
static const int PANEL_X = 650;
static const int PANEL_Y = 95;
static const int PANEL_W = 320;
static const int PANEL_H = 520;

// Small UI button
static bool UiButton(Rectangle r, const char* text) {
    Vector2 m = GetMousePosition();
    bool hover = CheckCollisionPointRec(m, r);

    Color fill   = hover ? Color{70,70,90,255} : Color{50,50,70,255};
    Color border = hover ? Color{180,180,210,255} : Color{120,120,150,255};

    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 2, border);

    int fs = 18;
    int tw = MeasureText(text, fs);
    DrawText(text,
             (int)(r.x + (r.width - tw)/2),
             (int)(r.y + (r.height - fs)/2),
             fs,
             RAYWHITE);

    return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

// Top-right in-game buttons (Restart / Pause / Menu)
static Rectangle BTN_RESTART{ SCREEN_W - 330.0f, 12.0f, 90.0f, 36.0f };
static Rectangle BTN_PAUSE  { SCREEN_W - 230.0f, 12.0f, 90.0f, 36.0f };
static Rectangle BTN_MENU   { SCREEN_W - 130.0f, 12.0f, 90.0f, 36.0f };

static void DrawInGameTopButtons(bool showRestart, bool showPause, bool showMenu) {
    if (showRestart) UiButton(BTN_RESTART, "Restart");
    if (showPause)   UiButton(BTN_PAUSE,   "Pause");
    if (showMenu)    UiButton(BTN_MENU,    "Menu");
}

// Right panel
// NOTE: if highScore < 0, the "High" box will NOT be drawn
static void DrawRightPanel(const char* gameName, int score, int highScore,
                           const std::vector<std::string>& controls) {
    DrawRectangle(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, Color{18,18,24,255});
    DrawRectangleLinesEx(Rectangle{(float)PANEL_X, (float)PANEL_Y, (float)PANEL_W, (float)PANEL_H}, 2,
                         Color{90,90,120,255});

    DrawText(gameName, PANEL_X + 18, PANEL_Y + 18, 26, RAYWHITE);

    DrawText("Score", PANEL_X + 18, PANEL_Y + 60, 18, Color{200,200,220,255});
    DrawText(TextFormat("%d", score), PANEL_X + 18, PANEL_Y + 85, 34, RAYWHITE);

    if (highScore >= 0) {
        DrawText("High", PANEL_X + 180, PANEL_Y + 60, 18, Color{200,200,220,255});
        DrawText(TextFormat("%d", highScore), PANEL_X + 180, PANEL_Y + 85, 34, RAYWHITE);
    }

    DrawRectangle(PANEL_X + 18, PANEL_Y + 135, PANEL_W - 36, 2, Color{90,90,120,255});
    DrawText("Controls", PANEL_X + 18, PANEL_Y + 150, 20, Color{200,200,220,255});

    int y = PANEL_Y + 185;
    for (const auto& line : controls) {
        DrawText(line.c_str(), PANEL_X + 22, y, 18, Color{220,220,235,255});
        y += 26;
        if (y > PANEL_Y + PANEL_H - 20) break;
    }
}

// Top bars
static void DrawTopBar(const char* title, const char* hintLeft) {
    DrawRectangle(0, 0, SCREEN_W, 60, Color{20, 20, 25, 255});
    DrawText(title, 20, 16, 26, RAYWHITE);
    DrawText(hintLeft, 20, 40, 16, Color{200, 200, 200, 255});
}




static void DrawTopBarPongFlappyCentered(
    const char* title,
    int score,
    int highScore,
    const std::vector<std::string>& controls
) {
    DrawRectangle(0, 0, SCREEN_W, 60, Color{20, 20, 25, 255});
    DrawText(title, 20, 16, 26, RAYWHITE);

    const char* scoreTxt = TextFormat("Score: %d   High: %d", score, highScore);
    int sw = MeasureText(scoreTxt, 20);
    DrawText(scoreTxt, (SCREEN_W - sw)/2, 12, 20, Color{230,230,235,255});

    int font = 16;
    int y = 34;
    for (const auto& s : controls) {
        int cw = MeasureText(s.c_str(), font);
        DrawText(s.c_str(), (SCREEN_W - cw)/2, y, font, Color{200,200,210,255});
        y += 18;
        if (y > 56) break;
    }
}

static void DrawTopBarPongCenteredNoScore(
    const char* title,
    const std::vector<std::string>& controls
) {
    DrawRectangle(0, 0, SCREEN_W, 60, Color{20, 20, 25, 255});
    DrawText(title, 20, 16, 26, RAYWHITE);

    int font = 18;
    int y = 18;
    for (const auto& s : controls) {
        int cw = MeasureText(s.c_str(), font);
        DrawText(s.c_str(), (SCREEN_W - cw)/2, y, font, Color{230,230,235,255});
        y += 20;
        if (y > 40) break;
    }
}

// App States
enum class State { MENU, SNAKE, PONG, TETRIS, FLAPPY, HANGMAN, G2048, STATS };

// Stats
struct GameStats { int last = 0; int high = 0; int plays = 0; };
struct AllStats {
    GameStats snake, pong, tetris, flappy, hangman, g2048;
    void RecordEnd(GameStats &g, int score) { g.last = score; if (score > g.high) g.high = score; }
};

// Helpers
static float ClampF(float v, float mn, float mx) { return (v < mn) ? mn : (v > mx) ? mx : v; }

static bool Button(Rectangle r, const char* text) {
    Vector2 m = GetMousePosition();
    bool hover = CheckCollisionPointRec(m, r);
    DrawRectangleRec(r, hover ? Color{70,70,90,255} : Color{50,50,70,255});
    DrawRectangleLinesEx(r, 2, Color{120,120,150,255});
    int tw = MeasureText(text, 20);
    DrawText(text, (int)(r.x + (r.width - tw)/2), (int)(r.y + (r.height - 20)/2), 20, RAYWHITE);
    return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

// AudioPack
struct AudioPack {
    bool enabled = false;
    bool muted = false;

    Sound snake{}, pongball{}, flappy{}, tetris{}, start{}, gameover{};
    Sound click{}, score{}, wrong{}, win{}, pause{};

    bool hasSnake = false, hasPongBall = false, hasFlappy = false;
    bool hasTetris = false, hasStart = false, hasGameOver = false;
    bool hasClick = false, hasScore = false, hasWrong = false;
    bool hasWin = false, hasPause = false;

    void TryLoad() {
        hasSnake    = FileExists("resources/sfx_snake.mp3");
        hasPongBall = FileExists("resources/sfx_pongball.mp3");
        hasFlappy   = FileExists("resources/sfx_flappy.mp3");
        hasTetris   = FileExists("resources/sfx_tetris.mp3");
        hasStart    = FileExists("resources/sfx_start.mp3");
        hasGameOver = FileExists("resources/sfx_gameover.mp3");
        hasClick    = FileExists("resources/sfx_click.wav");
        hasScore    = FileExists("resources/sfx_score.wav");
        hasWrong    = FileExists("resources/sfx_wrong.wav");
        hasWin      = FileExists("resources/sfx_win.wav");
        hasPause    = FileExists("resources/sfx_pause.wav");

        bool any = hasSnake || hasPongBall || hasFlappy || hasTetris || hasStart || hasGameOver
                || hasClick || hasScore || hasWrong || hasWin || hasPause;
        if (!any) { enabled = false; return; }

        InitAudioDevice();
        enabled = true;

        if (hasSnake)    snake    = LoadSound("resources/sfx_snake.mp3");
        if (hasPongBall) pongball = LoadSound("resources/sfx_pongball.mp3");
        if (hasFlappy)   flappy   = LoadSound("resources/sfx_flappy.mp3");
        if (hasTetris)   tetris   = LoadSound("resources/sfx_tetris.mp3");
        if (hasStart)    start    = LoadSound("resources/sfx_start.mp3");
        if (hasGameOver) gameover = LoadSound("resources/sfx_gameover.mp3");
        if (hasClick)    click    = LoadSound("resources/sfx_click.wav");
        if (hasScore)    score    = LoadSound("resources/sfx_score.wav");
        if (hasWrong)    wrong    = LoadSound("resources/sfx_wrong.wav");
        if (hasWin)      win      = LoadSound("resources/sfx_win.wav");
        if (hasPause)    pause    = LoadSound("resources/sfx_pause.wav");
    }

    void Unload() {
        if (!enabled) return;
        if (hasSnake)    UnloadSound(snake);
        if (hasPongBall) UnloadSound(pongball);
        if (hasFlappy)   UnloadSound(flappy);
        if (hasTetris)   UnloadSound(tetris);
        if (hasStart)    UnloadSound(start);
        if (hasGameOver) UnloadSound(gameover);
        if (hasClick)    UnloadSound(click);
        if (hasScore)    UnloadSound(score);
        if (hasWrong)    UnloadSound(wrong);
        if (hasWin)      UnloadSound(win);
        if (hasPause)    UnloadSound(pause);
        CloseAudioDevice();
        enabled = false;
    }

    void Play(const Sound& s, bool ok) const { if (enabled && !muted && ok) PlaySound(s); }

    void Start()    const { Play(start, hasStart); }
    void GameOver() const { Play(gameover, hasGameOver); }

    void Snake()    const { Play(snake, hasSnake); }
    void PongBall() const { Play(pongball, hasPongBall); }
    void Flappy()   const { Play(flappy, hasFlappy); }
    void Tetris()   const { Play(tetris, hasTetris); }

    void Click()    const { Play(click, hasClick); }
    void Score()    const { Play(score, hasScore); }
    void Wrong()    const { Play(wrong, hasWrong); }
    void Win()      const { Play(win, hasWin); }
    void Pause()    const { Play(pause, hasPause); }
};

// Overlay Menus
enum class OverlayAction { CONTINUE, RESTART, MENU, STATS, QUIT };

static OverlayAction PauseOverlay(const char* gameName, const AudioPack& a) {
    while (true) {
        if (WindowShouldClose()) return OverlayAction::QUIT;
        if (IsKeyPressed(KEY_ESCAPE)) { a.Pause(); return OverlayAction::CONTINUE; }

        BeginDrawing();
        ClearBackground(Color{12,12,16,255});
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Color{0,0,0,180});

        DrawText(TextFormat("%s - Paused", gameName), 60, 120, 36, RAYWHITE);
        DrawText("Choose an option:", 60, 170, 20, Color{220,220,220,255});

        Rectangle b1{60, 240, 320, 55};
        Rectangle b2{60, 310, 320, 55};
        Rectangle b3{60, 380, 320, 55};
        Rectangle b4{60, 450, 320, 55};

        if (Button(b1, "Continue"))      { a.Click(); EndDrawing(); return OverlayAction::CONTINUE; }
        if (Button(b2, "Main Menu"))     { a.Click(); EndDrawing(); return OverlayAction::MENU; }
        if (Button(b3, "Stats"))         { a.Click(); EndDrawing(); return OverlayAction::STATS; }
        if (Button(b4, "Quit Program"))  { a.Click(); EndDrawing(); return OverlayAction::QUIT; }

        EndDrawing();
    }
}

static OverlayAction GameOverOverlay(const char* gameName, int score, const AudioPack& a) {
    while (true) {
        if (WindowShouldClose()) return OverlayAction::QUIT;

        BeginDrawing();
        ClearBackground(Color{12,12,16,255});
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Color{0,0,0,190});

        DrawText(TextFormat("%s", gameName), 60, 110, 36, RAYWHITE);
        DrawText("GAME OVER", 60, 150, 32, Color{240,210,120,255});
        DrawText(TextFormat("Score: %d", score), 60, 195, 24, Color{230,230,230,255});
        DrawText("Choose an option:", 60, 235, 20, Color{220,220,220,255});

        Rectangle b1{60, 290, 320, 55};
        Rectangle b2{60, 360, 320, 55};
        Rectangle b3{60, 430, 320, 55};
        Rectangle b4{60, 500, 320, 55};

        if (Button(b1, "Restart"))       { a.Click(); EndDrawing(); return OverlayAction::RESTART; }
        if (Button(b2, "Main Menu"))     { a.Click(); EndDrawing(); return OverlayAction::MENU; }
        if (Button(b3, "Stats"))         { a.Click(); EndDrawing(); return OverlayAction::STATS; }
        if (Button(b4, "Quit Program"))  { a.Click(); EndDrawing(); return OverlayAction::QUIT; }

        EndDrawing();
    }
}

// ---------------- S N A K E ----------------
struct SnakeGame {
    static const int GRID = 24;
    static const int CELL = 22;
    static const int BOARD_X = 80;
    static const int BOARD_Y = 110;

    enum Dir { UP, DOWN, LEFT, RIGHT };

    std::deque<Vector2> body;
    Dir dir = RIGHT;
    Dir nextDir = RIGHT;
    Vector2 food{};
    bool alive = true;
    int score = 0;

    float tick = 0.0f;
    float tickRate = 0.10f;

    void Reset(AudioPack& a, bool playSound = true) {
        body.clear();
        body.push_back({GRID/2.0f, GRID/2.0f});
        body.push_back({GRID/2.0f - 1, GRID/2.0f});
        dir = RIGHT;
        nextDir = RIGHT;
        alive = true;
        score = 0;
        tick = 0.0f;
        SpawnFood();
        if (playSound) a.Start();
    }

    void SpawnFood() {
        if (body.size() >= (size_t)(GRID * GRID)) { alive = false; return; }
        while (true) {
            int fx = GetRandomValue(0, GRID-1);
            int fy = GetRandomValue(0, GRID-1);
            bool onSnake = false;
            for (auto &p : body) if ((int)p.x == fx && (int)p.y == fy) { onSnake = true; break; }
            if (!onSnake) { food = {(float)fx, (float)fy}; return; }
        }
    }

    void Input(AudioPack &a) {
        if (!alive) return;
        Dir old = nextDir;

        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))         { if (dir != DOWN)  nextDir = UP; }
        else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))  { if (dir != UP)    nextDir = DOWN; }
        else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))  { if (dir != RIGHT) nextDir = LEFT; }
        else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) { if (dir != LEFT)  nextDir = RIGHT; }

        if (nextDir != old) a.Snake();
    }

    void Update(AudioPack &a) {
        if (!alive) return;

        tick += GetFrameTime();
        if (tick < tickRate) return;
        tick = 0.0f;

        dir = nextDir;

        Vector2 head = body.front();
        Vector2 next = head;

        if (dir == UP) next.y -= 1;
        if (dir == DOWN) next.y += 1;
        if (dir == LEFT) next.x -= 1;
        if (dir == RIGHT) next.x += 1;

        if (next.x < 0 || next.x >= GRID || next.y < 0 || next.y >= GRID) { alive = false; a.GameOver(); return; }

        bool eating = ((int)next.x == (int)food.x && (int)next.y == (int)food.y);
        size_t checkLimit = eating ? body.size() : (body.size() - 1);
        for (size_t i = 0; i < checkLimit; i++) {
            if ((int)body[i].x == (int)next.x && (int)body[i].y == (int)next.y) {
                alive = false;
                a.GameOver();
                return;
            }
        }

        body.push_front(next);

        if (eating) {
            score += 10;
            if (body.size() >= (size_t)(GRID * GRID)) {
                alive = false;
                a.Win();
            } else {
                a.Score();
                SpawnFood();
            }
        } else body.pop_back();
    }

    void Draw(int highScore) const {
        DrawTopBar("Snake", "Use WASD / Arrow Keys");
        DrawInGameTopButtons(true, true, true);

        int boardW = GRID * CELL, boardH = GRID * CELL;
        DrawRectangle(BOARD_X - 2, BOARD_Y - 2, boardW + 4, boardH + 4, Color{80,80,100,255});
        DrawRectangle(BOARD_X, BOARD_Y, boardW, boardH, Color{15,15,18,255});

        DrawRectangle(BOARD_X + (int)food.x*CELL, BOARD_Y + (int)food.y*CELL, CELL, CELL, Color{220,80,80,255});

        bool first = true;
        for (auto &p : body) {
            Color c = first ? Color{80,200,120,255} : Color{60,160,100,255};
            first = false;
            DrawRectangle(BOARD_X + (int)p.x*CELL, BOARD_Y + (int)p.y*CELL, CELL, CELL, c);
        }

        DrawRightPanel("Snake", score, highScore,
            { "Move: WASD / Arrow keys",
              "Use top buttons: Pause/Menu" });
    }
};

// ---------------- P O N G ----------------
// ✅ First to 10 wins + show winner
struct PongGame {
    static const int WIN_SCORE = 10;

    Rectangle leftPaddle{60, 300, 18, 110};
    Rectangle rightPaddle{SCREEN_W - 78.0f, 300, 18, 110};
    Vector2 ball{SCREEN_W/2.0f, SCREEN_H/2.0f};
    Vector2 vel{420, 260};
    float ballR = 10;

    int leftScore = 0, rightScore = 0;

    bool alive = true;
    int winner = 0; // 1=Left, 2=Right

    void ResetRound(AudioPack& a, bool playSound = true) {
        leftPaddle.y = 300; rightPaddle.y = 300;
        ball = {SCREEN_W/2.0f, SCREEN_H/2.0f};
        vel = {(GetRandomValue(0,1) ? 420.0f : -420.0f), (float)GetRandomValue(-240,240)};
        if (playSound) a.Start();
    }

    void ResetAll(AudioPack& a, bool playSound = true) {
        leftScore = rightScore = 0;
        alive = true;
        winner = 0;
        ResetRound(a, playSound);
    }

    int CurrentScoreValue() const { return (leftScore > rightScore) ? leftScore : rightScore; }

    const char* WinnerText() const {
        return (winner == 1) ? "LEFT PLAYER WINS!" : "RIGHT PLAYER WINS!";
    }

    void Input() {
        if (!alive) return;

        if (IsKeyDown(KEY_W)) leftPaddle.y -= 520 * GetFrameTime();
        if (IsKeyDown(KEY_S)) leftPaddle.y += 520 * GetFrameTime();
        if (IsKeyDown(KEY_UP)) rightPaddle.y -= 520 * GetFrameTime();
        if (IsKeyDown(KEY_DOWN)) rightPaddle.y += 520 * GetFrameTime();

        leftPaddle.y  = ClampF(leftPaddle.y,  70.0f, (float)SCREEN_H - leftPaddle.height  - 20.0f);
        rightPaddle.y = ClampF(rightPaddle.y, 70.0f, (float)SCREEN_H - rightPaddle.height - 20.0f);
    }

    void Update(AudioPack &a) {
        if (!alive) return;

        ball.x += vel.x * GetFrameTime();
        ball.y += vel.y * GetFrameTime();

        if (ball.y - ballR < 70) { ball.y = 70 + ballR; vel.y *= -1; a.PongBall(); }
        if (ball.y + ballR > SCREEN_H - 20) { ball.y = SCREEN_H - 20 - ballR; vel.y *= -1; a.PongBall(); }

        Rectangle ballRec{ball.x - ballR, ball.y - ballR, ballR*2, ballR*2};
        if (CheckCollisionRecs(ballRec, leftPaddle) && vel.x < 0) {
            ball.x = leftPaddle.x + leftPaddle.width + ballR;
            vel.x = ClampF(vel.x * -1.05f, -900.0f, 900.0f);
            vel.y = ClampF(vel.y + (ball.y - (leftPaddle.y + leftPaddle.height/2)) * 5.0f, -550.0f, 550.0f);
            a.PongBall();
        }
        if (CheckCollisionRecs(ballRec, rightPaddle) && vel.x > 0) {
            ball.x = rightPaddle.x - ballR;
            vel.x = ClampF(vel.x * -1.05f, -900.0f, 900.0f);
            vel.y = ClampF(vel.y + (ball.y - (rightPaddle.y + rightPaddle.height/2)) * 5.0f, -550.0f, 550.0f);
            a.PongBall();
        }

        // scoring + win check
        if (ball.x < -50) {
            rightScore++;

            if (rightScore >= WIN_SCORE) {
                alive = false;
                winner = 2;
                a.Win();
                return;
            }
            a.Score();
            ResetRound(a, false);
        }

        if (ball.x > SCREEN_W + 50) {
            leftScore++;

            if (leftScore >= WIN_SCORE) {
                alive = false;
                winner = 1;
                a.Win();
                return;
            }
            a.Score();
            ResetRound(a, false);
        }
    }

    void Draw(int /*highScore*/) const {
        DrawTopBarPongCenteredNoScore("Pong", { "W/S = Left   |   Up/Down = Right   |   First to 10 wins" });
        DrawInGameTopButtons(true, true, true);

        for (int y = 80; y < SCREEN_H; y += 20) DrawRectangle(SCREEN_W/2 - 2, y, 4, 10, Color{80,80,100,255});
        DrawRectangleRec(leftPaddle, RAYWHITE);
        DrawRectangleRec(rightPaddle, RAYWHITE);
        DrawCircleV(ball, ballR, Color{230,210,90,255});

        DrawText(TextFormat("%d", leftScore),  SCREEN_W/2 - 90, 110, 50, RAYWHITE);
        DrawText(TextFormat("%d", rightScore), SCREEN_W/2 + 60, 110, 50, RAYWHITE);
    }
};

// ---------------- T E T R I S ----------------
struct TetrisGame {
    static const int W = 10, H = 20;
    static const int CELL = 26;
    static const int X0 = 120, Y0 = 90;

    int board[H][W]{};

    struct Pt { int x,y; };
    Pt shapes[7][4][4] = {
        {{{0,1},{1,1},{2,1},{3,1}}, {{2,0},{2,1},{2,2},{2,3}}, {{0,2},{1,2},{2,2},{3,2}}, {{1,0},{1,1},{1,2},{1,3}}},
        {{{1,1},{2,1},{1,2},{2,2}}, {{1,1},{2,1},{1,2},{2,2}}, {{1,1},{2,1},{1,2},{2,2}}, {{1,1},{2,1},{1,2},{2,2}}},
        {{{1,1},{0,2},{1,2},{2,2}}, {{1,1},{1,2},{2,2},{1,3}}, {{0,2},{1,2},{2,2},{1,3}}, {{1,1},{0,2},{1,2},{1,3}}},
        {{{1,1},{2,1},{0,2},{1,2}}, {{1,1},{1,2},{2,2},{2,3}}, {{1,2},{2,2},{0,3},{1,3}}, {{0,1},{0,2},{1,2},{1,3}}},
        {{{0,1},{1,1},{1,2},{2,2}}, {{2,1},{1,2},{2,2},{1,3}}, {{0,2},{1,2},{1,3},{2,3}}, {{1,1},{0,2},{1,2},{0,3}}},
        {{{0,1},{0,2},{1,2},{2,2}}, {{1,1},{2,1},{1,2},{1,3}}, {{0,2},{1,2},{2,2},{2,3}}, {{1,1},{1,2},{0,3},{1,3}}},
        {{{2,1},{0,2},{1,2},{2,2}}, {{1,1},{1,2},{1,3},{2,3}}, {{0,2},{1,2},{2,2},{0,3}}, {{0,1},{1,1},{1,2},{1,3}}}
    };

    Color colors[8] = {
        Color{0,0,0,0},
        Color{80,220,220,255},
        Color{240,220,80,255},
        Color{200,80,220,255},
        Color{80,220,120,255},
        Color{220,80,80,255},
        Color{80,120,220,255},
        Color{240,140,60,255}
    };

    static constexpr float SOFT_DROP_RATE = 0.05f;
    int curType = 0, curRot = 0, curX = 3, curY = 0;
    float fallT = 0.0f, fallEvery = 0.45f;
    float softDropT = 0.0f;
    int score = 0;
    bool alive = true;

    void ClearBoard() { for (int y=0;y<H;y++) for (int x=0;x<W;x++) board[y][x]=0; }

    bool CanPlace(int type, int rot, int x, int y) const {
        for (int i=0;i<4;i++) {
            int bx = x + shapes[type][rot][i].x;
            int by = y + shapes[type][rot][i].y;
            if (bx < 0 || bx >= W || by < 0 || by >= H) return false;
            if (board[by][bx] != 0) return false;
        }
        return true;
    }

    void Spawn(AudioPack& a) {
        curType = GetRandomValue(0,6);
        curRot = 0; curX = 3; curY = 0;
        if (!CanPlace(curType, curRot, curX, curY)) { alive = false; a.GameOver(); return; }
    }

    void ClearLines(AudioPack& a) {
        int cleared = 0;
        for (int y=H-1; y>=0; y--) {
            bool full = true;
            for (int x=0;x<W;x++) if (board[y][x]==0) { full=false; break; }
            if (full) {
                cleared++;
                for (int yy=y; yy>0; yy--)
                    for (int x=0;x<W;x++) board[yy][x] = board[yy-1][x];
                for (int x=0;x<W;x++) board[0][x] = 0;
                y++;
            }
        }
        if (cleared > 0) { score += cleared * 100; a.Score(); }
    }

    void LockPiece(AudioPack& a) {
        for (int i=0;i<4;i++) {
            int bx = curX + shapes[curType][curRot][i].x;
            int by = curY + shapes[curType][curRot][i].y;
            if (by>=0 && by<H && bx>=0 && bx<W) board[by][bx] = curType+1;
        }
        a.Tetris();
        ClearLines(a);
        Spawn(a);
    }

    void Reset(AudioPack& a, bool playSound = true) {
        ClearBoard();
        score = 0;
        alive = true;
        fallT = 0.0f;
        fallEvery = 0.45f;
        softDropT = 0.0f;
        Spawn(a);
        if (playSound) a.Start();
    }

    void Input(AudioPack& a) {
        if (!alive) return;

        if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))  { if (CanPlace(curType, curRot, curX-1, curY)) { curX--; a.Tetris(); } }
        if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) { if (CanPlace(curType, curRot, curX+1, curY)) { curX++; a.Tetris(); } }

        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
            int nr = (curRot + 1) % 4;
            if (CanPlace(curType, nr, curX, curY)) { curRot = nr; a.Tetris(); }
            else if (CanPlace(curType, nr, curX-1, curY)) { curX--; curRot = nr; a.Tetris(); }
            else if (CanPlace(curType, nr, curX+1, curY)) { curX++; curRot = nr; a.Tetris(); }
            else if (CanPlace(curType, nr, curX-2, curY)) { curX -= 2; curRot = nr; a.Tetris(); }
            else if (CanPlace(curType, nr, curX+2, curY)) { curX += 2; curRot = nr; a.Tetris(); }
        }

        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
            softDropT += GetFrameTime();
            if (softDropT >= SOFT_DROP_RATE) {
                softDropT = 0.0f;
                fallT = 0.0f;
                if (CanPlace(curType, curRot, curX, curY+1)) curY++;
                else LockPiece(a);
            }
        } else {
            softDropT = 0.0f;
        }

        if (IsKeyPressed(KEY_SPACE)) {
            while (CanPlace(curType, curRot, curX, curY+1)) curY++;
            LockPiece(a);
        }
    }

    void Update(AudioPack& a) {
        if (!alive) return;
        fallT += GetFrameTime();
        if (fallT >= fallEvery) {
            fallT = 0.0f;
            if (CanPlace(curType, curRot, curX, curY+1)) curY++;
            else LockPiece(a);
        }
    }

    void DrawBlock(int gx, int gy, Color c) const {
        int px = X0 + gx*CELL;
        int py = Y0 + gy*CELL;
        DrawRectangle(px, py, CELL, CELL, c);
        DrawRectangleLines(px, py, CELL, CELL, Color{20,20,30,255});
    }

    void Draw(int highScore) const {
        DrawTopBar("Tetris", "Move/Rotate with keys");
        DrawInGameTopButtons(true, true, true);

        DrawRectangle(X0-6, Y0-6, W*CELL + 12, H*CELL + 12, Color{80,80,100,255});
        DrawRectangle(X0, Y0, W*CELL, H*CELL, Color{15,15,18,255});

        for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
            int v = board[y][x];
            if (v) DrawBlock(x,y, colors[v]);
        }

        if (alive) {
            for (int i=0;i<4;i++) {
                int bx = curX + shapes[curType][curRot][i].x;
                int by = curY + shapes[curType][curRot][i].y;
                if (by>=0 && by<H) DrawBlock(bx, by, colors[curType+1]);
            }
        }

        DrawRightPanel("Tetris", score, highScore,
            { "Left/Right: A/D or Arrows",
              "Rotate: W/Up",
              "Soft Drop: S/Down",
              "Hard Drop: Space" });
    }
};

// ---------------- F L A P P Y ----------------
struct FlappyGame {
    struct Pipe { float x; float gapY; bool scored; };

    float birdX = 220, birdY = 320, birdV = 0;
    float gravity = 1200.0f, flapVel = -420.0f;
    float groundY = 620;

    float pipeSpeed = 240.0f, pipeW = 80.0f, gapH = 180.0f;
    float spawnEvery = 1.25f, spawnT = 0;

    int score = 0;
    bool alive = true;
    std::vector<Pipe> pipes;

    void Reset(AudioPack& a, bool playSound = true) {
        birdY = 320; birdV = 0;
        score = 0; alive = true;
        pipes.clear(); spawnT = 0;
        if (playSound) a.Start();
    }

    void SpawnPipe() {
        Pipe p{};
        p.x = (float)SCREEN_W + 50.0f;
        p.gapY = (float)GetRandomValue(170, 470);
        p.scored = false;
        pipes.push_back(p);
    }

    void Input(AudioPack& a) {
        if (!alive) return;
        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
            birdV = flapVel;
            a.Flappy();
        }
    }

    void Update(AudioPack& a) {
        float dt = GetFrameTime();
        if (!alive) return;

        birdV += gravity * dt;
        birdY += birdV * dt;

        if (birdY < 76.0f) { birdY = 76.0f; birdV = 0; }
        if (birdY > groundY - 20) {
            birdY = groundY - 20;
            alive = false;
            a.GameOver();
            return;
        }

        spawnT += dt;
        if (spawnT >= spawnEvery) { spawnT = 0; SpawnPipe(); }

        for (auto &p : pipes) p.x -= pipeSpeed * dt;

        Rectangle bird{birdX - 16, birdY - 16, 32, 32};

        for (auto &p : pipes) {
            Rectangle topPipe{p.x, 60, pipeW, p.gapY - gapH/2 - 60};
            Rectangle botPipe{p.x, p.gapY + gapH/2, pipeW, (groundY - (p.gapY + gapH/2))};

            if (CheckCollisionRecs(bird, topPipe) || CheckCollisionRecs(bird, botPipe)) {
                alive = false;
                a.GameOver();
                break;
            }

            if (!alive) return;

            if (!p.scored && (p.x + pipeW) < birdX) {
                p.scored = true;
                score++;
                a.Score();
            }
        }

        pipes.erase(std::remove_if(pipes.begin(), pipes.end(),
                   [&](const Pipe& p){ return p.x < -120; }), pipes.end());
    }

    void Draw(int highScore) const {
        DrawTopBarPongFlappyCentered("Flappy", score, highScore, { "Space / W / Up = Flap" });
        DrawInGameTopButtons(true, true, true);

        DrawRectangle(0, 60, SCREEN_W, SCREEN_H-60, Color{14,16,26,255});
        DrawRectangle(0, (int)groundY, SCREEN_W, SCREEN_H-(int)groundY, Color{30,30,40,255});
        DrawRectangle(0, (int)groundY, SCREEN_W, 6, Color{60,60,80,255});

        for (auto &p : pipes) {
            float topH = (p.gapY - gapH/2) - 60;
            float botY = (p.gapY + gapH/2);
            float botH = groundY - botY;

            DrawRectangle((int)p.x, 60, (int)pipeW, (int)topH, Color{80,200,120,255});
            DrawRectangle((int)p.x, (int)botY, (int)pipeW, (int)botH, Color{80,200,120,255});
            DrawRectangleLines((int)p.x, 60, (int)pipeW, (int)topH, Color{40,120,70,255});
            DrawRectangleLines((int)p.x, (int)botY, (int)pipeW, (int)botH, Color{40,120,70,255});
        }

        Color birdC = alive ? Color{240,210,80,255} : Color{220,120,120,255};
        DrawCircle((int)birdX, (int)birdY, 16, birdC);
        DrawCircle((int)birdX + 6, (int)birdY - 6, 3, RAYWHITE);
    }
};

// ---------------- H A N G M A N ----------------
struct HangmanGame {
    bool alive = true;
    int score = 0;
    int wrongLeft = 6;

    std::string word;
    std::vector<char> guessed;
    std::vector<char> wrong;

    void NextWord(AudioPack& a, bool playSound = true) {
        static const std::vector<std::string> words = {
            "RAYLIB","GAMING","PYTHON","COMPUTER","PROGRAM","HANGMAN","TETRIS","FLAPPY","SNAKE","PUZZLE","KEYBOARD","WINDOW"
        };
        std::string next;
        do {
            next = words[(int)GetRandomValue(0, (int)words.size()-1)];
        } while (words.size() > 1 && next == word);
        word = next;
        guessed.clear();
        wrong.clear();
        wrongLeft = 6;
        alive = true;
        if (playSound) a.Start();
    }

    void Reset(AudioPack& a, bool playSound = true) {
        score = 0;
        NextWord(a, playSound);
    }

    bool IsGuessed(char c) const { for (char g : guessed) if (g == c) return true; return false; }
    bool IsWrong(char c)   const { for (char w : wrong)   if (w == c) return true; return false; }
    bool AllRevealed()     const { for (char c : word) if (!IsGuessed(c)) return false; return true; }

    void Input(AudioPack& a) {
        if (!alive) return;

        int key = GetKeyPressed();
        if (key >= 'a' && key <= 'z') key = key - 'a' + 'A';
        if (key >= 'A' && key <= 'Z') {
            char c = (char)key;
            if (IsGuessed(c) || IsWrong(c)) return;

            bool hit = false;
            for (char wc : word) if (wc == c) { hit = true; break; }

            if (hit) {
                guessed.push_back(c);
                if (AllRevealed()) {
                    score += 1;
                    a.Win();
                    NextWord(a, false);
                } else {
                    a.Score();
                }
            } else {
                wrong.push_back(c);
                wrongLeft--;
                if (wrongLeft <= 0) {
                    alive = false;
                    a.GameOver();
                } else {
                    a.Wrong();
                }
            }
        }
    }

    void Update(AudioPack&) {}

    void DrawHangmanFigure(int x, int y, int stage) const {
        DrawLine(x, y+220, x+160, y+220, RAYWHITE);
        DrawLine(x+40, y+220, x+40, y, RAYWHITE);
        DrawLine(x+40, y, x+120, y, RAYWHITE);
        DrawLine(x+120, y, x+120, y+30, RAYWHITE);

        if (stage >= 1) DrawCircleLines(x+120, y+55, 22, RAYWHITE);
        if (stage >= 2) DrawLine(x+120, y+77, x+120, y+140, RAYWHITE);
        if (stage >= 3) DrawLine(x+120, y+95, x+90, y+120, RAYWHITE);
        if (stage >= 4) DrawLine(x+120, y+95, x+150, y+120, RAYWHITE);
        if (stage >= 5) DrawLine(x+120, y+140, x+95, y+175, RAYWHITE);
        if (stage >= 6) DrawLine(x+120, y+140, x+145, y+175, RAYWHITE);
    }

    void Draw(int highScore) const {
        DrawTopBar("Hangman", "Type A-Z to guess the word");
        DrawInGameTopButtons(true, true, true);

        DrawRectangle(0, 60, 650, SCREEN_H-60, Color{14,14,18,255});

        int stage = 6 - wrongLeft;
        DrawHangmanFigure(120, 130, stage);

        std::string shown;
        for (char c : word) {
            shown += (IsGuessed(c) ? c : '_');
            shown += ' ';
        }
        DrawText("Word:", 60, 400, 22, Color{200,200,220,255});
        DrawText(shown.c_str(), 60, 435, 36, RAYWHITE);

        std::string wrongStr = "Wrong: ";
        for (char c : wrong) { wrongStr += c; wrongStr += ' '; }
        DrawText(wrongStr.c_str(), 60, 500, 22, Color{230,180,180,255});

        DrawText(TextFormat("Lives: %d", wrongLeft), 60, 540, 22, Color{200,200,220,255});

        DrawRightPanel("Hangman", score, highScore,
            { "Type A-Z to guess",
              "Solve = +1 score",
              "6 wrong guesses = lose" });

        if (!alive) {
            DrawRectangle(0, 60, 650, SCREEN_H-60, Color{0,0,0,120});
            DrawText("GAME OVER", 150, 310, 56, RAYWHITE);
            DrawText(TextFormat("Correct word was: %s", word.c_str()), 140, 380, 26, Color{240,210,120,255});
            DrawText("Click Restart", 210, 430, 24, Color{220,220,220,255});
        }
    }
};

// ---------------- 2 0 4 8 ----------------
struct Game2048 {
    static const int N = 4;
    int score = 0;
    bool alive = true;
    int grid[N][N]{};

    void Clear() { for (int y=0;y<N;y++) for (int x=0;x<N;x++) grid[y][x]=0; }

    void SpawnTile() {
        std::vector<std::pair<int,int>> empty;
        for (int y=0;y<N;y++) for (int x=0;x<N;x++) if (grid[y][x]==0) empty.push_back({x,y});
        if (empty.empty()) return;
        auto pos = empty[GetRandomValue(0, (int)empty.size()-1)];
        grid[pos.second][pos.first] = (GetRandomValue(0,9) == 0) ? 4 : 2;
    }

    void Reset(AudioPack& a, bool playSound = true) {
        Clear();
        score = 0;
        alive = true;
        SpawnTile();
        SpawnTile();
        if (playSound) a.Start();
    }

    bool CanMove() const {
        for (int y=0;y<N;y++) for (int x=0;x<N;x++) if (grid[y][x]==0) return true;
        for (int y=0;y<N;y++) for (int x=0;x<N;x++) {
            if (x+1<N && grid[y][x]==grid[y][x+1]) return true;
            if (y+1<N && grid[y][x]==grid[y+1][x]) return true;
        }
        return false;
    }

    bool MoveLine(std::array<int,4>& line) {
        std::array<int,4> original = line;

        std::array<int,4> tmp{0,0,0,0};
        int idx=0;
        for (int i=0;i<4;i++) if (line[i]!=0) tmp[idx++] = line[i];

        for (int i=0;i<3;i++) {
            if (tmp[i]!=0 && tmp[i]==tmp[i+1]) {
                tmp[i] *= 2;
                score += tmp[i];
                tmp[i+1] = 0;
                i++;
            }
        }

        std::array<int,4> out{0,0,0,0};
        idx=0;
        for (int i=0;i<4;i++) if (tmp[i]!=0) out[idx++] = tmp[i];

        line = out;
        return line != original;
    }

    bool Move(int dx, int dy) {
        bool moved = false;

        if (dx != 0) {
            for (int y=0;y<N;y++) {
                std::array<int,4> line{};
                if (dx == -1) {
                    for (int x=0;x<N;x++) line[x] = grid[y][x];
                    bool ch = MoveLine(line);
                    for (int x=0;x<N;x++) grid[y][x] = line[x];
                    moved |= ch;
                } else {
                    for (int x=0;x<N;x++) line[x] = grid[y][N-1-x];
                    bool ch = MoveLine(line);
                    for (int x=0;x<N;x++) grid[y][N-1-x] = line[x];
                    moved |= ch;
                }
            }
        } else {
            for (int x=0;x<N;x++) {
                std::array<int,4> line{};
                if (dy == -1) {
                    for (int y=0;y<N;y++) line[y] = grid[y][x];
                    bool ch = MoveLine(line);
                    for (int y=0;y<N;y++) grid[y][x] = line[y];
                    moved |= ch;
                } else {
                    for (int y=0;y<N;y++) line[y] = grid[N-1-y][x];
                    bool ch = MoveLine(line);
                    for (int y=0;y<N;y++) grid[N-1-y][x] = line[y];
                    moved |= ch;
                }
            }
        }
        return moved;
    }

    void Input(AudioPack& a) {
        if (!alive) return;

        int prevScore = score;
        bool moved = false;
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))       moved = Move(-1,0);
        else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) moved = Move(1,0);
        else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))    moved = Move(0,-1);
        else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))  moved = Move(0,1);

        if (moved) {
            if (score > prevScore) a.Score();
            else a.Tetris();
            SpawnTile();
            if (!CanMove()) { alive = false; a.GameOver(); }
        }
    }

    void Update(AudioPack&) {}

    static Color TileColor(int val) {
        switch (val) {
            case 0:    return Color{35,35,45,255};
            case 2:    return Color{70,80,110,255};
            case 4:    return Color{80,110,160,255};
            case 8:    return Color{90,150,190,255};
            case 16:   return Color{100,180,160,255};
            case 32:   return Color{120,200,120,255};
            case 64:   return Color{170,210,90,255};
            case 128:  return Color{220,200,80,255};
            case 256:  return Color{240,170,70,255};
            case 512:  return Color{240,130,70,255};
            case 1024: return Color{230,90,80,255};
            case 2048: return Color{210,70,170,255};
            default:   return Color{180,180,210,255};
        }
    }

    static Color TileTextColor(Color tile) {
        int lum = (int)(0.299f * tile.r + 0.587f * tile.g + 0.114f * tile.b);
        return (lum >= 140) ? Color{20,20,25,255} : RAYWHITE;
    }

    void Draw(int highScore) const {
        DrawTopBar("2048", "Arrow keys / WASD");
        DrawInGameTopButtons(true, true, true);

        DrawRectangle(0, 60, 650, SCREEN_H-60, Color{14,14,18,255});

        const int CELL = 120;
        const int X0 = 80;
        const int Y0 = 120;

        DrawRectangle(X0-10, Y0-10, N*CELL + 20, N*CELL + 20, Color{80,80,100,255});
        DrawRectangle(X0, Y0, N*CELL, N*CELL, Color{20,20,26,255});

        for (int y=0;y<N;y++) for (int x=0;x<N;x++) {
            int v = grid[y][x];
            Rectangle r{(float)(X0 + x*CELL + 8), (float)(Y0 + y*CELL + 8),
                        (float)(CELL-16), (float)(CELL-16)};

            Color tile = TileColor(v);
            DrawRectangleRec(r, tile);
            DrawRectangleLinesEx(r, 2, Color{100,100,130,255});

            if (v != 0) {
                const char* t = TextFormat("%d", v);
                int fs = (v < 100) ? 40 : (v < 1000 ? 34 : 28);
                int tw = MeasureText(t, fs);
                Color tc = TileTextColor(tile);
                DrawText(t, (int)(r.x + (r.width - tw)/2), (int)(r.y + (r.height - fs)/2), fs, tc);
            }
        }

        DrawRightPanel("2048", score, highScore,
            { "Move: Arrow keys / WASD",
              "Merge same tiles",
              "No moves = Game Over" });

        if (!alive) {
            DrawRectangle(0, 60, 650, SCREEN_H-60, Color{0,0,0,120});
            DrawText("GAME OVER", 180, 330, 56, RAYWHITE);
            DrawText("Click Restart", 215, 400, 26, Color{220,220,220,255});
        }
    }
};

// Stats Screen
static void DrawStatsScreen(const AllStats& st) {
    DrawTopBar("Stats", "Click buttons below to go back");

    DrawText("Scores & High Scores", 60, 110, 34, RAYWHITE);
    int x = 60, y = 170;

    DrawText("Game", x, y, 20, Color{200,200,220,255});
    DrawText("Last", x + 260, y, 20, Color{200,200,220,255});
    DrawText("High", x + 400, y, 20, Color{200,200,220,255});
    DrawText("Plays", x + 540, y, 20, Color{200,200,220,255});
    y += 20;
    DrawRectangle(x, y, 650, 2, Color{120,120,150,255});
    y += 20;

    auto row = [&](const char* name, const GameStats& g){
        DrawText(name, x, y, 22, RAYWHITE);
        DrawText(TextFormat("%d", g.last), x + 260, y, 22, RAYWHITE);
        DrawText(TextFormat("%d", g.high), x + 400, y, 22, RAYWHITE);
        DrawText(TextFormat("%d", g.plays), x + 540, y, 22, RAYWHITE);
        y += 40;
    };

    row("Snake", st.snake);
    row("Pong", st.pong);
    row("Tetris", st.tetris);
    row("Flappy", st.flappy);
    row("Hangman", st.hangman);
    row("2048", st.g2048);
}

// ---------------- M A I N ----------------
int main() {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Gaming Hub");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    AudioPack audio;
    audio.TryLoad(); // sound works if files exist; otherwise silently disabled

    AllStats stats;
    State state = State::MENU;
    State statsReturn = State::MENU;

    SnakeGame  snake;   snake.Reset(audio, false);
    PongGame   pong;    pong.ResetAll(audio, false);
    TetrisGame tetris;  tetris.Reset(audio, false);
    FlappyGame flappy;  flappy.Reset(audio, false);
    HangmanGame hangman; hangman.Reset(audio, false);
    Game2048   g2048;   g2048.Reset(audio, false);

    // Menu button style (per-button accent)
    auto MatrixButton = [&](Rectangle r, const char* txt, Color accent) -> bool {
        Vector2 m = GetMousePosition();
        bool hover = CheckCollisionPointRec(m, r);

        Color fill = hover
            ? Color{ (unsigned char)(accent.r/4), (unsigned char)(accent.g/4), (unsigned char)(accent.b/4), 255 }
            : Color{10, 26, 18, 255};

        Color border = hover ? accent : Color{55, 140, 90, 255};
        Color textC  = hover ? Color{240,240,240,255} : Color{120, 255, 160, 255};

        DrawRectangleRec(r, fill);
        DrawRectangleLinesEx(r, 2, border);

        int fs = 22;
        int tw = MeasureText(txt, fs);
        DrawText(txt,
                 (int)(r.x + (r.width - tw) / 2),
                 (int)(r.y + (r.height - fs) / 2),
                 fs,
                 textC);

        DrawRectangle((int)r.x, (int)(r.y + r.height - 4), (int)r.width, 2, border);

        return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    };

    while (!WindowShouldClose()) {

        // Handle in-game top buttons
        if (state != State::MENU && state != State::STATS) {
            Vector2 m = GetMousePosition();
            bool clicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

            bool clickRestart = clicked && CheckCollisionPointRec(m, BTN_RESTART);
            bool clickPause   = (clicked && CheckCollisionPointRec(m, BTN_PAUSE)) || IsKeyPressed(KEY_ESCAPE);
            bool clickMenu    = clicked && CheckCollisionPointRec(m, BTN_MENU);

            if (clickMenu) { audio.Click(); state = State::MENU; }

            if (clickRestart) {
                if (state == State::SNAKE)   { snake.Reset(audio); }
                if (state == State::PONG)    { pong.ResetAll(audio); }
                if (state == State::TETRIS)  { tetris.Reset(audio); }
                if (state == State::FLAPPY)  { flappy.Reset(audio); }
                if (state == State::HANGMAN) { hangman.Reset(audio); }
                if (state == State::G2048)   { g2048.Reset(audio); }
            }

            if (clickPause) {
                audio.Pause();
                const char* name =
                    (state == State::SNAKE)   ? "Snake" :
                    (state == State::PONG)    ? "Pong" :
                    (state == State::TETRIS)  ? "Tetris" :
                    (state == State::FLAPPY)  ? "Flappy" :
                    (state == State::HANGMAN) ? "Hangman" : "2048";

                OverlayAction act = PauseOverlay(name, audio);
                if (act == OverlayAction::MENU) state = State::MENU;
                else if (act == OverlayAction::STATS) { statsReturn = state; state = State::STATS; }
                else if (act == OverlayAction::QUIT) break;
            }
        }

        // UPDATE
        if (state == State::SNAKE) {
            snake.Input(audio);
            snake.Update(audio);
            if (!snake.alive) {
                stats.RecordEnd(stats.snake, snake.score);
                OverlayAction act = GameOverOverlay("Snake", snake.score, audio);
                if (act == OverlayAction::RESTART) { stats.snake.plays++; snake.Reset(audio); }
                else if (act == OverlayAction::MENU) state = State::MENU;
                else if (act == OverlayAction::STATS) { statsReturn = State::MENU; state = State::STATS; }
                else if (act == OverlayAction::QUIT) break;
            }
        }
        else if (state == State::PONG) {
            pong.Input();
            pong.Update(audio);

            if (!pong.alive) {
                int scoreForStats = pong.CurrentScoreValue();
                stats.RecordEnd(stats.pong, scoreForStats);

                OverlayAction act = GameOverOverlay(pong.WinnerText(), scoreForStats, audio);
                if (act == OverlayAction::RESTART) { stats.pong.plays++; pong.ResetAll(audio); }
                else if (act == OverlayAction::MENU) state = State::MENU;
                else if (act == OverlayAction::STATS) { statsReturn = State::MENU; state = State::STATS; }
                else if (act == OverlayAction::QUIT) break;
            }
        }
        else if (state == State::TETRIS) {
            tetris.Input(audio);
            tetris.Update(audio);
            if (!tetris.alive) {
                stats.RecordEnd(stats.tetris, tetris.score);
                OverlayAction act = GameOverOverlay("Tetris", tetris.score, audio);
                if (act == OverlayAction::RESTART) { stats.tetris.plays++; tetris.Reset(audio); }
                else if (act == OverlayAction::MENU) state = State::MENU;
                else if (act == OverlayAction::STATS) { statsReturn = State::MENU; state = State::STATS; }
                else if (act == OverlayAction::QUIT) break;
            }
        }
        else if (state == State::FLAPPY) {
            flappy.Input(audio);
            flappy.Update(audio);
            if (!flappy.alive) {
                stats.RecordEnd(stats.flappy, flappy.score);
                OverlayAction act = GameOverOverlay("Flappy", flappy.score, audio);
                if (act == OverlayAction::RESTART) { stats.flappy.plays++; flappy.Reset(audio); }
                else if (act == OverlayAction::MENU) state = State::MENU;
                else if (act == OverlayAction::STATS) { statsReturn = State::MENU; state = State::STATS; }
                else if (act == OverlayAction::QUIT) break;
            }
        }
        else if (state == State::HANGMAN) {
            hangman.Input(audio);
            hangman.Update(audio);
            if (!hangman.alive) {
                stats.RecordEnd(stats.hangman, hangman.score);
                OverlayAction act = GameOverOverlay("Hangman", hangman.score, audio);
                if (act == OverlayAction::RESTART) { stats.hangman.plays++; hangman.Reset(audio); }
                else if (act == OverlayAction::MENU) state = State::MENU;
                else if (act == OverlayAction::STATS) { statsReturn = State::MENU; state = State::STATS; }
                else if (act == OverlayAction::QUIT) break;
            }
        }
        else if (state == State::G2048) {
            g2048.Input(audio);
            g2048.Update(audio);
            if (!g2048.alive) {
                stats.RecordEnd(stats.g2048, g2048.score);
                OverlayAction act = GameOverOverlay("2048", g2048.score, audio);
                if (act == OverlayAction::RESTART) { stats.g2048.plays++; g2048.Reset(audio); }
                else if (act == OverlayAction::MENU) state = State::MENU;
                else if (act == OverlayAction::STATS) { statsReturn = State::MENU; state = State::STATS; }
                else if (act == OverlayAction::QUIT) break;
            }
        }

        // DRAW
        BeginDrawing();

        if (state == State::MENU) {
            if (audio.enabled && IsKeyPressed(KEY_M)) {
                audio.muted = !audio.muted;
                if (!audio.muted) audio.Click();
            }

            ClearBackground(Color{5, 10, 7, 255});

            DrawRectangle(0, 0, SCREEN_W, 135, Color{8, 16, 11, 255});
            DrawText("GAMING HUB", 340, 32, 50, Color{120, 255, 160, 255});
            DrawText("Click a game to start", 380, 95, 18, Color{110, 200, 140, 255});

            const int cols = 2;
            const float btnW = 340;
            const float btnH = 72;
            const float gapX = 40;
            const float gapY = 24;

            float gridW = cols * btnW + (cols - 1) * gapX;
            float startX = (SCREEN_W - gridW) / 2.0f;
            float startY = 175;

            if (MatrixButton({startX, startY + 0*(btnH+gapY), btnW, btnH}, "Snake", Color{220, 38, 38, 255})) {
                stats.snake.plays++; snake.Reset(audio); state = State::SNAKE;
            }
            if (MatrixButton({startX + (btnW+gapX), startY + 0*(btnH+gapY), btnW, btnH}, "Pong", Color{90,160,255,255})) {
                stats.pong.plays++; pong.ResetAll(audio); state = State::PONG;
            }

            if (MatrixButton({startX, startY + 1*(btnH+gapY), btnW, btnH}, "Tetris", Color{200,80,220,255})) {
                stats.tetris.plays++; tetris.Reset(audio); state = State::TETRIS;
            }
            if (MatrixButton({startX + (btnW+gapX), startY + 1*(btnH+gapY), btnW, btnH}, "Flappy", Color{240,210,80,255})) {
                stats.flappy.plays++; flappy.Reset(audio); state = State::FLAPPY;
            }

            if (MatrixButton({startX, startY + 2*(btnH+gapY), btnW, btnH}, "Hangman", Color{240,140,60,255})) {
                stats.hangman.plays++; hangman.Reset(audio); state = State::HANGMAN;
            }
            if (MatrixButton({startX + (btnW+gapX), startY + 2*(btnH+gapY), btnW, btnH}, "2048", Color{230,90,80,255})) {
                stats.g2048.plays++; g2048.Reset(audio); state = State::G2048;
            }

            if (MatrixButton({startX, startY + 3*(btnH+gapY), btnW, btnH}, "View Stats", Color{80,220,220,255})) {
                audio.Click(); statsReturn = State::MENU; state = State::STATS;
            }
            if (MatrixButton({startX + (btnW+gapX), startY + 3*(btnH+gapY), btnW, btnH}, "Quit", Color{220, 38, 38, 255})) {
                audio.Click();
                EndDrawing();
                break;
            }

            if (audio.enabled) {
                Rectangle sndRect{16, SCREEN_H - 42.0f, 175, 30};
                const char* sndLabel = audio.muted ? "SOUND: OFF (M)" : "SOUND: ON (M)";
                if (UiButton(sndRect, sndLabel)) {
                    audio.muted = !audio.muted;
                    if (!audio.muted) audio.Click();
                }
            }
        }
        else {
            ClearBackground(Color{12,12,16,255});

            if (state == State::SNAKE)        snake.Draw(stats.snake.high);
            else if (state == State::PONG)    pong.Draw(stats.pong.high);
            else if (state == State::TETRIS)  tetris.Draw(stats.tetris.high);
            else if (state == State::FLAPPY)  flappy.Draw(stats.flappy.high);
            else if (state == State::HANGMAN) hangman.Draw(stats.hangman.high);
            else if (state == State::G2048)   g2048.Draw(stats.g2048.high);
            else if (state == State::STATS) {
                DrawStatsScreen(stats);

                bool backToGameAllowed = (statsReturn != State::MENU);
                Rectangle bBackGame{60, 580, 260, 55};
                Rectangle bBackMenu{340, 580, 260, 55};

                if (Button(bBackMenu, "Back to Menu")) { audio.Click(); state = State::MENU; }
                if (backToGameAllowed) {
                    if (Button(bBackGame, "Back to Game")) { audio.Click(); state = statsReturn; }
                } else {
                    DrawRectangleRec(bBackGame, Color{35,35,45,255});
                    DrawRectangleLinesEx(bBackGame, 2, Color{70,70,90,255});
                    DrawText("Back to Game", (int)bBackGame.x + 70, (int)bBackGame.y + 16, 20, Color{120,120,140,255});
                }
            }
        }

        EndDrawing();
    }

    audio.Unload();
    CloseWindow();
    return 0;
}
