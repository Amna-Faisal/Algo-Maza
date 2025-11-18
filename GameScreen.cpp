/*
 * GameScreen.cpp - Gameplay Screen Implementation
 */

#include "GameScreen.hpp"
#include "Common.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <optional>

using namespace std;
using namespace sf;

GameScreen::GameScreen(RenderWindow* win, Font* f, Maze& m, const string& name)
    : ScreenBase(win, f), maze(m), playerName(name) {
}

void GameScreen::draw() {
    // Draw background
    RectangleShape background(Vector2f(
        maze.getCols() * CELL_SIZE + WINDOW_PADDING * 2,
        maze.getRows() * CELL_SIZE + WINDOW_PADDING * 2 + 100
    ));
    background.setFillColor(GameColors::BackgroundColor);
    background.setPosition(Vector2f(0, 0));
    window->draw(background);
    
    // Draw each cell
    const auto& mazeData = maze.getMazeData();
    for (int i = 0; i < maze.getRows(); i++) {
        for (int j = 0; j < maze.getCols(); j++) {
            RectangleShape cell(Vector2f(CELL_SIZE - 2, CELL_SIZE - 2));
            cell.setPosition(Vector2f(
                WINDOW_PADDING + j * CELL_SIZE + 1,
                WINDOW_PADDING + i * CELL_SIZE + 1
            ));
            
            if (mazeData[i][j] == '#') {
                // Wall
                cell.setFillColor(GameColors::WallColor);
            } else if (mazeData[i][j] == 'P') {
                // Player - draw as circle for better visibility
                CircleShape playerCircle(CELL_SIZE / 2 - 2);
                playerCircle.setFillColor(GameColors::PlayerColor);
                playerCircle.setPosition(Vector2f(
                    WINDOW_PADDING + j * CELL_SIZE + 1,
                    WINDOW_PADDING + i * CELL_SIZE + 1
                ));
                window->draw(cell);  // Background
                window->draw(playerCircle);
                continue;
            } else if (mazeData[i][j] == 'G') {
                // Goal - draw with glow effect (blocked if no key)
                bool hasKey = maze.getHasKey();
                if (!hasKey) {
                    cell.setFillColor(Color(
                        GameColors::GoalColor.r / 2,
                        GameColors::GoalColor.g / 2,
                        GameColors::GoalColor.b / 2
                    ));  // Darker when blocked
                } else {
                    cell.setFillColor(GameColors::GoalColor);
                }
                CircleShape glow(CELL_SIZE / 1.5f);
                glow.setFillColor(Color(
                    GameColors::GoalColor.r,
                    GameColors::GoalColor.g,
                    GameColors::GoalColor.b,
                    hasKey ? 100 : 50
                ));
                glow.setPosition(Vector2f(
                    WINDOW_PADDING + j * CELL_SIZE + CELL_SIZE / 6,
                    WINDOW_PADDING + i * CELL_SIZE + CELL_SIZE / 6
                ));
                window->draw(cell);  // Background
                window->draw(glow);
            } else if (mazeData[i][j] == 'M') {
                // Mud - brown color
                cell.setFillColor(GameColors::MudColor);
            } else if (mazeData[i][j] == 'K') {
                // Key - gold color
                Color keyColor(255, 215, 0);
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
                cell.setFillColor(GameColors::PathColor);
            }
            
            window->draw(cell);
        }
    }
    
    // Draw UI text
    int windowWidth = maze.getCols() * CELL_SIZE + WINDOW_PADDING * 2;
    int textY = maze.getRows() * CELL_SIZE + WINDOW_PADDING + 20;
    
    Text titleText(*font, "=== ALGOMAZE - Navigate to the Goal! ===", 20);
    titleText.setFillColor(Color::White);
    titleText.setPosition(Vector2f(20, textY));
    window->draw(titleText);
    
    // Display player name
    Text playerNameText(*font, "Player: " + playerName, 16);
    playerNameText.setFillColor(Color(200, 255, 200));
    playerNameText.setPosition(Vector2f(20, textY + 20));
    window->draw(playerNameText);
    
    Text controlsText(*font, "Controls: Arrow Keys or WASD to move | ESC to quit", 16);
    controlsText.setFillColor(Color(200, 200, 200));
    controlsText.setPosition(Vector2f(20, textY + 40));
    window->draw(controlsText);
    
    // Get shortest path
    optional<vector<Cell>> pathOpt = maze.findShortestPath();
    
    // UI elements below maze with fixed 20-pixel separation
    Text levelText(*font, "Level " + to_string(maze.getCurrentLevel()) + " of 3", 16);
    levelText.setFillColor(Color(180, 200, 255));
    levelText.setPosition(Vector2f(20, textY + 60));
    window->draw(levelText);
    
    // Shortest Path at textY + 80
    if (pathOpt.has_value()) {
        int pathSteps = static_cast<int>(pathOpt.value().size()) - 1;
        Text pathText(*font, "Shortest Path: " + to_string(pathSteps) + " steps", 16);
        pathText.setFillColor(Color(150, 255, 150));
        pathText.setPosition(Vector2f(20, textY + 80));
        window->draw(pathText);
    } else {
        Text pathText(*font, "Goal is unreachable!", 16);
        pathText.setFillColor(Color(255, 150, 150));
        pathText.setPosition(Vector2f(20, textY + 80));
        window->draw(pathText);
    }
    
    // Display key status
    bool hasKey = maze.getHasKey();
    if (hasKey) {
        Text keyStatusText(*font, "Key: Found!", 16);
        keyStatusText.setFillColor(Color(255, 215, 0));
        keyStatusText.setPosition(Vector2f(20, textY + 100));
        window->draw(keyStatusText);
    }
    
    // Display elapsed time
    float elapsedSeconds = maze.getElapsedTime();
    int seconds = static_cast<int>(elapsedSeconds);
    int minutes = seconds / 60;
    seconds = seconds % 60;
    
    string elapsedTimeStr = "Elapsed: ";
    if (minutes > 0) {
        elapsedTimeStr += to_string(minutes) + "m ";
    }
    elapsedTimeStr += to_string(seconds) + "s";
    
    Text timeText(*font, elapsedTimeStr, 16);
    timeText.setFillColor(Color(255, 200, 100));
    int elapsedTimeY = hasKey ? textY + 120 : textY + 100;
    timeText.setPosition(Vector2f(20, elapsedTimeY));
    window->draw(timeText);
    
    // Steps Taken
    Text stepsText(*font, "Steps Taken: " + to_string(maze.getStepsTaken()), 16);
    stepsText.setFillColor(Color(200, 200, 255));
    int stepsY = hasKey ? textY + 140 : textY + 120;
    stepsText.setPosition(Vector2f(20, stepsY));
    window->draw(stepsText);
    
    // Legend
    int legendX = windowWidth - 200;
    int legendY = 20;
    drawLegend(legendX, legendY);
}

void GameScreen::drawLegend(int x, int y) {
    Text legendTitle(*font, "Legend:", 16);
    legendTitle.setFillColor(Color::White);
    legendTitle.setPosition(Vector2f(x, y));
    window->draw(legendTitle);
    
    // Player
    CircleShape playerIcon(8);
    playerIcon.setFillColor(GameColors::PlayerColor);
    playerIcon.setPosition(Vector2f(x, y + 25));
    window->draw(playerIcon);
    
    Text playerText(*font, " = Player", 14);
    playerText.setFillColor(Color::White);
    playerText.setPosition(Vector2f(x + 20, y + 20));
    window->draw(playerText);
    
    // Goal
    RectangleShape goalIcon(Vector2f(16, 16));
    goalIcon.setFillColor(GameColors::GoalColor);
    goalIcon.setPosition(Vector2f(x, y + 50));
    window->draw(goalIcon);
    
    Text goalText(*font, " = Goal", 14);
    goalText.setFillColor(Color::White);
    goalText.setPosition(Vector2f(x + 20, y + 47));
    window->draw(goalText);
    
    // Wall
    RectangleShape wallIcon(Vector2f(16, 16));
    wallIcon.setFillColor(GameColors::WallColor);
    wallIcon.setPosition(Vector2f(x, y + 75));
    window->draw(wallIcon);
    
    Text wallText(*font, " = Wall", 14);
    wallText.setFillColor(Color::White);
    wallText.setPosition(Vector2f(x + 20, y + 72));
    window->draw(wallText);
    
    // Path
    RectangleShape pathIcon(Vector2f(16, 16));
    pathIcon.setFillColor(GameColors::PathColor);
    pathIcon.setPosition(Vector2f(x, y + 100));
    window->draw(pathIcon);
    
    Text pathText(*font, " = Path", 14);
    pathText.setFillColor(Color::White);
    pathText.setPosition(Vector2f(x + 20, y + 97));
    window->draw(pathText);
}

void GameScreen::drawWinMessage(float finalElapsedTime) {
    window->clear(GameColors::BackgroundColor);
    
    // Format time
    int finalSeconds = static_cast<int>(finalElapsedTime);
    int finalMinutes = finalSeconds / 60;
    finalSeconds = finalSeconds % 60;
    
    string finalTimeStr = "";
    if (finalMinutes > 0) {
        finalTimeStr += to_string(finalMinutes) + "m ";
    }
    finalTimeStr += to_string(finalSeconds) + "s";
    
    // Draw win message
    Text winTitle(*font, "CONGRATULATIONS!", 48);
    winTitle.setFillColor(Color(50, 200, 50));
    winTitle.setStyle(Text::Style::Bold);
    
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
    
    Text winSubtitle(*font, "You successfully reached the goal!", 24);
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
    Text timeText(*font, "Time: " + finalTimeStr, 20);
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
    Text stepsText(*font, "Steps Taken: " + to_string(maze.getStepsTaken()), 20);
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
    
    optional<vector<Cell>> pathOpt = maze.findShortestPath();
    if (pathOpt.has_value()) {
        int pathSteps = static_cast<int>(pathOpt.value().size()) - 1;
        Text pathText(*font, "Shortest Path: " + to_string(pathSteps) + " steps", 20);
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
    
    Text exitText(*font, "Press ESC to exit", 18);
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
    
    window->display();
    
    // Window waiting loop - only responds to ESC key
    while (window->isOpen()) {
        optional<Event> eventOpt;
        while ((eventOpt = window->pollEvent())) {
            Event event = eventOpt.value();
            
            if (event.is<Event::Closed>()) {
                window->close();
                return;
            }
            
            // Only respond to ESC key
            if (event.is<Event::KeyPressed>()) {
                const auto* keyEvent = event.getIf<Event::KeyPressed>();
                if (keyEvent && keyEvent->code == Keyboard::Key::Escape) {
                    window->close();
                    return;
                }
            }
        }
        
        // Keep the window updated while waiting
        window->clear(GameColors::BackgroundColor);
        window->draw(winTitle);
        window->draw(winSubtitle);
        window->draw(timeText);
        window->draw(stepsText);
        if (pathOpt.has_value()) {
            int pathSteps = static_cast<int>(pathOpt.value().size()) - 1;
            Text pathText(*font, "Shortest Path: " + to_string(pathSteps) + " steps", 20);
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

