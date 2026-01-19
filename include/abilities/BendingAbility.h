#ifndef BENDING_ABILITY_H
#define BENDING_ABILITY_H

#include "entities/Projectile.h"
#include "raylib.h"
#include "raymath.h"
#include "simulation/Grid.h"

// Abstract base class for all bending abilities
class BendingAbility {
public:
  virtual ~BendingAbility() = default;

  // Logic for Primary Action (L-Click)
  // Called every frame. 'isDown' is true if the action button is currently
  // held.
  virtual void processInput(bool isDown, Vector2 mousePos, Vector2 playerPos,
                            Grid &grid, BendingManager &bm) = 0;

  // Passive buffs
  virtual float getHeatResistance() {
    return 0.0f;
  } // 0.0 to 1.0 (1.0 = immune)
  virtual float getJumpBoost() { return 1.0f; } // Multiplier for jump height
};

#endif // BENDING_ABILITY_H
