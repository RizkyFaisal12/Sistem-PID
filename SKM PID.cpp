const int trigPin = 7;
const int echoPin = 8;
const int pwmPin  = 9; 

// Parameter PID
float Kp = 3.5;
float Ki = 0.08;
float Kd = 1.0;

float setpoint   = 20.0; 
float tinggiPipa = 50.0; 
float batasMaksTinggi = 25.0; 
 
// Batas PWM
const int PWM_MIN   = 0;
const int PWM_MAX   = 255; 
 

float integral = 0;
float lastTinggi = 0;
float dFiltered = 0;
unsigned long lastTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(pwmPin, OUTPUT);

  TCCR1B = (TCCR1B & 0b11111000) | 0x01;

 
  analogWrite(pwmPin, 255);
  delay(200);
  analogWrite(pwmPin, PWM_HOVER);
}

float bacaTinggiBola() {
  float data[5];
  for (int i = 0; i < 5; i++) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);

    long durasi = pulseIn(echoPin, HIGH, 20000);
    float jarakSensor = (durasi == 0) ? tinggiPipa : (durasi * 0.0343 / 2.0);
    data[i] = constrain(tinggiPipa - jarakSensor, 0, batasMaksTinggi);
    delay(8);
  }

  for (int i = 0; i < 4; i++) {
    for (int j = i + 1; j < 5; j++) {
      if (data[j] < data[i]) {
        float temp = data[i];
        data[i] = data[j];
        data[j] = temp;
      }
    }
  }
  return data[2];
}

void loop() {
  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0;

  if (dt >= 0.05) { 
    float tinggiBola = bacaTinggiBola();
    float error = setpoint - tinggiBola;

    integral += error * dt;
    integral = constrain(integral, -80.0, 80.0);

    float P = Kp * error;
    float I = Ki * integral;

    float dRaw = -(tinggiBola - lastTinggi) / dt;
    dFiltered = 0.7 * dFiltered + 0.3 * dRaw;
    float D = Kd * dFiltered;

    float output = PWM_HOVER + P + I + D;

    
    if (tinggiBola >= batasMaksTinggi && output > PWM_MAX) {
      output = PWM_MAX;
    }

    int pwmOut = constrain((int)output, PWM_MIN, PWM_MAX);
    analogWrite(pwmPin, pwmOut);

    Serial.print("Target:"); Serial.print(setpoint);
    Serial.print(",Tinggi:"); Serial.print(tinggiBola);
    Serial.print(",PWM:"); Serial.println(pwmOut);

    lastTinggi = tinggiBola;
    lastTime = now;
  }
}