// wifi IP command server
#pragma once

#include "../../../Common.h"
#include "../WifiManager.h"

#if OPERATIONAL_MODE == WIFI && COMMAND_SERVER != OFF

  class CmdServer {
    public:
      CmdServer(uint32_t port, long clientTimeoutMs, bool persist = false);
      void begin();
      void handleClient();

    private:
      WiFiServer *cmdSvr;
      WiFiClient cmdSvrClient;

      char cmdBuffer[80];
      int cmdBufferPos;
      bool cmdBufferOverflow;

      unsigned long clientTimeoutMs;
      unsigned long clientEndTimeMs;
      bool persist;
      long port;
  };

#endif
