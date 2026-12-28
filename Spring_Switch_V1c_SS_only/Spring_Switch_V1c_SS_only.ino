/*

Spring switch for model railroad purposes (spring switch mode only).
The millis function is used to add a delay before the switch returns to normal.

Code will run on an Arduino Nano
A QC1602A 16x2 LCD with an I2C backpack shows the state and the countdown in seconds.
Requires the "LiquidCrystal I2C" library (Frank de Brabander) from the Library Manager.

20261228 - changed local LED to Flash per Julius Olajos - he's with a club in Ontario and suggested this change earlier in development
20261228 - Added a diagnostic - in either of the sensors (siding or point) is covered, the on board LED (D13) goes on. This probably 
won't be visible but is only for testing.

*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Define the states of the machine.
// (Declared before any function so the Arduino IDE's auto-generated prototypes can see it.)

enum states { idle_normal, held_normal, held_reverse };
states state = idle_normal;

// Optical sensors
int siding_sensor_pin = A0; // Siding sensor
int point_sensor_pin = A1;  // Point sensor

// Fascia hand throw toggle
int ss_hand_throw_pin = 9;

// Output to the S3 motor relay (active LOW)
int spring_throw_pin = 12;

// Unused output, held HIGH (inactive)
int variable_throw_pin = 11;

// Board LEDs (active LOW)
int yellow_led_pin = 4;
int red_led_pin = 5;
int green_led_pin = 6;

// Nano on-board LED (active HIGH): lit while any sensor input is active
int sensor_led_pin = 13;

// QC1602A LCD via I2C backpack. Nano hardware I2C: SDA = A4, SCL = A5.
// Backpack address is usually 0x27; some use 0x3F.
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() 
{
  // Set up the pins. All inputs will use the pullups.
  pinMode(siding_sensor_pin, INPUT_PULLUP);
  pinMode(point_sensor_pin, INPUT_PULLUP);
  pinMode(ss_hand_throw_pin, INPUT_PULLUP);
  pinMode(variable_throw_pin, OUTPUT);
  pinMode(spring_throw_pin, OUTPUT);
  pinMode(yellow_led_pin, OUTPUT);
  pinMode(red_led_pin, OUTPUT);
  pinMode(green_led_pin, OUTPUT);
  pinMode(sensor_led_pin, OUTPUT);

  digitalWrite(variable_throw_pin, HIGH);
  digitalWrite(spring_throw_pin, HIGH);
  digitalWrite(yellow_led_pin, HIGH);
  digitalWrite(red_led_pin, HIGH);
  digitalWrite(green_led_pin, LOW);
  digitalWrite(sensor_led_pin, LOW);

  lcd.init();
  lcd.backlight();
  lcd.clear();
}

// Set up the delays

unsigned long currentMillis = 0;
unsigned long previousMillis = 0;
unsigned long point_start_millis = 0; // when A1 (point sensor) last became active
const unsigned long interval = 10000;
const unsigned long flash_interval = 500; // yellow LED on/off time in ms while in local control

// Define the actions.

inline void set_spring_normal()
{
  digitalWrite(spring_throw_pin, HIGH);
}

inline void set_spring_reverse()
{
  digitalWrite(spring_throw_pin, LOW);
}

inline void turn_yellow_on()
{
  digitalWrite(yellow_led_pin, LOW);
}

inline void turn_yellow_off()
{
  digitalWrite(yellow_led_pin, HIGH);
}

inline void turn_red_on()
{
  digitalWrite(red_led_pin, LOW);
}

inline void turn_red_off()
{
  digitalWrite(red_led_pin, HIGH);
}

inline void turn_green_on()
{
  digitalWrite(green_led_pin, LOW);
}

inline void turn_green_off()
{
  digitalWrite(green_led_pin, HIGH);
}

inline void restart_timer()
{
  previousMillis = currentMillis;
}

inline bool timer_expired()
{
      return currentMillis - previousMillis >= interval;
}

// Display

const char* state_name(states s)
{
  switch ( s ) {
    case idle_normal:  return "IDLE NORMAL";
    case held_normal:  return "HELD NORMAL";
    case held_reverse: return "HELD REVERSE";
  }
  return "";
}

void update_display(bool point_sensor_active)
{
  // Only rewrite a line when its content changes, to avoid flicker.
  static int last_state = -1;
  static char last_line2[17] = "";
  char line[17];

  if ( (int)state != last_state ) {
    snprintf(line, sizeof(line), "%-16s", state_name(state));
    lcd.setCursor(0, 0);
    lcd.print(line);
    last_state = state;
  }

  if ( state == held_reverse && point_sensor_active ) {
    // Train on the points: count up how long A1 has been active.
    unsigned long on_points = (currentMillis - point_start_millis) / 1000;
    snprintf(line, sizeof(line), "On points:%4lu s", on_points);
  }
  else if ( state == idle_normal ) {
    snprintf(line, sizeof(line), "%-16s", "Timer: --");
  }
  else {
    // Seconds left before returning to idle, rounded up.
    unsigned long elapsed = currentMillis - previousMillis;
    unsigned long seconds = elapsed >= interval ? 0 : (interval - elapsed + 999) / 1000;
    snprintf(line, sizeof(line), "Timer: %2lu s     ", seconds);
  }

  if ( strcmp(line, last_line2) != 0 ) {
    lcd.setCursor(0, 1);
    lcd.print(line);
    strcpy(last_line2, line);
  }
}

void loop() 
{
  // Read state of sensors
  int point_sensor_value = digitalRead(point_sensor_pin);
  int siding_sensor_value = digitalRead(siding_sensor_pin);
  int ss_hand_throw_value = digitalRead(ss_hand_throw_pin);

  bool point_sensor_active = point_sensor_value == LOW;
  bool siding_sensor_active = siding_sensor_value == LOW;
  bool ss_hand_throw_active = ss_hand_throw_value == LOW;

  // On-board LED lights while either sensor is active.
  digitalWrite(sensor_led_pin, (siding_sensor_active || point_sensor_active) ? HIGH : LOW);

  // Yellow LED flashes while the hand throw toggle is on (local control).
  if ( ss_hand_throw_active && (millis() / flash_interval) % 2 == 0 ) {
    turn_yellow_on();
  }
  else {
    turn_yellow_off();
  }

  currentMillis = millis(); 

  // Note when the point sensor first becomes active, for the display.
  static bool point_was_active = false;
  if ( point_sensor_active && !point_was_active ) {
    point_start_millis = currentMillis;
  }
  point_was_active = point_sensor_active;

  switch ( state ) {

    case idle_normal: {
      // Nothing is happening.
      if ( point_sensor_active ) {
        // A train starts to cross the switch on the main.
        restart_timer();
        state = held_normal;
        turn_red_on();
        turn_green_on();
      }
      else if ( siding_sensor_active || ss_hand_throw_active ) {
        // Either a train is approaching the switch from a siding
        // or the points are reversed by hand.
        set_spring_reverse();
        restart_timer();
        state = held_reverse;
        turn_red_on();
        turn_green_off();
      }
      // else there is no change
      break;
    }

    case held_normal: {
      // A train is moving through on the main.

      // If either siding_sensor_active or ss_hand_throw_active,
      // bad things might be about to happen.
      // We must trust the operators.
      // In any case, we must not throw the points under the train,
      // so we will ignore those signals.

      if ( point_sensor_active ) {
        // A train still crosses the switch on the main.
        restart_timer();
      }
      else if ( timer_expired() ) {
        // The timer has just expired and we can go idle.
        state = idle_normal;
        turn_red_off();
        turn_green_on();
      }
      // else waiting for timer to expire
      break;
    }

    case held_reverse: {
      // A train is moving through on the siding.
      if ( point_sensor_active || siding_sensor_active || ss_hand_throw_active ) {
        // A train still crosses the switch from the siding.
        // Well, except the hand throw, which has the same effect.
        restart_timer();
      }
      else if ( timer_expired() ) {
        // The timer has just expired and we can go idle.
        set_spring_normal();
        state = idle_normal;
        turn_red_off();
        turn_green_on();
      }
      // else waiting for timer to expire
      break;
    }
  }

  update_display(point_sensor_active);
}
