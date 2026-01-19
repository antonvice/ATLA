#include "simulation/Elements.h"
#include "simulation/Grid.h"
#include <iostream>

const ElementProps PROPS[COUNT] = {
    // Name,   Color,              Density, Disp, Move, Gas, Solid, Life, Cond
    {"Air", {20, 20, 25, 0}, 0.0f, 0, false, false, false, 0, 0.1f},
    {"Rock", {100, 100, 105, 255}, 100.0f, 0, true, false, true, 0, 0.2f},
    {"Sand", {230, 190, 110, 255}, 2.0f, 0, true, false, true, 0, 0.1f},
    {"Water", {40, 120, 250, 255}, 1.0f, 5, true, false, false, 0, 0.3f},
    {"Mud", {80, 50, 20, 255}, 1.5f, 2, true, false, true, 0, 0.2f},
    {"Fire", {255, 100, 20, 255}, -1.0f, 3, true, true, false, 50, 0.5f},
    {"Ice", {180, 220, 255, 255}, 0.9f, 0, false, false, true, 0, 0.4f},
    {"Steam", {200, 200, 210, 150}, -0.5f, 5, true, true, false, 100, 0.2f},
    {"Lava", {255, 60, 0, 255}, 5.0f, 1, true, false, false, 0, 0.5f},
    {"Snow", {240, 245, 255, 255}, 2.0f, 0, true, false, true, 0, 0.1f},
    {"Wood", {120, 80, 40, 255}, 0.7f, 0, true, false, true, 0, 0.05f},
    {"Metal", {160, 165, 175, 255}, 150.0f, 0, false, false, true, 0, 0.9f},
    {"Void", {40, 0, 40, 255}, 0.0f, 0, false, false, false, 0, 0.0f},
    {"Fan", {80, 80, 100, 255}, 0.0f, 0, false, false, true, 0, 0.1f},
    {"Clone", {255, 255, 0, 255}, 0.0f, 0, false, false, true, 0, 0.1f},
    {"BWood", {180, 60, 20, 255}, 0.6f, 0, true, false, true, 300, 0.1f},
    {"Ash", {60, 60, 60, 255}, 1.2f, 0, true, false, true, 0, 0.1f},
};

// Behavior classes
class VoidBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, Grid &grid) const override {
    // Void eats neighbors
    for (int dy = -1; dy <= 1; dy++) {
      for (int dx = -1; dx <= 1; dx++) {
        if (dx == 0 && dy == 0)
          continue;
        if (grid.getPixel(x + dx, y + dy) != EMPTY &&
            grid.getPixel(x + dx, y + dy) != VOID) {
          grid.setPixel(x + dx, y + dy, EMPTY);
        }
      }
    }
  }
};

class FanBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, Grid &grid) const override {
    // Fans inject velocity into air grid
    grid.applyAirGust(x, y, 2.0f, 0.0f); // Simple rightward fan for now
  }
};

class CloneBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, Grid &grid) const override {
    // TPT style clone: Produces whatever neighbor it touched first
    // Simplified: just produces whatever is above it
    ElementID target = grid.getPixel(x, y - 1);
    if (target != EMPTY && target != CLNE) {
      grid.setPixel(x, y + 1, target);
    }
  }
};

class BurningWoodBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, Grid &grid) const override {
    // 1. Move like solid (fall)
    MovableSolidBehavior msb;
    msb.update(x, y, id, grid);

    // 2. Spawn Fire randomly above
    if (GetRandomValue(0, 100) < 5) {
      if (grid.getPixel(x, y - 1) == EMPTY) {
        grid.setPixel(x, y - 1, FIRE);
        grid.markUpdated(x, y - 1);
      }
    }

    // 3. Decay to Ash or Fire
    if (GetRandomValue(0, 1000) < 5) { // Slow decay
      grid.setPixel(x, y, ASH);
      grid.markUpdated(x, y);
    }
  }
};

class AshBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, Grid &grid) const override {
    MovableSolidBehavior msb;
    msb.update(x, y, id, grid);
  }
};

// Behavior instances
static EmptyBehavior emptyBehavior;
static SolidBehavior solidBehavior;
static MovableSolidBehavior movableSolidBehavior;
static LiquidBehavior liquidBehavior;
static GasBehavior gasBehavior;
static FireBehavior fireBehavior;
static VoidBehavior voidBehavior;
static FanBehavior fanBehavior;
static CloneBehavior cloneBehavior;
static BurningWoodBehavior burningWoodBehavior;
static AshBehavior ashBehavior;

const ElementBehavior *BEHAVIORS[COUNT] = {
    &emptyBehavior,        // EMPTY
    &movableSolidBehavior, // ROCK
    &movableSolidBehavior, // SAND
    &liquidBehavior,       // WATER
    &movableSolidBehavior, // MUD
    &fireBehavior,         // FIRE
    &solidBehavior,        // ICE
    &gasBehavior,          // STEAM
    &liquidBehavior,       // LAVA
    &movableSolidBehavior, // SNOW
    &movableSolidBehavior, // WOOD
    &solidBehavior,        // METAL
    &voidBehavior,         // VOID
    &fanBehavior,          // FAN
    &cloneBehavior,        // CLNE
    &burningWoodBehavior,  // BWOOD
    &ashBehavior           // ASH
};

// --- MovableSolidBehavior Implementation ---
void MovableSolidBehavior::update(int x, int y, ElementID myId,
                                  Grid &grid) const {
  ElementID below = grid.getPixel(x, y + 1);

  // Try move down
  if (grid.canMoveTo(x, y + 1, myId)) {
    // DISPLACEMENT LOGIC: "Think sinking"
    // If we are sinking into something (not empty), try to push the victim
    // sideways
    if (below != EMPTY) {
      int side = (GetRandomValue(0, 1) == 0) ? 1 : -1;
      if (grid.getPixel(x + side, y) == EMPTY) {
        // Swap: Me -> (x, y+1), Victim -> (x+side, y)
        grid.setPixel(x, y + 1, myId);
        grid.markUpdated(x, y + 1);
        grid.setPixel(x + side, y, below);
        grid.markUpdated(x + side, y);
        grid.setPixel(x, y, EMPTY);
        grid.markUpdated(x, y);
        return;
      } else if (grid.getPixel(x - side, y) == EMPTY) {
        // Swap: Me -> (x, y+1), Victim -> (x-side, y)
        grid.setPixel(x, y + 1, myId);
        grid.markUpdated(x, y + 1);
        grid.setPixel(x - side, y, below);
        grid.markUpdated(x - side, y);
        grid.setPixel(x, y, EMPTY);
        grid.markUpdated(x, y);
        return;
      }
    }
    // Fallback: Standard swap (bubbles up)
    grid.movePixel(x, y, x, y + 1);
  } else {
    int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
    if (grid.canMoveTo(x + dir, y + 1, myId)) {
      grid.movePixel(x, y, x + dir, y + 1);
    } else if (grid.canMoveTo(x - dir, y + 1, myId)) {
      grid.movePixel(x, y, x - dir, y + 1);
    }
  }
}

// --- LiquidBehavior Implementation ---
void LiquidBehavior::update(int x, int y, ElementID myId, Grid &grid) const {
  const ElementProps &props = PROPS[myId];
  PixelData &p = grid.getPixelData(x, y);

  // 1. Momentum-based movement (Splash)
  if (std::abs(p.vx) > 0.1f || std::abs(p.vy) > 0.1f) {
    int nx = x + (int)p.vx;
    int ny = y + (int)p.vy;
    if (grid.canMoveTo(nx, ny, myId)) {
      grid.movePixel(x, y, nx, ny);
      return;
    }
  }

  // 2. Gravity (Immediate Priority)
  if (grid.canMoveTo(x, y + 1, myId)) {
    // Add small downward velocity for momentum
    p.vy += 0.2f;

    ElementID below = grid.getPixel(x, y + 1);
    if (below != EMPTY) {
      // If the thing below is a solid, we prefer displacement over swapping to
      // the top
      int side = (GetRandomValue(0, 1) == 0) ? 1 : -1;
      // Search slightly wider for displacement to avoid "teleporting" solids to
      // top
      for (int range = 1; range <= 2; range++) {
        if (grid.getPixel(x + (side * range), y) == EMPTY) {
          grid.setPixel(x, y + 1, myId);
          grid.markUpdated(x, y + 1);
          grid.setPixel(x + (side * range), y, below);
          grid.markUpdated(x + (side * range), y);
          grid.setPixel(x, y, EMPTY);
          grid.markUpdated(x, y);
          return;
        } else if (grid.getPixel(x - (side * range), y) == EMPTY) {
          grid.setPixel(x, y + 1, myId);
          grid.markUpdated(x, y + 1);
          grid.setPixel(x - (side * range), y, below);
          grid.markUpdated(x - (side * range), y);
          grid.setPixel(x, y, EMPTY);
          grid.markUpdated(x, y);
          return;
        }
      }

      // If we are LAVA and the thing below is SOLID, don't swap just yet
      // This forces the reaction to melt it instead of teleporting it
      if (myId == LAVA && PROPS[below].isSolid) {
        return;
      }
    }
    grid.movePixel(x, y, x, y + 1);
    return;
  }

  // 3. Seeping (Deterministic Density Swap / Saturation)
  if (grid.getPixel(x, y + 1) == SAND) {
    if (GetRandomValue(0, 100) < 5) {
      grid.setPixel(x, y + 1, MUD);
      grid.setPixel(x, y, EMPTY);
      return;
    }
  }

  // 4. Diagonal Fall (Standard pile formation)
  int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
  if (grid.canMoveTo(x + dir, y + 1, myId)) {
    ElementID target = grid.getPixel(x + dir, y + 1);
    if (target != EMPTY) {
      int side = (dir == 1) ? -1 : 1; // Opposite of fall direction
      if (grid.getPixel(x + side, y) == EMPTY) {
        grid.setPixel(x + dir, y + 1, myId);
        grid.markUpdated(x + dir, y + 1);
        grid.setPixel(x + side, y, target);
        grid.markUpdated(x + side, y);
        grid.setPixel(x, y, EMPTY);
        grid.markUpdated(x, y);
        return;
      }
    }
    grid.movePixel(x, y, x + dir, y + 1);
    return;
  } else if (grid.canMoveTo(x - dir, y + 1, myId)) {
    ElementID target = grid.getPixel(x - dir, y + 1);
    if (target != EMPTY) {
      int side = (dir == 1) ? 1 : -1; // Opposite of fall direction
      if (grid.getPixel(x + side, y) == EMPTY) {
        grid.setPixel(x - dir, y + 1, myId);
        grid.markUpdated(x - dir, y + 1);
        grid.setPixel(x + side, y, target);
        grid.markUpdated(x + side, y);
        grid.setPixel(x, y, EMPTY);
        grid.markUpdated(x, y);
        return;
      }
    }
    grid.movePixel(x, y, x - dir, y + 1);
    return;
  }

  // 5. Proper Horizontal Flow (No Tunneling)
  int directions[] = {dir, -dir};
  for (int d : directions) {
    int furthestX = x;
    for (int i = 1; i <= props.dispersion; i++) {
      int tx = x + (d * i);
      if (grid.canMoveTo(tx, y, myId)) {
        furthestX = tx;
      } else {
        break;
      }
    }

    if (furthestX != x) {
      grid.movePixel(x, y, furthestX, y);
      return;
    }
  }
}

// --- GasBehavior Implementation ---
void GasBehavior::update(int x, int y, ElementID id, Grid &grid) const {
  if (grid.canMoveTo(x, y - 1, id)) {
    grid.movePixel(x, y, x, y - 1);
  } else {
    int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
    if (grid.canMoveTo(x + dir, y - 1, id)) {
      grid.movePixel(x, y, x + dir, y - 1);
    } else if (grid.canMoveTo(x - dir, y - 1, id)) {
      grid.movePixel(x, y, x - dir, y - 1);
    } else {
      if (grid.canMoveTo(x + dir, y, id)) {
        grid.movePixel(x, y, x + dir, y);
      } else if (grid.canMoveTo(x - dir, y, id)) {
        grid.movePixel(x, y, x - dir, y);
      }
    }
  }
  if (GetRandomValue(0, 100) < 5)
    grid.setPixel(x, y, EMPTY);
}

void FireBehavior::update(int x, int y, ElementID id, Grid &grid) const {
  GasBehavior::update(x, y, id, grid);
  if (GetRandomValue(0, 100) < 15) {
    grid.setPixel(x, y, (GetRandomValue(0, 1) == 0) ? STEAM : EMPTY);
  }
}
