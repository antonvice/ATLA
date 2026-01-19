#include "entities/Player.h"
#include "abilities/ElementAbilities.h"

void Character::setAffinity(BenderClass cls) {
  affinity = cls;
  switch (cls) {
  case BenderClass::FIRE:
    ability = std::make_unique<FireBending>();
    break;
  case BenderClass::AIR:
    ability = std::make_unique<AirBending>();
    break;
  case BenderClass::EARTH:
    ability = std::make_unique<EarthBending>();
    break;
  case BenderClass::WATER:
    ability = std::make_unique<WaterBending>();
    break;
  }
}
