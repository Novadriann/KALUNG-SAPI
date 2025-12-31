#include <SoftwareSerial.h>
SoftwareSerial mySerial(4, 3); // Arduino RX <-- e220 TX, Arduino TX --> e220 RX
String receivedMessage = "";  // Variable to store the complete message

void setup() {
  // Start the mySerial Monitor at a baud rate of 115200
  mySerial.begin(9600);
  Serial.begin(115200);
  
  // Print an initial message to the mySerial Monitor
  Serial.println("ESP32 is ready. Please enter a message:");
}

void loop() {
  while (mySerial.available()) {
    char incomingChar = mySerial.read();  // Read each character from the buffer
    
    if (incomingChar == '\n') {  // Check if the user pressed Enter (new line character)
      // Print the message
      Serial.print("You sent: ");
      Serial.println(receivedMessage);
      
      // Clear the message buffer for the next input
      receivedMessage = "";
    } else {
      // Append the character to the message string
      receivedMessage += incomingChar;
    }
  }
}