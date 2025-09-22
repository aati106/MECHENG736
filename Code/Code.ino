#include <Wire.h>
#include "Adafruit_MLX90393.h"
#include <Servo.h>

Adafruit_MLX90393 mlx;
Servo servo;
Servo servo2; // second servo

const uint8_t MLX_ADDR = 0x18;
const uint8_t SERVO_PIN = 9;
const uint8_t SECOND_SERVO_PIN = 10;

// ---- flip this to swap states ----
const bool RUN_WHEN_HIGH = true; // true = ON when high, false = ON when low
// ----------------------------------

// Continuous-rotation servo pulses (tune STOP_US to your neutral)
const int STOP_US = 1500;      // ~1490–1510 typically
const int RUN_US = 2500;       // forward direction
const int RUN_REVERSE = 500;  // reverse direction

// Thresholds for Z axis with hysteresis (µT)
float Z_HIGH = 300.0;   // becomes HIGH when Z > baselineZ + Z_HIGH
float Z_LOW  = 180.0;   // becomes LOW when Z < baselineZ + Z_LOW

float baselineZ = 0.0;
bool magHigh = false;   // state: is the field "high" right now?

void setup() {
  Serial.begin(115200);
  while(!Serial) {}

  Wire.begin();
  if (!mlx.begin_I2C(MLX_ADDR)) {
    Serial.println("MLX init fail");
    while(1) {}
  }

  mlx.setGain(MLX90393_GAIN_1X);
  mlx.setResolution(MLX90393_Z, MLX90393_RES_16);

  servo.attach(SERVO_PIN);
  servo2.attach(SECOND_SERVO_PIN); // attach second servo
  servo.writeMicroseconds(STOP_US); // start stopped
  servo2.writeMicroseconds(STOP_US);

  // Baseline Z (~200 ms)
  float acc = 0;
  int n = 0;
  for (int i = 0; i < 80; i++) {
    float x, y, z;
    if (mlx.readData(&x, &y, &z)) {
      acc += z;
      n++;
    }
    delay(3);
  }
  baselineZ = (n ? acc / n : 0.0);

  Serial.print("Baseline Z ≈ "); Serial.print(baselineZ, 1); Serial.println(" µT");
  Serial.print("HIGH if Z > "); Serial.println(baselineZ + Z_HIGH, 1);
  Serial.print("LOW if Z < "); Serial.println(baselineZ + Z_LOW, 1);
  Serial.print("RUN_WHEN_HIGH = "); Serial.println(RUN_WHEN_HIGH ? "true" : "false");
}

void loop() {
  float x, y, z;
  if (!mlx.readData(&x, &y, &z)) return;

  if (z > -200) {
    magHigh = true;
  } else {
    magHigh = false;
  }

  // Map magnetic state to servo commands
  bool run = RUN_WHEN_HIGH ? magHigh : !magHigh;
  
  // write both servos at the same time
  int pulse = run ? RUN_US : STOP_US;
  if(magHigh == true){
    servo.writeMicroseconds(pulse);
    servo2.writeMicroseconds(RUN_REVERSE);
  } else {
    servo.writeMicroseconds(STOP_US);
    servo2.writeMicroseconds(STOP_US);
  }


  delay(200);

  // Debug
  Serial.print("Z="); Serial.print(z, 1);
  Serial.print(" magState="); Serial.print(magHigh ? "HIGH" : "LOW");
  Serial.print(" servo="); Serial.println(run ? "RUN" : "STOP");

  delay(50);
}
