// games.cpp - two self-playing games. The bot plays; you can cheer (tap).
//   Snake: shortest path to the food, but only if it can still reach its own tail
//          afterwards; otherwise it heads for the most open space. A small random
//          mistake rate keeps it beatable, so it sometimes loses and sulks.
//   Bricks: the paddle aims where it predicts the ball will land, with a speed limit,
//           a reaction delay and aiming error, so it misses now and then.
#include "deskbot.h"

// ============================== SNAKE ==============================
static const int SW = 32, SH = 16, CELLS = SW * SH;     // 4x4 px cells
static uint16_t snake[CELLS];                           // snake[0] = head
static int snakeLen = 0;
static bool occ[CELLS];
static uint16_t food = 0;
static uint32_t snakeNext = 0, snakeDeadAt = 0;
static bool snakeDead = false;
static int snakeScore = 0;
static int16_t prevCell[CELLS];
static uint16_t bfsQ[CELLS];
static const int DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 };   // 0 right, 1 down, 2 left, 3 up

// ---------------- Phone control ----------------
bool gameManual = false;                 // true = you steer from the phone
static int snakeDir = 0;                 // current heading
static int8_t dirQ[2] = { -1, -1 };      // up to two queued turns (quick swipes are not lost)
static float padManual = 64;

void gameControl(int dir, int pad) {
  if (dir >= 0 && dir < 4) {
    if (dirQ[0] < 0) dirQ[0] = dir;
    else if (dirQ[1] < 0) dirQ[1] = dir;
  }
  if (pad >= 0) padManual = constrain((float)pad, 10.0f, 118.0f);
}

static inline int cellX(uint16_t c) { return c % SW; }
static inline int cellY(uint16_t c) { return c / SW; }
static int neighbour(uint16_t c, int d) {
  int x = cellX(c) + DX[d], y = cellY(c) + DY[d];
  if (x < 0 || x >= SW || y < 0 || y >= SH) return -1;
  return y * SW + x;
}

static void placeFood() {
  for (int tries = 0; tries < 2000; tries++) {
    uint16_t c = random(CELLS);
    if (!occ[c]) { food = c; return; }
  }
}

void snakeStart() {
  memset(occ, 0, sizeof(occ));
  snakeLen = 3;
  for (int i = 0; i < snakeLen; i++) { snake[i] = (SH / 2) * SW + (8 - i); occ[snake[i]] = true; }
  placeFood();
  snakeDead = false;
  snakeScore = 0;
  snakeDir = 0; dirQ[0] = dirQ[1] = -1;
  snakeNext = millis() + 400;
}

// BFS from start to goal; blocked = occupied cells (the tail cell counts as free).
// Returns path length or -1. prevCell[] holds the path.
static int bfs(uint16_t start, uint16_t goal, const bool* blocked, uint16_t tailFree) {
  for (int i = 0; i < CELLS; i++) prevCell[i] = -1;
  int qh = 0, qt = 0;
  bfsQ[qt++] = start;
  prevCell[start] = start;
  while (qh < qt) {
    uint16_t c = bfsQ[qh++];
    if (c == goal) {
      int len = 0;
      for (uint16_t p = goal; p != start; p = prevCell[p]) len++;
      return len;
    }
    for (int d = 0; d < 4; d++) {
      int n = neighbour(c, d);
      if (n < 0 || prevCell[n] != -1) continue;
      if (blocked[n] && n != tailFree && n != goal) continue;
      prevCell[n] = c;
      bfsQ[qt++] = n;
    }
  }
  return -1;
}

static int floodArea(uint16_t start, const bool* blocked) {
  static bool seen[CELLS];
  memset(seen, 0, sizeof(seen));
  int qh = 0, qt = 0, count = 0;
  bfsQ[qt++] = start; seen[start] = true;
  while (qh < qt) {
    uint16_t c = bfsQ[qh++]; count++;
    for (int d = 0; d < 4; d++) {
      int n = neighbour(c, d);
      if (n < 0 || seen[n] || blocked[n]) continue;
      seen[n] = true; bfsQ[qt++] = n;
    }
  }
  return count;
}

// first step of the BFS path toward goal
static int firstStep(uint16_t start, uint16_t goal) {
  uint16_t p = goal;
  while (prevCell[p] != start) p = prevCell[p];
  return p;
}

// Is it safe to eat? Simulate the path, then check the head can still reach the tail.
static bool pathIsSafe(int pathLen) {
  static uint16_t path[CELLS];
  int n = 0;
  for (uint16_t p = food; p != snake[0]; p = prevCell[p]) path[n++] = p;   // reversed
  static uint16_t sim[CELLS];
  static bool socc[CELLS];
  int len = snakeLen;
  memcpy(sim, snake, sizeof(uint16_t) * len);
  memcpy(socc, occ, sizeof(occ));
  for (int i = n - 1; i >= 0; i--) {
    bool eating = (i == 0);
    if (!eating) { socc[sim[len - 1]] = false; }
    else if (len < CELLS) len++;
    memmove(sim + 1, sim, sizeof(uint16_t) * (len - 1));
    sim[0] = path[i];
    socc[sim[0]] = true;
  }
  (void)pathLen;
  int r = bfs(sim[0], sim[len - 1], socc, sim[len - 1]);
  return r > 0;
}

static int chooseMove() {
  uint16_t head = snake[0], tail = snake[snakeLen - 1];
  // occasional mistake: any move that doesn't crash immediately
  if (random(100) < 3) {
    int opts[4], k = 0;
    for (int d = 0; d < 4; d++) { int n = neighbour(head, d); if (n >= 0 && (!occ[n] || n == tail)) opts[k++] = n; }
    if (k) return opts[random(k)];
  }
  int len = bfs(head, food, occ, tail);
  if (len > 0 && pathIsSafe(len)) {
    bfs(head, food, occ, tail);                 // pathIsSafe reused prevCell; rebuild
    return firstStep(head, food);
  }
  // no safe path: go where there is the most room, prefer toward the tail
  int best = -1, bestArea = -1;
  for (int d = 0; d < 4; d++) {
    int n = neighbour(head, d);
    if (n < 0 || (occ[n] && n != tail)) continue;
    occ[tail] = false;
    bool was = occ[n]; occ[n] = true;
    int area = floodArea(n, occ);
    occ[n] = was; occ[tail] = true;
    if (bfs(n, tail, occ, tail) > 0) area += 50;
    if (area > bestArea) { bestArea = area; best = n; }
  }
  return best;
}

// returns: 0 running, 1 game over (score in *score)
int snakeTick(uint32_t now, int* score) {
  *score = snakeScore;
  if (snakeDead) return (now - snakeDeadAt > 1200) ? 1 : 0;
  if (now < snakeNext) return 0;
  snakeNext = now + (gameManual ? max(85, 150 - snakeLen * 2) : max(45, 110 - snakeLen * 2));

  int next;
  if (gameManual) {
    if (dirQ[0] >= 0) {
      if (dirQ[0] != (snakeDir + 2) % 4) snakeDir = dirQ[0];   // no turning back into yourself
      dirQ[0] = dirQ[1]; dirQ[1] = -1;
    }
    next = neighbour(snake[0], snakeDir);
  } else {
    next = chooseMove();
    for (int d = 0; d < 4; d++) if (next >= 0 && neighbour(snake[0], d) == next) snakeDir = d;
  }
  uint16_t tail = snake[snakeLen - 1];
  if (next < 0 || (occ[next] && next != tail)) {
    snakeDead = true; snakeDeadAt = now;
    return 0;
  }
  bool eat = (next == food);
  if (!eat) { occ[tail] = false; }
  else if (snakeLen < CELLS) snakeLen++;
  memmove(snake + 1, snake, sizeof(uint16_t) * (snakeLen - 1));
  snake[0] = next;
  occ[next] = true;
  if (eat) { snakeScore++; placeFood(); }
  return 0;
}

void snakeDraw(uint32_t now) {
  bool show = !snakeDead || ((now - snakeDeadAt) / 150) % 2 == 0;   // blink when dead
  if (show) {
    for (int i = snakeLen - 1; i >= 0; i--) {
      int x = cellX(snake[i]) * 4, y = cellY(snake[i]) * 4;
      if (i == 0) u8g2.drawBox(x, y, 4, 4);
      else        u8g2.drawBox(x, y, 3, 3);
    }
  }
  if ((now / 200) % 4 != 0) {                    // food blinks a little
    int fx = cellX(food) * 4, fy = cellY(food) * 4;
    u8g2.drawPixel(fx + 1, fy); u8g2.drawPixel(fx + 2, fy);
    u8g2.drawBox(fx, fy + 1, 4, 2);
    u8g2.drawPixel(fx + 1, fy + 3); u8g2.drawPixel(fx + 2, fy + 3);
  }
  u8g2.setFont(u8g2_font_4x6_tf);
  char b[8]; snprintf(b, sizeof(b), "%d", snakeScore);
  u8g2.setDrawColor(2);
  u8g2.drawStr(124 - u8g2.getStrWidth(b), 6, b);
  u8g2.setDrawColor(1);
}

// ============================== BRICKS ==============================
static const int BR_COLS = 8, BR_ROWS = 4;
static bool bricks[BR_ROWS][BR_COLS];
static float padX = 64, padTarget = 64, ballX, ballY, ballVX, ballVY, ballSpeed;
static int bricksLeft = 0, bricksScore = 0, lives = 3, level = 1;
static uint32_t bricksLast = 0, aimNext = 0, serveAt = 0, clearedAt = 0;
static bool serving = true;

static void bricksReset() {
  for (int r = 0; r < BR_ROWS; r++) for (int c = 0; c < BR_COLS; c++) bricks[r][c] = true;
  bricksLeft = BR_ROWS * BR_COLS;
}

static void serve(uint32_t now) {
  serving = true;
  serveAt = now + 700;
  ballX = padX; ballY = 56;
  float a = random(-50, 51) / 100.0f;
  ballVX = sinf(a); ballVY = -cosf(a);
}

void bricksStart() {
  bricksReset();
  bricksScore = 0; lives = 3; level = 1;
  ballSpeed = 70;                                // px per second
  padX = padTarget = padManual = 64;
  bricksLast = millis();
  clearedAt = 0;
  serve(bricksLast);
}

static float predictLanding() {                  // follow the ball with wall bounces
  float x = ballX, y = ballY, vx = ballVX, vy = ballVY;
  for (int i = 0; i < 400 && y < 58; i++) {
    x += vx * 2; y += vy * 2;
    if (x < 1)   { x = 1;   vx = -vx; }
    if (x > 126) { x = 126; vx = -vx; }
    if (y < 1)   { y = 1;   vy = -vy; }
  }
  return x;
}

// returns: 0 running, 1 game over; *event: 1 = brick hit, 2 = life lost, 3 = level cleared
int bricksTick(uint32_t now, int* score, int* event) {
  float dt = (now - bricksLast) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  bricksLast = now;
  *event = 0;
  *score = bricksScore;

  // paddle AI: re-aim every ~150 ms with some error; limited speed
  if (gameManual) {
    padTarget = padManual;
  } else if (now >= aimNext) {
    aimNext = now + 120 + random(80);
    if (ballVY > 0) padTarget = predictLanding() + random(-7, 8);
    else            padTarget = 64 + (ballX - 64) * 0.4f;
  }
  float maxMove = (gameManual ? 260 : 75) * dt;
  padX += constrain(padTarget - padX, -maxMove, maxMove);
  padX = constrain(padX, 10.0f, 118.0f);

  if (clearedAt) {
    if (now - clearedAt < 1500) return 0;
    clearedAt = 0; level++; ballSpeed *= 1.1f; bricksReset(); serve(now);
  }
  if (serving) {
    ballX = padX;
    if (now < serveAt) return 0;
    serving = false;
  }

  ballX += ballVX * ballSpeed * dt;
  ballY += ballVY * ballSpeed * dt;
  if (ballX < 1)   { ballX = 1;   ballVX = fabsf(ballVX); }
  if (ballX > 126) { ballX = 126; ballVX = -fabsf(ballVX); }
  if (ballY < 1)   { ballY = 1;   ballVY = fabsf(ballVY); }

  // paddle
  if (ballVY > 0 && ballY >= 58 && ballY <= 61 && fabsf(ballX - padX) <= 11) {
    float off = (ballX - padX) / 11.0f;          // -1..1
    float a = off * 1.0f;
    ballVX = sinf(a); ballVY = -cosf(a);
  }
  // bricks
  int c = ((int)ballX - 4) / 15, r = ((int)ballY - 6) / 6;
  if (ballX >= 4 && ballY >= 6 && c >= 0 && c < BR_COLS && r >= 0 && r < BR_ROWS && bricks[r][c]) {
    bricks[r][c] = false; bricksLeft--; bricksScore++;
    ballVY = -ballVY;
    *event = 1;
    if (bricksLeft == 0) { clearedAt = now; *event = 3; }
  }
  // missed
  if (ballY > 64) {
    lives--;
    *event = 2;
    if (lives <= 0) return 1;
    serve(now);
  }
  return 0;
}

void bricksDraw(uint32_t now) {
  for (int r = 0; r < BR_ROWS; r++)
    for (int c = 0; c < BR_COLS; c++)
      if (bricks[r][c]) u8g2.drawBox(4 + c * 15, 6 + r * 6, 14, 4);
  u8g2.drawBox((int)padX - 10, 60, 20, 2);
  u8g2.drawBox((int)ballX - 1, (int)ballY - 1, 2, 2);
  for (int i = 0; i < lives; i++) u8g2.drawDisc(124 - i * 5, 1, 1);
  u8g2.setFont(u8g2_font_4x6_tf);
  char b[8]; snprintf(b, sizeof(b), "%d", bricksScore);
  u8g2.drawStr(1, 5, b);
  if (clearedAt && (now / 200) % 2) drawSparkle(64, 32, 4);
}

int snakeScoreNow() { return snakeScore; }
int bricksScoreNow() { return bricksScore; }
