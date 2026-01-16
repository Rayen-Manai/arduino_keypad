#include <Arduino.h> 
#include <SPI.h>
#include <Keypad.h>
#include <Servo.h>

// ================== LCD SPI SETUP ==================
#define LCD_CS D10
SPISettings lcdSPISettings(100000, MSBFIRST, SPI_MODE3);

void lcdWrite(byte x) {
  digitalWrite(LCD_CS, LOW);
  SPI.beginTransaction(lcdSPISettings);
  SPI.transfer(x);
  SPI.endTransaction();
  digitalWrite(LCD_CS, HIGH);
  delay(2);
}

void lcdClear() {
  lcdWrite(0xFE); lcdWrite(0x51); delay(2);
}

void lcdSetCursor(uint8_t col, uint8_t row) {
  uint8_t addr = (row == 0) ? (0x00 + col) : (0x40 + col);
  lcdWrite(0xFE); lcdWrite(0x45); lcdWrite(addr); delay(2);
}

void lcdPrint(const char *text) {
  while (*text) lcdWrite(*text++);
  delay(2);
}

// ================== KEYPAD ==================
byte rowPins[4] = {D2, D3, D4, D5};
byte colPins[4] = {D6, D7, D8, D9};

char keys[4][4] = {
  {'1','4','7','A'},
  {'2','5','8','0'},
  {'3','6','9','B'},
  {'F','E','D','C'}
};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, 4, 4);

// ================== SERVO (Continuous Rotation) ==================
Servo barrierServo;
#define SERVO_PIN D14

const int SERVO_STOP = 90;     // stop
const int SERVO_OPEN = 0;      // turn right (open)
const int SERVO_CLOSE = 180;   // turn left (close)

const int OPEN_TIME = 1500;    // how long to turn to open (ms)
const int CLOSE_TIME = 1500;   // how long to turn to close (ms)
const int HOLD_TIME = 3000;    // how long barrier stays open (ms)

// ================== CODE ==================
char code[5];
byte idx = 0;
const char correctCode[] = "0099";

void setup() {
  pinMode(LCD_CS, OUTPUT);
  digitalWrite(LCD_CS, HIGH);
  SPI.begin();

  lcdClear();
  lcdSetCursor(0, 0); lcdPrint("Enter 4 digits:");
  lcdSetCursor(0, 1);

  Serial.begin(115200);
  barrierServo.attach(SERVO_PIN);
  barrierServo.write(SERVO_STOP); // make sure it's not spinning
  Serial.println("System Ready");
}

void openBarrier() {
  Serial.println("Opening barrier...");
  barrierServo.write(SERVO_OPEN);
  delay(OPEN_TIME);

  barrierServo.write(SERVO_STOP);
  Serial.println("Barrier open");
  delay(HOLD_TIME);

  Serial.println("Closing barrier...");
  barrierServo.write(SERVO_CLOSE);
  delay(CLOSE_TIME);

  barrierServo.write(SERVO_STOP);
  Serial.println("Barrier closed");
}

// ================== LOOP ==================
void loop() {
  char key = keypad.getKey();

  if (key && key >= '0' && key <= '9') {
    if (idx < 4) {
      code[idx++] = key;
      lcdWrite('*');
    }

    if (idx == 4) {
      code[4] = '\0';
      lcdClear();
      lcdSetCursor(0, 0);

      if (strcmp(code, correctCode) == 0) {
        lcdPrint("ACCESS GRANTED");
        Serial.println("ACCESS GRANTED");
        openBarrier();
      } else {
        lcdPrint("ACCESS DENIED");
        Serial.println("ACCESS DENIED");
      }

      delay(1000);
      idx = 0;
      lcdClear();
      lcdSetCursor(0, 0);
      lcdPrint("Enter 4 digits:");
      lcdSetCursor(0, 1);
    }
  }
}
