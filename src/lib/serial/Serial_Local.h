// -----------------------------------------------------------------------------------
// Local Serial for sending internal commands
#pragma once

#include "../../Common.h"

#if defined(SERIAL_LOCAL_MODE) && SERIAL_LOCAL_MODE == ON

class SerialLocal : public Stream {
  public:
    inline void begin() { begin(9600); }
    void begin(long baud);
    void end();

    void setTimeout(long timeMs) { UNUSED(timeMs); }

    // sends a command for processing
    // leaves queued commands unchanged if the full string will not fit
    void transmit(const char *data);

    // receive has the last commands response, if one exists
    char *receive();

    int read(void);

    inline int receiveAvailable() {
      if (!initialized) return 0;
      #ifdef ESP32
        xSemaphoreTake(mutex, portMAX_DELAY);
      #endif

      int i = 0;
      int x = xmit_index;
      while (xmit_buffer[xmit_index] != 0) {
        i++;
        xmit_index++;
        xmit_index &= 0b1111111;
      }
      xmit_index = x;

      #ifdef ESP32
        xSemaphoreGive(mutex);
      #endif
      return i;
    }

    inline int available(void) { 
      if (!initialized) return 0;
      #ifdef ESP32
        xSemaphoreTake(mutex, portMAX_DELAY);
      #endif

      uint8_t p = recv_head;
      uint8_t c = 0;
      while (recv_buffer[p] && p != recv_tail && c < 255) { c++; p++; }

      #ifdef ESP32
        xSemaphoreGive(mutex);
      #endif
      return c;
    }

    inline int peek(void) {
      if (!initialized) return -1;

      #ifdef ESP32
        xSemaphoreTake(mutex, portMAX_DELAY);
      #endif

      int c = recv_head != recv_tail ? (uint8_t)recv_buffer[recv_head] : -1;

      #ifdef ESP32
        xSemaphoreGive(mutex);
      #endif
      return c;
    }

    inline void flush(void) {
      if (!initialized) return;
      #ifdef ESP32
        while (receiveAvailable()) { yield(); }
      #endif
    }

    inline size_t write(uint8_t data) {
      // Responses are C strings; a queued NUL would strand all following bytes.
      if (!initialized || data == 0) return 0;
      #ifdef ESP32
        xSemaphoreTake(mutex, portMAX_DELAY);
      #endif

      if (((xmit_tail + 1) & 0b1111111) == xmit_index) {
        #ifdef ESP32
          xSemaphoreGive(mutex);
        #endif
        return 0;
      }

      xmit_buffer[xmit_tail] = data;
      xmit_tail++;
      xmit_tail &= 0b1111111;
      xmit_buffer[xmit_tail] = 0;

      #ifdef ESP32
        xSemaphoreGive(mutex);
      #endif
      return 1;
    }

    size_t write(const uint8_t* data, size_t count) {
      if (!data) return 0;
      for (size_t i = 0; i < count; i++) { if (!write(data[i])) return i; }
      return count;
    }

    inline size_t write(unsigned long n) { return write((uint8_t)n); }
    inline size_t write(long n) { return write((uint8_t)n); }
    inline size_t write(unsigned int n) { return write((uint8_t)n); }
    inline size_t write(int n) { return write((uint8_t)n); }

    using Print::write;

  private:
    bool initialized = false;

    char recv_buffer[256] = "";
    uint8_t recv_head = 0;
    uint8_t recv_tail = 0;

    char xmit_buffer[128] = "";
    char xmit_result[128] = "";
    uint8_t xmit_index = 0;
    uint8_t xmit_tail = 0;
    
    #ifdef ESP32
      SemaphoreHandle_t mutex = nullptr;
    #endif
};

extern SerialLocal serialLocal;

#define SERIAL_LOCAL serialLocal

#endif
