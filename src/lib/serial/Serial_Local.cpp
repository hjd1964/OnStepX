// -----------------------------------------------------------------------------------
// Local Serial for sending internal commands

#include "Serial_Local.h"

#if defined(SERIAL_LOCAL_MODE) && SERIAL_LOCAL_MODE == ON

void SerialLocal::begin(long baud) {
  if (initialized) return;

  // init the buffers
  xmit_index = 0;
  xmit_tail = 0;
  xmit_buffer[0] = 0;
  recv_head = 0;
  recv_tail = 0;
  recv_buffer[0] = 0;
  (void)(baud);

  #ifdef ESP32
    mutex = xSemaphoreCreateMutex();
    if (!mutex) { DLF("ERR: SerialLocal, couldn't get mutex!"); return; }
  #endif

  initialized = true;
}

void SerialLocal::end() { }

void SerialLocal::transmit(const char *data) {
  if (!initialized) return;
  #ifdef ESP32
    xSemaphoreTake(mutex, portMAX_DELAY);
  #endif

  size_t data_len = strlen(data);
  uint8_t space = (uint8_t)(recv_head - recv_tail - 1);
  if (data_len <= space) {
    for (size_t i = 0; i < data_len; i++) {
      recv_buffer[recv_tail] = data[i];
      recv_tail++;
    }
  }

  #ifdef ESP32
    xSemaphoreGive(mutex);
  #endif
}

char *SerialLocal::receive() {
  if (!initialized) { xmit_result[0] = 0; return xmit_result; }
  #ifdef ESP32
    xSemaphoreTake(mutex, portMAX_DELAY);
  #endif

  int i = 0;
  xmit_result[i] = 0;
  while (xmit_buffer[xmit_index] != 0) {
    xmit_result[i++] = xmit_buffer[xmit_index++];
    xmit_index &= 0b1111111;
  }
  xmit_result[i] = 0; 

  #ifdef ESP32
    xSemaphoreGive(mutex);
  #endif
  return xmit_result;
}

int SerialLocal::read(void) {
  if (!initialized) return -1;

  #ifdef ESP32
    xSemaphoreTake(mutex, portMAX_DELAY);
  #endif

  recv_buffer[recv_tail] = 0;
  int c = -1;
  if (recv_head != recv_tail) c = (uint8_t)recv_buffer[recv_head++];

  #ifdef ESP32
    xSemaphoreGive(mutex);
  #endif
  return c;
}

SerialLocal serialLocal;

#endif
