//--------------------------------------------------------------------------------------------------
// J2000 adapter for one command channel, OnStepX itself keeps working in JNow
#pragma once

#include "../../Common.h"

#if defined(MOUNT_PRESENT) && MOUNT_J2000_CHANNEL != OFF

#include "ProcessCmds.h"

// use in place of processor.command() for the J2000 channel
CommandError j2000Command(CommandProcessor &processor, char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply);

#endif
