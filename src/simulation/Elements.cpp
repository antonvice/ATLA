#include "simulation/Elements.h"
#include "simulation/Grid.h"
#include <iostream>

const ElementProps PROPS[COUNT] = {
    {"Air", {20, 20, 25, 255}, 0.0f, 0, false},       // EMPTY
    {"Rock", {100, 100, 105, 255}, 100.0f, 0, false}, // ROCK
    {"Sand", {230, 190, 110, 255}, 2.0f, 0, true},    // SAND
    {"Water", {40, 120, 250, 255}, 1.0f, 5, true},    // WATER
    {"Mud", {80, 50, 20, 255}, 1.5f, 0, true}         // MUD
};

// Behavior instances
static EmptyBehavior emptyBehavior;
static SolidBehavior solidBehavior;
static MovableSolidBehavior sandBehavior;
static LiquidBehavior waterBehavior;
static MudBehavior mudBehavior;

const ElementBehavior *BEHAVIORS[COUNT] = {&emptyBehavior, &solidBehavior,
                                           &sandBehavior, &waterBehavior,
                                           &mudBehavior};

// --- MovableSolidBehavior Implementation ---
void MovableSolidBehavior::update(int x, int y, Grid &grid) const {
  // Try to move down
  if (grid.canMoveTo(x, y + 1, getID())) {
    grid.movePixel(x, y, x, y + 1);
  }
  // Try diagonals
  else {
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
  // Try to move down
  if (grid.canMoveTo(x, y + 1, getID())) {
    grid.movePixel(x, y, x, y + 1);
  }
  // Try diagonals down
  else {
    int dir = (GetRandomValue(0, 1) == 0) ? -1 : 1;
    if (grid.canMoveTo(x + dir, y + 1, getID())) {
      grid.movePixel(x, y, x + dir, y + 1);
    } else if (grid.canMoveTo(x - dir, y + 1, getID())) {
      grid.movePixel(x, y, x - dir, y + 1);
    }
    // Try horizontal dispersion
    else {
      int dispersion = PROPS[getID()].dispersion;
      for (int i = 1; i <= dispersion; i++) {
        if (grid.canMoveTo(x + dir * i, y, getID())) {
          grid.movePixel(x, y, x + dir * i, y);
          break;
        } else if (grid.canMoveTo(x - dir * i, y, getID())) {
          grid.movePixel(x, y, x - dir * i, y);
          break;
        }
      }
    }
  }
}

// --- MudBehavior Implementation ---
void MudBehavior::update(int x, int y, Grid &grid) const {
  // Mud behaves like a thicker movable solid, but maybe slow?
  // For now, same as Sand but we could add specific mud logic
  MovableSolidBehavior::update(x, y, grid);
}
