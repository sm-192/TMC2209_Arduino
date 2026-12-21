#include <SoftwareSerial.h>
#include <TMCStepper.h>

// Pinos do Encoder KY-040
#define ENCODER_CLK      9
#define ENCODER_DT       10
#define ENCODER_SW       11

// Pinos do Driver TMC2209
#define EN_PIN           8 
#define STEP_PIN         2 
#define DIR_PIN          5 
#define SW_RX            3 
#define SW_TX            7 

#define R_SENSE       0.11f 

SoftwareSerial SOFT_SERIAL(SW_RX, SW_TX);
TMC2209Stepper driver(&SOFT_SERIAL, R_SENSE, 0b00);

long posicaoAtual = 0;

// Configuração de Velocidade e Passos
const int PASSOS_BASE = 10;     // Passos base por clique do encoder
const int DELAY_PASSO_US = 80;   // Velocidade do pulso (menor = mais rápido)

int ultimoEstadoCLK;
unsigned long ultimoTempoGiro = 0;

void setup() {
  Serial.begin(9600);
  SOFT_SERIAL.begin(115200);

  pinMode(ENCODER_CLK, INPUT_PULLUP);
  pinMode(ENCODER_DT, INPUT_PULLUP);
  pinMode(ENCODER_SW, INPUT_PULLUP);

  ultimoEstadoCLK = digitalRead(ENCODER_CLK);

  pinMode(EN_PIN, OUTPUT);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  
  digitalWrite(EN_PIN, LOW); // Driver Habilitado

  driver.begin();
  driver.toff(5);                 
  driver.blank_time(24);
  driver.microsteps(16);          
  driver.pwm_autoscale(true);     
  driver.rms_current(120); // Corrente ajustada para bom torque e velocidade
  driver.ihold(50);        

  Serial.println(F(">> Controle Direto por Encoder (Sem Limites)"));
}

void loop() {
  // 1. Leitura de Rotação do Encoder KY-040
  int estadoCLK = digitalRead(ENCODER_CLK);

  if (estadoCLK != ultimoEstadoCLK) {
    if (estadoCLK == LOW) {
      // Aceleração Dinâmica: gira rápido = avança mais passos por clique
      unsigned long agora = millis();
      int multiplicador = 1;
      
      if (agora - ultimoTempoGiro < 50) { 
        multiplicador = 30; // Giro rápido -> 3x mais passos (300 passos)
      }
      ultimoTempoGiro = agora;

      int passosParaMover = PASSOS_BASE * multiplicador;

      if (digitalRead(ENCODER_DT) != estadoCLK) {
        // Horário (Avança)
        moverPassos(HIGH, passosParaMover);
      } else {
        // Anti-Horário (Recua)
        moverPassos(LOW, -passosParaMover);
      }
    }
    ultimoEstadoCLK = estadoCLK;
  }

  // 2. Zerar Contador de Posição via Monitor Serial ('z')
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'z' || cmd == 'Z') {
      posicaoAtual = 0;
      Serial.println(F(">> Posicao zerada!"));
    }
  }
}

void moverPassos(bool direcao, int passos) {
  digitalWrite(DIR_PIN, direcao);
  
  int qtdAbsoluta = abs(passos);
  for (int i = 0; i < qtdAbsoluta; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(DELAY_PASSO_US);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(DELAY_PASSO_US);
  }

  posicaoAtual += passos;
}