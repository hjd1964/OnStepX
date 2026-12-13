// -----------------------------------------------------------------------------------
// IP communication routines

#include "Serial_IP_Ethernet.h"

#if OPERATIONAL_MODE >= ETHERNET_FIRST && OPERATIONAL_MODE <= ETHERNET_LAST && SERIAL_SERVER != OFF

  #include "../tasks/OnTask.h"

  void IPSerial::begin(long port, unsigned long clientTimeoutMs, bool persist) {
    if (active) return;

    // special case where the port is the most common baud rate
    // so a standard call to begin(baud_rate) can still work
    if ((port < 9000 || port >= 10000 || port == 9600) && clientTimeoutMs == 2000 && persist == false) port = 9999;

    this->port = port;
    this->clientTimeoutMs = clientTimeoutMs;
    this->persist = persist;

    if (!ethernetManager.init()) {
      DLF("WRN: IPSerial, failed to start Ethernet");
      return;
    }
    if (!ethernetManager.isReady()) return;

    cmdSvr = new EthernetServer(port);
    if (cmdSvr == nullptr) { DLF("ERR: IPSerial, couldn't allocate Ethernet server!"); return; }
    cmdSvr->begin();
    VF("MSG: IPSerial, started EthernetServer on port "); VL(port);

    active = true;

    tasks.yield(1000);
  }

  void IPSerial::restart() {
    // A failed startup has no server yet; retry with the saved configuration.
    if (!active) {
      if (port >= 0) begin(port, clientTimeoutMs, persist);
      return;
    }
    if (!ethernetManager.active) return;

    VLF("IPSerial, restarted EthernetServer");
    cmdSvr->begin();
  }

  void IPSerial::end() {
    if (cmdSvrClient.connected()) {
      #if DEBUG_CMDSERVER == ON
        VLF("MSG: end(), STOP cmdSvrClient");
      #endif
      cmdSvrClient.stop();
    }
  }

  void IPSerial::flush(void) {
    if (!ethernetManager.active || !cmdSvrClient) return;
    cmdSvrClient.flush();
  }

  int IPSerial::available(void) { bool newClient; return available(newClient); }

  int IPSerial::available(bool &newClient) {
    newClient = false;
    if (!active && port >= 0 && ethernetManager.isReady()) begin(port, clientTimeoutMs, persist);
    if (!active || !ethernetManager.active) return 0;

    if (!cmdSvrClient) {
      cmdSvrClient = cmdSvr->available();
      if (cmdSvrClient) {
        newClient = true;
        #if DEBUG_CMDSERVER == ON
          VLF("MSG: available(), NEW cmdSvrClient");
        #endif
        clientEndTimeMs = millis() + clientTimeoutMs;
        cmdSvrClient.setTimeout(1000);
      }
    } else {
      if (!cmdSvrClient.connected()) { 
        #if DEBUG_CMDSERVER == ON
          VLF("MSG: available(), not connected STOP cmdSvrClient");
        #endif
        cmdSvrClient.stop();
        return 0;
      }
      if ((long)(clientEndTimeMs - millis()) < 0) {
        #if DEBUG_CMDSERVER == ON
          VLF("MSG: available(), timed out STOP cmdSvrClient");
        #endif
        cmdSvrClient.stop();
        return 0;
      }
    }

    int i = cmdSvrClient.available();

    #if DEBUG_CMDSERVER == ON
      if (i > 0) { VF("MSG: available(), recv. buffer has "); V(i); VLF(" chars"); }
    #endif

    return i;
  }

  int IPSerial::peek(void) {
    if (!ethernetManager.active || !cmdSvrClient) return -1;
    return cmdSvrClient.peek();
  }

  int IPSerial::read(void) {
    if (!ethernetManager.active || !cmdSvrClient) return -1;
    if (persist) clientEndTimeMs = millis() + clientTimeoutMs;
    int c = cmdSvrClient.read();
    #if DEBUG_CMDSERVER == ON
      VF("MSG: read(), found: "); VL((char)c);
    #endif
    return c;
  }

  size_t IPSerial::write(uint8_t data) {
    if (!ethernetManager.active || !cmdSvrClient) return 0;
    return cmdSvrClient.write(data);
  }

  size_t IPSerial::write(const uint8_t *data, size_t count) {
    if (!ethernetManager.active || !cmdSvrClient) return 0;
    return cmdSvrClient.write(data, count);
  }

  #if SERIAL_SERVER == STANDARD || SERIAL_SERVER == BOTH
    IPSerial SerialIP;
  #endif

  #if SERIAL_SERVER == PERSISTENT || SERIAL_SERVER == BOTH
    IPSerial SerialPIP1;
  #endif

#endif
