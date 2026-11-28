// Локальная веб-панель OBD для телефона (ESP32 SoftAP + HTTP polling).
#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_wifi.h>  // RSSI клиентов AP: в Arduino API его нет
#include "config_tft.h"
#include "obd_decoder.h"

#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
#include <SD.h>
extern bool sdReady;
#endif

extern unsigned long lastObdUpdateMs;
extern bool wifiReady;
extern float LPK, LPH;
extern float trip_obd_avg_fuel_consumption;
extern float current_run;
extern float since_reset_run, since_reset_avg_speed;
extern float since_reset_fuel_consumption, since_reset_avg_fuel_consumption;
extern float total_run, total_obd_fuel_consumption;
extern float total_obd_avg_fuel_consumption;
extern unsigned long since_reset_time;
extern volatile uint32_t ToyotaPacketCount, ToyotaErrorCount;
extern volatile uint8_t ToyotaID;
extern volatile uint16_t ToyotaFailBit;

WebServer webServer(80);

static const char WEB_UI_HTML[] PROGMEM = R"WEBUI(
<!doctype html>
<html lang="ru">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
  <meta name="theme-color" content="#0b1118">
  <title>Toyota OBD</title>
  <style>
    :root{color-scheme:dark;--bg:#0b1118;--panel:#121c27;--line:#243443;--muted:#91a4b5;--text:#eef6fc;--green:#63e6a5;--amber:#ffc66d;--red:#ff7185;--blue:#72c7ff}
    *{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 50% -20%,#1d3548 0,transparent 55%),var(--bg);color:var(--text);font:15px/1.4 system-ui,-apple-system,"Segoe UI",sans-serif;min-height:100vh}
    main{width:min(100%,680px);margin:auto;padding:20px 16px calc(24px + env(safe-area-inset-bottom))}.top{display:flex;align-items:center;justify-content:space-between;margin:4px 2px 20px}.brand{display:flex;gap:12px;align-items:center}.logo{width:42px;height:42px;border:1px solid #31516a;border-radius:14px;display:grid;place-items:center;color:var(--blue);font-size:22px;background:#142636}.eyebrow{font-size:11px;letter-spacing:.16em;color:var(--muted);text-transform:uppercase}.title{font-size:21px;font-weight:750;letter-spacing:-.03em}.status{display:flex;align-items:center;gap:8px;color:var(--muted);font-size:12px;border:1px solid var(--line);border-radius:99px;padding:8px 11px;background:#111a23}.dot{width:8px;height:8px;border-radius:50%;background:var(--amber);box-shadow:0 0 12px currentColor}.status.online{color:var(--green)}.status.online .dot{background:var(--green)}.status.offline{color:var(--red)}.status.offline .dot{background:var(--red)}
    .hero{position:relative;overflow:hidden;border:1px solid #294153;border-radius:24px;padding:20px 22px 18px;background:linear-gradient(135deg,#152b3a,#101a25 68%);box-shadow:0 16px 44px #0004}.hero:after{content:"";position:absolute;width:210px;height:210px;right:-105px;top:-105px;border:1px solid #ffffff0d;border-radius:50%;box-shadow:0 0 0 22px #ffffff05,0 0 0 44px #ffffff03}.hero-label{color:#9cb2c2;font-size:12px;text-transform:uppercase;letter-spacing:.12em}.rpm{font-size:clamp(54px,16vw,82px);line-height:1;font-weight:760;letter-spacing:-.065em;margin:12px 0 10px;font-variant-numeric:tabular-nums}.rpm small{font-size:15px;letter-spacing:0;color:var(--muted);font-weight:600;margin-left:7px}.bar{height:6px;border-radius:8px;background:#293b48;overflow:hidden}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#48d69a,#bded76,#ffb665);border-radius:8px;transition:width .45s ease}.hero-foot{display:flex;justify-content:space-between;color:var(--muted);font-size:11px;margin-top:8px}
    .grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin-top:12px}.card{min-height:100px;padding:14px 15px;border:1px solid var(--line);border-radius:17px;background:linear-gradient(150deg,#151f2a,#111923)}.card.primary{min-height:120px}.label{color:var(--muted);font-size:12px}.value{font-size:29px;line-height:1.1;font-weight:700;margin-top:12px;font-variant-numeric:tabular-nums;letter-spacing:-.035em}.value span{font-size:13px;font-weight:550;color:var(--muted);letter-spacing:0;margin-left:4px}.sub{font-size:11px;color:var(--muted);margin-top:5px}.section{font-size:11px;letter-spacing:.15em;text-transform:uppercase;color:#8298a9;margin:21px 3px 9px}.grid.compact .card{min-height:86px;padding:12px 14px}.grid.compact .value{font-size:23px;margin-top:8px}.footer{display:flex;justify-content:space-between;gap:10px;color:#75899a;font-size:11px;margin:17px 3px 0}.updated{font-variant-numeric:tabular-nums}
    @media(min-width:540px){main{padding-top:30px}.grid{grid-template-columns:repeat(4,minmax(0,1fr))}.card.primary{grid-column:span 2}.grid.compact{grid-template-columns:repeat(3,minmax(0,1fr))}}
  </style>
</head>
<body><main>
  <header class="top"><div class="brand"><div class="logo">⌁</div><div><div class="eyebrow">Toyota · OBD1</div><div class="title">Параметры двигателя</div></div></div><div id="status" class="status"><i class="dot"></i><span id="statusText">Подключение</span></div></header>
  <section class="hero"><div class="hero-label">Обороты двигателя</div><div class="rpm"><span id="rpm">—</span><small>об/мин</small></div><div class="bar"><i id="rpmBar"></i></div><div class="hero-foot"><span>0</span><span>Холостой ход · 700–900</span><span>6000</span></div></section>
  <section class="grid">
    <article class="card primary"><div class="label">Скорость</div><div class="value"><b id="speed">—</b><span>км/ч</span></div><div class="sub">По данным ECU</div></article>
    <article class="card primary"><div class="label">Температура ОЖ</div><div class="value"><b id="ect">—</b><span>°C</span></div><div class="sub">Охлаждающая жидкость</div></article>
    <article class="card"><div class="label">Дроссель · TPS</div><div class="value"><b id="tps">—</b><span>%</span></div></article>
    <article class="card"><div class="label">Впрыск</div><div class="value"><b id="inj">—</b><span>мс</span></div></article>
  </section>
  <div class="section">Двигатель</div>
  <section class="grid compact">
    <article class="card"><div class="label">Зажигание</div><div class="value"><b id="ign">—</b><span>°</span></div></article>
    <article class="card"><div class="label">IAC</div><div class="value"><b id="iac">—</b><span>%</span></div></article>
    <article class="card"><div class="label">Расход воздуха</div><div class="value"><b id="map">—</b><span>г/с</span></div></article>
    <article class="card"><div class="label">Лямбда · O₂</div><div class="value"><b id="o2">—</b></div></article>
    <article class="card"><div class="label">Мгновенный расход</div><div class="value"><b id="fuel">—</b><span id="fuelUnit">л/ч</span></div></article>
    <article class="card"><div class="label">Средний за поездку</div><div class="value"><b id="avg">—</b><span>л/100 км</span></div></article>
  </section>
  <div class="section">С последнего сброса</div>
  <section class="grid compact">
    <article class="card"><div class="label">Пробег</div><div class="value"><b id="sessionKm">—</b><span>км</span></div></article>
    <article class="card"><div class="label">Время</div><div class="value"><b id="sessionTime">—</b><span>ч</span></div></article>
    <article class="card"><div class="label">Средняя скорость</div><div class="value"><b id="sessionSpeed">—</b><span>км/ч</span></div></article>
    <article class="card"><div class="label">Топливо</div><div class="value"><b id="sessionFuel">—</b><span>л</span></div></article>
    <article class="card"><div class="label">Средний расход</div><div class="value"><b id="sessionAvg">—</b><span>л/100</span></div></article>
  </section>
  <div class="section">Всего</div>
  <section class="grid compact">
    <article class="card"><div class="label">Пробег</div><div class="value"><b id="totalKm">—</b><span>км</span></div></article>
    <article class="card"><div class="label">Топливо</div><div class="value"><b id="totalFuel">—</b><span>л</span></div></article>
    <article class="card"><div class="label">Средний расход</div><div class="value"><b id="totalAvg">—</b><span>л/100</span></div></article>
  </section>
  <div class="section">Диагностика OBD</div>
  <section class="grid compact">
    <article class="card"><div class="label">Пакеты</div><div class="value"><b id="packets">—</b></div></article>
    <article class="card"><div class="label">Ошибки</div><div class="value"><b id="errors">—</b></div></article>
    <article class="card"><div class="label">Последний ID</div><div class="value"><b id="lastId">—</b></div></article>
    <article class="card"><div class="label">Возраст</div><div class="value"><b id="age">—</b><span>мс</span></div></article>
    <article class="card"><div class="label">Fail bit</div><div class="value"><b id="failBit">—</b></div></article>
  </section>
  <div class="section">Система</div>
  <section class="grid compact">
    <article class="card"><div class="label">Uptime</div><div class="value"><b id="uptime">—</b><span id="uptimeUnit">ч</span></div></article>
    <article class="card"><div class="label">Heap free</div><div class="value"><b id="heap">—</b><span>КБ</span></div></article>
    <article class="card"><div class="label">Heap min</div><div class="value"><b id="heapMin">—</b><span>КБ</span></div></article>
    <article class="card"><div class="label">Heap max alloc</div><div class="value"><b id="heapMax">—</b><span>КБ</span></div></article>
    <article class="card"><div class="label">RSSI клиента</div><div class="value"><b id="rssi">—</b><span>dBm</span></div></article>
    <article class="card"><div class="label">Wi-Fi клиенты</div><div class="value"><b id="clients">—</b></div></article>
    <article class="card"><div class="label">SD свободно</div><div class="value"><b id="sdFree">—</b><span id="sdFreeUnit">ГБ</span></div></article>
  </section>
  <footer class="footer"><span id="trip">Поездка: — км</span><span class="updated" id="updated">Ожидание данных ECU</span></footer>
</main>
<script>
function put(id,v,d=0){document.getElementById(id).textContent=Number.isFinite(Number(v))?Number(v).toFixed(d):'—'}
async function refresh(){try{const r=await fetch('/api/live',{cache:'no-store'});if(!r.ok)throw Error();const d=await r.json();const s=document.getElementById('status');s.className='status '+(d.connected?'online':'offline');document.getElementById('statusText').textContent=d.connected?'Данные ECU':'Нет связи с ECU';put('rpm',d.rpm);put('speed',d.speed);put('ect',d.ect);put('tps',d.tps,1);put('inj',d.inj,1);put('ign',d.ign,1);put('iac',d.iac,0);put('map',d.map,0);put('o2',d.o2,2);put('fuel',d.speed>1?d.lpk:d.lph,1);document.getElementById('fuelUnit').textContent=d.speed>1?'л/100 км':'л/ч';put('avg',d.avg,1);put('sessionKm',d.session_km,2);put('sessionTime',d.session_time_ms/3600000,1);put('sessionSpeed',d.session_speed,1);put('sessionFuel',d.session_fuel,2);put('sessionAvg',d.session_avg,1);put('totalKm',d.total_km,1);put('totalFuel',d.total_fuel,1);put('totalAvg',d.total_avg,1);put('packets',d.packets,0);put('errors',d.errors,0);document.getElementById('lastId').textContent=d.packets>0?'0x'+Number(d.last_id).toString(16).toUpperCase():'—';document.getElementById('age').textContent=d.age>=0?String(d.age):'—';document.getElementById('failBit').textContent=(d.packets>0||d.errors>0)?(d.fail_bit>0?String(d.fail_bit):'OK'):'—';const up=Number(d.uptime_s);if(Number.isFinite(up)){if(up>=3600){put('uptime',up/3600,1);document.getElementById('uptimeUnit').textContent='ч'}else{put('uptime',up/60,0);document.getElementById('uptimeUnit').textContent='мин'}}else{document.getElementById('uptime').textContent='—';document.getElementById('uptimeUnit').textContent='ч'};put('heap',d.heap_free/1024,0);put('heapMin',d.heap_min/1024,0);put('heapMax',d.heap_max_alloc/1024,0);document.getElementById('rssi').textContent=d.wifi_rssi<0?String(d.wifi_rssi):'—';put('clients',d.wifi_clients,0);const sf=Number(d.sd_free);if(Number(d.sd_total)>0&&Number.isFinite(sf)){if(sf<107374182){put('sdFree',sf/1048576,0);document.getElementById('sdFreeUnit').textContent='МБ'}else{put('sdFree',sf/1073741824,1);document.getElementById('sdFreeUnit').textContent='ГБ'}}else{document.getElementById('sdFree').textContent='—';document.getElementById('sdFreeUnit').textContent='ГБ'};document.getElementById('trip').textContent='Поездка: '+Number(d.trip).toFixed(2)+' км';document.getElementById('rpmBar').style.width=Math.max(0,Math.min(100,d.rpm/60))+'%';document.getElementById('updated').textContent=d.connected?'Обновлено сейчас':'Последний пакет: '+(d.age<0?'нет':(d.age/1000).toFixed(1)+' с назад')}catch(e){document.getElementById('status').className='status offline';document.getElementById('statusText').textContent='Нет Wi‑Fi-связи';document.getElementById('updated').textContent='Повтор подключения…'}}
refresh();setInterval(refresh,800);
</script></body></html>
)WEBUI";

void handleLiveApi() {
  const unsigned long now = millis();
  const long age = lastObdUpdateMs == 0 ? -1 : (long)(now - lastObdUpdateMs);
  const bool connected = age >= 0 && age < 3000;

  uint64_t sdTotal = 0;
  uint64_t sdFree = 0;
#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
  // f_getfree() может блокировать loop(), поэтому статистику SD обновляем
  // не чаще раза в 10 с, а не на каждый запрос веб-панели.
  static uint64_t cachedSdTotal = 0;
  static uint64_t cachedSdFree = 0;
  static unsigned long sdStatsMs = 0;
  static bool sdStatsCached = false;
  if (!sdReady) {
    cachedSdTotal = 0;
    cachedSdFree = 0;
    sdStatsCached = false;
  } else if (!sdStatsCached || millis() - sdStatsMs > 10000UL) {
    const uint64_t total = SD.totalBytes();
    if (total > 0) {
      const uint64_t used = SD.usedBytes();
      cachedSdTotal = total;
      cachedSdFree = total > used ? total - used : 0;
      sdStatsCached = true;
    } else {
      // Карта пока недоступна: держим нули до следующего окна, чтобы
      // не опрашивать SD на каждом запросе панели.
      cachedSdTotal = 0;
      cachedSdFree = 0;
      sdStatsCached = true;
    }
    sdStatsMs = millis();
  }
  sdTotal = cachedSdTotal;
  sdFree = cachedSdFree;
#endif

  // WiFi.RSSI() в режиме AP всегда 0, поэтому берём RSSI клиента точки доступа.
  int wifiRssi = 0;
  unsigned int wifiClients = 0;
  if (wifiReady) {
    wifi_sta_list_t staList = {};
    if (esp_wifi_ap_get_sta_list(&staList) == ESP_OK) {
      wifiClients = (unsigned int)staList.num;
      if (staList.num > 0) {
        wifiRssi = (int)staList.sta[0].rssi;
      }
    }
  }

  char payload[768];
  const int payloadLen = snprintf(
      payload, sizeof(payload),
      "{\"connected\":%s,\"age\":%ld,\"rpm\":%.0f,\"speed\":%.0f,\"ect\":%.1f,\"tps\":%.1f,\"inj\":%.2f,\"ign\":%.1f,\"iac\":%.1f,\"map\":%.1f,\"o2\":%.2f,\"lph\":%.2f,\"lpk\":%.2f,\"avg\":%.2f,\"trip\":%.3f,"
      "\"session_km\":%.3f,\"session_time_ms\":%lu,\"session_speed\":%.1f,\"session_fuel\":%.3f,\"session_avg\":%.2f,"
      "\"total_km\":%.1f,\"total_fuel\":%.1f,\"total_avg\":%.1f,"
      "\"packets\":%lu,\"errors\":%lu,\"last_id\":%u,\"fail_bit\":%u,"
      "\"uptime_s\":%lu,\"heap_free\":%lu,\"heap_min\":%lu,\"heap_max_alloc\":%lu,"
      "\"wifi_rssi\":%d,\"wifi_clients\":%u,\"sd_total\":%llu,\"sd_free\":%llu}",
      connected ? "true" : "false", age,
      getOBDdata(OBD_RPM), getOBDdata(OBD_SPD), getOBDdata(OBD_ECT),
      getOBDdata(OBD_TPS), getOBDdata(OBD_INJ), getOBDdata(OBD_IGN),
      getOBDdata(OBD_IAC), getOBDdata(OBD_MAP), getOBDdata(OBD_OXSENS),
      LPH, LPK, trip_obd_avg_fuel_consumption, current_run,
      since_reset_run, since_reset_time, since_reset_avg_speed,
      since_reset_fuel_consumption, since_reset_avg_fuel_consumption,
      total_run, total_obd_fuel_consumption, total_obd_avg_fuel_consumption,
      (unsigned long)ToyotaPacketCount, (unsigned long)ToyotaErrorCount,
      (unsigned int)ToyotaID, (unsigned int)ToyotaFailBit,
      (unsigned long)(millis() / 1000UL), (unsigned long)ESP.getFreeHeap(),
      (unsigned long)ESP.getMinFreeHeap(), (unsigned long)ESP.getMaxAllocHeap(),
      wifiRssi, wifiClients, (unsigned long long)sdTotal,
      (unsigned long long)sdFree);

  if (payloadLen < 0 || payloadLen >= (int)sizeof(payload)) {
    Serial.println("JSON payload truncated");
    webServer.send(500, "application/json; charset=utf-8",
                   "{\"error\":\"payload too large\"}");
    return;
  }

  webServer.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  webServer.send(200, "application/json; charset=utf-8", payload);
}

void webUiBegin() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  const bool started = WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD, WIFI_AP_CHANNEL, false, 2);
  wifiReady = started;

  webServer.on("/", HTTP_GET, []() {
    webServer.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
  });
  webServer.on("/api/live", HTTP_GET, handleLiveApi);
  webServer.on("/favicon.ico", HTTP_GET, []() { webServer.send(204); });
  webServer.onNotFound([]() { webServer.sendHeader("Location", "/"); webServer.send(302, "text/plain", ""); });
  webServer.begin();

  Serial.printf("Web panel: %s, AP %s, IP %s\n", started ? "ready" : "AP FAILED",
                WIFI_AP_SSID, WiFi.softAPIP().toString().c_str());
}

void webUiHandleClient() {
  webServer.handleClient();
}

#endif // WEB_UI_H
