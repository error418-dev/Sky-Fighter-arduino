#include <Wire.h>
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// Pins: left 2, right 3, up 4, fire 5, pause/store 6, buzzer 8, LEDs 9 10 11
#define BTN_L 2
#define BTN_R 3
#define BTN_U 4
#define BTN_F 5
#define BTN_P 6
#define BUZ 8

const byte ledPin[3] = {9, 10, 11};
#define MAXE 5
#define MAXB 6
#define MAXLEVEL 20
#define NPLANES 8

// planes 0..7 : price, speed, fire delay (ms), lives, guns
const int planePrice[NPLANES] PROGMEM = {0, 150, 300, 500, 750, 1000, 1400, 2000};
const byte planeSpeed[NPLANES] PROGMEM = {3, 4, 4, 4, 5, 5, 5, 6};
const int planeDelay[NPLANES] PROGMEM = {240, 220, 200, 190, 180, 170, 160, 140};
const byte planeLives[NPLANES] PROGMEM = {3, 3, 4, 4, 5, 5, 6, 7};
const byte planeGuns[NPLANES] PROGMEM = {1, 2, 3, 2, 4, 3, 4, 4};
// shape style for each plane (0..7), body parts are chosen in drawPlane
// 0 jet, 1 swept wings, 2 delta, 3 twin tail, 4 big wings, 5 arrow, 6 stealth, 7 mothership

int px, py;
int lives, level, score, killsInLevel, killsNeeded;
int coins, hiScore;
byte owned, curPlane;
bool gameOver, won, bossLevel;
bool inFight; // true only while playing a boss level (things get smaller)
int bossX, bossHp, bossMaxHp, bossDir;
byte powerDouble, shield;

struct Obj { int x, y; bool on; byte t; int8_t dx; };
Obj en[MAXE];
Obj bul[MAXB];
Obj ebul[3];
Obj pw; // power-up: t = 0 double shot, 1 shield, 2 health (+)
unsigned long lastFrame, lastShot, lastSpawn, lastBossShot;

int pPrice(byte i) { return pgm_read_word(&planePrice[i]); }
byte pSpeed(byte i) { return pgm_read_byte(&planeSpeed[i]); }
int pDelay(byte i) { return pgm_read_word(&planeDelay[i]); }
byte pLives(byte i) { return pgm_read_byte(&planeLives[i]); }
byte pGuns(byte i) { return pgm_read_byte(&planeGuns[i]); }

void saveData() {
EEPROM.put(0, coins);
EEPROM.put(2, hiScore);
EEPROM.put(4, owned);
EEPROM.put(5, curPlane);
}

void loadData() {
EEPROM.get(0, coins);
EEPROM.get(2, hiScore);
EEPROM.get(4, owned);
EEPROM.get(5, curPlane);
if (coins < 0 || coins > 30000) coins = 0;
if (hiScore < 0 || hiScore > 30000) hiScore = 0;
if (!(owned & 1)) owned = 1;
if (curPlane >= NPLANES || !(owned & (1 << curPlane))) curPlane = 0;
}

// 3 LEDs show health: full = all 3, then 2, then 1
void showLives() {
byte maxL = pLives(curPlane);
byte n;
if (lives <= 0) n = 0;
else {
n = ((long)lives * 3 + maxL - 1) / maxL;
if (n > 3) n = 3;
if (n < 1) n = 1;
}
for (byte i = 0; i < 3; i++) digitalWrite(ledPin[i], i < n ? HIGH : LOW);
}

void beep(int f, int d) { tone(BUZ, f, d); }
bool pressed(byte pin) { return digitalRead(pin) == LOW; }

void waitRelease() {
while (pressed(BTN_F) || pressed(BTN_P) || pressed(BTN_U) || pressed(BTN_L) || pressed(BTN_R)) delay(10);
delay(80);
}

void waitFire() {
waitRelease();
while (!pressed(BTN_F)) delay(10);
waitRelease();
}

// ---- player planes: 8 different shapes, drawn at scale s (0 = small boss size, 1 = normal) ----
// x,y is the top-left; everything fits in about 11 wide and 10 tall
void drawPlane(int x, int y, byte type) {
byte big = inFight ? 0 : 1;
int w = big ? 5 : 4; // half width
int h = big ? 9 : 8; // height
int cx = x + w; // center x
// nose + body
display.fillTriangle(cx, y, cx - 2, y + h, cx + 2, y + h, WHITE);
switch (type) {
case 0: // jet: simple swept wings
display.fillTriangle(cx, y + 3, cx - w - 1, y + h, cx + w + 1, y + h, WHITE);
break;
case 1: // swept wings with wing guns
display.drawLine(cx - 1, y + 3, cx - w - 2, y + h, WHITE);
display.drawLine(cx + 1, y + 3, cx + w + 2, y + h, WHITE);
display.drawFastVLine(cx - w - 2, y + 4, h - 3, WHITE);
display.drawFastVLine(cx + w + 2, y + 4, h - 3, WHITE);
break;
case 2: // wide delta
display.fillTriangle(cx, y, cx - w - 2, y + h, cx + w + 2, y + h, WHITE);
display.drawFastVLine(cx, y - 3, 3, WHITE);
break;
case 3: // twin tail
display.fillTriangle(cx, y + 2, cx - w, y + h, cx + w, y + h, WHITE);
display.drawFastVLine(cx - w, y + h - 4, 5, WHITE);
display.drawFastVLine(cx + w, y + h - 4, 5, WHITE);
break;
case 4: // big wings with tips
display.fillTriangle(cx - 1, y + 3, cx - w - 3, y + h + 1, cx - 1, y + h, WHITE);
display.fillTriangle(cx + 1, y + 3, cx + w + 3, y + h + 1, cx + 1, y + h, WHITE);
display.drawFastVLine(cx - w - 3, y + 3, 5, WHITE);
display.drawFastVLine(cx + w + 3, y + 3, 5, WHITE);
break;
case 5: // arrow: long nose, narrow wings
display.drawFastVLine(cx, y - 3, 4, WHITE);
display.drawLine(cx - 1, y + 4, cx - w, y + h, WHITE);
display.drawLine(cx + 1, y + 4, cx + w, y + h, WHITE);
display.drawFastHLine(cx - w, y + h, 2 * w + 1, WHITE);
break;
case 6: // stealth: flat wide diamond
display.fillTriangle(cx - w - 3, y + 6, cx, y + 2, cx + w + 3, y + 6, WHITE);
display.fillTriangle(cx - w - 3, y + 6, cx, y + h + 1, cx + w + 3, y + 6, WHITE);
break;
default: // 7 mothership: wide body, 4 gun pods
display.fillRect(cx - w - 2, y + 4, 2 * w + 5, 4, WHITE);
display.drawFastVLine(cx - w - 2, y + 1, 4, WHITE);
display.drawFastVLine(cx - 2, y + 1, 4, WHITE);
display.drawFastVLine(cx + 2, y + 1, 4, WHITE);
display.drawFastVLine(cx + w + 2, y + 1, 4, WHITE);
display.drawFastHLine(cx - 2, y + h + 1, 5, WHITE);
break;
}
}

// ---- enemies (nose pointing down), 3 shapes, big or small ----
void drawEnemy(int x, int y, byte t) {
if (inFight) {
if (t == 0) {
display.fillTriangle(x, y, x + 7, y, x + 3, y + 6, WHITE);
} else if (t == 1) {
display.fillTriangle(x + 3, y + 6, x + 2, y + 1, x + 4, y + 1, WHITE);
display.drawFastHLine(x - 1, y, 9, WHITE);
} else {
display.fillTriangle(x + 3, y + 7, x + 2, y, x + 4, y, WHITE);
display.drawFastHLine(x, y + 2, 7, WHITE);
}
} else {
if (t == 0) {
display.fillTriangle(x, y, x + 10, y, x + 5, y + 8, WHITE);
display.drawFastHLine(x - 1, y + 1, 12, WHITE);
} else if (t == 1) {
display.fillTriangle(x + 5, y + 9, x + 3, y + 1, x + 7, y + 1, WHITE);
display.drawLine(x + 4, y + 4, x - 1, y, WHITE);
display.drawLine(x + 6, y + 4, x + 11, y, WHITE);
display.drawFastHLine(x - 1, y, 13, WHITE);
} else {
display.fillTriangle(x + 5, y + 10, x + 3, y, x + 7, y, WHITE);
display.drawFastHLine(x, y + 2, 11, WHITE);
display.drawFastVLine(x + 5, y - 2, 2, WHITE);
}
}
}

// ---- short intro animation (about 1.5 seconds) ----
void introAnimation() {
byte sx[8], sy[8];
for (byte i = 0; i < 8; i++) { sx[i] = random(0, 128); sy[i] = random(0, 64); }
for (byte f = 0; f < 25; f++) {
display.clearDisplay();
for (byte i = 0; i < 8; i++) {
sy[i] += 3;
if (sy[i] > 63) { sy[i] = 0; sx[i] = random(0, 128); }
display.drawPixel(sx[i], sy[i], WHITE);
}
int y = 70 - f * 2;
if (y < 36) y = 36;
drawPlane(56, y, curPlane);
display.setTextSize(1);
display.setTextColor(WHITE);
if (f > 8) {
display.setCursor(30, 12);
display.print(F("SKY FIGHTER"));
}
display.display();
if (f % 8 == 0) beep(500 + f * 30, 40);
delay(40);
}
beep(1100, 100);
delay(150);
beep(1400, 150);
delay(300);
}

void startLevel(int l) {
level = l;
killsInLevel = 0;
killsNeeded = 6 + l * 2;
bossLevel = (l % 5 == 0);
inFight = bossLevel;
for (byte i = 0; i < MAXE; i++) en[i].on = false;
for (byte i = 0; i < MAXB; i++) bul[i].on = false;
for (byte i = 0; i < 3; i++) ebul[i].on = false;
pw.on = false;
px = 58;
py = 52;
if (bossLevel) {
bossX = 50;
// easy first bosses: level 5 = 12 hp, level 10 = 20 hp, then it grows faster
byte n = l / 5; // 1, 2, 3, 4
bossMaxHp = (n <= 2) ? (4 + n * 8) : (20 + (n - 2) * 14);
bossHp = bossMaxHp;
bossDir = (n <= 2) ? 1 : 2; // slower boss at first
killsNeeded = 9999;
}
display.clearDisplay();
display.setTextSize(2);
display.setTextColor(WHITE);
display.setCursor(20, 14);
if (bossLevel) display.print(F("BOSS"));
else { display.print(F("LEVEL ")); display.print(l); }
display.display();
beep(1000, 150);
delay(700);
}

void newGame() {
lives = pLives(curPlane);
score = 0;
gameOver = false;
won = false;
powerDouble = 0;
shield = 0;
showLives();
startLevel(1);
}

void hit() {
if (shield > 0) { beep(300, 60); return; }
lives--;
showLives();
beep(120, 300);
shield = 30;
if (lives <= 0) gameOver = true;
}

void spawnEnemy() {
int maxOn = 2 + level / 3;
if (maxOn > MAXE) maxOn = MAXE;
int count = 0;
for (byte i = 0; i < MAXE; i++) if (en[i].on) count++;
if (count >= maxOn) return;
for (byte i = 0; i < MAXE; i++) {
if (!en[i].on) {
en[i].x = random(4, 114);
en[i].y = 10;
en[i].on = true;
byte r = random(0, 10);
if (level >= 8 && r < 3) en[i].t = 2;
else if (level >= 3 && r < 6) en[i].t = 1;
else en[i].t = 0;
en[i].dx = random(0, 2) ? 2 : -2;
return;
}
}
}

void addCoins(int c) {
coins += c;
if (coins > 30000) coins = 30000;
}

void killEnemy(byte i) {
en[i].on = false;
score += 10 + level;
killsInLevel++;
addCoins(2 + level / 4);
beep(800, 50);
if (!pw.on) {
byte r = random(0, 100);
if (r < 12) {
pw.x = en[i].x + 3;
pw.y = en[i].y;
pw.on = true;
pw.t = random(0, 2); // double shot or shield
} else if (r < 20 && lives < pLives(curPlane)) {
pw.x = en[i].x + 3;
pw.y = en[i].y;
pw.on = true;
pw.t = 2; // health pickup (only drops if hurt)
}
}
}

void drawGame() {
display.clearDisplay();
display.setTextSize(1);
display.setTextColor(WHITE);
display.setCursor(0, 0);
display.print('L'); display.print(level);
display.print(F(" S")); display.print(score);
display.print(F(" $")); display.print(coins);
if (!bossLevel) { display.print(F(" K")); display.print(killsNeeded - killsInLevel); }
if (shield == 0 || (shield % 4) < 2) drawPlane(px, py, curPlane);
if (shield > 0) display.drawCircle(px + (inFight ? 4 : 5), py + (inFight ? 4 : 5), inFight ? 8 : 10, WHITE);
for (byte i = 0; i < MAXE; i++)
if (en[i].on) drawEnemy(en[i].x, en[i].y, en[i].t);
if (bossLevel && bossHp > 0) {
display.fillRect(bossX, 12, 28, 10, WHITE);
display.fillRect(bossX + 4, 22, 20, 4, WHITE);
display.fillRect(bossX + 6, 15, 4, 3, BLACK);
display.fillRect(bossX + 18, 15, 4, 3, BLACK);
int w = (long)bossHp * 28 / bossMaxHp;
if (w > 28) w = 28;
display.drawRect(bossX, 9, 28, 3, WHITE);
display.fillRect(bossX, 9, w, 3, WHITE);
}
for (byte i = 0; i < MAXB; i++)
if (bul[i].on) display.fillRect(bul[i].x, bul[i].y, 1, 3, WHITE);
for (byte i = 0; i < 3; i++)
if (ebul[i].on) display.fillRect(ebul[i].x, ebul[i].y, 2, 3, WHITE);
if (pw.on) {
display.drawCircle(pw.x + 3, pw.y + 3, 4, WHITE);
display.setCursor(pw.x + 1, pw.y);
if (pw.t == 0) display.print('D');
else if (pw.t == 1) display.print('S');
else display.print('+');
}
display.display();
}

// ---- store ----
void openStore() {
bool wasFight = inFight;
inFight = false; // always show big planes in the store
byte sel = curPlane;
waitRelease();
while (true) {
display.clearDisplay();
display.fillRect(0, 0, 128, 12, WHITE);
display.setTextColor(BLACK);
display.setTextSize(1);
display.setCursor(4, 2);
display.print(F("** STORE **"));
display.setCursor(86, 2);
display.print('$');
display.print(coins);
display.setTextColor(WHITE);
display.drawRect(0, 14, 128, 50, WHITE);
display.setCursor(5, 28);
display.print('<');
display.setCursor(117, 28);
display.print('>');
drawPlane(56, 24, sel);
display.setCursor(6, 42);
display.print(F("PLANE "));
display.print(sel + 1);
display.print(F("/8 GUNS "));
display.print(pGuns(sel));
display.setCursor(6, 53);
display.print(F("HP "));
display.print(pLives(sel));
display.setCursor(44, 53);
if (owned & (1 << sel)) display.print(sel == curPlane ? F("EQUIPPED") : F("FIRE:USE"));
else { display.print(F("BUY $")); display.print(pPrice(sel)); }
display.display();

if (pressed(BTN_L)) { sel = (sel + NPLANES - 1) % NPLANES; beep(600, 30); waitRelease(); }
if (pressed(BTN_R)) { sel = (sel + 1) % NPLANES; beep(600, 30); waitRelease(); }
if (pressed(BTN_F)) {
if (owned & (1 << sel)) {
curPlane = sel;
beep(1200, 80);
} else if (coins >= pPrice(sel)) {
coins -= pPrice(sel);
owned |= (1 << sel);
curPlane = sel;
beep(1500, 150);
} else {
beep(150, 200);
}
saveData();
waitRelease();
}
if (pressed(BTN_U) || pressed(BTN_P)) { waitRelease(); break; }
}
inFight = wasFight;
if (lives > pLives(curPlane)) lives = pLives(curPlane);
showLives();
}

void titleScreen() {
inFight = false;
while (true) {
display.clearDisplay();
display.setTextColor(WHITE);
display.setTextSize(1);
display.drawRect(0, 0, 128, 64, WHITE);
display.setCursor(30, 5);
display.print(F("SKY FIGHTER"));
drawPlane(56, 17, curPlane);
display.setCursor(6, 32);
display.print(F("HI ")); display.print(hiScore);
display.setCursor(76, 32);
display.print('$'); display.print(coins);
display.setCursor(6, 43);
display.print(F("FIRE = play"));
display.setCursor(6, 53);
display.print(F("UP = store"));
display.display();
if (pressed(BTN_F)) { waitRelease(); return; }
if (pressed(BTN_U)) openStore();
delay(30);
}
}

void endRun(bool win) {
inFight = false;
if (score > hiScore) hiScore = score;
saveData();
display.clearDisplay();
display.setTextColor(WHITE);
display.setTextSize(1);
display.drawRect(0, 0, 128, 64, WHITE);
display.setCursor(30, 6);
display.print(win ? F("YOU WIN!") : F("GAME OVER"));
display.setCursor(10, 22);
display.print(F("Score ")); display.print(score);
display.setCursor(10, 33);
display.print(F("Best ")); display.print(hiScore);
display.setCursor(10, 44);
display.print(F("Coins ")); display.print(coins);
display.display();
delay(800);
waitFire();
}

void setup() {
for (byte i = 0; i < 3; i++) pinMode(ledPin[i], OUTPUT);
pinMode(BUZ, OUTPUT);
pinMode(BTN_L, INPUT_PULLUP);
pinMode(BTN_R, INPUT_PULLUP);
pinMode(BTN_U, INPUT_PULLUP);
pinMode(BTN_F, INPUT_PULLUP);
pinMode(BTN_P, INPUT_PULLUP);
if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
pinMode(LED_BUILTIN, OUTPUT);
while (true) {
digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
delay(100);
}
}
randomSeed(analogRead(A0));
loadData();
introAnimation();
titleScreen();
newGame();
}

void fireGuns() {
byte guns = pGuns(curPlane);
if (powerDouble > 0 && guns < 4) guns++;
int offs[4];
int c = inFight ? 4 : 5; // plane center offset
if (guns == 1) { offs[0] = c; }
else if (guns == 2) { offs[0] = c - 5; offs[1] = c + 5; }
else if (guns == 3) { offs[0] = c - 6; offs[1] = c; offs[2] = c + 6; }
else { offs[0] = c - 7; offs[1] = c - 3; offs[2] = c + 3; offs[3] = c + 7; }
byte placed = 0;
for (byte i = 0; i < MAXB && placed < guns; i++) {
if (!bul[i].on) {
bul[i].on = true;
bul[i].x = px + offs[placed];
bul[i].y = py - 2;
placed++;
}
}
}

void loop() {
if (gameOver) { endRun(false); titleScreen(); newGame(); return; }
if (won) { addCoins(100); endRun(true); titleScreen(); newGame(); return; }

if (pressed(BTN_P)) {
openStore();
saveData();
lastFrame = millis();
return;
}
if (millis() - lastFrame < 33) return;
lastFrame = millis();

// sizes depend on boss fight or not
byte pw_ = inFight ? 9 : 10; // player width
byte ph_ = inFight ? 8 : 9; // player height
byte ew_ = inFight ? 7 : 10; // enemy width
byte eh_ = inFight ? 6 : 9; // enemy height

byte spd = pSpeed(curPlane);
if (pressed(BTN_L)) px -= spd;
if (pressed(BTN_R)) px += spd;
if (pressed(BTN_U)) py -= 2;
else if (py < (inFight ? 54 : 52)) py += 1;
if (py < 36) py = 36;
if (px < 4) px = 4;
if (px > 114 - pw_) px = 114 - pw_;
if (shield > 0) shield--;
if (powerDouble > 0) powerDouble--;

if (pressed(BTN_F) && millis() - lastShot > (unsigned long)pDelay(curPlane)) {
fireGuns();
lastShot = millis();
beep(1500, 20);
}

for (byte i = 0; i < MAXB; i++) {
if (bul[i].on) {
bul[i].y -= 5;
if (bul[i].y < 8) bul[i].on = false;
}
}

if (!bossLevel) {
long gap = 1400 - level * 55;
if (gap < 450) gap = 450;
if ((long)(millis() - lastSpawn) > gap) {
spawnEnemy();
lastSpawn = millis();
}
}

for (byte i = 0; i < MAXE; i++) {
if (!en[i].on) continue;
if (en[i].t == 0) en[i].y += 1;
else if (en[i].t == 1) {
en[i].y += 1;
en[i].x += en[i].dx;
if (en[i].x < 3 || en[i].x > 114) en[i].dx = -en[i].dx;
} else en[i].y += 2;
if (en[i].y > 62) { en[i].on = false; continue; }
for (byte j = 0; j < MAXB; j++) {
if (bul[j].on &&
bul[j].x + 1 >= en[i].x && bul[j].x <= en[i].x + ew_ &&
bul[j].y <= en[i].y + eh_ && bul[j].y + 3 >= en[i].y) {
bul[j].on = false;
killEnemy(i);
break;
}
}
if (!en[i].on) continue;
if (en[i].x + ew_ >= px && en[i].x <= px + pw_ &&
en[i].y + eh_ >= py && en[i].y <= py + ph_) {
en[i].on = false;
hit();
}
}

byte maxShots = 1 + level / 6;
if (maxShots > 3) maxShots = 3;
if (!bossLevel && random(0, 100) < 2 + level) {
byte i = random(0, MAXE);
if (en[i].on) {
for (byte k = 0; k < maxShots; k++) {
if (!ebul[k].on) {
ebul[k].x = en[i].x + 4;
ebul[k].y = en[i].y + eh_;
ebul[k].dx = 0;
ebul[k].on = true;
break;
}
}
}
}

if (bossLevel && bossHp > 0) {
bossX += bossDir;
if (bossX < 2 || bossX > 98) bossDir = -bossDir;
for (byte j = 0; j < MAXB; j++) {
if (bul[j].on &&
bul[j].x + 1 >= bossX && bul[j].x <= bossX + 28 &&
bul[j].y <= 26 && bul[j].y + 3 >= 12) {
bul[j].on = false;
bossHp--;
beep(500, 20);
if (bossHp <= 0) {
score += 100 + level * 5;
addCoins(25 + level);
lives = pLives(curPlane); // boss killed: health fully restored
showLives();
beep(400, 400);
if (level >= MAXLEVEL) won = true;
else startLevel(level + 1);
return;
}
}
}
// boss shooting: slow and only 1 bullet for the first two bosses
byte bn = level / 5;
unsigned long bossGap = (bn <= 2) ? 1800 : (1500 - bn * 100);
if (millis() - lastBossShot > bossGap) {
lastBossShot = millis();
byte shots = (bn <= 2) ? 1 : 3;
for (byte k = 0; k < shots; k++) {
if (!ebul[k].on) {
ebul[k].x = bossX + 14 + (shots == 1 ? 0 : (k - 1) * 10);
ebul[k].y = 26;
ebul[k].dx = (shots == 1) ? 0 : (int8_t)(k - 1);
ebul[k].on = true;
}
}
}
if (bossX + 28 >= px && bossX <= px + pw_ && 26 >= py) hit();
}

for (byte k = 0; k < 3; k++) {
if (!ebul[k].on) continue;
ebul[k].y += (bossLevel && level <= 10) ? 2 : 3;
ebul[k].x += ebul[k].dx;
if (ebul[k].y > 63 || ebul[k].x < 0 || ebul[k].x > 126) ebul[k].on = false;
else if (ebul[k].x + 2 >= px && ebul[k].x <= px + pw_ &&
ebul[k].y + 3 >= py && ebul[k].y <= py + ph_) {
ebul[k].on = false;
hit();
}
}

if (pw.on) {
pw.y += 2;
if (pw.y > 62) pw.on = false;
else if (pw.x + 6 >= px && pw.x <= px + pw_ && pw.y + 6 >= py && pw.y <= py + ph_) {
pw.on = false;
if (pw.t == 0) powerDouble = 250;
else if (pw.t == 1) shield = (curPlane >= 6) ? 250 : 150;
else {
if (lives < pLives(curPlane)) lives++; // +1 health
showLives();
}
beep(1800, 100);
}
}

if (!bossLevel && killsInLevel >= killsNeeded) {
addCoins(5 + level);
if (level >= MAXLEVEL) won = true;
else startLevel(level + 1);
return;
}

drawGame();
}
