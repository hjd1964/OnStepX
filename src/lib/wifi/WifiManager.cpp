// wifi manager, used by the webserver and wifi serial IP
#include "WifiManager.h"

#if OPERATIONAL_MODE == WIFI

#include "../tasks/OnTask.h"
#include "../nv/Nv.h"

#if STA_AUTO_RECONNECT == true
  void reconnectStationWrapper() { wifiManager.reconnectStation(); }
#endif

bool WifiManager::init() {
  if (!active) {

    readSettings();

    setStation(stationNumber);

    IPAddress ap_ip = IPAddress(settings.ap.ip);
    IPAddress ap_gw = IPAddress(settings.ap.gw);
    IPAddress ap_sn = IPAddress(settings.ap.sn);

    IPAddress sta_ip = IPAddress(sta->ip);
    IPAddress sta_gw = IPAddress(sta->gw);
    IPAddress sta_sn = IPAddress(sta->sn);

    char name[32] = HOST_NAME;
    strtohostname(name);

    #if MDNS_SERVER == ON
      WiFi.hostname(name);
    #endif

    if (settings.accessPointEnabled == false && settings.stationEnabled == false) {
      VF("MSG: WiFi, re-enabling access point mode to prevent lock-out!");
      settings.accessPointEnabled = true;
    }

    bool apStarted = false;
  TryAgain:
    if (settings.accessPointEnabled && !settings.stationEnabled) {
      VF("MSG: WiFi, starting Soft AP for SSID "); V(settings.ap.ssid); V(" PWD "); V(settings.ap.pwd); V(" CH "); VL(settings.ap.channel);
      apStarted = WiFi.softAP(settings.ap.ssid, settings.ap.pwd, settings.ap.channel);
      #if defined(CONFIG_IDF_TARGET_ESP32S2) || defined(CONFIG_IDF_TARGET_ESP32C3)
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
      #endif
      WiFi.mode(WIFI_AP);
    } else
    if (!settings.accessPointEnabled && settings.stationEnabled) {
      VF("MSG: WiFi, starting Station for SSID "); V(sta->ssid); V(" PWD "); VL(staPwd->password);
      WiFi.begin(sta->ssid, staPwd->password);
      #if defined(CONFIG_IDF_TARGET_ESP32S2) || defined(CONFIG_IDF_TARGET_ESP32C3)
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
      #endif
      WiFi.mode(WIFI_STA);
    } else
    if (settings.accessPointEnabled && settings.stationEnabled) {
      VF("MSG: WiFi, starting Soft AP for SSID "); V(settings.ap.ssid); V(" PWD "); V(settings.ap.pwd); V(" CH "); VL(settings.ap.channel);
      apStarted = WiFi.softAP(settings.ap.ssid, settings.ap.pwd, settings.ap.channel);
      VF("MSG: WiFi, starting Station for SSID "); V(sta->ssid); V(" PWD "); VL(staPwd->password);
      WiFi.begin(sta->ssid, staPwd->password);
      #if defined(CONFIG_IDF_TARGET_ESP32S2) || defined(CONFIG_IDF_TARGET_ESP32C3)
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
      #endif
      WiFi.mode(WIFI_AP_STA);
    }

    if (settings.accessPointEnabled && !apStarted) { DLF("WRN: WiFi, starting Soft AP failed"); }

    // Keep command links responsive; ESP cores may enable modem sleep by default.
    #if !defined(WIFI_MANAGER_ALLOW_SLEEP)
      #if defined(ESP32)
        WiFi.setSleep(false);
      #elif defined(ESP8266)
        WiFi.setSleepMode(WIFI_NONE_SLEEP);
      #endif
    #endif

    delay(100);

    if (settings.stationEnabled && !sta->dhcpEnabled) WiFi.config(sta_ip, sta_gw, sta_sn);
    if (settings.accessPointEnabled) WiFi.softAPConfig(ap_ip, ap_gw, ap_sn);

    // wait for connection
    if (settings.stationEnabled) {
      for (int i = 0; i < 8; i++) if (WiFi.status() != WL_CONNECTED) delay(1000); else break;
    }

    const bool stationFailed = settings.stationEnabled && WiFi.status() != WL_CONNECTED;
    if (stationFailed) {

      // if connection fails fall back to access-point mode
      if (settings.stationApFallback && !settings.accessPointEnabled) {
        DLF("WRN: WiFi, station failed; switching to AP");
        WiFi.disconnect();
        delay(3000);
        VLF("MSG: WiFi, switching to SoftAP mode");
        settings.stationEnabled = false;
        settings.accessPointEnabled = true;
        goto TryAgain;
      }

      // No fallback is needed if the AP actually started.
      if (apStarted) {
        active = true;
        DLF("WRN: WiFi, station failed; AP is available");
      } else {
        // The station failed to connect and no AP is available.
        DLF("WRN: WiFi, starting station failed");
        WiFi.disconnect();
      }
    } else {
      // An enabled AP setting does not mean its interface started successfully.
      active = apStarted || settings.stationEnabled;
      if (!active) return false;
      VLF("MSG: WiFi, started");
    }

    // A working AP still needs name service when the station cannot connect.
    if (active) {
      #if MDNS_SERVER == ON && !defined(ESP8266)
        sstrcpy(name, MDNS_NAME);
        strtohostname2(name);
        if (MDNS.begin(name)) { VF("MSG: WiFi, mDNS started for "); VL(name); } else { DF("WRN: WiFi, mDNS start FAILED for "); DL(name); }
      #elif MDNS_CLIENT == ON && !defined(ESP8266)
        // Start the resolver without registering a responder hostname.
        if (mdns_init() == ESP_OK) { VLF("MSG: WiFi, mDNS client started"); } else { DLF("WRN: WiFi, mDNS client start FAILED"); }
      #endif

      if (!stationFailed && staNameLookup && strlen(wifiManager.sta->host) > 0) {
        IPAddress ip;
        bool resolved = false;
        char name[32] = "";
        sstrcpy(name, wifiManager.sta->host);
        strtohostname(name);

        if (WiFi.hostByName(name, ip) && validip4(ip)) {
          VF("MSG: WiFi, host name "); V(name); VF(" DNS resolved to "); VL(ip.toString().c_str());
          ip4toip4(wifiManager.sta->target, ip);
          resolved = true;
        } else {
          VF("MSG: WiFi, host name "); V(name); VLF(" DNS resolution failed!");
          #if MDNS_CLIENT == ON && !defined(ESP8266)
            strtohostname2(name);
            ip = MDNS.queryHost(name);
            if (validip4(ip)) {
              ip4toip4(wifiManager.sta->target, ip);
              VF("MSG: WiFi, host name "); V(name); VF(" mDNS resolved to "); VL(ip.toString().c_str());
              resolved = true;
            } else {
              VF("MSG: WiFi, host name "); V(name); VLF(" mDNS resolution failed!");
            }
          #endif
        }

        if (!resolved && !validip4(wifiManager.sta->target) && validip4(wifiManager.sta->gw)) {
          ip4toip4(wifiManager.sta->target, wifiManager.sta->gw);
          VF("MSG: WiFi, using gateway as target "); VL(IPAddress(wifiManager.sta->target).toString().c_str());
        }
      }
    }

    #if STA_AUTO_RECONNECT == true
      if (active && settings.stationEnabled && !tasks.getHandleByName("WifiChk")) {
        // Allow time for association and DHCP before starting another attempt.
        VF("MSG: WiFi, start connection check task (rate 30s priority 7)... ");
        if (tasks.add(30000, 0, true, 7, reconnectStationWrapper, "WifiChk")) { VLF("success"); } else { VLF("FAILED!"); DLF("ERR: WiFi, connection check task failed"); }
      }
    #endif
  }

  return active;
}

#if STA_AUTO_RECONNECT == true
  void WifiManager::reconnectStation() {
    if (active && settings.stationEnabled && WiFi.status() != WL_CONNECTED) {
      VLF("MSG: WiFi, attempting reconnect");
      // disconnect() clears the saved station credentials on ESP8266.
      WiFi.reconnect();
    }
  }
#endif

void WifiManager::setStation(int number) {
  if (number >= 1 && number <= WifiStationCount) stationNumber = number;
  sta = &station[stationNumber - 1];
  staPwd = &stationPassword[stationNumber - 1];
}

void WifiManager::disconnect() {
  #if STA_AUTO_RECONNECT == true
    tasks.remove(tasks.getHandleByName("WifiChk"));
  #endif
  active = false;
  WiFi.disconnect();
  WiFi.softAPdisconnect(true);
  VLF("MSG: WiFi, disconnected");      
}

void WifiManager::readSettings() {
  if (settingsReady) return;

  #ifdef NV_WIFI_SETTINGS
    VLF("MSG: WifiManager, reading settings from NV");

    if (!nv().kv().getOrInit("WIFI_SETTINGS", settings)) { DLF("WRN: Nv, init failed for WIFI_SETTINGS"); }

    for (uint8_t i = 1; i <= WifiStationCount; i++) {
      char keyStr[24];
      snprintf(keyStr, sizeof(keyStr), "WIFI_STATION%u", i);
      if (!nv().kv().getOrInit(keyStr, station[i - 1])) { DF("WRN: Nv, init failed for "); DL(keyStr); }
      snprintf(keyStr, sizeof(keyStr), "WIFI_STATION%u_PWD", i);
      if (!nv().kv().getOrInit(keyStr, stationPassword[i - 1])) { DF("WRN: Nv, init failed for "); DL(keyStr); }
    }
  #endif

  #if DEBUG != OFF
    IPAddress ap_ip = IPAddress(settings.ap.ip);
    IPAddress ap_gw = IPAddress(settings.ap.gw);
    IPAddress ap_sn = IPAddress(settings.ap.sn);

    VF("MSG: WiFi, Master Pwd   = "); VL(settings.masterPassword);

    VF("MSG: WiFi, AP Enable    = "); VL(settings.accessPointEnabled);
    VF("MSG: WiFi, AP Fallback  = "); VL(settings.stationApFallback);

    VF("MSG: WiFi, AP SSID      = "); VL(settings.ap.ssid);
    VF("MSG: WiFi, AP PWD       = "); VL(settings.ap.pwd);
    VF("MSG: WiFi, AP CH        = "); VL(settings.ap.channel);
    VF("MSG: WiFi, AP IP        = "); VL(ap_ip.toString());
    VF("MSG: WiFi, AP GATEWAY   = "); VL(ap_gw.toString());
    VF("MSG: WiFi, AP SN        = "); VL(ap_sn.toString());

    int currentStationNumber = stationNumber;

    VF("MSG: WiFi, Sta Enable   = "); VL(settings.stationEnabled);

    VF("MSG: WiFi, Sta Select   = "); VL(stationNumber);

    for (int i = 1; i <= WifiStationCount; i++) {
      setStation(i);

      IPAddress sta_ip = IPAddress(sta->ip); UNUSED(sta_ip);
      IPAddress sta_gw = IPAddress(sta->gw); UNUSED(sta_gw);
      IPAddress sta_sn = IPAddress(sta->sn); UNUSED(sta_sn);
      IPAddress target = IPAddress(sta->target); UNUSED(target);

      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" SSID    = "); VL(sta->ssid);
      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" PWD     = "); VL(staPwd->password);
      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" DHCP En = "); VL(sta->dhcpEnabled);
      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" IP      = "); VL(sta_ip.toString());
      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" GATEWAY = "); VL(sta_gw.toString());
      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" SN      = "); VL(sta_sn.toString());
      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" NAME    = "); VL(sta->host);
      VF("MSG: WiFi, Sta"); V(stationNumber); VF(" TARGET  = "); VL(target.toString());
    }
    stationNumber = currentStationNumber;
  #endif

  settingsReady = true;
}

void WifiManager::writeSettings() {
  if (!settingsReady) return;

  #ifdef NV_WIFI_SETTINGS
    VLF("MSG: WifiManager, writing settings to NV");
    nv().kv().put("WIFI_SETTINGS", settings);

    for (uint8_t i = 1; i <= WifiStationCount; i++) {
      char keyStr[24];
      snprintf(keyStr, sizeof(keyStr), "WIFI_STATION%u", i);
      nv().kv().put(keyStr, station[i - 1]);
      snprintf(keyStr, sizeof(keyStr), "WIFI_STATION%u_PWD", i);
      nv().kv().put(keyStr, stationPassword[i - 1]);
    }
  #endif
}

WifiManager wifiManager;

#endif
