#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <iostream>
#include <raylib.h>
#include <raymath.h>
#include <string>
#include <vector>
#include "debug_window.h"

int cellSize = 30;
int cellCount =20;
int offset = 50;

Color DARKGREY = {255, 38, 100, 255};

std::deque<Vector2> snake =
    {
        {6,9},
        {5,9},
        {4,9}
    };

    Vector2 direction = {1,0};

int main() {
    double lastMove = 0;
    double moveDelay = 0.24;
    int windowDimension = 2 * offset + cellCount * cellSize;
    InitWindow(windowDimension, windowDimension, "Snake");
    SetTargetFPS(60);

    while(!WindowShouldClose()) 
    {
        BeginDrawing();
        ClearBackground(BLACK);

        if(IsKeyPressed(KEY_RIGHT)) 
        {
            direction = {1,0};
        }
        if(IsKeyPressed(KEY_LEFT)) 
        {
            direction = {-1,0};
        }
        if(IsKeyPressed(KEY_UP)) 
        {
            direction = {0,-1};
        }
        if(IsKeyPressed(KEY_DOWN)) 
        {
            direction = {0,1};
        }

        if(IsKeyPressed(KEY_RIGHT) || direction.x != -1) 
        {
            direction = {1,0};
        }
        if(IsKeyPressed(KEY_LEFT) || direction.x != 1) 
        {
            direction = {-1,0};
        }
        if(IsKeyPressed(KEY_UP) || direction.y != 1) 
        {
            direction = {0,-1};
        }
        if(IsKeyPressed(KEY_UP) || direction.y != -1)
        {
            direction = {0,1};
        }

        DrawCircle(
            offset + food.x * cellSize + cellSize/2,
            offset + food.y * cellSize + cellSize/2,
            cellSize/3,
            RED
        );

        for(auto segment : snake)
        {
            DrawRectangle(
                offset + segment.x * cellSize,
                offset + segment.y * cellSize,
                cellSize,
                cellSize,
                GREEN
            );
        }

         Vector2 food =
    {   
        GetRandomValue(0,19),
        GetRandomValue(0,19)
    };

        if(GetTime() - lastMove >= moveDelay)
        {
            lastMove = GetTime();

                {
                    snake.front().x + direction.x,
                    snake.front().y + direction.y
                };
            snake.push_front(newHead);
            snake.pop_back();
        }

    for(int x = 0; x < cellCount; x++)
    {
        for(int y = 0; y < cellCount; y++)
        {
            DrawRectangleLines(
                offset + x * cellSize,
                offset + y * cellSize,
                cellSize,
                cellSize,
                DARKGREY
            );
        }
    }
    EndDrawing();
}

    CloseWindow();

}