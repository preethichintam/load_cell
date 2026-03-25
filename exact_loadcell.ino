/*
const int DOUT_PIN = 4;   // Data output from ADS1232 (connected to DOUT)
const int SCLK_PIN = 3;   // Serial Clock (connected to SCLK)
const int PWDN_PIN = 5;  // Power down pin (if used, optional)
//const int GAIN_PIN = 11;  // GAIN control (if used, optional)
int ans;
long loadCellValue = 0;     // Variable to store raw data

long rawValue = 0;
long offset = 0;
float scaleFactor = 1.0;

bool tareDone = false;
bool waitingForWeight = false;
bool calibrated = false;

float filteredWeight = 0;
 // -------- GET KNOWN WEIGHT --------
  static float knownWeight = 0;
long readADS1232() {
  long data = 0;

  unsigned long startTime = millis();
  while (digitalRead(DOUT_PIN) == HIGH) {
    if (millis() - startTime > 3000) {
      Serial.println("ERROR: DOUT never went LOW (is the crystal connected?)");
      return 0;
    }
  }

  // Shift out 24 bits
  for (int i = 0; i < 24; i++) {
    digitalWrite(SCLK_PIN, HIGH);
    delayMicroseconds(1);
    data <<= 1;
    if (digitalRead(DOUT_PIN) == HIGH) {
      data |= 0x1;
    }
    digitalWrite(SCLK_PIN, LOW);
    delayMicroseconds(1);
  }

  // Sign extension
  if (data & 0x800000) {
    data |= 0xFF000000;

  }
  data = -data;
  return data;
}

void setup() {
  Serial.begin(115200);
  pinMode(DOUT_PIN, INPUT);
pinMode(SCLK_PIN, OUTPUT);
digitalWrite(SCLK_PIN, LOW);
pinMode(PWDN_PIN, OUTPUT);
digitalWrite(PWDN_PIN, HIGH);



}
void loop() {
  
  //loadCellValue = readADS1232();

   // -------- TARE --------
  if ( Serial.available())
  {
    char cmd = Serial.read();

    if (cmd == 'T' || cmd == 't')
    {
      Serial.println("Taring...");

      offset = readADS1232();

      Serial.print("Offset = ");
      Serial.println(offset);


      Serial.println("Enter known weight (grams):");
    }
    else if (cmd == 'W' || cmd == 'w')
    {
      knownWeight = Serial.parseFloat();
       Serial.print("Known weight = ");
      Serial.println(knownWeight);

      Serial.println("Place weight and press C");
    }
   
    else if (cmd == 'C' || cmd == 'c')
    {
      Serial.println("Calibrating...");
     
      long value = readADS1232();

      scaleFactor = (value - offset) / knownWeight;

      Serial.print("ScaleFactor = ");
      Serial.println(scaleFactor);

      calibrated = true;
      waitingForWeight = false;

      Serial.println("Calibration complete\n");
    }
  }

 if (calibrated)
  {
    long value = readADS1232();
   
    float weight = (value - offset) / scaleFactor;
    long mapped =map(weight,5880,8000,0,10000);
    
     
    // handle negative direction
    if (scaleFactor < 0)
      weight = -weight;

    // smoothing
    filteredWeight = 0.85 * filteredWeight + 0.15 * weight;

    // dead zone
    if (abs(filteredWeight) < 5)
      filteredWeight = 0;

    Serial.print("Raw: ");
    Serial.println(value);
    
    
    Serial.print("  Weight: ");
    Serial.print(weight, 2);
    Serial.println(" g");
    

    Serial.print("  mapped is: ");
    Serial.print(mapped, 2);
    Serial.println(" g");

    delay(100);
  }
  
//Serial.print("loadCellValue is: ");
  //Serial.println(loadCellValue);
  


  
//delay(100);

}
*/
#define DOUT_PIN 4
#define SCLK_PIN 3
#define PWDN_PIN 5

long offset = 0;
float scaleFactor = 1.0;
bool calibrated = false;
float knownWeight = 0;
#define NUM_READINGS 10

// ---------- READ ADS1232 ----------
long readADS1232() {
  long data = 0;

  unsigned long startTime = millis();
  while (digitalRead(DOUT_PIN) == HIGH) {  //DOUT is HIGH when the ADC is busy, LOW when data is ready.
    if (millis() - startTime > 3000) return 0;//If more than 3 seconds pass (3000 ms), return 0 → timeout.
  }

  noInterrupts();//Temporarily disables all interrupts to ensure precise timing while reading 24 bits.
  for (int i = 0; i < 24; i++) {
    digitalWrite(SCLK_PIN, HIGH);//Set clock high to signal ADS1232 to output the next bit.
    delayMicroseconds(1);
    data <<= 1;//Shift data left by 1 bit to make room for the next bit.
    if (digitalRead(DOUT_PIN)) data |= 0x1;
    digitalWrite(SCLK_PIN, LOW);
    delayMicroseconds(1);
  }
  digitalWrite(SCLK_PIN, HIGH);
  delayMicroseconds(1);
  digitalWrite(SCLK_PIN, LOW);
  interrupts();

  if (data & 0x800000) data |= 0xFF000000;
  data = -data;
  return data;
}

// ---------- AVERAGE READINGS ----------
long getAverageRaw() {
  long sum = 0;
  int count = 0;

  for (int i = 0; i < NUM_READINGS; i++) {
    long raw = readADS1232();
    if (raw == 0) continue;  // skip invalid reading
    sum += raw;
    count++;
    delay(5);
  }

  if (count == 0) return 0;  // all invalid
  return sum / count;
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  pinMode(DOUT_PIN, INPUT);
  pinMode(SCLK_PIN, OUTPUT);
  digitalWrite(SCLK_PIN, LOW);
  pinMode(PWDN_PIN, OUTPUT);
  digitalWrite(PWDN_PIN, HIGH);

  Serial.println("Commands: T=tare, W=enter weight, C=calibrate");
}

// ---------- LOOP ----------
void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();

    if (cmd == 'T' || cmd == 't') {
      Serial.println("Taring...");
      offset = getAverageRaw();
      Serial.print("Offset = "); Serial.println(offset);
      Serial.println("Enter known weight (grams) with W");
    }
    else if (cmd == 'W' || cmd == 'w') {
      knownWeight = Serial.parseFloat();
      Serial.print("Known weight = "); Serial.println(knownWeight);
      Serial.println("Place weight and press C to calibrate");
    }
    else if (cmd == 'C' || cmd == 'c') {
      Serial.println("Calibrating...");
      long raw = getAverageRaw();
      scaleFactor = (raw - offset) / knownWeight;
      calibrated = true;
      Serial.print("ScaleFactor = "); Serial.println(scaleFactor);
      Serial.println("Calibration complete\n");
    }
  }

  if (calibrated) {
    long raw = getAverageRaw();
    if (raw == 0) return;  // ignore invalid readings

    float weight = (raw - offset) / scaleFactor;  // proper float conversion

    // optional dead zone
    if (abs(weight) < 400) weight = 0;

    // print results
    Serial.print("Weight: ");
    Serial.print(weight, 2);
    Serial.println(" g");

    delay(100);
  }
}