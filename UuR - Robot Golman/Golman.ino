#include <Servo.h>

const int trigPin = 13;
const int echoPin = 12;
const int servoPin = 3; 
const int ledPin = 7; 

Servo mojServo;

const float CILJ_CM = 11.0;
const float HISTEREZIS_CM = 2.0;

const float GRANICA_LEVO_CM  = CILJ_CM - HISTEREZIS_CM; 
const float GRANICA_DESNO_CM = CILJ_CM + HISTEREZIS_CM; 
const float MIN_DOMET_CM     = 2.0;
const float MAKS_DOMET_CM    = 22.0;

const int IMPULS_NEUTRALNI_US   = 1500;
const int IMPULS_LEVO_MAKS_US   = 2600;
const int IMPULS_DESNO_MAKS_US  = 550;

const unsigned long vremePomeranjaMs = 600;
unsigned long pocetakPomeranja = 0;
bool servoSePomera = false;

const unsigned long intervalMerenja = 70;
unsigned long prethodnoMerenje = 0;

int trenutnoStanje = -99;

float izmeriRastojanjeCm() {
  pinMode(echoPin, INPUT);
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long trajanje = pulseIn(echoPin, HIGH, 25000);
  if (trajanje <= 0) {
    pinMode(echoPin, OUTPUT);
    digitalWrite(echoPin, LOW);
    delayMicroseconds(40);
    pinMode(echoPin, INPUT);
    return -1.0;
  }

  float rastojanje = (trajanje * 0.0343) / 2.0;
  if (rastojanje < MIN_DOMET_CM || rastojanje > MAKS_DOMET_CM) {
    return -1.0;
  }
  return rastojanje;
}

void zapocniPomeranje(int impulsUs) {
  mojServo.writeMicroseconds(impulsUs);
  pocetakPomeranja = millis();
  servoSePomera = true;
  digitalWrite(ledPin, HIGH);
}

void azurirajLampicuKretanja(unsigned long sada) {
  if (servoSePomera && (sada - pocetakPomeranja >= vremePomeranjaMs)) {
    servoSePomera = false;
    digitalWrite(ledPin, LOW);
  }
}

void postaviPoziciju(int novoStanje) {
  if (novoStanje == trenutnoStanje) {
    return;
  }

  trenutnoStanje = novoStanje;

  if (trenutnoStanje == -1) {
    zapocniPomeranje(IMPULS_LEVO_MAKS_US);
    Serial.print(" -> LEVO MAKS (");
    Serial.print(IMPULS_LEVO_MAKS_US);
    Serial.println(" us)");
  } else if (trenutnoStanje == 1) {
    zapocniPomeranje(IMPULS_DESNO_MAKS_US);
    Serial.print(" -> DESNO MAKS (");
    Serial.print(IMPULS_DESNO_MAKS_US);
    Serial.println(" us)");
  } else {
    zapocniPomeranje(IMPULS_NEUTRALNI_US);
    Serial.print(" -> NEUTRALNI (");
    Serial.print(IMPULS_NEUTRALNI_US);
    Serial.println(" us)");
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  mojServo.attach(servoPin, 500, 2500);
  mojServo.writeMicroseconds(IMPULS_NEUTRALNI_US);
  trenutnoStanje = 0;

  prethodnoMerenje = millis();

  Serial.println("Golman spreman: neutralni 1500 us, maksimalan hod levo/desno.");
}

void loop() {
  unsigned long sada = millis();

  azurirajLampicuKretanja(sada);

  if (sada - prethodnoMerenje >= intervalMerenja) {
    prethodnoMerenje = sada;

    float d = izmeriRastojanjeCm();

    if (d < 0.0) {
      Serial.println("Nema očitavanja -> ostaje u trenutnom položaju");
      return;
    }

    Serial.print("Rastojanje: ");
    Serial.print(d, 1);
    Serial.print(" cm");

    if (d < GRANICA_LEVO_CM) {
      postaviPoziciju(-1);
    } else if (d > GRANICA_DESNO_CM) {
      postaviPoziciju(1);
    } else {
      Serial.println(" -> Zona histerezisa (zadržava položaj)");
    }
  }
}