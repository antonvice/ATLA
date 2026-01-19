#ifndef ELEMENT_ABILITIES_H
#define ELEMENT_ABILITIES_H

#include "abilities/BendingAbility.h"
#include <algorithm> // for std::clamp if needed

class FireBending : public BendingAbility {
public:
  void performPrimary(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                      BendingManager &bm) override {
    Vector2 vel = Vector2Scale(
        Vector2Normalize(Vector2Subtract(mousePos, playerPos)), 8.0f);
    bm.spawnFirePureCA(playerPos, vel, 8, grid);
  }

  float getHeatResistance() override {
    return 1.0f; // Fire benders are immune to heat/lava
  }
};

class AirBending : public BendingAbility {
public:
  void performPrimary(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                      BendingManager &bm) override {
    Vector2 force = Vector2Scale(
        Vector2Normalize(Vector2Subtract(mousePos, playerPos)), 3.0f);
    grid.applyAirGust((int)mousePos.x, (int)mousePos.y, force.x, force.y);
  }

  float getJumpBoost() override {
    return 1.5f; // Air benders jump higher
  }
};

class EarthBending : public BendingAbility {
public:
  void performPrimary(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                      BendingManager &bm) override {
    // Earth lift: check if we are clicking solid ground
    if (grid.isSolid((int)mousePos.x, (int)mousePos.y)) {
      Vector2 vel = Vector2Normalize(Vector2Subtract(mousePos, playerPos));
      vel = Vector2Scale(vel, 5.0f);
      bm.spawnEarthPureCA(mousePos, vel, 12, grid);
    }
  }
  // Default stats map to 0 resistance, 1x jump
};

class WaterBending : public BendingAbility {
public:
  void performPrimary(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                      BendingManager &bm) override {
    // Water pull: shift water toward cursor
    for (int dy = -10; dy <= 10; dy++) {
      for (int dx = -10; dx <= 10; dx++) {
        int wx = (int)mousePos.x + dx;
        int wy = (int)mousePos.y + dy;
        // Boundary checks are handled safely by getPixel/movePixel usually, but
        // good to be safe if looping manual indices Grid getPixel returns EMPTY
        // if out of bounds, so strictly safe.
        if (grid.getPixel(wx, wy) == WATER) {
          Vector2 pull = Vector2Scale(Vector2Normalize(Vector2Subtract(
                                          mousePos, {(float)wx, (float)wy})),
                                      1.5f);
          grid.movePixel(wx, wy, wx + (int)roundf(pull.x),
                         wy + (int)roundf(pull.y));
        }
      }
    }
  }
};

#endif // ELEMENT_ABILITIES_H
