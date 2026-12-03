#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

// ВОЗВРАЩАЕМ ПОЛНЫЙ БУФЕР (_F_), так как _1_ глючит в Wokwi!
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

const int btnSel = 2;
bool lastButtonState = HIGH;
short now = 1;
const int totalGames = 3;

void drawMenu();
void JumpDino();
void GuesNum();
void ReacTest();

// Проверка нейтрали джойстика
bool stickNeutral() {
  int x = analogRead(A0), y = analogRead(A1);
  return (x > 200 && x < 800 && y > 200 && y < 800);
}
void waitNeutral() { while (!stickNeutral()) delay(10); }

// Ожидание выхода из игры
void waitExitButton() {
  while (digitalRead(btnSel) == LOW) delay(10);
  while (digitalRead(btnSel) == HIGH) delay(10);
  delay(200);
  lastButtonState = HIGH;
}

void setup() {
  // Serial.begin(115200); // Не нужно, экономим память
  u8g2.begin();
  u8g2.setPowerSave(0);
  pinMode(btnSel, INPUT_PULLUP);
  randomSeed(micros());
  
  // Обязательный первый кадр
  drawMenu();
  delay(100);
}

// Антидребезг для меню
unsigned long lastMenuChange = 0;
const int MENU_DELAY = 400; // Увеличен, чтобы не было мерцания

void loop() {
  int xVal = analogRead(A0);
  int yVal = analogRead(A1);
  bool currentButtonState = digitalRead(btnSel);

  // 1. Переключение меню
  if (millis() - lastMenuChange > MENU_DELAY) {
    if (xVal < 200) { // Влево (порог расширен для Wokwi)
      now++;
      if (now > totalGames) now = 1;
      drawMenu();
      waitNeutral(); // Ждем отпускания стика
      lastMenuChange = millis();
    } else if (xVal > 800) { // Вправо
      now--;
      if (now < 1) now = totalGames;
      drawMenu();
      waitNeutral();
      lastMenuChange = millis();
    }
  }

  // 2. Запуск игры
  bool gameStarted = false;
  if (yVal < 200) { // Вниз (наклон)
    waitNeutral();
    gameStarted = true;
  }
  
  if (lastButtonState == HIGH && currentButtonState == LOW) {
    waitNeutral();
    gameStarted = true;
  }
  lastButtonState = currentButtonState;

  // 3. Запуск выбранной игры
  if (gameStarted) {
    if (now == 1) JumpDino();
    else if (now == 2) GuesNum();
    else if (now == 3) ReacTest();

    // Страховка от залипания кнопки
    while (digitalRead(btnSel) == LOW) delay(10);
    lastButtonState = HIGH;
    waitNeutral();
    
    drawMenu();
    lastMenuChange = millis();
  }

  delay(10);
}

// ==========================================
// 1. ГЛАВНОЕ МЕНЮ (Строгое выравнивание)
// ==========================================
void drawMenu() {
  u8g2.clearBuffer();

  // Верхняя панель (шрифт 5x8, чтобы точно влезло в 128 пикселей)
  u8g2.setFont(u8g2_font_5x8_tf);
  u8g2.drawStr(2, 8, "Venky.Games Lite");
  u8g2.drawStr(84, 8, "HandSC"); // Сдвинуто вправо
  u8g2.drawLine(0, 10, 128, 10);

  // Центральная часть (название игры)
  const char* title = "???";
  switch (now) {
    case 1: title = "Jump Dino"; break;
    case 2: title = "Guess Num"; break;
    case 3: title = "Reaction";  break;
  }

  u8g2.setFont(u8g2_font_10x20_tf);
  int width = u8g2.getStrWidth(title);
  u8g2.drawStr((128 - width) / 2, 35, title);

  // Стрелки
  u8g2.drawStr(2, 35, "<");
  u8g2.drawStr(118, 35, ">");

  // Нижняя панель
  u8g2.setFont(u8g2_font_6x10_mf);
  u8g2.drawStr(2, 63, "Dev: TDD Games");

  u8g2.sendBuffer();
}

// ==========================================
// 2. ИГРА JUMP DINE
// ==========================================

void JumpDino() {
  short hearts = 3;
  int score = 0;
  
  // Переменные динозаврика
  int dinoY = 40;              // Позиция по Y (40 = на земле)
  int dinoVelocity = 0;        // Скорость прыжка
  const int groundY = 40;      // Уровень земли
  const int jumpForce = -9;    // Сила прыжка
  const int gravity = 1;       // Гравитация

  // Переменные кактуса
  int cactusX = 128;           // Начинаем за правым краем
  const int cactusWidth = 6;
  const int cactusHeight = 12;

  // Таймеры
  unsigned long lastMoveTime = millis();
  unsigned long lastCactusTime = millis();
  const int moveSpeed = 30;    // Скорость передвижения (меньше = быстрее)
  int currentMoveSpeed = moveSpeed;

  waitNeutral();

  while (hearts > 0) {
    // === 1. Управление (Прыжок) ===
    int yVal = analogRead(A1);
    if (yVal < 200 && dinoY == groundY) {
      dinoVelocity = jumpForce; // Прыжок
      waitNeutral();            // Ждем отпускания стика, чтобы не прыгал бесконечно
    }

    // === 2. Физика динозаврика ===
    if (dinoY < groundY || dinoVelocity < 0) {
      dinoVelocity += gravity;
      dinoY += dinoVelocity;
      if (dinoY >= groundY) {
        dinoY = groundY;
        dinoVelocity = 0;
      }
    }

    // === 3. Движение кактуса ===
    if (millis() - lastMoveTime > currentMoveSpeed) {
      lastMoveTime = millis();
      cactusX -= 4; // Скорость кактуса

      // Если кактус ушел за левый край — генерируем новый
      if (cactusX < -cactusWidth) {
        cactusX = 128 + random(20, 100); // Случайная пауза перед новым кактусом
        score++;
        
        // Ускорение игры каждые 5 очков
        if (score % 5 == 0 && currentMoveSpeed > 15) {
          currentMoveSpeed -= 2; 
        }
      }
    }

    // === 4. Проверка столкновения ===
    // Динозаврик (ширина 12, высота 12), кактус (ширина 6, высота 12)
    // Столкновение по X и по Y
    if (cactusX < 20 + 12 && cactusX + cactusWidth > 20 && dinoY + 12 > groundY - cactusHeight) {
      hearts--;
      cactusX = 128; // Убираем кактус после удара
      delay(300);    // Пауза, чтобы не потерять все жизни разом
    }

    // === 5. Отрисовка ===
    u8g2.clearBuffer();

    // Земля
    u8g2.drawLine(0, 54, 128, 54);

    // Динозаврик (рисуем пикселями)
    // Тело
    u8g2.drawBox(20, dinoY, 10, 12); 
    // Голова
    u8g2.drawBox(28, dinoY - 4, 6, 6);
    // Глаз (белая точка)
    u8g2.setDrawColor(0);
    u8g2.drawPixel(31, dinoY - 2);
    u8g2.setDrawColor(1);
    // Ноги (анимация при беге)
    if (dinoY == groundY) {
      if ((millis() / 100) % 2 == 0) {
        u8g2.drawBox(20, dinoY + 12, 3, 4); // Левая нога
      } else {
        u8g2.drawBox(27, dinoY + 12, 3, 4); // Правая нога
      }
    }

    // Кактус
    if (cactusX > -10) {
      u8g2.drawBox(cactusX, groundY - cactusHeight, cactusWidth, cactusHeight);
      // Веточки кактуса
      u8g2.drawBox(cactusX - 2, groundY - 8, 2, 4);
      u8g2.drawBox(cactusX + cactusWidth, groundY - 6, 2, 3);
    }

    // HP и Счет
    u8g2.setFont(u8g2_font_5x8_tf);
    u8g2.drawStr(2, 63, "HP:");
    for (int i = 0; i < hearts; i++) u8g2.drawBox(20 + (i * 7), 56, 5, 5);
    
    u8g2.setCursor(100, 63);
    u8g2.print("S:"); u8g2.print(score);

    u8g2.sendBuffer();
    delay(10); // Задержка для стабильности FPS
  }

  // === Экран GAME OVER ===
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x14B_tf);
  u8g2.drawStr(15, 25, "GAME OVER");
  
  u8g2.setFont(u8g2_font_6x10_mf);
  u8g2.setCursor(35, 45);
  u8g2.print("Score: "); u8g2.print(score);
  
  u8g2.setFont(u8g2_font_5x8_tf);
  u8g2.drawStr(20, 60, "Press SEL to Exit");
  u8g2.sendBuffer();

  waitNeutral();
  waitExitButton();
}

// ==========================================
// 3. ИГРА GUESS THE NUMBER
// ==========================================
void GuesNum() {
  short RandNum = random(1, 100);
  short NowNum = 50;
  bool out = false;
  bool win = false;
  const char* hint = "";

  waitNeutral();
  while (digitalRead(btnSel) == LOW) delay(10); 
  delay(200); 

  while (!out) {
    u8g2.clearBuffer();

    u8g2.setFont(u8g2_font_6x10_mf);
    u8g2.drawStr(19, 15, "GUESS NUMBER");

    // Число
    u8g2.setFont(u8g2_font_10x20_tf);
    u8g2.setCursor(40, 45);
    u8g2.print(NowNum);

    // Подсказка
    if (hint[0] != '\0') {
      u8g2.setFont(u8g2_font_6x10_mf);
      int hintWidth = u8g2.getStrWidth(hint);
      u8g2.drawStr((128 - hintWidth) / 2, 62, hint);
    }

    u8g2.sendBuffer();

    int xVal = analogRead(A0);
    int yVal = analogRead(A1);
    bool btnPressed = (digitalRead(btnSel) == LOW);

    // Управление числом
    if (xVal > 800)      { if (NowNum > 10) NowNum -= 10; else NowNum = 1; waitNeutral(); delay(80); }
    else if (xVal < 200) { if (NowNum < 90) NowNum += 10; else NowNum = 99; waitNeutral(); delay(80); }
    else if (yVal > 800) { if (NowNum < 99) NowNum += 1; waitNeutral(); delay(80); }
    else if (yVal < 200) { if (NowNum > 1)  NowNum -= 1; waitNeutral(); delay(80); }

    // Проверка ответа
    if (btnPressed) {
      if (NowNum == RandNum) { out = true; win = true; }
      else if (NowNum < RandNum) hint = "MORE!";
      else hint = "LESS!";
      
      while (digitalRead(btnSel) == LOW) delay(10);
      delay(150); 
    }
    delay(10);
  }

  // Экран результата
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x14B_tf);
  const char* result = win ? "YOU WIN!" : "GAME OVER";
  int w = u8g2.getStrWidth(result);
  u8g2.drawStr((128 - w) / 2, 25, result);

  u8g2.setFont(u8g2_font_6x10_mf);
  u8g2.setCursor(35, 45);
  u8g2.print("Num: "); u8g2.print(RandNum);

  u8g2.setFont(u8g2_font_5x8_tf);
  u8g2.drawStr(20, 60, "Press SEL to Exit");
  u8g2.sendBuffer();

  waitNeutral();
  waitExitButton();
}

// ==========================================
// 4. ИГРА REACTION TEST
// ==========================================
void ReacTest() {
  short hearts = 3;
  int score = 0;

  while (hearts > 0) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_mf);
    u8g2.drawStr(45, 30, "Wait...");
    u8g2.sendBuffer();

    waitNeutral(); 
    delay(random(1000, 3000));
    waitNeutral(); 

    short RandAct = random(1, 5);
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_10x20_tf);

    switch (RandAct) {
      case 1: u8g2.drawStr(55, 35, "UP");    break;
      case 2: u8g2.drawStr(45, 35, "DOWN");  break;
      case 3: u8g2.drawStr(50, 35, "LEFT");  break;
      case 4: u8g2.drawStr(45, 35, "RIGHT"); break;
    }

    u8g2.setFont(u8g2_font_5x8_tf);
    u8g2.drawStr(2, 63, "HP:");
    for (int i = 0; i < hearts; i++) u8g2.drawBox(20 + (i * 7), 56, 5, 5);

    u8g2.setCursor(100, 63);
    u8g2.print("S:"); u8g2.print(score);
    u8g2.sendBuffer();

    unsigned long startTime = millis();
    bool pressed = false;
    int xVal = 0, yVal = 0;

    while (!pressed && millis() - startTime < 2000) {
      xVal = analogRead(A0);
      yVal = analogRead(A1);
      if (xVal > 800 || xVal < 200 || yVal > 800 || yVal < 200) pressed = true;
      delay(10);
    }

    if (pressed) {
      if ((RandAct == 1 && yVal < 200) ||
          (RandAct == 2 && yVal > 800) ||
          (RandAct == 3 && xVal > 800) ||
          (RandAct == 4 && xVal < 200)) {
        score++;
      } else { hearts--; }
    } else { hearts--; }

    waitNeutral();
    delay(200);
  }

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x14B_tf);
  u8g2.drawStr(25, 25, "GAME OVER");

  u8g2.setFont(u8g2_font_6x10_mf);
  u8g2.setCursor(35, 45);
  u8g2.print("Score: "); u8g2.print(score);

  u8g2.setFont(u8g2_font_5x8_tf);
  u8g2.drawStr(20, 60, "Press SEL to Exit");
  u8g2.sendBuffer();

  waitNeutral();
  waitExitButton();
}