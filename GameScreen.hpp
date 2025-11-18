/*
 * GameScreen.hpp - Gameplay Screen
 */

#ifndef GAMESCREEN_HPP
#define GAMESCREEN_HPP

#include "ScreenBase.hpp"
#include "Maze.hpp"
#include "Common.hpp"
#include <SFML/Graphics.hpp>
#include <string>

using namespace std;
using namespace sf;

class GameScreen : public ScreenBase {
private:
    Maze& maze;                    // Reference to maze game model
    const string& playerName;      // Reference to player name
    
    // Helper methods
    void drawLegend(int x, int y);
    
public:
    GameScreen(RenderWindow* win, Font* f, Maze& m, const string& name);
    void draw() override;
    void drawWinMessage(float finalElapsedTime);
};

#endif // GAMESCREEN_HPP

