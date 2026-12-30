// Helper macros for debugging, with less typing

#include "Debug.h"

#if DEBUG_BUFFER == ON && DEBUG != OFF && DEBUG != PROFILER
  DebugBuffer& debugBuffer() {
    static DebugBuffer buffer;
    return buffer;
  }

  size_t DebugBuffer::write(uint8_t c) {
    if (c == '\r') return 1;
    if (c == '\n') {
      pending[length] = 0;
      #if DEBUG == ON
        const bool warning = strncmp(pending, "WRN:", 4) == 0;
        const bool error = strncmp(pending, "ERR:", 4) == 0;
        const bool startupMessage = startup && strncmp(pending, "MSG:", 4) == 0;
        if (startupFilter && !warning && !error && !startupMessage) { length = 0; return 1; }
      #endif
      if (count == DEBUG_BUFFER_LINES) {
        head = (head + 1) % DEBUG_BUFFER_LINES;
        --count;
        if (dropped != UINT32_MAX) ++dropped;
      }
      uint8_t tail = (head + count) % DEBUG_BUFFER_LINES;
      memcpy(lines[tail], pending, length + 1);
      timestamps[tail] = clockSource ? clockSource() : 0;
      ++count;
      length = 0;
    } else if (length < lineSize - 1) {
      // '#' is the command terminator; do not permit control characters on the wire.
      pending[length++] = (c == '#' || c < 32 || c > 126) ? '?' : (char)c;
    }
    return 1;
  }

  bool DebugBuffer::pop(char *out, size_t capacity, uint32_t *timestamp) {
    if (!capacity) return false;
    if (timestamp) *timestamp = 0;
    if (dropped) {
      if (startupFilter) snprintf(out, capacity, "WRN: Debug, %lu lines lost", (unsigned long)dropped);
      else snprintf(out, capacity, "[debug: %lu lines lost]", (unsigned long)dropped);
      dropped = 0;
      return true;
    }
    if (!count) { out[0] = 0; return false; }
    snprintf(out, capacity, "%s", lines[head]);
    if (timestamp) *timestamp = timestamps[head];
    head = (head + 1) % DEBUG_BUFFER_LINES;
    --count;
    return true;
  }
#endif

#if defined(DEBUG) && DEBUG != OFF
  #if defined(REMOTE) && DEBUG == REMOTE
    bool debugRemoteConnected = false;
    void debugPrint(const char* s) {
      char s1[255];
      sstrcpy(s1, s);
      int length = strlen(s1);
      for (unsigned int i = 0; i < length; i++) if (s1[i] == ' ') s1[i] = '_';
      SERIAL_ONSTEP.print(s1);
    }
  #endif

  #ifdef TASKS_PROFILER_ENABLE
    #include "../tasks/OnTask.h"

    #warning "Warning: the OnTask PROFILER is for debugging only, there is siginficant overhead associated with enabling this feature."
    #define PROFILER_VT100 ON
    
    char scale_unit(double *d) {
      double v = *d < 0 ? -*d : *d;
      if (v >= 999999.5) { *d /= 1000000.0; return 's'; } // s
      if (v >= 999.5)    { *d /= 1000.0;    return 'm'; } // ms
      return 'u';                                        // us
    }

    void profiler() {
      char s[120];
      char aau = 'u'; char axu = 'u'; char rtu = 'u'; char rau = 'u'; char rxu = 'u';
      static int count;
      static double AAA,AXA,RTT,RAA,RXA;
    
      static int handle = tasks.getFirstHandle();
      if (!handle) {
        AAA /= count; AXA /= count; RAA /= count; RXA /= count;
        aau = scale_unit(&AAA);
        axu = scale_unit(&AXA);
        rtu = scale_unit(&RTT);
        rau = scale_unit(&RAA);
        rxu = scale_unit(&RXA);
    
        snprintf(s, sizeof(s), "                     ----------- ------------        ----------   --------   ----------");
        SERIAL_DEBUG.print(s); Y;
        SERIAL_DEBUG.println(); Y;
        SERIAL_DEBUG.print("\x1b[K");
    
        snprintf(s, sizeof(s), "                    avgd %5ld%cs  avgd %4ld%cs   totalled %4ld%cs avgd %4ld%cs avgd %4ld%cs", 
        lround(AAA), aau, lround(AXA), axu, lround(RTT), rtu, lround(RAA), rau, lround(RXA), rxu); Y;

        SERIAL_DEBUG.print(s); Y;
        SERIAL_DEBUG.println(); Y;
        SERIAL_DEBUG.print("\x1b[K");
    
        count = 0;
        handle = tasks.getFirstHandle();
        #if PROFILER_VT100 == ON
          SERIAL_DEBUG.print("\x1b[J");  // clear to end of screen
          SERIAL_DEBUG.print("\x1b[H");  // cursor to upper left
          SERIAL_DEBUG.print("\x1b[K");  // clear to end of line
        #endif
        SERIAL_DEBUG.println(); Y;
        SERIAL_DEBUG.print("\x1b[K");
        snprintf(s, sizeof(s), "Profiler %2d.%02d%s                                                           Task Profiler", 1, 0, "b");
        SERIAL_DEBUG.println(s); Y;
        SERIAL_DEBUG.print("\x1b[K");
        SERIAL_DEBUG.println();
        SERIAL_DEBUG.print("\x1b[K");

        AAA = 0; AXA = 0; RTT = 0; RAA = 0; RXA = 0;
      }
    
      char *name = tasks.getNameStr(handle);
      
      if (!strstr(name, "Profilr")) {
        char priority = tasks.getPriority(handle) + '0';

        double AA = tasks.getArrivalAvg(handle); Y;
        AAA += AA;
        aau = scale_unit(&AA);

        double AX = tasks.getArrivalMax(handle); Y;
        AXA += AX;
        axu = scale_unit(&AX);

        double RT = tasks.getRuntimeTotal(handle); Y;
        RTT += RT;
        rtu = scale_unit(&RT);

        double RTcount = tasks.getRuntimeTotalCount(handle); Y;
        double RA;
        if (RTcount == 0) RA = 0; else RA = RT/RTcount; 
        RAA += RA;
        rau = scale_unit(&RA);

        double RX = tasks.getRuntimeMax(handle); Y;
        RXA += RX;
        rxu = scale_unit(&RX);

        count++;
        
        snprintf(s, sizeof(s), "[%-9sP%c] arrive avg %5ld%cs, max ±%4ld%cs; run total %4ld%cs, avg %4ld%cs, max %4ld%cs", 
        name, priority, lround(AA), aau, lround(AX), axu, lround(RT), rtu, lround(RA), rau, lround(RX), rxu); Y;
      
        SERIAL_DEBUG.print(s); Y;
        SERIAL_DEBUG.println();
      }

      handle = tasks.getNextHandle(handle);
    }
  #endif
#endif
