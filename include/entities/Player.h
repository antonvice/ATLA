#ifndef PLAYER_H
#define PLAYER_H

#include "entities/Projectile.h"
#include "raylib.h"
#include "raymath.h"
#include "simulation/Grid.h"

enum class BenderClass { EARTH, FIRE, WATER, AIR };

class Character {
public:
  Vector2 pos;
  Vector2 vel = {0, 0};
  Vector2 size = {6.0f, 12.0f}; // Sim pixels
  BenderClass affinity;
  float range = 150.0f;
  float health = 100.0f;
  bool isGrounded = false;

  Character(Vector2 startPos, BenderClass el) : pos(startPos), affinity(el) {}

  void update(Vector2 mousePos, bool actionPressed, bool moveLeft,
              bool moveRight, bool jump, Grid &grid, BendingManager &bm) {
    // 1. Horizontal Movement (Sim pixel units)
    float accel = isGrounded ? 0.6f : 0.3f;
    if (moveLeft)
      vel.x -= accel;
    if (moveRight)
      vel.x += accel;

    // 2. Jumping
    if (jump && isGrounded) {
      vel.y = -4.5f;
    }

    if (actionPressed) {
      float dist = Vector2Distance(pos, mousePos);
      if (dist < range) {
        performBending(mousePos, grid, bm);
      }
    }

    updatePhysics(grid);
  }

  void updatePhysics(Grid &grid) {
    // 1. Air Gust Inheritance
    int ax = (int)(pos.x + size.x / 2) / Grid::AIR_SCALE;
    int ay = (int)(pos.y + size.y / 2) / Grid::AIR_SCALE;
    if (ax >= 0 && ax < grid.airW && ay >= 0 && ay < grid.airH) {
      auto &air = grid.airGrid[ay * grid.airW + ax];
      vel.x += air.vx * 0.05f;
      vel.y += air.vy * 0.05f;
    }

    // 2. Gravity
    vel.y += 0.25f;

    // 3. Friction / Drag (Squishy Collisions)
    ElementID centerID =
        grid.getPixel((int)(pos.x + size.x / 2), (int)(pos.y + size.y / 2));
    if (centerID == WATER || centerID == MUD) {
      vel.x *= 0.85f;
      vel.y *= 0.85f;
      vel.y -= 0.15f; // Slight buoyancy
    } else if (centerID == SAND || centerID == ASH) {
      vel.x *= 0.7f;
      vel.y *= 0.7f;
    }

    // 4. Displacement Effect (Wading through loose elements)
    if (centerID != EMPTY &&
        !grid.isSolid((int)(pos.x + size.x / 2), (int)(pos.y + size.y / 2))) {
      // If we are in a non-solid element (Water, Sand behavior), push it aside
      grid.setPixel((int)(pos.x + size.x / 2), (int)(pos.y + size.y / 2),
                    EMPTY);
      // Optional: set neighbor to centerID to "push" it, but for simplicity we
      // just clear it
    }

    // 4. Horizontal Resolution with Step-Up Logic
    float targetX = pos.x + vel.x;
    float originalY = pos.y;
    pos.x = targetX;

    if (checkCollision(grid)) {
      bool stepped = false;
      // Allow stepping up to roughly knee/waist height (e.g. 4-5 pixels)
      // Increasing this makes traversal "easier"
      float maxStep = 5.0f;

      for (float step = 1.0f; step <= maxStep; step += 1.0f) {
        // Try shifting the player UP by 'step'
        pos.y = originalY - step;
        if (!checkCollision(grid)) {
          stepped = true;
          break;
        }
      }

      if (!stepped) {
        // Obstacle too tall, simple stop (no bounce)
        pos.y = originalY; // Reset Y
        pos.x -= vel.x;    // Reset X
        vel.x = 0;         // Stop momentum
      } else {
        // Climbed!
        // We do NOT penalize velocity (vel.x *= 0.95f reduced) so movement
        // feels fluid.
      }
    }

    // 5. Vertical Resolution
    isGrounded = false;
    pos.y += vel.y;
    if (checkCollision(grid)) {
      if (vel.y > 0)
        isGrounded = true;
      pos.y -= vel.y;
      vel.y = 0;
    }

    // 6. Thermal Damage
    int sampleX = std::clamp((int)(pos.x + size.x / 2), 0, grid.width - 1);
    int sampleY = std::clamp((int)(pos.y + size.y / 2), 0, grid.height - 1);
    PixelData &pHeat = grid.getPixelData(sampleX, sampleY);
    if (pHeat.temp > 80.0f) {
      health -= (pHeat.temp - 80.0f) * 0.015f;
    }

    // Decay velocity
    vel.x *= 0.95f;
    if (isGrounded)
      vel.x *= 0.8f;
  }

  bool checkCollision(Grid &grid) {
    // Check corners of AABB
    float pointsX[] = {pos.x, pos.x + size.x};
    float pointsY[] = {pos.y, pos.y + size.y};

    for (float px : pointsX) {
      for (float py : pointsY) {
        if (grid.isSolid((int)px, (int)py))
          return true;
      }
    }
    // Also check midpoint to prevent tunneling through thin floors/walls
    if (grid.isSolid((int)(pos.x + size.x / 2), (int)pos.y))
      return true;
    if (grid.isSolid((int)(pos.x + size.x / 2), (int)(pos.y + size.y)))
      return true;

    return false;
  }

  void draw() {
    float scale = 2.0f; // Scale from sim to screen
    Rectangle rec = {pos.x * scale, pos.y * scale, size.x * scale,
                     size.y * scale};

    Color col =
        (affinity == BenderClass::FIRE
             ? RED
             : (affinity == BenderClass::EARTH
                    ? BROWN
                    : (affinity == BenderClass::AIR ? LIGHTGRAY : BLUE)));

    // Pulse based on health
    if (health < 50.0f) {
      float pulse = sin(GetTime() * 10.0f) * 0.2f + 0.8f;
      col.r = (unsigned char)(col.r * pulse);
    }

    DrawRectangleRec(rec, col);
    DrawRectangleLinesEx(rec, 1, Fade(RAYWHITE, 0.5f));

    // Health Bar
    DrawRectangle(rec.x, rec.y - 10, rec.width, 4, BLACK);
    DrawRectangle(rec.x, rec.y - 10, rec.width * (health / 100.0f), 4, GREEN);

    DrawCircleLines(rec.x + rec.width / 2, rec.y + rec.height / 2,
                    range * scale, Fade(GRAY, 0.15f));
  }

private:
  void performBending(Vector2 mousePos, Grid &grid, BendingManager &bm) {
    switch (affinity) {
    case BenderClass::EARTH:
      // Earth lift: check if we are clicking solid ground
      if (grid.isSolid((int)mousePos.x, (int)mousePos.y)) {
        Vector2 vel = Vector2Normalize(Vector2Subtract(mousePos, pos));
        vel = Vector2Scale(vel, 5.0f);
        bm.spawnEarthPureCA(mousePos, vel, 12, grid);
      }
      break;
    case BenderClass::FIRE: {
      Vector2 vel = Vector2Normalize(Vector2Subtract(mousePos, pos));
      vel = Vector2Scale(vel, 8.0f);
      bm.spawnFirePureCA(pos, vel, 8, grid);
    } break;
    case BenderClass::AIR: {
      Vector2 force =
          Vector2Scale(Vector2Normalize(Vector2Subtract(mousePos, pos)), 3.0f);
      grid.applyAirGust((int)mousePos.x, (int)mousePos.y, force.x, force.y);
    } break;
    case BenderClass::WATER:
      // Water pull: shift water toward cursor
      for (int dy = -10; dy <= 10; dy++) {
        for (int dx = -10; dx <= 10; dx++) {
          int wx = (int)mousePos.x + dx;
          int wy = (int)mousePos.y + dy;
          if (grid.getPixel(wx, wy) == WATER) {
            Vector2 pull = Vector2Scale(Vector2Normalize(Vector2Subtract(
                                            mousePos, {(float)wx, (float)wy})),
                                        1.5f); // Increased scale slightly
            grid.movePixel(wx, wy, wx + (int)roundf(pull.x),
                           wy + (int)roundf(pull.y));
          }
        }
      }
      break;
    }
  }
};

#endif // PLAYER_H
