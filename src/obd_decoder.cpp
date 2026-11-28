// Декодирование данных OBD1 протокола Toyota.
// Здесь нет Arduino API: файл собирается и в прошивке, и в native-тестах.

#include "obd_decoder.h"

namespace {

uint8_t fieldByte(uint8_t OBDdataIDX) {
  switch (OBDdataIDX) {
    case OBD_INJ:
    case OBD_IGN:
    case OBD_IAC:
    case OBD_RPM:
    case OBD_MAP:
    case OBD_ECT:
    case OBD_TPS:
    case OBD_SPD:
    case OBD_OXSENS:
      return OBDdataIDX;

    case OBD_FLAG_ASE:
    case OBD_FLAG_COLD:
    case OBD_FLAG_KNOCK:
    case OBD_FLAG_O2_LOOP:
    case OBD_FLAG_ENRICH:
      return 11;

    case OBD_FLAG_STARTER:
    case OBD_FLAG_IDLE:
    case OBD_FLAG_AC:
      return 12;

    case OBD_FLAG_NEUTRAL:
      return 13;

    case OBD_FLAG_MIXTURE1:
    case OBD_FLAG_MIXTURE2:
      return 14;

    default:
      return 0xFF;
  }
}

uint8_t bitAt(const uint8_t *data, uint8_t byteIdx, uint8_t bit) {
  return (data[byteIdx] >> bit) & 0x01;
}

}  // namespace

bool obdFieldValid(uint8_t OBDdataIDX, uint8_t len) {
  if (OBDdataIDX == 0) return len > 0;

  const uint8_t byteIdx = fieldByte(OBDdataIDX);
  return byteIdx != 0xFF && byteIdx < len;
}

float fuelFlowFactor(float ncyl, uint8_t ninjection) {
  return ncyl * (float)ninjection * 0.03f;
}

float decodeObdValue(uint8_t OBDdataIDX, const uint8_t *data, uint8_t len) {
  if (data == nullptr || OBDdataIDX > OBD_FLAG_MIXTURE2) {
    return 9999.99;
  }
  if (!obdFieldValid(OBDdataIDX, len)) {
    return 0;
  }

  switch (OBDdataIDX) {
    case 0:  // UNKNOWN
      return data[0];

    case OBD_INJ:  // Время впрыска форсунок = X*0.125 (мс)
      return data[OBD_INJ] * 0.125f;

    case OBD_IGN:  // Угол опережения зажигания X*0.47-30 (град)
      return data[OBD_IGN] * 0.47f - 30.0f;

    case OBD_IAC:  // Состояние клапана ХХ: X/255*100 (%)
      return data[OBD_IAC] * 0.39215f;

    case OBD_RPM:  // Частота вращения коленвала X*25 (об/мин)
      return data[OBD_RPM] * 25.0f;

    case OBD_MAP:  // Расходомер воздуха (MAP/MAF), здесь MAF: X*2 (г/с)
      return data[OBD_MAP] * 2.0f;

    case OBD_ECT: {  // Температура двигателя, кусочно-линейная формула
      const uint8_t x = data[OBD_ECT];
      if (x >= 243) return (float)(x - 243) * 9.8f + 122.0f;
      if (x >= 237) return (float)(x - 237) * 3.83f + 99.0f;
      if (x >= 228) return (float)(x - 228) * 2.11f + 80.0f;
      if (x >= 210) return (float)(x - 210) * 1.11f + 60.0f;
      if (x >= 180) return (float)(x - 180) * 0.67f + 40.0f;
      if (x >= 135) return (float)(x - 135) * 0.44f + 20.0f;
      if (x >= 82) return (float)(x - 82) * 0.38f;
      if (x >= 39) return (float)(x - 39) * 0.47f - 20.0f;
      if (x >= 15) return (float)(x - 15) * 0.83f - 40.0f;
      return (float)(x - 5) * 2.0f - 60.0f;
    }

    case OBD_TPS:  // Положение дроссельной заслонки X/1.8 (%)
      return data[OBD_TPS] / 1.8f;

    case OBD_SPD:  // Скорость автомобиля (км/ч)
      return data[OBD_SPD];

    case OBD_OXSENS:  // Лямбда-зонд
      return (float)data[OBD_OXSENS] * 0.01953125f;

    // Битовые флаги из байтов 11-14
    case OBD_FLAG_ASE:
      return bitAt(data, 11, 0);
    case OBD_FLAG_COLD:
      return bitAt(data, 11, 1);
    case OBD_FLAG_KNOCK:
      return bitAt(data, 11, 4);
    case OBD_FLAG_O2_LOOP:
      return bitAt(data, 11, 5);
    case OBD_FLAG_ENRICH:
      return bitAt(data, 11, 6);
    case OBD_FLAG_STARTER:
      return bitAt(data, 12, 0);
    case OBD_FLAG_IDLE:
      return bitAt(data, 12, 1);
    case OBD_FLAG_AC:
      return bitAt(data, 12, 2);
    case OBD_FLAG_NEUTRAL:
      return bitAt(data, 13, 3);
    case OBD_FLAG_MIXTURE1:
      return bitAt(data, 14, 4);
    case OBD_FLAG_MIXTURE2:
      return bitAt(data, 14, 5);

    default:
      return 9999.99;
  }
}
