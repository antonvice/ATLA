#ifndef ELEMENT_ABILITIES_H
#define ELEMENT_ABILITIES_H

#include "abilities/BendingAbility.h"
#include <algorithm> // for std::clamp if needed

class FireBending : public BendingAbility {
  int framesHeld = 0;

public:
  void processInput(bool isDown, Vector2 mousePos, Vector2 playerPos,
                    Grid &grid, BendingManager &bm) override {
    if (!isDown) {
      framesHeld = 0;
      return;
    }
    framesHeld++;

    Vector2 origin = {playerPos.x + 3.0f, playerPos.y + 4.0f};
    Vector2 dir = Vector2Normalize(Vector2Subtract(mousePos, origin));

    // 2. CONE INJECTION: Every frame, push AIR in the direction of the aim
    grid.applyAirGust((int)(origin.x + dir.x * 10),
                      (int)(origin.y + dir.y * 10), dir.x * 5.0f, dir.y * 5.0f);

    // 3. AMBIENT SMOKE (Combustion)
    if (framesHeld % 12 == 0) {
      // Spawn smoke in a loose halo above the origin
      for (int i = 0; i < 3; i++) {
        int sx = (int)origin.x + GetRandomValue(-6, 6);
        int sy =
            (int)origin.y - GetRandomValue(2, 8); // Always spawn slightly above

        if (sx >= 0 && sx < grid.width && sy >= 0 && sy < grid.height &&
            grid.isEmpty(sx, sy)) {
          // Slower vertical drift for smoke, ignores the 'dir' of the blast
          float vx = (float)GetRandomValue(-5, 5) / 10.0f;
          float vy = -0.5f - (float)GetRandomValue(0, 10) / 10.0f;
          grid.setPixel(sx, sy, SMOKE, vx, vy, 40.0f, GetRandomValue(40, 80));
        }
      }
    }

    // 4. FIRE SPRAY (The "Cone")
    if (framesHeld % 2 == 0) {
      float spread =
          ((float)GetRandomValue(-25, 25) / 100.0f); // ~15 degree spread
      float c = cos(spread), s = sin(spread);
      Vector2 sprayDir = {dir.x * c - dir.y * s, dir.x * s + dir.y * c};

      // Spawn fire 12 pixels ahead of the player to ensure it never hits them
      Vector2 fireSpawn = Vector2Add(origin, Vector2Scale(sprayDir, 12.0f));

      // Higher velocity + air gust inheritance makes this "roaring"
      Vector2 vel = Vector2Scale(sprayDir, 12.0f);
      bm.spawnFirePureCA(fireSpawn, vel, 4, grid);

      // Inject extra pressure at the nozzle to "blast" the fire out
      int ax = (int)fireSpawn.x / Grid::AIR_SCALE;
      int ay = (int)fireSpawn.y / Grid::AIR_SCALE;
      if (ax >= 0 && ax < grid.airW && ay >= 0 && ay < grid.airH) {
        grid.airGrid[ay * grid.airW + ax].pressure += 4.0f;
      }
    }
  }

  float getHeatResistance() override {
    return 1.0f; // Fire benders are immune to heat/lava
  }
};

class AirBending : public BendingAbility {
  int framesHeld = 0;

public:
  void processInput(bool isDown, Vector2 mousePos, Vector2 playerPos,
                    Grid &grid, BendingManager &bm) override {
    if (!isDown) {
      framesHeld = 0;
      return;
    }
    framesHeld++;

    Vector2 center = {playerPos.x + 3.0f, playerPos.y + 6.0f};
    Vector2 dir = Vector2Normalize(Vector2Subtract(mousePos, center));

    // CLICK (Frame 1): High-Pressure Blast
    if (framesHeld == 1) {
      grid.applyAirGust((int)mousePos.x, (int)mousePos.y, dir.x * 15.0f,
                        dir.y * 15.0f);
    }
    // HOLD: Continuous gentle stream
    else {
      grid.applyAirGust((int)mousePos.x, (int)mousePos.y, dir.x * 2.0f,
                        dir.y * 2.0f);
    }
  }

  float getJumpBoost() override {
    return 1.5f; // Air benders jump higher
  }
};

class EarthBending : public BendingAbility {
public:
  void processInput(bool isDown, Vector2 mousePos, Vector2 playerPos,
                    Grid &grid, BendingManager &bm) override {
    if (!isDown)
      return;

    Vector2 center = {playerPos.x + 3.0f, playerPos.y + 6.0f};
    if (grid.isSolid((int)mousePos.x, (int)mousePos.y)) {
      Vector2 vel = Vector2Normalize(Vector2Subtract(mousePos, center));
      vel = Vector2Scale(vel, 5.0f);
      bm.spawnEarthPureCA(mousePos, vel, 12, grid);
    }
  }
};

class WaterBending : public BendingAbility {
  int framesHeld = 0;

public:
  void processInput(bool isDown, Vector2 mousePos, Vector2 playerPos,
                    Grid &grid, BendingManager &bm) override {
    if (!isDown) {
      framesHeld = 0;
      return;
    }
    framesHeld++;

    // CLICK: Create a pressure wave that pushes water
    if (framesHeld == 1) {
      grid.applyAirGust((int)mousePos.x, (int)mousePos.y, 0, 0); // Pressure pop
    }
    // HOLD: The Magnetic Capture
    else if (framesHeld > 5) {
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
  }
};

#endif // ELEMENT_ABILITIES_H
