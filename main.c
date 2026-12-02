/*
Beginner: 9 × 9, 10 mines
Intermediate: 16 × 16, 40 mines
Expert: 30 × 16 tinklelis, 99 mines
*/
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdnoreturn.h>
#include <time.h>

#define WIDTH 1440
#define HEIGHT 900
#define SAVEFILE "gamesave.bin"

Color dark_charcoal = {38, 35, 34, 255};
Color parchment_cream = {225, 216, 196, 255};
Color royal_crimson = {124, 24, 39, 255};
Color aged_gold = {197, 155, 39, 255};
Color tarnished_steel = {112, 120, 128, 255};

typedef struct {
  int isMine;
  int isRevealed;
  int isFlagged;
  int neighboursMines;
} Tile;

typedef struct {
  int leftMargin;
  int topMargin;
  int cubeSize;
  int width;
  int height;
} GridConfig;

typedef enum { GAME_PLAYING, GAME_WON, GAME_LOST } GameState;

typedef struct {
  int horizontalTiles;
  int verticalTiles;
  int bombs;
  int firstClickIndex;
  GameState state;
} GameSaveVariables;

void saveGameToFile(const char *filename, const Tile *tiles,
                    int horizontalTiles, int verticalTiles, int bombs,
                    int firstClickIndex, GameState state) {
  if (tiles == NULL || firstClickIndex == -1 || state != GAME_PLAYING) {
    remove(filename);
    return;
  }

  FILE *fp = fopen(filename, "wb");
  if (fp == NULL) {
    return;
  }

  GameSaveVariables header;
  header.horizontalTiles = horizontalTiles;
  header.verticalTiles = verticalTiles;
  header.bombs = bombs;
  header.firstClickIndex = firstClickIndex;
  header.state = state;

  int totalCells = (int)(horizontalTiles * verticalTiles);
  if (fwrite(&header, sizeof(GameSaveVariables), 1, fp) != 1 ||
      fwrite(tiles, sizeof(Tile), totalCells, fp) != totalCells) {
    fclose(fp);
    remove(filename);
    return;
  }

  fclose(fp);
}

Tile *loadGameFromFile(const char *filename, int expectedHorizontal,
                       int expectedVertical, int expectedBombs,
                       int *firstClickIndex, GameState *state) {
  FILE *fp = fopen(filename, "rb");
  if (fp == NULL) {
    return NULL;
  }

  GameSaveVariables header;
  if (fread(&header, sizeof(GameSaveVariables), 1, fp) != 1 ||
      header.horizontalTiles != expectedHorizontal ||
      header.verticalTiles != expectedVertical ||
      header.bombs != expectedBombs || header.firstClickIndex < 0 ||
      header.state != GAME_PLAYING) {
    fclose(fp);
    return NULL;
  }

  int totalCells = (int)(header.horizontalTiles * header.verticalTiles);
  Tile *tiles = malloc(sizeof(Tile) * totalCells);
  if (tiles == NULL) {
    fclose(fp);
    return NULL;
  }

  if (fread(tiles, sizeof(Tile), totalCells, fp) != totalCells) {
    free(tiles);
    fclose(fp);
    return NULL;
  }

  fclose(fp);
  *firstClickIndex = header.firstClickIndex;
  *state = header.state;
  return tiles;
}
int isInArray(int num, int arr[], int len) {
  for (int i = 0; i < len; ++i) {
    if (arr[i] == num) {
      return 1;
    }
  }
  return 0;
}
GridConfig getGridConfig(int gridSizeX, int gridSizeY) {
  int screenWidth = GetScreenWidth();
  int screenHeight = GetScreenHeight();

  int minMargin = 50;
  int availableWidth = screenWidth - (2 * minMargin);
  int availableHeight = screenHeight - (2 * minMargin);

  // Calculate size of square
  int cubeWidth = availableWidth / gridSizeX;
  int cubeHeight = availableHeight / gridSizeY;
  int cubeSize = (cubeWidth < cubeHeight) ? cubeWidth : cubeHeight;

  // Calculate size of grid
  int totalGridWidth = cubeSize * gridSizeX;
  int totalGridHeight = cubeSize * gridSizeY;
  // Init grid struct
  GridConfig grid;
  grid.leftMargin = (screenWidth - totalGridWidth) / 2;
  grid.topMargin = 5 * (screenHeight - totalGridHeight) / 6;
  grid.cubeSize = cubeSize;
  grid.width = totalGridWidth;
  grid.height = totalGridHeight;
  return grid;
}
int *generateRandomBombsIndexessList(int horizontal, int vertical, int avoid,
                                     int quantity, int firstClickIndex) {
  int totalCells = horizontal * vertical;
  int firstX = firstClickIndex % horizontal;
  int firstY = firstClickIndex / horizontal;
  int counter = 0;
  int *indexes = malloc(sizeof(int) * quantity);
  if (indexes == NULL) {
    return NULL;
  }
  while (counter < quantity) {
    int temp = rand() % totalCells;
    int randX = temp % horizontal;
    int randY = temp / horizontal;

    if (temp != avoid && !isInArray(temp, indexes, counter)) {
      if (abs(randX - firstX) > 1 && (abs(randY - firstY) > 1)) {
        indexes[counter] = temp;
        ++counter;
      }
    }
  }
  return indexes;
}
int countMinesAroundTile(Tile *tiles, int x, int y, int gridsizex,
                         int gridsizey) {
  int minesAround = 0;
  for (int dx = -1; dx <= 1; ++dx) {
    for (int dy = -1; dy <= 1; ++dy) {
      if (dx == 0 && dy == 0)
        continue;
      int actualX = x + dx;
      int actualY = y + dy;
      if (actualX < gridsizex && actualY < gridsizey && actualX >= 0 &&
          actualY >= 0) {
        int index = gridsizex * actualY + actualX;
        if (tiles[index].isMine) {
          ++minesAround;
        }
      }
    }
  }
  return minesAround;
}
void placeMines(Tile *tiles, int horizontal, int vertical, int firstClickIndex,
                int bombs) {

  int *bombIndexes = generateRandomBombsIndexessList(
      horizontal, vertical, firstClickIndex, bombs, firstClickIndex);
  if (bombIndexes != NULL) {
    for (int i = 0; i < bombs; ++i) {
      tiles[bombIndexes[i]].isMine = 1;
    }
    free(bombIndexes);
  }
}
Tile *initEmptyTiles(int totalCells) {
  Tile *tiles = malloc(sizeof(Tile) * totalCells);
  if (tiles == NULL) {
    return NULL;
  }
  for (int i = 0; i < totalCells; ++i) {
    tiles[i].isMine = 0;
    tiles[i].isFlagged = 0;
    tiles[i].isRevealed = 0;
    tiles[i].neighboursMines = 0;
  }
  return tiles;
}
Tile *generateTilesStructList(int horizontal, int vertical, int bombs,
                              int firstClickIndex) {
  // generate empty Tile type list
  Tile *tiles = initEmptyTiles(horizontal * vertical);
  // place mines at random indexes
  tiles[firstClickIndex].neighboursMines = 0;
  placeMines(tiles, horizontal, vertical, firstClickIndex, bombs);
  // count neighbours
  for (int y = 0; y < vertical; ++y) {
    for (int x = 0; x < horizontal; ++x) {
      int index = y * horizontal + x;
      if (!tiles[index].isMine) {
        tiles[index].neighboursMines =
            countMinesAroundTile(tiles, x, y, horizontal, vertical);
      }
    }
  }
  // tiles[firstClickIndex].isRevealed = 1;
  return tiles;
}
void drawWindow() {
  SetConfigFlags(FLAG_WINDOW_HIGHDPI);
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(WIDTH, HEIGHT, "Minesweeper by Matas Janavičius");
  SetTargetFPS(60);
  // SetWindowSize(width * 4 / 5, height * 4 / 5);
  // SetWindowPosition(width / 10, height / 10); //(x - 4/5x) / 2 = x / 10
}
void drawMinesweeperGrid(int gridSizex, int gridSizey) {
  GridConfig cfg = getGridConfig(gridSizex, gridSizey);
  int i = 0;
  for (int y = 0; y < gridSizey; ++y) {
    for (int x = 0; x < gridSizex; ++x) {
      int hor = x * cfg.cubeSize;
      int ver = y * cfg.cubeSize;
      DrawRectangleLines(cfg.leftMargin + hor, cfg.topMargin + ver,
                         cfg.cubeSize, cfg.cubeSize, BLACK);
    }
  }
}
void drawTiles(Tile *tiles, int gridSizex, int gridSizey, int bombs,
               Texture2D flagTex) {
  GridConfig cfg = getGridConfig(gridSizex, gridSizey);
  int i = 0;

  if (tiles == NULL) {
    return;
  }

  for (int y = 0; y < gridSizey; ++y) {
    for (int x = 0; x < gridSizex; ++x) {
      int hor = x * cfg.cubeSize;
      int ver = y * cfg.cubeSize;
      int posX = cfg.leftMargin + hor;
      int posY = cfg.topMargin + ver;
      int fontSize = cfg.cubeSize / 2;
      // Draw flag
      if (tiles[i].isFlagged) {
        DrawRectangle(posX, posY, cfg.cubeSize, cfg.cubeSize, DARKGRAY);
        DrawRectangleLines(posX, posY, cfg.cubeSize, cfg.cubeSize, BLACK);

        float pad =
            cfg.cubeSize * 0.15f; // <--- ADDED: 15% padding inside the tile
        Rectangle src = {0.0f, 0.0f, (float)flagTex.width,
                         (float)flagTex.height}; // <--- ADDED: full image
        Rectangle dst = {posX + pad, posY + pad, cfg.cubeSize - pad * 2,
                         cfg.cubeSize - pad * 2}; // <--- ADDED: scaled to tile
        DrawTexturePro(flagTex, src, dst, (Vector2){0, 0}, 0.0f,
                       WHITE); // <--- ADDED: WHITE keeps original image colors
      }
      // Draw bomb
      if (tiles[i].isRevealed && tiles[i].isMine) {
        const char *txt = "BOMB";
        int textWidth = MeasureText(txt, fontSize / 2);
        DrawRectangle(cfg.leftMargin + hor, cfg.topMargin + ver, cfg.cubeSize,
                      cfg.cubeSize, DARKGRAY);

        DrawRectangleLines(cfg.leftMargin + hor, cfg.topMargin + ver,
                           cfg.cubeSize, cfg.cubeSize, BLACK);
        DrawText(txt, posX + (cfg.cubeSize - textWidth) / 2,
                 posY + (cfg.cubeSize - fontSize / 2) / 2, fontSize / 2, BLACK);
      }
      // Draw revealed tiles(numbers)
      if (tiles[i].isRevealed && tiles[i].neighboursMines > 0) {
        const char *txt = TextFormat("%d", tiles[i].neighboursMines);
        int textWidth = MeasureText(txt, fontSize);
        DrawRectangle(cfg.leftMargin + hor, cfg.topMargin + ver, cfg.cubeSize,
                      cfg.cubeSize, DARKGRAY);

        DrawRectangleLines(cfg.leftMargin + hor, cfg.topMargin + ver,
                           cfg.cubeSize, cfg.cubeSize, BLACK);
        DrawText(txt, posX + (cfg.cubeSize - textWidth) / 2,
                 posY + (cfg.cubeSize - fontSize) / 2, fontSize, BLACK);
      }
      // Draw revealed "0" tiles
      if (tiles[i].isRevealed && tiles[i].neighboursMines == 0 &&
          tiles[i].isMine == 0 && tiles[i].isFlagged == 0) {

        DrawRectangle(cfg.leftMargin + hor, cfg.topMargin + ver, cfg.cubeSize,
                      cfg.cubeSize, DARKGRAY);
        DrawRectangleLines(cfg.leftMargin + hor, cfg.topMargin + ver,
                           cfg.cubeSize, cfg.cubeSize, BLACK);
      }
      ++i;
    }
  }
}
int mouseClickToIndex(Vector2 click, int gridSizex, int gridSizey) {
  int x = click.x;
  int y = click.y;
  GridConfig cfg = getGridConfig(gridSizex, gridSizey);

  if (x < cfg.leftMargin || x > cfg.width + cfg.leftMargin ||
      y < cfg.topMargin || y > cfg.topMargin + cfg.height) {
    return -1;
  }
  x = (int)(x - cfg.leftMargin) / cfg.cubeSize;
  y = (int)(y - cfg.topMargin) / cfg.cubeSize;
  return ((y * gridSizex) + x);
}
void revealEmptyTiles(Tile *tiles, int x, int y, int gridSizex, int gridSizey) {
  int index = (y * gridSizex) + x;
  if (x < 0 || x >= gridSizex || y < 0 || y >= gridSizey) {
    return;
  }

  if (tiles[index].isRevealed || tiles[index].isFlagged) {
    return;
  }
  tiles[index].isRevealed = 1;
  if (tiles[index].neighboursMines > 0) {
    return;
  }
  for (int dy = -1; dy <= 1; ++dy) {
    for (int dx = -1; dx <= 1; ++dx) {
      if (dx == 0 && dy == 0)
        continue;
      revealEmptyTiles(tiles, x + dx, y + dy, gridSizex, gridSizey);
    }
  }
}
int countTilesCompleted(Tile *tiles, int gridSizex, int gridSizey) {
  if (tiles == NULL) {
    return 0;
  }
  int tilesCompleted = 0;
  for (int i = 0; i < gridSizex * gridSizey; ++i) {
    if (tiles[i].isRevealed == 1 && tiles[i].isMine == 0) {
      ++tilesCompleted;
    }
  }
  return tilesCompleted;
}
// void triggerGameLoss(Tile *tiles, int gridSizex, int gridSizey) {}
Tile *HandleInput(int *firstClickIndex, Tile *tiles, int horizontalTiles,
                  int verticalTiles, int bombs, int tilesLeft,
                  GameState *state) {

  if (*state != GAME_PLAYING) {
    return tiles;
  }
  Vector2 click;
  if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {

    click = GetMousePosition();
    int clickIndex = mouseClickToIndex(click, horizontalTiles, verticalTiles);
    // checks if not out of bounds
    if (clickIndex != -1) {

      if (*firstClickIndex == -1) {
        // handle first click
        *firstClickIndex = clickIndex;
        tiles = generateTilesStructList(horizontalTiles, verticalTiles, bombs,
                                        *firstClickIndex);
        if (tiles != NULL) {
          int tempX = clickIndex % horizontalTiles;
          int tempY = clickIndex / horizontalTiles;
          revealEmptyTiles(tiles, tempX, tempY, horizontalTiles, verticalTiles);
        }
      } else {
        // Handle subsequent clicks
        if (tiles[clickIndex].neighboursMines == 0 &&
            tiles[clickIndex].isMine == 0) {
          int clickX = clickIndex % horizontalTiles;
          int clickY = clickIndex / horizontalTiles;
          revealEmptyTiles(tiles, clickX, clickY, horizontalTiles,
                           verticalTiles);
        } else if (tiles[clickIndex].isRevealed != 1) {
          tiles[clickIndex].isRevealed = 1;
          if (tiles[clickIndex].isMine == 1) {
            *state = GAME_LOST;
          }
        }
      }
    }
    if (*state == GAME_PLAYING && tiles != NULL &&
        countTilesCompleted(tiles, horizontalTiles, verticalTiles) >=
            tilesLeft) {
      *state = GAME_WON;
    }
  }
  if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) && *firstClickIndex != -1) {
    click = GetMousePosition();
    int clickIndex = mouseClickToIndex(click, horizontalTiles, verticalTiles);
    if (clickIndex != -1 && tiles[clickIndex].isRevealed == 0) {
      tiles[clickIndex].isFlagged = !tiles[clickIndex].isFlagged;
    }
  }
  return tiles;
}

void triggerGameState(GameState *state, Tile **tiles, int *firstClickIndex,
                      int gridSizex, int gridSizey) {
  if (state == NULL) {
    return;
  }
  switch (*state) {
  case GAME_PLAYING:
    break;
  case GAME_LOST:
    // Reveal all tiles
    if (tiles != NULL && *tiles != NULL) {
      for (int i = 0; i < gridSizex * gridSizey; ++i) {
        (*tiles)[i].isRevealed = 1;
      }
    }
    if (IsKeyPressed(KEY_R)) {
      if (*tiles != NULL) {
        free(*tiles);
        *tiles = NULL;
      }
      if (firstClickIndex != NULL) {
        *firstClickIndex = -1;
      }
      *state = GAME_PLAYING;
      remove(SAVEFILE);
    }
    break;
  case GAME_WON:
    if (tiles != NULL && *tiles != NULL) {
      for (int i = 0; i < gridSizex * gridSizey; ++i) {
        (*tiles)[i].isRevealed = 1;
      }
    }
    if (IsKeyPressed(KEY_R)) {
      if (*tiles != NULL) {
        free(*tiles);
        *tiles = NULL;
      }
      if (firstClickIndex != NULL) {
        *firstClickIndex = -1;
      }
      *state = GAME_PLAYING;
      remove(SAVEFILE);
    }
    return;
  }
}
void drawGameState(GameState state, int gridSizex, int gridSizey) {
  if (state == GAME_PLAYING) {
    return;
  }

  GridConfig cfg = getGridConfig(gridSizex, gridSizey);
  const char *message = (state == GAME_WON) ? "You won!" : "You lost :(";
  Color textColor = (state == GAME_WON) ? aged_gold : royal_crimson;

  // Scale font to fit comfortably inside the top margin above the grid
  int fontSize = cfg.topMargin / 2;
  if (fontSize < 20)
    fontSize = 20;
  if (fontSize > 44)
    fontSize = 44;

  int textWidth = MeasureText(message, fontSize);
  int posX = (GetScreenWidth() - textWidth) / 2;
  int posY = (cfg.topMargin - fontSize) / 2;
  if (posY < 10)
    posY = 10;

  DrawText(message, posX, posY, fontSize, textColor);

  const char *hint = "Press R to restart";
  int hintSize = fontSize / 2;
  if (hintSize < 14)
    hintSize = 14;
  int hintWidth = MeasureText(hint, hintSize);
  int hintX = (GetScreenWidth() - hintWidth) / 2;
  int hintY = posY + fontSize + 4;

  if (hintY + hintSize < cfg.topMargin) {
    DrawText(hint, hintX, hintY, hintSize, parchment_cream);
  }
}

void MinesweeperGame(int horizontalTiles, int verticalTiles, int bombs) {
  int firstClickIndex = -1;
  int tilesLeft = horizontalTiles * verticalTiles - bombs;
  GameState state = GAME_PLAYING;
  Tile *tiles = loadGameFromFile(SAVEFILE, horizontalTiles, verticalTiles,
                                 bombs, &firstClickIndex, &state);

  // Load textures
  Texture2D FlagTex = LoadTexture("Assets/flag.png");
  while (!WindowShouldClose()) {
    tiles = HandleInput(&firstClickIndex, tiles, horizontalTiles, verticalTiles,
                        bombs, tilesLeft, &state);
    triggerGameState(&state, &tiles, &firstClickIndex, horizontalTiles,
                     verticalTiles);
    BeginDrawing();
    ClearBackground(WHITE);
    drawMinesweeperGrid(horizontalTiles, verticalTiles);
    drawTiles(tiles, horizontalTiles, verticalTiles, bombs, FlagTex);
    drawGameState(state, horizontalTiles, verticalTiles);
    EndDrawing();
  }
  saveGameToFile(SAVEFILE, tiles, horizontalTiles, verticalTiles, bombs,
                 firstClickIndex, state);
  // Free memory
  free(tiles);
  UnloadTexture(FlagTex);
}
int main() {
  srand(time(NULL));
  drawWindow();
  MinesweeperGame(9, 9, 10);
  CloseWindow();
  return 0;
}
