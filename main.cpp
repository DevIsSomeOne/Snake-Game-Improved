#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <iostream>
#include <raylib.h>
#include <raymath.h>
#include <string>
#include <vector>
#include "debug_window.h"

using namespace std;

Color backgroundColor = {11, 11, 15, 255};
Color gridColor = {20, 21, 28, 255};
Color snakeHeadColor = {0, 255, 136, 255}; // Radiant Electric Green
Color snakeTailColor = {0, 80, 115, 255};  // Deep Smooth Teal
Color foodColor = {255, 38, 100, 255};
Color shadowColor = {0, 0, 0, 130};

Color goldColor = {255, 190, 0, 255}; // Deep Premium Metallic Gold
Color goldSnakeColor = {255, 220, 80,
                        255}; // High-Intensity Radiant Gold for Snake

Color purpleColor = {180, 50, 255, 255};       // Radiant Cyber Purple
Color purpleSnakeColor = {210, 100, 255, 255}; // High-Intensity Purple Accent

Color cyanColor = {0, 225, 255, 255}; // Radiant Cyber Cyan

Color greedColor = {0, 230, 115, 255}; // Radiant Emerald Green

Color mintColor = {15, 60, 200, 255};   // Radiant Dark Blue
Color pinkColor = {255, 70, 160, 255};  // Radiant Cyber Pink
Color orangeColor = {255, 120, 0, 255}; // Radiant Orange
Color crimsonColor = {205, 16, 54, 255}; // Evil Crimson Core
Color bossCoreColor = {255, 180, 120, 255};
Color bossLaserColor = {255, 120, 120, 255};

Color obstacleColor = {70, 85, 105, 255}; // High-Tech Steel Slate Blue

int cellSize = 25;
int cellCount = 20;
int offset = 65;

double lastUpdateTime = 0;

struct Particle {
  Vector2 position;
  Vector2 velocity;
  Color color;
  float radius;
  float maxLife;
  float lifeTime;
};

struct ScorePopup {
  Vector2 pixelPos;
  float alpha;
  float speedY;
  int points;
};

struct BossBullet {
  Vector2 position;
  Vector2 velocity;
  float radius;
};

struct ScoreEntry {
  string name = "---";
  int score = 0;
};
vector<ScoreEntry> leaderboard;
const char *leaderboardFile = "leaderboard.txt";

void LoadLeaderboard() {
  leaderboard.clear();
  ifstream file(leaderboardFile);
  if (file.is_open()) {
    string name;
    int score;
    while (file >> name >> score) {
      ScoreEntry entry;
      entry.name = name;
      entry.score = score;
      leaderboard.push_back(entry);
    }
    file.close();
  }

  sort(leaderboard.begin(), leaderboard.end(),
       [](const ScoreEntry &a, const ScoreEntry &b) {
         return a.score > b.score;
       });

  if (leaderboard.size() > 3)
    leaderboard.resize(3);
  while (leaderboard.size() < 3) {
    leaderboard.push_back({"---", 0});
  }
}

void SaveLeaderboard() {
  ofstream file(leaderboardFile);
  if (file.is_open()) {
    for (int i = 0; i < 3 && i < (int)leaderboard.size(); i++) {
      string safeName = leaderboard[i].name;
      replace(safeName.begin(), safeName.end(), ' ', '_');
      if (safeName.empty())
        safeName = "---";

      file << safeName << " " << leaderboard[i].score << "\n";
    }
    file.close();
  }
}

bool QualifiesForLeaderboard(int score) {
  if (score <= 0)
    return false;
  for (int i = 0; i < 3; i++) {
    if (score > leaderboard[i].score)
      return true;
  }
  return false;
}
 

void InsertLeaderboardScore(string nameStr, int score) {
  ScoreEntry newEntry;
  newEntry.name = nameStr;
  newEntry.score = score;

  leaderboard.push_back(newEntry);

  sort(leaderboard.begin(), leaderboard.end(),
       [](const ScoreEntry &a, const ScoreEntry &b) {
         return a.score > b.score;
       });

  if (leaderboard.size() > 3) {
    leaderboard.resize(3);
  }
  SaveLeaderboard();
}

Sound eatSound;
Sound dieSound;
Sound goldSound;
Sound dimensionSound;

void SynthesizeGameSounds() {
  Wave eatWave = {0};
  eatWave.frameCount = 44100 * 0.08f;
  eatWave.sampleRate = 44100;
  eatWave.sampleSize = 16;
  eatWave.channels = 1;
  eatWave.data = MemAlloc(eatWave.frameCount * sizeof(short));

  short *eatSamples = (short *)eatWave.data;
  for (int i = 0; i < eatWave.frameCount; i++) {
    float t = (float)i / eatWave.sampleRate;
    float env = 1.0f - ((float)i / eatWave.frameCount);
    eatSamples[i] = (short)(25000.0f * sinf(2.0f * PI * 880.0f * t) * env);
  }
  eatSound = LoadSoundFromWave(eatWave);
  MemFree(eatWave.data);

  Wave goldWave = {0};
  goldWave.frameCount = 44100 * 0.22f;
  goldWave.sampleRate = 44100;
  goldWave.sampleSize = 16;
  goldWave.channels = 1;
  goldWave.data = MemAlloc(goldWave.frameCount * sizeof(short));

  short *goldSamples = (short *)goldWave.data;
  for (int i = 0; i < goldWave.frameCount; i++) {
    float t = (float)i / goldWave.sampleRate;
    float env = 1.0f - ((float)i / goldWave.frameCount);
    float freq = (t < 0.07f) ? 1100.0f : 1650.0f;
    goldSamples[i] = (short)(22000.0f * sinf(2.0f * PI * freq * t) * env);
  }
  goldSound = LoadSoundFromWave(goldWave);
  MemFree(goldWave.data);

  Wave dimWave = {0};
  dimWave.frameCount = 44100 * 0.45f;
  dimWave.sampleRate = 44100;
  dimWave.sampleSize = 16;
  dimWave.channels = 1;
  dimWave.data = MemAlloc(dimWave.frameCount * sizeof(short));

  short *dimSamples = (short *)dimWave.data;
  for (int i = 0; i < dimWave.frameCount; i++) {
    float t = (float)i / dimWave.sampleRate;
    float progress = (float)i / dimWave.frameCount;
    float env = (progress < 0.1f) ? (progress / 0.1f) : (1.0f - progress);

    float currentFreq = 200.0f + 1200.0f * (progress * progress) +
                        sinf(2.0f * PI * 45.0f * t) * 60.0f;
    dimSamples[i] = (short)(24000.0f * sinf(2.0f * PI * currentFreq * t) * env);
  }
  dimensionSound = LoadSoundFromWave(dimWave);
  MemFree(dimWave.data);

  Wave dieWave = {0};
  dieWave.frameCount = 44100 * 0.35f;
  dieWave.sampleRate = 44100;
  dieWave.sampleSize = 16;
  dieWave.channels = 1;
  dieWave.data = MemAlloc(dieWave.frameCount * sizeof(short));

  short *dieSamples = (short *)dieWave.data;
  for (int i = 0; i < dieWave.frameCount; i++) {
    float t = (float)i / dieWave.sampleRate;
    float env = 1.0f - ((float)i / dieWave.frameCount);
    float waveValue = sinf(2.0f * PI * 130.0f * t) +
                      (sinf(2.0f * PI * 65.0f * t) > 0 ? 0.3f : -0.3f);
    dieSamples[i] = (short)(20000.0f * waveValue * env);
  }
  dieSound = LoadSoundFromWave(dieWave);
  MemFree(dieWave.data);
}

bool ElementInDeque(Vector2 element, const deque<Vector2> &deq) {
  for (unsigned int i = 0; i < deq.size(); i++) {
    if (fabs(deq[i].x - element.x) < 0.5f && fabs(deq[i].y - element.y) < 0.5f)
      return true;
  }
  return false;
}

bool ElementInVector(Vector2 element, const vector<Vector2> &vec) {
  for (const auto &item : vec) {
    if (fabs(item.x - element.x) < 0.5f && fabs(item.y - element.y) < 0.5f)
      return true;
  }
  return false;
}

class Snake {
public:
  deque<Vector2> body = {Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9}};
  deque<Vector2> previousBody = {Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9}};
  Vector2 direction = {1, 0};
  bool addSegment = false;

  void Draw(float fraction, bool hasLuckEffect, bool hasPurpleEffect,
            bool hasMagnetEffect, bool hasHalfWidthEffect,
            bool inTunnelDimension, float cameraX) {
    if (fraction > 1.0f)
      fraction = 1.0f;
    int bodySize = body.size();
    if (bodySize == 0)
      return;

    Vector2 *visualPoints = new Vector2[bodySize];

    for (int i = 0; i < bodySize; i++) {
      Vector2 currentPos = body[i];
      Vector2 prevPos =
          (i < (int)previousBody.size()) ? previousBody[i] : body[i];

      if (Vector2Distance(currentPos, prevPos) > 1.5f)
        prevPos = currentPos;

      Vector2 interpGridPos = Vector2Lerp(prevPos, currentPos, fraction);
      visualPoints[i] = {
          offset + (interpGridPos.x - cameraX) * cellSize + (cellSize / 2.0f),
          offset + interpGridPos.y * cellSize + (cellSize / 2.0f)};
    }

    if (hasMagnetEffect) {
      DrawCircleLinesV(visualPoints[0], 3.0f * cellSize,
                       ColorAlpha(cyanColor, 0.35f));
      DrawCircleV(visualPoints[0], 3.0f * cellSize,
                  ColorAlpha(cyanColor, 0.04f));
    }

    float baseWidth =
        hasHalfWidthEffect ? (cellSize * 0.5f) : (cellSize - 1.0f);
    float radius = baseWidth / 2.0f;

    for (int i = 0; i < bodySize - 1; i++) {
      Vector2 shadowStart = Vector2Add(visualPoints[i], Vector2{2, 3});
      Vector2 shadowEnd = Vector2Add(visualPoints[i + 1], Vector2{2, 3});
      DrawLineEx(shadowStart, shadowEnd, baseWidth, shadowColor);
    }
    DrawCircleV(Vector2Add(visualPoints[bodySize - 1], Vector2{2, 3}), radius,
                shadowColor);

    float shine = (sinf(GetTime() * 14.0f) + 1.0f) / 2.0f;

    for (int i = 0; i < bodySize - 1; i++) {
      float t1 = (float)i / (float)bodySize;
      Color c1 = {(unsigned char)(snakeHeadColor.r +
                                  t1 * (snakeTailColor.r - snakeHeadColor.r)),
                  (unsigned char)(snakeHeadColor.g +
                                  t1 * (snakeTailColor.g - snakeHeadColor.g)),
                  (unsigned char)(snakeHeadColor.b +
                                  t1 * (snakeTailColor.b - snakeHeadColor.b)),
                  255};

      if (inTunnelDimension) {
        float hue = fmodf(GetTime() * 75.0f + t1 * 120.0f, 360.0f);
        c1 = ColorFromHSV(hue, 0.95f, 1.0f);
      } else if (hasPurpleEffect) {
        float blendAlpha = 0.5f + 0.4f * shine;
        c1 = ColorAlphaBlend(c1, ColorAlpha(purpleSnakeColor, blendAlpha),
                             WHITE);
      } else if (hasLuckEffect) {
        float blendAlpha = 0.5f + 0.4f * shine;
        c1 = ColorAlphaBlend(c1, ColorAlpha(goldSnakeColor, blendAlpha), WHITE);
      }

      DrawLineEx(visualPoints[i], visualPoints[i + 1], baseWidth, c1);
      DrawCircleV(visualPoints[i], radius, c1);
    }

    if (bodySize > 1) {
      float tailT = (float)(bodySize - 1) / (float)bodySize;
      Color tailColor = {
          (unsigned char)(snakeHeadColor.r +
                          tailT * (snakeTailColor.r - snakeHeadColor.r)),
          (unsigned char)(snakeHeadColor.g +
                          tailT * (snakeTailColor.g - snakeHeadColor.g)),
          (unsigned char)(snakeHeadColor.b +
                          tailT * (snakeTailColor.b - snakeHeadColor.b)),
          255};

      if (inTunnelDimension) {
        float hue = fmodf(GetTime() * 70.0f + tailT * 140.0f, 360.0f);
        tailColor = ColorFromHSV(hue, 0.95f, 1.0f);
      } else if (hasPurpleEffect) {
        float blendAlpha = 0.5f + 0.4f * shine;
        tailColor = ColorAlphaBlend(
            tailColor, ColorAlpha(purpleSnakeColor, blendAlpha), WHITE);
      } else if (hasLuckEffect) {
        float blendAlpha = 0.5f + 0.4f * shine;
        tailColor = ColorAlphaBlend(
            tailColor, ColorAlpha(goldSnakeColor, blendAlpha), WHITE);
      }

      Vector2 diff = Vector2Subtract(visualPoints[bodySize - 1],
                                     visualPoints[bodySize - 2]);
      float angle = atan2f(diff.y, diff.x) * RAD2DEG;

      DrawCircleV(visualPoints[bodySize - 1], radius, tailColor);
      DrawCircleSector(visualPoints[bodySize - 1], radius, angle - 90,
                       angle + 90, 16, tailColor);
    }

    Vector2 eye1, eye2;
    float forwardOffset = hasHalfWidthEffect ? 2.0f : 4.0f;
    float sideOffset = hasHalfWidthEffect ? 2.5f : 5.0f;
    float eyeRadius = hasHalfWidthEffect ? 0.75f : 1.5f;

    if (direction.x == 1) {
      eye1 = {visualPoints[0].x + forwardOffset,
              visualPoints[0].y - sideOffset};
      eye2 = {visualPoints[0].x + forwardOffset,
              visualPoints[0].y + sideOffset};
    } else if (direction.x == -1) {
      eye1 = {visualPoints[0].x - forwardOffset,
              visualPoints[0].y - sideOffset};
      eye2 = {visualPoints[0].x - forwardOffset,
              visualPoints[0].y + sideOffset};
    } else if (direction.y == 1) {
      eye1 = {visualPoints[0].x - sideOffset,
              visualPoints[0].y + forwardOffset};
      eye2 = {visualPoints[0].x + sideOffset,
              visualPoints[0].y + forwardOffset};
    } else {
      eye1 = {visualPoints[0].x - sideOffset,
              visualPoints[0].y - forwardOffset};
      eye2 = {visualPoints[0].x + sideOffset,
              visualPoints[0].y - forwardOffset};
    }
    DrawCircleV(eye1, eyeRadius, backgroundColor);
    DrawCircleV(eye2, eyeRadius, backgroundColor);

    delete[] visualPoints;
  }

  void Update() {
    previousBody = body;
    Vector2 nextHead = Vector2Add(body[0], direction);
    nextHead.x = roundf(nextHead.x);
    nextHead.y = roundf(nextHead.y);
    body.push_front(nextHead);
    if (addSegment) {
      addSegment = false;
    } else {
      body.pop_back();
    }
  }

  void Reset() {
    body = {Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9}};
    previousBody = body;
    direction = {1, 0};
  }
};

enum FoodType {
  FOOD_NORMAL,
  FOOD_GOLD,
  FOOD_PURPLE,
  FOOD_CYAN,
  FOOD_GREED,
  FOOD_DIMENSION,
  FOOD_BOSS,
  FOOD_RAINBOW,
  FOOD_MINT,
  FOOD_PINK,
  FOOD_ORANGE
};

class Food {
public:
  Vector2 position;
  FoodType type;

  Food(const deque<Vector2> &snakeBody, const vector<Vector2> &obstacles,
       bool isPurpleActive) {
    GenerateRandomPos(snakeBody, obstacles, isPurpleActive);
  }

  void Draw(float cameraX) {
    float centerX =
        offset + (position.x - cameraX) * cellSize + (cellSize / 2.0f);
    float centerY = offset + position.y * cellSize + (cellSize / 2.0f);

    float time = GetTime();
    float pulse = (sinf(time * 5.0f) + 1.0f) / 2.0f;
    float baseRadius = cellSize / 2.8f;

    if (type == FOOD_GOLD) {
      float fastPulse = (sinf(time * 10.0f) + 1.0f) / 2.0f;
      
      DrawCircle(centerX, centerY, baseRadius * 2.8f,
                 ColorAlpha(goldColor, 0.15f * fastPulse));
      DrawCircle(centerX, centerY, baseRadius + 0.5f, goldColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else if (type == FOOD_PURPLE) {
      float fastPulse = (sinf(time * 12.0f) + 1.0f) / 2.0f;
      DrawCircle(centerX, centerY, baseRadius * 3.0f,
                 ColorAlpha(purpleColor, 0.20f * fastPulse));
      DrawCircle(centerX, centerY, baseRadius + 0.8f, purpleColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else if (type == FOOD_CYAN) {
      float fastPulse = (sinf(time * 10.0f) + 1.0f) / 2.0f;
      DrawCircle(centerX, centerY, baseRadius * 2.8f,
                 ColorAlpha(cyanColor, 0.18f * fastPulse));
      DrawCircle(centerX, centerY, baseRadius + 0.5f, cyanColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else if (type == FOOD_GREED) {
      float fastPulse = (sinf(time * 15.0f) + 1.0f) / 2.0f;
      DrawCircle(centerX, centerY, baseRadius * 3.0f,
                 ColorAlpha(greedColor, 0.22f * fastPulse));
      DrawCircle(centerX, centerY, baseRadius + 0.6f, greedColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else if (type == FOOD_MINT) {
      float fastPulse = (sinf(time * 8.0f) + 1.0f) / 2.0f;
      DrawCircle(centerX, centerY, baseRadius * 2.8f,
                 ColorAlpha(mintColor, 0.16f * fastPulse));
      DrawCircle(centerX, centerY, baseRadius + 0.5f, mintColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else if (type == FOOD_PINK) {
      float fastPulse = (sinf(time * 8.0f) + 1.0f) / 2.0f;
      DrawCircle(centerX, centerY, baseRadius * 2.8f,
                 ColorAlpha(pinkColor, 0.16f * fastPulse));
      DrawCircle(centerX, centerY, baseRadius + 0.5f, pinkColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else if (type == FOOD_ORANGE) {
      float fastPulse = (sinf(time * 8.0f) + 1.0f) / 2.0f;
      DrawCircle(centerX, centerY, baseRadius * 2.8f,
                 ColorAlpha(orangeColor, 0.16f * fastPulse));
      DrawCircle(centerX, centerY, baseRadius + 0.5f, orangeColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else if (type == FOOD_DIMENSION) {
      Vector2 center = {centerX, centerY};
      float breathe = (sinf(time * 3.0f) + 1.0f) / 2.0f;
      float sparkle = (sinf(time * 18.0f) + 1.0f) / 2.0f;
      Color shimmer =
          ColorFromHSV((float)((int)(time * 200) % 360), 0.5f, 1.0f);

      DrawCircleV(center, baseRadius * 4.2f,
                  ColorAlpha(shimmer, 0.06f + 0.09f * breathe));
      DrawCircleLinesV(center, baseRadius * 2.4f,
                       ColorAlpha(WHITE, 0.30f + 0.25f * sparkle));

      float rot = time * 100.0f;
      float r = baseRadius * 1.25f;
      Vector2 pts[4];
      for (int k = 0; k < 4; k++) {
        float ang = (rot + k * 90.0f) * DEG2RAD;
        pts[k] = {centerX + cosf(ang) * r, centerY + sinf(ang) * r};
      }
      DrawTriangle(pts[0], pts[1], center, WHITE);
      DrawTriangle(pts[1], pts[2], center, ColorAlpha(WHITE, 0.8f));
      DrawTriangle(pts[2], pts[3], center, WHITE);
      DrawTriangle(pts[3], pts[0], center, ColorAlpha(WHITE, 0.8f));
      DrawCircleV(center, baseRadius * 0.34f, shimmer);
    } else if (type == FOOD_BOSS) {
      Vector2 center = {centerX, centerY};
      float breathe = (sinf(time * 4.4f) + 1.0f) / 2.0f;
      Color baseGlow = ColorAlpha(crimsonColor, 0.22f + 0.14f * breathe);
      DrawCircleV(center, baseRadius * 3.4f, baseGlow);

      float cage = baseRadius * 1.8f;
      for (int k = 0; k < 5; k++) {
        float ang = (time * 40.0f + k * 72.0f) * DEG2RAD;
        Vector2 tip = {centerX + cosf(ang) * cage, centerY + sinf(ang) * cage};
        DrawTriangle(center, tip,
                     {centerX + cosf(ang + 18.0f * DEG2RAD) * cage * 0.55f,
                      centerY + sinf(ang + 18.0f * DEG2RAD) * cage * 0.55f},
                     ColorAlpha(WHITE, 0.18f));
      }
      DrawCircleV(center, baseRadius * 1.1f, crimsonColor);
      DrawCircleV(center, baseRadius * 0.44f, bossCoreColor);
      DrawCircleLinesV(center, baseRadius * 1.4f, ColorAlpha(WHITE, 0.35f));
      DrawCircleLinesV(center, baseRadius * 0.8f, ColorAlpha(WHITE, 0.55f));
    } else if (type == FOOD_RAINBOW) {
      Color rainbowColor = ColorFromHSV(
          (float)((int)(time * 300 + position.x * 25) % 360), 0.9f, 1.0f);
      DrawCircle(centerX, centerY, baseRadius * 2.5f,
                 ColorAlpha(rainbowColor, 0.35f));
      DrawCircle(centerX, centerY, baseRadius + 0.6f, rainbowColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, WHITE);
    } else {
      DrawCircle(centerX, centerY, baseRadius * 2.5f,
                 ColorAlpha(foodColor, 0.12f * pulse));
      DrawCircle(centerX, centerY, baseRadius + (pulse * 1.0f), foodColor);
      DrawCircle(centerX, centerY, baseRadius * 0.4f, ColorAlpha(WHITE, 0.8f));
    }
  }

  Vector2 GenerateRandomCell() {
    float x = GetRandomValue(0, cellCount - 1);
    float y = GetRandomValue(0, cellCount - 1);
    return Vector2{x, y};
  }

  void GenerateRandomPos(const deque<Vector2> &snakeBody,
                         const vector<Vector2> &obstacles,
                         bool isPurpleActive) {
    position = GenerateRandomCell();
    while (ElementInDeque(position, snakeBody) ||
           ElementInVector(position, obstacles)) {
      position = GenerateRandomCell();
    }

    int roll = GetRandomValue(1, 100);

    if (isPurpleActive && roll <= 25) {
      type = FOOD_GREED;
    } else if (roll <= 4) {
      type = FOOD_DIMENSION;
    } else if (roll <= 24) {
      type = FOOD_GOLD;
    } else if (roll <= 39) {
      type = FOOD_PURPLE;
    } else if (roll <= 49) {
      type = FOOD_CYAN;
    } else if (roll <= 57) {
      type = FOOD_MINT;
    } else if (roll <= 61) {
      type = FOOD_PINK;
    } else if (roll <= 65) {
      type = FOOD_ORANGE;

    } else {
      type = FOOD_NORMAL;
    }
  }

  void ApplyMagnetPull(Vector2 headPos) {
    float distance = Vector2Distance(position, headPos);
    if (distance <= 0.05f)
      return;

    const float magnetRange = 3.0f;
    if (distance >= magnetRange)
      return;

    float pullStep = fmaxf(1.6f, distance * 0.65f);
    if (pullStep >= distance - 0.15f) {
      position = headPos;
      return;
    }

    Vector2 direction = Vector2Normalize(Vector2Subtract(headPos, position));
    position = Vector2Add(position, Vector2Scale(direction, pullStep));
  }
};

// helper: distance from point to segment (forward declaration)
float PointToSegmentDistance(Vector2 p, Vector2 a, Vector2 b);

class Game {
public:
  Snake snake = Snake();
  vector<Food> foods;
  vector<Vector2> obstacles;
  vector<Vector2> stashedObstacles;
  vector<Food> stashedFoods;
  deque<Vector2> inputQueue;
  vector<Particle> particles;
  vector<BossBullet> bossBullets;
  float bossPhaseTimer = 0.0f;
  float bossShootInterval = 0.6f;
  float bossWarningTimer = 0.0f;
  bool bossBeamActive = false;
  float bossBeamAngle = 0.0f; // degrees
  float bossIntensity = 1.0f; // ramps up difficulty
  vector<ScorePopup> popups;
  bool running = true;
  bool inTunnelDimension = false;
  bool inBossDimension = false;
  bool awaitingDimensionChoice = false;
  bool collisionEnabled = true;
  int score = 0;
  double speedInterval = 0.22;
  double preTunnelSpeedInterval = 0.22;
  int tunnelDifficulty = 1;   // 0=easy, 1=medium, 2=hard
  int tunnelTotalLength = 120; // updated per difficulty

  float luckTimer = 0.0f;
  float purpleTimer = 0.0f;
  float magnetTimer = 0.0f;
  float greedTimer = 0.0f;
  float mintTimer = 0.0f;
  float pinkTimer = 0.0f;
  float orangeTimer = 0.0f;
  float oKeyTimer = 0.0f;
  float bossShootTimer = 0.0f;
  bool bossSequenceTriggered = false;
  bool bossDefeated = false;
  float dimensionTransitionTimer = 0.0f;
  bool dimensionTransitionIsExit = false;

  Game() { Reset(); }

  bool HasLuckEffect() const { return luckTimer > 0.0f; }
  bool HasPurpleEffect() const { return purpleTimer > 0.0f; }
  bool HasGreedEffect() const { return greedTimer > 0.0f; }
  bool HasMintEffect() const { return mintTimer > 0.0f; }
  bool HasPinkEffect() const { return pinkTimer > 0.0f; }
  bool HasOrangeEffect() const { return orangeTimer > 0.0f; }
  bool HasOKeyEffect() const { return oKeyTimer > 0.0f; }
  double GetEffectiveSpeedInterval() const {
    double val = speedInterval;
    if (mintTimer > 0.0f) {
      val /= 0.60;
    }
    if (orangeTimer > 0.0f) {
      val /= 1.50; // 1.5x speed
    }
    if (oKeyTimer > 0.0f) {
      val /= 5.00; // 5x speed
    }
    return val;
  }

  void Draw(float fraction, float cameraX) {
    float t = GetTime();
    for (const auto &obs : obstacles) {
      float xPos = offset + (obs.x - cameraX) * cellSize;
      float yPos = offset + obs.y * cellSize;

      if (xPos >= offset - cellSize && xPos <= offset + cellCount * cellSize) {
        if (inTunnelDimension) {
          Vector2 c = {xPos + cellSize / 2.0f, yPos + cellSize / 2.0f};
          float r = cellSize / 2.0f - 0.5f;

          // Dynamic variables for floating effects
          float baseHue =
              fmodf(obs.x * 12.0f + obs.y * 8.0f + t * 45.0f, 360.0f);
          float pulse = (sinf(t * 5.0f + obs.x * 0.5f) + 1.0f) / 2.0f;
          float shimmer = (cosf(t * 8.0f - obs.y * 0.4f) + 1.0f) / 2.0f;

          // 1. Draw a smooth cosmic outer glow / aura
          Color auraColor = ColorFromHSV(baseHue, 0.85f, 0.9f);
          DrawCircleV(c, r * (1.3f + 0.15f * pulse),
                      ColorAlpha(auraColor, 0.04f));
          DrawCircleV(c, r * (1.1f + 0.08f * pulse),
                      ColorAlpha(auraColor, 0.08f));

          // Define crystal geometric vertices
          Vector2 top = {c.x, c.y - r};
          Vector2 right = {c.x + r * 0.82f, c.y};
          Vector2 bottom = {c.x, c.y + r};
          Vector2 left = {c.x - r * 0.82f, c.y};

          // 2. Multi-spectral split: Generate different colors for each facet
          // to mimic optical refraction
          Color colTopRight = ColorFromHSV(baseHue, 0.75f, 1.0f);
          Color colRightBot =
              ColorFromHSV(fmodf(baseHue + 45.0f, 360.0f), 0.80f, 0.95f);
          Color colBotLeft =
              ColorFromHSV(fmodf(baseHue + 90.0f, 360.0f), 0.75f, 1.0f);
          Color colLeftTop =
              ColorFromHSV(fmodf(baseHue + 135.0f, 360.0f), 0.85f, 0.90f);

          // Draw the 4 main refracting facets with specialized translucent
          // blending
          DrawTriangle(top, right, c,
                       ColorAlpha(colTopRight, 0.45f + 0.15f * shimmer));
          DrawTriangle(right, bottom, c,
                       ColorAlpha(colRightBot, 0.35f + 0.10f * shimmer));
          DrawTriangle(bottom, left, c,
                       ColorAlpha(colBotLeft, 0.50f + 0.15f * shimmer));
          DrawTriangle(left, top, c,
                       ColorAlpha(colLeftTop, 0.40f + 0.10f * shimmer));

          // 3. Glowing central core for crystal depth
          Color coreColor =
              ColorFromHSV(fmodf(baseHue + 180.0f, 360.0f), 0.4f, 1.0f);
          DrawCircleV(c, r * 0.35f, ColorAlpha(coreColor, 0.6f));
          DrawCircleV(c, r * 0.15f, ColorAlpha(WHITE, 0.8f));

          // 4. Sharp highlighted geometric facet ridges
          float wireAlpha = 0.4f + 0.2f * shimmer;
          DrawLineEx(top, right, 1.4f, ColorAlpha(WHITE, wireAlpha));
          DrawLineEx(bottom, left, 1.4f, ColorAlpha(WHITE, wireAlpha));
          DrawLineEx(right, bottom, 1.1f, ColorAlpha(WHITE, wireAlpha * 0.6f));
          DrawLineEx(left, top, 1.1f, ColorAlpha(WHITE, wireAlpha * 0.6f));

          // Core structural vectors to the center
          DrawLineEx(c, top, 1.0f, ColorAlpha(WHITE, wireAlpha * 0.4f));
          DrawLineEx(c, bottom, 1.0f, ColorAlpha(WHITE, wireAlpha * 0.4f));
          DrawLineEx(c, left, 1.0f, ColorAlpha(WHITE, wireAlpha * 0.4f));
          DrawLineEx(c, right, 1.0f, ColorAlpha(WHITE, wireAlpha * 0.4f));

          // 5. Blazing dynamic specular glint over the top facet
          if (shimmer > 0.75f) {
            float glintLen = r * 0.4f * (shimmer - 0.75f) * 4.0f;
            Vector2 glintStart = {c.x - glintLen, c.y - r * 0.3f};
            Vector2 glintEnd = {c.x + glintLen, c.y - r * 0.3f};
            DrawLineEx(glintStart, glintEnd, 1.5f,
                       ColorAlpha(WHITE, (shimmer - 0.75f) * 4.0f));
          }
        } else {
          DrawRectangleLinesEx(Rectangle{xPos + 1, yPos + 1,
                                         (float)cellSize - 2,
                                         (float)cellSize - 2},
                               1.5f, ColorAlpha(obstacleColor, 0.9f));
          DrawRectangle(xPos + 3, yPos + 3, cellSize - 6, cellSize - 6,
                        ColorAlpha(obstacleColor, 0.16f));
        }
      }
    }
    for (auto &food : foods) {
      food.Draw(cameraX);
    }
    if (inBossDimension) {
      DrawBoss(cameraX);
      DrawBossBullets(cameraX);
    }
    snake.Draw(fraction, HasLuckEffect(), HasPurpleEffect(), magnetTimer > 0.0f,
               pinkTimer > 0.0f, inTunnelDimension, cameraX);
    DrawParticles();
  }

  void UpdateTimers(float dt) {
    if (running && !awaitingDimensionChoice) {
      float effectClockDelta = HasGreedEffect() ? (dt * 0.6f) : dt;

      if (luckTimer > 0.0f) {
        luckTimer -= effectClockDelta;
        if (luckTimer < 0.0f)
          luckTimer = 0.0f;
      }
      if (purpleTimer > 0.0f) {
        purpleTimer -= effectClockDelta;
        if (purpleTimer < 0.0f) {
          purpleTimer = 0.0f;
          while (foods.size() > 1)
            foods.pop_back();
          if (HasGreedEffect())
            EndGreedEffect();
        }
      }
      if (magnetTimer > 0.0f) {
        magnetTimer -= effectClockDelta;
        if (magnetTimer < 0.0f)
          magnetTimer = 0.0f;
      }
      if (mintTimer > 0.0f) {
        mintTimer -= effectClockDelta;
        if (mintTimer < 0.0f)
          mintTimer = 0.0f;
      }
      if (pinkTimer > 0.0f) {
        pinkTimer -= effectClockDelta;
        if (pinkTimer < 0.0f)
          pinkTimer = 0.0f;
      }
      if (orangeTimer > 0.0f) {
        orangeTimer -= effectClockDelta;
        if (orangeTimer < 0.0f)
          orangeTimer = 0.0f;
      }
      if (oKeyTimer > 0.0f) {
        oKeyTimer -= effectClockDelta;
        if (oKeyTimer < 0.0f)
          oKeyTimer = 0.0f;
      }

      if (greedTimer > 0.0f) {
        greedTimer -= dt;
        if (greedTimer <= 0.0f) {
          EndGreedEffect();
        }
      }

      if (dimensionTransitionTimer > 0.0f) {
        dimensionTransitionTimer -= dt;
        if (dimensionTransitionTimer < 0.0f)
          dimensionTransitionTimer = 0.0f;
      }
    }
  }

  void ToggleCollision() {
    collisionEnabled = !collisionEnabled;
    if (!collisionEnabled) {
      CreateParticleBurst(snake.body[0], ColorAlpha(cyanColor, 0.7f));
    }
  }

  void StartGreedEffect() {
    greedTimer = 10.0f;
    stashedObstacles = obstacles;
    obstacles.clear();

    for (const auto &obsPos : stashedObstacles) {
      Food convertedFood(snake.body, obstacles, HasPurpleEffect());
      convertedFood.position = obsPos;
      convertedFood.type = FOOD_NORMAL;
      foods.push_back(convertedFood);
    }
  }

  void EndGreedEffect() {
    greedTimer = 0.0f;
    stashedObstacles.clear();

    while (foods.size() > (HasPurpleEffect() ? 3 : 1)) {
      foods.pop_back();
    }

    HandleObstacleProgression();
  }

  void EnterTunnelDimension(int difficulty = 1) {
    PlaySound(dimensionSound);
    tunnelDifficulty = difficulty;
    inTunnelDimension = true;
    awaitingDimensionChoice = false;
    dimensionTransitionTimer = 1.0f;
    dimensionTransitionIsExit = false;
    stashedObstacles = obstacles;
    stashedFoods = foods;
    preTunnelSpeedInterval = speedInterval;

    obstacles.clear();
    foods.clear();

    snake.body = {Vector2{2, 9}, Vector2{1, 9}, Vector2{0, 9}};
    snake.previousBody = snake.body;
    snake.direction = {1, 0};
    inputQueue.clear();

    if (difficulty == 0) {
      // ── EASY PATH ── a little calmer than medium with 5 rainbow rewards
      const int corridorLength = 60;
      const int rewardCount = 5;
      tunnelTotalLength = corridorLength + rewardCount;
      speedInterval = preTunnelSpeedInterval * 0.90;
      if (speedInterval < 0.12) speedInterval = 0.12;

      for (int x = 0; x < corridorLength; x++) {
        float progress = (float)x / (float)corridorLength;
        int center = 9 + (int)roundf(0.75f * sinf(x * 0.14f));
        if (center < 8) center = 8;
        if (center > 10) center = 10;
        int halfWidth = 3;
        if (progress > 0.65f) halfWidth = 2;

        for (int y = 6; y <= 12; y++) {
          int diff = y - center; if (diff < 0) diff = -diff;
          if (diff > halfWidth) obstacles.push_back({(float)x, (float)y});
        }
        for (int y = 0; y < cellCount; y++) {
          if (y < 6 || y > 12) obstacles.push_back({(float)x, (float)y});
        }
      }
      for (int x = corridorLength; x < tunnelTotalLength; x++) {
        for (int y = 0; y < cellCount; y++) {
          if (y != 9) obstacles.push_back({(float)x, (float)y});
        }
      }
      for (int x = corridorLength; x < tunnelTotalLength; x++) {
        Food rewardFruit(snake.body, obstacles, false);
        rewardFruit.position = {(float)x, 9.0f};
        rewardFruit.type = FOOD_RAINBOW;
        foods.push_back(rewardFruit);
      }

    } else if (difficulty == 1) {
      // ── MEDIUM PATH ── original corridor + 10 rainbow rewards
      const int corridorLength = 110;
      const int rewardCount = 10;
      tunnelTotalLength = corridorLength + rewardCount;
      speedInterval = preTunnelSpeedInterval * 0.75;
      if (speedInterval < 0.085) speedInterval = 0.085;

      for (int x = 0; x < corridorLength; x++) {
        float progress = (float)x / (float)corridorLength;
        int center;
        int halfWidth;

        if (x < 14) {
          center = 9;
          halfWidth = 2;
        } else if (x >= corridorLength - 6) {
          center = 9;
          halfWidth = (x < corridorLength - 3) ? 2 : 1;
        } else {
          center = 9 + (int)roundf(2.4f * sinf(x * 0.12f) +
                                   0.9f * sinf(x * 0.05f + 1.7f));
          if (center < 7) center = 7;
          if (center > 11) center = 11;

          int cyclePos = x % 9;
          int hardZoneLen = 2 + (int)(progress * 6.0f);
          bool narrow = cyclePos < hardZoneLen;
          halfWidth = narrow ? 1 : 2;

          if (progress > 0.35f && (x % 20 == 19)) halfWidth = 0;
        }

        for (int y = 6; y <= 12; y++) {
          int diff = y - center; if (diff < 0) diff = -diff;
          if (diff > halfWidth) obstacles.push_back({(float)x, (float)y});
        }
        for (int y = 0; y < cellCount; y++) {
          if (y < 6 || y > 12) obstacles.push_back({(float)x, (float)y});
        }
      }
      for (int x = corridorLength; x < tunnelTotalLength; x++) {
        for (int y = 0; y < cellCount; y++) {
          if (y != 9) obstacles.push_back({(float)x, (float)y});
        }
      }
      for (int x = corridorLength; x < tunnelTotalLength; x++) {
        Food rewardFruit(snake.body, obstacles, false);
        rewardFruit.position = {(float)x, 9.0f};
        rewardFruit.type = FOOD_RAINBOW;
        foods.push_back(rewardFruit);
      }

    } else {
      // ── HARD PATH ── far harsher than medium, with 18 rainbow rewards and a mint boost for the whole run
      const int corridorLength = 150;
      const int rewardCount = 18;
      tunnelTotalLength = corridorLength + rewardCount;
      speedInterval = preTunnelSpeedInterval * 0.64;
      if (speedInterval < 0.07) speedInterval = 0.07;
      mintTimer = 300.0f;

      for (int x = 0; x < corridorLength; x++) {
        float progress = (float)x / (float)corridorLength;
        int center;
        int halfWidth;

        if (x < 10) {
          center = 9;
          halfWidth = 2;
        } else if (x >= corridorLength - 10) {
          center = 9;
          halfWidth = 1;
        } else {
          center = 9 + (int)roundf(
              4.0f * sinf(x * 0.18f) +
              2.2f * sinf(x * 0.10f + 1.8f) +
              1.4f * sinf(x * 0.27f + 0.6f));
          if (center < 6) center = 6;
          if (center > 12) center = 12;

          int cyclePos = x % 6;
          int tightZone = 2 + (int)(progress * 4.0f);
          halfWidth = (cyclePos < tightZone) ? 1 : 2;

          if (progress > 0.25f && (x % 8 == 7)) halfWidth = 0;
          if (progress > 0.55f && (x % 5 == 4)) halfWidth = 0;
          if (progress > 0.75f && (x % 3 == 2)) halfWidth = 1;
        }

        for (int y = 6; y <= 12; y++) {
          int diff = y - center; if (diff < 0) diff = -diff;
          if (diff > halfWidth) obstacles.push_back({(float)x, (float)y});
        }
        for (int y = 0; y < cellCount; y++) {
          if (y < 6 || y > 12) obstacles.push_back({(float)x, (float)y});
        }
      }
      for (int x = corridorLength; x < tunnelTotalLength; x++) {
        for (int y = 0; y < cellCount; y++) {
          if (y != 9) obstacles.push_back({(float)x, (float)y});
        }
      }
      for (int x = corridorLength; x < tunnelTotalLength; x++) {
        Food rewardFruit(snake.body, obstacles, false);
        rewardFruit.position = {(float)x, 9.0f};
        rewardFruit.type = FOOD_RAINBOW;
        foods.push_back(rewardFruit);
      }
    }
  }

  Vector2 FindSafeSpawnCell(int preferX, int preferY, int maxRadius) {
    for (int radius = 0; radius <= maxRadius; radius++) {
      for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
          int adx = dx < 0 ? -dx : dx;
          int ady = dy < 0 ? -dy : dy;
          if (max(adx, ady) != radius)
            continue;

          int cx = preferX + dx;
          int cy = preferY + dy;
          if (cx < 2 || cx >= cellCount || cy < 0 || cy >= cellCount)
            continue;

          bool clear = true;
          for (int k = 0; k < 3; k++) {
            Vector2 cell = {(float)(cx - k), (float)cy};
            if (ElementInVector(cell, obstacles)) {
              clear = false;
              break;
            }
          }
          if (clear)
            return Vector2{(float)cx, (float)cy};
        }
      }
    }
    return Vector2{(float)(cellCount / 2), (float)(cellCount / 2)};
  }

  void ExitTunnelDimension() {
    PlaySound(dimensionSound);
    inTunnelDimension = false;
    dimensionTransitionTimer = 1.0f;
    dimensionTransitionIsExit = true;
    speedInterval = preTunnelSpeedInterval;
    obstacles = stashedObstacles;
    foods = stashedFoods;
    stashedObstacles.clear();
    stashedFoods.clear();

    Vector2 safeHead = FindSafeSpawnCell(6, 9, cellCount);
    snake.body = {safeHead, Vector2{safeHead.x - 1, safeHead.y},
                  Vector2{safeHead.x - 2, safeHead.y}};
    snake.previousBody = snake.body;
    snake.direction = {1, 0};
    inputQueue.clear();
    HandleObstacleProgression();
  }

  void EnterBossDimension() {
    PlaySound(dimensionSound);
   //inBossDimension = true;
    dimensionTransitionTimer = 1.0f;
    dimensionTransitionIsExit = false;
    stashedObstacles = obstacles;
    stashedFoods = foods;
    preTunnelSpeedInterval = speedInterval;
    bossBullets.clear();
    bossShootTimer = 0.0f;
    bossDefeated = false;
    obstacles.clear();
    foods.clear();

    snake.body = {Vector2{3, 9}, Vector2{2, 9}};
    snake.previousBody = snake.body;
    snake.direction = {1, 0};
    inputQueue.clear();
    speedInterval = preTunnelSpeedInterval * 0.95;
    if (speedInterval < 0.08) speedInterval = 0.08;

    // boss goal (30pt clean prism-like food) at far right end
    Food bossGoal(snake.body, obstacles, false);
    bossGoal.position = {18.0f, 9.0f};
    bossGoal.type = FOOD_BOSS;
    foods.push_back(bossGoal);
  }

  void ExitBossDimension() {
    PlaySound(dimensionSound);
    inBossDimension = false;
    dimensionTransitionTimer = 1.0f;
    dimensionTransitionIsExit = true;
    speedInterval = preTunnelSpeedInterval;
    obstacles = stashedObstacles;
    foods = stashedFoods;
    stashedObstacles.clear();
    stashedFoods.clear();
    bossBullets.clear();
    bossDefeated = false;

    Vector2 safeHead = FindSafeSpawnCell(6, 9, cellCount);
    snake.body = {safeHead, Vector2{safeHead.x - 1, safeHead.y}};
    snake.previousBody = snake.body;
    snake.direction = {1, 0};
    inputQueue.clear();
    HandleObstacleProgression();
  }

  void Update(float dt, float camX) {
    UpdateParticles();
    UpdatePopups(dt);

    if (running) {
      if (!inputQueue.empty()) {
        snake.direction = inputQueue.front();
        inputQueue.pop_front();
      }

      snake.Update();

      if (inBossDimension) {
        UpdateBossBullets(dt);
      }

      if (magnetTimer > 0.0f && !inTunnelDimension && !inBossDimension) {
        for (auto &food : foods) {
          food.ApplyMagnetPull(snake.body[0]);
        }
      }

      CheckCollisionWithFood(camX);
      CheckCollisionWithEdges();
      CheckCollisionWithTail();
      CheckCollisionWithObstacles();
      if (inBossDimension) {
        CheckCollisionWithBossBullets();
      }
    }
  }

  void CreateParticleBurst(Vector2 gridPos, Color color, float camX = 0.0f) {
    Vector2 screenPos = {offset + (gridPos.x - camX) * cellSize +
                             (cellSize / 2.0f),
                         offset + gridPos.y * cellSize + (cellSize / 2.0f)};

    int count = 16;
    if (color.r == goldColor.r && color.g == goldColor.g)
      count = 28;
    else if (color.r == purpleColor.r && color.b == purpleColor.b)
      count = 32;
    else if (color.r == cyanColor.r && color.g == cyanColor.g &&
             color.b == cyanColor.b)
      count = 24;
    else if (color.r == greedColor.r && color.g == greedColor.g)
      count = 30;

    for (int i = 0; i < count; i++) {
      float angle = (float)GetRandomValue(0, 360) * DEG2RAD;
      float speed = (float)GetRandomValue(30, 150) / 10.0f;
      float duration = (float)GetRandomValue(35, 85) / 100.0f;

      Particle p;
      p.position = screenPos;
      p.velocity = {cosf(angle) * speed, sinf(angle) * speed};
      p.color = color;
      p.radius = (float)GetRandomValue(12, 32) / 10.0f;
      p.maxLife = duration;
      p.lifeTime = duration;

      particles.push_back(p);
    }
  }

  void AddScorePopup(Vector2 gridPos, int points, float camX = 0.0f) {
    ScorePopup p;
    p.pixelPos = {(float)offset + (gridPos.x - camX) * cellSize,
                  (float)offset + gridPos.y * cellSize};
    p.alpha = 1.0f;
    p.speedY = -45.0f;
    p.points = points;
    popups.push_back(p);
  }

  void UpdatePopups(float dt) {
    for (auto it = popups.begin(); it != popups.end();) {
      it->pixelPos.y += it->speedY * dt;
      it->alpha -= 1.8f * dt;
      if (it->alpha <= 0.0f) {
        it = popups.erase(it);
      } else {
        ++it;
      }
    }
  }

  void DrawPopups() {
    for (const auto &p : popups) {
      Color popupCol = WHITE;
      if (p.points >= 5)
        popupCol = purpleColor;
      else if (p.points > 2)
        popupCol = goldColor;
      else if (p.points == 2)
        popupCol = purpleColor;
      DrawText(TextFormat("+%i", p.points), (int)p.pixelPos.x + 4,
               (int)p.pixelPos.y - 10, 22, ColorAlpha(popupCol, p.alpha));
    }
  }

  void UpdateParticles() {
    float dt = GetFrameTime();
    for (auto it = particles.begin(); it != particles.end();) {
      it->position = Vector2Add(it->position, it->velocity);
      it->velocity = Vector2Scale(it->velocity, 0.93f);
      it->lifeTime -= dt;

      if (it->lifeTime <= 0.0f) {
        it = particles.erase(it);
      } else {
        ++it;
      }
    }
  }

  void DrawParticles() {
    for (const auto &p : particles) {
      float alphaProgress = p.lifeTime / p.maxLife;
      DrawCircleV(p.position, p.radius,
                  ColorAlpha(p.color, alphaProgress * 0.85f));
    }
  }

  void HandleObstacleProgression() {
    if (HasGreedEffect() || inTunnelDimension)
      return;

    int desiredObstacles = score / 7;
    if (desiredObstacles > 17)
      desiredObstacles = 17;

    while ((int)obstacles.size() < desiredObstacles) {
      Vector2 candidate = {(float)GetRandomValue(0, cellCount - 1),
                           (float)GetRandomValue(0, cellCount - 1)};
      bool validLocation = true;

      if (Vector2Distance(candidate, snake.body[0]) < 5.0f) {
        validLocation = false;
      }
      if (ElementInDeque(candidate, snake.body)) {
        validLocation = false;
      }
      for (const auto &f : foods) {
        if (fabs(f.position.x - candidate.x) < 0.5f &&
            fabs(f.position.y - candidate.y) < 0.5f) {
          validLocation = false;
        }
      }
      if (ElementInVector(candidate, obstacles)) {
        validLocation = false;
      }

      if (validLocation) {
        obstacles.push_back(candidate);
      } else {
        static int safetyCounter = 0;
        if (++safetyCounter > 100) {
          safetyCounter = 0;
          break;
        }
      }
    }
  }

  void CheckCollisionWithFood(float camX) {
    Vector2 headPos = snake.body[0];

    debugInfo.totalFoodEaten++;

    for (size_t i = 0; i < foods.size(); i++) {
      if (Vector2Distance(headPos, foods[i].position) < 0.65f) {
        int gainedPoints = 1;
        FoodType eatenType = foods[i].type;
        Vector2 eatenPos = foods[i].position;

        if (eatenType == FOOD_GOLD) {
          debugInfo.goldFoodEaten++;
          PlaySound(goldSound);
          CreateParticleBurst(eatenPos, goldColor, camX);
          gainedPoints = 3;
          luckTimer = 8.0f;
        } else if (eatenType == FOOD_PURPLE) {
          debugInfo.purpleFoodEaten++;
          PlaySound(goldSound);
          CreateParticleBurst(eatenPos, purpleColor, camX);
          gainedPoints = 2;
          purpleTimer = 20.0f;
          while (foods.size() < 3) {
            foods.push_back(Food(snake.body, obstacles, true));
          }
        } else if (eatenType == FOOD_CYAN) {
          debugInfo.cyanFoodEaten++;
          PlaySound(goldSound);
          CreateParticleBurst(eatenPos, cyanColor, camX);
          gainedPoints = 2;
          magnetTimer = 12.0f;
        } else if (eatenType == FOOD_GREED) {
          debugInfo.greedFoodEaten++;
          PlaySound(goldSound);
          CreateParticleBurst(eatenPos, greedColor, camX);
          gainedPoints = 2;
          StartGreedEffect();
        } else if (eatenType == FOOD_MINT) {
          debugInfo.mintFoodEaten++;
          PlaySound(goldSound);
          CreateParticleBurst(eatenPos, mintColor, camX);
          gainedPoints = 2;
          mintTimer = 20.0f;
        } else if (eatenType == FOOD_PINK) {
          debugInfo.pinkFoodEaten++;
          PlaySound(goldSound);
          CreateParticleBurst(eatenPos, pinkColor, camX);
          gainedPoints = 2;
          pinkTimer = 20.0f;
        } else if (eatenType == FOOD_ORANGE) {
          debugInfo.orangeFoodEaten++;
          PlaySound(goldSound);
          CreateParticleBurst(eatenPos, orangeColor, camX);
          gainedPoints = 2;
          orangeTimer = 20.0f;
        } else if (eatenType == FOOD_DIMENSION) {
          debugInfo.dimensionFoodEaten++;
          CreateParticleBurst(eatenPos, WHITE, camX);

          foods.erase(foods.begin() + i);
          if (foods.empty()) {
            foods.push_back(Food(snake.body, obstacles, HasPurpleEffect()));
          }

          awaitingDimensionChoice = true;
          running = true;
          return;
        } else if (eatenType == FOOD_BOSS) {
          debugInfo.bossFoodEaten++;
          if (inBossDimension) {
            CreateParticleBurst(eatenPos, bossCoreColor, camX);
            gainedPoints = 30;
            score += gainedPoints;
            AddScorePopup(eatenPos, gainedPoints, camX);
            PlaySound(goldSound);
            bossDefeated = true;
            ExitBossDimension();
            return;
          } else {
            debugInfo.normalFoodEaten++;
            CreateParticleBurst(eatenPos, crimsonColor, camX);
            gainedPoints = 1;
          }
        } else if (eatenType == FOOD_RAINBOW) {
          PlaySound(goldSound);
          Color rc =
              ColorFromHSV((float)(((int)(GetTime() * 120)) % 360), 1.0f, 1.0f);
          CreateParticleBurst(eatenPos, rc, camX);
          gainedPoints = 5;
        } else {
          PlaySound(eatSound);
          CreateParticleBurst(eatenPos, foodColor, camX);
        }

        if (HasLuckEffect() && eatenType != FOOD_GOLD &&
            eatenType != FOOD_RAINBOW) {
          gainedPoints *= 2;
        }

        AddScorePopup(eatenPos, gainedPoints, camX);
        score += gainedPoints;
        snake.addSegment = true;

        if (speedInterval > 0.14) {
          speedInterval -= 0.002;
        }

        if (!inBossDimension && !inTunnelDimension && score >= 100 && !bossSequenceTriggered) {
          bossSequenceTriggered = true;
         // EnterBossDimension();
          return;
        }

        HandleObstacleProgression();

        if (inTunnelDimension) {
          foods.erase(foods.begin() + i);
          i--;
          if (foods.empty()) {
            ExitTunnelDimension();
            return;
          }
        } else {
          if (HasPurpleEffect()) {
            foods[i].GenerateRandomPos(snake.body, obstacles, true);
          } else {
            if (foods.size() > 1) {
              foods.erase(foods.begin() + i);
              i--;
            } else {
              foods[i].GenerateRandomPos(snake.body, obstacles, false);
            }
          }
        }
      }
    }
  }

  void CheckCollisionWithEdges() {
    if (!collisionEnabled)
      return;

    Vector2 headPos = snake.body[0];
    if (inTunnelDimension) {
      if (headPos.x >= (float)tunnelTotalLength) {
        ExitTunnelDimension();
        return;
      }
      if (headPos.x < 0 || headPos.y >= cellCount || headPos.y < 0) {
        GameOver();
      }
    } else {
      if (headPos.x >= cellCount || headPos.x < 0 || headPos.y >= cellCount ||
          headPos.y < 0) {
        GameOver();
      }
    }
  }

  void CheckCollisionWithTail() {
    if (!collisionEnabled)
      return;

    deque<Vector2> headlessBody = snake.body;
    headlessBody.pop_front();
    if (ElementInDeque(snake.body[0], headlessBody)) {
      GameOver();
    }
  }

  void CheckCollisionWithObstacles() {
    if (!collisionEnabled)
      return;

    if (ElementInVector(snake.body[0], obstacles)) {
      GameOver();
    }
  }

  void SpawnBossBullet() {
    Vector2 bossCenter = {18.0f, 9.0f};
    float spread = 30.0f;
    float angle = (float)GetRandomValue(-40, 40) * DEG2RAD;
    BossBullet bullet;
    bullet.position = bossCenter;
    bullet.velocity = {cosf(angle) * -3.6f, sinf(angle) * 3.6f};
    bullet.radius = 0.38f;
    bossBullets.push_back(bullet);
  }

  void UpdateBossBullets(float dt) {
    // Boss fight phases and patterns
    if (bossDefeated)
      return;

    bossPhaseTimer += dt;
    // gradually ramp intensity
    bossIntensity = 1.0f + floorf(bossPhaseTimer / 18.0f) * 0.18f;

    Vector2 bossCenter = {18.0f, 9.0f};
    Vector2 head = snake.body[0];

    // Phase durations
    const float P1 = 6.0f;   // aimed steady shots
    const float P2 = 12.0f;  // spread bursts
    const float P3 = 16.0f;  // beam warning + sweep

    // default timer decrement
    bossShootTimer -= dt;

    if (bossPhaseTimer < P1) {
      // aimed shots at the snake with slight spread
      if (bossShootTimer <= 0.0f) {
        bossShootTimer = fmaxf(0.28f, bossShootInterval * (0.95f / bossIntensity));
        float angToHead = atan2f(head.y - bossCenter.y, head.x - bossCenter.x);
        float spread = DEG2RAD * (6.0f + GetRandomValue(-4, 4)) / bossIntensity;
        float a = angToHead + spread;
        BossBullet b;
        b.position = bossCenter;
        b.velocity = {cosf(a) * -3.8f * bossIntensity, sinf(a) * 3.8f * bossIntensity};
        b.radius = 0.42f;
        bossBullets.push_back(b);
      }
    } else if (bossPhaseTimer < P2) {
      // periodic fan/spread bursts
      if (bossShootTimer <= 0.0f) {
        bossShootTimer = 1.0f * fmaxf(0.7f, 1.2f / bossIntensity);
        int count = 10 + (int)(bossIntensity * 2);
        float spreadDeg = 90.0f;
        for (int i = 0; i < count; i++) {
          float ang = (180.0f - spreadDeg / 2.0f + (spreadDeg * i) / (count - 1)) * DEG2RAD;
          BossBullet b;
          b.position = bossCenter;
          float speed = 3.6f + 0.6f * bossIntensity;
          b.velocity = {cosf(ang) * -speed * (0.9f + GetRandomValue(0,20)/100.0f), sinf(ang) * speed * (0.9f + GetRandomValue(0,20)/100.0f)};
          b.radius = 0.36f + (GetRandomValue(0,10)/100.0f);
          bossBullets.push_back(b);
        }
      }
    } else if (bossPhaseTimer < P3) {
      // beam warning then sweep
      if (bossWarningTimer <= 0.0f && !bossBeamActive) {
        // start warning
        bossWarningTimer = 0.9f;
        // aim initial beam angle toward the snake
        bossBeamAngle = atan2f(head.y - bossCenter.y, head.x - bossCenter.x) * RAD2DEG;
      }

      bossWarningTimer -= dt;
      if (bossWarningTimer <= 0.0f && !bossBeamActive) {
        // activate beam for a short duration
        bossBeamActive = true;
        bossWarningTimer = 1.6f; // beam duration
      }

      if (bossBeamActive) {
        // rotate the beam while active
        bossBeamAngle += 120.0f * dt * bossIntensity;
        // slight pulse: spawn dense micro-bullets along the beam occasionally
        if (bossShootTimer <= 0.0f) {
          bossShootTimer = 0.12f;
          BossBullet b;
          float a = bossBeamAngle * DEG2RAD;
          b.position = bossCenter;
          float speed = 6.0f * bossIntensity;
          b.velocity = {cosf(a) * -speed * 0.6f, sinf(a) * speed * 0.6f};
          b.radius = 0.2f;
          bossBullets.push_back(b);
        }
        // if beam time ended, deactivate
        if (bossWarningTimer <= 0.0f) {
          bossBeamActive = false;
        }
      }
    }

    // phase reset and difficulty ramp
    if (bossPhaseTimer >= P3) {
      bossPhaseTimer = 0.0f;
      bossIntensity = fminf(3.0f, bossIntensity * 1.08f);
      bossShootInterval = fmaxf(0.18f, bossShootInterval * 0.92f);
      bossWarningTimer = 0.0f;
      bossBeamActive = false;
    }

    // update bullet positions
    for (auto it = bossBullets.begin(); it != bossBullets.end();) {
      it->position = Vector2Add(it->position, Vector2Scale(it->velocity, dt * 20.0f));
      if (it->position.x < -4.0f || it->position.x > cellCount + 4 || it->position.y < -4.0f || it->position.y > cellCount + 4) {
        it = bossBullets.erase(it);
      } else {
        ++it;
      }
    }

    // beam collision check (if active)
    if (bossBeamActive) {
      float beamDeg = bossBeamAngle * DEG2RAD;
      Vector2 a = bossCenter;
      Vector2 b = Vector2Add(bossCenter, Vector2{cosf(beamDeg) * -40.0f, sinf(beamDeg) * 40.0f});
      Vector2 headGrid = snake.body[0];
      float dist = PointToSegmentDistance(headGrid, a, b);
      if (dist < 1.0f) {
        GameOver();
      }
    }
  }

  void DrawBossBullets(float cameraX) {
    for (const auto &bullet : bossBullets) {
      float screenX = offset + (bullet.position.x - cameraX) * cellSize + cellSize / 2.0f - 0.5f;
      float screenY = offset + bullet.position.y * cellSize + cellSize / 2.0f - 0.5f;
      Color bulletColor = ColorAlpha(bossLaserColor, 0.88f);
      DrawCircleV({screenX, screenY}, bullet.radius * cellSize, bulletColor);
      DrawCircleV({screenX, screenY}, bullet.radius * cellSize * 0.45f,
                  ColorAlpha(WHITE, 0.75f));
    }
  }

  void DrawBoss(float cameraX) {
    Vector2 bossCenter = {18.0f, 9.0f};
    float x = offset + (bossCenter.x - cameraX) * cellSize + cellSize / 2.0f;
    float y = offset + bossCenter.y * cellSize + cellSize / 2.0f;
    float t = GetTime();
    float pulse = (sinf(t * 4.0f) + 1.0f) / 2.0f;
    float coreRadius = cellSize * 1.2f;
    DrawCircleV({x, y}, coreRadius * 1.45f,
                ColorAlpha(crimsonColor, 0.18f + 0.08f * pulse));
    DrawCircleV({x, y}, coreRadius * 1.15f,
                ColorAlpha(bossCoreColor, 0.22f + 0.08f * pulse));

    for (int i = 0; i < 6; i++) {
      float angle = (t * 50.0f + i * 60.0f) * DEG2RAD;
      Vector2 p1 = {x + cosf(angle) * coreRadius * 1.0f,
                    y + sinf(angle) * coreRadius * 1.0f};
      Vector2 p2 = {x + cosf(angle + 18.0f * DEG2RAD) * coreRadius * 0.55f,
                    y + sinf(angle + 18.0f * DEG2RAD) * coreRadius * 0.55f};
      DrawTriangle({x, y}, p1, p2, ColorAlpha(WHITE, 0.16f));
    }

    DrawCircleV({x, y}, coreRadius, ColorAlpha(crimsonColor, 0.95f));
    DrawCircleV({x, y}, coreRadius * 0.52f, ColorAlpha(bossCoreColor, 0.94f));
    DrawCircleV({x, y}, coreRadius * 0.24f, WHITE);

    for (int ring = 0; ring < 3; ring++) {
      float ringR = coreRadius * (1.3f + ring * 0.18f);
      DrawRing({x, y}, ringR * 0.92f, ringR, 0.0f, 360.0f, 32,
               ColorAlpha(WHITE, 0.14f - ring * 0.03f));
    }

    // Beam telegraph
    if (bossWarningTimer > 0.0f && !bossBeamActive) {
      float warn = bossWarningTimer;
      float a = bossBeamAngle * DEG2RAD;
      Vector2 p1 = {x, y};
      Vector2 p2 = {x + cosf(a) * -cellSize * 40.0f, y + sinf(a) * cellSize * 40.0f};
      DrawLineEx(p1, p2, 8.0f, ColorAlpha(crimsonColor, 0.10f + 0.18f * (warn / 1.0f)));
      DrawLineEx(p1, p2, 2.0f, ColorAlpha(WHITE, 0.25f * (warn / 1.0f)));
    }

    // Active sweeping beam
    if (bossBeamActive) {
      float a = bossBeamAngle * DEG2RAD;
      Vector2 p1 = {x, y};
      Vector2 p2 = {x + cosf(a) * -cellSize * 40.0f, y + sinf(a) * cellSize * 40.0f};
      Color col = ColorAlpha(bossLaserColor, 0.55f);
      DrawLineEx(p1, p2, 10.0f, col);
      DrawLineEx(p1, p2, 4.0f, ColorAlpha(WHITE, 0.9f));
    }
  }

  void CheckCollisionWithBossBullets() {
    Vector2 headPos = snake.body[0];
    for (const auto &bullet : bossBullets) {
      if (Vector2Distance(headPos, bullet.position) < 0.75f) {
        GameOver();
        return;
      }
    }
  }

  void GameOver() {
    PlaySound(dieSound);
    running = false;
  }

  void Reset() {
    snake.Reset();
    inputQueue.clear();
    particles.clear();
    popups.clear();
    foods.clear();
    obstacles.clear();
    bossBullets.clear();
    stashedObstacles.clear();
    stashedFoods.clear();
    inTunnelDimension = false;
    inBossDimension = false;
    collisionEnabled = true;
    bossShootTimer = 0.0f;
    bossDefeated = false;
    foods.push_back(Food(snake.body, obstacles, false));
    running = true;
    score = 0;
    speedInterval = 0.22;
    preTunnelSpeedInterval = 0.22;
    luckTimer = 0.0f;
    purpleTimer = 0.0f;
    magnetTimer = 0.0f;
    greedTimer = 0.0f;
    mintTimer = 0.0f;
    pinkTimer = 0.0f;
    orangeTimer = 0.0f;
    oKeyTimer = 0.0f;
    dimensionTransitionTimer = 0.0f;
    dimensionTransitionIsExit = false;
  }
};

void DrawIlluminatingGrid(Vector2 headPos, const vector<Food> &currentFoods,
                          const vector<Vector2> &currentObstacles,
                          bool hasLuckEffect, bool hasPurpleEffect,
                          bool inTunnelDimension, float cameraX) {
  float cameraXFloor = floorf(cameraX);
  float cameraXFract = cameraX - cameraXFloor;
  float time = GetTime();

  for (int i = -1; i <= cellCount + 1; i++) {
    float lineCoord = (float)offset + (i - cameraXFract) * cellSize;
    float worldX = cameraXFloor + i;

    for (int j = 0; j < cellCount; j++) {
      float segmentYStart = (float)offset + j * cellSize;
      float segmentYEnd = segmentYStart + cellSize;

      if (inTunnelDimension) {
        segmentYStart += sinf(time * 6.0f + worldX * 0.3f) * 3.0f;
        segmentYEnd += sinf(time * 6.0f + worldX * 0.3f) * 3.0f;
      }

      Vector2 gridSpacePos = {worldX, (float)j};
      float distToHead = Vector2Distance(gridSpacePos, headPos);

      float headWeight = fmaxf(0.0f, 1.0f - (distToHead / 4.5f));

      Color finalColor = gridColor;
      if (headWeight > 0.0f) {
        Color traceColor = snakeHeadColor;
        if (inTunnelDimension) {
          float hue = fmodf(worldX * 18.0f + time * 70.0f, 360.0f);
          traceColor = ColorFromHSV(hue, 1.0f, 1.0f);
        } else if (hasPurpleEffect)
          traceColor = purpleColor;
        else if (hasLuckEffect)
          traceColor = goldColor;

        finalColor = ColorAlpha(traceColor, 0.12f * headWeight + 0.05f);
      } else {
        bool colorMatched = false;

        for (const auto &obs : currentObstacles) {
          float distToObs = Vector2Distance(gridSpacePos, obs);
          float obsWeight = fmaxf(0.0f, 1.0f - (distToObs / 3.0f));
          if (obsWeight > 0.0f) {
            finalColor = ColorAlpha(obstacleColor, 0.16f * obsWeight + 0.05f);
            colorMatched = true;
            break;
          }
        }

        if (!colorMatched) {
          for (const auto &food : currentFoods) {
            float distToFood = Vector2Distance(gridSpacePos, food.position);
            float foodWeight = fmaxf(0.0f, 1.0f - (distToFood / 4.5f));
            if (foodWeight > 0.0f) {
              Color targetColor = foodColor;
              if (food.type == FOOD_GOLD)
                targetColor = goldColor;
              else if (food.type == FOOD_PURPLE)
                targetColor = purpleColor;
              else if (food.type == FOOD_CYAN)
                targetColor = cyanColor;
              else if (food.type == FOOD_GREED)
                targetColor = greedColor;
              else if (food.type == FOOD_MINT)
                targetColor = mintColor;
              else if (food.type == FOOD_PINK)
                targetColor = pinkColor;
              else if (food.type == FOOD_ORANGE)
                targetColor = orangeColor;
              else if (food.type == FOOD_DIMENSION)
                targetColor = WHITE;
              else if (food.type == FOOD_RAINBOW)
                targetColor =
                    ColorFromHSV((float)(((int)(time * 90)) % 360), 1.0f, 1.0f);

              finalColor = ColorAlpha(targetColor, 0.22f * foodWeight + 0.05f);
              break;
            }
          }
        }
      }

      if (lineCoord >= offset && lineCoord <= offset + cellCount * cellSize) {
        DrawLineEx({lineCoord, segmentYStart}, {lineCoord, segmentYEnd}, 1,
                   finalColor);
      }
    }
  }

  for (int i = 0; i <= cellCount; i++) {
    float lineCoord = (float)offset + i * cellSize;
    float worldY = i;

    for (int j = -1; j <= cellCount + 1; j++) {
      float segmentXStart = (float)offset + (j - cameraXFract) * cellSize;
      float segmentXEnd = segmentXStart + cellSize;
      float worldX = cameraXFloor + j;

      if (inTunnelDimension) {
        lineCoord += cosf(time * 5.0f + worldY * 0.4f) * 1.5f;
      }

      Vector2 gridSpacePos = {worldX, worldY};

      float distToHead = Vector2Distance(gridSpacePos, headPos);
      float headWeight = fmaxf(0.0f, 1.0f - (distToHead / 4.5f));

      Color finalColor = gridColor;
      if (headWeight > 0.0f) {
        Color traceColor = snakeHeadColor;
        if (inTunnelDimension) {
          float hue = fmodf(worldX * 18.0f + time * 70.0f, 360.0f);
          traceColor = ColorFromHSV(hue, 1.0f, 1.0f);
        } else if (hasPurpleEffect)
          traceColor = purpleColor;
        else if (hasLuckEffect)
          traceColor = goldColor;

        finalColor = ColorAlpha(traceColor, 0.12f * headWeight + 0.05f);
      } else {
        bool colorMatched = false;

        for (const auto &obs : currentObstacles) {
          float distToObs = Vector2Distance(gridSpacePos, obs);
          float obsWeight = fmaxf(0.0f, 1.0f - (distToObs / 3.0f));
          if (obsWeight > 0.0f) {
            finalColor = ColorAlpha(obstacleColor, 0.16f * obsWeight + 0.05f);
            colorMatched = true;
            break;
          }
        }

        if (!colorMatched) {
          for (const auto &food : currentFoods) {
            float distToFood = Vector2Distance(gridSpacePos, food.position);
            float foodWeight = fmaxf(0.0f, 1.0f - (distToFood / 4.5f));
            if (foodWeight > 0.0f) {
              Color targetColor = foodColor;
              if (food.type == FOOD_GOLD)
                targetColor = goldColor;
              else if (food.type == FOOD_PURPLE)
                targetColor = purpleColor;
              else if (food.type == FOOD_CYAN)
                targetColor = cyanColor;
              else if (food.type == FOOD_GREED)
                targetColor = greedColor;
              else if (food.type == FOOD_MINT)
                targetColor = mintColor;
              else if (food.type == FOOD_PINK)
                targetColor = pinkColor;
              else if (food.type == FOOD_ORANGE)
                targetColor = orangeColor;
              else if (food.type == FOOD_DIMENSION)
                targetColor = WHITE;
              else if (food.type == FOOD_RAINBOW)
                targetColor =
                    ColorFromHSV((float)(((int)(time * 90)) % 360), 1.0f, 1.0f);

              finalColor = ColorAlpha(targetColor, 0.22f * foodWeight + 0.05f);
              break;
            }
          }
        }
      }

      float renderXStart = fmaxf((float)offset, segmentXStart);
      float renderXEnd =
          fminf((float)(offset + cellCount * cellSize), segmentXEnd);
      if (renderXStart < renderXEnd) {
        DrawLineEx({renderXStart, lineCoord}, {renderXEnd, lineCoord}, 1,
                   finalColor);
      }
    }
  }
}

int CellIndex(int x, int y, int mapWidth) { return y * mapWidth + x; }

bool IsMoveSafe(const Snake &snake, const vector<Vector2> &obstacles,
                Vector2 dir, int mapWidth) {
  Vector2 nextHead = Vector2Add(snake.body[0], dir);

  if (nextHead.x < 0 || nextHead.x >= mapWidth || nextHead.y < 0 ||
      nextHead.y >= cellCount) {
    return false;
  }

  deque<Vector2> bodyWithoutTail = snake.body;
  if (!bodyWithoutTail.empty())
    bodyWithoutTail.pop_back();

  if (ElementInDeque(nextHead, bodyWithoutTail))
    return false;
  if (ElementInVector(nextHead, obstacles))
    return false;

  return true;
}

bool BFSPath(Vector2 start, Vector2 target, const vector<bool> &blocked,
             Vector2 &outFirstStep, int mapWidth) {
  int total = mapWidth * cellCount;
  vector<int> parent(total, -1);
  vector<bool> visited(total, false);
  deque<int> q;

  int startIdx = CellIndex((int)start.x, (int)start.y, mapWidth);
  int targetIdx = CellIndex((int)target.x, (int)target.y, mapWidth);
  if (startIdx < 0 || startIdx >= total || targetIdx < 0 || targetIdx >= total)
    return false;

  visited[startIdx] = true;
  q.push_back(startIdx);

  const int dx[4] = {0, 0, -1, 1};
  const int dy[4] = {-1, 1, 0, 0};

  while (!q.empty()) {
    int cur = q.front();
    q.pop_front();

    if (cur == targetIdx) {
      int node = cur;
      if (parent[node] == -1)
        return false;
      while (parent[node] != startIdx)
        node = parent[node];

      int nodeX = node % mapWidth, nodeY = node / mapWidth;
      outFirstStep = {(float)(nodeX - (int)start.x),
                      (float)(nodeY - (int)start.y)};
      return true;
    }

    int cx = cur % mapWidth, cy = cur / mapWidth;
    for (int i = 0; i < 4; i++) {
      int nx = cx + dx[i], ny = cy + dy[i];
      if (nx < 0 || nx >= mapWidth || ny < 0 || ny >= cellCount)
        continue;
      int nIdx = CellIndex(nx, ny, mapWidth);
      if (visited[nIdx] || blocked[nIdx])
        continue;
      visited[nIdx] = true;
      parent[nIdx] = cur;
      q.push_back(nIdx);
    }
  }
  return false;
}

int FloodFillCount(Vector2 start, const vector<bool> &blocked, int mapWidth) {
  int total = mapWidth * cellCount;
  int startIdx = CellIndex((int)start.x, (int)start.y, mapWidth);
  if (startIdx < 0 || startIdx >= total || blocked[startIdx])
    return 0;

  vector<bool> visited(total, false);
  deque<int> q;
  visited[startIdx] = true;
  q.push_back(startIdx);

  const int dx[4] = {0, 0, -1, 1};
  const int dy[4] = {-1, 1, 0, 0};
  int count = 0;

  while (!q.empty()) {
    int cur = q.front();
    q.pop_front();
    count++;
    int cx = cur % mapWidth, cy = cur / mapWidth;
    for (int i = 0; i < 4; i++) {
      int nx = cx + dx[i], ny = cy + dy[i];
      if (nx < 0 || nx >= mapWidth || ny < 0 || ny >= cellCount)
        continue;
      int nIdx = CellIndex(nx, ny, mapWidth);
      if (visited[nIdx] || blocked[nIdx])
        continue;
      visited[nIdx] = true;
      q.push_back(nIdx);
    }
  }
  return count;
}

// forward declaration for beam collision helper
float PointToSegmentDistance(Vector2 p, Vector2 a, Vector2 b);

// distance from point p to segment ab
float PointToSegmentDistance(Vector2 p, Vector2 a, Vector2 b) {
  Vector2 ab = Vector2Subtract(b, a);
  Vector2 ap = Vector2Subtract(p, a);
  float abLen2 = ab.x * ab.x + ab.y * ab.y;
  if (abLen2 == 0.0f)
    return Vector2Distance(p, a);
  float t = (ap.x * ab.x + ap.y * ab.y) / abLen2;
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  Vector2 proj = Vector2Add(a, Vector2Scale(ab, t));
  return Vector2Distance(p, proj);
}

vector<bool> BuildBlockedAfterMove(const Snake &snake,
                                   const vector<Vector2> &obstacles,
                                   Vector2 dir, int mapWidth) {
  vector<bool> blocked(mapWidth * cellCount, false);
  for (size_t i = 0; i + 1 < snake.body.size(); i++) {
    Vector2 c = snake.body[i];
    int idx = CellIndex((int)c.x, (int)c.y, mapWidth);
    if (idx >= 0 && idx < (int)blocked.size())
      blocked[idx] = true;
  }
  for (const auto &obs : obstacles) {
    int idx = CellIndex((int)obs.x, (int)obs.y, mapWidth);
    if (idx >= 0 && idx < (int)blocked.size())
      blocked[idx] = true;
  }
  Vector2 nextHead = Vector2Add(snake.body[0], dir);
  int idx = CellIndex((int)nextHead.x, (int)nextHead.y, mapWidth);
  if (idx >= 0 && idx < (int)blocked.size())
    blocked[idx] = true;
  return blocked;
}

bool MoveKeepsTailReachable(const Snake &snake,
                            const vector<Vector2> &obstacles, Vector2 dir,
                            int mapWidth) {
  if (!IsMoveSafe(snake, obstacles, dir, mapWidth))
    return false;

  Vector2 nextHead = Vector2Add(snake.body[0], dir);
  Vector2 tail = snake.body.back();

  vector<bool> blocked = BuildBlockedAfterMove(snake, obstacles, dir, mapWidth);
  int tailIdx = CellIndex((int)tail.x, (int)tail.y, mapWidth);
  if (tailIdx >= 0 && tailIdx < (int)blocked.size())
    blocked[tailIdx] = false;

  if (Vector2Equals(nextHead, tail))
    return true;

  Vector2 unused;
  return BFSPath(nextHead, tail, blocked, unused, mapWidth);
}

Vector2 ComputeAutoPilotDirection(const Game &game) {
  int mapWidth = game.inTunnelDimension ? 120 : cellCount;
  const Snake &snake = game.snake;
  Vector2 current = snake.direction;
  Vector2 head = snake.body[0];
  Vector2 candidates[4] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

  vector<bool> blockedForPath(mapWidth * cellCount, false);
  for (size_t i = 0; i + 1 < snake.body.size(); i++) {
    Vector2 c = snake.body[i];
    int idx = CellIndex((int)c.x, (int)c.y, mapWidth);
    if (idx >= 0 && idx < (int)blockedForPath.size())
      blockedForPath[idx] = true;
  }
  for (const auto &obs : game.obstacles) {
    int idx = CellIndex((int)obs.x, (int)obs.y, mapWidth);
    if (idx >= 0 && idx < (int)blockedForPath.size())
      blockedForPath[idx] = true;
  }

  Vector2 pathFirstStep;
  Vector2 targetFoodPos =
      game.foods.empty() ? Vector2{0, 0} : game.foods[0].position;

  if (game.inTunnelDimension && !game.foods.empty()) {
    float minX = 9999.0f;
    for (const auto &f : game.foods) {
      if (f.position.x < minX) {
        minX = f.position.x;
        targetFoodPos = f.position;
      }
    }
  }

  bool foundPath =
      BFSPath(head, targetFoodPos, blockedForPath, pathFirstStep, mapWidth);

  if (foundPath &&
      !(pathFirstStep.x == -current.x && pathFirstStep.y == -current.y)) {
    if (MoveKeepsTailReachable(snake, game.obstacles, pathFirstStep,
                               mapWidth)) {
      return pathFirstStep;
    }
  }

  Vector2 bestDir = current;
  int bestScore = -1;
  bool foundSafe = false;

  for (Vector2 dir : candidates) {
    if (dir.x == -current.x && dir.y == -current.y)
      continue;
    if (!IsMoveSafe(snake, game.obstacles, dir, mapWidth))
      continue;

    Vector2 nextHead = Vector2Add(head, dir);
    vector<bool> blockedAfterMove =
        BuildBlockedAfterMove(snake, game.obstacles, dir, mapWidth);
    int openSpace = FloodFillCount(nextHead, blockedAfterMove, mapWidth);
    bool tailReachable =
        MoveKeepsTailReachable(snake, game.obstacles, dir, mapWidth);

    int score = openSpace + (tailReachable ? 100000 : 0);

    if (!foundSafe || score > bestScore) {
      bestScore = score;
      bestDir = dir;
      foundSafe = true;
    }
  }

  if (foundSafe)
    return bestDir;

  for (Vector2 dir : candidates) {
    if (dir.x == -current.x && dir.y == -current.y)
      continue;
    if (IsMoveSafe(snake, game.obstacles, dir, mapWidth))
      return dir;
  }

  return current;
}

void DrawCenteredTextEx(const char *text, int centerX, int y, int fontSize,
                        Color color) {
  int w = MeasureText(text, fontSize);
  DrawText(text, centerX - w / 2, y, fontSize, color);
}

void DrawHomeScreen(int windowDimensions) {
  float time = (float)GetTime();
  int centerX = windowDimensions / 2;

  ClearBackground(backgroundColor);

  Vector2 glowCenter = {(float)centerX, (float)(windowDimensions / 2 - 90)};
  DrawCircleV(glowCenter, 190.0f, ColorAlpha(snakeHeadColor, 0.05f));
  DrawCircleV(glowCenter, 120.0f, ColorAlpha(snakeHeadColor, 0.06f));

  for (int x = 0; x <= windowDimensions; x += cellSize) {
    DrawLine(x, 0, x, windowDimensions, ColorAlpha(gridColor, 0.5f));
  }
  for (int y = 0; y <= windowDimensions; y += cellSize) {
    DrawLine(0, y, windowDimensions, y, ColorAlpha(gridColor, 0.5f));
  }

  int titleY = windowDimensions / 2 - 150;
  DrawCenteredTextEx("SNAKE", centerX + 2, titleY + 2, 62, shadowColor);
  DrawCenteredTextEx("SNAKE", centerX, titleY, 62, snakeHeadColor);
  DrawCenteredTextEx("by S0meone", centerX, titleY + 68, 16,
                     ColorAlpha(WHITE, 0.35f));

  DrawLine(centerX - 90, windowDimensions / 2 + 20, centerX + 90,
           windowDimensions / 2 + 20, ColorAlpha(WHITE, 0.10f));

  float pulse = (sinf(time * 2.6f) + 1.0f) / 2.0f;
  float promptAlpha = 0.55f + 0.45f * pulse;
  int promptFontSize = 22 + (int)roundf(pulse * 2.0f);
  DrawCenteredTextEx("PRESS ENTER TO START", centerX, windowDimensions / 2 + 55,
                     promptFontSize, ColorAlpha(snakeHeadColor, promptAlpha));

  DrawCenteredTextEx("PRESS H FOR HELP", centerX, windowDimensions / 2 + 100,
                     15, ColorAlpha(WHITE, 0.35f));

  DrawCenteredTextEx("USE ARROW KEYS OR WASD TO MOVE", centerX,
                     windowDimensions - offset - 30, 13,
                     ColorAlpha(WHITE, 0.18f));
}

void DrawFoodIcon(FoodType type, Vector2 center, float radius) {
  float time = (float)GetTime();
  if (type == FOOD_GOLD) {
    DrawCircleV(center, radius, goldColor);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_PURPLE) {
    DrawCircleV(center, radius, purpleColor);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_CYAN) {
    DrawCircleV(center, radius, cyanColor);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_GREED) {
    DrawCircleV(center, radius, greedColor);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_MINT) {
    DrawCircleV(center, radius, mintColor);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_PINK) {
    DrawCircleV(center, radius, pinkColor);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_ORANGE) {
    DrawCircleV(center, radius, orangeColor);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_DIMENSION) {
    Color shimmer = ColorFromHSV((float)((int)(time * 200) % 360), 0.5f, 1.0f);
    DrawCircleV(center, radius, shimmer);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else if (type == FOOD_BOSS) {
    float pulse = (sinf(time * 6.0f) + 1.0f) / 2.0f;
    DrawCircleV(center, radius, ColorAlpha(crimsonColor, 0.95f));
    DrawCircleV(center, radius * 0.75f, ColorAlpha(bossCoreColor, 0.88f));
    DrawLineEx({center.x - radius * 0.5f, center.y - radius * 0.5f},
               {center.x + radius * 0.5f, center.y + radius * 0.5f}, 2.0f,
               ColorAlpha(WHITE, 0.45f + 0.25f * pulse));
    DrawLineEx({center.x + radius * 0.5f, center.y - radius * 0.5f},
               {center.x - radius * 0.5f, center.y + radius * 0.5f}, 2.0f,
               ColorAlpha(WHITE, 0.45f + 0.25f * pulse));
  } else if (type == FOOD_RAINBOW) {
    Color rc = ColorFromHSV((float)((int)(time * 120) % 360), 0.9f, 1.0f);
    DrawCircleV(center, radius, rc);
    DrawCircleV(center, radius * 0.4f, WHITE);
  } else {
    DrawCircleV(center, radius, foodColor);
    DrawCircleV(center, radius * 0.4f, ColorAlpha(WHITE, 0.8f));
  }
}

void DrawHelpScreen(int windowDimensions) {
  int centerX = windowDimensions / 2;

  ClearBackground(backgroundColor);

  for (int x = 0; x <= windowDimensions; x += cellSize) {
    DrawLine(x, 0, x, windowDimensions, ColorAlpha(gridColor, 0.5f));
  }
  for (int y = 0; y <= windowDimensions; y += cellSize) {
    DrawLine(0, y, windowDimensions, y, ColorAlpha(gridColor, 0.5f));
  }

  int y = 30;
  DrawCenteredTextEx("HOW TO PLAY", centerX, y, 30, snakeHeadColor);
  y += 35;

  DrawCenteredTextEx(
      "MOVE WITH ARROW KEYS OR WASD  //  EAT FOOD TO GROW AND SCORE", centerX,
      y, 14, ColorAlpha(WHITE, 0.65f));
  y += 18;
  DrawCenteredTextEx("AVOID THE WALLS, YOUR OWN TAIL, AND OBSTACLES", centerX,
                     y, 14, ColorAlpha(WHITE, 0.65f));
  y += 25;

  DrawLine(centerX - 220, y, centerX + 220, y, ColorAlpha(WHITE, 0.10f));
  y += 20;

  DrawCenteredTextEx("FOOD VARIANTS", centerX, y, 16, ColorAlpha(WHITE, 0.4f));
  y += 25;

  struct Row {
    FoodType type;
    const char *name;
    const char *effect;
  };
  Row rows[] = {
      {FOOD_NORMAL, "NORMAL", "+1 POINT"},
      {FOOD_GOLD, "GOLD", "+3 POINTS, THEN 2X SCORE FOR 8s"},
      {FOOD_PURPLE, "PURPLE", "+2 POINTS, TRIPLES FOOD ON BOARD FOR 20s"},
      {FOOD_CYAN, "CYAN", "+2 POINTS, PULLS NEARBY FOOD TOWARD YOU FOR 12s"},
      {FOOD_GREED, "GREED", "+2 POINTS, TURNS OBSTACLES INTO FOOD FOR 10s"},
      {FOOD_MINT, "MINT", "+2 POINTS, SLOWS GAME BY 40% FOR 20s"},
      {FOOD_PINK, "PINK", "+2 POINTS, MAKES SNAKE HALF-WIDTH FOR 20s"},
      {FOOD_ORANGE, "ORANGE", "+2 POINTS, ACCELERATES GAME BY 1.5X FOR 20s"},
      {FOOD_DIMENSION, "PRISM", "WARPS YOU INTO A BONUS GAUNTLET DIMENSION"},
      {FOOD_RAINBOW, "RAINBOW", "+5 POINTS, FOUND ONLY INSIDE THE PRISM"},
  };

  int rowHeight = 30;
  int iconX = centerX - 210;
  int nameX = centerX - 175;
  int effectX = centerX - 60;

  for (const Row &row : rows) {
    Vector2 iconCenter = {(float)iconX, (float)(y + 6)};
    DrawFoodIcon(row.type, iconCenter, 9.0f);
    DrawText(row.name, nameX, y, 16, WHITE);
    DrawText(row.effect, effectX, y, 14, ColorAlpha(WHITE, 0.55f));
    y += rowHeight;
  }

  y += 8;
  DrawLine(centerX - 220, y, centerX + 220, y, ColorAlpha(WHITE, 0.10f));

  float pulse = (sinf(GetTime() * 2.6f) + 1.0f) / 2.0f;
  DrawCenteredTextEx("PRESS H OR ESC TO GO BACK", centerX,
                     windowDimensions - offset - 20, 14,
                     ColorAlpha(WHITE, 0.4f + 0.2f * pulse));
}

int main() {
  int windowDimensions = 2 * offset + cellSize * cellCount;
  int debugPanelWidth = 320;
  int debugPanelMargin = 20;
  int totalWindowWidth = windowDimensions + debugPanelMargin + debugPanelWidth;
  InitWindow(windowDimensions, windowDimensions, "Snake: Premium Fluid Ribbon");

  Image appIcon = LoadImage("logo.png");
  if (appIcon.data != nullptr) {
    SetWindowIcon(appIcon);
    UnloadImage(appIcon);
  }

  SetTargetFPS(60);

  InitAudioDevice();
  SynthesizeGameSounds();
  LoadLeaderboard();

  lastUpdateTime = GetTime();
  Game game = Game();

  bool enteringNameMode = false;
  bool hasCheckedScore = false;
  string playerInputName = "";
  bool autoPilotEnabled = false;

  bool atHomeScreen = true;
  bool showHelpFromHome = false;

  bool yComboPressed = false;
  bool collisionComboReady = false;

  bool eKeyPressed = false;
  float eKeyTimer = 0.0f;

  bool previousShowDebugPage = showDebugPage;

  while (WindowShouldClose() == false) {
    UpdateDebugInput(); // Checks if 'N' was pressed to open/close the overlay

    if (showDebugPage != previousShowDebugPage) {
      if (showDebugPage) {
        SetWindowSize(totalWindowWidth, windowDimensions);
      } else {
        SetWindowSize(windowDimensions, windowDimensions);
      }
      previousShowDebugPage = showDebugPage;
    }

    if (showDebugPage) {
      // Optional: Let the user change game speeds if the menu is open
      if (IsKeyPressed(KEY_UP)) debugInfo.gameSpeedMultiplier += 0.1f;
      if (IsKeyPressed(KEY_DOWN)) debugInfo.gameSpeedMultiplier -= 0.1f;
      if (IsKeyPressed(KEY_G)) debugInfo.godMode = !debugInfo.godMode;
    }

    float dt = GetFrameTime();
    game.UpdateTimers(dt);

    if (atHomeScreen) {
      if (showHelpFromHome) {
        if (IsKeyPressed(KEY_H) || IsKeyPressed(KEY_ESCAPE)) {
          showHelpFromHome = false;
        }
      } else {
        if (IsKeyPressed(KEY_ENTER)) {
          atHomeScreen = false;
          lastUpdateTime = GetTime();
        } else if (IsKeyPressed(KEY_H)) {
          showHelpFromHome = true;
        }
      }
    } else if (enteringNameMode) {
      int charPressed = GetCharPressed();
      while (charPressed > 0) {
        if (((charPressed >= 'A' && charPressed <= 'Z') ||
             (charPressed >= 'a' && charPressed <= 'z') ||
             (charPressed >= '0' && charPressed <= '9') ||
             charPressed == ' ') &&
            playerInputName.length() < 12) {
          playerInputName += (char)charPressed;
        }
        charPressed = GetCharPressed();
      }

      if (IsKeyPressed(KEY_BACKSPACE) && !playerInputName.empty()) {
        playerInputName.pop_back();
      }

      if (IsKeyPressed(KEY_ENTER) && !playerInputName.empty()) {
        InsertLeaderboardScore(playerInputName, game.score);
        enteringNameMode = false;
      }
    } else {
      if (IsKeyPressed(KEY_P))
        autoPilotEnabled = !autoPilotEnabled;
      if (IsKeyPressed(KEY_O)) {
        if (game.running && !game.inTunnelDimension && !enteringNameMode) {
          game.oKeyTimer = 20.0f;
        }
      }

      // Prism path selection: 1=easy, 2=medium, 3=hard
      if (game.awaitingDimensionChoice) {
        if (IsKeyPressed(KEY_ONE)) {
          game.running = true;
          game.EnterTunnelDimension(0);
        } else if (IsKeyPressed(KEY_TWO)) {
          game.running = true;
          game.EnterTunnelDimension(1);
        } else if (IsKeyPressed(KEY_THREE)) {
          game.running = true;
          game.EnterTunnelDimension(2);
        }
      }

      if (IsKeyPressed(KEY_U)) {
        collisionComboReady = true;
      }
      if (IsKeyPressed(KEY_I) && collisionComboReady) {
        game.ToggleCollision();
        collisionComboReady = false;
      }
      if (IsKeyPressed(KEY_I) && !collisionComboReady) {
        collisionComboReady = false;
      }

      if (IsKeyPressed(KEY_Y)) {
        yComboPressed = true;
      }
      if (IsKeyPressed(KEY_T)) {
        if (yComboPressed && game.running && !game.inTunnelDimension &&
            !enteringNameMode) {
          game.EnterTunnelDimension();
        }
        yComboPressed = false;
      }
      if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_A) ||
          IsKeyPressed(KEY_D) || IsKeyPressed(KEY_UP) ||
          IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_LEFT) ||
          IsKeyPressed(KEY_RIGHT)) {
        yComboPressed = false;
      }

      if (game.running) {
        Vector2 lastIntendedDir = game.inputQueue.empty()
                                      ? game.snake.direction
                                      : game.inputQueue.back();
        Vector2 requestedDir = lastIntendedDir;
        bool turnRequested = false;

        if (autoPilotEnabled) {
          Vector2 autoDir = ComputeAutoPilotDirection(game);
          if (!(autoDir.x == lastIntendedDir.x &&
                autoDir.y == lastIntendedDir.y)) {
            requestedDir = autoDir;
            turnRequested = true;
          }

          if (turnRequested) {
            if (game.inputQueue.size() < 3) {
              game.inputQueue.push_back(requestedDir);
            } else {
              game.inputQueue.back() = requestedDir;
            }
          }
        } else {
          int key = GetKeyPressed();
          while (key != 0) {
            Vector2 dir = lastIntendedDir;
            bool turn = false;

            if ((key == KEY_UP || key == KEY_W) && lastIntendedDir.y == 0) {
              dir = {0, -1};
              turn = true;
            } else if ((key == KEY_DOWN || key == KEY_S) &&
                       lastIntendedDir.y == 0) {
              dir = {0, 1};
              turn = true;
            } else if ((key == KEY_LEFT || key == KEY_A) &&
                       lastIntendedDir.x == 0) {
              dir = {-1, 0};
              turn = true;
            } else if ((key == KEY_RIGHT || key == KEY_D) &&
                       lastIntendedDir.x == 0) {
              dir = {1, 0};
              turn = true;
            }

            if (turn) {
              if (game.inputQueue.size() < 3) {
                game.inputQueue.push_back(dir);
              } else {
                game.inputQueue.back() = dir;
              }
              lastIntendedDir = dir;
            }

            key = GetKeyPressed();
          }
        }
      } else {
        static double gameOverAt = 0.0;
        static bool wasRunning = true;
        if (wasRunning && !game.running)
          gameOverAt = GetTime();
        wasRunning = game.running;

        bool autoRestartReady = autoPilotEnabled && !enteringNameMode &&
                                (GetTime() - gameOverAt > 1.0);

        if (IsKeyPressed(KEY_ENTER) || autoRestartReady) {
          game.Reset();
          hasCheckedScore = false;
          lastUpdateTime = GetTime();
        }
      }
    }

    double currentTime = GetTime();
    if (game.awaitingDimensionChoice) {
      lastUpdateTime = currentTime;
    }
    double timeElapsed = currentTime - lastUpdateTime;

    float activeCameraX = 0.0f;
    bool simulationActive = game.running && !enteringNameMode && !atHomeScreen && !game.awaitingDimensionChoice;

    double currentSpeedInterval = game.GetEffectiveSpeedInterval();

    while (timeElapsed >= currentSpeedInterval && simulationActive) {
      game.Update(dt, activeCameraX);
      timeElapsed -= currentSpeedInterval;
      lastUpdateTime += currentSpeedInterval;
    }

    float movementFraction =
        game.running ? (float)(timeElapsed / currentSpeedInterval) : 1.0f;

    if (game.inTunnelDimension) {
      Vector2 currentHead = game.snake.body[0];
      Vector2 prevHead = (!game.snake.previousBody.empty())
                             ? game.snake.previousBody[0]
                             : currentHead;
      if (Vector2Distance(currentHead, prevHead) > 1.5f)
        prevHead = currentHead;
      Vector2 interpHead = Vector2Lerp(prevHead, currentHead, movementFraction);

      activeCameraX = interpHead.x - (cellCount / 2.0f);
      if (activeCameraX < 0.0f)
        activeCameraX = 0.0f;
      float maxCam = (float)game.tunnelTotalLength - (float)cellCount;
      if (maxCam < 0.0f) maxCam = 0.0f;
      if (activeCameraX > maxCam)
        activeCameraX = maxCam;
    }

    if (!game.running && !hasCheckedScore) {
      if (QualifiesForLeaderboard(game.score)) {
        enteringNameMode = true;
        playerInputName = "";
      }
      hasCheckedScore = true;
    }

    if (!game.running) {
      game.UpdateParticles();
      game.UpdatePopups(dt);
    }

    BeginDrawing();

    if (atHomeScreen) {
      if (showHelpFromHome) {
        DrawHelpScreen(windowDimensions);
      } else {
        DrawHomeScreen(windowDimensions);
      }
      if (showDebugPage) {
        DrawDebugPage(windowDimensions + debugPanelMargin, 0, debugPanelWidth,
                      windowDimensions);
      }
      EndDrawing();
      continue;
    }

    ClearBackground(backgroundColor);

    DrawIlluminatingGrid(game.snake.body[0], game.foods, game.obstacles,
                         game.HasLuckEffect(), game.HasPurpleEffect(),
                         game.inTunnelDimension, activeCameraX);

    int borderThickness = 4;
    Rectangle playAreaContainer = {
        (float)offset - borderThickness, (float)offset - borderThickness,
        (float)cellSize * cellCount + borderThickness * 2,
        (float)cellSize * cellCount + borderThickness * 2};

    float borderPulse = 0.56f + 0.16f * sinf(GetTime() * 1.8f);
    Color currentBorderColor = ColorAlpha(WHITE, 0.42f);
    if (game.inTunnelDimension || game.awaitingDimensionChoice) {
      float hue = fmodf(GetTime() * 80.0f, 360.0f);
      Color rbBorder = ColorFromHSV(hue, 0.9f, 1.0f);
      currentBorderColor = ColorAlphaBlend(
          gridColor, ColorAlpha(rbBorder, 0.24f + 0.18f * borderPulse), WHITE);
    } else if (game.inBossDimension) {
      currentBorderColor = ColorAlphaBlend(
          gridColor, ColorAlpha(crimsonColor, 0.22f + 0.16f * borderPulse),
          WHITE);
    } else if (game.HasPurpleEffect()) {
      currentBorderColor = ColorAlphaBlend(
          gridColor, ColorAlpha(purpleColor, 0.18f + 0.14f * borderPulse),
          WHITE);
    } else if (game.HasLuckEffect()) {
      currentBorderColor = ColorAlphaBlend(
          gridColor, ColorAlpha(goldColor, 0.16f + 0.12f * borderPulse), WHITE);
    } else {
      currentBorderColor = ColorAlphaBlend(
          gridColor, ColorAlpha(cyanColor, 0.10f + 0.08f * borderPulse), WHITE);
    }

    Rectangle glowBorderRect = {
        playAreaContainer.x - 2.0f, playAreaContainer.y - 2.0f,
        playAreaContainer.width + 4.0f, playAreaContainer.height + 4.0f};

    DrawRectangleRoundedLinesEx(glowBorderRect, 0.05f, 16, 1.6f,
                                ColorAlpha(WHITE, 0.025f + 0.015f * borderPulse));
    DrawRectangleRoundedLinesEx(playAreaContainer, 0.04f, 12,
                                1.5f, ColorAlpha(currentBorderColor, 0.18f));
    DrawRectangleRoundedLinesEx(playAreaContainer, 0.04f, 12,
                                (float)borderThickness, currentBorderColor);

    float sweepPos = fmodf(GetTime() * 35.0f, (float)(cellSize * cellCount * 2));
    int sweepStart = (int)sweepPos;
    int sweepX = offset + (sweepStart < cellSize * cellCount ? sweepStart
                                                           : sweepStart - cellSize * cellCount);
    DrawRectangle(sweepX, offset - 1, 12, 2,
                  ColorAlpha(WHITE, 0.10f + 0.06f * borderPulse));
    DrawRectangle(sweepX, offset + cellSize * cellCount - 1, 12, 2,
                  ColorAlpha(WHITE, 0.06f + 0.04f * borderPulse));

    int hudFontSize = 20;
    int titleY = offset - hudFontSize - 12;

    const char *statusTxt =
        game.running ? (game.inTunnelDimension ? "SNAKE // PRISM_CORE"
                                               : "SNAKE // STREAM")
                     : "SNAKE // HALTED";
    DrawText(statusTxt, offset, titleY, hudFontSize,
             game.inTunnelDimension ? ColorAlpha(purpleColor, 0.7f)
                                    : ColorAlpha(WHITE, 0.4f));

    string finalScoreText = TextFormat("SCORE: %02i", game.score);
    if (!game.collisionEnabled)
      finalScoreText += " (COLLISION OFF)";
    if (game.inTunnelDimension) {
      finalScoreText += " (PRISM CORRIDOR)";
    } else {
      if (game.HasPurpleEffect())
        finalScoreText += TextFormat(" (3x FOOD: %.1fs)", game.purpleTimer);
      else if (game.HasLuckEffect())
        finalScoreText += TextFormat(" (2x LUCK: %.1fs)", game.luckTimer);
      else if (game.magnetTimer > 0.0f)
        finalScoreText += TextFormat(" (MAGNET: %.1fs)", game.magnetTimer);
      if (game.mintTimer > 0.0f)
        finalScoreText += TextFormat(" (MINT: %.1fs)", game.mintTimer);
      if (game.pinkTimer > 0.0f)
        finalScoreText += TextFormat(" (PINK: %.1fs)", game.pinkTimer);
      if (game.orangeTimer > 0.0f)
        finalScoreText += TextFormat(" (ORANGE: %.1fs)", game.orangeTimer);
      if (game.oKeyTimer > 0.0f)
        finalScoreText += TextFormat(" (O-SPEED: %.1fs)", game.oKeyTimer);
      if (game.HasGreedEffect())
        finalScoreText += TextFormat(" (GREED: %.1fs)", game.greedTimer);
    }

    int scoreWidth = MeasureText(finalScoreText.c_str(), hudFontSize);
    int scoreX = windowDimensions - offset - scoreWidth;

    Color displayScoreColor = snakeHeadColor;
    if (game.inTunnelDimension || game.HasPurpleEffect())
      displayScoreColor = purpleColor;
    else if (game.HasLuckEffect())
      displayScoreColor = goldColor;
    else if (game.magnetTimer > 0.0f)
      displayScoreColor = cyanColor;
    else if (game.mintTimer > 0.0f)
      displayScoreColor = mintColor;
    else if (game.pinkTimer > 0.0f)
      displayScoreColor = pinkColor;
    else if (game.orangeTimer > 0.0f)
      displayScoreColor = orangeColor;
    else if (game.oKeyTimer > 0.0f)
      displayScoreColor = orangeColor;

    DrawText(finalScoreText.c_str(), scoreX, titleY, hudFontSize,
             displayScoreColor);

    game.Draw(game.running ? movementFraction : 1.0f, activeCameraX);
    game.DrawPopups();

    if (showDebugPage) {
      DrawDebugPage(windowDimensions + debugPanelMargin, 0, debugPanelWidth,
                    windowDimensions);
    }

    if (game.dimensionTransitionTimer > 0.0f) {
      float transition = game.dimensionTransitionTimer / 1.0f;
      Color flashColor =
          game.dimensionTransitionIsExit ? snakeHeadColor : purpleColor;
      float overlayAlpha = 0.35f * (1.0f - transition);
      DrawRectangle(0, 0, windowDimensions, windowDimensions,
                    ColorAlpha(flashColor, overlayAlpha));

      const char *mainTxt =
          game.dimensionTransitionIsExit ? "PRISM CLEARED" : "PRISM CORE";
      const char *subTxt = game.dimensionTransitionIsExit
                               ? "BACK TO THE STREAM"
                               : "NEW DIMENSION LOCKED";
      int titleW = MeasureText(mainTxt, 40);
      DrawText(mainTxt, (windowDimensions - titleW) / 2,
               windowDimensions / 2 - 20, 40,
               ColorAlpha(WHITE, 0.95f * (1.0f - transition)));
      int subW = MeasureText(subTxt, 18);
      DrawText(subTxt, (windowDimensions - subW) / 2, windowDimensions / 2 + 25,
               18, ColorAlpha(cyanColor, 0.9f * (1.0f - transition)));
    }

    if (game.inTunnelDimension && game.running) {
      // Rainbow scanline
      int scanY = (int)(GetTime() * 140.0f) % (cellSize * cellCount);
      float scanHue = fmodf(GetTime() * 120.0f, 360.0f);
      DrawRectangle(offset, offset + scanY, cellSize * cellCount, 2,
                    ColorAlpha(ColorFromHSV(scanHue, 1.0f, 1.0f), 0.28f));

      // Rainbow pulsing border
      float rbHue = fmodf(GetTime() * 80.0f, 360.0f);
      DrawRectangleLinesEx(
          Rectangle{(float)offset, (float)offset, (float)cellSize * cellCount,
                    (float)cellSize * cellCount},
          4.0f,
          ColorAlpha(ColorFromHSV(rbHue, 1.0f, 1.0f),
                     0.20f * (sinf(GetTime() * 8.0f) + 1.0f)));

      // Rainbow spectrum strips (top & bottom)
      int stripSegments = 48;
      float stripW = (float)(cellSize * cellCount) / (float)stripSegments;
      for (int s = 0; s < stripSegments; s++) {
        float hue = fmodf((float)(s * 8) + (float)GetTime() * 45.0f, 360.0f);
        Color specColor = ColorFromHSV(hue, 0.85f, 1.0f);
        int segX = offset + (int)(s * stripW);
        int segW = (int)stripW + 1;
        DrawRectangle(segX, offset - 5, segW, 3, ColorAlpha(specColor, 0.55f));
        DrawRectangle(segX, offset + cellSize * cellCount + 2, segW, 3,
                      ColorAlpha(specColor, 0.55f));
      }
    } else if (game.inBossDimension) {
      // Crimson scanline
      int scanY = (int)(GetTime() * 110.0f) % (cellSize * cellCount);
      DrawRectangle(offset, offset + scanY, cellSize * cellCount, 3,
                    ColorAlpha(crimsonColor, 0.18f));

      // Pulsing crimson border
      float pulse = (sinf(GetTime() * 6.0f) + 1.0f) / 2.0f;
      DrawRectangleLinesEx(
          Rectangle{(float)offset, (float)offset, (float)cellSize * cellCount,
                    (float)cellSize * cellCount},
          4.0f, ColorAlpha(crimsonColor, 0.18f + 0.22f * pulse));

      // Top & bottom crimson strips (layer look)
      int stripSegments = 36;
      float stripW = (float)(cellSize * cellCount) / (float)stripSegments;
      for (int s = 0; s < stripSegments; s++) {
        float a = (float)s / (float)stripSegments;
        Color specColor = ColorAlpha(crimsonColor, 0.25f + 0.15f * (sinf(GetTime() * 3.0f + a * 6.28f) + 1.0f) * 0.5f);
        int segX = offset + (int)(s * stripW);
        int segW = (int)stripW + 1;
        DrawRectangle(segX, offset - 6, segW, 4, specColor);
        DrawRectangle(segX, offset + cellSize * cellCount + 3, segW, 4, specColor);
      }

      // Goal HUD
      const char *goalTxt = "GOAL: EAT THE 30-POINT PRISM AT THE END";
      int goalW = MeasureText(goalTxt, 16);
      DrawText(goalTxt, (windowDimensions - goalW) / 2, offset - 42, 16, ColorAlpha(WHITE, 0.95f));

      // Layer badge (like KT style)
      const char *layerTxt = "LAYER: CRIMSON CORE";
      int lx = offset + 8;
      int ly = offset - 36;
      DrawRectangle(lx - 8, ly - 6, 160, 28, ColorAlpha(ColorFromHSV(fmodf(GetTime()*40.0f,360.0f),0.6f,0.6f),0.06f));
      DrawText(layerTxt, lx, ly, 14, ColorAlpha(WHITE, 0.92f));
    }

    // ─── PRISM PATH SELECTION OVERLAY ────────────────────────────────────────
    if (game.awaitingDimensionChoice) {
      float t = GetTime();

      // Dim background
      DrawRectangle(0, 0, windowDimensions, windowDimensions,
                    ColorAlpha(backgroundColor, 0.88f));

      // Glowing rainbow title
      float titleHue = fmodf(t * 90.0f, 360.0f);
      Color titleCol = ColorFromHSV(titleHue, 1.0f, 1.0f);
      const char *gateTxt = "PRISM REALM GATEWAY";
      int gateW = MeasureText(gateTxt, 32);
      DrawText(gateTxt, (windowDimensions - gateW) / 2, windowDimensions / 2 - 120, 32, titleCol);

      const char *subtxt = "CHOOSE YOUR PATH";
      int subW = MeasureText(subtxt, 16);
      DrawText(subtxt, (windowDimensions - subW) / 2, windowDimensions / 2 - 78, 16,
               ColorAlpha(WHITE, 0.45f));

      // Separator
      DrawLine(windowDimensions / 2 - 200, windowDimensions / 2 - 55,
               windowDimensions / 2 + 200, windowDimensions / 2 - 55,
               ColorAlpha(WHITE, 0.12f));

      // Path rows
      struct PathRow { int key; const char *label; const char *desc; const char *extra; Color col; };
      PathRow paths[] = {
        { 1, "[1] EASY",   "Short corridor  ·  5  rainbow fruits", "",              snakeHeadColor },
        { 2, "[2] MEDIUM", "Classic corridor · 10  rainbow fruits", "",             goldColor },
        { 3, "[3] HARD",   "Brutal maze      · 18  rainbow fruits", "+ MINT BOOST", foodColor },
      };
      int rowBaseY = windowDimensions / 2 - 40;
      for (int pi = 0; pi < 3; pi++) {
        const PathRow &pr = paths[pi];
        float pulse = (sinf(t * 4.0f + pi * 1.5f) + 1.0f) / 2.0f;
        Color rowCol = ColorAlpha(pr.col, 0.75f + 0.25f * pulse);
        int descW = MeasureText(pr.desc, 14);
        int y = rowBaseY + pi * 52;
        DrawText(pr.label, (windowDimensions - 380) / 2, y, 22, rowCol);
        DrawText(pr.desc,  (windowDimensions - 380) / 2 + 120, y + 4, 14,
                 ColorAlpha(WHITE, 0.55f));
        if (pr.extra[0] != '\0') {
          DrawText(pr.extra, (windowDimensions - 380) / 2 + 120 + descW + 12, y + 5, 13,
                   ColorAlpha(mintColor, 0.85f));
        }
      }

      // Separator
      DrawLine(windowDimensions / 2 - 200, windowDimensions / 2 + 120,
               windowDimensions / 2 + 200, windowDimensions / 2 + 120,
               ColorAlpha(WHITE, 0.12f));

      float bpulse = (sinf(t * 2.8f) + 1.0f) / 2.0f;
      const char *hint = "PRESS 1, 2 OR 3 TO CHOOSE";
      int hintW = MeasureText(hint, 14);
      DrawText(hint, (windowDimensions - hintW) / 2, windowDimensions / 2 + 132,
               14, ColorAlpha(WHITE, 0.35f + 0.25f * bpulse));
    }

    if (enteringNameMode) {
      DrawRectangle(0, 0, windowDimensions, windowDimensions,
                    ColorAlpha(backgroundColor, 0.94f));
      int promptW = MeasureText("NEW HIGH SCORE!", 28);
      int subPromptW = MeasureText("ENTER YOUR NAME:", 18);

      DrawText("NEW HIGH SCORE!", (windowDimensions - promptW) / 2,
               windowDimensions / 2 - 80, 28, snakeHeadColor);
      DrawText("ENTER YOUR NAME:", (windowDimensions - subPromptW) / 2,
               windowDimensions / 2 - 30, 18, WHITE);

      string printName =
          playerInputName.empty() ? "TYPE NAME..." : playerInputName;
      int nameW = MeasureText(printName.c_str(), 32);
      Color nameColor =
          playerInputName.empty() ? ColorAlpha(WHITE, 0.2f) : foodColor;
      DrawText(printName.c_str(), (windowDimensions - nameW) / 2,
               windowDimensions / 2 + 15, 32, nameColor);

      if (!playerInputName.empty()) {
        int confirmW = MeasureText("PRESS ENTER TO CONFIRM", 14);
        DrawText("PRESS ENTER TO CONFIRM", (windowDimensions - confirmW) / 2,
                 windowDimensions / 2 + 80, 14, ColorAlpha(WHITE, 0.5f));
      }
    } else if (!game.running) {
      DrawRectangle(0, 0, windowDimensions, windowDimensions,
                    ColorAlpha(backgroundColor, 0.90f));
      int gameOverWidth = MeasureText("GAME OVER", 32);
      DrawText("GAME OVER", (windowDimensions - gameOverWidth) / 2, offset + 30,
               32, foodColor);

      int finalScoreW =
          MeasureText(TextFormat("YOUR SCORE: %i", game.score), 18);
      DrawText(TextFormat("YOUR SCORE: %i", game.score),
               (windowDimensions - finalScoreW) / 2, offset + 75, 18, WHITE);

      int leaderTitleW = MeasureText("TOP 3 LEADERBOARD", 20);
      DrawText("TOP 3 LEADERBOARD", (windowDimensions - leaderTitleW) / 2,
               windowDimensions / 2 - 40, 20, ColorAlpha(WHITE, 0.4f));

      for (int i = 0; i < 3; i++) {
        const char *rowText =
            TextFormat("#%i   %-12s   %02i", i + 1, leaderboard[i].name.c_str(),
                       leaderboard[i].score);
        int rowW = MeasureText(rowText, 22);
        Color rowColor =
            (i == 0 && leaderboard[i].score > 0)
                ? snakeHeadColor
                : (leaderboard[i].score > 0 ? WHITE : ColorAlpha(WHITE, 0.15f));
        DrawText(rowText, (windowDimensions - rowW) / 2,
                 windowDimensions / 2 + (i * 35), 22, rowColor);
      }

      int restartWidth = MeasureText("PRESS ENTER TO RESTART", 14);
      DrawText("PRESS ENTER TO RESTART", (windowDimensions - restartWidth) / 2,
               windowDimensions - offset - 40, 14, ColorAlpha(WHITE, 0.5f));
    }

    EndDrawing();
  }

  UnloadSound(eatSound);
  UnloadSound(goldSound);
  UnloadSound(dimensionSound);
  UnloadSound(dieSound);
  CloseAudioDevice();
  CloseWindow();
  return 0;
}