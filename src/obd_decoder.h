// Декодирование данных OBD1 протокола Toyota
// Формулы расшифровки из форумов carina-e.ru и corona-club.ru

#ifndef OBD_DECODER_H
#define OBD_DECODER_H

#include <stdint.h>
#include "config_tft.h"

// Декодер не зависит от глобального снимка: данные передаются буфером.

// Проверяет, что байт, нужный для параметра, реально пришёл в пакете.
bool obdFieldValid(uint8_t OBDdataIDX, uint8_t len);

// Чистое декодирование: не зависит от Arduino и глобального состояния.
float decodeObdValue(uint8_t OBDdataIDX, const uint8_t *data, uint8_t len);

// Коэффициент перевода INJ*RPM*Ls в литры в час.
float fuelFlowFactor(float ncyl, uint8_t ninjection);

// Обёртка над текущим снимком для прошивки.
float getOBDdata(uint8_t OBDdataIDX);

#endif // OBD_DECODER_H
