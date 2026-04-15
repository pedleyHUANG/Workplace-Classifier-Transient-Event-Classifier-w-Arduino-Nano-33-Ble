// Pedley Jiaxin Huang
// 04/08/26
// Workspace classifier

//Characterization
// mic - microphone
#include <PDM.h>
// clear - ambient brightness; proximity - object distance from sensor
#include <Arduino_APDS9960.h>
// motion - physical motion
#include <Arduino_BMI270_BMM150.h>

// parameter definition
#define MIC     0
#define CLEAR   1
#define MOTION  2
#define PROX    3

// threshold decision: 
// dark and brigt: 19
// quiet nad noisy: 80
// far and near: 220
// steady and moving: +- 0.20, 1 out bound, 0 within bound
// 1 means larger, 0 means smaller


short sampleBuffer[256];
volatile int samplesRead = 0;

int micRaw = 0;
int clearRaw = 0;
float motionRaw = 0.0;
int proxRaw = 0;

int soundFlag = 0;
int darkFlag = 0;
int movingFlag = 0;
int nearFlag = 0;

void onPDMdata() {
  int bytesAvailable = PDM.available();
  PDM.read(sampleBuffer, bytesAvailable);
  samplesRead = bytesAvailable / 2;
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  PDM.onReceive(onPDMdata);
  if (!PDM.begin(1, 16000)) {
    Serial.println("Failed to start PDM microphone.");
    while (1);
  }

  if (!APDS.begin()) {
    Serial.println("Failed to initialize APDS9960 sensor.");
    while (1);
  }

  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU.");
    while (1);
  }
}

void loop() {
  readSensors();
  computeFlags();

  String finalLabel = classifyState();

  Serial.print("raw,mic=");
  Serial.print(micRaw);
  Serial.print(",clear=");
  Serial.print(clearRaw);
  Serial.print(",motion=");
  Serial.print(motionRaw, 3);
  Serial.print(",prox=");
  Serial.println(proxRaw);

  Serial.print("flags,sound=");
  Serial.print(soundFlag);
  Serial.print(",dark=");
  Serial.print(darkFlag);
  Serial.print(",moving=");
  Serial.print(movingFlag);
  Serial.print(",near=");
  Serial.println(nearFlag);

  Serial.print("state,");
  Serial.println(finalLabel);

  delay(200);
}

void readSensors() {
  int r, g, b, c;

  if (APDS.colorAvailable()) {
    APDS.readColor(r, g, b, c);
    clearRaw = c;
  }

  if (APDS.proximityAvailable()) {
    proxRaw = APDS.readProximity();
  }

  if (samplesRead > 0) {
    long sum = 0;
    for (int i = 0; i < samplesRead; i++) {
      sum += abs(sampleBuffer[i]);
    }
    micRaw = sum / samplesRead;
    samplesRead = 0;
  }

  float x, y, z;
  if (IMU.accelerationAvailable()) {
    IMU.readAcceleration(x, y, z);
    motionRaw = y;
  }
}

void computeFlags() {
  soundFlag = (micRaw > 80) ? 1 : 0;
  darkFlag = (clearRaw < 19) ? 1 : 0;
  movingFlag = (motionRaw < -0.20 || motionRaw > 0.20) ? 1 : 0;
  nearFlag = (proxRaw < 220) ? 1 : 0;
}

String classifyState() {
  if (soundFlag == 1 && darkFlag == 0 && movingFlag == 1 && nearFlag == 1) {
    return "NOISY_BRIGHT_MOVING_NEAR";
  }
  else if (soundFlag == 1 && darkFlag == 0 && movingFlag == 0 && nearFlag == 0) {
    return "NOISY_BRIGHT_STEADY_FAR";
  }
  else if (soundFlag == 0 && darkFlag == 1 && movingFlag == 0 && nearFlag == 1) {
    return "QUIET_DARK_STEADY_NEAR";
  }
  else if (soundFlag == 0 && darkFlag == 0 && movingFlag == 0 && nearFlag == 0) {
    return "QUIET_BRIGHT_STEADY_FAR";
  }
  else {
    return "UNCLASSIFIED";
  }
}