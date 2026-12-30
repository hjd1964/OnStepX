// ethernet manager, used by the webserver and ethernet serial IP
#include "EthernetManager.h"

#if OPERATIONAL_MODE >= ETHERNET_FIRST && OPERATIONAL_MODE <= ETHERNET_LAST

#include "../tasks/OnTask.h"
#include "../nv/Nv.h"
#include "../gpioEx/GpioEx.h"

void ethernetPoll() { ethernetManager.poll(); }

static bool beginDhcp(uint8_t *mac) {
  #ifdef ESP8266
    // Ethernet2 only exposes the one-argument DHCP API.
    return Ethernet.begin(mac);
  #else
    return Ethernet.begin(mac, 1000UL, 500UL);
  #endif
}

#if MDNS_SERVER == ON
  enum MdnsReady {MD_WAIT, MD_READY, MD_FAIL};

  #if OPERATIONAL_MODE != ETHERNET_TEENSY41
    EthernetUDP udp;
    MDNS mdns(udp);
  #endif

  void mdnsPoll() {
    static MdnsReady mdnsReady = MD_WAIT;
    #if OPERATIONAL_MODE != ETHERNET_TEENSY41
      static IPAddress advertisedIp(0, 0, 0, 0);
    #endif
    // Do not publish an unspecified address while waiting for a cable or DHCP.
    if (!ethernetManager.isReady() || Ethernet.linkStatus() == LinkOFF) return;
    #if OPERATIONAL_MODE != ETHERNET_TEENSY41
      // DHCP renewal/rebinding can change the address published by mDNS.
      if (mdnsReady == MD_READY && Ethernet.localIP() != advertisedIp) mdnsReady = MD_WAIT;
    #endif
    if (mdnsReady == MD_WAIT && millis() > 5000) {
      char name[] = MDNS_NAME;
      strtohostname2(name);
      #if OPERATIONAL_MODE == ETHERNET_TEENSY41
        MDNS.begin(name, 1);
        VF("MSG: Ethernet, mDNS started for "); VL(name);
        // MDNS.addService("_http._tcp", 80); // adding a webserver service would look like this
        mdnsReady = MD_READY;
      #else
        if (mdns.begin(Ethernet.localIP(), name)) {
          advertisedIp = Ethernet.localIP();
          VF("MSG: Ethernet, mDNS started for "); VL(name);
          mdnsReady = MD_READY;
        } else {
          DF("WRN: Ethernet, mDNS start FAILED for "); DL(name);
          mdnsReady = MD_FAIL;
        }
      #endif
    }

    if (mdnsReady == MD_READY) {
      #if OPERATIONAL_MODE != ETHERNET_TEENSY41
        mdns.run();
      #endif
    }
  }
#endif

bool EthernetManager::init() {
  if (!active) {
    readSettings();
    setStation(stationNumber);

    #if defined(ETHERNET_CS_PIN) && ETHERNET_CS_PIN != OFF
      VF("MSG: Ethernet, device ETHERNET_CS_PIN ("); V(ETHERNET_CS_PIN); VL(")");
      Ethernet.init(ETHERNET_CS_PIN);
    #endif

    if (ETHERNET_RESET_PIN != OFF) {
      VF("MSG: Ethernet, device ETHERNET_RESET_PIN ("); V(ETHERNET_RESET_PIN); VL(")");
      pinModeEx2(ETHERNET_RESET_PIN, OUTPUT, LOW);
      delay(1000);
      digitalWrite(ETHERNET_RESET_PIN, HIGH);
      delay(1000);
    }

    dhcpReady = false;
    #if OPERATIONAL_MODE == ETHERNET_TEENSY41
      // NativeEthernet's static begin() waits indefinitely for a link. Its
      // bounded DHCP begin() starts the stack even with the cable unplugged.
      staticConfigPending = !settings.dhcpEnabled;
      dhcpReady = beginDhcp(settings.mac);
      if (staticConfigPending && Ethernet.linkStatus() != LinkOFF) {
        Ethernet.begin(settings.mac, IPAddress(settings.ip), IPAddress(settings.dns), IPAddress(settings.gw), IPAddress(settings.sn));
        staticConfigPending = false;
      }
    #else
    if (settings.dhcpEnabled) {
      // Bound startup waiting; a missing cable or DHCP server is temporary.
      dhcpReady = beginDhcp(settings.mac);
    } else {
      Ethernet.begin(settings.mac, IPAddress(settings.ip), IPAddress(settings.dns), IPAddress(settings.gw), IPAddress(settings.sn));
    }
    #endif
    nextDhcpAttemptMs = millis() + 30000UL;

    if (Ethernet.hardwareStatus() == EthernetNoHardware) {
      DLF("WRN: Ethernet, no hardware");
      return false;
    }

    active = true;

    VLF("MSG: Ethernet, initialized");

    if (!pollHandle) {
      pollHandle = tasks.add(1000, 0, true, 7, ethernetPoll, "EthPoll");
      if (!pollHandle) { DLF("WRN: Ethernet, couldn't start maintenance task"); }
    }

    #if MDNS_SERVER == ON
      if (!mdnsPollHandle) {
        VF("MSG: Ethernet, starting mDNS polling");
        VF(" task (rate 5ms priority 7)... ");
        mdnsPollHandle = tasks.add(5, 0, true, 7, mdnsPoll, "mdPoll");
        if (mdnsPollHandle) { VL("success"); } else { VL("FAILED!"); DLF("ERR: Ethernet, mDNS polling task failed"); }
      }
    #endif
  }

  return active;
}

void EthernetManager::restart() {
  active = false;
  VLF("MSG: Ethernet, restart");
  if (!init()) { DLF("WRN: Ethernet, restart failed"); }
}

void EthernetManager::poll() {
  if (!active) return;
  if (Ethernet.linkStatus() == LinkOFF) {
    // Retry promptly when the cable returns, without disturbing live sockets.
    nextDhcpAttemptMs = millis();
    return;
  }
  #if OPERATIONAL_MODE == ETHERNET_TEENSY41
    if (staticConfigPending) {
      Ethernet.begin(settings.mac, IPAddress(settings.ip), IPAddress(settings.dns), IPAddress(settings.gw), IPAddress(settings.sn));
      staticConfigPending = false;
    }
  #endif
  if (!settings.dhcpEnabled) return;
  if (!dhcpReady) {
    // NativeEthernet can finish DHCP in its background stack after begin().
    if (Ethernet.localIP() != IPAddress(0, 0, 0, 0)) dhcpReady = true;
    else if ((long)(millis() - nextDhcpAttemptMs) >= 0) {
      dhcpReady = beginDhcp(settings.mac);
      nextDhcpAttemptMs = millis() + 30000UL;
    }
  } else Ethernet.maintain();
}

bool EthernetManager::isReady() const {
  #if OPERATIONAL_MODE == ETHERNET_TEENSY41
    if (staticConfigPending) return false;
  #endif
  return active && Ethernet.localIP() != IPAddress(0, 0, 0, 0);
}

void EthernetManager::disconnect() {
  VLF("MSG: Ethernet, disconnect ignored!");      
}

void EthernetManager::setStation(int number) {
  if (number >= 1 && number <= EthernetStationCount) stationNumber = number;
  sta = &station[stationNumber - 1];
}

void EthernetManager::readSettings() {
  if (settingsReady) return;

  #ifdef NV_ETHERNET_SETTINGS
    VLF("MSG: Ethernet, reading settings from NV");
    if (!nv().kv().getOrInit("ETHERNET_SETTINGS", settings)) { DLF("WRN: Nv, init failed for ETHERNET_SETTINGS"); }

    for (int i = 1; i <= EthernetStationCount; i++) {
      char keyStr[24];
      snprintf(keyStr, sizeof(keyStr), "ETHERNET_STATION%u", i);
      if (!nv().kv().getOrInit(keyStr, station[i - 1])) { DF("WRN: Nv, init failed for "); DL(keyStr); }
    }
  #endif

  #if DEBUG != OFF
    int currentStationNumber = stationNumber;

    VF("MSG: Ethernet, DHCP En     = "); VL(settings.dhcpEnabled);
    VF("MSG: Ethernet, IP          = "); V(settings.ip[0]); V("."); V(settings.ip[1]); V("."); V(settings.ip[2]); V("."); VL(settings.ip[3]);
    VF("MSG: Ethernet, GW          = "); V(settings.gw[0]); V("."); V(settings.gw[1]); V("."); V(settings.gw[2]); V("."); VL(settings.gw[3]);
    VF("MSG: Ethernet, SN          = "); V(settings.sn[0]); V("."); V(settings.sn[1]); V("."); V(settings.sn[2]); V("."); VL(settings.sn[3]);

    for (int i = 1; i <= EthernetStationCount; i++) {
      setStation(i);

      VF("MSG: Ethernet, Sta"); V(stationNumber); VF(" NAME   = "); VL(sta->host);
      VF("MSG: Ethernet, Sta"); V(stationNumber); VF(" TARGET = "); V(sta->target[0]); V("."); V(sta->target[1]); V("."); V(sta->target[2]); V("."); VL(sta->target[3]);
    }
    stationNumber = currentStationNumber;
  #endif

  settingsReady = true;
}

void EthernetManager::writeSettings() {
  if (!settingsReady) return;

  #ifdef NV_ETHERNET_SETTINGS
    VLF("MSG: Ethernet, writing settings to NV");
    nv().kv().put("ETHERNET_SETTINGS", settings);

    for (int i = 1; i <= EthernetStationCount; i++) {
      char keyStr[24];
      snprintf(keyStr, sizeof(keyStr), "ETHERNET_STATION%u", i);
      nv().kv().put(keyStr, station[i - 1]);
    }
  #endif
}

EthernetManager ethernetManager;

#endif
