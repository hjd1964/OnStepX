// -----------------------------------------------------------------------------------
// Command processing

#include "../../Common.h"
#include "../../lib/tasks/OnTask.h"
#include "../../lib/convert/Convert.h"
#include "ProcessCmds.h"
#include "J2000.h"

#include "../../telescope/Telescope.h"

#ifdef MOUNT_PRESENT
  #if ST4_INTERFACE == ON && ST4_HAND_CONTROL == ON
    #include "../../lib/serial/Serial_ST4_Master.h"
  #endif
  #include "../../lib/serial/Serial_Local.h"
#endif
#ifdef SERIAL_LOCAL
  #include "CommandBroker.h"
#endif

#if DEBUG != OFF
  #define L_CE_NONE                    "no errors"
  #define L_CE_1                       "no error true"
  #define L_CE_0                       "no error false/fail"
  #define L_CE_CMD_UNKNOWN             "command unknown"
  #define L_CE_REPLY_UNKNOWN           "invalid reply"
  #define L_CE_PARAM_RANGE             "parameter out of range"
  #define L_CE_PARAM_FORM              "bad parameter format"
  #define L_CE_ALIGN_FAIL              "align failed"
  #define L_CE_ALIGN_NOT_ACTIVE        "align not active"
  #define L_CE_NOT_PARKED_OR_AT_HOME   "not parked or at home"
  #define L_CE_PARKED                  "already parked"
  #define L_CE_PARK_FAILED             "park failed"
  #define L_CE_NOT_PARKED              "not parked"
  #define L_CE_NO_PARK_POSITION_SET    "no park position set"
  #define L_CE_SLEW_FAIL               "goto failed"
  #define L_CE_LIBRARY_FULL            "library full"
  #define L_CE_SLEW_ERR_BELOW_HORIZON  "goto below horizon"
  #define L_CE_SLEW_ERR_ABOVE_OVERHEAD "goto above overhead"
  #define L_CE_SLEW_ERR_IN_STANDBY     "slew in standby"
  #define L_CE_SLEW_ERR_IN_PARK        "slew in park"
  #define L_CE_SLEW_ERR_SLEW           "already in goto"
  #define L_CE_SLEW_ERR_OUTSIDE_LIMITS "outside limits"
  #define L_CE_SLEW_ERR_HARDWARE_FAULT "hardware fault"
  #define L_CE_MOUNT_IN_MOTION         "mount in motion"
  #define L_CE_SLEW_ERR_UNSPECIFIED    "other"
  #define L_CE_UNK                     "unknown"

  static const char commandErrorStr[26][25] = {
  L_CE_NONE, L_CE_0, L_CE_CMD_UNKNOWN, L_CE_REPLY_UNKNOWN, L_CE_PARAM_RANGE,
  L_CE_PARAM_FORM, L_CE_ALIGN_FAIL, L_CE_ALIGN_NOT_ACTIVE, L_CE_NOT_PARKED_OR_AT_HOME,
  L_CE_PARKED, L_CE_PARK_FAILED, L_CE_NOT_PARKED, L_CE_NO_PARK_POSITION_SET, L_CE_SLEW_FAIL,
  L_CE_LIBRARY_FULL, L_CE_SLEW_ERR_BELOW_HORIZON, L_CE_SLEW_ERR_ABOVE_OVERHEAD,
  L_CE_SLEW_ERR_IN_STANDBY, L_CE_SLEW_ERR_IN_PARK, L_CE_SLEW_ERR_SLEW, L_CE_SLEW_ERR_OUTSIDE_LIMITS,
  L_CE_SLEW_ERR_HARDWARE_FAULT, L_CE_MOUNT_IN_MOTION, L_CE_SLEW_ERR_UNSPECIFIED, L_CE_UNK, L_CE_1
  };
#endif

// command processors
#ifdef SERIAL_A
  CommandProcessor processCommandsA(SERIAL_A_BAUD_DEFAULT,'A');
  void processCmdsA() { processCommandsA.poll(); }
#endif
#ifdef SERIAL_B
  CommandProcessor processCommandsB(SERIAL_B_BAUD_DEFAULT,'B');
  void processCmdsB() { processCommandsB.poll(); }
#endif
#ifdef SERIAL_C
  CommandProcessor processCommandsC(SERIAL_C_BAUD_DEFAULT,'C');
  void processCmdsC() { processCommandsC.poll(); }
#endif
#ifdef SERIAL_D
  CommandProcessor processCommandsD(SERIAL_D_BAUD_DEFAULT,'D');
  void processCmdsD() { processCommandsD.poll(); }
#endif
#ifdef SERIAL_ST4
  CommandProcessor processCommandsST4(9600,'S');
  void processCmdsST4() { processCommandsST4.poll(); }
#endif
#if SERIAL_BT_MODE == SLAVE
  CommandProcessor processCommandsBT(9600,'T');
  void processCmdsBT() { processCommandsBT.poll(); }
#endif
#ifdef SERIAL_PIP1
  CommandProcessor processCommandsPIP1(9600,'1');
  void processCmdsPIP1() { ::yield(); processCommandsPIP1.poll(); }
#endif
#ifdef SERIAL_PIP2
  CommandProcessor processCommandsPIP2(9600,'2');
  void processCmdsPIP2() { ::yield(); processCommandsPIP2.poll(); }
#endif
#ifdef SERIAL_PIP3
  CommandProcessor processCommandsPIP3(9600,'3');
  void processCmdsPIP3() { ::yield(); processCommandsPIP3.poll(); }
#endif
#ifdef SERIAL_SIP
  CommandProcessor processCommandsIP(9600,'I');
  void processCmdsIP() { ::yield(); processCommandsIP.poll(); }
#endif
#ifdef SERIAL_LOCAL
  CommandProcessor processCommandsLocal(9600,'L');
  void processCmdsLocal() { processCommandsLocal.poll(); }
#endif

CommandProcessor::CommandProcessor(long baud, char channel) {
  this->channel = channel;
  serialBaud = baud;
}

CommandProcessor::~CommandProcessor() {
  SerialPort.end();
}

void CommandProcessor::poll() {
  if (!serialReady) { delay(200); SerialPort.begin(serialBaud); serialReady = true; }

  unsigned long tout = micros() + 500;
  while (true) {
    bool newClient = false;
    int count = SerialPort.available(newClient);
    // Reset partial and overflowed frames even when the new client has no data yet.
    if (newClient) buffer.flush();
    if (count <= 0) break;
    int c = SerialPort.read();
    if (c < 0) break;
    buffer.add((char)c);
    if (buffer.ready() || (long)(micros() - tout) > 0) break;
  }

  if (buffer.ready()) {
    char reply[80] = "";
    constexpr size_t replyCapacity = sizeof(reply);
    bool numericReply = true;
    bool suppressFrame = false;

    #if defined(MOUNT_PRESENT) && MOUNT_J2000_CHANNEL != OFF
      if (channel == MOUNT_J2000_CHANNEL) commandError = j2000Command(*this, reply, buffer.getCmd(), buffer.getParameter(), &suppressFrame, &numericReply); else
    #endif
    commandError = command(reply, buffer.getCmd(), buffer.getParameter(), &suppressFrame, &numericReply);

    if (numericReply) {
      if (commandError != CE_NONE && commandError != CE_1) strcpy(reply,"0"); else strcpy(reply,"1");
      suppressFrame = true;
    }
    if (strlen(reply) > 0 || buffer.checksum) {
      if (buffer.checksum) {
        sstrreserveex(reply, 4, replyCapacity);
        appendChecksum(reply, replyCapacity);
        sstrcatcex(reply, buffer.getSeq()[0], replyCapacity);
        suppressFrame = false;
      }
      if (!suppressFrame) {
        sstrreserveex(reply, 1, replyCapacity);
        sstrcatcex(reply, '#', replyCapacity);
      }
      SerialPort.write(reply);
    }

    // debug, log errors and/or commands
    #ifdef DEBUG_ECHO_COMMANDS_CH
      if (DEBUG_ECHO_COMMANDS_CH == channel) {
    #endif
    #if DEBUG_ECHO_COMMANDS != OFF && DEBUG_BUFFER != ON
      if (DEBUG_ECHO_COMMANDS == ON || (commandError > CE_0 && commandError != CE_1)) {
        DF("MSG: cmd"); D(channel); D(" = "); D(buffer.getCmd()); D(buffer.getParameter()); DF(", reply = "); D(reply);
      }
    #endif
    if (commandError != CE_NULL) {
      lastCommandError = commandError;
      #if DEBUG_ECHO_COMMANDS != OFF && DEBUG_BUFFER != ON
        if (commandError > CE_0 && commandError != CE_1) { DF(", Error "); D(commandErrorStr[commandError]); }
      #endif
    }
    #if DEBUG_ECHO_COMMANDS != OFF && DEBUG_BUFFER != ON
      if (DEBUG_ECHO_COMMANDS == ON || (commandError > CE_0 && commandError != CE_1)) { DL(""); }
    #endif
    #ifdef DEBUG_ECHO_COMMANDS_CH
      }
    #endif

    buffer.flush();
  }
}

CommandError CommandProcessor::command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply) {
  commandError = CE_NONE;

  #if DEBUG_BUFFER == ON && DEBUG != OFF && DEBUG != PROFILER
    // :GXDL# returns L@<8 hex timestamp> <line># or E# when empty.
    if (command[0] == 'G' && command[1] == 'X' &&
        parameter[0] == 'D' && parameter[1] == 'L' && parameter[2] == 0) {
      char line[64];
      uint32_t timestamp;
      if (debugBuffer().pop(line, sizeof(line), &timestamp)) {
        snprintf(reply, 80, "L@%08lX %s", (unsigned long)timestamp, line);
      } else { reply[0] = 'E'; reply[1] = 0; }
      *numericReply = false;
      // A diagnostic read must not replace the channel's last command error.
      return CE_NULL;
    }
  #endif

  // handle telescope commands
  if (telescope.command(reply, command, parameter, suppressFrame, numericReply, &commandError)) return commandError;

  // silent bool "errors" allow processing commands more than once
  if (commandError == CE_0 || commandError == CE_1) return commandError;

  // internal notification from the buffer that the command checksum failed
  if (command[0] == (char)6 && command[1] == '0') {
    strcpy(reply,"CK_FAIL");
    *numericReply = false;
    return commandError;
  } else

  // :SB[n]#    Set Baud Rate where n is an ASCII digit (1..9) with the following interpertation
  //            B=460.8K, A=230.4K, 0=115.2K, 1=56.7K, 2=38.4K, 3=28.8K, 4=19.2K, 5=14.4K, 6=9600, 7=4800, 8=2400, 9=1200
  //            Returns: 1 (at the current baud rate and then changes to the new rate for further communication)
  if (command[0] == 'S' && command[1] == 'B') {
    int rate = parameter[0] - '0';
    if (parameter[0] == 'A' && parameter[1] == 0) {
      SerialPort.print("1");
      tasks.yield(50);
      SerialPort.begin(230400);
      *numericReply = false;
    } else
    if (parameter[0] == 'B' && parameter[1] == 0) {
      SerialPort.print("1");
      tasks.yield(50);
      SerialPort.begin(460800);
      *numericReply = false;
    } else
    if (rate >= 0 && rate <= 9 && parameter[1] == 0) {
      const static long baud[10] = {115200, 56700, 38400, 28800, 19200, 14400, 9600, 4800, 2400, 1200};
      SerialPort.print("1");
      tasks.yield(50);
      SerialPort.begin(baud[rate]);
      *numericReply = false;
    } else commandError = CE_PARAM_RANGE;
    return commandError;
  } else

  // :GE#       Get last command error numeric code
  //            Returns: CC#
  if (command[0] == 'G' && command[1] == 'E' && parameter[0] == 0) {
    sprintf(reply, "%02d", lastCommandError);
    *numericReply = false;
    return commandError;
  } else

  return CE_CMD_UNKNOWN;
}

void CommandProcessor::appendChecksum(char *s, size_t capacity) {
  char HEXS[3] = "";
  uint8_t cks = 0; for (unsigned int cksCount0 = 0; cksCount0 < strlen(s); cksCount0++) { cks += s[cksCount0]; }
  snprintf(HEXS, sizeof(HEXS), "%02X", cks);
  sstrcatex(s, HEXS, capacity);
}

void commandChannelInit() {
  // Command processing
  // add tasks to process commands
  // period ms (0=idle), duration ms (0=forever), repeat, priority (highest 0..7 lowest), task_handle
  uint8_t handle;
  #ifdef HAL_SLOW_PROCESSOR
    long comPollRate = 5000;
  #else
    long comPollRate = 2500;
  #endif
  #ifdef SERIAL_A
    handle = tasks.add(0, 0, true, 5, processCmdsA, "SysCmdA");
    if (handle) { VLF("MSG: System, start command channel A task (priority 5)... success"); }
    else { DLF("ERR: System, command channel A task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_B
    handle = tasks.add(0, 0, true, 5, processCmdsB, "SysCmdB");
    if (handle) { VLF("MSG: System, start command channel B task (priority 5)... success"); }
    else { DLF("ERR: System, command channel B task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_C
    handle = tasks.add(0, 0, true, 5, processCmdsC, "SysCmdC");
    if (handle) { VLF("MSG: System, start command channel C task (priority 5)... success"); }
    else { DLF("ERR: System, command channel C task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_D
    handle = tasks.add(0, 0, true, 5, processCmdsD, "SysCmdD");
    if (handle) { VLF("MSG: System, start command channel D task (priority 5)... success"); }
    else { DLF("ERR: System, command channel D task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_ST4
    handle = tasks.add(0, 0, true, 5, processCmdsST4, "SysCmdS");
    if (handle) { VLF("MSG: System, start command channel ST4 task (priority 5)... success"); }
    else { DLF("ERR: System, command channel ST4 task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate*4);
  #endif
  #if SERIAL_BT_MODE == SLAVE
    handle = tasks.add(0, 0, true, 5, processCmdsBT, "SysCmdT");
    if (handle) { VLF("MSG: System, start command channel BT task (priority 5)... success"); }
    else { DLF("ERR: System, command channel BT task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_PIP1
    handle = tasks.add(0, 0, true, 5, processCmdsPIP1, "SysCmd1");
    if (handle) { VLF("MSG: System, start command channel PIP1 task (priority 5)... success"); }
    else { DLF("ERR: System, command channel PIP1 task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_PIP2
    handle = tasks.add(0, 0, true, 5, processCmdsPIP2, "SysCmd2");
    if (handle) { VLF("MSG: System, start command channel PIP2 task (priority 5)... success"); }
    else { DLF("ERR: System, command channel PIP2 task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_PIP3
    handle = tasks.add(0, 0, true, 5, processCmdsPIP3, "SysCmd3");
    if (handle) { VLF("MSG: System, start command channel PIP3 task (priority 5)... success"); }
    else { DLF("ERR: System, command channel PIP3 task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_SIP
    handle = tasks.add(0, 0, true, 5, processCmdsIP, "SysCmdI");
    if (handle) { VLF("MSG: System, start command channel IP task (priority 5)... success"); }
    else { DLF("ERR: System, command channel IP task FAILED!"); }
    tasks.setPeriodMicros(handle, comPollRate);
  #endif
  #ifdef SERIAL_LOCAL
    if (tasks.add(3, 0, true, 5, processCmdsLocal, "SysCmdL")) {
      VLF("MSG: System, start command channel Local task (priority 5)... success");
    } else { DLF("ERR: System, command channel Local task FAILED!"); }
    commandBroker.init();
  #endif
}
