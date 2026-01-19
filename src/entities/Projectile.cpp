#include "entities/Projectile.h"
#include "raymath.h"
#include <cmath>

void BendingManager::spawnEarthPureCA(Vector2 pos, Vector2 velocity, int size,
                                      Grid &grid) {
  int half = size / 2;
  for (int y = -half; y <= half; y++) {
    for (int x = -half; x <= half; x++) {
      if (x * x + y * y <= half * half) {
        int gx = (int)pos.x + x;
        int gy = (int)pos.y + y;
        grid.setPixel(gx, gy, ROCK, velocity.x, velocity.y, 0);
        grid.wakeNeighbors(gx, gy);
      }
    }
  }
}

void BendingManager::spawnFirePureCA(Vector2 pos, Vector2 velocity, int size,
                                     Grid &grid) {
  int half = size / 2;
  for (int y = -half; y <= half; y++) {
    for (int x = -half; x <= half; x++) {
      if (x * x + y * y <= half * half) {
        int gx = (int)pos.x + x;
        int gy = (int)pos.y + y;
        // Fire has a lifetime and high temp
        if (grid.getPixel(gx, gy) == EMPTY) {
          grid.setPixel(gx, gy, FIRE, velocity.x, velocity.y, 100.0f, 50);
          grid.wakeNeighbors(gx, gy);
        }
      }
    }
  }
}

void BendingManager::update(Grid &grid, float dt) {
  // Projectile movement is now handled by Grid::updateCell using vx, vy
  // This BendingManager update can handle global bending effects if needed
}

void BendingManager::draw() {
  // Individual pixels are drawn by the main grid renderer
}
