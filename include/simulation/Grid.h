#ifndef GRID_H
#define GRID_H

#include "Elements.h"
#include <atomic>
#include <mutex>
#include <vector>

// Optimization Constants
const int CHUNK_SIZE = 16;

struct Chunk {
  bool active = true;      // Should this chunk be updated?
  bool nextActive = false; // State for the next frame
  int movingBits = 0;      // Optional: sub-chunk activity
};

class Grid {
public:
  int width, height;
  int chunkWidth, chunkHeight;

  std::vector<ElementID> cells;
  std::vector<uint8_t> updated; // Use uint8_t for faster clearing
  std::vector<Chunk> chunks;

  Grid(int w, int h);

  void update();
  void clear();
  void setPixel(int x, int y, ElementID id);
  ElementID getPixel(int x, int y) const;
  bool isEmpty(int x, int y) const;
  bool canMoveTo(int x, int y, ElementID myId) const;
  void movePixel(int x1, int y1, int x2, int y2);

  void handleReactions(int x, int y);

  // Performance Helpers
  void wakeChunk(int x, int y);
  void wakeNeighbors(int x, int y);

private:
  int getIndex(int x, int y) const;
  void updateChunk(int cx, int cy);
  void updateCell(int x, int y);
};

#endif // GRID_H
