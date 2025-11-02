#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define TRIG_PIN 18
#define ECHO_PIN 19
#define LED_GREEN 4
#define LED_RED   5#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pins
#define TRIG_PIN 18
#define ECHO_PIN 19
#define LED_GREEN 4
#define LED_RED   5

// Adjustable threshold (in cm)
#define DISTANCE_THRESHOLD 10.0

// Initialize LCD (I2C 0x27, 16x2)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Shared distance variable
float distanceCM = 0;
SemaphoreHandle_t distanceMutex;

// --------------------- Task: Measure Distance ---------------------
void TaskMeasureDistance(void *pvParameters) {
  while (true) {
    // Trigger ultrasonic sensor
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Read echo
    long duration = pulseIn(ECHO_PIN, HIGH, 30000);  // timeout 30ms
    float cm = duration * 0.034 / 2.0;

    if (cm > 0 && cm < 400) {
      xSemaphoreTake(distanceMutex, portMAX_DELAY);
      distanceCM = cm;
      xSemaphoreGive(distanceMutex);
    }

    vTaskDelay(200 / portTICK_PERIOD_MS);
  }
}

// --------------------- Task: LED Control ---------------------
void TaskLEDControl(void *pvParameters) {
  while (true) {
    float d;
    xSemaphoreTake(distanceMutex, portMAX_DELAY);
    d = distanceCM;
    xSemaphoreGive(distanceMutex);

    if (d < DISTANCE_THRESHOLD) {
      digitalWrite(LED_RED, HIGH);
      digitalWrite(LED_GREEN, LOW);
    } else {
      digitalWrite(LED_GREEN, HIGH);
      digitalWrite(LED_RED, LOW);
    }

    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

// --------------------- Task: LCD Display ---------------------
void TaskLCDDisplay(void *pvParameters) {
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Distance:        ");  // reserve space

  while (true) {
    float d;
    xSemaphoreTake(distanceMutex, portMAX_DELAY);
    d = distanceCM;
    xSemaphoreGive(distanceMutex);

    lcd.setCursor(0, 1);
    lcd.print("      "); // clear old value
    lcd.setCursor(0, 1);
    lcd.print(d, 1);
    lcd.print(" cm");

    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

// --------------------- Setup ---------------------
void setup() {
  Serial.begin(115200);
  delay(1000);

  // Initialize pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, HIGH);

  // Create mutex for shared distance
  distanceMutex = xSemaphoreCreateMutex();

  // Create FreeRTOS tasks
  xTaskCreate(TaskMeasureDistance, "MeasureDist", 2048, NULL, 2, NULL);
  xTaskCreate(TaskLEDControl, "ControlLEDs", 1024, NULL, 1, NULL);
  xTaskCreate(TaskLCDDisplay, "LCDDisplay", 2048, NULL, 1, NULL);
}

// --------------------- Loop ---------------------
void loop() {
  // FreeRTOS tasks handle everything
}


// Initialize LCD (I2C address 0x27 is most common; change if needed)
LiquidCrystal_I2C lcd(0x27, 16, 2);

float distanceCM = 0;
SemaphoreHandle_t distanceMutex;

void TaskMeasureDistance(void *pvParameters) {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  while (true) {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);  // timeout in 30 ms
    float cm = duration * 0.034 / 2.0;

    if (cm > 0 && cm < 400) {
      xSemaphoreTake(distanceMutex, portMAX_DELAY);
      distanceCM = cm;
      xSemaphoreGive(distanceMutex);
    }

    vTaskDelay(200 / portTICK_PERIOD_MS);
  }
}

void TaskLEDControl(void *pvParameters) {
  const float threshold = 10.0;  // cm
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  while (true) {
    float d;
    xSemaphoreTake(distanceMutex, portMAX_DELAY);
    d = distanceCM;
    xSemaphoreGive(distanceMutex);

    if (d < threshold) {
      digitalWrite(LED_RED, HIGH);
      digitalWrite(LED_GREEN, LOW);
    } else {
      digitalWrite(LED_GREEN, HIGH);
      digitalWrite(LED_RED, LOW);
    }

    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

void TaskLCDDisplay(void *pvParameters) {
  lcd.init();
  lcd.backlight();

  while (true) {
    float d;
    xSemaphoreTake(distanceMutex, portMAX_DELAY);
    d = distanceCM;
    xSemaphoreGive(distanceMutex);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Distance:");
    lcd.setCursor(0, 1);
    lcd.print(d, 1);  // 1 decimal point
    lcd.print(" cm");

    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  distanceMutex = xSemaphoreCreateMutex();

  xTaskCreate(TaskMeasureDistance, "MeasureDist", 2048, NULL, 2, NULL);
  xTaskCreate(TaskLEDControl, "ControlLEDs", 1024, NULL, 1, NULL);
  xTaskCreate(TaskLCDDisplay, "LCDDisplay", 2048, NULL, 1, NULL);
}

void loop() {
  // RTOS handles everything
}
