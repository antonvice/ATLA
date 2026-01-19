#ifndef ELEMENT_ABILITIES_H
#define ELEMENT_ABILITIES_H

#include "abilities/BendingAbility.h"
#include <algorithm> // for std::clamp if needed

class FireBending : public BendingAbility {
public:
  void performPrimary(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                      BendingManager &bm) override {
    // ESTIMATE CENTER: playerPos is top-left. Center is ~ +3,+6.
    // "Start Higher": We use a point near the head (+3, +2) as the origin.
    Vector2 origin = {playerPos.x + 3.0f, playerPos.y + 2.0f};

    Vector2 dir = Vector2Normalize(Vector2Subtract(mousePos, origin));

    // OFFSET: moved much further out (18px) to clear the "body" entirely
    // This creates the "gunshot" gap
    Vector2 spawnPos = Vector2Add(origin, Vector2Scale(dir, 18.0f));

    // VELOCITY: High speed (15.0) for immediate impact
    Vector2 vel = Vector2Scale(dir, 15.0f);

    // SIZE: Tiny cluster (2) to minimize self-collision/blocking at source
    bm.spawnFirePureCA(spawnPos, vel, 2, grid);
  }

  float getHeatResistance() override {
    return 1.0f; // Fire benders are immune to heat/lava
  }
};

class AirBending : public BendingAbility {
public:
  void performPrimary(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                      BendingManager &bm) override {
    // Center estimation for consistency
    Vector2 center = {playerPos.x + 3.0f, playerPos.y + 6.0f};

    Vector2 force =
        Vector2Scale(Vector2Normalize(Vector2Subtract(mousePos, center)), 3.0f);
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
    Vector2 center = {playerPos.x + 3.0f, playerPos.y + 6.0f};
    if (grid.isSolid((int)mousePos.x, (int)mousePos.y)) {
      Vector2 vel = Vector2Normalize(Vector2Subtract(mousePos, center));
      vel = Vector2Scale(vel, 5.0f);
      bm.spawnEarthPureCA(mousePos, vel, 12, grid);
    }
  }
};

class WaterBending : public BendingAbility {
public:
  void performPrimary(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                      BendingManager &bm) override {
    int radius = 18; // Increased capture radius slightly

    for (int dy = -radius; dy <= radius; dy++) {
      for (int dx = -radius; dx <= radius; dx++) {
        if (dx * dx + dy * dy > radius * radius)
          continue;

        int wx = (int)mousePos.x + dx;
        int wy = (int)mousePos.y + dy;

        if (grid.getPixel(wx, wy) == WATER) {
          PixelData &p = grid.getPixelData(wx, wy);

          Vector2 toMouse = Vector2Subtract(mousePos, {(float)wx, (float)wy});
          float dist = Vector2Length(toMouse);

          // 2. MAGNETIC FORCE
          if (dist > 1.0f) {
            // Stronger pull: up to 25.0f force when far away
            // This ensures pixels catch up to a fast-moving cursor
            float force = std::clamp(dist * 0.8f, 2.0f, 25.0f);

            Vector2 pull = Vector2Scale(Vector2Normalize(toMouse), force);

            // 3. LESS SMOOTHING: Overwrite 80% of current velocity
            // This makes the water react snappier
            p.vx = p.vx * 0.2f + pull.x;
            p.vy = p.vy * 0.2f + pull.y;

            grid.wakeNeighbors(wx, wy);
          } else {
            // Damping when close to stop jitter
            p.vx *= 0.5f;
            p.vy *= 0.5f;
          }
        }
      }
    }
  }
};

#endif // ELEMENT_ABILITIES_H
