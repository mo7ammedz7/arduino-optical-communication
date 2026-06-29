/*
  Communications v6 (Modified)

  Transmits data using a white LED and receives it using a photoresistor
  Includes Button, Tilt Switch, and Potentiometer Control with 7-segment display
  + Fan motor control on D10
*/

#define STX 0x70
#define ETX 0x71

char txButton, txTilt, txPot, txA, txB, txC, txD;
char txBuffer[8] = {0,0,0,0,0,0,0,ETX};
char rxBuffer[7];
char rxButton, rxTilt, rxPot, rxA, rxB, rxC, rxD;
int  rx_index;

// Segment pins for 7-segment display (segments a–g)

int segmentPins[] = {7, 8, 9, A5, 11, 12, 13};

// Digit patterns for 0–7
byte digits[8][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}  // 7
};

// Fan pin
int fanPin = 10;

void readInputs()
{
  //btn reading 
  int btn = digitalRead(2);
  txButton = (btn == LOW) ? 1 : 0;
//tilt reading
  int Tilt = digitalRead(5);
  txTilt = (Tilt == LOW) ? 1 : 0;

  // Read potentiometer from A1 and map to 0–7
  int potValue = analogRead(A1);
  txPot = map(potValue, 0, 1023, 0, 7);

//joy reading
  int joy = analogRead(A3);
  txA = map(joy, 0, 1023, 0, 127);

  // Unused fields
  txB = 0x00;
  txC = 0x00;
  txD = 0x00;
}

void writeOutputs()
{
  //received btn and tilt high to low 
  digitalWrite(4, (rxButton != 0) ? HIGH : LOW);
  digitalWrite(6, (rxTilt != 0) ? HIGH : LOW);

  // Display rxPot value on 7-segment
  for (int i = 0; i < 7; i++) {
    digitalWrite(segmentPins[i], digits[rxPot][i]);
  }

  // ----------------- Fan control -----------------
  int fanSpeed = map(rxA, 0, 7, 0, 255); //  speed from 0-255 ==0-7 
  analogWrite(fanPin, fanSpeed);
}

int ledState = LOW;

char encrypt(char in_char) { return in_char; }
char decrypt(char in_char) { return in_char; }

void setup()
{
  pinMode(2, INPUT_PULLUP); // Button
  pinMode(4, OUTPUT);       // Buzzer
  pinMode(5, INPUT_PULLUP); // Tilt Switch
  pinMode(6, OUTPUT);       // LED
  pinMode(3, OUTPUT);       // TX LED

  pinMode(fanPin, OUTPUT);  // Fan

  Serial.begin(9600);

  // Setup segment pins
  for (int i = 0; i < 7; i++) {
    pinMode(segmentPins[i], OUTPUT);
  }
}


const long txInterval = 200;
int tx_state = 0;
char chr;
unsigned long previousTxMillis = 0;

#define TX_START_OF_TEXT  -1
int tx_string_state = TX_START_OF_TEXT;

char getTxChar()
{
  char chr;
  switch (tx_string_state)
  {
    case TX_START_OF_TEXT:
      tx_string_state = 0;
      txBuffer[0] = txButton;
      txBuffer[1] = txTilt;
      txBuffer[2] = txPot;
      txBuffer[3] = txA;
      txBuffer[4] = txB;
      txBuffer[5] = txC;
      txBuffer[6] = txD;
      return STX;
      break;

    default:
      chr = txBuffer[tx_string_state];
      tx_string_state++;
      if (chr == ETX) {
        tx_string_state = TX_START_OF_TEXT;
        return ETX;
      } else {
        return chr;
      }
      break;
  }
}

void txChar()
{
  unsigned long currentTxMillis = millis();

  if (currentTxMillis - previousTxMillis >= txInterval)
  {
    previousTxMillis = previousTxMillis + txInterval;

    switch (tx_state)
    {
      case 0:
        chr = encrypt(getTxChar());
        digitalWrite(3, HIGH);  // Start bit
        tx_state++;
        break;

      case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        if ((chr & 0x40) != 0) {
          digitalWrite(3, HIGH);
        } else {
          digitalWrite(3, LOW);
        }
        chr = chr << 1;
        tx_state++;
        break;

      case 8:
        digitalWrite(3, HIGH);  // Stop bit
        tx_state++;
        break;

      default:
        digitalWrite(3, LOW);
        tx_state++;
        if (tx_state > 20) tx_state = 0;
        break;
    }
  }
}

const long rxInterval = 20;
int rx_state = 0;
char rx_char;
unsigned long previousRxMillis = 0;
int rx_bits[10] = {0,0,0,0,0,0,0,0,0,0};

void rxChar()
{
  unsigned long currentRxMillis = millis();
  int sensorValue;
  int i;

  if (currentRxMillis - previousRxMillis >= rxInterval)
  {
    previousRxMillis = previousRxMillis + rxInterval;
    sensorValue = analogRead(A0);

    switch (rx_state)
    {
      case 0:
        if (sensorValue >= 900) {
          rx_bits[0]++;
          rx_state++;
        }
        break;

      case 100:
        if ((rx_bits[0] >= 6) && (rx_bits[8] >= 6)) {
          rx_char = 0;
          for (i = 1; i < 8; i++) {
            rx_char = rx_char << 1;
            if (rx_bits[i] >= 6) rx_char = rx_char | 0x01;
          }
          rx_char = decrypt(rx_char);

          Serial.println(rx_char + 0);

          switch (rx_char)
          {
            case STX:
              rx_index = 0;
              break;

            case ETX:
              rxButton = rxBuffer[0];
              rxTilt   = rxBuffer[1];
              rxPot    = rxBuffer[2];
              rxA      = rxBuffer[3];
              rxB      = rxBuffer[4];
              rxC      = rxBuffer[5];
              rxD      = rxBuffer[6];
              rx_index = 0;
              break;

            default:
              rxBuffer[rx_index] = rx_char;
              rx_index++;
              break;
          }
        } else {
          Serial.println("Rx error");
        }
        for (i = 0; i < 10; i++) {
          rx_bits[i] = 0;
        }
        rx_state = 0;
        break;

      default:
        if (sensorValue >= 900) {
          rx_bits[rx_state / 10]++;
        }
        rx_state++;
        break;
    }
  }
}

void loop()
{
  readInputs();
  txChar();
  rxChar();
  writeOutputs();
}