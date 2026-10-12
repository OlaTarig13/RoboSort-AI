#include <Servo.h>
// --- Pin Configurations & Constants ---
const int trigPin = 2;  // Ultrasonic sensor Trigger pin connected to Digital Pin 2
const int echoPin = 3;  // Ultrasonic sensor Echo pin connected to Digital Pin 3


Servo sortingServo;// Create a servo object to control the sorting mechanism
const int servoPin = 9; // Servo signal pin connected to PWM Pin 9

// The critical distance for detecting the presence of waste (in centimeters).
const int detectionDistance = 15; 

void setup() {
  // Initialize Serial communication at 9600 baud rate for Python-Arduino data exchange
  Serial.begin(9600); 
  
  // Configure ultrasonic sensor pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  // Attach the servo motor and initialize its home position to 0 degrees
  sortingServo.attach(servoPin);
  sortingServo.write(0); 
}

void loop() {
  long duration;
  int distance;
  
  // --- Ultrasonic Sensor Trigger Pulse ---
  // Send a short 10-microsecond pulse to the trigger pin to initiate a distance measurement
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Measure the travel time of the sound wave and calculate the distance in centimeters
  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.034 / 2;
  
  // --- Waste Detection Logic ---
  // Check if an object (waste) is placed within the specified threshold range (<= 15 cm)
  if (distance > 0 && distance <= detectionDistance) {
    
    // Wait a full 5 seconds to ensure the trash is completely still in front of the camera.
    delay(5000); 
    
    // Clear the serial buffer to ensure no outdated or residual data interferes with the communication.
    while(Serial.available() > 0) { Serial.read(); }
    
    // Send a trigger command ("CAPTURE") to the Python script to start image capture and AI classification.
    Serial.println("CAPTURE");
    
    // --- Waiting for AI Response with Timeout Protection ---
    unsigned long startTime = millis();
    bool gotResponse = false;

    // Listen for Python's response with a 10-second safety timeout to prevent infinite hanging.
    while (millis() - startTime < 10000) { 
      if (Serial.available() > 0) {
        gotResponse = true;
        break; // Exit loop immediately once data arrives.
      }
    }
    
    // --- Sorting Mechanism Based on AI Classification ---
    if (gotResponse) {
      // Read the character sent by the AI model via serial
      char wasteType = Serial.read();
      wasteType = toupper(wasteType);// Normalize to uppercase for safety
      
      if (wasteType == 'P') {         // Plastic Waste
        sortingServo.write(0);        // Move servo to 0 degrees (Plastic bin)
        delay(3000);                 
      } 
      else if (wasteType == 'W') {    // Paper Waste
        sortingServo.write(90);       // Move servo to 90 degrees (Paper bin)
        delay(3000);
      } 
      else if (wasteType == 'M') {    // Metal Waste
        sortingServo.write(180);      // Move servo to 180 degrees (Metal bin)
        delay(3000);
      }
      else if (wasteType == 'U') {    // Unknown / Other Waste
        sortingServo.write(270);      // Move servo to position (General bin)
        delay(3000);
      }
      
     // Reset the sorting servo back to the default home position (0 degrees)
      sortingServo.write(0); 
      delay(2000); 
      
    } else {
      // Handle communication timeout error if Python fails to respond
      Serial.println("TIMEOUT_ERROR");
    }
  }

  // Short stabilization delay before the next sensor polling cycle
  delay(100); 
}
