#include "entities/Player.h"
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

  BendingManager bm;
  Character player({(float)SIM_W / 2, (float)SIM_H / 2}, BenderClass::FIRE);
  bool playerMode = false;

  Shader waterShader = LoadShader(0, "assets/shaders/water.fs");
  int timeLoc = GetShaderLocation(waterShader, "time");
  int dataTexLoc = GetShaderLocation(waterShader, "dataTex");
  float runTime = 0.0f;

  Image dataImg = GenImageColor(SIM_W, SIM_H, BLACK);
  Texture2D dataTex = LoadTextureFromImage(dataImg);
  SetTextureFilter(dataTex, TEXTURE_FILTER_POINT);

  int brushSize = 5;
  Vector2 lastMousePos = {-1, -1};
  bool showHeatMap = false;
  bool showAirVectors = false;

  const int PALETTE_HEIGHT = 60;
  const int SLOT_SIZE = 45;
  const int SLOT_PADDING = 10;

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

    // TOGGLE PLAYER MODE
    if (IsKeyPressed(KEY_SPACE)) {
      playerMode = !playerMode;
    }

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
    bool isOverPalette = m.y < PALETTE_HEIGHT;

    // --- Airbending Gust (Middle Click or 'A' key) ---
    if (!isOverPalette &&
        (IsMouseButtonDown(MOUSE_MIDDLE_BUTTON) || IsKeyDown(KEY_A))) {
      static Vector2 lastM = m;
      float forceX = (m.x - lastM.x) * 0.2f;
      float forceY = (m.y - lastM.y) * 0.2f;
      grid.applyAirGust((int)m.x / SCALE, (int)m.y / SCALE, forceX, forceY);
      lastM = m;

      // Visual effect for air
      DrawCircleGradient(m.x, m.y, 40, Fade(LIGHTGRAY, 0.3f),
                         Fade(LIGHTGRAY, 0.0f));
    }

    if (!isOverPalette && !playerMode &&
        (IsMouseButtonDown(MOUSE_LEFT_BUTTON) ||
         IsMouseButtonDown(MOUSE_RIGHT_BUTTON))) {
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
    } else if (playerMode) {
      // Player Input
      bool moveLeft = IsKeyDown(KEY_A);
      bool moveRight = IsKeyDown(KEY_D);
      bool jump = IsKeyPressed(KEY_W);

      // Keep player inside simulation bounds
      player.pos.x = std::clamp(player.pos.x, 0.0f, (float)SIM_W - 1);
      player.pos.y = std::clamp(player.pos.y, 0.0f, (float)SIM_H - 1);

      // Class Selection (Override 1-4 in Player Mode)
      if (IsKeyPressed(KEY_ONE))
        player.setAffinity(BenderClass::EARTH);
      if (IsKeyPressed(KEY_TWO))
        player.setAffinity(BenderClass::FIRE);
      if (IsKeyPressed(KEY_THREE))
        player.setAffinity(BenderClass::WATER);
      if (IsKeyPressed(KEY_FOUR))
        player.setAffinity(BenderClass::AIR);

      Vector2 simMouse = {m.x / SCALE, m.y / SCALE};
      player.update(simMouse, IsMouseButtonDown(MOUSE_LEFT_BUTTON), moveLeft,
                    moveRight, jump, grid, bm);
    } else {
      lastMousePos = {-1, -1}; // Reset
    }

    // --- Update ---
    grid.update();
    runTime += GetFrameTime();
    SetShaderValue(waterShader, timeLoc, &runTime, SHADER_UNIFORM_FLOAT);

    // --- Rendering ---
    Color *pixels = (Color *)img.data;
    Color *dataPixels = (Color *)dataImg.data;
    for (int i = 0; i < SIM_W * SIM_H; i++) {
      PixelData &p = grid.cells[i];
      Color baseColor =
          p.id == EMPTY ? (Color){15, 15, 18, 255} : PROPS[p.id].color;

      // FILL DATA TEXTURE: R=ID, G=Temp(Normalized), B=Pressure
      int ax = (i % SIM_W) / Grid::AIR_SCALE;
      int ay = (i / SIM_W) / Grid::AIR_SCALE;
      float pressure = grid.airGrid[std::clamp(ay * grid.airW + ax, 0,
                                               (int)grid.airGrid.size() - 1)]
                           .pressure;

      dataPixels[i].r = (unsigned char)p.id;
      dataPixels[i].g = (unsigned char)std::clamp((p.temp + 40.0f), 0.0f,
                                                  255.0f); // -40..215 range
      dataPixels[i].b =
          (unsigned char)std::clamp(pressure * 20.0f, 0.0f, 255.0f);
      dataPixels[i].a = 255;

      if (showHeatMap) {
        float heat = std::clamp(p.temp / 100.0f, -1.0f, 1.0f);
        if (heat > 0)
          pixels[i] = {(unsigned char)(255 * heat), 0, 0, 255};
        else
          pixels[i] = {0, 0, (unsigned char)(255 * std::abs(heat)), 255};
      } else {
        // Calculate Heat Overlay (with fade-out threshold)
        float t = p.temp;
        if (t > 25.0f) { // Only glow if above "room temp"
          float factor = std::min((t - 25.0f) / 100.0f, 1.0f);
          factor *= factor; // Quadratic falloff for natural cooling look
          baseColor.r =
              (unsigned char)(baseColor.r + (255 - baseColor.r) * factor);
          baseColor.g = (unsigned char)(baseColor.g * (1.0f - factor * 0.5f));
          baseColor.b = (unsigned char)(baseColor.b * (1.0f - factor));
        } else if (t < -5.0f) {
          float factor = std::min(std::abs(t + 5.0f) / 40.0f, 1.0f);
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
    UpdateTexture(dataTex, dataImg.data);
    SetShaderValueTexture(waterShader, dataTexLoc, dataTex);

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

    // Visualize Air Pressure (Heat/Gas Debugging)
    if (IsKeyDown(KEY_P)) {
      for (int ay = 0; ay < grid.airH; ay++) {
        for (int ax = 0; ax < grid.airW; ax++) {
          float p = grid.airGrid[ay * grid.airW + ax].pressure;
          if (p > 0.5f) {
            DrawRectangle(ax * Grid::AIR_SCALE * SCALE,
                          ay * Grid::AIR_SCALE * SCALE, Grid::AIR_SCALE * SCALE,
                          Grid::AIR_SCALE * SCALE,
                          Fade(BLUE, std::min(p / 20.0f, 0.8f)));
          }
        }
      }
    }

    // TOGGLE AIR VECTORS
    if (IsKeyPressed(KEY_V))
      showAirVectors = !showAirVectors;

    // Visualize Air Vectors (Press 'V')
    if (showAirVectors) {
      for (int ay = 0; ay < grid.airH; ay++) {
        for (int ax = 0; ax < grid.airW; ax++) {
          auto &c = grid.airGrid[ay * grid.airW + ax];

          // Only draw if there's significant movement
          if (std::abs(c.vx) > 0.1f || std::abs(c.vy) > 0.1f) {
            Vector2 startPos = {(float)ax * Grid::AIR_SCALE * SCALE +
                                    (Grid::AIR_SCALE * SCALE / 2),
                                (float)ay * Grid::AIR_SCALE * SCALE +
                                    (Grid::AIR_SCALE * SCALE / 2)};

            // Scale line length by velocity magnitude
            Vector2 endPos = {startPos.x + c.vx * 2.0f,
                              startPos.y + c.vy * 2.0f};

            // Color based on pressure (Blue = Low, Red = High)
            Color flowCol = ColorFromHSV(
                std::clamp(240.0f - c.pressure * 10.0f, 0.0f, 240.0f), 0.8f,
                0.9f);

            DrawLineV(startPos, endPos, Fade(flowCol, 0.6f));
            DrawCircleV(endPos, 1, Fade(flowCol, 0.8f)); // Head of the vector
          }
        }
      }
    }

    // 1. Top Palette
    int hoveredElement = -1;
    DrawRectangle(0, 0, W_WIDTH, PALETTE_HEIGHT, Fade(BLACK, 0.8f));
    for (int i = 0; i < (int)COUNT; i++) {
      int xPos = SLOT_PADDING + i * (SLOT_SIZE + SLOT_PADDING);
      Rectangle slotRect = {(float)xPos, (float)SLOT_PADDING, (float)SLOT_SIZE,
                            (float)SLOT_SIZE};

      bool isHovering = CheckCollisionPointRec(m, slotRect);
      if (isHovering)
        hoveredElement = i;

      // Draw Slot Background
      Color slotColor = Fade(GRAY, 0.3f);
      if (currentElement == i)
        slotColor = RAYWHITE;
      else if (isHovering)
        slotColor = Fade(GRAY, 0.6f);

      DrawRectangleRounded(slotRect, 0.2f, 5, slotColor);

      // Draw Element Preview
      Rectangle innerRect = {slotRect.x + 4, slotRect.y + 4, SLOT_SIZE - 8,
                             SLOT_SIZE - 8};
      DrawRectangleRounded(innerRect, 0.2f, 5, PROPS[i].color);

      // Handle Click
      if (isHovering && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        currentElement = (ElementID)i;
      }
    }

    // Draw Tooltip
    if (hoveredElement != -1) {
      const char *name = PROPS[hoveredElement].name.c_str();
      int textW = MeasureText(name, 15);
      Vector2 tooltipPos = {m.x + 15, m.y + 15};

      // Keep tooltip on screen
      if (tooltipPos.x + textW + 20 > W_WIDTH)
        tooltipPos.x = m.x - textW - 25;
      if (tooltipPos.y + 35 > W_HEIGHT)
        tooltipPos.y = m.y - 35;

      DrawRectangleRounded({tooltipPos.x, tooltipPos.y, (float)textW + 20, 26},
                           0.3f, 5, Fade(BLACK, 0.9f));
      DrawRectangleRoundedLines(
          {tooltipPos.x, tooltipPos.y, (float)textW + 20, 26}, 0.3f, 5,
          Fade(RAYWHITE, 0.3f));
      DrawText(name, tooltipPos.x + 10, tooltipPos.y + 6, 15, RAYWHITE);
    }

    // 2. Slim Side Panel (Quick Reference)
    float panelY = PALETTE_HEIGHT + 20;
    DrawRectangleRounded({10, panelY, 280, 220}, 0.1f, 10, Fade(BLACK, 0.8f));
    DrawRectangleRoundedLines({10, panelY, 280, 220}, 0.1f, 10,
                              Fade(RAYWHITE, 0.1f));

    // Stats
    DrawText(TextFormat("%d FPS", GetFPS()), 25, panelY + 15, 20,
             (GetFPS() > 60 ? GREEN : MAROON));
    DrawText(TextFormat("Brush: %d px", brushSize), 25, panelY + 40, 15,
             RAYWHITE);

    // Cleaner Shortcut Legend
    int textY = panelY + 75;
    const char *shortcuts[] = {"[A / Mid-Click] Air Gust", "[H] Toggle Heatmap",
                               "[C] Toggle Chunks", "[X] Clear Screen",
                               "[Scroll] Brush Size"};

    for (int i = 0; i < 5; i++) {
      DrawText(shortcuts[i], 25, textY + (i * 20), 13, GRAY);
    }

    // 3. Brush cursor (only if not over palette)
    if (!isOverPalette) {
      DrawCircleLines(m.x, m.y, brushSize * SCALE,
                      Fade(PROPS[currentElement].color, 0.6f));
      DrawCircle(m.x, m.y, 2, RAYWHITE);
    }

    if (playerMode) {
      player.draw();

      // Legend Overlay
      int ly = PALETTE_HEIGHT + 20;
      DrawRectangle(10, ly, 230, 145, Fade(BLACK, 0.8f));
      DrawRectangleLines(10, ly, 230, 145, Fade(RAYWHITE, 0.2f));

      DrawText("PLAYER MODE", 25, ly + 10, 20, YELLOW);
      DrawText("WASD: Movement", 25, ly + 40, 16, RAYWHITE);
      DrawText("1-4: Class Swapping", 25, ly + 60, 16, RAYWHITE);
      DrawText("L-Click: Bending", 25, ly + 80, 16, RAYWHITE);
      DrawText("SPACE: Exit Mode", 25, ly + 115, 16, GOLD);

      const char *clsStr = "Current: FIRE";
      Color clsCol = RED;
      if (player.affinity == BenderClass::EARTH) {
        clsStr = "Current: EARTH";
        clsCol = BROWN;
      } else if (player.affinity == BenderClass::WATER) {
        clsStr = "Current: WATER";
        clsCol = BLUE;
      } else if (player.affinity == BenderClass::AIR) {
        clsStr = "Current: AIR";
        clsCol = LIGHTGRAY;
      }
      DrawText(clsStr, 25, ly + 145, 14, clsCol);
    }

    EndDrawing();
  }

  UnloadTexture(tex);
  UnloadImage(img);
  CloseWindow();
  return 0;
}
