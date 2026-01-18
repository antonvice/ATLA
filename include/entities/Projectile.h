#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "raylib.h"
#include "simulation/Grid.h"
#include <vector>

enum class ProjectileType { EARTH, FIRE, WATER };

struct EarthProjectile {
  Vector2 pos;
  Vector2 velocity;
  float angle;
  std::vector<ElementID> data;
  int size;
  bool active;

  EarthProjectile(Vector2 p, Vector2 v, int s)
      : pos(p), velocity(v), angle(0), size(s), active(true) {
    data.resize(s * s, EMPTY);
  }
};

struct FireProjectile {
  Vector2 pos;
  Vector2 velocity;
  float life;
  bool active;

  FireProjectile(Vector2 p, Vector2 v)
      : pos(p), velocity(v), life(1.0f), active(true) {}
};

class BendingManager {
public:
  std::vector<EarthProjectile> earthProjectiles;
  std::vector<FireProjectile> fireProjectiles;

  void update(Grid &grid, float dt);
  void draw();

  void spawnEarth(Vector2 pos, Vector2 velocity, int size, Grid &grid);
  void spawnFire(Vector2 pos, Vector2 velocity);
};

#endif // PROJECTILE_H
