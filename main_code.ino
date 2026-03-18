#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <HardwareSerial.h>

#define buzzer 25


LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_MPU6050 mpu;
HardwareSerial sim800(1);

unsigned long previousMillis = 0;
const long interval = 5000;

String num = "9844120276"; //number


float threshold = 10.5;
int confirmCount = 0;
bool alertSent = false;

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("System Ready");

  if (!mpu.begin()) {
    lcd.setCursor(0, 1);
    lcd.print("MPU Error");
    while (1)
      ;
  }

  // New ESP32 Core 3.x PWM style
  ledcAttach(buzzer, 1000, 8);  // pin, frequency, resolution

  sim800.begin(9600, SERIAL_8N1, 16, 17);

  delay(2000);
}

void loop() {

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float magnitude = sqrt(
    a.acceleration.x * a.acceleration.x + a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z);

  lcd.setCursor(0, 1);
  lcd.print("Int:");
  lcd.print(magnitude);
  lcd.print("   ");

  if (magnitude > threshold) {
    confirmCount++;
  } else {
    confirmCount = 0;
    alertSent = false;
  }

  if (confirmCount >= 2 && !alertSent) {

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("EARTHQUAKE!");

    // Buzzer ON
    ledcWriteTone(buzzer, 1000);

    // GSM Call
    sim800.println("ATD"+num+";");  // <-- Replace with your number
    delay(15000);
    sim800.println("ATH");

    // Buzzer OFF
    ledcWriteTone(buzzer, 0);

    alertSent = true;
    confirmCount = 0;
  }
  unsigned long currentMillis = millis();
  if (alertSent) {
    if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis;
      alertSent = false;
      lcd.clear();
      lcd.setCursor(0, 0);
  lcd.print("System Ready");
    }
  }
  delay(200);
}
