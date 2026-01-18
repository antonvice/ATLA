#include "simulation/Elements.h"
#include "simulation/Grid.h"
#include <iostream>

const ElementProps PROPS[COUNT] = {
    // Name,   Color,              Density, Disp, Move, Gas, Life
    {"Air", {20, 20, 25, 0}, 0.0f, 0, false, false, 0},
    {"Rock", {100, 100, 105, 255}, 100.0f, 0, false, false, 0},
    {"Sand", {230, 190, 110, 255}, 2.0f, 0, true, false, 0},
    {"Water", {40, 120, 250, 255}, 1.0f, 5, true, false, 0},
    {"Mud", {80, 50, 20, 255}, 4.0f, 2, true, false, 0}, // Heavier as requested
    {"Fire", {255, 100, 20, 255}, -1.0f, 3, true, true, 50},
    {"Ice", {180, 220, 255, 255}, 90.0f, 0, false, false, 0},
    {"Steam", {200, 200, 210, 150}, -0.5f, 5, true, true, 100},
    {"Lava", {255, 60, 0, 255}, 5.0f, 1, true, false, 0},
    {"Snow", {240, 245, 255, 255}, 0.5f, 0, true, false, 0},
    {"Wood", {120, 80, 40, 255}, 95.0f, 0, false, false, 0},
    {"Metal", {160, 165, 175, 255}, 150.0f, 0, false, false, 0},
};

// Behavior instances
static EmptyBehavior emptyBehavior;
static SolidBehavior solidBehavior;
static MovableSolidBehavior movableSolidBehavior;
static LiquidBehavior liquidBehavior;
static GasBehavior gasBehavior;
static FireBehavior fireBehavior;

const ElementBehavior *BEHAVIORS[COUNT] = {
    &emptyBehavior,        // AIR
    &solidBehavior,        // ROCK
    &movableSolidBehavior, // SAND
    &liquidBehavior,       // WATER
    &liquidBehavior,       // MUD (Viscous liquid-like)
    &fireBehavior,         // FIRE
    &solidBehavior,        // ICE
    &gasBehavior,          // STEAM
    &liquidBehavior,       // LAVA
    &movableSolidBehavior, // SNOW
    &solidBehavior,        // WOOD
    &solidBehavior,        // METAL
};

// --- MovableSolidBehavior Implementation ---
void MovableSolidBehavior::update(int x, int y, Grid &grid) const {
  if (grid.canMoveTo(x, y + 1, getID())) {
    grid.movePixel(x, y, x, y + 1);
  } else {
    int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
    if (grid.canMoveTo(x + dir, y + 1, getID())) {
      grid.movePixel(x, y, x + dir, y + 1);
    } else if (grid.canMoveTo(x - dir, y + 1, getID())) {
      grid.movePixel(x, y, x - dir, y + 1);
    }
  }
}

// --- LiquidBehavior Implementation ---
void LiquidBehavior::update(int x, int y, Grid &grid) const {
  if (grid.canMoveTo(x, y + 1, getID())) {
    grid.movePixel(x, y, x, y + 1);
  } else {
    int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
    if (grid.canMoveTo(x + dir, y + 1, getID())) {
      grid.movePixel(x, y, x + dir, y + 1);
    } else if (grid.canMoveTo(x - dir, y + 1, getID())) {
      grid.movePixel(x, y, x - dir, y + 1);
    } else {
      if (grid.canMoveTo(x + dir, y, getID())) {
        grid.movePixel(x, y, x + dir, y);
      } else if (grid.canMoveTo(x - dir, y, getID())) {
        grid.movePixel(x, y, x - dir, y);
      }
    }
  }
}

// --- GasBehavior Implementation ---
void GasBehavior::update(int x, int y, Grid &grid) const {
  // Gases rise (move up)
  if (grid.canMoveTo(x, y - 1, getID())) {
    grid.movePixel(x, y, x, y - 1);
  } else {
    int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
    if (grid.canMoveTo(x + dir, y - 1, getID())) {
      grid.movePixel(x, y, x + dir, y - 1);
    } else if (grid.canMoveTo(x - dir, y - 1, getID())) {
      grid.movePixel(x, y, x - dir, y - 1);
    } else {
      if (grid.canMoveTo(x + dir, y, getID())) {
        grid.movePixel(x, y, x + dir, y);
      } else if (grid.canMoveTo(x - dir, y, getID())) {
        grid.movePixel(x, y, x - dir, y);
      }
    }
  }

  // Lifetime logic: chance to dissipate
  if (GetRandomValue(0, 100) < 5) {
    grid.setPixel(x, y, EMPTY);
  }
}

// --- FireBehavior Implementation ---
void FireBehavior::update(int x, int y, Grid &grid) const {
  GasBehavior::update(x, y, grid);

  // Fire special: flicker colors or turn to smoke
  if (GetRandomValue(0, 100) < 15) {
    grid.setPixel(x, y, (GetRandomValue(0, 1) == 0) ? STEAM : EMPTY);
  }
}
