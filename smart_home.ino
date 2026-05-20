#define BLYNK_TEMPLATE_ID "TMPL2ma2FqfC1"
#define BLYNK_TEMPLATE_NAME "Smart zift"
#define BLYNK_AUTH_TOKEN "hnOrezdLtQomJCNlqG1lzNRSFAdcm74k"
#define BLYNK_HEARTBEAT 60
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
#include <DHT.h>

// ============================================================
//                      PIN MAP
// ============================================================
// الجهاز                   GPIO
// ----------------------- ------
// servo_door               12
// servo_garage             14 
// servo_window1            15
// servo_window2            18
// servo_laundry            19 -----                                        vcc , g , d , a 
// light_room1              4
// light_room2              5
// light_room3              32
// light_room4              25
// water_sensor (analog)    34  -------
// DHT11                    21
// FAN                      26  -------
// MQ135 (analog)           35   ← جديد
// BUZZER                   27   ← جديد
// ULTRASONIC TRIG          22   ← جديد
// ULTRASONIC ECHO          23   ← جديد
// ============================================================

Servo servo_door;
Servo servo_garage;
Servo servo_window1;
Servo servo_window2;
Servo servo_laundry;

#define LIGHT_PIN1        4
#define LIGHT_PIN2        5
#define LIGHT_PIN3        32
#define LIGHT_PIN4        25
#define WATER_SENSOR_PIN  34
#define DHT11_PIN         21
#define FAN_PIN           26
#define MQ135_PIN         35
#define BUZZER_PIN        27
#define TRIG_PIN          22
#define ECHO_PIN          23

#define GAS_THRESHOLD     600   // لو MQ135 فوق 400 → خطر
#define GARAGE_DISTANCE   20    // لو حد أقرب من 30cm → افتح الجراج

DHT dht11(DHT11_PIN, DHT11);

char auth[] = "hnOrezdLtQomJCNlqG1lzNRSFAdcm74k";
char ssid[] = "Al-Aml";
char pass[] = "WiFi#@369";

// ============================================================
// دالة قياس المسافة بالـ Ultrasonic
// ============================================================
long getDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // timeout 30ms
  long distance = duration * 0.034 / 2;           // تحويل لـ cm
  return distance;
}

void setup()
{
  Serial.begin(115200);
  WiFi.setSleep(false);

  Serial.println("=================================");
  Serial.println("SMART HOME SYSTEM STARTING...");
  Serial.println("Connecting to WiFi...");
  Serial.println("=================================");

  Blynk.begin(auth, ssid, pass);

  Serial.println("WiFi Connected!");
  Serial.println("Blynk Connected!");

  dht11.begin();

  // SERVO SETUP
  servo_door.attach(12);    delay(100); servo_door.write(0);    delay(100);
  servo_garage.attach(14);  delay(100); servo_garage.write(0);  delay(100);
  servo_window1.attach(15); delay(100); servo_window1.write(0); delay(100);
  servo_window2.attach(18); delay(100); servo_window2.write(0); delay(100);
  servo_laundry.attach(19); delay(100); servo_laundry.write(0); delay(100);
  Serial.println("Servos Initialized");

  // LIGHT SETUP
  pinMode(LIGHT_PIN1, OUTPUT); digitalWrite(LIGHT_PIN1, LOW);
  pinMode(LIGHT_PIN2, OUTPUT); digitalWrite(LIGHT_PIN2, LOW);
  pinMode(LIGHT_PIN3, OUTPUT); digitalWrite(LIGHT_PIN3, LOW);
  pinMode(LIGHT_PIN4, OUTPUT); digitalWrite(LIGHT_PIN4, LOW);
  Serial.println("Lights Initialized");

  // FAN SETUP
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, LOW);
  Serial.println("Fan Initialized");

  // BUZZER SETUP
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("Buzzer Initialized");

  // ULTRASONIC SETUP
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  Serial.println("Ultrasonic Initialized");

  // WATER + MQ135 (analog input — no pinMode needed)
  pinMode(WATER_SENSOR_PIN, INPUT);
  Serial.println("Water Sensor Initialized");
  Serial.println("MQ135 Initialized");

  Serial.println("System Ready!");
}
void loop()
{
  if (!Blynk.connected())
  {
    Serial.println("Blynk Disconnected! Reconnecting...");
    Blynk.connect();
  }
  Blynk.run();

  // ----------------------------------------------------------
  // 1) TEMPERATURE + FAN
  // ----------------------------------------------------------
  float tempC = dht11.readTemperature();
  if (!isnan(tempC))
  {
    Blynk.virtualWrite(V1, tempC);
    Serial.print("Temp: "); Serial.print(tempC); Serial.println(" C");

    if (tempC > 35)
    {
      digitalWrite(FAN_PIN, HIGH);
      Serial.println("Fan ON — Temp > 35C");
    }
    else
    {
      digitalWrite(FAN_PIN, LOW);
      Serial.println("Fan OFF — Temp <= 35C");
    }
  }
  else
  {
    Serial.println("DHT11 Error! Check GPIO 21");
  }

  // ----------------------------------------------------------
  // 2) WATER SENSOR + LAUNDRY SERVO
  // ----------------------------------------------------------
  int waterValue = analogRead(WATER_SENSOR_PIN);
  Blynk.virtualWrite(V3, waterValue);
  Serial.print("Water Value: "); Serial.println(waterValue);

  if (waterValue > 500)
  {
    servo_laundry.write(90);
    Serial.println("Water Detected! Laundry Door OPENED");
  }
  else
  {
    servo_laundry.write(0);
    Serial.println("No Water. Laundry Door CLOSED");
  }

  // ----------------------------------------------------------
  // 3) MQ135 GAS SENSOR + WINDOWS + BUZZER
  // ----------------------------------------------------------
  int gasValue = analogRead(MQ135_PIN);
  Blynk.virtualWrite(V6, gasValue);
  Serial.print("Gas Value: "); Serial.println(gasValue);

  if (gasValue > GAS_THRESHOLD)
  {
    // افتح الشبابيك
    servo_window1.write(90);
    servo_window2.write(90);
    // صفّر البازار
    digitalWrite(BUZZER_PIN, HIGH);
    Serial.println("GAS DETECTED! Windows OPENED + Buzzer ON");
  }
  else
  {
    servo_window1.write(0);
    servo_window2.write(0);
    // إيقاف البازار لو مفيش غاز ومفيش حد قريب من الجراج
    // (البازار ممكن يشتغل من الـ ultrasonic برضو — بنحسبه تحت)
    Serial.println("No Gas. Windows CLOSED");
  }

  // ----------------------------------------------------------
  // 4) ULTRASONIC + GARAGE
  // ----------------------------------------------------------
  long distance = getDistance();
  Serial.print("Distance: "); Serial.print(distance); Serial.println(" cm");

  if (distance > 0 && distance < GARAGE_DISTANCE)
  {
    servo_garage.write(90);
    digitalWrite(BUZZER_PIN, HIGH);
    Serial.println("Someone near Garage! OPENED + Buzzer ON");
  }
  else
  {
    servo_garage.write(0);
    // أوقف البازار بس لو مفيش غاز كمان
    if (gasValue <= GAS_THRESHOLD)
    {
      digitalWrite(BUZZER_PIN, LOW);
    }
    Serial.println("No one near Garage. CLOSED");
  }

  delay(500);
}

// DOOR — V12
BLYNK_WRITE(V12)
{
  int v = param.asInt();
  if (v == 1) { servo_door.write(90); Serial.println("Door OPENED"); }
  else        { servo_door.write(0);  Serial.println("Door CLOSED"); }
}

// GARAGE — V14
BLYNK_WRITE(V14)
{
  int v = param.asInt();
  if (v == 1) { servo_garage.write(90); Serial.println("Garage OPENED"); }
  else        { servo_garage.write(0);  Serial.println("Garage CLOSED"); }
}

// WINDOW1 — V15
BLYNK_WRITE(V15)
{
  int v = param.asInt();
  if (v == 1) { servo_window1.write(90); Serial.println("Window1 OPENED"); }
  else        { servo_window1.write(0);  Serial.println("Window1 CLOSED"); }
}

// WINDOW2 — V18
BLYNK_WRITE(V18)
{
  int v = param.asInt();
  if (v == 1) { servo_window2.write(90); Serial.println("Window2 OPENED"); }
  else        { servo_window2.write(0);  Serial.println("Window2 CLOSED"); }
}

// LAUNDRY — V19
BLYNK_WRITE(V19)
{
  int v = param.asInt();
  if (v == 1) { servo_laundry.write(90); Serial.println("Laundry OPENED"); }
  else        { servo_laundry.write(0);  Serial.println("Laundry CLOSED"); }
}

// ROOM 1 — V4
BLYNK_WRITE(V4)
{
  int v = param.asInt();
  if (v == 1) { digitalWrite(LIGHT_PIN1, HIGH); Serial.println("Room 1 ON"); }
  else        { digitalWrite(LIGHT_PIN1, LOW);  Serial.println("Room 1 OFF"); }
}
// ROOM 2 — V5
BLYNK_WRITE(V5)
{
  int v = param.asInt();
  if (v == 1) { digitalWrite(LIGHT_PIN2, HIGH); Serial.println("Room 2 ON"); }
  else        { digitalWrite(LIGHT_PIN2, LOW);  Serial.println("Room 2 OFF"); }
}

// ROOM 3 — V32
BLYNK_WRITE(V32)
{
  int v = param.asInt();
  if (v == 1) { digitalWrite(LIGHT_PIN3, HIGH); Serial.println("Room 3 ON"); }
  else        { digitalWrite(LIGHT_PIN3, LOW);  Serial.println("Room 3 OFF"); }
}

// ROOM 4 — V33
BLYNK_WRITE(V33)
{
  int v = param.asInt();
  if (v == 1) { digitalWrite(LIGHT_PIN4, HIGH); Serial.println("Room 4 ON"); }
  else        { digitalWrite(LIGHT_PIN4, LOW);  Serial.println("Room 4 OFF"); }
}