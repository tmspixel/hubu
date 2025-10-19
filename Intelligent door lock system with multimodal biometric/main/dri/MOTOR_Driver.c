#include "MOTOR_Driver.h"
#include "Utils.h"
#include "driver/gpio.h"

void MOTOR_Init(void) {
  gpio_config_t io_conf = {};
  io_conf.intr_type = GPIO_INTR_DISABLE;
  io_conf.mode = GPIO_MODE_OUTPUT;
  io_conf.pin_bit_mask = ((1ULL << MOTOR_PIN_0) | (1ULL << MOTOR_PIN_1));
  gpio_config(&io_conf);

  gpio_set_level(MOTOR_PIN_0, 0);
  gpio_set_level(MOTOR_PIN_1, 0);
}

void MOTOR_OpenLock(void) {
  //正转
  gpio_set_level(MOTOR_PIN_0, 1);
  gpio_set_level(MOTOR_PIN_1, 0);
  DelayMs(1000);

  gpio_set_level(MOTOR_PIN_0, 0);
  gpio_set_level(MOTOR_PIN_1, 0);
  DelayMs(1000);

  gpio_set_level(MOTOR_PIN_0, 0);
  gpio_set_level(MOTOR_PIN_1, 1);
  DelayMs(1000);

  gpio_set_level(MOTOR_PIN_0, 0);
  gpio_set_level(MOTOR_PIN_1, 0);
  DelayMs(1000);
}