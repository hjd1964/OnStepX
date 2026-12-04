// -----------------------------------------------------------------------------------
// Command processing

#include <Arduino.h>
#include "BufferCmds.h"

bool Buffer::add(char c) {
  // Discard an oversized or malformed frame completely before accepting another command.
  if (overflow) {
    if (c == '#') flush();
    return false;
  }

  // A NUL would truncate the C strings returned to command handlers.
  if (c == 0) {
    overflow = true;
    return false;
  }

  // 0x06 gets replaced with the "working mode" command :Gw#, so normal command processors can deal with it
  if (c == (char)6 && cbp == 0) {
    strcpy(cb, ":Gw");
    cbp = 3;
    c = '#';
  }

  // ignore spaces/lf/cr
  if (c != (char)32 && c != (char)10 && c != (char)13 && c != (char)6) {
    if (cbp > bufferSize-2) {
      overflow = true;
      if (c == '#') flush();
      return false;
    }
    cb[cbp] = c; cbp++; cb[cbp] = (char)0;
  }

  if (c == '#') {
    // Require a complete frame starting with ':' or ';'.
    if (!(cbp > 1 && ((cb[0] == ':') || (cb[0] == ';')) && (cb[cbp-1] == '#'))) { flush(); return false; }
    if (((cb[0] == ':') || (cb[0] == ';')) && (cb[1] == '#') && (cb[2] == 0)) { flush(); return false; }

    checksum = (cb[0] == ';');
    seq[0] = 0;
    if (checksum) {
      int len = cbp - 1;

      // Minimum length excluding the final # is 5: ';xCCS' (payload, checksum, sequence).
      bool validChecksum = false;
      if (len >= 5) {
        // Checksum the payload, excluding framing, checksum digits, and sequence.
        byte cks = 0;
        for (int cksCount0 = 1; cksCount0 < len - 3; cksCount0++) { cks += cb[cksCount0]; }

        char chkSum[12];
        snprintf(chkSum, sizeof(chkSum), "%02X", cks);

        seq[0] = cb[len - 1];
        validChecksum = chkSum[0] == cb[len - 3] && chkSum[1] == cb[len - 2];
      }

      // Keep checksum reply framing and this frame's sequence on an error.
      if (!validChecksum) {
        cb[0] = ':'; cb[1] = (char)6; cb[2] = '0'; cb[3] = '#'; cb[4] = 0;
        cbp = 4; 
        return true;
      }

      // remove the sequence char and checksum from string
      --len; --len; cb[--len] = 0;
    }

    return true;
  } else {
    return false;
  }
}

char* Buffer::getCmd() {
  // the command is either one or two chars in length
  cmd[0] = 0;
  memmove(cmd, (char *)&cb[1], 2);
  cmd[2] = 0;
  if (cmd[1] == '#' && cmd[2] == 0) cmd[1] = 0;
  return cmd;
}

char* Buffer::getParameter() {
  // the remaining parameter
  pb[0] = 0;
  // A checksummed one-character command ends at cb[2] after checksum removal.
  if (cbp > 4 && cb[2] != 0) {
    memmove(pb, (char *)&cb[3], cbp-4);
    pb[cbp-4] = 0;
  }
  return pb;
}

char* Buffer::getSeq() {
  return seq;
}

bool Buffer::ready() {
  if (overflow || !cbp) return false;
  if (cbp == 1 && cb[0] == '#') { flush(); return false; }
  return (cb[cbp-1] == '#');
}

bool Buffer::flush() {
  cbp = 0;
  overflow = false;
  cb[0] = (char)0;
  checksum = false;
  seq[0] = 0;
  return true;
}
