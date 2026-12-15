/*
  Arduino Mini CNC Plotter - 3 x 28BYJ-48 + ULN2003
  Controller: Arduino Uno
  Interface: USB serial, basic GRBL-style G-code subset

  IMPORTANT:
  - This is a starter firmware, not official GRBL.
  - UGS is designed for GRBL. This sketch implements a small subset of
    the GRBL serial protocol; compatibility depends on UGS version/settings.
  - Confirm motor wiring and calibrate STEPS_PER_MM_* before plotting.
  - The pin assignments below are assumptions because the original pin map
    was not included in the project material.
  - Install the "AccelStepper" library from Arduino Library Manager.

  Supported:
    G0/G1, G20/G21, G90/G91, G92, F, X/Y/Z
    M3/M5 are accepted as no-ops (use Z coordinates for pen lift/lower)
    ?, $$, $G, $I, $X
*/

#include <AccelStepper.h>
#include <MultiStepper.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// ULN2003 inputs are connected in this order:
// constructor order for AccelStepper HALF4WIRE: IN1, IN3, IN2, IN4
// Change these pins to match your actual wiring.
const uint8_t X_IN1 = 2,  X_IN2 = 3,  X_IN3 = 4,  X_IN4 = 5;
const uint8_t Y_IN1 = 6,  Y_IN2 = 7,  Y_IN3 = 8,  Y_IN4 = 9;
const uint8_t Z_IN1 = 10, Z_IN2 = 11, Z_IN3 = 12, Z_IN4 = 13;

// Calibration placeholders. Measure actual travel and adjust.
// Example: if 1000 steps moves 20 mm, use 50 steps/mm.
float STEPS_PER_MM_X = 50.0;
float STEPS_PER_MM_Y = 50.0;
float STEPS_PER_MM_Z = 50.0;

// Conservative starting speed for small geared 28BYJ-48 motors.
float maxSpeedStepsPerSec = 500.0;
float feedRateMmPerMin = 300.0;

AccelStepper motorX(AccelStepper::HALF4WIRE, X_IN1, X_IN3, X_IN2, X_IN4);
AccelStepper motorY(AccelStepper::HALF4WIRE, Y_IN1, Y_IN3, Y_IN2, Y_IN4);
AccelStepper motorZ(AccelStepper::HALF4WIRE, Z_IN1, Z_IN3, Z_IN2, Z_IN4);
MultiStepper axes;

float posX = 0, posY = 0, posZ = 0;
bool absoluteMode = true;
bool metricMode = true;
bool alarmState = false;

char lineBuffer[96];
uint8_t lineLength = 0;

void releaseMotors() {
  motorX.disableOutputs();
  motorY.disableOutputs();
  motorZ.disableOutputs();
}

void enableMotors() {
  motorX.enableOutputs();
  motorY.enableOutputs();
  motorZ.enableOutputs();
}

void reportStatus() {
  Serial.print("<");
  Serial.print(alarmState ? "Alarm" : "Idle");
  Serial.print("|MPos:");
  Serial.print(posX, 3); Serial.print(",");
  Serial.print(posY, 3); Serial.print(",");
  Serial.print(posZ, 3);
  Serial.println("|WCO:0.000,0.000,0.000>");
}

void reportSettings() {
  Serial.println("$0=10");
  Serial.println("$1=25");
  Serial.println("$10=3");
  Serial.println("$100=50.000");
  Serial.println("$101=50.000");
  Serial.println("$102=50.000");
  Serial.println("$110=500.000");
  Serial.println("$111=500.000");
  Serial.println("$112=500.000");
  Serial.println("ok");
}

void moveToPosition(float targetX, float targetY, float targetZ) {
  enableMotors();

  long targetSteps[3];
  targetSteps[0] = lround(targetX * STEPS_PER_MM_X);
  targetSteps[1] = lround(targetY * STEPS_PER_MM_Y);
  targetSteps[2] = lround(targetZ * STEPS_PER_MM_Z);

  axes.moveTo(targetSteps);
  axes.runSpeedToPosition();

  posX = targetX;
  posY = targetY;
  posZ = targetZ;
}

void parseGcode(char *line) {
  float x = posX, y = posY, z = posZ;
  bool hasX = false, hasY = false, hasZ = false;
  bool hasMotion = false;
  bool setPositionCommand = false;
  int motionCode = -1;

  // Remove comments in parentheses and anything after semicolon.
  for (uint8_t i = 0; line[i]; i++) {
    if (line[i] == ';') { line[i] = '\0'; break; }
  }
  char *comment = strchr(line, '(');
  if (comment) *comment = '\0';

  // Compact whitespace and uppercase in place.
  char compact[96];
  uint8_t j = 0;
  for (uint8_t i = 0; line[i] && j < sizeof(compact) - 1; i++) {
    if (!isspace((unsigned char)line[i])) {
      compact[j++] = (char)toupper((unsigned char)line[i]);
    }
  }
  compact[j] = '\0';
  if (j == 0) { Serial.println("ok"); return; }

  // Parse letter-number words. This intentionally supports a small subset.
  char *p = compact;
  while (*p) {
    char letter = *p++;
    char *endPtr;
    float value = strtof(p, &endPtr);
    if (endPtr == p) {
      // Ignore checksum / line-number markers and unknown nonnumeric chars.
      continue;
    }
    p = endPtr;

    if (letter == 'G') {
      int g = (int)value;
      if (g == 0 || g == 1) { motionCode = g; hasMotion = true; }
      else if (g == 20) metricMode = false;
      else if (g == 21) metricMode = true;
      else if (g == 90) absoluteMode = true;
      else if (g == 91) absoluteMode = false;
      else if (g == 92) { setPositionCommand = true; }
      else {
        Serial.println("error:Unsupported G-code");
        return;
      }
    } else if (letter == 'X') { x = value; hasX = true; }
    else if (letter == 'Y') { y = value; hasY = true; }
    else if (letter == 'Z') { z = value; hasZ = true; }
    else if (letter == 'F') { feedRateMmPerMin = value; }
    else if (letter == 'M') {
      int m = (int)value;
      if (m != 3 && m != 5) {
        Serial.println("error:Unsupported M-code");
        return;
      }
      // M3/M5 are accepted but do not operate a separate servo.
      // Use Z-axis coordinates for pen up/down.
    }
    // Other words (e.g. N line numbers) are ignored.
  }

  if (setPositionCommand) {
    float scale = metricMode ? 1.0 : 25.4;
    if (hasX) posX = x * scale;
    if (hasY) posY = y * scale;
    if (hasZ) posZ = z * scale;
    motorX.setCurrentPosition(lround(posX * STEPS_PER_MM_X));
    motorY.setCurrentPosition(lround(posY * STEPS_PER_MM_Y));
    motorZ.setCurrentPosition(lround(posZ * STEPS_PER_MM_Z));
    Serial.println("ok");
    return;
  }

  if (hasMotion && (hasX || hasY || hasZ)) {
    float scale = metricMode ? 1.0 : 25.4;
    if (hasX) x *= scale;
    if (hasY) y *= scale;
    if (hasZ) z *= scale;

    float targetX = hasX ? (absoluteMode ? x : posX + x) : posX;
    float targetY = hasY ? (absoluteMode ? y : posY + y) : posY;
    float targetZ = hasZ ? (absoluteMode ? z : posZ + z) : posZ;

    // Apply a conservative speed limit. MultiStepper uses constant speed.
    float requestedStepsPerSec = (feedRateMmPerMin / 60.0) *
      max(STEPS_PER_MM_X, max(STEPS_PER_MM_Y, STEPS_PER_MM_Z));
    float speed = constrain(requestedStepsPerSec, 50.0, maxSpeedStepsPerSec);
    motorX.setMaxSpeed(speed);
    motorY.setMaxSpeed(speed);
    motorZ.setMaxSpeed(speed);

    moveToPosition(targetX, targetY, targetZ);
  }

  Serial.println("ok");
}

void handleRealtime(char c) {
  if (c == '?') {
    reportStatus();
  } else if (c == '!') {
    // Feed hold is not implemented in this simple blocking-motion sketch.
    Serial.println("error:Feed hold unsupported");
  } else if (c == '~') {
    Serial.println("ok");
  } else if (c == 0x18) {
    posX = posY = posZ = 0;
    motorX.setCurrentPosition(0);
    motorY.setCurrentPosition(0);
    motorZ.setCurrentPosition(0);
    Serial.println("Grbl 1.1-compatible mini plotter controller ['$' for help]");
  }
}

void processLine(char *line) {
  if (strcmp(line, "$$") == 0) { reportSettings(); return; }
  if (strcmp(line, "$G") == 0) {
    Serial.print("[GC:G");
    Serial.print(absoluteMode ? "90" : "91");
    Serial.print(metricMode ? " G21" : " G20");
    Serial.println("]");
    Serial.println("ok");
    return;
  }
  if (strcmp(line, "$I") == 0) {
    Serial.println("[VER:MiniCNC-Plotter-0.1]");
    Serial.println("ok");
    return;
  }
  if (strcmp(line, "$X") == 0) {
    alarmState = false;
    Serial.println("ok");
    return;
  }
  if (line[0] == '$') {
    Serial.println("error:Unsupported setting");
    return;
  }
  parseGcode(line);
}

void setup() {
  Serial.begin(115200);

  motorX.setMaxSpeed(maxSpeedStepsPerSec);
  motorY.setMaxSpeed(maxSpeedStepsPerSec);
  motorZ.setMaxSpeed(maxSpeedStepsPerSec);
  axes.addStepper(motorX);
  axes.addStepper(motorY);
  axes.addStepper(motorZ);

  enableMotors();
  delay(300);
  Serial.println("Grbl 1.1-compatible mini plotter controller ['$' for help]");
}

void loop() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '?') { handleRealtime(c); continue; }
    if (c == '!') { handleRealtime(c); continue; }
    if (c == '~') { handleRealtime(c); continue; }
    if (c == 0x18) { handleRealtime(c); continue; }

    if (c == '\n' || c == '\r') {
      if (lineLength > 0) {
        lineBuffer[lineLength] = '\0';
        processLine(lineBuffer);
        lineLength = 0;
      }
    } else if (lineLength < sizeof(lineBuffer) - 1) {
      lineBuffer[lineLength++] = c;
    } else {
      lineLength = 0;
      Serial.println("error:Line too long");
    }
  }
}
