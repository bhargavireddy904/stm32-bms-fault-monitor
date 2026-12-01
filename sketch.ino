 // Pin Definitions
const int PIN_VOLT_ADC   = A0;  // Simulated Pack Voltage (0 - 15000 mV)
const int PIN_CURR_ADC   = A1;  // Simulated Load Current (0 - 30000 mA)
const int PIN_TEMP_ADC   = A4;  // Simulated Cell Temperature (0 - 800 tenths C)

const int LED_NORMAL     = 2;   // D2 - System Healthy
const int LED_WARNING    = 3;   // D3 - Threshold Warning
const int LED_FAULT      = 4;   // D4 - Critical Fault Locked
const int RELAY_LOAD_EN  = 5;   // D5 - HIGH = Load Connected, LOW = Cutoff
const int BTN_RESET      = 6;   // D6 - Active-LOW Fault Reset Button

enum SystemState {
  STATE_INIT,
  STATE_NORMAL,
  STATE_WARNING,
  STATE_FAULT_SHUTDOWN
};

SystemState currentState = STATE_INIT;
unsigned long lastLogTime = 0;
const unsigned long LOG_INTERVAL_MS = 500;

void setup() {
  Serial.begin(115200);

  pinMode(LED_NORMAL, OUTPUT);
  pinMode(LED_WARNING, OUTPUT);
  pinMode(LED_FAULT, OUTPUT);
  pinMode(RELAY_LOAD_EN, OUTPUT);
  pinMode(BTN_RESET, INPUT_PULLUP);

  digitalWrite(RELAY_LOAD_EN, LOW);
  Serial.println("BMS Controller Booting...");
}

void loop() {
  // 1. Read ADC and scale using integer math (avoids float Flash overhead)
  int voltage_mV  = (analogRead(PIN_VOLT_ADC) * 15000L) / 1023; // 0 to 15000 mV (15.0V)
  int current_mA  = (analogRead(PIN_CURR_ADC) * 30000L) / 1023; // 0 to 30000 mA (30.0A)
  int temp_dC     = (analogRead(PIN_TEMP_ADC) * 800L)   / 1023; // 0 to 800 dC (80.0 C)

  // 2. Check safety conditions (10500 mV = 10.5V, 25000 mA = 25.0A, 600 dC = 60.0 C)
  bool isCriticalFault = (voltage_mV < 10500) || (current_mA > 25000) || (temp_dC > 600);
  bool isWarning       = (voltage_mV < 11200) || (current_mA > 20000) || (temp_dC > 450);
  bool resetPressed    = (digitalRead(BTN_RESET) == LOW);

  // 3. State Machine Transitions
  switch (currentState) {
    case STATE_INIT:
      if (!isCriticalFault) {
        currentState = STATE_NORMAL;
      } else {
        currentState = STATE_FAULT_SHUTDOWN;
      }
      break;

    case STATE_NORMAL:
      if (isCriticalFault) {
        currentState = STATE_FAULT_SHUTDOWN;
      } else if (isWarning) {
        currentState = STATE_WARNING;
      }
      break;

    case STATE_WARNING:
      if (isCriticalFault) {
        currentState = STATE_FAULT_SHUTDOWN;
      } else if (!isWarning) {
        currentState = STATE_NORMAL;
      }
      break;

    case STATE_FAULT_SHUTDOWN:
      if (!isCriticalFault && !isWarning && resetPressed) {
        currentState = STATE_NORMAL;
        Serial.println("[EVENT] Manual Reset Accepted -> NORMAL");
      }
      break;
  }

  // 4. Drive Hardware Outputs
  updateOutputs(currentState);

  // 5. Periodic UART Telemetry Log
  if (millis() - lastLogTime >= LOG_INTERVAL_MS) {
    lastLogTime = millis();
    logTelemetry(voltage_mV, current_mA, temp_dC, currentState);
  }
}

void updateOutputs(SystemState state) {
  digitalWrite(LED_NORMAL,  state == STATE_NORMAL);
  digitalWrite(LED_WARNING, state == STATE_WARNING);
  digitalWrite(LED_FAULT,   state == STATE_FAULT_SHUTDOWN);

  if (state == STATE_NORMAL || state == STATE_WARNING) {
    digitalWrite(RELAY_LOAD_EN, HIGH);
  } else {
    digitalWrite(RELAY_LOAD_EN, LOW);
  }
}

void logTelemetry(int v_mV, int i_mA, int t_dC, SystemState state) {
  Serial.print("V: "); Serial.print(v_mV / 1000); Serial.print("."); Serial.print((v_mV % 1000) / 100); Serial.print("V | ");
  Serial.print("I: "); Serial.print(i_mA / 1000); Serial.print("."); Serial.print((i_mA % 1000) / 100); Serial.print("A | ");
  Serial.print("T: "); Serial.print(t_dC / 10);   Serial.print("."); Serial.print(t_dC % 10);            Serial.print("C | State: ");

  switch (state) {
    case STATE_INIT:           Serial.println("INIT"); break;
    case STATE_NORMAL:         Serial.println("NORMAL"); break;
    case STATE_WARNING:        Serial.println("WARNING"); break;
    case STATE_FAULT_SHUTDOWN: Serial.println("FAULT_SHUTDOWN (LOCKED)"); break;
  }
}
