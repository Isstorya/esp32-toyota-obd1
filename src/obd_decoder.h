// Декодирование данных OBD1 протокола Toyota
// Формулы расшифровки из форумов carina-e.ru и corona-club.ru

#ifndef OBD_DECODER_H
#define OBD_DECODER_H

#include "config_tft.h"

// Снимок последнего пакета, подготовленный в main.cpp под критической секцией.
extern uint8_t obdSnapshot[TOYOTA_MAX_BYTES];
extern uint8_t obdSnapshotLen;

// Проверяет, что байт, нужный для параметра, реально пришёл в последнем пакете.
bool obdFieldValid(byte OBDdataIDX) {
  if (OBDdataIDX == 0) return obdSnapshotLen > 0;

  uint8_t byteIdx;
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
      byteIdx = OBDdataIDX;
      break;

    case OBD_FLAG_ASE:
    case OBD_FLAG_COLD:
    case OBD_FLAG_KNOCK:
    case OBD_FLAG_O2_LOOP:
    case OBD_FLAG_ENRICH:
      byteIdx = 11;
      break;

    case OBD_FLAG_STARTER:
    case OBD_FLAG_IDLE:
    case OBD_FLAG_AC:
      byteIdx = 12;
      break;

    case OBD_FLAG_NEUTRAL:
      byteIdx = 13;
      break;

    case OBD_FLAG_MIXTURE1:
    case OBD_FLAG_MIXTURE2:
      byteIdx = 14;
      break;

    default:
      return false;
  }

  return byteIdx < obdSnapshotLen;
}

// Функция декодирования параметров OBD
float getOBDdata(byte OBDdataIDX) {
  float returnValue = 0;

  if (OBDdataIDX > OBD_FLAG_MIXTURE2) {
    return 9999.99;  // Неизвестный параметр
  }
  if (!obdFieldValid(OBDdataIDX)) {
    return 0;  // В последнем пакете этого байта не было
  }
  
  switch (OBDdataIDX) {
    case 0: // UNKNOWN
      returnValue = obdSnapshot[0];
      break;
      
    case OBD_INJ: // Время впрыска форсунок = X*0.125 (мс)
      returnValue = obdSnapshot[OBD_INJ] * 0.125;
      break;
      
    case OBD_IGN: // Угол опережения зажигания X*0.47-30 (град)
      returnValue = obdSnapshot[OBD_IGN] * 0.47 - 30.0;
      break;
      
    case OBD_IAC: // Состояние клапана ХХ: X/255*100 (%)
      returnValue = obdSnapshot[OBD_IAC] * 0.39215;
      break;
      
    case OBD_RPM: // Частота вращения коленвала X*25 (об/мин)
      returnValue = obdSnapshot[OBD_RPM] * 25;
      break;
      
    case OBD_MAP: // Расходомер воздуха (MAP/MAF)
      // X*2 (г/сек) для MAF
      // X*0.6515 (кПа) для MAP
      // X*0.97 (кПа) для турбомоторов
      returnValue = obdSnapshot[OBD_MAP] * 2;
      break;
      
    case OBD_ECT: // Температура двигателя (ECT) в градусах Цельсия
      // Нелинейная зависимость по диапазонам
      if (obdSnapshot[OBD_ECT] >= 243)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 243) * 9.8) + 122.0;
      else if (obdSnapshot[OBD_ECT] >= 237)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 237) * 3.83) + 99.0;
      else if (obdSnapshot[OBD_ECT] >= 228)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 228) * 2.11) + 80.0;
      else if (obdSnapshot[OBD_ECT] >= 210)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 210) * 1.11) + 60.0;
      else if (obdSnapshot[OBD_ECT] >= 180)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 180) * 0.67) + 40.0;
      else if (obdSnapshot[OBD_ECT] >= 135)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 135) * 0.44) + 20.0;
      else if (obdSnapshot[OBD_ECT] >= 82)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 82) * 0.38);
      else if (obdSnapshot[OBD_ECT] >= 39)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 39) * 0.47) - 20.0;
      else if (obdSnapshot[OBD_ECT] >= 15)
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 15) * 0.83) - 40.0;
      else
        returnValue = ((float)(obdSnapshot[OBD_ECT] - 5) * 2.0) - 60.0;
      break;
      
    case OBD_TPS: // Положение дроссельной заслонки
      // X/1.8 (%)
      returnValue = obdSnapshot[OBD_TPS] / 1.8;
      break;
      
    case OBD_SPD: // Скорость автомобиля (км/ч)
      returnValue = obdSnapshot[OBD_SPD];
      break;
      
    case OBD_OXSENS: // Лямбда-зонд
      returnValue = (float)obdSnapshot[OBD_OXSENS] * 0.01953125;
      break;
      
    // Битовые флаги из байтов 11-14
    case OBD_FLAG_ASE: // Переобогащение после запуска (бит 0 байта 11)
      returnValue = bitRead(obdSnapshot[11], 0);
      break;
      
    case OBD_FLAG_COLD: // Холодный двигатель (бит 1 байта 11)
      returnValue = bitRead(obdSnapshot[11], 1);
      break;
      
    case OBD_FLAG_KNOCK: // Детонация (бит 4 байта 11)
      returnValue = bitRead(obdSnapshot[11], 4);
      break;
      
    case OBD_FLAG_O2_LOOP: // Обратная связь по лямбде (бит 5 байта 11)
      returnValue = bitRead(obdSnapshot[11], 5);
      break;
      
    case OBD_FLAG_ENRICH: // Дополнительное обогащение (бит 6 байта 11)
      returnValue = bitRead(obdSnapshot[11], 6);
      break;
      
    case OBD_FLAG_STARTER: // Стартер (бит 0 байта 12)
      returnValue = bitRead(obdSnapshot[12], 0);
      break;
      
    case OBD_FLAG_IDLE: // ХХ - дроссель закрыт (бит 1 байта 12)
      returnValue = bitRead(obdSnapshot[12], 1);
      break;
      
    case OBD_FLAG_AC: // Кондиционер (бит 2 байта 12)
      returnValue = bitRead(obdSnapshot[12], 2);
      break;
      
    case OBD_FLAG_NEUTRAL: // Нейтраль (бит 3 байта 13)
      returnValue = bitRead(obdSnapshot[13], 3);
      break;
      
    case OBD_FLAG_MIXTURE1: // Смесь первой половины (бит 4 байта 14)
      returnValue = bitRead(obdSnapshot[14], 4);
      break;
      
    case OBD_FLAG_MIXTURE2: // Смесь второй половины (бит 5 байта 14)
      returnValue = bitRead(obdSnapshot[14], 5);
      break;
      
    default:
      returnValue = 9999.99; // Ошибка
  }
  
  return returnValue;
}

#endif // OBD_DECODER_H
