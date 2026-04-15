// Pedley Jiaxin Huang
// 04/09/2026
// Indoor Event Device

//Characterization
// mag - magnetic event detection
#include <Arduino_BMI270_BMM150.h>
// temp - temperature; humid - humidity
#include <Arduino_HS300x.h>
// light - ambient/color response
#include <Arduino_APDS9960.h>

#define STATE_NUM 4
#define MAG   0
#define HUMID 1
#define TEMP  2
#define LIGHT 3

float stateMatrix[STATE_NUM];

int colorR = 0;
int colorG = 0;
int colorB = 0;
int colorClear = 0;

const unsigned long COOLDOWN_MS = 1500;
unsigned long lastEventTime = 0;
String lastEventLabel = "BASELINE NORMAL";

void setup() {
  Serial.begin(115200);
  delay(1500);

  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU.");
    while (1);
  }

  if (!HS300x.begin()) {
    Serial.println("Failed to initialize humidity/temperature sensor.");
    while (1);
  }

  if (!APDS.begin()) {
    Serial.println("Failed to initialize APDS9960 sensor.");
    while (1);
  }
}

void loop() {
  readStates();

  bool magnetic_flag = (stateMatrix[MAG] < -10.0 || stateMatrix[MAG] > 10.0);
  bool humid_flag    = (stateMatrix[HUMID] > 55.0);
  bool warm_flag     = (stateMatrix[TEMP] > 28.5);
  bool light_flag    = (stateMatrix[LIGHT] > 100.0);

  String currentLabel = "BASELINE NORMAL";

  if (humid_flag && warm_flag) {
    currentLabel = "BREATH_OR_WARM_AIR_EVENT";
  } else if (magnetic_flag) {
    currentLabel = "MAGNETIC_DISTURBANCE_EVENT";
  } else if (light_flag) {
    currentLabel = "LIGHT_OR_COLOR_CHANGE_EVENT";
  } else {
    currentLabel = "BASELINE NORMAL";
  }

  unsigned long now = millis();
  if (currentLabel != lastEventLabel) {
    if (now - lastEventTime >= COOLDOWN_MS) {
      lastEventLabel = currentLabel;
      lastEventTime = now;
    }
  }

  Serial.print("raw,rh=");
  Serial.print(stateMatrix[HUMID], 1);
  Serial.print(",temp=");
  Serial.print(stateMatrix[TEMP], 1);
  Serial.print(",mag=");
  Serial.print(stateMatrix[MAG], 2);
  Serial.print(",r=");
  Serial.print(colorR);
  Serial.print(",g=");
  Serial.print(colorG);
  Serial.print(",b=");
  Serial.print(colorB);
  Serial.print(",clear=");
  Serial.println(colorClear);

  Serial.print("flags,humid_flag=");
  Serial.print(humid_flag ? 1 : 0);
  Serial.print(",warm_flag=");
  Serial.print(warm_flag ? 1 : 0);
  Serial.print(",magnetic_flag=");
  Serial.print(magnetic_flag ? 1 : 0);
  Serial.print(",light_flag=");
  Serial.println(light_flag ? 1 : 0);

  Serial.print("event,");
  Serial.println(lastEventLabel);

  delay(200);
}

void readStates() {
  float x, y, z;

  if (IMU.magneticFieldAvailable()) {
    IMU.readMagneticField(x, y, z);
    stateMatrix[MAG] = x;
  }

  stateMatrix[TEMP] = HS300x.readTemperature();
  stateMatrix[HUMID] = HS300x.readHumidity();

  if (APDS.colorAvailable()) {
    APDS.readColor(colorR, colorG, colorB, colorClear);
    stateMatrix[LIGHT] = (float)colorClear;
  }
}
