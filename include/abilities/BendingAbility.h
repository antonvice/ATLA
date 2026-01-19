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

  // Main Input Loop (Do not override unless necessary)
  virtual void processInput(bool isDown, Vector2 mousePos, Vector2 playerPos,
                            Grid &grid, BendingManager &bm) {
    if (isDown) {
      inputDuration++;
      if (inputDuration > HOLD_THRESHOLD) {
        executeHold(mousePos, playerPos, grid, bm);
      }
    } else {
      if (inputDuration > 0 && inputDuration <= HOLD_THRESHOLD) {
        executeTap(mousePos, playerPos, grid, bm);
      }
      inputDuration = 0;
    }
  }

  // Hook methods for discrete actions
  virtual void executeTap(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                          BendingManager &bm) {}
  virtual void executeHold(Vector2 mousePos, Vector2 playerPos, Grid &grid,
                           BendingManager &bm) {}

protected:
  int inputDuration = 0;
  const int HOLD_THRESHOLD = 15; // Frames before "Hold" kicks in (~250ms)

public:
  // Passive buffs
  virtual float getHeatResistance() {
    return 0.0f;
  } // 0.0 to 1.0 (1.0 = immune)
  virtual float getJumpBoost() { return 1.0f; } // Multiplier for jump height
};

#endif // BENDING_ABILITY_H
