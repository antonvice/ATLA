#include "raylib.h"
#include "simulation/Elements.h"
#include "simulation/Grid.h"
#include <iostream>

int main() {
  // INCREASE RESOLUTION: Now 2x higher than before, and still smooth!
  const int W_WIDTH = 1280;
  const int W_HEIGHT = 720;
  const int SIM_W = 640; // High res sim
  const int SIM_H = 360;
  const int SCALE = W_WIDTH / SIM_W;

  InitWindow(W_WIDTH, W_HEIGHT, "ATLA Physics - Optimized to Oblivion");
  SetTargetFPS(144); // Unlock FPS to see the speed

  Grid grid(SIM_W, SIM_H);

  Image img = GenImageColor(SIM_W, SIM_H, BLACK);
  Texture2D tex = LoadTextureFromImage(img);
  SetTextureFilter(tex, TEXTURE_FILTER_POINT);

  ElementID currentElement = SAND;
  int brushSize = 5;

  while (!WindowShouldClose()) {
    // --- Input ---
    if (IsKeyPressed(KEY_ONE))
      currentElement = ROCK;
    if (IsKeyPressed(KEY_TWO))
      currentElement = SAND;
    if (IsKeyPressed(KEY_THREE))
      currentElement = WATER;
    if (IsKeyPressed(KEY_FOUR))
      currentElement = MUD;
    if (IsKeyPressed(KEY_ZERO))
      currentElement = EMPTY;

    float wheel = GetMouseWheelMove();
    brushSize += (int)wheel;
    if (IsKeyPressed(KEY_RIGHT_BRACKET))
      brushSize++;
    if (IsKeyPressed(KEY_LEFT_BRACKET))
      brushSize--;
    brushSize = std::max(1, std::min(50, brushSize));

    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) ||
        IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
      Vector2 m = GetMousePosition();
      int sx = (int)(m.x / SCALE);
      int sy = (int)(m.y / SCALE);
      ElementID toPaint =
          IsMouseButtonDown(MOUSE_RIGHT_BUTTON) ? EMPTY : currentElement;

      for (int dy = -brushSize; dy <= brushSize; dy++) {
        for (int dx = -brushSize; dx <= brushSize; dx++) {
          if (dx * dx + dy * dy <= brushSize * brushSize) {
            grid.setPixel(sx + dx, sy + dy, toPaint);
          }
        }
      }
    }

    // --- Update ---
    grid.update();

    // --- Rendering ---
    Color *pixels = (Color *)img.data;
    for (int i = 0; i < SIM_W * SIM_H; i++) {
      pixels[i] = PROPS[grid.cells[i]].color;
    }
    UpdateTexture(tex, img.data);

    BeginDrawing();
    ClearBackground(BLACK);

    DrawTexturePro(tex, {0, 0, (float)SIM_W, (float)SIM_H},
                   {0, 0, (float)W_WIDTH, (float)W_HEIGHT}, {0, 0}, 0, WHITE);

    // Visualize Active Chunks (Debugging "Oblivion")
    if (IsKeyDown(KEY_C)) {
      for (int cy = 0; cy < grid.chunkHeight; cy++) {
        for (int cx = 0; cx < grid.chunkWidth; cx++) {
          if (grid.chunks[cy * grid.chunkWidth + cx].active) {
            DrawRectangleLines(cx * CHUNK_SIZE * SCALE, cy * CHUNK_SIZE * SCALE,
                               CHUNK_SIZE * SCALE, CHUNK_SIZE * SCALE,
                               Fade(GREEN, 0.3f));
          }
        }
      }
    }

    // UI
    DrawRectangle(10, 10, 320, 160, Fade(BLACK, 0.6f));
    DrawText(TextFormat("FPS: %d", GetFPS()), 20, 20, 20, GREEN);
    DrawText(TextFormat("Element: %s", PROPS[currentElement].name.c_str()), 20,
             45, 20, RAYWHITE);
    DrawText(TextFormat("Brush Size: %d", brushSize), 20, 70, 20, RAYWHITE);
    DrawText("Hold 'C' to see Active Chunks", 20, 100, 15, GRAY);
    DrawText("1: Rock, 2: Sand, 3: Water, 4: Mud", 20, 120, 15, GRAY);
    DrawText("0 / Right Click: Eraser", 20, 140, 15, GRAY);

    // Brush cursor
    Vector2 m = GetMousePosition();
    DrawCircleLines(m.x, m.y, brushSize * SCALE, Fade(WHITE, 0.5f));

    EndDrawing();
  }

  UnloadTexture(tex);
  UnloadImage(img);
  CloseWindow();
  return 0;
}
