// -----------------------------------------------------------------------------------
// SerialWrapper a single class to allow uniform access to other serial port classes
#pragma once

#include "../../Common.h"

#include "../serial/Serial_IP_Wifi.h"
#include "../serial/Serial_IP_Ethernet.h"

#ifdef MOUNT_PRESENT
  #if ST4_INTERFACE == ON && ST4_HAND_CONTROL == ON
    #include "../serial/Serial_ST4_Master.h"
  #endif
#endif
#include "../serial/Serial_Local.h"

#define isChannel(x) (x == thisChannel)

class SerialWrapper : public Stream {
  public:
    SerialWrapper();
    
    void begin();
    void begin(long baud);
    
    void end();

    virtual size_t write(uint8_t);
    virtual size_t write(const uint8_t *, size_t);
    virtual int available(void);
    // Also report whether this call accepted a new TCP client.
    int available(bool &newClient);
    virtual int read(void);
    virtual int peek(void);
    virtual void flush(void);

    inline size_t write(unsigned long n) { return write((uint8_t)n); }
    inline size_t write(long n) { return write((uint8_t)n); }
    inline size_t write(unsigned int n) { return write((uint8_t)n); }
    inline size_t write(int n) { return write((uint8_t)n); }

    inline bool hasChannel(uint8_t channel) { return channel < 16 && bitRead(wrapperChannels, channel); }
    inline void setChannel(uint8_t channel) { if (channel < 16) bitSet(wrapperChannels, channel); }
    inline void clrChannel(uint8_t channel) { if (channel < 16) bitClear(wrapperChannels, channel); }

    using Print::write;

  private:
    // One allocation mask shared by all translation units; supports all 11 ports.
    static uint16_t wrapperChannels;
    uint8_t thisChannel = 0xFF;
};
