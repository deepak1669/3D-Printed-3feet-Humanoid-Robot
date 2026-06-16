// =====================================================
// ESP32 ROBOT
// 12 EXPRESSIONS + MOTOR CONTROL + WEB CONTROL
// 2 OLED EYES + MAX7219 MOUTH + 2 SERVO SLIDERS
// =====================================================

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MD_MAX72xx.h>
#include <ESP32Servo.h>
#include <Preferences.h>
#include <esp_system.h>

// ================= WIFI =================
WebServer server(80);

const char* AP_SSID = "ESP32_Robot";
const char* AP_PASSWORD = "12345678";

// ================= OLED =================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

TwoWire I2C_1 = TwoWire(0);
TwoWire I2C_2 = TwoWire(1);

Adafruit_SSD1306 leftEye(SCREEN_WIDTH, SCREEN_HEIGHT, &I2C_1, -1);
Adafruit_SSD1306 rightEye(SCREEN_WIDTH, SCREEN_HEIGHT, &I2C_2, -1);

// ================= MOTOR PINS =================
#define IN1 26
#define IN2 27
#define IN3 14
#define IN4 13
#define ENA 25
#define ENB 33

// ================= SERVO PINS =================
// Change these if your wiring uses different free ESP32 GPIO pins.
#define SERVO1_PIN 32
#define SERVO2_PIN 4

Servo servo1;
Servo servo2;
Preferences servoPrefs;

int servo1Angle = 90;
int servo2Angle = 90;
unsigned long lastServoHoldRefresh = 0;

const unsigned long SERVO_HOLD_REFRESH_MS = 20;

// ================= MAX7219 =================
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 1

#define DATA_PIN 23
#define CLK_PIN 5
#define CS_PIN 15

MD_MAX72XX mouth = MD_MAX72XX(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

// ================= VARIABLES =================
char currentExpression = 'N';
char currentMovement = 'S';

unsigned long blinkTimer = 0;
unsigned long lastMoveCommand = 0;
unsigned long lastFaceRender = 0;
bool needsFaceRender = true;

const unsigned long MOVE_HOLD_TIMEOUT_MS = 450;
const unsigned long NERVOUS_ANIM_MS = 120;

// ================= EXPRESSIONS =================
enum FaceMode {
  FACE_NORMAL,
  FACE_HAPPY,
  FACE_SAD,
  FACE_ANGRY,
  FACE_SURPRISED,
  FACE_SLEEPY,
  FACE_BLINK,
  FACE_NERVOUS,
  FACE_LOOK_LEFT,
  FACE_LOOK_RIGHT,
  FACE_LAUGH,
  FACE_CRY
};

// ================= MOUTH PATTERNS =================
byte mouthNormal[8] = {
  B00000000,
  B00000000,
  B11111111,
  B11111111,
  B11111111,
  B11111111,
  B00000000,
  B00000000
};

byte mouthSmile[8] = {
  B00000000,
  B00000000,
  B00000000,
  B00000000,
  B00111100,
  B01000010,
  B10000001,
  B00000000
};

byte mouthSad[8] = {
  B00000000,
  B00000000,
  B00000000,
  B00000000,
  B00000000,
  B10000001,
  B01000010,
  B00111100
};

byte mouthOpen[8] = {
  B00111100,
  B01000010,
  B10000001,
  B10000001,
  B10000001,
  B01000010,
  B00111100,
  B00000000
};

byte mouthAngry[8] = {
  B11111111,
  B01111110,
  B00111100,
  B00011000,
  B00011000,
  B00111100,
  B01111110,
  B11111111
};

byte mouthLaugh[8] = {
  B01111110,
  B10000001,
  B10100101,
  B10000001,
  B01111110,
  B00000000,
  B00000000,
  B00000000
};

byte mouthCry[8] = {
  B00000000,
  B00000000,
  B00000000,
  B00011000,
  B00011000,
  B10000001,
  B01000010,
  B00111100
};

byte mouthSleep[8] = {
  B00000000,
  B00000000,
  B01111110,
  B00000000,
  B00000000,
  B01111110,
  B00000000,
  B00000000
};

byte mouthNervous[8] = {
  B10101010,
  B01010101,
  B10101010,
  B01010101,
  B10101010,
  B01010101,
  B10101010,
  B01010101
};

byte mouthLeft[8] = {
  B00000001,
  B00000011,
  B00000111,
  B00001111,
  B00000111,
  B00000011,
  B00000001,
  B00000000
};

byte mouthRight[8] = {
  B10000000,
  B11000000,
  B11100000,
  B11110000,
  B11100000,
  B11000000,
  B10000000,
  B00000000
};

byte mouthBlink[8] = {
  B00000000,
  B00000000,
  B00000000,
  B11111111,
  B00000000,
  B00000000,
  B00000000,
  B00000000
};

// ================= DRAW MATRIX =================
void drawMouth(byte pattern[8]) {
  mouth.clear();

  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      bool pixel = bitRead(pattern[row], 7 - col);
      mouth.setPoint(row, col, pixel);
    }
  }

  mouth.update();
}

// ================= REALISTIC EYES =================
void drawEyeBase(Adafruit_SSD1306 &d, int irisX, int irisY, int irisR) {
  d.fillRoundRect(3, 4, 122, 56, 27, WHITE);
  d.drawRoundRect(3, 4, 122, 56, 27, WHITE);

  d.fillCircle(irisX, irisY, irisR, BLACK);
  d.drawCircle(irisX, irisY, irisR + 2, WHITE);
  d.fillCircle(irisX, irisY, irisR - 4, BLACK);

  d.fillCircle(irisX - 5, irisY - 6, 3, WHITE);
  d.fillCircle(irisX + 5, irisY + 5, 2, WHITE);
}

void drawUpperLid(Adafruit_SSD1306 &d, int y) {
  d.fillRect(0, 0, SCREEN_WIDTH, y, BLACK);
  d.drawLine(10, y, 118, y + 5, WHITE);
}

void drawLowerLid(Adafruit_SSD1306 &d, int y) {
  d.fillRect(0, y, SCREEN_WIDTH, SCREEN_HEIGHT - y, BLACK);
  d.drawLine(10, y - 5, 118, y, WHITE);
}

void drawBlinkEye(Adafruit_SSD1306 &d) {
  d.drawLine(8, 32, 120, 32, WHITE);
  d.drawLine(20, 36, 108, 36, WHITE);
}

void drawHappyEye(Adafruit_SSD1306 &d) {
  d.drawLine(18, 38, 34, 30, WHITE);
  d.drawLine(34, 30, 52, 27, WHITE);
  d.drawLine(52, 27, 76, 27, WHITE);
  d.drawLine(76, 27, 94, 30, WHITE);
  d.drawLine(94, 30, 110, 38, WHITE);
  d.drawLine(22, 43, 38, 36, WHITE);
  d.drawLine(38, 36, 54, 34, WHITE);
  d.drawLine(54, 34, 74, 34, WHITE);
  d.drawLine(74, 34, 90, 36, WHITE);
  d.drawLine(90, 36, 106, 43, WHITE);
}

void drawSleepyEye(Adafruit_SSD1306 &d) {
  d.drawLine(10, 34, 118, 34, WHITE);
  d.drawLine(24, 39, 104, 39, WHITE);
}

void drawTear(Adafruit_SSD1306 &d, int x, int y) {
  d.fillCircle(x, y + 5, 5, WHITE);
  d.fillTriangle(x, y - 6, x - 5, y + 5, x + 5, y + 5, WHITE);
}

void drawBrow(Adafruit_SSD1306 &d, bool leftEyeSide, bool angry) {
  if (angry) {
    if (leftEyeSide) {
      d.drawLine(14, 10, 114, 28, WHITE);
      d.drawLine(14, 11, 114, 29, WHITE);
    } else {
      d.drawLine(14, 28, 114, 10, WHITE);
      d.drawLine(14, 29, 114, 11, WHITE);
    }
  } else {
    if (leftEyeSide) {
      d.drawLine(14, 26, 114, 12, WHITE);
    } else {
      d.drawLine(14, 12, 114, 26, WHITE);
    }
  }
}

// ================= EXPRESSIONS =================
void faceNormal() {
  drawEyeBase(leftEye, 64, 32, 17);
  drawEyeBase(rightEye, 64, 32, 17);
  drawMouth(mouthNormal);
}

void faceHappy() {
  drawHappyEye(leftEye);
  drawHappyEye(rightEye);
  drawMouth(mouthSmile);
}

void faceSad() {
  drawEyeBase(leftEye, 64, 40, 15);
  drawEyeBase(rightEye, 64, 40, 15);
  drawUpperLid(leftEye, 22);
  drawUpperLid(rightEye, 22);
  drawBrow(leftEye, true, false);
  drawBrow(rightEye, false, false);
  drawMouth(mouthSad);
}

void faceAngry() {
  drawEyeBase(leftEye, 72, 34, 15);
  drawEyeBase(rightEye, 56, 34, 15);
  leftEye.fillTriangle(0, 0, 128, 0, 128, 25, BLACK);
  rightEye.fillTriangle(0, 0, 128, 0, 0, 25, BLACK);
  drawBrow(leftEye, true, true);
  drawBrow(rightEye, false, true);
  drawMouth(mouthAngry);
}

void faceSurprised() {
  drawEyeBase(leftEye, 64, 32, 21);
  drawEyeBase(rightEye, 64, 32, 21);
  leftEye.drawRoundRect(2, 2, 124, 60, 30, WHITE);
  rightEye.drawRoundRect(2, 2, 124, 60, 30, WHITE);
  drawMouth(mouthOpen);
}

void faceSleepy() {
  drawSleepyEye(leftEye);
  drawSleepyEye(rightEye);
  drawMouth(mouthSleep);
}

void faceBlink() {
  drawBlinkEye(leftEye);
  drawBlinkEye(rightEye);
  drawMouth(mouthBlink);
}

void faceNervous() {
  int s = random(-8, 9);
  drawEyeBase(leftEye, 64 + s, 32, 15);
  drawEyeBase(rightEye, 64 - s, 32, 15);
  drawUpperLid(leftEye, 12);
  drawUpperLid(rightEye, 12);
  drawMouth(mouthNervous);
}

void faceLeft() {
  drawEyeBase(leftEye, 42, 32, 17);
  drawEyeBase(rightEye, 42, 32, 17);
  drawMouth(mouthLeft);
}

void faceRight() {
  drawEyeBase(leftEye, 86, 32, 17);
  drawEyeBase(rightEye, 86, 32, 17);
  drawMouth(mouthRight);
}

void faceLaugh() {
  drawHappyEye(leftEye);
  drawHappyEye(rightEye);
  leftEye.drawLine(22, 20, 106, 52, WHITE);
  leftEye.drawLine(22, 52, 106, 20, WHITE);
  rightEye.drawLine(22, 20, 106, 52, WHITE);
  rightEye.drawLine(22, 52, 106, 20, WHITE);
  drawMouth(mouthLaugh);
}

void faceCry() {
  drawEyeBase(leftEye, 64, 39, 15);
  drawEyeBase(rightEye, 64, 39, 15);
  drawUpperLid(leftEye, 18);
  drawUpperLid(rightEye, 18);
  drawTear(leftEye, 88, 50);
  drawTear(rightEye, 40, 50);
  drawMouth(mouthCry);
}

// ================= RENDER =================
void renderFace(FaceMode mode) {
  leftEye.clearDisplay();
  rightEye.clearDisplay();

  switch (mode) {
    case FACE_NORMAL: faceNormal(); break;
    case FACE_HAPPY: faceHappy(); break;
    case FACE_SAD: faceSad(); break;
    case FACE_ANGRY: faceAngry(); break;
    case FACE_SURPRISED: faceSurprised(); break;
    case FACE_SLEEPY: faceSleepy(); break;
    case FACE_BLINK: faceBlink(); break;
    case FACE_NERVOUS: faceNervous(); break;
    case FACE_LOOK_LEFT: faceLeft(); break;
    case FACE_LOOK_RIGHT: faceRight(); break;
    case FACE_LAUGH: faceLaugh(); break;
    case FACE_CRY: faceCry(); break;
  }

  leftEye.display();
  rightEye.display();
}

// ================= FACE SELECT =================
FaceMode getFace() {
  switch (currentExpression) {
    case 'N': return FACE_NORMAL;
    case 'H': return FACE_HAPPY;
    case 'D': return FACE_SAD;
    case 'A': return FACE_ANGRY;
    case 'U': return FACE_SURPRISED;
    case 'P': return FACE_SLEEPY;
    case 'E': return FACE_BLINK;
    case 'V': return FACE_NERVOUS;
    case 'X': return FACE_LOOK_LEFT;
    case 'Y': return FACE_LOOK_RIGHT;
    case 'K': return FACE_LAUGH;
    case 'C': return FACE_CRY;
    default: return FACE_NORMAL;
  }
}

// ================= MOTOR FUNCTIONS =================
void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void moveLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void moveRight() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopRobot() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ================= WEB PAGE =================
void handleRoot() {
  String page =
  "<!DOCTYPE html><html><head>"
  "<meta name='viewport' content='width=device-width, initial-scale=1, user-scalable=no'>"
  "<style>"
  "*{box-sizing:border-box}"
  "body{background:#111;color:white;font-family:Arial;text-align:center;padding:10px;margin:0;}"
  "button{width:120px;height:50px;margin:5px;font-size:15px;border:none;border-radius:10px;background:#3498db;color:white;touch-action:none;user-select:none;}"
  "button:active,.active{background:#1abc9c;}"
  "h2{color:#00ffcc;}"
  ".panel{max-width:430px;margin:0 auto;}"
  ".sliderBox{background:#1b1b1b;border:1px solid #333;border-radius:8px;padding:12px;margin:10px auto;max-width:390px;}"
  ".row{display:flex;align-items:center;gap:10px;}"
  ".row label{width:70px;text-align:left;color:#00ffcc;font-weight:bold;}"
  "input[type=range]{flex:1;accent-color:#00ffcc;}"
  ".value{width:44px;font-family:monospace;color:#fff;}"
  "</style></head><body><div class='panel'>";

  page += "<h2>ESP32 ROBOT CONTROL</h2>";

  page += "<h3>Movement</h3>";
  page += "<button id='btnF' onpointerdown=\"holdMove('F')\" onpointerup='releaseMove()' onpointercancel='releaseMove()' onpointerleave='releaseMove()'>FORWARD</button><br>";
  page += "<button id='btnL' onpointerdown=\"holdMove('L')\" onpointerup='releaseMove()' onpointercancel='releaseMove()' onpointerleave='releaseMove()'>LEFT</button>";
  page += "<button onclick=\"sendMove('S')\">STOP</button>";
  page += "<button id='btnR' onpointerdown=\"holdMove('R')\" onpointerup='releaseMove()' onpointercancel='releaseMove()' onpointerleave='releaseMove()'>RIGHT</button><br>";
  page += "<button id='btnB' onpointerdown=\"holdMove('B')\" onpointerup='releaseMove()' onpointercancel='releaseMove()' onpointerleave='releaseMove()'>BACKWARD</button><br><br>";

  page += "<h3>Servo Motors</h3>";
  page += "<div class='sliderBox'>";
  page += "<div class='row'><label>Servo 1</label><input id='s1' type='range' min='0' max='180' value='" + String(servo1Angle) + "' oninput='setServo(1,this.value)' onchange='finalServo(1,this.value)'><span id='v1' class='value'>" + String(servo1Angle) + " deg</span></div>";
  page += "<div class='row'><label>Servo 2</label><input id='s2' type='range' min='0' max='180' value='" + String(servo2Angle) + "' oninput='setServo(2,this.value)' onchange='finalServo(2,this.value)'><span id='v2' class='value'>" + String(servo2Angle) + " deg</span></div>";
  page += "</div>";

  page += "<h3>12 Expressions</h3>";
  page += "<button onclick=\"exp('N')\">NORMAL</button>";
  page += "<button onclick=\"exp('H')\">HAPPY</button><br>";
  page += "<button onclick=\"exp('D')\">SAD</button>";
  page += "<button onclick=\"exp('A')\">ANGRY</button><br>";
  page += "<button onclick=\"exp('U')\">SURPRISE</button>";
  page += "<button onclick=\"exp('P')\">SLEEPY</button><br>";
  page += "<button onclick=\"exp('E')\">BLINK</button>";
  page += "<button onclick=\"exp('V')\">NERVOUS</button><br>";
  page += "<button onclick=\"exp('X')\">LOOK LEFT</button>";
  page += "<button onclick=\"exp('Y')\">LOOK RIGHT</button><br>";
  page += "<button onclick=\"exp('K')\">LAUGH</button>";
  page += "<button onclick=\"exp('C')\">CRY</button>";

  page +=
  "<script>"
  "let holdTimer=null,held=null;"
  "let servoTimer=null,servoLastCh=0,servoLastVal=90;"
  "document.addEventListener('contextmenu',e=>e.preventDefault());"
  "function sendMove(c){fetch('/move?dir='+c).catch(()=>{});}"
  "function holdMove(c){releaseMove();held=c;sendMove(c);holdTimer=setInterval(()=>sendMove(c),150);}"
  "function releaseMove(){if(holdTimer){clearInterval(holdTimer);holdTimer=null;}if(held){sendMove('S');held=null;}}"
  "function exp(c){fetch('/exp?face='+c).catch(()=>{});}"
  "function sendServo(ch,val){fetch('/servo?ch='+ch+'&angle='+val).catch(()=>{});}"
  "function setServo(ch,val){document.getElementById('v'+ch).textContent=val+' deg';servoLastCh=ch;servoLastVal=val;if(!servoTimer){servoTimer=setTimeout(()=>{sendServo(servoLastCh,servoLastVal);servoTimer=null;},40);}}"
  "function finalServo(ch,val){setServo(ch,val);sendServo(ch,val);}"
  "</script>";

  page += "</div></body></html>";

  server.send(200, "text/html", page);
}

// ================= HANDLE MOVEMENT =================
void handleMove() {
  if (server.hasArg("dir")) {
    currentMovement = server.arg("dir")[0];
    lastMoveCommand = millis();
    server.send(200, "text/plain", "OK");
    return;
  }

  server.send(400, "text/plain", "Missing dir");
}

// ================= HANDLE EXPRESSION =================
void handleExpression() {
  if (server.hasArg("face")) {
    currentExpression = server.arg("face")[0];
    needsFaceRender = true;
    server.send(200, "text/plain", "OK");
    return;
  }

  server.send(400, "text/plain", "Missing face");
}

// ================= HANDLE SERVO =================
void handleServo() {
  if (!server.hasArg("ch") || !server.hasArg("angle")) {
    server.send(400, "text/plain", "Missing ch or angle");
    return;
  }

  int ch = server.arg("ch").toInt();
  int angle = constrain(server.arg("angle").toInt(), 0, 180);

  if (ch == 1) {
    if (servo1Angle != angle) {
      servo1Angle = angle;
      servo1.write(servo1Angle);
      servoPrefs.putInt("servo1", servo1Angle);
    }
  } else if (ch == 2) {
    if (servo2Angle != angle) {
      servo2Angle = angle;
      servo2.write(servo2Angle);
      servoPrefs.putInt("servo2", servo2Angle);
    }
  } else {
    server.send(400, "text/plain", "Bad channel");
    return;
  }

  server.send(200, "text/plain", String(angle));
}

void holdServoPositions() {
  if (millis() - lastServoHoldRefresh < SERVO_HOLD_REFRESH_MS) {
    return;
  }

  lastServoHoldRefresh = millis();
  servo1.write(servo1Angle);
  servo2.write(servo2Angle);
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  randomSeed(esp_random());
  Serial.print("Reset reason CPU0: ");
  Serial.println(esp_reset_reason());
  servoPrefs.begin("robot-servo", false);
  servo1Angle = servoPrefs.getInt("servo1", 90);
  servo2Angle = servoPrefs.getInt("servo2", 90);

  // MOTOR
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  stopRobot();

  // SERVOS
  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);
  servo1.attach(SERVO1_PIN, 500, 2400);
  servo2.attach(SERVO2_PIN, 500, 2400);
  servo1.write(servo1Angle);
  servo2.write(servo2Angle);

  // OLED
  I2C_1.begin(21, 22);
  I2C_2.begin(18, 19);

  leftEye.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  rightEye.begin(SSD1306_SWITCHCAPVCC, 0x3D);

  // MATRIX
  mouth.begin();
  mouth.control(MD_MAX72XX::INTENSITY, 5);
  mouth.clear();

  // WIFI
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  Serial.println();
  Serial.print("Connect WiFi: ");
  Serial.println(AP_SSID);
  Serial.print("Open Browser IP: ");
  Serial.println(WiFi.softAPIP());

  // SERVER
  server.on("/", handleRoot);
  server.on("/move", handleMove);
  server.on("/exp", handleExpression);
  server.on("/servo", handleServo);
  server.begin();

  renderFace(FACE_NORMAL);
}

// ================= LOOP =================
void loop() {
  server.handleClient();

  if (currentMovement != 'S' && millis() - lastMoveCommand > MOVE_HOLD_TIMEOUT_MS) {
    currentMovement = 'S';
  }

  // MOTOR CONTROL
  switch (currentMovement) {
    case 'F': moveForward(); break;
    case 'B': moveBackward(); break;
    case 'L': moveLeft(); break;
    case 'R': moveRight(); break;
    default: stopRobot(); break;
  }

  if (millis() - blinkTimer > 5000 && currentExpression != 'E') {
    blinkTimer = millis();
    renderFace(FACE_BLINK);
    delay(130);
    needsFaceRender = true;
  }

  if (currentExpression == 'V' && millis() - lastFaceRender > NERVOUS_ANIM_MS) {
    needsFaceRender = true;
  }

  if (needsFaceRender) {
    renderFace(getFace());
    lastFaceRender = millis();
    needsFaceRender = false;
  }

  holdServoPositions();

  delay(10);
}
