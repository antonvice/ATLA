#include "simulation/Elements.h"
#include "simulation/Grid.h"
#include <iostream>

const ElementProps PROPS[COUNT] = {
    // Name,   Color,               Density, Disp, Move,  Gas,   Solid, Life,
    // Cond,  Temp
    {"Air", {20, 20, 25, 0}, 0.0f, 0, false, false, false, 0, 0.05f, 20.0f},
    {"Rock",
     {100, 100, 105, 255},
     100.0f,
     0,
     false,
     false,
     true,
     0,
     0.20f,
     20.0f},
    {"Sand", {230, 190, 110, 255}, 2.0f, 0, true, false, true, 0, 0.10f, 20.0f},
    {"Water",
     {40, 120, 250, 255},
     1.0f,
     5,
     true,
     false,
     false,
     0,
     0.30f,
     20.0f},
    {"Mud", {80, 50, 20, 255}, 1.5f, 2, true, false, true, 0, 0.20f, 20.0f},
    {"Fire",
     {255, 100, 20, 255},
     -1.0f,
     3,
     true,
     true,
     false,
     20,
     0.50f,
     400.0f},
    {"Ice", {180, 220, 255, 255}, 0.9f, 0, true, false, true, 0, 0.40f, -20.0f},
    {"Steam",
     {200, 200, 210, 150},
     -0.5f,
     5,
     true,
     true,
     false,
     35,
     0.02f,
     120.0f},
    {"Lava", {255, 60, 0, 255}, 1.3f, 2, true, false, false, 0, 0.50f, 800.0f},
    {"Snow", {240, 245, 255, 255}, 0.8f, 0, true, false, true, 0, 0.10f, -5.0f},
    {"Wood", {120, 80, 40, 255}, 0.7f, 0, false, false, true, 0, 0.05f, 20.0f},
    {"Metal",
     {160, 165, 175, 255},
     150.0f,
     0,
     false,
     false,
     true,
     0,
     0.90f,
     20.0f},
    {"Void", {40, 0, 40, 255}, 0.0f, 0, false, false, false, 0, 0.00f, 0.0f},
    {"Fan", {80, 80, 100, 255}, 0.0f, 0, false, false, true, 0, 0.10f, 20.0f},
    {"Clone", {255, 255, 0, 255}, 0.0f, 0, false, false, true, 0, 0.10f, 20.0f},
    {"BWood",
     {180, 60, 20, 255},
     0.6f,
     0,
     false,
     false,
     true,
     300,
     0.10f,
     200.0f},
    {"Ash", {60, 60, 60, 255}, 0.1f, 0, true, false, true, 0, 0.10f, 60.0f},
    {"Smoke",
     {40, 40, 45, 180},
     -0.2f,
     4,
     true,
     true,
     false,
     45,
     0.05f,
     100.0f},
    {"Gust",
     {200, 220, 255, 180},
     -1.0f,
     5,
     true,
     true,
     false,
     12,
     0.05f,
     20.0f},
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
    // Fan spawns Gust particles to the right
    if (grid.isEmpty(x + 1, y)) {
      grid.setPixel(x + 1, y, GUST, 5.0f, 0.0f);
    }
  }
};

class CloneBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, Grid &grid) const override {
    PixelData &p = grid.getPixelData(x, y);

    // 1. If we don't have a target yet, look for one in all directions
    if (p.life == 0) {
      for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
          if (dx == 0 && dy == 0)
            continue;
          ElementID target = grid.getPixel(x + dx, y + dy);
          if (target != EMPTY && target != CLNE && target != ROCK) {
            p.life = (int)target; // "Capture" the element
            return;
          }
        }
      }
    } else {
      // 2. If we HAVE a target, try to spawn it in adjacent empty spaces
      ElementID toClone = (ElementID)p.life;

      // Randomize direction to look for empty spots
      int startDir = GetRandomValue(0, 7);
      int dx[] = {-1, 0, 1, -1, 1, -1, 0, 1};
      int dy[] = {-1, -1, -1, 0, 0, 1, 1, 1};

      for (int i = 0; i < 8; i++) {
        int idx = (startDir + i) % 8;
        int nx = x + dx[idx];
        int ny = y + dy[idx];

        if (grid.getPixel(nx, ny) == EMPTY) {
          // Stochastic spawning to prevent instant-fill logic bombs
          if (GetRandomValue(0, 10) < 3) {
            grid.setPixel(nx, ny, toClone);
            grid.markUpdated(nx, ny);
          }
        }
      }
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
    if (GetRandomValue(0, 100) < 5) { // Decay chance
      if (GetRandomValue(0, 100) < 30) {
        grid.setPixel(x, y, ASH); // Only 30% becomes Ash
      } else {
        grid.setPixel(x, y, EMPTY); // 70% becomes Smoke/Empty
      }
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

class IceBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, Grid &grid) const override {
    // 1. Fall like a solid
    MovableSolidBehavior msb;
    msb.update(x, y, id, grid);

    // 2. Melt slowly
    // We check if we still exist at this position (msb might have moved us)
    if (grid.getPixel(x, y) == ICE) {
      if (GetRandomValue(0, 1000) < 2) { // Very slow melt
        grid.setPixel(x, y, WATER);
      }
    }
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
static IceBehavior iceBehavior;

const ElementBehavior *BEHAVIORS[COUNT] = {
    &emptyBehavior,        // EMPTY
    &movableSolidBehavior, // ROCK
    &movableSolidBehavior, // SAND
    &liquidBehavior,       // WATER
    &movableSolidBehavior, // MUD
    &fireBehavior,         // FIRE
    &iceBehavior,          // ICE
    &gasBehavior,          // STEAM
    &liquidBehavior,       // LAVA
    &movableSolidBehavior, // SNOW
    &movableSolidBehavior, // WOOD
    &solidBehavior,        // METAL
    &voidBehavior,         // VOID
    &fanBehavior,          // FAN
    &cloneBehavior,        // CLNE
    &burningWoodBehavior,  // BWOOD
    &ashBehavior,          // ASH
    &gasBehavior,          // SMOKE
    &gasBehavior           // GUST (Use Gas Behavior)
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

  // 1. PRIMARY DOWN (Exactly like Sand)
  if (grid.canMoveTo(x, y + 1, myId)) {
    grid.movePixel(x, y, x, y + 1);
    return;
  }

  // 2. DIAGONAL DOWN (Exactly like Sand)
  int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
  int dirs[] = {dir, -dir};
  for (int d : dirs) {
    if (grid.canMoveTo(x + d, y + 1, myId)) {
      grid.movePixel(x, y, x + d, y + 1);
      return;
    }
  }

  // 3. HORIZONTAL SLIDE (The "Liquid" part that levels off)
  // We scan horizontally up to our dispersion range.
  for (int d : dirs) {
    for (int i = 1; i <= props.dispersion; i++) {
      int tx = x + (d * i);
      // If we find empty space or less dense material at our level, slide into
      // it
      if (grid.canMoveTo(tx, y, myId)) {
        grid.movePixel(x, y, tx, y);
        return;
      }
      // Stop sliding if we hit a solid or denser liquid
      ElementID tid = grid.getPixel(tx, y);
      if (tid != EMPTY &&
          (PROPS[tid].isSolid || PROPS[tid].density > PROPS[myId].density))
        break;
    }
  }
}

// --- GasBehavior Implementation ---
void GasBehavior::update(int x, int y, ElementID id, Grid &grid) const {
  // Removed Air Grid Dependency
  // Purely Buoyancy and Dispersion for now

  // 1. Buoyancy (Move Up)
  int moveY = -1;

  // 2. Dispersion Search
  // Look Up, Diagonals Up, Horizontal
  int dirX = (GetRandomValue(0, 100) < 50) ? -1 : 1;
  int movesX[] = {0, dirX, -dirX};
  int movesY[] = {moveY, moveY, moveY};

  // Try Up/Diagonal Up
  for (int i = 0; i < 3; ++i) {
    if (grid.canMoveTo(x + movesX[i], y + movesY[i], id)) {
      grid.movePixel(x, y, x + movesX[i], y + movesY[i]);
      return;
    }
  }

  // 3. Horizontal Diffusion
  if (grid.canMoveTo(x + dirX, y, id)) {
    grid.movePixel(x, y, x + dirX, y);
  }

  // 4. Random Dissipation (if not Gust/lifetime managed elsewhere)
  // GUST has lifetime managed by Grid usually, or handled here?
  // Grid::update logic will likely handle physics-based movement (vx/vy).
  // This behavior mainly handles "floating" when not being pushed hard.

  // Random clean up if not handled
}

void FireBehavior::update(int x, int y, ElementID id, Grid &grid) const {
  GasBehavior::update(x, y, id, grid);
  if (GetRandomValue(0, 100) < 15) {
    int r = GetRandomValue(0, 10);
    grid.setPixel(x, y, (r < 3) ? STEAM : (r < 7 ? SMOKE : EMPTY));
  }
}
