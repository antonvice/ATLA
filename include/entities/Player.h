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
  BenderClass affinity;
  float range = 150.0f;

  Character(Vector2 startPos, BenderClass el) : pos(startPos), affinity(el) {}

  void update(Vector2 mousePos, bool actionPressed, Grid &grid,
              BendingManager &bm) {
    if (actionPressed) {
      float dist = Vector2Distance(pos, mousePos);
      if (dist < range) {
        performBending(mousePos, grid, bm);
      }
    }
  }

  void draw() {
    // Draw the Bender (simple placeholder until we have sprites)
    DrawCircleV(
        {pos.x * 2, pos.y * 2}, 8,
        (affinity == BenderClass::FIRE
             ? RED
             : (affinity == BenderClass::EARTH
                    ? BROWN
                    : (affinity == BenderClass::AIR ? LIGHTGRAY : BLUE))));
    DrawCircleLines((int)pos.x * 2, (int)pos.y * 2, (int)range * 2,
                    Fade(GRAY, 0.2f));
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
