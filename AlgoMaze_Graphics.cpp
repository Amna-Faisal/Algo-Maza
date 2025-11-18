/*
 * AlgoMaze - Graphics Version using SFML 3.0
 * 
 * This version uses SFML 3.0 for beautiful graphics and visual effects
 * 
 * Requirements: SFML 3.0 library
 */

#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>
#include <optional>
#include <cstdlib>
#include <ctime>
#include <random>

using namespace std;
using namespace sf;

// Constants for maze representation
const int CELL_SIZE = 40;        // Size of each cell in pixels
const int WINDOW_PADDING = 50;   // Padding around the maze

// Direction vectors for movement (up, down, left, right)
const int dx[] = {-1, 1, 0, 0};
const int dy[] = {0, 0, -1, 1};

// Structure to represent a cell in the maze
struct Cell {
    int row, col;
    int distance;
    
    Cell(int r = 0, int c = 0, int d = 0) : row(r), col(c), distance(d) {}
};

// Maze class with graphics
class AlgoMazeGraphics {
private:
    vector<vector<char>> maze;        // 2D grid representing the maze
    int rows, cols;                   // Dimensions of the maze
    int playerRow, playerCol;         // Player's current position
    int goalRow, goalCol;            // Goal position
    bool gameWon;                     // Game state flag
    int currentLevel;                 // Selected level index (1-based)
    bool awaitingLevelSelection;      // Awaiting level pick before gameplay
    struct LevelDefinition {
        vector<string> layout;
        int startRow;
        int startCol;
        int goalRow;
        int goalCol;
    };
    vector<LevelDefinition> levels;   // Predefined level layouts
    
    RenderWindow* window;              // SFML window
    Font font;                        // Font for text
    Clock gameClock;                   // Game timer
    int stepsTaken;                    // Number of steps taken
    optional<vector<Cell>> cachedPath;  // Cached shortest path
    int lastPlayerRow, lastPlayerCol;   // Track player position for cache invalidation
    
    // Game state
    bool hasKey;                       // Player has collected the key
    
    // Movement timing
    Clock movementClock;               // Clock to track movement timing
    int lastMoveTime;                  // Last time player moved (ms)
    
    // Player name input
    string playerName;                 // Player's name
    bool awaitingNameInput;            // Awaiting name input before level selection
    Text namePromptText;               // Text object for name prompt
    Clock cursorBlinkClock;            // Clock for blinking cursor animation
    
    // Colors for different elements
    Color wallColor;
    Color pathColor;
    Color playerColor;
    Color goalColor;
    Color backgroundColor;
    Color mudColor;                    // Color for mud cells
    Color keyColor;                    // Color for key item

public:
    AlgoMazeGraphics(RenderWindow* win)
        : window(win),
          currentLevel(1),
          awaitingLevelSelection(true),
          awaitingNameInput(true),
          playerName(""),
          namePromptText(font, "", 28),
          levels({
              {{
                   "###############",
                   "#.............#",
                   "#.###########.#",
                   "#.............#",
                   "#.###########.#",
                   "#.............#",
                   "#.###########.#",
                   "#.............#",
                   "#.###########.#",
                   "###############"
               }, 1, 1, 8, 13},
              {{
                   "###############",
                   "#...#......#..#",
                   "###.#.####.#.##",
                   "#........#....#",
                   "#.######.####.#",
                   "#......#......#",
                   "#####.######.##",
                   "#.............#",
                   "#.###########.#",
                   "###############"
               }, 1, 1, 8, 13},
              {{
                   "###############",
                   "#.............#",
                   "#.###.#.#####.#",
                   "#.#...#.....#.#",
                   "#.#.#####.#.#.#",
                   "#.#.....#.#.#.#",
                   "#.#####.#.#.#.#",
                   "#.....#.#...#.#",
                   "#.###.#.#####.#",
                   "###############"
               }, 1, 1, 8, 13}
          }) {
        // Initialize colors
        wallColor = Color(40, 40, 60);        // Dark blue-gray
        pathColor = Color(220, 220, 220);     // Light gray
        playerColor = Color(50, 200, 50);     // Green
        goalColor = Color(200, 50, 50);       // Red
        backgroundColor = Color(30, 30, 40);   // Dark background

        gameWon = false;
        hasKey = false;
        stepsTaken = 0;
        lastPlayerRow = -1;
        lastPlayerCol = -1;
        lastMoveTime = 0;
        cachedPath = nullopt;
        mudColor = Color(101, 67, 33);  // Brown color for mud
        keyColor = Color(255, 215, 0);  // Gold color for key
        loadLevel(currentLevel);
        
        // Load font (SFML 3.0 uses openFromFile)
        if (!font.openFromFile("C:/Windows/Fonts/arial.ttf")) {
            // Try alternative path
            if (!font.openFromFile("arial.ttf")) {
                // Font loading failed, will use default
                // Try to load any available font
                if (!font.openFromFile("C:/Windows/Fonts/calibri.ttf")) {
                    if (!font.openFromFile("C:/Windows/Fonts/times.ttf")) {
                        // No font available, text may not display correctly
                    }
                }
            }
        }
        
        // Initialize name prompt text (after font is loaded)
        namePromptText.setFont(font);
        namePromptText.setString("Enter Your Name (Max 15 Chars):");
        namePromptText.setCharacterSize(28);
        namePromptText.setFillColor(Color::White);
    }

    // Generate maze using Recursive Backtracking (DFS) algorithm
    void generateDFSMaze(int mazeRows, int mazeCols) {
        // Initialize maze with all walls
        maze.assign(mazeRows, vector<char>(mazeCols, '#'));
        
        // Stack for recursive backtracking
        vector<pair<int, int>> stack;
        
        // Visited cells tracking
        vector<vector<bool>> visited(mazeRows, vector<bool>(mazeCols, false));
        
        // Random number generator
        static random_device rd;
        static mt19937 gen(rd());
        
        // Start from a random cell (must be odd row/col for proper maze structure)
        int startR = 1;
        int startC = 1;
        
        // Mark start as visited and push to stack
        visited[startR][startC] = true;
        maze[startR][startC] = '.';
        stack.push_back({startR, startC});
        
        // Recursive backtracking algorithm
        while (!stack.empty()) {
            pair<int, int> current = stack.back();
            int r = current.first;
            int c = current.second;
            
            // Find unvisited neighbors (cells 2 steps away)
            vector<pair<int, int>> neighbors;
            
            // Check all 4 directions
            for (int i = 0; i < 4; i++) {
                int nr = r + dx[i] * 2;  // 2 steps away
                int nc = c + dy[i] * 2;
                
                // Check if neighbor is valid and unvisited
                if (nr >= 1 && nr < mazeRows - 1 && nc >= 1 && nc < mazeCols - 1 && !visited[nr][nc]) {
                    neighbors.push_back({nr, nc});
                }
            }
            
            if (!neighbors.empty()) {
                // Choose random neighbor
                uniform_int_distribution<> dis(0, neighbors.size() - 1);
                int choice = dis(gen);
                pair<int, int> next = neighbors[choice];
                int nextR = next.first;
                int nextC = next.second;
                
                // Carve path: remove wall between current and next
                int wallR = r + dx[0] * (nextR > r ? 1 : (nextR < r ? -1 : 0));
                int wallC = c + dy[0] * (nextC > c ? 1 : (nextC < c ? -1 : 0));
                
                // Determine direction
                int dir = 0;
                if (nextR > r) dir = 1;      // Down
                else if (nextR < r) dir = 0; // Up
                else if (nextC > c) dir = 3; // Right
                else if (nextC < c) dir = 2; // Left
                
                // Carve the wall cell
                int midR = r + dx[dir];
                int midC = c + dy[dir];
                maze[midR][midC] = '.';
                
                // Mark next as visited and carve path
                visited[nextR][nextC] = true;
                maze[nextR][nextC] = '.';
                
                // Push next to stack
                stack.push_back({nextR, nextC});
            } else {
                // No unvisited neighbors, backtrack
                stack.pop_back();
            }
        }
        
        // Ensure border walls remain
        for (int r = 0; r < mazeRows; r++) {
            maze[r][0] = '#';
            maze[r][mazeCols - 1] = '#';
        }
        for (int c = 0; c < mazeCols; c++) {
            maze[0][c] = '#';
            maze[mazeRows - 1][c] = '#';
        }
    }

    void loadLevel(int level) {
        if (levels.empty()) {
            return;
        }

        int index = max(1, min(level, static_cast<int>(levels.size()))) - 1;
        currentLevel = index + 1;

        // Special handling for Level 3: Generate using DFS algorithm
        if (level == 3) {
            rows = 15;
            cols = 20;
            
            // Generate the maze using recursive backtracking
            generateDFSMaze(rows, cols);
            
            // Random number generator for wall removal
            static random_device rd;
            static mt19937 gen(rd());
            uniform_int_distribution<> rowDist(1, rows - 2);
            uniform_int_distribution<> colDist(1, cols - 2);
            
            // Remove 10-15 random walls between path cells to create loops
            uniform_int_distribution<> loopCount(10, 15);
            int numLoops = loopCount(gen);
            
            for (int i = 0; i < numLoops; i++) {
                int attempts = 0;
                bool found = false;
                
                // Try to find a wall that separates two path cells
                while (!found && attempts < 100) {
                    int r = rowDist(gen);
                    int c = colDist(gen);
                    
                    // Check if it's a wall
                    if (maze[r][c] == '#') {
                        // Check if this wall separates two path cells
                        // Check horizontal neighbors (left and right)
                        if (c >= 2 && c < cols - 2) {
                            if (maze[r][c - 1] == '.' && maze[r][c + 1] == '.') {
                                maze[r][c] = '.';  // Remove wall to create horizontal loop
                                found = true;
                            }
                        }
                        
                        // Check vertical neighbors (up and down) if horizontal didn't work
                        if (!found && r >= 2 && r < rows - 2) {
                            if (maze[r - 1][c] == '.' && maze[r + 1][c] == '.') {
                                maze[r][c] = '.';  // Remove wall to create vertical loop
                                found = true;
                            }
                        }
                    }
                    attempts++;
                }
            }
            
            // Set start and goal positions far apart
            playerRow = 1;
            playerCol = 1;
            goalRow = rows - 2;
            goalCol = cols - 2;
            
            // Ensure start and goal are paths
            maze[playerRow][playerCol] = '.';
            maze[goalRow][goalCol] = '.';
            
            // Place key somewhere in the middle of the maze (far from start and goal)
            // Use existing random generator from above
            uniform_int_distribution<> keyRowDist(rows / 4, 3 * rows / 4);
            uniform_int_distribution<> keyColDist(cols / 4, 3 * cols / 4);
            int keyRow = keyRowDist(gen);
            int keyCol = keyColDist(gen);
            int attempts = 0;
            // Find a path cell for the key
            while (maze[keyRow][keyCol] != '.' && attempts < 100) {
                keyRow = keyRowDist(gen);
                keyCol = keyColDist(gen);
                attempts++;
            }
            if (maze[keyRow][keyCol] == '.') {
                maze[keyRow][keyCol] = 'K';
            }
            
            // Add some mud cells (5-10 random mud patches)
            uniform_int_distribution<> mudCount(5, 10);
            int numMud = mudCount(gen);
            uniform_int_distribution<> mudRowDist(1, rows - 2);
            uniform_int_distribution<> mudColDist(1, cols - 2);
            for (int i = 0; i < numMud; i++) {
                int mudR = mudRowDist(gen);
                int mudC = mudColDist(gen);
                if (maze[mudR][mudC] == '.' && !(mudR == playerRow && mudC == playerCol) && 
                    !(mudR == goalRow && mudC == goalCol) && !(mudR == keyRow && mudC == keyCol)) {
                    maze[mudR][mudC] = 'M';
                }
            }
            
        } else {
            // Levels 1 and 2 use hardcoded layouts
            const auto& data = levels[index];

            rows = static_cast<int>(data.layout.size());
            cols = rows > 0 ? static_cast<int>(data.layout[0].size()) : 0;

            maze.assign(rows, vector<char>(cols, '#'));
            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    maze[r][c] = data.layout[r][c];
                }
            }

            playerRow = data.startRow;
            playerCol = data.startCol;
            goalRow = data.goalRow;
            goalCol = data.goalCol;
        }

        gameWon = false;
        hasKey = false;  // Reset key status when loading a new level
        stepsTaken = 0;
        lastPlayerRow = playerRow;
        lastPlayerCol = playerCol;
        cachedPath = nullopt;  // Invalidate cache when level changes
        gameClock.restart();  // Start/reset the game clock

        if (playerRow >= 0 && playerRow < rows && playerCol >= 0 && playerCol < cols) {
            maze[playerRow][playerCol] = 'P';
        }
        if (goalRow >= 0 && goalRow < rows && goalCol >= 0 && goalCol < cols) {
            maze[goalRow][goalCol] = 'G';
        }
    }
    
    // Draw the entire maze
    void drawMaze() {
        // 1. Start by drawing the backgroundColor to clear the window
        RectangleShape background(Vector2f(
            cols * CELL_SIZE + WINDOW_PADDING * 2,
            rows * CELL_SIZE + WINDOW_PADDING * 2 + 100  // Extra space for text
        ));
        background.setFillColor(backgroundColor);
        background.setPosition(Vector2f(0, 0));  // SFML 3.0 requires Vector2f
        window->draw(background);
        
        // 2. Handle name input UI - skip main game drawing when awaiting name input
        if (awaitingNameInput) {
            Vector2u size = window->getSize();
            
            // Draw gradient-like background overlay (professional dark theme)
            RectangleShape shade(Vector2f(static_cast<float>(size.x), static_cast<float>(size.y)));
            shade.setFillColor(Color(15, 15, 25, 245));  // Dark blue-gray background
            shade.setPosition(Vector2f(0.f, 0.f));
            window->draw(shade);
            
            // Draw decorative border/pattern at top
            RectangleShape topBorder(Vector2f(static_cast<float>(size.x), 4.f));
            topBorder.setFillColor(Color(50, 200, 100));  // Green accent
            topBorder.setPosition(Vector2f(0.f, 0.f));
            window->draw(topBorder);
            
            // Draw decorative pattern lines
            for (int i = 0; i < 3; i++) {
                RectangleShape line(Vector2f(static_cast<float>(size.x), 1.f));
                line.setFillColor(Color(50, 200, 100, 50));
                line.setPosition(Vector2f(0.f, 10.f + i * 15.f));
                window->draw(line);
            }
            
            // Draw game title/logo text
            Text gameTitle(font, "ALGOMAZE", 56);
            gameTitle.setFillColor(Color(50, 200, 100));  // Green
            gameTitle.setStyle(Text::Style::Bold);
            FloatRect titleBounds = gameTitle.getLocalBounds();
            gameTitle.setOrigin(Vector2f(
                titleBounds.position.x + titleBounds.size.x / 2.f,
                titleBounds.position.y + titleBounds.size.y / 2.f
            ));
            gameTitle.setPosition(Vector2f(size.x / 2.f, size.y / 2.f - 200.f));
            window->draw(gameTitle);
            
            // Draw subtitle
            Text subtitle(font, "Welcome, Player", 24);
            subtitle.setFillColor(Color(200, 200, 220));
            FloatRect subtitleBounds = subtitle.getLocalBounds();
            subtitle.setOrigin(Vector2f(
                subtitleBounds.position.x + subtitleBounds.size.x / 2.f,
                subtitleBounds.position.y + subtitleBounds.size.y / 2.f
            ));
            subtitle.setPosition(Vector2f(size.x / 2.f, size.y / 2.f - 140.f));
            window->draw(subtitle);
            
            // Draw name prompt text with better styling
            FloatRect promptBounds = namePromptText.getLocalBounds();
            namePromptText.setOrigin(Vector2f(
                promptBounds.position.x + promptBounds.size.x / 2.f,
                promptBounds.position.y + promptBounds.size.y / 2.f
            ));
            namePromptText.setPosition(Vector2f(size.x / 2.f, size.y / 2.f - 80.f));
            namePromptText.setFillColor(Color(180, 200, 255));
            window->draw(namePromptText);
            
            // Draw professional input box with border and shadow
            float boxWidth = 450.f;
            float boxHeight = 70.f;
            float boxX = size.x / 2.f - boxWidth / 2.f;
            float boxY = size.y / 2.f - 10.f;
            
            // Shadow
            RectangleShape shadow(Vector2f(boxWidth + 6.f, boxHeight + 6.f));
            shadow.setFillColor(Color(0, 0, 0, 150));
            shadow.setPosition(Vector2f(boxX + 3.f, boxY + 3.f));
            window->draw(shadow);
            
            // Input box background
            RectangleShape inputBox(Vector2f(boxWidth, boxHeight));
            inputBox.setFillColor(Color(30, 35, 45));  // Dark gray-blue
            inputBox.setOutlineThickness(2.f);
            inputBox.setOutlineColor(Color(50, 200, 100));  // Green border
            inputBox.setPosition(Vector2f(boxX, boxY));
            window->draw(inputBox);
            
            // Inner glow effect
            RectangleShape innerGlow(Vector2f(boxWidth - 4.f, boxHeight - 4.f));
            innerGlow.setFillColor(Color::Transparent);
            innerGlow.setOutlineThickness(1.f);
            innerGlow.setOutlineColor(Color(50, 200, 100, 100));
            innerGlow.setPosition(Vector2f(boxX + 2.f, boxY + 2.f));
            window->draw(innerGlow);
            
            // Draw player name text inside the box
            string displayName = playerName;
            if (displayName.empty()) {
                displayName = "";
            }
            
            Text nameText(font, displayName, 32);
            nameText.setFillColor(Color(220, 255, 220));  // Light green-white
            nameText.setStyle(Text::Style::Bold);
            FloatRect nameBounds = nameText.getLocalBounds();
            nameText.setOrigin(Vector2f(
                nameBounds.position.x,
                nameBounds.position.y + nameBounds.size.y / 2.f
            ));
            nameText.setPosition(Vector2f(boxX + 20.f, boxY + boxHeight / 2.f));
            window->draw(nameText);
            
            // Animated blinking cursor
            float cursorBlinkTime = cursorBlinkClock.getElapsedTime().asSeconds();
            bool showCursor = (static_cast<int>(cursorBlinkTime * 2) % 2) == 0;
            
            if (showCursor) {
                float cursorX = boxX + 20.f + nameBounds.size.x;
                if (displayName.empty()) {
                    cursorX = boxX + 20.f;
                }
                
                RectangleShape cursor(Vector2f(3.f, 36.f));
                cursor.setFillColor(Color(50, 200, 100));  // Green cursor
                cursor.setPosition(Vector2f(cursorX, boxY + (boxHeight - 36.f) / 2.f));
                window->draw(cursor);
            }
            
            // Character count indicator
            string charCount = to_string(playerName.length()) + " / 15";
            Text countText(font, charCount, 16);
            countText.setFillColor(Color(150, 150, 170));
            FloatRect countBounds = countText.getLocalBounds();
            countText.setOrigin(Vector2f(
                countBounds.position.x + countBounds.size.x,
                countBounds.position.y + countBounds.size.y / 2.f
            ));
            countText.setPosition(Vector2f(boxX + boxWidth - 15.f, boxY + boxHeight / 2.f));
            window->draw(countText);
            
            // Draw instruction text with better styling
            Text instructionText(font, "Press ENTER to continue", 20);
            instructionText.setFillColor(Color(150, 180, 200));
            instructionText.setStyle(Text::Style::Italic);
            FloatRect instructionBounds = instructionText.getLocalBounds();
            instructionText.setOrigin(Vector2f(
                instructionBounds.position.x + instructionBounds.size.x / 2.f,
                instructionBounds.position.y + instructionBounds.size.y / 2.f
            ));
            instructionText.setPosition(Vector2f(size.x / 2.f, size.y / 2.f + 100.f));
            window->draw(instructionText);
            
            // Draw hint text
            Text hintText(font, "Tip: Use letters, numbers, and spaces only", 16);
            hintText.setFillColor(Color(100, 120, 140));
            FloatRect hintBounds = hintText.getLocalBounds();
            hintText.setOrigin(Vector2f(
                hintBounds.position.x + hintBounds.size.x / 2.f,
                hintBounds.position.y + hintBounds.size.y / 2.f
            ));
            hintText.setPosition(Vector2f(size.x / 2.f, size.y / 2.f + 130.f));
            window->draw(hintText);
            
            // Draw decorative bottom border
            RectangleShape bottomBorder(Vector2f(static_cast<float>(size.x), 4.f));
            bottomBorder.setFillColor(Color(50, 200, 100));  // Green accent
            bottomBorder.setPosition(Vector2f(0.f, size.y - 4.f));
            window->draw(bottomBorder);
            
            return;  // Immediately return after drawing name input overlay
        }
        // 3. Handle level selection screen
        else if (awaitingLevelSelection) {
            Vector2u size = window->getSize();
            
            // Draw gradient-like background overlay (professional dark theme)
            RectangleShape shade(Vector2f(static_cast<float>(size.x), static_cast<float>(size.y)));
            shade.setFillColor(Color(15, 15, 25, 245));  // Dark blue-gray background
            shade.setPosition(Vector2f(0.f, 0.f));
            window->draw(shade);
            
            // Draw decorative border/pattern at top
            RectangleShape topBorder(Vector2f(static_cast<float>(size.x), 4.f));
            topBorder.setFillColor(Color(50, 200, 100));  // Green accent
            topBorder.setPosition(Vector2f(0.f, 0.f));
            window->draw(topBorder);
            
            // Draw decorative pattern lines
            for (int i = 0; i < 3; i++) {
                RectangleShape line(Vector2f(static_cast<float>(size.x), 1.f));
                line.setFillColor(Color(50, 200, 100, 50));
                line.setPosition(Vector2f(0.f, 10.f + i * 15.f));
                window->draw(line);
            }
            
            // Draw game title
            Text gameTitle(font, "ALGOMAZE", 56);
            gameTitle.setFillColor(Color(50, 200, 100));  // Green
            gameTitle.setStyle(Text::Style::Bold);
            FloatRect titleBounds = gameTitle.getLocalBounds();
            gameTitle.setOrigin(Vector2f(
                titleBounds.position.x + titleBounds.size.x / 2.f,
                titleBounds.position.y + titleBounds.size.y / 2.f
            ));
            gameTitle.setPosition(Vector2f(size.x / 2.f, 80.f));
            window->draw(gameTitle);
            
            // Display player name
            Text playerGreeting(font, "Welcome, " + playerName + "!", 28);
            playerGreeting.setFillColor(Color(200, 220, 255));
            playerGreeting.setStyle(Text::Style::Bold);
            FloatRect greetingBounds = playerGreeting.getLocalBounds();
            playerGreeting.setOrigin(Vector2f(
                greetingBounds.position.x + greetingBounds.size.x / 2.f,
                greetingBounds.position.y + greetingBounds.size.y / 2.f
            ));
            playerGreeting.setPosition(Vector2f(size.x / 2.f, 140.f));
            window->draw(playerGreeting);
            
            // Draw subtitle
            Text subtitle(font, "Choose Your Challenge", 24);
            subtitle.setFillColor(Color(180, 200, 220));
            FloatRect subtitleBounds = subtitle.getLocalBounds();
            subtitle.setOrigin(Vector2f(
                subtitleBounds.position.x + subtitleBounds.size.x / 2.f,
                subtitleBounds.position.y + subtitleBounds.size.y / 2.f
            ));
            subtitle.setPosition(Vector2f(size.x / 2.f, 180.f));
            window->draw(subtitle);
            
            // Level card dimensions
            float cardWidth = 280.f;
            float cardHeight = 200.f;
            float cardSpacing = 30.f;
            float totalWidth = 3 * cardWidth + 2 * cardSpacing;
            float startX = size.x / 2.f - totalWidth / 2.f;
            float cardY = size.y / 2.f - 20.f;
            
            // Level data: [difficulty name, color, description]
            vector<tuple<string, Color, string>> levelData = {
                {"EASY", Color(100, 200, 100), "Simple maze layout\nPerfect for beginners"},
                {"MEDIUM", Color(200, 180, 100), "Complex pathfinding\nMore challenging"},
                {"HARD", Color(200, 100, 100), "Dynamic generation\nKeys & obstacles\nExpert level"}
            };
            
            // Draw level selection cards
            for (int i = 0; i < 3; i++) {
                float cardX = startX + i * (cardWidth + cardSpacing);
                
                // Card shadow
                RectangleShape shadow(Vector2f(cardWidth + 6.f, cardHeight + 6.f));
                shadow.setFillColor(Color(0, 0, 0, 150));
                shadow.setPosition(Vector2f(cardX + 3.f, cardY + 3.f));
                window->draw(shadow);
                
                // Card background
                RectangleShape card(Vector2f(cardWidth, cardHeight));
                card.setFillColor(Color(25, 30, 40));  // Dark gray-blue
                card.setOutlineThickness(2.f);
                auto levelColor = get<1>(levelData[i]);
                card.setOutlineColor(levelColor);
                card.setPosition(Vector2f(cardX, cardY));
                window->draw(card);
                
                // Inner glow
                RectangleShape innerGlow(Vector2f(cardWidth - 4.f, cardHeight - 4.f));
                innerGlow.setFillColor(Color::Transparent);
                innerGlow.setOutlineThickness(1.f);
                innerGlow.setOutlineColor(Color(levelColor.r, levelColor.g, levelColor.b, 100));
                innerGlow.setPosition(Vector2f(cardX + 2.f, cardY + 2.f));
                window->draw(innerGlow);
                
                // Level number badge
                CircleShape badge(25.f);
                badge.setFillColor(levelColor);
                badge.setPosition(Vector2f(cardX + cardWidth / 2.f - 25.f, cardY + 15.f));
                window->draw(badge);
                
                Text levelNum(font, to_string(i + 1), 32);
                levelNum.setFillColor(Color::White);
                levelNum.setStyle(Text::Style::Bold);
                FloatRect numBounds = levelNum.getLocalBounds();
                levelNum.setOrigin(Vector2f(
                    numBounds.position.x + numBounds.size.x / 2.f,
                    numBounds.position.y + numBounds.size.y / 2.f
                ));
                levelNum.setPosition(Vector2f(cardX + cardWidth / 2.f, cardY + 40.f));
                window->draw(levelNum);
                
                // Difficulty name
                Text difficultyText(font, get<0>(levelData[i]), 22);
                difficultyText.setFillColor(levelColor);
                difficultyText.setStyle(Text::Style::Bold);
                FloatRect diffBounds = difficultyText.getLocalBounds();
                difficultyText.setOrigin(Vector2f(
                    diffBounds.position.x + diffBounds.size.x / 2.f,
                    diffBounds.position.y + diffBounds.size.y / 2.f
                ));
                difficultyText.setPosition(Vector2f(cardX + cardWidth / 2.f, cardY + 85.f));
                window->draw(difficultyText);
                
                // Description (split into lines)
                string desc = get<2>(levelData[i]);
                vector<string> descLines;
                size_t pos = 0;
                while ((pos = desc.find('\n')) != string::npos) {
                    descLines.push_back(desc.substr(0, pos));
                    desc = desc.substr(pos + 1);
                }
                descLines.push_back(desc);
                
                for (size_t j = 0; j < descLines.size(); j++) {
                    Text descText(font, descLines[j], 16);
                    descText.setFillColor(Color(180, 200, 220));
                    FloatRect descBounds = descText.getLocalBounds();
                    descText.setOrigin(Vector2f(
                        descBounds.position.x + descBounds.size.x / 2.f,
                        descBounds.position.y + descBounds.size.y / 2.f
                    ));
                    descText.setPosition(Vector2f(
                        cardX + cardWidth / 2.f,
                        cardY + 115.f + j * 22.f
                    ));
                    window->draw(descText);
                }
                
                // Key indicator for Level 3
                if (i == 2) {
                    Text keyIndicator(font, "\u2022 Requires Key", 14);
                    keyIndicator.setFillColor(Color(255, 215, 0));
                    FloatRect keyBounds = keyIndicator.getLocalBounds();
                    keyIndicator.setOrigin(Vector2f(
                        keyBounds.position.x + keyBounds.size.x / 2.f,
                        keyBounds.position.y + keyBounds.size.y / 2.f
                    ));
                    keyIndicator.setPosition(Vector2f(cardX + cardWidth / 2.f, cardY + 175.f));
                    window->draw(keyIndicator);
                }
                
                // Key number indicator
                Text keyPrompt(font, "Press " + to_string(i + 1), 18);
                keyPrompt.setFillColor(Color(150, 180, 200));
                keyPrompt.setStyle(Text::Style::Italic);
                FloatRect keyPromptBounds = keyPrompt.getLocalBounds();
                keyPrompt.setOrigin(Vector2f(
                    keyPromptBounds.position.x + keyPromptBounds.size.x / 2.f,
                    keyPromptBounds.position.y + keyPromptBounds.size.y / 2.f
                ));
                keyPrompt.setPosition(Vector2f(cardX + cardWidth / 2.f, cardY + cardHeight + 15.f));
                window->draw(keyPrompt);
            }
            
            // Draw instruction text at bottom
            Text instructionText(font, "Select a level to begin your journey", 20);
            instructionText.setFillColor(Color(150, 180, 200));
            instructionText.setStyle(Text::Style::Italic);
            FloatRect instructionBounds = instructionText.getLocalBounds();
            instructionText.setOrigin(Vector2f(
                instructionBounds.position.x + instructionBounds.size.x / 2.f,
                instructionBounds.position.y + instructionBounds.size.y / 2.f
            ));
            instructionText.setPosition(Vector2f(size.x / 2.f, size.y - 80.f));
            window->draw(instructionText);
            
            // Draw hint text
            Text hintText(font, "Tip: You can change level anytime with keys 1-3", 16);
            hintText.setFillColor(Color(100, 120, 140));
            FloatRect hintBounds = hintText.getLocalBounds();
            hintText.setOrigin(Vector2f(
                hintBounds.position.x + hintBounds.size.x / 2.f,
                hintBounds.position.y + hintBounds.size.y / 2.f
            ));
            hintText.setPosition(Vector2f(size.x / 2.f, size.y - 50.f));
            window->draw(hintText);
            
            // Draw decorative bottom border
            RectangleShape bottomBorder(Vector2f(static_cast<float>(size.x), 4.f));
            bottomBorder.setFillColor(Color(50, 200, 100));  // Green accent
            bottomBorder.setPosition(Vector2f(0.f, size.y - 4.f));
            window->draw(bottomBorder);
            
            return;  // Immediately return after drawing level selection overlay
        }
        
        // 4. The remaining code only executes when both flags are false (normal gameplay)
        // Draw each cell
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                RectangleShape cell(Vector2f(CELL_SIZE - 2, CELL_SIZE - 2));
                cell.setPosition(Vector2f(
                    WINDOW_PADDING + j * CELL_SIZE + 1,
                    WINDOW_PADDING + i * CELL_SIZE + 1
                ));
                
                if (maze[i][j] == '#') {
                    // Wall
                    cell.setFillColor(wallColor);
                } else if (maze[i][j] == 'P') {
                    // Player - draw as circle for better visibility
                    CircleShape playerCircle(CELL_SIZE / 2 - 2);
                    playerCircle.setFillColor(playerColor);
                    playerCircle.setPosition(Vector2f(
                        WINDOW_PADDING + j * CELL_SIZE + 1,
                        WINDOW_PADDING + i * CELL_SIZE + 1
                    ));
                    window->draw(cell);  // Background
                    window->draw(playerCircle);
                    continue;
                } else if (maze[i][j] == 'G') {
                    // Goal - draw with glow effect (blocked if no key)
                    if (!hasKey) {
                        cell.setFillColor(Color(goalColor.r / 2, goalColor.g / 2, goalColor.b / 2));  // Darker when blocked
                    } else {
                        cell.setFillColor(goalColor);
                    }
                    CircleShape glow(CELL_SIZE / 1.5f);
                    glow.setFillColor(Color(goalColor.r, goalColor.g, goalColor.b, hasKey ? 100 : 50));
                    glow.setPosition(Vector2f(
                        WINDOW_PADDING + j * CELL_SIZE + CELL_SIZE / 6,
                        WINDOW_PADDING + i * CELL_SIZE + CELL_SIZE / 6
                    ));
                    window->draw(cell);  // Background
                    window->draw(glow);
                } else if (maze[i][j] == 'M') {
                    // Mud - brown color
                    cell.setFillColor(mudColor);
                } else if (maze[i][j] == 'K') {
                    // Key - gold color
                    cell.setFillColor(keyColor);
                    CircleShape keyCircle(CELL_SIZE / 3.0f);
                    keyCircle.setFillColor(keyColor);
                    keyCircle.setPosition(Vector2f(
                        WINDOW_PADDING + j * CELL_SIZE + CELL_SIZE / 3,
                        WINDOW_PADDING + i * CELL_SIZE + CELL_SIZE / 3
                    ));
                    window->draw(cell);  // Background
                    window->draw(keyCircle);
                    continue;
                } else {
                    // Path
                    cell.setFillColor(pathColor);
                }
                
                window->draw(cell);
            }
        }
        
        // Draw UI text
        int windowWidth = cols * CELL_SIZE + WINDOW_PADDING * 2;
        int textY = rows * CELL_SIZE + WINDOW_PADDING + 20;
        
        Text titleText(font, "=== ALGOMAZE - Navigate to the Goal! ===", 20);  // SFML 3.0 requires font, string, size
        titleText.setFillColor(Color::White);
        titleText.setPosition(Vector2f(20, textY));
        window->draw(titleText);
        
        // Display player name
        Text playerNameText(font, "Player: " + playerName, 16);
        playerNameText.setFillColor(Color(200, 255, 200));
        playerNameText.setPosition(Vector2f(20, textY + 20));
        window->draw(playerNameText);
        
        Text controlsText(font, "Controls: Arrow Keys or WASD to move | ESC to quit", 16);
        controlsText.setFillColor(Color(200, 200, 200));
        controlsText.setPosition(Vector2f(20, textY + 40));
        window->draw(controlsText);
        
        // Get shortest path once for both visualization and text display
        // Only recalculate if player moved or cache is invalid
        // (Note: This code only executes during gameplay, so flags are already false)
        if (!cachedPath.has_value() || lastPlayerRow != playerRow || lastPlayerCol != playerCol) {
            cachedPath = findShortestPath();
            lastPlayerRow = playerRow;
            lastPlayerCol = playerCol;
        }
        optional<vector<Cell>> pathOpt = cachedPath;
        
        // Shortest path visualization removed - no yellow dots displayed
        // (Path calculation still happens for display in UI text, but visualization is disabled)
        
        // UI elements below maze with fixed 20-pixel separation
        // Level text at textY + 60 (20 pixels after Controls, not 50 to avoid overlap)
        Text levelText(font, "Level " + to_string(currentLevel) + " of " + to_string(levels.size()), 16);
        levelText.setFillColor(Color(180, 200, 255));
        levelText.setPosition(Vector2f(20, textY + 60));
        window->draw(levelText);
        
        // Shortest Path at textY + 80 (20 pixels after Level)
        if (pathOpt.has_value()) {
            int pathSteps = static_cast<int>(pathOpt.value().size()) - 1;  // Steps = path size - 1
            Text pathText(font, "Shortest Path: " + to_string(pathSteps) + " steps", 16);
            pathText.setFillColor(Color(150, 255, 150));
            pathText.setPosition(Vector2f(20, textY + 80));
            window->draw(pathText);
        } else {
            Text pathText(font, "Goal is unreachable!", 16);
            pathText.setFillColor(Color(255, 150, 150));
            pathText.setPosition(Vector2f(20, textY + 80));
            window->draw(pathText);
        }
        
        // Display key status at textY + 100 (20 pixels after Shortest Path)
        // Only show "Key: Found!" when key is collected, don't display "Key: Not Found"
        if (hasKey) {
            Text keyStatusText(font, "Key: Found!", 16);
            keyStatusText.setFillColor(Color(255, 215, 0));
            keyStatusText.setPosition(Vector2f(20, textY + 100));
            window->draw(keyStatusText);
        }
        // Removed "Key: Not Found" display - commented out as requested
        // else {
        //     Text keyStatusText(font, "Key: Not Found", 16);
        //     keyStatusText.setFillColor(Color(150, 150, 150));
        //     keyStatusText.setPosition(Vector2f(20, textY + 100));
        //     window->draw(keyStatusText);
        // }
        
        // Display elapsed time at textY + 120 (20 pixels after Key Status, or after Shortest Path if no key)
        Time elapsed = gameClock.getElapsedTime();
        int seconds = static_cast<int>(elapsed.asSeconds());
        int minutes = seconds / 60;
        seconds = seconds % 60;
        
        string elapsedTimeStr = "Elapsed: ";
        if (minutes > 0) {
            elapsedTimeStr += to_string(minutes) + "m ";
        }
        elapsedTimeStr += to_string(seconds) + "s";
        
        Text timeText(font, elapsedTimeStr, 16);
        timeText.setFillColor(Color(255, 200, 100));
        // Position based on whether key is displayed or not
        int elapsedTimeY = hasKey ? textY + 120 : textY + 100;
        timeText.setPosition(Vector2f(20, elapsedTimeY));
        window->draw(timeText);
        
        // Steps Taken at 20 pixels after Elapsed Time
        Text stepsText(font, "Steps Taken: " + to_string(stepsTaken), 16);
        stepsText.setFillColor(Color(200, 200, 255));
        int stepsY = hasKey ? textY + 140 : textY + 120;
        stepsText.setPosition(Vector2f(20, stepsY));
        window->draw(stepsText);
        
        // Legend (only drawn during gameplay)
        int legendX = windowWidth - 200;
        int legendY = 20;
        drawLegend(legendX, legendY);
    }
    
    // Draw legend for maze elements
    void drawLegend(int x, int y) {
        Text legendTitle(font, "Legend:", 16);
        legendTitle.setFillColor(Color::White);
        legendTitle.setPosition(Vector2f(x, y));
        window->draw(legendTitle);
        
        // Player
        CircleShape playerIcon(8);
        playerIcon.setFillColor(playerColor);
        playerIcon.setPosition(Vector2f(x, y + 25));
        window->draw(playerIcon);
        
        Text playerText(font, " = Player", 14);
        playerText.setFillColor(Color::White);
        playerText.setPosition(Vector2f(x + 20, y + 20));
        window->draw(playerText);
        
        // Goal
        RectangleShape goalIcon(Vector2f(16, 16));
        goalIcon.setFillColor(goalColor);
        goalIcon.setPosition(Vector2f(x, y + 50));
        window->draw(goalIcon);
        
        Text goalText(font, " = Goal", 14);
        goalText.setFillColor(Color::White);
        goalText.setPosition(Vector2f(x + 20, y + 47));
        window->draw(goalText);
        
        // Wall
        RectangleShape wallIcon(Vector2f(16, 16));
        wallIcon.setFillColor(wallColor);
        wallIcon.setPosition(Vector2f(x, y + 75));
        window->draw(wallIcon);
        
        Text wallText(font, " = Wall", 14);
        wallText.setFillColor(Color::White);
        wallText.setPosition(Vector2f(x + 20, y + 72));
        window->draw(wallText);
        
        // Path
        RectangleShape pathIcon(Vector2f(16, 16));
        pathIcon.setFillColor(pathColor);
        pathIcon.setPosition(Vector2f(x, y + 100));
        window->draw(pathIcon);
        
        Text pathText(font, " = Path", 14);
        pathText.setFillColor(Color::White);
        pathText.setPosition(Vector2f(x + 20, y + 97));
        window->draw(pathText);
    }
    
    // Check if a cell is valid (within bounds and not a wall)
    // Returns true if the cell is either '.' (PATH) OR 'G' (GOAL)
    // Returns false only if the cell is '#' (WALL) or out of bounds
    bool isValidCell(int row, int col) {
        if (row < 0 || row >= rows || col < 0 || col >= cols) {
            return false;
        }
        if (maze[row][col] == '#') {
            return false;
        }
        // Allow both '.' (PATH) and 'G' (GOAL) cells
        return true;
    }
    
    // BFS algorithm to find shortest path from player to goal
    optional<vector<Cell>> findShortestPath() {
        queue<Cell> q;
        vector<vector<bool>> visited(rows, vector<bool>(cols, false));
        vector<vector<Cell>> parent(rows, vector<Cell>(cols, Cell(-1, -1, -1)));  // Parent matrix for path reconstruction
        
        // Safety check for invalid dimensions
        if (rows <= 0 || cols <= 0 || playerRow < 0 || playerRow >= rows || 
            playerCol < 0 || playerCol >= cols || goalRow < 0 || goalRow >= rows || 
            goalCol < 0 || goalCol >= cols) {
            return nullopt;
        }
        
        q.push(Cell(playerRow, playerCol, 0));
        visited[playerRow][playerCol] = true;
        parent[playerRow][playerCol] = Cell(-1, -1, -1);  // Start cell has no parent (sentinel)
        
        while (!q.empty()) {
            Cell current = q.front();
            q.pop();
            
            if (current.row == goalRow && current.col == goalCol) {
                // Goal found - backtrack to build the path
                vector<Cell> path;
                Cell backtrack = current;
                int maxPathLength = rows * cols;  // Safety limit to prevent infinite loops
                int pathLength = 0;
                
                // Backtrack from goal to start
                while (backtrack.row != -1 && backtrack.col != -1 && pathLength < maxPathLength) {
                    path.push_back(backtrack);
                    Cell next = parent[backtrack.row][backtrack.col];
                    
                    // Stop if we've reached the start (parent is sentinel)
                    if (next.row == -1 && next.col == -1) {
                        break;
                    }
                    
                    backtrack = next;
                    pathLength++;
                }
                
                // Reverse to get path from start to goal
                reverse(path.begin(), path.end());
                return path;
            }
            
            for (int i = 0; i < 4; i++) {
                int newRow = current.row + dx[i];
                int newCol = current.col + dy[i];
                
                if (isValidCell(newRow, newCol) && !visited[newRow][newCol]) {
                    visited[newRow][newCol] = true;
                    parent[newRow][newCol] = current;  // Store parent for backtracking
                    q.push(Cell(newRow, newCol, current.distance + 1));
                }
            }
        }
        
        // Goal is unreachable
        return nullopt;
    }
    
    // Move player in the specified direction
    bool movePlayer(int direction) {
        // Check if we can move (mud slows down movement)
        int currentTime = static_cast<int>(movementClock.getElapsedTime().asMilliseconds());
        bool isOnMud = (playerRow >= 0 && playerRow < rows && playerCol >= 0 && playerCol < cols && 
                        maze[playerRow][playerCol] == 'M');
        int moveDelay = isOnMud ? 200 : 50;  // Mud: 200ms, Normal: 50ms
        
        if (currentTime - lastMoveTime < moveDelay) {
            return false;  // Too soon to move again
        }
        
        int newRow = playerRow + dx[direction];
        int newCol = playerCol + dy[direction];
        
        if (!isValidCell(newRow, newCol)) {
            return false;
        }
        
        // Clear old player position
        char oldCell = maze[playerRow][playerCol];
        if (oldCell == 'G') {
            maze[playerRow][playerCol] = 'G';  // Restore goal cell
        } else if (oldCell == 'M') {
            maze[playerRow][playerCol] = 'M';  // Keep mud cell
        } else if (oldCell == 'K') {
            maze[playerRow][playerCol] = '.';  // Key is collected, restore path
        } else {
            maze[playerRow][playerCol] = '.';  // Restore path cell
        }
        
        // Update player position to new location
        playerRow = newRow;
        playerCol = newCol;
        
        // Check if player collected key
        if (maze[playerRow][playerCol] == 'K') {
            hasKey = true;
            maze[playerRow][playerCol] = 'P';
        }
        // Check if player reached the goal
        // For Level 3, requires key. For Levels 1-2, no key required.
        else if (maze[playerRow][playerCol] == 'G') {
            if (currentLevel == 3) {
                // Level 3 requires key to win
                if (hasKey) {
                    gameWon = true;
                }
                // Player can step on goal even without key (just won't win yet)
            } else {
                // Levels 1-2 don't require key
                gameWon = true;
            }
            maze[playerRow][playerCol] = 'P';
        } else if (maze[playerRow][playerCol] == 'M') {
            maze[playerRow][playerCol] = 'P';  // Player on mud (will be drawn as P over M)
        } else {
            maze[playerRow][playerCol] = 'P';
        }
        
        lastMoveTime = currentTime;  // Update last move time
        stepsTaken++;  // Increment step counter for successful move
        cachedPath = nullopt;  // Invalidate cache when player moves
        return true;
    }
    
    // Handle keyboard input (SFML 3.0 style)
    void handleInput() {
        optional<Event> eventOpt;
        while ((eventOpt = window->pollEvent())) {
            Event event = eventOpt.value();
            
            if (event.is<Event::Closed>()) {
                window->close();
                return;
            }
            
            // Handle name input
            if (awaitingNameInput) {
                if (event.is<Event::TextEntered>()) {
                    const auto* textEvent = event.getIf<Event::TextEntered>();
                    if (textEvent) {
                        char c = static_cast<char>(textEvent->unicode);
                        
                        // Handle Enter key
                        if (c == '\r' || c == '\n') {
                            if (!playerName.empty()) {
                                awaitingNameInput = false;
                                awaitingLevelSelection = true;
                            }
                            continue;
                        }
                        
                        // Handle Backspace
                        if (c == '\b' || c == 8) {
                            if (!playerName.empty()) {
                                playerName.pop_back();
                            }
                            continue;
                        }
                        
                        // Handle valid characters (letters, numbers, spaces)
                        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || 
                            (c >= '0' && c <= '9') || c == ' ') {
                            if (playerName.length() < 15) {
                                playerName += c;
                            }
                            continue;
                        }
                    }
                }
                // Ignore other events while awaiting name input
                continue;
            }
            
            if (event.is<Event::KeyPressed>()) {
                const auto* keyEvent = event.getIf<Event::KeyPressed>();
                if (keyEvent) {
                    // ESC key
                    if (keyEvent->code == Keyboard::Key::Escape) {
                        window->close();
                        return;
                    }

                    // Level selection keys (1-3) - only work when awaiting level selection
                    if (awaitingLevelSelection) {
                        if (keyEvent->code == Keyboard::Key::Num1 || keyEvent->code == Keyboard::Key::Numpad1) {
                            loadLevel(1);
                            awaitingNameInput = false;  // Ensure both flags are false
                            awaitingLevelSelection = false;
                            continue;
                        }
                        if (keyEvent->code == Keyboard::Key::Num2 || keyEvent->code == Keyboard::Key::Numpad2) {
                            loadLevel(2);
                            awaitingNameInput = false;  // Ensure both flags are false
                            awaitingLevelSelection = false;
                            continue;
                        }
                        if (keyEvent->code == Keyboard::Key::Num3 || keyEvent->code == Keyboard::Key::Numpad3) {
                            loadLevel(3);
                            awaitingNameInput = false;  // Ensure both flags are false
                            awaitingLevelSelection = false;
                            continue;
                        }
                        // Ignore other keys until the player chooses a level
                        continue;
                    }
                    
                    // Arrow keys
                    if (keyEvent->code == Keyboard::Key::Up) {
                        movePlayer(0);
                    } else if (keyEvent->code == Keyboard::Key::Down) {
                        movePlayer(1);
                    } else if (keyEvent->code == Keyboard::Key::Left) {
                        movePlayer(2);
                    } else if (keyEvent->code == Keyboard::Key::Right) {
                        movePlayer(3);
                    }
                    
                    // WASD keys
                    if (keyEvent->code == Keyboard::Key::W) {
                        movePlayer(0);
                    } else if (keyEvent->code == Keyboard::Key::S) {
                        movePlayer(1);
                    } else if (keyEvent->code == Keyboard::Key::A) {
                        movePlayer(2);
                    } else if (keyEvent->code == Keyboard::Key::D) {
                        movePlayer(3);
                    }
                }
            }
        }
    }
    
    // Check if the game is won
    bool isGameWon() {
        return gameWon;
    }
    
    // Display win message
    void displayWinMessage(float finalElapsedTime) {
        // window->clear(backgroundColor) is the absolute first line of code inside the function body
        window->clear(backgroundColor);
        
        // Use the provided finalElapsedTime parameter to display final time
        int finalSeconds = static_cast<int>(finalElapsedTime);
        int finalMinutes = finalSeconds / 60;
        finalSeconds = finalSeconds % 60;
        
        string finalTimeStr = "";
        if (finalMinutes > 0) {
            finalTimeStr += to_string(finalMinutes) + "m ";
        }
        finalTimeStr += to_string(finalSeconds) + "s";
        
        // Draw win message
        Text winTitle(font, "CONGRATULATIONS!", 48);
        winTitle.setFillColor(Color(50, 200, 50));
        winTitle.setStyle(Text::Style::Bold);
        
        // Center the text (SFML 3.0 uses position/size instead of left/width)
        FloatRect textRect = winTitle.getLocalBounds();
        winTitle.setOrigin(Vector2f(
            textRect.position.x + textRect.size.x / 2.0f,
            textRect.position.y + textRect.size.y / 2.0f
        ));
        winTitle.setPosition(Vector2f(
            window->getSize().x / 2.0f,
            window->getSize().y / 2.0f - 100
        ));
        window->draw(winTitle);
        
        Text winSubtitle(font, "You successfully reached the goal!", 24);
        winSubtitle.setFillColor(Color::White);
        
        textRect = winSubtitle.getLocalBounds();
        winSubtitle.setOrigin(Vector2f(
            textRect.position.x + textRect.size.x / 2.0f,
            textRect.position.y + textRect.size.y / 2.0f
        ));
        winSubtitle.setPosition(Vector2f(
            window->getSize().x / 2.0f,
            window->getSize().y / 2.0f - 50
        ));
        window->draw(winSubtitle);
        
        // Display final time
        Text timeText(font, "Time: " + finalTimeStr, 20);
        timeText.setFillColor(Color(255, 200, 100));
        
        textRect = timeText.getLocalBounds();
        timeText.setOrigin(Vector2f(
            textRect.position.x + textRect.size.x / 2.0f,
            textRect.position.y + textRect.size.y / 2.0f
        ));
        timeText.setPosition(Vector2f(
            window->getSize().x / 2.0f,
            window->getSize().y / 2.0f + 10
        ));
        window->draw(timeText);
        
        // Display total steps taken
        Text stepsText(font, "Steps Taken: " + to_string(stepsTaken), 20);
        stepsText.setFillColor(Color(200, 200, 255));
        
        textRect = stepsText.getLocalBounds();
        stepsText.setOrigin(Vector2f(
            textRect.position.x + textRect.size.x / 2.0f,
            textRect.position.y + textRect.size.y / 2.0f
        ));
        stepsText.setPosition(Vector2f(
            window->getSize().x / 2.0f,
            window->getSize().y / 2.0f + 40
        ));
        window->draw(stepsText);
        
        optional<vector<Cell>> pathOpt = findShortestPath();
        if (pathOpt.has_value()) {
            int pathSteps = static_cast<int>(pathOpt.value().size()) - 1;  // Steps = path size - 1
            Text pathText(font, "Shortest Path: " + to_string(pathSteps) + " steps", 20);
            pathText.setFillColor(Color(200, 200, 200));
            
            textRect = pathText.getLocalBounds();
            pathText.setOrigin(Vector2f(
                textRect.position.x + textRect.size.x / 2.0f,
                textRect.position.y + textRect.size.y / 2.0f
            ));
            pathText.setPosition(Vector2f(
                window->getSize().x / 2.0f,
                window->getSize().y / 2.0f + 70
            ));
            window->draw(pathText);
        }
        
        Text exitText(font, "Press ESC to exit", 18);
        exitText.setFillColor(Color(150, 150, 150));
        
        textRect = exitText.getLocalBounds();
        exitText.setOrigin(Vector2f(
            textRect.position.x + textRect.size.x / 2.0f,
            textRect.position.y + textRect.size.y / 2.0f
        ));
        exitText.setPosition(Vector2f(
            window->getSize().x / 2.0f,
            window->getSize().y / 2.0f + 110
        ));
        window->draw(exitText);
        
        // window->display() is called immediately after all win text elements have been drawn
        // All elements drawn: winTitle, winSubtitle, timeText, stepsText, pathText (if exists), exitText
        window->display();
        
        // Window waiting loop - only responds to ESC key, preventing immediate closing
        while (window->isOpen()) {
            optional<Event> eventOpt;
            while ((eventOpt = window->pollEvent())) {
                Event event = eventOpt.value();
                
                if (event.is<Event::Closed>()) {
                    window->close();
                    return;
                }
                
                // Only respond to ESC key - ignore all other input
                if (event.is<Event::KeyPressed>()) {
                    const auto* keyEvent = event.getIf<Event::KeyPressed>();
                    if (keyEvent && keyEvent->code == Keyboard::Key::Escape) {
                        window->close();
                        return;
                    }
                    // All other keys are ignored - loop continues
                }
            }
            
            // Keep the window updated while waiting
            window->clear(backgroundColor);
            window->draw(winTitle);
            window->draw(winSubtitle);
            window->draw(timeText);
            window->draw(stepsText);
            if (pathOpt.has_value()) {
                int pathSteps = static_cast<int>(pathOpt.value().size()) - 1;
                Text pathText(font, "Shortest Path: " + to_string(pathSteps) + " steps", 20);
                pathText.setFillColor(Color(200, 200, 200));
                textRect = pathText.getLocalBounds();
                pathText.setOrigin(Vector2f(
                    textRect.position.x + textRect.size.x / 2.0f,
                    textRect.position.y + textRect.size.y / 2.0f
                ));
                pathText.setPosition(Vector2f(
                    window->getSize().x / 2.0f,
                    window->getSize().y / 2.0f + 70
                ));
                window->draw(pathText);
            }
            window->draw(exitText);
            window->display();
        }
    }
    
    // Main game loop
    void run() {
        // Main game loop condition is strictly tied to the gameWon flag
        // Loop terminates immediately when gameWon becomes true
        while (window->isOpen() && !gameWon) {
            handleInput();
            
            window->clear(backgroundColor);
            drawMaze();
            window->display();
        }
        
        // Immediately after the main while loop terminates (when gameWon is true)
        // Stop the timer and capture the result before calling the win message
        if (gameWon) {
            float finalElapsedTime = gameClock.getElapsedTime().asSeconds();
            std::cout << "Game Won! Displaying message..." << std::endl;
            displayWinMessage(finalElapsedTime);
        }
    }
};

// Main function
int main() {
    // Calculate window size based on largest maze dimensions (Level 3: 15x20)
    int mazeWidth = 20;   // Largest width (Level 3)
    int mazeHeight = 15;  // Largest height (Level 3)
    unsigned int windowWidth = mazeWidth * CELL_SIZE + WINDOW_PADDING * 2;
    unsigned int windowHeight = mazeHeight * CELL_SIZE + WINDOW_PADDING * 2 + 150;  // Extra for text
    
    // Create window (SFML 3.0 uses Vector2u)
    RenderWindow window(VideoMode(Vector2u(windowWidth, windowHeight)), 
                       "AlgoMaze - Graphics Edition");
    window.setFramerateLimit(60);  // 60 FPS
    
    // Create and run the maze game
    AlgoMazeGraphics game(&window);
    game.run();
    
    return 0;
}
