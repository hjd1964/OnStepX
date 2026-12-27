//--------------------------------------------------------------------------------------------------
// telescope mount startup authority

#include "StartupAuthority.h"

#ifdef MOUNT_PRESENT

#include "../../Telescope.h"
#include "../Mount.h"
#include "../goto/Goto.h"
#include "../limits/Limits.h"
#include "../site/Site.h"

void StartupAuthority::init() {
  absoluteCoordinateOriginsEstablishedValue = true;
}

void StartupAuthority::begin() {
  trustedValue = false;
  trustEstablishedValue = false;
  commissioningAllowed = false;
  untrustedReason = Reason::NotEstablished;
}

void StartupAuthority::setTrusted(bool state, Reason reason) {
  if (state && mount.hasAbsoluteEncoders() && !absoluteCoordinateOriginsEstablishedValue) return;
  #if NV_INIT_ERROR_REVOKES_AUTHORITY == ON
    if (state && initError.nv) {
      if (!trustedValue) untrustedReason = Reason::NvFault;
      DLF("WRN: Mount, startup authority trust rejected due to NV fault");
      return;
    }
  #endif

  trustedValue = state;
  untrustedReason = state ? Reason::NotEstablished : reason;
  if (state) {
    trustEstablishedValue = true;
    commissioningAllowed = false;
  } else {
    if (reason != Reason::NotEstablished) commissioningAllowed = false;
    limits.enabled(false);
  }

  // If we have a trusted coordinate basis and date/time is ready, limits can
  // be enforced immediately without waiting for a later goto/reset/unpark path.
  if (trustedValue && site.isDateTimeReady()) limits.enabled(true);
}

void StartupAuthority::invalidateHomeReference() {
  // Do not replace a latched NV or motor fault with the home-reference reason.
  if (trustedValue || untrustedReason == Reason::NotEstablished) setTrusted(false, Reason::HomeSearch);
}

void StartupAuthority::logStatus() const {
  #if DEBUG != OFF
    if (trustedValue) { DLF("MSG: Mount, startup authority trusted"); } else {
      DLF("WRN: Mount, startup authority untrusted");
      switch (untrustedReason) {
        case Reason::NvFault:    DLF("WRN: SA, NV fault blocked or revoked trust (latched)"); break;
        case Reason::MotorFault: DLF("WRN: SA, motor/encoder fault revoked trust (latched)"); break;
        case Reason::HomeSearch: DLF("WRN: SA, home coordinate reference not established"); break;
        default: DLF("WRN: SA, no authoritative coordinate basis established"); break;
      }
    }
    DF("MSG: SA, mode=");
    #if MOUNT_STARTUP_MODE == SA_PERMISSIVE
      DF("SA_PERMISSIVE");
    #elif MOUNT_STARTUP_MODE == SA_AUTO
      DF("SA_AUTO");
    #else
      DF("SA_STRICT");
    #endif
    DF(", date/time=");
    if (site.isDateTimeReady()) { DLF("ready"); } else { DLF("not set"); }

    if (!trustedValue && untrustedReason == Reason::NotEstablished) {
      DF("MSG: SA, absolute axes=");
      D(axis1.motor->hasAbsoluteEncoder()); DF("/"); D(axis2.motor->hasAbsoluteEncoder());
      DF(", encoder origins=");
      if (absoluteCoordinateOriginsEstablishedValue) { DLF("established"); } else { DLF("missing"); }
      #if MOUNT_COORDS_MEMORY == ON
        DLF("MSG: SA, coordinate memory=ON (see restore diagnostics)");
      #else
        DLF("MSG: SA, coordinate memory=OFF");
      #endif
    }
  #endif
}

bool StartupAuthority::required() const {
  if (mount.isTracker()) return false;
  #if MOUNT_COORDS_MEMORY == ON
    return true;
  #else
    return mount.hasAbsoluteEncoders();
  #endif
}

CommandError StartupAuthority::validateManualMotion() const {
  if (!required()) return CE_NONE;

  // Commissioning mode: on first boot/fresh NV there may be no trusted
  // coordinate memory or encoder origin yet.  Allow manual motion so the user
  // can place the mount and establish the one-time origin.
  if (!trustedValue) {
    if (untrustedReason != Reason::NotEstablished) return CE_SLEW_ERR_UNSPECIFIED;
    if (commissioningAllowed) return CE_NONE;
    if (mount.hasAbsoluteEncoders() && !absoluteCoordinateOriginsEstablishedValue) return CE_SLEW_ERR_UNSPECIFIED;
    #if MOUNT_COORDS_MEMORY == OFF
      if (!trustEstablishedValue) return CE_NONE;
    #endif
    return CE_SLEW_ERR_UNSPECIFIED;
  }

  if (!site.isDateTimeReady()) return CE_SLEW_ERR_IN_STANDBY;
  if (!limits.isMotionAllowed()) return CE_SLEW_ERR_OUTSIDE_LIMITS;

  return CE_NONE;
}

StartupAuthority startupAuthority;

#endif
