// -----------------------------------------------------------------------------------
// CAN library (MCP2515 via autowp/arduino-mcp2515)

#include "Mcp2515.h"

#if defined(CAN_PLUS) && CAN_PLUS == CAN_MCP2515

#include "../../tasks/OnTask.h"

#include <SPI.h>
#include <mcp2515.h>   // https://github.com/autowp/arduino-mcp2515

// Pick the right oscillator value for your module:
// - Most shields/modules are 16MHz
// - Some are 8MHz
#ifndef CAN_MCP2515_CLOCK
  #define CAN_MCP2515_CLOCK MCP_16MHZ
#endif

IRAM_ATTR void canMcp2515Monitor() { canPlus.poll(); }

static MCP2515 mcp2515(CAN_CS_PIN);

CanPlusMCP2515::CanPlusMCP2515() {}

static inline can_bitrate_t toBitrate() {
  #if CAN_BAUD == 125000
    return CAN_125KBPS;
  #elif CAN_BAUD == 250000
    return CAN_250KBPS;
  #elif CAN_BAUD == 500000
    return CAN_500KBPS;
  #elif CAN_BAUD == 1000000
    return CAN_1000KBPS;
  #else
    return CAN_500KBPS;
  #endif
}

void CanPlusMCP2515::init() {
  if (ready) return;

  VF("MSG: CanPlus, CAN_MCP2515 (autowp) Start... ");

  #if CAN_INT_PIN != OFF
    pinMode(CAN_INT_PIN, INPUT_PULLUP);
  #endif

  SPI.begin();
  mcp2515.reset();

  bool configured = (mcp2515.setBitrate(toBitrate(), CAN_MCP2515_CLOCK) == MCP2515::ERROR_OK);
  if (configured) configured = (mcp2515.setNormalMode() == MCP2515::ERROR_OK);

  if (configured) {
    VLF("success");
    VF("MSG: CanPlus, start callback monitor task (rate "); V(CAN_RECV_RATE_MS);
    VF("ms priority 3)... ");
    if (tasks.add(CAN_RECV_RATE_MS, 0, true, 3, canMcp2515Monitor, "Can2515")) {
      VLF("success");

      // setup the burst task disabled (period 0) and so it only runs once
      burst = tasks.add(0, 0, true, 3, canMcp2515Monitor, "CanBrst");
      ready = true;

    } else {
      VLF("FAILED!"); DLF("ERR: MCP2515, monitor task failed");
      // Leave the controller in configuration mode until a retry gets the receive task.
      mcp2515.reset();
    }
  } else {
    VLF("FAILED!"); DLF("ERR: MCP2515, configuration failed");
  }
}

int CanPlusMCP2515::writePacket(int id, const uint8_t *buffer, size_t size) {
  if (!ready) return 0;
  if (size > 8) return 0;
  if (size > 0 && buffer == nullptr) return 0;

  struct can_frame frame{};
  frame.can_id  = (uint32_t)(id & CAN_SFF_MASK);  // standard 11-bit
  frame.can_dlc = (uint8_t)size;
  if (size && buffer) {
    memcpy(frame.data, buffer, size);
  }
  auto err = mcp2515.sendMessage(&frame);
  if (err == MCP2515::ERROR_OK) tx_ok++; else tx_fail++;
  return (err == MCP2515::ERROR_OK) ? 1 : 0;
}

int CanPlusMCP2515::writePacketRtr(int id, size_t dlc) {
  if (!ready) return 0;
  if (dlc > 8) return 0;

  struct can_frame frame{};
  frame.can_id  = (uint32_t)(id & CAN_SFF_MASK) | CAN_RTR_FLAG;
  frame.can_dlc = (uint8_t)dlc;

  auto err = mcp2515.sendMessage(&frame);
  if (err == MCP2515::ERROR_OK) tx_ok++; else tx_fail++;
  return (err == MCP2515::ERROR_OK) ? 1 : 0;
}

void CanPlusMCP2515::rxBurst(uint32_t periodUs) {
  if (!ready || !burst) return;

  const uint32_t now = micros();
  const uint32_t until = now + periodUs;

  if (!burstEnabled) {
    burstEnabled = true;
    burstUntilUs = until;
    tasks.setPeriod(burst, 1);
  } else {
    if ((int32_t)(until - burstUntilUs) > 0) burstUntilUs = until;
  }
}

void CanPlusMCP2515::poll() {
  if (!ready) return;

  if (burstEnabled && (int32_t)(micros() - burstUntilUs) >= 0) {
    tasks.setPeriod(burst, 0);
    burstEnabled = false;
  }

  const uint32_t start = micros();

  // shorten workload during busts
  const int frames = burstEnabled ? (maxFrames >> 1) : maxFrames;

  // drain up to N frames per poll so we don't monopolize the CPU
  for (int n = 0; n < frames; n++) {
    #if CAN_INT_PIN != OFF
      if (digitalRead(CAN_INT_PIN)) break;
    #endif

    struct can_frame frame{};
    auto err = mcp2515.readMessage(&frame);

    // If you're NOT using INT, this is your "no more frames" exit
    if (err != MCP2515::ERROR_OK) break;

    const uint8_t dlc = frame.can_dlc;
    if (frame.can_id & CAN_EFF_FLAG) { rx_drop_ext++; }
    else if (frame.can_id & CAN_RTR_FLAG) { rx_drop_rtr++; }
    else if (dlc < 1 || dlc > 8) { rx_drop_len++; }
    else {
      rx_ok++;
      callbackProcess((int)(frame.can_id & CAN_SFF_MASK), frame.data, dlc);
    }

    // Discarding a frame also consumes the polling task's time budget.
    if ((uint32_t)(micros() - start) > budgetUs) break;
  }
}


CanPlusMCP2515 canPlus;

#endif
