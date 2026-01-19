#include "raylib.h"
#include "raymath.h"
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
  ElementID currentElement = SAND;

  Image img = GenImageColor(SIM_W, SIM_H, BLACK);
  Texture2D tex = LoadTextureFromImage(img);
  SetTextureFilter(tex, TEXTURE_FILTER_POINT);

  Shader waterShader = LoadShader(0, "assets/shaders/water.fs");
  int timeLoc = GetShaderLocation(waterShader, "time");
  float runTime = 0.0f;

  int brushSize = 5;
  Vector2 lastMousePos = {-1, -1};
  bool showHeatMap = false;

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
    if (IsKeyPressed(KEY_FIVE))
      currentElement = FIRE;
    if (IsKeyPressed(KEY_SIX))
      currentElement = ICE;
    if (IsKeyPressed(KEY_SEVEN))
      currentElement = STEAM;
    if (IsKeyPressed(KEY_EIGHT))
      currentElement = LAVA;
    if (IsKeyPressed(KEY_NINE))
      currentElement = SNOW;
    if (IsKeyPressed(KEY_W))
      currentElement = WOOD;
    if (IsKeyPressed(KEY_M))
      currentElement = METAL;
    if (IsKeyPressed(KEY_ZERO))
      currentElement = EMPTY;

    // TOGGLE HEATMAP
    if (IsKeyPressed(KEY_H))
      showHeatMap = !showHeatMap;

    // ERASE ALL
    if (IsKeyPressed(KEY_X))
      grid.clear();

    float wheel = GetMouseWheelMove();
    brushSize += (int)wheel;
    if (IsKeyPressed(KEY_RIGHT_BRACKET))
      brushSize++;
    if (IsKeyPressed(KEY_LEFT_BRACKET))
      brushSize--;
    brushSize = std::max(1, std::min(50, brushSize));

    Vector2 m = GetMousePosition();

    // --- Airbending Gust (Middle Click or 'A' key) ---
    if (IsMouseButtonDown(MOUSE_MIDDLE_BUTTON) || IsKeyDown(KEY_A)) {
      static Vector2 lastM = m;
      float forceX = (m.x - lastM.x) * 0.2f;
      float forceY = (m.y - lastM.y) * 0.2f;
      grid.applyAirGust((int)m.x / SCALE, (int)m.y / SCALE, forceX, forceY);
      lastM = m;

      // Visual effect for air
      DrawCircleGradient(m.x, m.y, 40, Fade(LIGHTGRAY, 0.3f),
                         Fade(LIGHTGRAY, 0.0f));
    }

    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) ||
        IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
      ElementID toPaint =
          IsMouseButtonDown(MOUSE_RIGHT_BUTTON) ? EMPTY : currentElement;

      // If we just clicked, start from current position
      if (lastMousePos.x == -1)
        lastMousePos = m;

      // Simple line interpolation for smooth strokes
      float dist = Vector2Distance(lastMousePos, m);
      int steps = std::max(
          1, (int)(dist / (brushSize * SCALE / 2.0f))); // adaptive steps

      for (int i = 0; i <= steps; i++) {
        float t = (steps == 0) ? 1.0f : (float)i / steps;
        Vector2 pos = Vector2Lerp(lastMousePos, m, t);

        int sx = (int)(pos.x / SCALE);
        int sy = (int)(pos.y / SCALE);

        for (int dy = -brushSize; dy <= brushSize; dy++) {
          for (int dx = -brushSize; dx <= brushSize; dx++) {
            if (dx * dx + dy * dy <= brushSize * brushSize) {
              if (toPaint == EMPTY ||
                  grid.getPixel(sx + dx, sy + dy) == EMPTY) {
                grid.setPixel(sx + dx, sy + dy, toPaint);
              }
            }
          }
        }
      }
      lastMousePos = m;
    } else {
      lastMousePos = {-1, -1}; // Reset
    }

    // --- Update ---
    grid.update();
    runTime += GetFrameTime();
    SetShaderValue(waterShader, timeLoc, &runTime, SHADER_UNIFORM_FLOAT);

    // --- Rendering ---
    Color *pixels = (Color *)img.data;
    for (int i = 0; i < SIM_W * SIM_H; i++) {
      const PixelData &p = grid.cells[i];
      Color baseColor = PROPS[p.id].color;

      if (p.id == EMPTY) {
        pixels[i] = baseColor;
        continue;
      }

      if (showHeatMap) {
        float heat = std::clamp(p.temp / 100.0f, -1.0f, 1.0f);
        if (heat > 0)
          pixels[i] = {(unsigned char)(255 * heat), 0, 0, 255};
        else
          pixels[i] = {0, 0, (unsigned char)(255 * std::abs(heat)), 255};
      } else {
        // Calculate Heat Overlay
        float t = p.temp;
        if (t > 0) {
          float factor = std::min(t / 100.0f, 1.0f);
          baseColor.r =
              (unsigned char)(baseColor.r + (255 - baseColor.r) * factor);
          baseColor.g = (unsigned char)(baseColor.g * (1.0f - factor * 0.5f));
          baseColor.b = (unsigned char)(baseColor.b * (1.0f - factor));
        } else if (t < 0) {
          float factor = std::min(std::abs(t) / 50.0f, 1.0f);
          baseColor.r = (unsigned char)(baseColor.r * (1.0f - factor));
          baseColor.g =
              (unsigned char)(baseColor.g + (230 - baseColor.g) * factor);
          baseColor.b =
              (unsigned char)(baseColor.b + (255 - baseColor.b) * factor);
        }
        pixels[i] = baseColor;
      }
    }
    UpdateTexture(tex, img.data);

    BeginDrawing();
    ClearBackground({15, 15, 18, 255}); // Darker background

    BeginShaderMode(waterShader);
    DrawTexturePro(tex, {0, 0, (float)SIM_W, (float)SIM_H},
                   {0, 0, (float)W_WIDTH, (float)W_HEIGHT}, {0, 0}, 0, WHITE);
    EndShaderMode();

    // Visualize Active Chunks (Debugging "Oblivion")
    if (IsKeyDown(KEY_C)) {
      for (int cy = 0; cy < grid.chunkHeight; cy++) {
        for (int cx = 0; cx < grid.chunkWidth; cx++) {
          if (grid.chunks[cy * grid.chunkWidth + cx].active) {
            DrawRectangleLines(cx * Grid::CHUNK_SIZE * SCALE,
                               cy * Grid::CHUNK_SIZE * SCALE,
                               Grid::CHUNK_SIZE * SCALE,
                               Grid::CHUNK_SIZE * SCALE, Fade(GREEN, 0.3f));
          }
        }
      }
    }

    // --- PREMIUM UI ---
    // Main Panel
    DrawRectangleRounded({10, 10, 360, 260}, 0.1f, 10, Fade(BLACK, 0.8f));
    DrawRectangleRoundedLines({10, 10, 360, 260}, 0.1f, 10,
                              Fade(RAYWHITE, 0.1f));

    DrawText("ELEMENT CONTROL", 25, 25, 10, GRAY);
    DrawText(TextFormat("%s", PROPS[currentElement].name.c_str()), 25, 40, 30,
             PROPS[currentElement].color);

    // Brush info
    DrawText("BRUSH RADIUS", 25, 85, 10, GRAY);
    DrawRectangle(25, 100, 310, 4, Fade(RAYWHITE, 0.1f));
    DrawRectangle(25, 100, (int)(310 * (brushSize / 50.0f)), 4,
                  PROPS[currentElement].color);
    DrawText(TextFormat("%d px", brushSize), 25, 110, 15, RAYWHITE);

    // Shortcuts
    int yOff = 145;
    DrawText("1-4: Rock, Sand, Water, Mud", 25, yOff, 13, GRAY);
    DrawText("5-8: Fire, Ice, Steam, Lava", 25, yOff + 18, 13, GRAY);
    DrawText("9, W, M: Snow, Wood, Metal", 25, yOff + 36, 13, GRAY);
    DrawText("0: Eraser  |  X: ERASE ALL", 25, yOff + 54, 13,
             {230, 80, 80, 255});
    DrawText("A / Mid-Click: Air Gust", 25, yOff + 72, 12, GRAY);
    DrawText("[ ]: Brush Size  |  C: Debug  |  H: Heat", 25, yOff + 90, 12,
             DARKGRAY);

    // Performance
    DrawRectangleRounded({(float)W_WIDTH - 120, 10, 110, 40}, 0.2f, 10,
                         Fade(BLACK, 0.8f));
    DrawText(TextFormat("%d FPS", GetFPS()), W_WIDTH - 110, 20, 20,
             (GetFPS() > 60 ? GREEN : MAROON));

    // Brush cursor
    DrawCircleLines(m.x, m.y, brushSize * SCALE,
                    Fade(PROPS[currentElement].color, 0.6f));
    DrawCircle(m.x, m.y, 2, WHITE);

    EndDrawing();
  }

  UnloadTexture(tex);
  UnloadImage(img);
  CloseWindow();
  return 0;
}
