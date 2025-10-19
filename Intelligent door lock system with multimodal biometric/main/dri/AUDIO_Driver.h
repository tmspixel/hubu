#pragma once

#include <stdint.h>

#define AUDIO_DATA_PIN 9

void AUDIO_Init(void);
void AUDIO_Play(uint8_t byte);
