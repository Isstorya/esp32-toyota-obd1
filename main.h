// Главный файл проекта - содержит включения всех модулей
// Убедитесь что все .h файлы находятся в той же папке

#include "config.h"
#include "obd_decoder.h"
#include "display.h"
#include "storage.h"

#if defined(SDCARD_ENABLED)
#include "sdcard_logger.h"
#endif

// Основной код уже содержится в esp32_toyota_obd.ino
