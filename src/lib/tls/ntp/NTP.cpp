// -----------------------------------------------------------------------------------------------------------------
// NTP time code
// from here: https://github.com/PaulStoffregen/Time

#include "NTP.h"

#if defined(TIME_LOCATION_SOURCE) && TIME_LOCATION_SOURCE == NTP

#include <TimeLib.h> // https://github.com/PaulStoffregen/Time/archive/master.zip

#if OPERATIONAL_MODE == WIFI
  WiFiUDP Udp;
#else
  EthernetUDP Udp;
#endif

#include "../../tasks/OnTask.h"

IPAddress timeServer = IPAddress TIME_IP_ADDR;

// local port to listen for UDP packets
unsigned int localPort = 8888;

TlsNTP *tlsNtp;

void ntpWrapper() {
  tlsNtp->poll();
}

// initialize
bool TlsNTP::init() {
  if (active) return true;
  tlsNtp = this;

  VF("MSG: TLS, start NTP monitor task (rate 5 min priority 7)... ");
  handle = tasks.add(5*60*1000L, 0, true, 7, ntpWrapper, "ntp");
  if (handle) {
    VLF("success");
    active = true;
  } else {
    VLF("FAILED!"); DLF("ERR: NTP, monitor task failed");
    active = false;
  }

  // flag that start time is unknown
  startTime = 0;

  ready = false;

  return active;
}

void TlsNTP::restart() {
}

void TlsNTP::set(JulianDate ut1) {
  ut1 = ut1;
}

void TlsNTP::set(int year, int month, int day, int hour, int minute, int second) {
  #ifdef TLS_TIMELIB
    setTime(hour, minute, second, day, month, year);
  #else
    (void)year; (void)month; (void)day; (void)hour; (void)minute; (void)second;
  #endif
}

bool TlsNTP::get(JulianDate &ut1) {
  if (!ready) return false;

  // Keep validation and conversion on the same second, including across midnight.
  const time_t ntpTime = now();
  if (year(ntpTime) >= 0 && year(ntpTime) <= 3000 && month(ntpTime) >= 1 && month(ntpTime) <= 12 && day(ntpTime) >= 1 && day(ntpTime) <= 31 &&
      hour(ntpTime) <= 23 && minute(ntpTime) <= 59 && second(ntpTime) <= 59) {
    GregorianDate greg; greg.year = year(ntpTime); greg.month = month(ntpTime); greg.day = day(ntpTime);
    greg.hour = hour(ntpTime) + minute(ntpTime)/60.0 + (second(ntpTime) + DUT1)/3600.0;
    ut1 = calendars.gregorianToJulian(greg);
  } else return false;

  return true;
}

void TlsNTP::poll() {
  Udp.begin(localPort);

  // discard any previously received packets
  unsigned long tOut = millis() + 3000U;
  while ((Udp.parsePacket() > 0) && ((long)(millis() - tOut) < 0)) {
    while (Udp.available() > 0) { if (Udp.read() < 0) break; }
    Y;
  }

  VLF("MSG: TLS, transmit NTP Request");
  sendNTPpacket(timeServer);
  uint8_t expectedOrigin[8];
  for (uint8_t i = 0; i < 8; i++) expectedOrigin[i] = packetBuffer[40 + i];

  unsigned long beginWait = millis();
  while (millis() - beginWait < 1500U) {
    Y;
    int size = Udp.parsePacket();
    if (size > 0) {
      bool fromServer = Udp.remoteIP() == timeServer && Udp.remotePort() == 123;
      int count = Udp.read(packetBuffer, NTP_PACKET_SIZE);
      // Drain rejected packets and any optional data after the NTP header.
      while (Udp.available() > 0) { if (Udp.read() < 0) break; }
      if (!fromServer || size < NTP_PACKET_SIZE || count != NTP_PACKET_SIZE) continue;

      // The server echoes this request's transmit timestamp in its origin field.
      // Reject delayed replies to an earlier query before accepting their time.
      bool matchesRequest = true;
      for (uint8_t i = 0; i < 8; i++) {
        if (packetBuffer[24 + i] != expectedOrigin[i]) matchesRequest = false;
      }
      if (!matchesRequest) continue;

      uint8_t version = (packetBuffer[0] >> 3) & 7;
      if ((version != 3 && version != 4) || (packetBuffer[0] & 7) != 4 ||
          (packetBuffer[0] >> 6) == 3 || packetBuffer[1] < 1 || packetBuffer[1] > 15) continue;

      unsigned long secsSince1900;
      // convert four bytes starting at location 40 to a long integer
      secsSince1900 =  (unsigned long)packetBuffer[40] << 24;
      secsSince1900 |= (unsigned long)packetBuffer[41] << 16;
      secsSince1900 |= (unsigned long)packetBuffer[42] << 8;
      secsSince1900 |= (unsigned long)packetBuffer[43];
      if (secsSince1900 == 0 && packetBuffer[44] == 0 && packetBuffer[45] == 0 &&
          packetBuffer[46] == 0 && packetBuffer[47] == 0) continue;

      VLF("MSG: TLS, receive NTP Response");
      time_t ntpTime = secsSince1900 - 2208988800UL;
      setTime(ntpTime);
      VLF("MSG: TLS, next NTP query in 24 hours");
      tasks.setPeriod(handle, 24L*60L*60L*1000L);
      ready = true;

      Udp.stop();
      return;
    }
  }
  DLF("MSG: TLS, no valid NTP Response :-(");
  VLF("MSG: TLS, next NTP query in 5 minutes");
  tasks.setPeriod(handle, 5*60*1000L);

  Udp.stop();
}

// send an NTP request to the time server at the given address
void TlsNTP::sendNTPpacket(IPAddress &address) {
  // set all bytes in the buffer to 0
  memset(packetBuffer, 0, NTP_PACKET_SIZE);
  // Initialize values needed to form NTP request
  // (see URL above for details on the packets)
  packetBuffer[0] = 0b11100011;   // LI, Version, Mode
  packetBuffer[1] = 0;     // Stratum, or type of clock
  packetBuffer[2] = 6;     // Polling Interval
  packetBuffer[3] = 0xEC;  // Peer Clock Precision
  // 8 bytes of zero for Root Delay & Root Dispersion
  packetBuffer[12]  = 49;
  packetBuffer[13]  = 0x4E;
  packetBuffer[14]  = 49;
  packetBuffer[15]  = 52;
  // Local whole seconds need not be synchronized. Changing low fractional bits
  // distinguish queries made within the same second, even before clock setup.
  const uint32_t seconds = (uint32_t)now() + 2208988800UL;
  const uint32_t fraction = ++requestSequence;
  for (uint8_t i = 0; i < 4; i++) {
    packetBuffer[40 + i] = (uint8_t)(seconds >> (24 - 8*i));
    packetBuffer[44 + i] = (uint8_t)(fraction >> (24 - 8*i));
  }
  // all NTP fields have been given values, now
  // you can send a packet requesting a timestamp:                 
  Udp.beginPacket(address, 123); //NTP requests are to port 123
  Udp.write(packetBuffer, NTP_PACKET_SIZE);
  Udp.endPacket();
}

#endif
