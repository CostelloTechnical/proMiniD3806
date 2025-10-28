#include <Arduino.h>
#include "jct_serial.h"

jctSerial uart;

uint32_t timer_ms = millis();

const uint8_t analogResolution = 12;
const uint16_t analogMaxValue = pow(2, analogResolution) - 1;

const uint8_t feedbackVoltagePin = A0;
const uint8_t feedbackCurrentPin = A1;
const uint8_t feedbackCurrentLimitPin = A2; // CV @ 0V. CC > 0V.

const uint8_t ledPin = 13;

const uint8_t pwmCurrentPin = 9;
const uint8_t pwmVoltagePin = 10;

char message[150];
char action[4];
char parameter[20];
char value[20];
const char delimiter[] = ",";
const char c_set[] = "set";
const char c_get[] = "get";
const char c_voltage[] = "voltage";
const char c_current[] = "current";
const char c_state[] = "state";

void initPwm();
void exicuteCommand();
uint16_t analogAverge(uint8_t analogPin);
// the setup function runs once when you press reset or power the board
void setup() {
  initPwm();
  // initialize digital pin LED_BUILTIN as an output.
  uart.init(Serial, 115200);
  uart.setTerminationCharacters('<', '>');
  pinMode(ledPin, OUTPUT);
  analogReadResolution(analogResolution);
  pinMode(feedbackVoltagePin, INPUT);
  pinMode(feedbackCurrentPin, INPUT);
  pinMode(feedbackCurrentLimitPin, INPUT);
}

// the loop function runs over and over again forever
void loop() {
  uart.check();
  if(uart.getDataReady()){
    exicuteCommand();
  }

  if(millis() - timer_ms > 1000){
    digitalWrite(ledPin, !digitalRead(ledPin));
    timer_ms = millis();
  }                // wait for a second
}

void initPwm(){
  // Set BOTH pins 9 and 10 as outputs
  pinMode(pwmCurrentPin, OUTPUT);
  pinMode(pwmVoltagePin, OUTPUT);
  // --- Configure Timer1 for 1960Hz PWM ---
  TCCR1A = 0;
  TCCR1B = 0;
  // Set Fast PWM mode, TOP in ICR1
  TCCR1B = _BV(WGM13) | _BV(WGM12);
  TCCR1A = _BV(WGM11);
  // Enable non-inverting PWM on BOTH channels
  // COM1A1 = Pin 9 (Channel A)
  // COM1B1 = Pin 10 (Channel B)
  TCCR1A |= _BV(COM1A1) | _BV(COM1B1);
  // Set the TOP value to 8162 for 1960.06Hz
  ICR1 = 8162;
  // Set the prescaler to 1 (no prescaling)
  TCCR1B |= _BV(CS10);
  // --- Set initial duty cycles (INDEPENDENTLY) ---
  // Value is 0 to 8162
  OCR1A = 0;
  // Value is 0 to 8162
  OCR1B = 0;
}

uint16_t analogAverge(uint8_t analogPin){
  uint32_t analogSum = 0;
  uint8_t readings = 10;
  for(uint8_t i = 0; i < readings; i++){
    analogSum += analogRead(analogPin);
  }
  return analogSum/readings;
}

void exicuteCommand(){
  strcpy(message, uart.getReceivedCharacters());
  strcpy(action, strtok(message, delimiter));
  strcpy(parameter, strtok(NULL, delimiter));
  if (strcmp(action, c_set) == 0) {
    strcpy(value, strtok(NULL, delimiter));
  }
  if(strcmp(parameter, c_voltage) == 0){
    if (strcmp(action, c_get) == 0) {
      sprintf(message, "<%s,%s,%d>", action, parameter, analogAverge(feedbackVoltagePin));
      uart.print(message);
    }
    else if (strcmp(action, c_set) == 0) {
      OCR1A = atoi(value);
      sprintf(message, "<%s,%s,%d>", action, parameter, OCR1A);
      uart.print(message);
    }
  }
  else if(strcmp(parameter, c_current) == 0){
    if (strcmp(action, c_get) == 0) {
      sprintf(message, "<%s,%s,%d>", action, parameter, analogAverge(feedbackCurrentPin));
      uart.print(message);
    }
    else if (strcmp(action, c_set) == 0) {
      OCR1B = atoi(value);
      sprintf(message, "<%s,%s,%d>", action, parameter, OCR1B);
      uart.print(message);
    }
  }
  else if(strcmp(parameter, c_state) == 0){
    if (strcmp(action, c_get) == 0) {
      sprintf(message, "<%s,%s,%d>", action, parameter, analogAverge(feedbackCurrentLimitPin));
      uart.print(message);
    }
  }
}
