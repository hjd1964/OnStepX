// -----------------------------------------------------------------------------------
// Serial ST4 slave
#pragma once

/*
ST4 port data communication scheme:

5V power ---- ESP32-S, Teensy4.0, Teensy3.2, etc.
Gnd ---------

HC              Signal               OnStep
RAw  ----        Data         --->   Recv. data
DEs  <---        Clock        ----   Clock
DEn  <---        Data         ----   Send data
RAe  ---- 12.5Hz Square wave  --->   100% sure SHC is present, switches DEs & DEn to OUTPUT

Data is exchanged on clock edges similar to SPI so is timing insensitive (runs with interrupts enabled.)

One data byte is exchanged (in both directions w/basic error detection and recovery.)  A value 0x00 byte 
means "no data" and is ignored on both sides.
*/

#include "../../Common.h"

#if defined(SERIAL_ST4_SLAVE) && SERIAL_ST4_SLAVE == ON

#include <Stream.h>

#if !defined(ST4_W_PIN) && !defined(ST4_S_PIN) && !defined(ST4_N_PIN) && !defined(ST4_E_PIN)
  #warning "ST4 interface pins aren't defined, using defaults."
  #define ST4_W_PIN 2
  #define ST4_S_PIN 3
  #define ST4_N_PIN 4
  #define ST4_E_PIN 5
#endif

void dataClock();
void shcTone();

class SerialST4Slave : public Stream {
  public:
    void begin(long baudRate);
    void end();
    void paused(bool state);
    bool active();
    virtual size_t write(uint8_t);
    virtual size_t write(const uint8_t *, size_t);
    virtual int available(void);
    virtual int read(void);
    virtual int peek(void);
    virtual void flush(void);

    inline int availableForWrite(void) { return 0; }
    inline size_t write(unsigned long n) { return write((uint8_t)n); }
    inline size_t write(long n) { return write((uint8_t)n); }
    inline size_t write(unsigned int n) { return write((uint8_t)n); }
    inline size_t write(int n) { return write((uint8_t)n); }
    using Print::write;

    void poll();

    volatile char xmit_buffer[256] = "";
    volatile uint8_t xmit_head = 0;
    volatile uint8_t xmit_tail = 0;
    volatile char recv_buffer[256] = "";
    volatile uint8_t recv_tail = 0;
    volatile unsigned long lastTimeInMilliseconds = 0;

  private:
    void reportPendingErrors();
    volatile uint8_t pendingErrors = 0;
    volatile uint8_t latchedErrors = 0;
    // Reset before attaching the clock interrupt on each startup.
    int index = 9;
    bool frame_error = false;
    bool send_error = false;
    bool recv_error = false;
    uint8_t s_parity = 0;
    uint8_t r_parity = 0;
    unsigned long lastActivityCheckMs = 0;
    volatile uint8_t recv_head = 0;
    volatile uint8_t data_in = 0;
    volatile uint8_t data_out = 0;
    long time_out = 500;
    bool isActive = false;
    uint8_t handle = 0;
};

extern SerialST4Slave SerialST4;
#ifdef SERIAL_ST4
  #undef SERIAL_ST4
#endif
#define SERIAL_ST4 SerialST4

#endif
