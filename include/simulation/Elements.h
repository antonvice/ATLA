#ifndef ELEMENTS_H
#define ELEMENTS_H

#include "raylib.h"
#include <string>
#include <vector>

enum ElementID {
  EMPTY = 0,
  ROCK,
  SAND,
  WATER,
  MUD,
  FIRE,
  ICE,
  STEAM,
  LAVA,
  SNOW,
  WOOD,
  METAL,
  VOID,
  FAN,
  CLNE,
  BWOOD,
  ASH,
  COUNT
};

struct ElementProps {
  std::string name;
  Color color;
  float density;
  int dispersion; // Horizontal movement for liquids
  bool isMovable;
  bool isGas;   // Rises instead of falls
  bool isSolid; // Air field blocks or bounces off solid
  int lifetime; // For disappearing elements like fire/steam
};

class ElementBehavior {
public:
  virtual ~ElementBehavior() = default;
  virtual void update(int x, int y, class Grid &grid) const = 0;
  virtual ElementID getID() const = 0;
};

class EmptyBehavior : public ElementBehavior {
public:
  void update(int x, int y, class Grid &grid) const override {}
  ElementID getID() const override { return EMPTY; }
};

class SolidBehavior : public ElementBehavior {
public:
  void update(int x, int y, class Grid &grid) const override {}
  ElementID getID() const override { return ROCK; }
};

class MovableSolidBehavior : public ElementBehavior {
public:
  void update(int x, int y, class Grid &grid) const override;
  ElementID getID() const override { return SAND; }
};

class LiquidBehavior : public ElementBehavior {
public:
  void update(int x, int y, class Grid &grid) const override;
  ElementID getID() const override { return WATER; }
};

class GasBehavior : public ElementBehavior {
public:
  void update(int x, int y, class Grid &grid) const override;
  ElementID getID() const override { return STEAM; }
};

// Derived behaviors for specific traits
class FireBehavior : public GasBehavior {
public:
  void update(int x, int y, class Grid &grid) const override;
  ElementID getID() const override { return FIRE; }
};

extern const ElementProps PROPS[COUNT];
extern const ElementBehavior *BEHAVIORS[COUNT];

#endif // ELEMENTS_H
