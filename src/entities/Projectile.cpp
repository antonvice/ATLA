#include "entities/Projectile.h"
#include "raymath.h"
#include <cmath>

void BendingManager::spawnEarth(Vector2 pos, Vector2 velocity, int size,
                                Grid &grid) {
  EarthProjectile proj(pos, velocity, size);

  // Cut from grid
  int half = size / 2;
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      int gx = (int)pos.x + x - half;
      int gy = (int)pos.y + y - half;
      ElementID id = grid.getPixel(gx, gy);
      if (grid.isSolid(gx, gy)) {
        proj.data[y * size + x] = id;
        grid.setPixel(gx, gy, EMPTY);
      }
    }
  }
  earthProjectiles.push_back(proj);
}

void BendingManager::spawnFire(Vector2 pos, Vector2 velocity) {
  fireProjectiles.push_back(FireProjectile(pos, velocity));
}

void BendingManager::update(Grid &grid, float dt) {
  // 1. Update Earth Projectiles
  for (auto &proj : earthProjectiles) {
    if (!proj.active)
      continue;

    // Apply gravity to the projectile itself
    proj.velocity.y += 15.0f * dt;
    proj.pos.x += proj.velocity.x;
    proj.pos.y += proj.velocity.y;
    proj.angle += 0.05f;

    // Collision check
    if (grid.isSolid((int)proj.pos.x, (int)proj.pos.y)) {
      // Splat!
      int half = proj.size / 2;
      for (int y = 0; y < proj.size; y++) {
        for (int x = 0; x < proj.size; x++) {
          if (proj.data[y * proj.size + x] == EMPTY)
            continue;

          float cosA = cos(proj.angle);
          float sinA = sin(proj.angle);
          float rx = (x - half) * cosA - (y - half) * sinA;
          float ry = (x - half) * sinA + (y - half) * cosA;

          grid.setPixel((int)(proj.pos.x + rx), (int)(proj.pos.y + ry),
                        proj.data[y * proj.size + x]);
        }
      }
      proj.active = false;
    }
  }

  // 2. Update Fire Projectiles
  for (auto &proj : fireProjectiles) {
    if (!proj.active)
      continue;

    proj.pos.x += proj.velocity.x;
    proj.pos.y += proj.velocity.y;
    proj.life -= dt;

    // Paint fire pixels into the grid
    for (int dy = -2; dy <= 2; dy++) {
      for (int dx = -2; dx <= 2; dx++) {
        if (dx * dx + dy * dy <= 4) {
          if (grid.getPixel((int)proj.pos.x + dx, (int)proj.pos.y + dy) ==
              EMPTY) {
            grid.setPixel((int)proj.pos.x + dx, (int)proj.pos.y + dy, FIRE);
          }
        }
      }
    }

    if (proj.life <= 0 || grid.isSolid((int)proj.pos.x, (int)proj.pos.y)) {
      proj.active = false;
    }
  }

  // Cleanup inactive
  earthProjectiles.erase(
      std::remove_if(earthProjectiles.begin(), earthProjectiles.end(),
                     [](const EarthProjectile &p) { return !p.active; }),
      earthProjectiles.end());
  fireProjectiles.erase(
      std::remove_if(fireProjectiles.begin(), fireProjectiles.end(),
                     [](const FireProjectile &p) { return !p.active; }),
      fireProjectiles.end());
}

void BendingManager::draw() {
  for (auto &proj : earthProjectiles) {
    int half = proj.size / 2;
    for (int y = 0; y < proj.size; y++) {
      for (int x = 0; x < proj.size; x++) {
        ElementID id = proj.data[y * proj.size + x];
        if (id != EMPTY) {
          float cosA = cos(proj.angle);
          float sinA = sin(proj.angle);
          float rx = (x - half) * cosA - (y - half) * sinA;
          float ry = (x - half) * sinA + (y - half) * cosA;

          // Simple pixel draw for the projectile contents
          DrawPixel((int)(proj.pos.x + rx) * 2, (int)(proj.pos.y + ry) * 2,
                    PROPS[id].color);
        }
      }
    }
  }
}
