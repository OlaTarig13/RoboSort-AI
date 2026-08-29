#include <Servo.h>


const int trigPin = 2;
const int echoPin = 3;  


Servo sortingServo;
const int servoPin = 9; 

// The critical distance for detecting the presence of waste is 15 centimeters.
const int detectionDistance = 15; 

void setup() {
  Serial.begin(9600); 
  
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  sortingServo.attach(servoPin);
  sortingServo.write(0); 
}

void loop() {
  long duration;
  int distance;
  
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.034 / 2; // Calculating distance in centimeters
  
  //If an object (waste) approaches and is within the specified range
  if (distance > 0 && distance <= detectionDistance) {
    
    // Wait a full 5 seconds to ensure the trash is perfectly still in front of the camera.
    delay(5000); 
    
    // Clean the serial number buffer before sending the command to ensure there are no outdated or incorrect data.
    while(Serial.available() > 0) { Serial.read(); }
    
    // Send a text command to the Python code to begin capture and analysis.
    Serial.println("CAPTURE");
    
    // Wait for Python's response with a safety timeout (10 seconds) to prevent infinite hang-ups.
    unsigned long startTime = millis();
    bool gotResponse = false;

    while (millis() - startTime < 10000) { 
      if (Serial.available() > 0) {
        gotResponse = true;
        break; // left immediately because the data arrived.
      }
    }
    
    // 
    if (gotResponse) {
      // Reading the received letter by tha model
      char wasteType = Serial.read();
      wasteType = toupper(wasteType);
      
      if (wasteType == 'P') {         // Plastic 
        sortingServo.write(0);        // Turn to a 0-degree angle
        delay(3000);                 
      } 
      else if (wasteType == 'W') {    // Paper 
        sortingServo.write(90);       // 60 degree
        delay(3000);
      } 
      else if (wasteType == 'M') {    // Metal 
        sortingServo.write(180);      // 120 degree
        delay(3000);
      }
      else if (wasteType == 'U') {    // Unknown / Other 
        sortingServo.write(270);      // 180 degree
        delay(3000);
      }
      
     
      sortingServo.write(0); 
      delay(2000); 
      
    } else {
      Serial.println("TIMEOUT_ERROR");
    }
  }
  
  delay(100); 
}