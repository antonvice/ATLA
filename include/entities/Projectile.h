#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "raylib.h"
#include "simulation/Grid.h"
#include <vector>

enum class ProjectileType { EARTH, FIRE, WATER };

class BendingManager {
public:
  void update(Grid &grid, float dt);
  void draw();

  void spawnEarthPureCA(Vector2 pos, Vector2 velocity, int size, Grid &grid);
  void spawnFirePureCA(Vector2 pos, Vector2 velocity, int size, Grid &grid);
};

#endif // PROJECTILE_H
