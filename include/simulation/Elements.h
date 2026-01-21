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
  SMOKE,
  GUST,
  COUNT
};

struct ElementProps {
  std::string name;
  Color color;
  float density;
  int dispersion; // Horizontal movement for liquids
  bool isMovable;
  bool isGas;         // Rises instead of falls
  bool isSolid;       // Air field blocks or bounces off solid
  int lifetime;       // For disappearing elements like fire/steam
  float conductivity; // 0.0 (insulator) to 1.0 (perfect conductor)
  float baseTemp;     // Default temperature when spawned
};

class ElementBehavior {
public:
  virtual ~ElementBehavior() = default;
  // Pass the actual ID being updated
  virtual void update(int x, int y, ElementID id, class Grid &grid) const = 0;
};

class EmptyBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, class Grid &grid) const override {}
};

class SolidBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, class Grid &grid) const override {}
};

class MovableSolidBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, class Grid &grid) const override;
};

class LiquidBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, class Grid &grid) const override;
};

class GasBehavior : public ElementBehavior {
public:
  void update(int x, int y, ElementID id, class Grid &grid) const override;
};

// Derived behaviors for specific traits
class FireBehavior : public GasBehavior {
public:
  void update(int x, int y, ElementID id, class Grid &grid) const override;
};

extern const ElementProps PROPS[COUNT];
extern const ElementBehavior *BEHAVIORS[COUNT];

#endif // ELEMENTS_H
