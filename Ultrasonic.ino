/*
 * Ultrasonic Distance Sensor Test
 * Tests HC-SR04 ultrasonic distance measurement
 * 
 * Connections:
 * Ultrasonic VCC -> 5V
 * Ultrasonic GND -> GND
 * Ultrasonic Trig -> Pin 17
 * Ultrasonic Echo -> Pin 18
 */

#define ULTRASONIC_TRIG 17
#define ULTRASONIC_ECHO 18
#define LED_PIN 13

// Distance measurement variables
long duration = 0;
float distance = 0.0;
float lastDistance = 0.0;

// Statistics
float minDistance = 999.0;
float maxDistance = 0.0;
float distanceSum = 0.0;
int measurementCount = 0;

// Object detection
bool objectDetected = false;
float detectionThreshold = 20.0;  // 20cm threshold for object detection
unsigned long lastObjectTime = 0;
int objectDetections = 0;

void setup() {
  Serial.begin(9600);
  Serial.println("Ultrasonic Distance Sensor Test Starting...");
  
  pinMode(ULTRASONIC_TRIG, OUTPUT);
  pinMode(ULTRASONIC_ECHO, INPUT);
  pinMode(LED_PIN, OUTPUT);
  
  digitalWrite(ULTRASONIC_TRIG, LOW);
  digitalWrite(LED_PIN, LOW);
  
  Serial.println("=== HC-SR04 Ultrasonic Sensor Test ===");
  Serial.println("Place objects at different distances to test...");
  Serial.println("LED lights up when object is within 20cm");
  Serial.println();
  Serial.println("Distance(cm) | Status      | Change | Min   | Max   | Avg   | Count");
  Serial.println("-------------|-------------|--------|-------|-------|-------|-------");
  
  delay(1000);
}

void loop() {
  // Measure distance
  distance = measureDistance();
  
  if (distance > 0 && distance < 400) { // Valid reading range
    measurementCount++;
    distanceSum += distance;
    
    // Update min/max
    if (distance < minDistance) {
      minDistance = distance;
    }
    if (distance > maxDistance) {
      maxDistance = distance;
    }
    
    // Object detection
    checkObjectDetection();
    
    // Display measurement
    displayMeasurement();
    
    // Visual feedback
    controlLED();
    
    // Check for significant changes
    checkDistanceChange();
    
    lastDistance = distance;
  } else {
    Serial.println("   OUT OF RANGE  | No object   | ---    | ---   | ---   | ---   | ---");
    digitalWrite(LED_PIN, LOW);
  }
  
  // Statistics display every 50 measurements
  if (measurementCount % 50 == 0 && measurementCount > 0) {
    displayStatistics();
  }
  
  delay(200); // Measurement interval
}

// Function to measure distance using ultrasonic sensor
float measureDistance() {
  // Clear trigger pin
  digitalWrite(ULTRASONIC_TRIG, LOW);
  delayMicroseconds(2);
  
  // Send 10us pulse
  digitalWrite(ULTRASONIC_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG, LOW);
  
  // Measure echo pulse duration
  duration = pulseIn(ULTRASONIC_ECHO, HIGH, 30000); // 30ms timeout
  
  // Calculate distance (speed of sound = 343 m/s = 0.0343 cm/µs)
  // Distance = (duration * 0.0343) / 2 (divide by 2 for round trip)
  if (duration > 0) {
    return duration * 0.0343 / 2;
  } else {
    return -1; // Invalid reading
  }
}

// Function to check for object detection
void checkObjectDetection() {
  bool currentObjectDetected = (distance <= detectionThreshold);
  
  if (currentObjectDetected && !objectDetected) {
    // Object entered detection zone
    objectDetected = true;
    objectDetections++;
    lastObjectTime = millis();
    Serial.println("         >>> OBJECT DETECTED! <<<");
  } else if (!currentObjectDetected && objectDetected) {
    // Object left detection zone
    objectDetected = false;
    unsigned long detectionDuration = millis() - lastObjectTime;
    Serial.print("         >>> Object left zone after ");
    Serial.print(detectionDuration);
    Serial.println("ms <<<");
  }
}

// Function to display measurement
void displayMeasurement() {
  // Distance (formatted to 2 decimal places)
  Serial.print("    ");
  if (distance < 100) Serial.print(" ");
  if (distance < 10) Serial.print(" ");
  Serial.print(distance, 1);
  Serial.print("    | ");
  
  // Status
  String status;
  if (distance <= 5.0) {
    status = "VERY CLOSE ";
  } else if (distance <= 10.0) {
    status = "CLOSE      ";
  } else if (distance <= 20.0) {
    status = "NEAR       ";
  } else if (distance <= 50.0) {
    status = "MEDIUM     ";
  } else if (distance <= 100.0) {
    status = "FAR        ";
  } else {
    status = "VERY FAR   ";
  }
  Serial.print(status);
  Serial.print(" | ");
  
  // Change from last reading
  if (measurementCount > 1) {
    float change = distance - lastDistance;
    if (abs(change) < 0.5) {
      Serial.print("STABLE");
    } else if (change > 0) {
      Serial.print("+");
      Serial.print(change, 1);
    } else {
      Serial.print(change, 1);
    }
  } else {
    Serial.print("---");
  }
  Serial.print("  | ");
  
  // Statistics
  Serial.print(minDistance, 1);
  Serial.print(" | ");
  Serial.print(maxDistance, 1);
  Serial.print(" | ");
  Serial.print(distanceSum / measurementCount, 1);
  Serial.print(" | ");
  Serial.println(measurementCount);
}

// Function to control LED based on distance
void controlLED() {
  if (distance <= detectionThreshold) {
    // Object detected - LED on
    digitalWrite(LED_PIN, HIGH);
  } else if (distance <= 50.0) {
    // Medium range - slow blink
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 1000) {
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
      lastBlink = millis();
    }
  } else {
    // Far range - LED off
    digitalWrite(LED_PIN, LOW);
  }
}

// Function to check for significant distance changes
void checkDistanceChange() {
  if (measurementCount > 1) {
    float change = abs(distance - lastDistance);
    
    if (change > 20.0) {
      Serial.println("         >>> LARGE MOVEMENT DETECTED! <<<");
      
      // Flash LED for large movement
      for (int i = 0; i < 3; i++) {
        digitalWrite(LED_PIN, HIGH);
        delay(100);
        digitalWrite(LED_PIN, LOW);
        delay(100);
      }
    } else if (change > 10.0) {
      Serial.println("         >>> Significant movement <<<");
    }
  }
}

// Function to display detailed statistics
void displayStatistics() {
  Serial.println();
  Serial.println("=== ULTRASONIC SENSOR STATISTICS ===");
  Serial.print("Total measurements: ");
  Serial.println(measurementCount);
  Serial.print("Object detections: ");
  Serial.println(objectDetections);
  Serial.print("Minimum distance: ");
  Serial.print(minDistance, 2);
  Serial.println(" cm");
  Serial.print("Maximum distance: ");
  Serial.print(maxDistance, 2);
  Serial.println(" cm");
  Serial.print("Average distance: ");
  Serial.print(distanceSum / measurementCount, 2);
  Serial.println(" cm");
  Serial.print("Distance range: ");
  Serial.print(maxDistance - minDistance, 2);
  Serial.println(" cm");
  Serial.print("Detection rate: ");
  Serial.print((objectDetections * 100.0) / measurementCount, 1);
  Serial.println("%");
  Serial.println("====================================");
  Serial.println();
}