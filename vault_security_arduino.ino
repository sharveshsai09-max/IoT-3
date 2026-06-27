/*
  VAULT-7 INTRUSION DETECTION SYSTEM — Hardware Reference Sketch
  ----------------------------------------------------------------
  This is the hardware-equivalent of the software simulation
  (vault_security_system.html). Same logic, real components:

    PIR motion sensor (HC-SR501)  -> pin PIR_PIN
    4x4 matrix keypad             -> ROW_PINS / COL_PINS
    Buzzer (alarm)                -> BUZZER_PIN
    Green LED (armed/safe)        -> LED_GREEN
    Amber LED (motion/entry delay)-> LED_AMBER
    Red LED (alarm)                -> LED_RED

  Logic:
    - System starts DISARMED.
    - Pressing '#' arms the system (LED_GREEN on).
    - If PIR detects motion while armed, a 10s entry delay begins
      (LED_AMBER on). Entering the correct 4-digit code within that
      window disarms the system. 3 wrong attempts or a timeout
      triggers the alarm (LED_RED + buzzer) immediately.
    - Entering the correct code at any time while armed disarms
      the system and silences the alarm.

  Library required: Keypad by Mark Stanley / Alexander Brevig
  (Install via Arduino IDE Library Manager: "Keypad")
*/

#include <Keypad.h>

// ---------- Pin configuration ----------
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {9, 8, 7, 6};   // connect to keypad R1-R4
byte colPins[COLS] = {5, 4, 3, 2};   // connect to keypad C1-C4
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

const int PIR_PIN     = A0;
const int BUZZER_PIN  = 10;
const int LED_GREEN   = 11;
const int LED_AMBER   = 12;
const int LED_RED     = 13;

// ---------- Security state ----------
String passcode = "1234";
String entered = "";
bool armed = false;
bool motionActive = false;
bool alarmActive = false;
int failedAttempts = 0;
const int MAX_ATTEMPTS = 3;
const unsigned long ENTRY_DELAY_MS = 10000;
unsigned long motionStartTime = 0;

void setup() {
  Serial.begin(9600);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_AMBER, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  setLeds();
  Serial.println("VAULT-7 console online. Press '#' to arm.");
}

void loop() {
  char key = keypad.getKey();
  if (key) handleKey(key);

  if (armed && !alarmActive) {
    bool motionNow = digitalRead(PIR_PIN) == HIGH;
    if (motionNow && !motionActive) {
      motionActive = true;
      motionStartTime = millis();
      Serial.println("Motion detected. Enter code within 10s.");
    }
    if (motionActive && (millis() - motionStartTime >= ENTRY_DELAY_MS)) {
      triggerAlarm("Entry delay expired");
    }
  }

  if (alarmActive) {
    sirenTick();
  }

  setLeds();
}

void handleKey(char key) {
  if (key == '#') {           // ARM
    if (!armed) {
      armed = true;
      motionActive = false;
      alarmActive = false;
      failedAttempts = 0;
      entered = "";
      noTone(BUZZER_PIN);
      Serial.println("System armed.");
    }
    return;
  }
  if (key == '*') {           // CLEAR
    entered = "";
    return;
  }
  if (!armed) return;          // keypad inactive while disarmed
  if (key >= '0' && key <= '9') {
    entered += key;
    if (entered.length() == 4) checkCode();
  }
}

void checkCode() {
  if (entered == passcode) {
    armed = false;
    motionActive = false;
    alarmActive = false;
    failedAttempts = 0;
    noTone(BUZZER_PIN);
    Serial.println("Correct code. System disarmed.");
  } else {
    failedAttempts++;
    Serial.print("Incorrect code. Attempt ");
    Serial.println(failedAttempts);
    if (failedAttempts >= MAX_ATTEMPTS) {
      failedAttempts = 0;
      triggerAlarm("Too many incorrect attempts");
    }
  }
  entered = "";
}

void triggerAlarm(const char* reason) {
  motionActive = false;
  alarmActive = true;
  Serial.print("ALARM TRIGGERED: ");
  Serial.println(reason);
}

void sirenTick() {
  // alternate two tones to mimic a siren
  if ((millis() / 300) % 2 == 0) {
    tone(BUZZER_PIN, 1000);
  } else {
    tone(BUZZER_PIN, 650);
  }
}

void setLeds() {
  digitalWrite(LED_GREEN, (armed && !motionActive && !alarmActive) ? HIGH : LOW);
  digitalWrite(LED_AMBER, motionActive ? HIGH : LOW);
  digitalWrite(LED_RED, alarmActive ? HIGH : LOW);
}
