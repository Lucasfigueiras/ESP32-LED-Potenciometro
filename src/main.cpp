#include <Arduino.h>
#include "driver/twai.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#define RX_CAN_PIN 4
#define TX_CAN_PIN 5

// --------------------------CAN--------------------------//
unsigned long lastVCU1Time = 0;
unsigned long lastVCU2Time = 0;
int  ultimo_erroTWAI = -1;  
unsigned long lastBMSTime = 0;
unsigned long lastGeneralSDTime = 0;
unsigned long lastTempsSDTime = 0;
unsigned long lastTempsTime = 0;
unsigned long lastDIFFTime = 0;
int erroTWAI = 0;
twai_message_t message;
uint32_t alerts;
const char* errosTWAI[] = {        // Legenda dos erros TWAI - índice = erroTWAI
  "OK",          // 0
  "BUS_OFF",     // 1
  "ERR_PASS",    // 2
  "RX_FULL",     // 3
  "UNKNOWN"      // 4 (fallback para algo inesperado)
};

void receber_CAN();
void verificar_TWAI_status();

int i = 0;
int valor_pot = 0;
float timing = 100.0f;
long agora = 0;
int porc = 0;
long delay_print = 0;
int led;

void setup() {
  // put your setup code here, to run once:
  twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(GPIO_NUM_17, GPIO_NUM_16, TWAI_MODE_NORMAL);
  twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS(); // Frequencia do barramento
  twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL(); // Aceita todas as mensagens de todos os dispositivos (inicialmente, mas mais tarde sera filtrado pelos ids das mensagens)

  // Inicialização do driver TWAI
  if ((twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK ) || (twai_start() != ESP_OK)) {
   ESP.restart();
  } 

  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}



void loop() {
  // put your main code here, to run repeatedly:
  // verificar_TWAI_status();
  receber_CAN();
  delay(100);

  // if ((millis() - agora) >= timing){
  //   if (led == 1){
  //     digitalWrite(LED_BUILTIN, LOW);
  //     led = 0;
  //   } else {
  //     digitalWrite(LED_BUILTIN, HIGH);
  //     led = 1;
  //   }
  //   agora = millis();
  // }
}

void receber_CAN() {

  while (twai_receive(&message, 0) == ESP_OK){    // Recebe MSG do barramento
    porc = message.data[0];

    timing = (1000 - (int(porc)*9));

    Serial.printf("Percentual: %d%\n", porc);
    Serial.printf("Delay atual: %dms\n", timing);
    delay_print = millis();

  }
}

void verificar_TWAI_status(){
  if (twai_read_alerts(&alerts, pdMS_TO_TICKS(100)) == ESP_OK) {
    if (alerts & TWAI_ALERT_BUS_OFF) {
      erroTWAI = 1;
      twai_stop();
      vTaskDelay(100 / portTICK_PERIOD_MS);      
      twai_start(); // só reinicia se o problema físico for resolvido
    } else if (alerts & TWAI_ALERT_ERR_PASS) {
      erroTWAI = 2;
    } else if (alerts & TWAI_ALERT_RX_QUEUE_FULL) {
      erroTWAI = 3;
    } else {
      erroTWAI = 0;  // Nenhum erro relevante
    }
  } else {
    erroTWAI = 4;  // Erro ao ler os alerts
  }
}
// put function definitions here:


