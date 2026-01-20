#ifndef ELEMENT_ABILITIES_H
#define ELEMENT_ABILITIES_H

#include "abilities/BendingAbility.h"
#include <algorithm> // for std::clamp if needed

class FireBending : public BendingAbility {
public:
  void executeTap(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                  BendingManager &bm) override {
    Vector2 origin = {playerPos.x + 3.0f, playerPos.y + 4.0f};
    Vector2 dir = Vector2Normalize(Vector2Subtract(mousePos, origin));

    // TAP FIRE: HUGE FIREBALL
    Vector2 spawnPos = Vector2Add(origin, Vector2Scale(dir, 16.0f));
    Vector2 vel = Vector2Scale(dir, 20.0f);
    bm.spawnFirePureCA(spawnPos, vel, 10, grid);
    // Kinetic Push
    grid.setPixel((int)spawnPos.x, (int)spawnPos.y, GUST, dir.x * 15.0f,
                  dir.y * 15.0f);
  }

  void executeHold(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                   BendingManager &bm) override {
    Vector2 origin = {playerPos.x + 3.0f, playerPos.y + 4.0f};
    Vector2 dir = Vector2Normalize(Vector2Subtract(mousePos, origin));

    // CONE INJECTION - Replaced with Kinetic Gusts
    if (inputDuration % 4 == 0) {
      grid.setPixel((int)(origin.x + dir.x * 10), (int)(origin.y + dir.y * 10),
                    GUST, dir.x * 5.0f, dir.y * 5.0f);
    }

    // AMBIENT SMOKE
    if (inputDuration % 12 == 0) {
      for (int i = 0; i < 3; i++) {
        int sx = (int)origin.x + GetRandomValue(-6, 6);
        int sy = (int)origin.y - GetRandomValue(2, 8);
        if (sx >= 0 && sx < grid.width && sy >= 0 && sy < grid.height &&
            grid.isEmpty(sx, sy)) {
          float vx = (float)GetRandomValue(-5, 5) / 10.0f;
          float vy = -0.5f - (float)GetRandomValue(0, 10) / 10.0f;
          grid.setPixel(sx, sy, SMOKE, vx, vy, 40.0f, GetRandomValue(40, 80));
        }
      }
    }

    // FIRE SPRAY
    if (inputDuration % 2 == 0) {
      float spread = ((float)GetRandomValue(-25, 25) / 100.0f);
      float c = cos(spread), s = sin(spread);
      Vector2 sprayDir = {dir.x * c - dir.y * s, dir.x * s + dir.y * c};
      Vector2 fireSpawn = Vector2Add(origin, Vector2Scale(sprayDir, 12.0f));
      Vector2 vel = Vector2Scale(sprayDir, 12.0f);
      bm.spawnFirePureCA(fireSpawn, vel, 4, grid);
    }
  }

  float getHeatResistance() override { return 1.0f; }
};

class AirBending : public BendingAbility {
public:
  void executeHold(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                   BendingManager &bm) override {
    Vector2 origin = {playerPos.x + 3.0f, playerPos.y + 4.0f};
    Vector2 dir = Vector2Normalize(Vector2Subtract(mousePos, origin));

    // Spray "Gust" particles
    for (int i = 0; i < 5; i++) {
      float spread = ((float)GetRandomValue(-15, 15) / 100.0f);
      float c = cos(spread), s = sin(spread);
      Vector2 sprayDir = {dir.x * c - dir.y * s, dir.x * s + dir.y * c};

      int sx = (int)origin.x + (int)(sprayDir.x * 5);
      int sy = (int)origin.y + (int)(sprayDir.y * 5);

      float speed = (float)GetRandomValue(8, 15);
      grid.setPixel(sx, sy, GUST, sprayDir.x * speed, sprayDir.y * speed);
    }
  }

  void executeTap(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                  BendingManager &bm) override {
    // "Air Palm" - A localized burst of high-velocity gust particles
    for (int i = 0; i < 360; i += 10) {
      float rad = i * DEG2RAD;
      Vector2 dir = {cos(rad), sin(rad)};
      grid.setPixel((int)playerPos.x, (int)playerPos.y, GUST, dir.x * 20,
                    dir.y * 20);
    }
  }

  float getJumpBoost() override { return 1.5f; }
};

class EarthBending : public BendingAbility {
public:
  void executeTap(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                  BendingManager &bm) override {
    Vector2 center = {playerPos.x + 3.0f, playerPos.y + 6.0f};
    if (grid.isSolid((int)mousePos.x, (int)mousePos.y)) {
      Vector2 vel = Vector2Normalize(Vector2Subtract(mousePos, center));
      vel = Vector2Scale(vel, 5.0f);
      bm.spawnEarthPureCA(mousePos, vel, 12, grid);
    }
  }

  void executeHold(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                   BendingManager &bm) override {
    // Optional: Continuous wall building or larger rocks
  }
};

class WaterBending : public BendingAbility {
public:
  void executeTap(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                  BendingManager &bm) override {
    // Kinetic Push instead of pressure
    grid.setPixel((int)mousePos.x, (int)mousePos.y, GUST, 0, -5.0f);
  }

  void executeHold(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                   BendingManager &bm) override {
    int radius = 18;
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

          if (dist > 1.0f) {
            float force = std::clamp(dist * 0.8f, 2.0f, 25.0f);
            Vector2 pull = Vector2Scale(Vector2Normalize(toMouse), force);
            p.vx = p.vx * 0.2f + pull.x;
            p.vy = p.vy * 0.2f + pull.y;
            grid.wakeNeighbors(wx, wy);
          } else {
            p.vx *= 0.5f; // Dampen
            p.vy *= 0.5f;
          }
        }
      }
    }
  }
};

#endif // ELEMENT_ABILITIES_H
