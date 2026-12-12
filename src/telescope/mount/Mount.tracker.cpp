//--------------------------------------------------------------------------------------------------
// Tracker mode: normal equatorial motion with an unpowered software Dec axis

#include "Mount.h"

#if defined(MOUNT_PRESENT) && MOUNT_TRACKER == ON

#include "../../lib/nv/Nv.h"
#include "../../lib/tasks/OnTask.h"
#include "../Telescope.h"

bool Mount::initTracker() {
  trackerMode = settings.mountType == TRACKER;
  if (!trackerMode) return true;
  #if STEP_DIR_PIO == ON
    static_cast<StepDirPioMotor&>(motor2).inhibitDriverEnable();
  #else
    static_cast<StepDirMotor&>(motor2).inhibitDriverEnable();
  #endif

  // Keep both records present and untrusted, even when coordinate memory is
  // configured OFF. Returning to normal mode must require an explicit origin.
  const char* keys[] = {"MOUNT_LAST_POS_A", "MOUNT_LAST_POS_B"};
  for (const char* key : keys) {
    MountPositionMemory position{};
    position.mountType = MOUNT_SUBTYPE;
    KvPartition::Status status = nv().kv().get(key, position);
    if (status == KvPartition::Status::Ok && position.untrusted) continue;
    if (status != KvPartition::Status::Ok && status != KvPartition::Status::NotFound) {
      initError.nv = true;
      return false;
    }
    position.untrusted = true;
    if (nv().kv().put(key, position) != KvPartition::Status::Ok) {
      initError.nv = true;
      return false;
    }
  }
  bool saved = !nv().active().hasCommit() || nv().active().commit() == NvDevice::IoStatus::Ok;
  const uint32_t start = millis();
  while (saved && !nv().active().commitDone() && (uint32_t)(millis() - start) < 30000U) {
    nv().poll();
    tasks.yield(1);
  }
  if (!saved || !nv().active().commitDone()) {
    initError.nv = true;
    DLF("ERR: Tracker could not persist untrusted coordinate memory; startup blocked");
    return false;
  }
  VLF("MSG: Mount, Tracker mode; Dec driver inhibited and coordinate memory untrusted");
  return true;
}

#endif
