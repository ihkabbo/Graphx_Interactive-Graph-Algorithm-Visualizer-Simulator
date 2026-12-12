#include "raylib.h"

int main(void)
{
    InitWindow(800, 450, "GraphX - Raylib Test");

    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        DrawText("GraphX", 350, 170, 40, DARKBLUE);
        DrawText("Raylib is working!", 300, 230, 25, DARKGRAY);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}