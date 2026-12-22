#include "raylib.h"
#include <vector>
#include <string>
#include <fstream>
#include <map>
#include <stdexcept>
using namespace std;

// ======== Global Font & Text Helpers (UI/UX) ===============
Font gameFont;
void DrawCleanText(const char *t, float x, float y, float sz, Color c) { DrawTextEx(gameFont, t, {x, y}, sz * 1.25f, 1.5f, c); }
float GetCleanTextWidth(const char *t, float sz) { return MeasureTextEx(gameFont, t, sz * 1.25f, 1.5f).x; }
void DrawCellText(const char *t, Rectangle r, float sz, Color c) { DrawCleanText(t, r.x + (r.width - GetCleanTextWidth(t, sz)) / 2, r.y + (r.height - sz * 1.25f) / 2, sz, c); }


//================== Database class : to store and manuplate the users' data and stats ========================
class Database
//-----------------------three public attributes--------------------------------------
{
public:
    // 1) Map -> stores pair of usernaem and password
    map<string, string> users;

    // 2) Structure -> stores each user's match records (matchoutn, wincount, loscount, besttime)
    struct Stats
    {
        int played = 0, won = 0, lost = 0;
        float bestEasy = 9999.0f, bestMedium = 9999.0f, bestHard = 9999.0f;
        // to make the compare time < bestEasy,bestMedium, bestHard work properly
    };

    // 3) Map_2 -> combine a specific user wiht its stats
    map<string, Stats> records;

    //---------------------One constructor -----------------------------------------------------
    Database()
    {
        ifstream f1("security.txt");
        string u, p;
        while (f1 >> u >> p)
            users[u] = p;
        f1.close();
        ifstream f2("record.txt");
        Stats s;
        while (f2 >> u >> s.played >> s.won >> s.lost >> s.bestEasy >> s.bestMedium >> s.bestHard)
            records[u] = s;
        f2.close();
    }

    //------------------------------three methods----------------------------------------------
    // 1) saveall -> update user info (password and username) and match stats
    // [similar to the data base consructor this just do the writting part]
    void saveAll()
    {
        ofstream f1("security.txt");
        for (auto const &pair : users)
            f1 << pair.first << " " << pair.second << "\n";
        f1.close();
        ofstream f2("record.txt");
        for (auto const &pair : records)
            f2 << pair.first << " " << pair.second.played << " " << pair.second.won << " " << pair.second.lost << " " << pair.second.bestEasy << " " << pair.second.bestMedium << " " << pair.second.bestHard << "\n";
        f2.close();
    }

    // 2) attemptAuth -> authenticate the user by checking the username and
    // password stored in the security.txt file
    string attemptAuth(string u, string p, bool isSignup)
    {
        if (u.empty() || p.empty())
            throw invalid_argument("Fields cannot be empty!");
        for (size_t i = 0; i < u.length(); i++)
            if (u[i] == ' ')
                throw invalid_argument("No spaces allowed in Foodie's Name!");
        for (size_t i = 0; i < p.length(); i++)
            if (p[i] == ' ')
                throw invalid_argument("No spaces allowed in Token Number!");

        if (isSignup)
        {
            if (users.count(u))
                throw runtime_error("Foodie already exists!");
            if (p.length() < 8)
                throw length_error("Token Number: Min 8 chars!");
            // when the username is unique and pass >= 8 then add assign them to the map
            users[u] = p;
            // and also assign a stats to that user's profile
            records[u] = Stats();
            // now, callign the saveAll function will fetch all that assigned value
            // and store them to security and records txt files
            saveAll();
            return "Registration Success! Enter Hotel now.";
        }

        // else => tryign to log in (clicked log in button)
        // now, check if the password and user name matched
        if (!users.count(u) || users[u] != p)
            throw runtime_error("Invalid Foodie's Name or Token Number!");
        return "DONE";
    }

    // 3) updaterecord -> update the stats of that user
    void updateRecord(string u, int level, bool isWin, float time)
    {
        // update match count
        records[u].played++;
        // update the best time according to the level only if the user won the game
        if (isWin)
        {
            records[u].won++;
            if (level == 1 && time < records[u].bestEasy)
                records[u].bestEasy = time;
            else if (level == 2 && time < records[u].bestMedium)
                records[u].bestMedium = time;
            else if (level == 3 && time < records[u].bestHard)
                records[u].bestHard = time;
        }
        // not won -> lost so, update lost count
        else
            records[u].lost++;
        saveAll();
    }
};

//===================================================================================
// Structure representing a single cell (bite) on the biryani plate
struct Cell
{
    bool isElachi = false, isRev = false, isThrow = false;
    int num = 0;
};

// Main class handling the game board setup, state, and Elachi placement
class BiryaniPlate
{
private:
    int rows, cols, totalElachi, cellSize, revCount = 0, throwCount = 0;
    vector<vector<Cell>> grid; // 2D dynamic vector storing all Cell objects for the board
    bool isGameOver = false, isGameWon = false, firstClick = true;
    float startTime = 0, finalTime = 0;

public:
    int difficultyLevel;
    bool wantsRestart = false, wantsMenu = false; // Signals to main() when the player presses 'R' or 'C' after game over

    // Constructor: initializes board dimensions, Elachi count, and cell size based on difficulty level
    BiryaniPlate(int level)
    {
        difficultyLevel = level; // Save the chosen difficulty level
        if (level == 1)          // Half Plate (Easy)
        {
            rows = 10;
            cols = 10;
            totalElachi = 10;
            cellSize = 70; // 70x70 px per cell
        }
        else if (level == 2) // Full Plate (Medium)
        {
            rows = 16;
            cols = 16;
            totalElachi = 40;
            cellSize = 50;
        }
        else // Royal Plate (Hard)
        {
            rows = 16;
            cols = 30;
            totalElachi = 99;
            cellSize = 45;
        }
        grid.assign(rows, vector<Cell>(cols)); // Allocate and initialize the 2D grid with default Cell values
        startTime = GetTime();                 // Record initial start time using Raylib's GetTime()
    }

    // Safe first-click algorithm: places Elachi randomly while keeping the 3x3 area around (fR, fC) clear
    void placeElachi(int fR, int fC)
    {
        int placed = 0;              // Counter for how many Elachi have been placed so far
        while (placed < totalElachi) // Repeat until all required Elachi are placed
        {
            int r = GetRandomValue(0, rows - 1), c = GetRandomValue(0, cols - 1); // Pick a random cell coordinate (r, c)
            if (!grid[r][c].isElachi && (abs(r - fR) > 1 || abs(c - fC) > 1))     // Ensure cell is empty and outside the 3x3 safe zone around first click
            {
                grid[r][c].isElachi = true; // Place an Elachi in this cell
                placed++;
                for (int dr = -1; dr <= 1; dr++)                                          // Loop through neighbor row offsets (-1, 0, +1)
                    for (int dc = -1; dc <= 1; dc++)                                      // Loop through neighbor column offsets (-1, 0, +1)
                        if (r + dr >= 0 && r + dr < rows && c + dc >= 0 && c + dc < cols) // Bounds check to prevent out-of-range vector access
                            grid[r + dr][c + dc].num++;                                   // Increment the adjacent Elachi count for each valid neighbor
            }
        }
    }

    //==========================================================================================
    void revealCell(int r, int c)
    {
        // 3 filters to prevent invalid position and repeated used cell
        if (r < 0 || r >= rows || c < 0 || c >= cols || grid[r][c].isRev || grid[r][c].isThrow)
            return;
        if (firstClick)
        {
            placeElachi(r, c); // To obtain the current plate
            firstClick = false;
            startTime = GetTime();
        }

        grid[r][c].isRev = true;
        revCount++;
        if (grid[r][c].isElachi)
        {
            isGameOver = true;
            isGameWon = false;
            finalTime = GetTime() - startTime;
            return;
        }
        if (revCount == (rows * cols) - totalElachi)
        {
            isGameOver = true;
            isGameWon = true;
            finalTime = GetTime() - startTime;
        }

        if (grid[r][c].num == 0)
            for (int dr = -1; dr <= 1; dr++)     // To determine the neighboor rows
                for (int dc = -1; dc <= 1; dc++) // To determine the neighboor cols
                    revealCell(r + dr, c + dc);  // To determine the position of current neighboors and reveal them
    }

    void updateAndDraw(Database &db, string user, Vector2 mouse)
    {
        // To place the board on the screen
        int offX = (1600 - cols * cellSize) / 2, offY = (900 - rows * cellSize) / 2 + 30;

        // Mouse Click, Throw Counter & Game Over Key Handling (SHAHRIAR)
        if (!isGameOver)
        {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
            {
                // Determining where the mouse is clicking
                int c = ((int)mouse.x - offX) / cellSize, r = ((int)mouse.y - offY) / cellSize;
                if (r >= 0 && r < rows && c >= 0 && c < cols)
                {
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) // Left click to reveal
                        revealCell(r, c);
                    else if (!grid[r][c].isRev) // Right click to throw
                    {
                        grid[r][c].isThrow = !grid[r][c].isThrow; // Throw and unthrow
                        throwCount += grid[r][c].isThrow ? 1 : -1;
                    }
                    if (isGameOver)
                        db.updateRecord(user, difficultyLevel, isGameWon, finalTime);
                }
            }
        }
        else
        {
            if (IsKeyPressed(KEY_R))
                wantsRestart = true;
            if (IsKeyPressed(KEY_C))
                wantsMenu = true;
        }

        // ============================ (UI/UX) - PART A ============================
        DrawCleanText(TextFormat("Elachi Left: %d", totalElachi - throwCount), 100, 40, 35, DARKBROWN);
        const char *topMsg = "Finish the plate, avoid Elachi!";
        DrawCleanText(topMsg, (1600 - GetCleanTextWidth(topMsg, 32)) / 2, 42, 32, BROWN);
        DrawCleanText(TextFormat("Time: %.1f s", firstClick ? 0 : (isGameOver ? finalTime : GetTime() - startTime)), 1300, 40, 35, DARKBROWN);

        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                Rectangle rect = {(float)(offX + c * cellSize), (float)(offY + r * cellSize), (float)cellSize, (float)cellSize};
                Cell cell = grid[r][c];
                float fSize = cellSize / 1.5f;

                if (cell.isRev)
                {
                    DrawRectangleRec(rect, Color{245, 242, 228, 255});
                    if (cell.isElachi)
                        DrawCircle(rect.x + cellSize / 2, rect.y + cellSize / 2, cellSize / 3, DARKBROWN);
                    else if (cell.num > 0)
                        DrawCellText(TextFormat("%d", cell.num), rect, fSize, BLUE);
                }
                else
                {
                    DrawRectangleRec(rect, Color{255, 240, 150, 255});
                    if (isGameOver && !isGameWon)
                    {
                        if (cell.isElachi && !cell.isThrow)
                            DrawCircle(rect.x + cellSize / 2, rect.y + cellSize / 2, cellSize / 3, BROWN);
                        else if (!cell.isElachi && cell.isThrow)
                            DrawCellText("X", rect, fSize, BLACK);
                        else if (cell.isElachi && cell.isThrow)
                            DrawCellText("T", rect, fSize, DARKGREEN);
                    }
                    else if (cell.isThrow)
                        DrawCellText("T", rect, fSize, RED);
                }
                DrawRectangleLinesEx(rect, 1, cell.isRev ? GRAY : DARKBROWN);
            }
        }

        if (isGameOver)
        {
            DrawRectangle(420, 330, 760, 210, Fade(BLACK, 0.85f));
            const char *title = isGameWon ? "DELICIOUS VICTORY!" : "BIT AN ELACHI (-_-) !!!";
            const char *sub = isGameWon ? TextFormat("Plate cleaned in %.1f seconds without a single Elachi!", finalTime) : "Ruined the plate!";
            const char *hint = "Press 'R' to Reorder || 'C' for Counter";
            DrawCleanText(title, (1600 - GetCleanTextWidth(title, 42)) / 2, 355, 42, isGameWon ? GREEN : RED);
            DrawCleanText(sub, (1600 - GetCleanTextWidth(sub, 24)) / 2, 420, 24, WHITE);
            DrawCleanText(hint, (1600 - GetCleanTextWidth(hint, 24)) / 2, 475, 24, LIGHTGRAY);
        }
    }
};

// ======================= Button Hover Effect ====================
void DrawMenuButton(Rectangle btn, const char *text, Vector2 mouse)
{
    DrawRectangleRec(btn, CheckCollisionPointRec(mouse, btn) ? LIGHTGRAY : RAYWHITE);
    DrawRectangleLinesEx(btn, 2, DARKGRAY);
    DrawCleanText(text, btn.x + (btn.width - GetCleanTextWidth(text, 20)) / 2, btn.y + 10, 20, BLACK);
}

enum GameState
{
    AUTH,
    MENU,
    RULES,
    PLAYING
};

int main()
{
    // =============== Fullscreen Window & Custom Font Setup ================
    InitWindow(1600, 900, "Elachi in Biryani!");
    ToggleFullscreen();
    SetTargetFPS(60);

    gameFont = LoadFontEx("C:/Windows/Fonts/comicbd.ttf", 64, 0, 250);
    if (gameFont.texture.id == 0)
        gameFont = GetFontDefault();
    else
        SetTextureFilter(gameFont.texture, TEXTURE_FILTER_BILINEAR);

    // State & Flow Initialization
    GameState state = AUTH;
    Database db;
    BiryaniPlate *game = nullptr;
    string user = "", pass = "", msg = "";
    int activeField = 0;

    // UI Rectangles
    Rectangle uBox = {550, 430, 500, 50}, pBox = {550, 530, 500, 50};
    Rectangle btnLog = {550, 630, 230, 60}, btnSign = {820, 630, 230, 60};
    Rectangle btnEasy = {650, 400, 300, 45}, btnMed = {650, 470, 300, 45}, btnHard = {650, 540, 300, 45};
    Rectangle btnRules = {650, 610, 300, 45}, btnLogout = {650, 700, 300, 45}, btnBack = {650, 750, 300, 45};

    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_F11))
            ToggleFullscreen();

        // Auto-Scale Screen & Mouse for All Laptops/Desktops
        float scaleX = (float)GetScreenWidth() / 1600.0f, scaleY = (float)GetScreenHeight() / 900.0f;
        Vector2 rawMouse = GetMousePosition();
        Vector2 mouse = {rawMouse.x / scaleX, rawMouse.y / scaleY};

        BeginDrawing();
        ClearBackground(RAYWHITE);
        // Scale 1600x900 UI directly to fit any monitor resolution using Camera2D
        Camera2D cam = {{0, 0}, {0, 0}, 0.0f, scaleX};
        BeginMode2D(cam);

        // --- PAGE 1: AUTHENTICATION STATE ---
        if (state == AUTH)
        {
            // Mouse & Keyboard Input Handling
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                if (CheckCollisionPointRec(mouse, uBox))
                    activeField = 0;
                else if (CheckCollisionPointRec(mouse, pBox))
                    activeField = 1;
                else if (CheckCollisionPointRec(mouse, btnLog))
                {
                    try
                    {
                        msg = db.attemptAuth(user, pass, false);
                        if (msg == "DONE")
                            state = MENU;
                    }
                    catch (const exception &e)
                    {
                        msg = e.what();
                    }
                }
                else if (CheckCollisionPointRec(mouse, btnSign))
                {
                    try
                    {
                        msg = db.attemptAuth(user, pass, true);
                    }
                    catch (const exception &e)
                    {
                        msg = e.what();
                    }
                }
            }

            int key = GetCharPressed();
            while (key > 0)
            {
                if (key == 32)
                {
                    msg = "Warning: Spaces are not allowed!";
                    if (activeField == 0 && user.length() < 15)
                        user += (char)key;
                    else if (activeField == 1 && pass.length() < 15)
                        pass += (char)key;
                }
                else if (key >= 33 && key <= 125)
                {
                    if (msg == "Warning: Spaces are not allowed!")
                        msg = "";
                    if (activeField == 0 && user.length() < 15)
                        user += (char)key;
                    else if (activeField == 1 && pass.length() < 15)
                        pass += (char)key;
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE))
            {
                if (activeField == 0 && user.length() > 0)
                    user.pop_back();
                else if (activeField == 1 && pass.length() > 0)
                    pass.pop_back();
            }

            // Login Screen Graphics & Hover Effects
            DrawCleanText("Elachi in Biryani!", (1600 - GetCleanTextWidth("Elachi in Biryani!", 90)) / 2, 180, 90, DARKBROWN);
            DrawCleanText("Enjoy the Biryani, Avoid the Elachi!", (1600 - GetCleanTextWidth("Enjoy the Biryani, Avoid the Elachi!", 32)) / 2, 290, 32, BROWN);

            DrawCleanText("Foodie's Name:", 550, 395, 22, DARKGRAY);
            DrawRectangleRec(uBox, LIGHTGRAY);
            DrawRectangleLinesEx(uBox, 2, activeField == 0 ? BLUE : DARKGRAY);
            DrawCleanText(user.c_str(), 565, 438, 26, DARKBLUE);

            DrawCleanText("Token Number:", 550, 495, 22, DARKGRAY);
            DrawRectangleRec(pBox, LIGHTGRAY);
            DrawRectangleLinesEx(pBox, 2, activeField == 1 ? BLUE : DARKGRAY);
            DrawCleanText(string(pass.length(), '*').c_str(), 565, 538, 26, DARKBLUE);

            DrawCleanText(msg.c_str(), 550, 592, 22, RED);

            DrawRectangleRec(btnLog, CheckCollisionPointRec(mouse, btnLog) ? BLUE : DARKBLUE);
            DrawCleanText("Enter Hotel", btnLog.x + (btnLog.width - GetCleanTextWidth("Enter Hotel", 24)) / 2, 645, 24, WHITE);

            DrawRectangleRec(btnSign, CheckCollisionPointRec(mouse, btnSign) ? BLUE : DARKBLUE);
            DrawCleanText("Registration", btnSign.x + (btnSign.width - GetCleanTextWidth("Registration", 24)) / 2, 645, 24, WHITE);
        }

        // --- PAGE 2: MENU STATE ---
        else if (state == MENU)
        {
            // Menu UI & Stats Display
            DrawCleanText(TextFormat("Welcome to the Hotel, %s!", user.c_str()), 100, 100, 42, DARKBROWN);
            Database::Stats s = db.records[user];
            DrawCleanText(TextFormat("Plates: %d | Cleaned: %d | Elachi Bit: %d", s.played, s.won, s.lost), 100, 170, 26, BLACK);
            DrawCleanText(TextFormat("Best Times: Half(%.1fs) | Full(%.1fs) | Royal(%.1fs)", (s.bestEasy == 9999.0f ? 0 : s.bestEasy), (s.bestMedium == 9999.0f ? 0 : s.bestMedium), (s.bestHard == 9999.0f ? 0 : s.bestHard)), 100, 220, 26, DARKGREEN);

            DrawCleanText("MENU", (1600 - GetCleanTextWidth("MENU", 38)) / 2, 330, 38, BLACK);

            DrawMenuButton(btnEasy, "1. HALF PLATE (10x10)", mouse);
            DrawMenuButton(btnMed, "2. FULL PLATE (16x16)", mouse);
            DrawMenuButton(btnHard, "3. ROYAL PLATE (30x16)", mouse);
            DrawMenuButton(btnRules, "HOW TO EAT (RULES)", mouse);
            DrawMenuButton(btnLogout, "LEAVE HOTEL", mouse);

            // Plate Selection & Page Navigation
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                if (CheckCollisionPointRec(mouse, btnEasy))
                {
                    game = new BiryaniPlate(1);
                    state = PLAYING;
                }
                else if (CheckCollisionPointRec(mouse, btnMed))
                {
                    game = new BiryaniPlate(2);
                    state = PLAYING;
                }
                else if (CheckCollisionPointRec(mouse, btnHard))
                {
                    game = new BiryaniPlate(3);
                    state = PLAYING;
                }
                else if (CheckCollisionPointRec(mouse, btnRules))
                    state = RULES;
                else if (CheckCollisionPointRec(mouse, btnLogout))
                {
                    user = "";
                    pass = "";
                    msg = "";
                    state = AUTH;
                }
            }
        }

        // --- PAGE 3: RULES STATE ---
        else if (state == RULES)
        {
            // Rules Screen Graphics
            const char *rulesTitle = "HOW TO PLAY ELACHI IN BIRYANI!";
            DrawCleanText(rulesTitle, (1600 - GetCleanTextWidth(rulesTitle, 38)) / 2, 100, 38, DARKBROWN);
            DrawCleanText("1. Goal: Eat all safe biryani bites without biting an Elachi.", 300, 200, 26, BLACK);
            DrawCleanText("2. Numbers: A number on a bite indicates how many Elachi are hidden", 300, 260, 26, BLACK);
            DrawCleanText("   in the 8 neighboring bites around it.", 300, 300, 26, BLACK);
            DrawCleanText("3. Left Click: Use left click to eat a biryani bite.", 300, 360, 26, BLACK);
            DrawCleanText("4. Right Click: Use right click to Throw (T) a suspected Elachi.", 300, 420, 26, BLACK);
            DrawCleanText("5. Safe Start: Your first bite will NEVER have an Elachi.", 300, 480, 26, BLACK);
            DrawCleanText("6. Win: Throw Elachi correctly and eat all safe biryani bites!", 300, 540, 26, DARKGREEN);

            DrawMenuButton(btnBack, "BACK TO MENU", mouse);

            // Back Navigation
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse, btnBack))
                state = MENU;
        }

        // --- PAGE 4: PLAYING STATE ---
        else if (state == PLAYING && game)
        {
            // Game Loop, Reorder & Return to Menu Flow
            game->updateAndDraw(db, user, mouse);
            if (game->wantsRestart)
            {
                int lvl = game->difficultyLevel;
                delete game;
                game = new BiryaniPlate(lvl);
            }
            else if (game->wantsMenu)
            {
                delete game;
                game = nullptr;
                state = MENU;
            }
        }

        EndMode2D();
        EndDrawing();
    }

    if (game)
        delete game;
    if (gameFont.texture.id != GetFontDefault().texture.id)
        UnloadFont(gameFont);
    CloseWindow();
    return 0;
}