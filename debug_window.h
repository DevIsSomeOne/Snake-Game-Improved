#ifndef DEBUG_WINDOW_H
#define DEBUG_WINDOW_H

#include <raylib.h>
#include <string>

// Structure to hold all stats you want to monitor
struct DebugStats {
    int totalFoodEaten = 0;
    int normalFoodEaten = 0;
    int goldFoodEaten = 0;
    int purpleFoodEaten = 0;
    int cyanFoodEaten = 0;
    int greedFoodEaten = 0;
    int dimensionFoodEaten = 0;
    int bossFoodEaten = 0;
    int rainbowFoodEaten = 0;
    int mintFoodEaten = 0;
    int pinkFoodEaten = 0;
    int orangeFoodEaten = 0;
    
    bool godMode = false;
    float gameSpeedMultiplier = 1.0f;
};

// Global debug state instances
inline DebugStats debugInfo;
inline bool showDebugPage = false;

// Call this inside your main update loop to check for the 'N' key toggle
inline void UpdateDebugInput() {
    if (IsKeyPressed(KEY_N)) {
        showDebugPage = !showDebugPage;
    }
}

// Draw the debug panel on the right side of the game
inline void DrawDebugPage(int panelX, int panelY, int panelWidth, int panelHeight) {
    if (!showDebugPage) return;

    // Semi-transparent background panel for the debug page
    DrawRectangle(panelX + 20, panelY + 20, panelWidth - 40, panelHeight - 40,
                  ColorAlpha(BLACK, 0.85f));
    DrawRectangleLines(panelX + 20, panelY + 20, panelWidth - 40, panelHeight - 40,
                       GREEN);

    // Header
    DrawText("SNAKE DEBUG PAGE", panelX + 40, panelY + 40, 20, GREEN);
    DrawLine(panelX + 20, panelY + 65, panelX + panelWidth - 20, panelY + 65,
             ColorAlpha(GREEN, 0.5f));

    // Performance Tools
    DrawText(TextFormat("FPS: %i", GetFPS()), panelX + 20, panelY + 80, 16, WHITE);
    DrawText(TextFormat("Frame Time: %.2f ms", GetFrameTime() * 1000.0f), panelX + 20, panelY + 105, 16, WHITE);

    // Food Metrics
    DrawText("--- FOOD VARIANTS EATEN ---", panelX + 20, panelY + 140, 14,
             ColorAlpha(WHITE, 0.6f));
    
    DrawText(TextFormat("Total Food: %i", debugInfo.totalFoodEaten), panelX + 20, panelY + 165, 16, GREEN);
    DrawText(TextFormat("Normal (Red): %i", debugInfo.normalFoodEaten), panelX + 20, panelY + 190, 16, LIGHTGRAY);
    DrawText(TextFormat("Gold: %i", debugInfo.goldFoodEaten), panelX + 20, panelY + 215, 16, YELLOW);
    DrawText(TextFormat("Purple: %i", debugInfo.purpleFoodEaten), panelX + 20, panelY + 240, 16, PURPLE);
    DrawText(TextFormat("Cyan: %i", debugInfo.cyanFoodEaten), panelX + 20, panelY + 265, 16, SKYBLUE);
    DrawText(TextFormat("Greed (Emerald): %i", debugInfo.greedFoodEaten), panelX + 20, panelY + 290, 16, LIME);
    DrawText(TextFormat("Dimension (Cosmic): %i", debugInfo.dimensionFoodEaten), panelX + 20, panelY + 315, 16, MAGENTA);
    DrawText(TextFormat("Boss: %i", debugInfo.bossFoodEaten), panelX + 20, panelY + 340, 16, RED);
    DrawText(TextFormat("Rainbow: %i", debugInfo.rainbowFoodEaten), panelX + 20, panelY + 365, 16, ORANGE);
    DrawText(TextFormat("Mint: %i", debugInfo.mintFoodEaten), panelX + 20, panelY + 390, 16, BLUE);
    DrawText(TextFormat("Pink: %i", debugInfo.pinkFoodEaten), panelX + 20, panelY + 415, 16, PINK);
    DrawText(TextFormat("Orange: %i", debugInfo.orangeFoodEaten), panelX + 20, panelY + 440, 16, ORANGE);

    // Debug Controls Indicator
    DrawText("--- DEBUG TOOLS ---", panelX + 20, panelY + 470, 14,
             ColorAlpha(WHITE, 0.6f));
    DrawText(TextFormat("Speed Mult: %.1fx  [UP/DOWN]", debugInfo.gameSpeedMultiplier),
             panelX + 20, panelY + 495, 16, WHITE);
}

#endif // DEBUG_WINDOW_H