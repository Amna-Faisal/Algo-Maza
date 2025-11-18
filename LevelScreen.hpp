/*
 * LevelScreen.hpp - Level Selection Screen
 */

#ifndef LEVELSCREEN_HPP
#define LEVELSCREEN_HPP

#include "ScreenBase.hpp"
#include "GameState.hpp"
#include <SFML/Graphics.hpp>
#include <string>
#include <optional>

using namespace std;
using namespace sf;

class LevelScreen : public ScreenBase {
private:
    const string& playerName;  // Reference to player name
    int selectedLevel;         // Selected level (1-3)
    
public:
    LevelScreen(RenderWindow* win, Font* f, const string& name);
    void draw() override;
    optional<GameState> handleInput(const Event& event) override;
    int getSelectedLevel() const { return selectedLevel; }
};

#endif // LEVELSCREEN_HPP

