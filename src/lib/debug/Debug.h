// -----------------------------------------------------------------------------------
// Helper macros for debugging, with less typing
#pragma once

#include "../../Common.h"

#ifndef DEBUG_BUFFER
  #define DEBUG_BUFFER OFF
#endif
#ifndef DEBUG_BUFFER_LINES
  #define DEBUG_BUFFER_LINES 16
#endif

#if DEBUG_BUFFER == ON && DEBUG != ON && DEBUG != VERBOSE
  #error "DEBUG_BUFFER requires DEBUG ON or VERBOSE"
#endif

#if DEBUG == PROFILER
  #define TASKS_PROFILER_ENABLE
#endif

#if defined(DEBUG) && DEBUG != OFF && DEBUG != PROFILER
  #if DEBUG_BUFFER == ON
    #if DEBUG == REMOTE
      #error "DEBUG_BUFFER cannot be combined with DEBUG REMOTE"
    #endif
    #if DEBUG_BUFFER_LINES < 1 || DEBUG_BUFFER_LINES > 255
      #error "DEBUG_BUFFER_LINES must be between 1 and 255"
    #endif
    // Print-compatible sink: D/DF append fragments and DL/DLF finish a line.
    class DebugBuffer : public Print {
      public:
        using Print::write;
        size_t write(uint8_t c) override;
        bool pop(char *out, size_t capacity, uint32_t *timestamp = nullptr);
        void enableStartupFilter() { startupFilter = true; }
        void endStartup() { startup = false; }
        void setClock(uint32_t (*clock)()) { clockSource = clock; }
      private:
        static const size_t lineSize = 64;
        char lines[DEBUG_BUFFER_LINES][lineSize] = {};
        uint32_t timestamps[DEBUG_BUFFER_LINES] = {};
        char pending[lineSize] = {};
        uint8_t head = 0, count = 0, length = 0;
        uint32_t dropped = 0;
        bool startup = true;
        bool startupFilter = false;
        uint32_t (*clockSource)() = nullptr;
    };
    DebugBuffer& debugBuffer();
    #define D(x)     debugBuffer().print(x)
    #define DP(x, n) debugBuffer().print(x, n)
    #define DF(x)    debugBuffer().print(F(x))
    #define DL(x)    debugBuffer().println(x)
    #define DLF(x)   debugBuffer().println(F(x))
  #elif defined(REMOTE) && DEBUG == REMOTE
    // echo strings to OnStep debug interface (supports embedded spaces and cr/lf)
    extern void debugPrint(const char* s);
    extern bool debugRemoteConnected;

    #define D(x)     { if (debugRemoteConnected) { SERIAL_ONSTEP.print(":EC"); SERIAL_ONSTEP.print(x); SERIAL_ONSTEP.print("#"); delay(50); } }
    #define DP(x, n) do { if (debugRemoteConnected) { SERIAL_ONSTEP.print(":EC"); SERIAL_ONSTEP.print(x, n); SERIAL_ONSTEP.print("#"); delay(50); } } while (0)
    #define DF(x)    { if (debugRemoteConnected) { SERIAL_ONSTEP.print(":EC"); debugPrint(x); SERIAL_ONSTEP.print("#"); delay(50); } }
    #define DL(x)    { if (debugRemoteConnected) { SERIAL_ONSTEP.print(":EC"); SERIAL_ONSTEP.print(x); SERIAL_ONSTEP.print("&#"); delay(50); } }
    #define DLF(x)   { if (debugRemoteConnected) { SERIAL_ONSTEP.print(":EC"); debugPrint(x); SERIAL_ONSTEP.print("&#"); delay(50); } }
  #else
    #define D(x)     SERIAL_DEBUG.print(x)
    #define DP(x, n) SERIAL_DEBUG.print(x, n)
    #define DF(x)    SERIAL_DEBUG.print(F(x))
    #define DL(x)    SERIAL_DEBUG.println(x)
    #define DLF(x)   SERIAL_DEBUG.println(F(x))
  #endif
  #define D1(x) { static uint32_t t = 0; if (millis() > t + 1000UL) { D(x); t = millis(); } }
  #define DL1(x) { static uint32_t t = 0; if (millis() > t + 1000UL) { DL(x); t = millis(); } }
#else
  #define D(x)
  #define DP(x, n)
  #define DF(x)
  #define DL(x)
  #define D1(x)
  #define DL1(x)
  #define DLF(x)
#endif

#if (defined(VERBOSE) && DEBUG == VERBOSE) || (defined(REMOTE) && DEBUG == REMOTE)
  #define V(x)       D(x)
  #define VP(x, n)   DP(x, n)
  #define V1(x)      D1(x)
  #define VF(x)      DF(x)
  #define VL(x)      DL(x)
  #define VL1(x)     DL1(x)
  #define VLF(x)     DLF(x)
#else
  #define V(x)
  #define VP(x, n)
  #define VF(x)
  #define VL(x)
  #define VL1(x)
  #define VLF(x)
#endif
