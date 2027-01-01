//--------------------------------------------------------------------------------------------------
// J2000 adapter for one command channel, OnStepX itself keeps working in JNow
//
// :Sr :Sd          are held here in J2000, the JNow target is written when a command needs it
// :GR :GD :Gr :Gd  are read from OnStepX in JNow and answered in J2000
// all other commands pass through unchanged

#include "J2000.h"

#if defined(MOUNT_PRESENT) && MOUNT_J2000_CHANNEL != OFF

#include "../../lib/convert/Convert.h"
#include "../../telescope/mount/goto/Goto.h"
#include "../../telescope/mount/site/Site.h"

// precession (IAU 1976), main nutation terms and annual aberration, see J. Meeus "Astronomical Algorithms"
#define ARCSEC (1.0/206264.8062470964)
#define DEGREE (1.0/57.29577951308232)

// J2000 to apparent place, t is in Julian centuries since J2000.0
static void apparentPlace(double t, double *ra, double *dec) {
  // precession
  double zeta  = (2306.2181 + (0.30188 + 0.017998*t)*t)*t*ARCSEC;
  double z     = (2306.2181 + (1.09468 + 0.018203*t)*t)*t*ARCSEC;
  double theta = (2004.3109 - (0.42665 + 0.041833*t)*t)*t*ARCSEC;

  double a = cos(*dec)*sin(*ra + zeta);
  double b = cos(theta)*cos(*dec)*cos(*ra + zeta) - sin(theta)*sin(*dec);
  double c = sin(theta)*cos(*dec)*cos(*ra + zeta) + cos(theta)*sin(*dec);

  // unit vector, mean equator and equinox of date
  double r = atan2(a, b) + z;
  double h = sqrt(a*a + b*b);
  double x = h*cos(r), y = h*sin(r), w = c;

  // nutation in longitude and obliquity
  double node = (125.04452 - 1934.136261*t)*DEGREE;
  double sun2 = 2.0*(280.4665 + 36000.7698*t)*DEGREE;
  double moon2 = 2.0*(218.3165 + 481267.8813*t)*DEGREE;
  double dPsi = (-17.20*sin(node) - 1.32*sin(sun2) - 0.23*sin(moon2) + 0.21*sin(2.0*node))*ARCSEC;
  double dEps = (  9.20*cos(node) + 0.57*cos(sun2) + 0.10*cos(moon2) - 0.09*cos(2.0*node))*ARCSEC;

  double eps = (23.4392911 - 0.0130042*t)*DEGREE;
  double se = sin(eps), ce = cos(eps);

  // annual aberration, from the Sun's true longitude
  double m = (357.52911 + 35999.05029*t)*DEGREE;
  double sun = (280.46646 + 36000.76983*t + 1.914602*sin(m) + 0.019993*sin(2.0*m))*DEGREE;
  double e = 0.016708634 - 0.000042037*t;
  double peri = (102.93735 + 1.71946*t)*DEGREE;
  double k = 20.49552*ARCSEC;
  double vx = k*(sin(sun) - e*sin(peri));
  double vy = -k*(cos(sun) - e*cos(peri));

  double xa = x + dPsi*(-se*w - ce*y) + vx;
  double ya = y + dPsi*(ce*x) - dEps*w + vy*ce;
  double wa = w + dPsi*(se*x) + dEps*y + vy*se;

  *ra = atan2(ya, xa);
  if (*ra < 0.0) *ra += 2.0*PI;
  *dec = atan2(wa, sqrt(xa*xa + ya*ya));
}

// inverse by iteration on unit vectors, which also behaves near the poles
static void meanPlace(double t, double *ra, double *dec) {

  double tx = cos(*dec)*cos(*ra), ty = cos(*dec)*sin(*ra), tz = sin(*dec);
  double x = tx, y = ty, z = tz;
  double r = *ra, d = *dec;

  for (int i = 0; i < 4; i++) {
    double ar = r, ad = d;
    apparentPlace(t, &ar, &ad);
    // rotate the error back: first remove the current offset from the target
    x = tx - (cos(ad)*cos(ar) - x);
    y = ty - (cos(ad)*sin(ar) - y);
    z = tz - (sin(ad) - z);
    double n = sqrt(x*x + y*y + z*z);
    x /= n; y /= n; z /= n;
    r = atan2(y, x);
    d = atan2(z, sqrt(x*x + y*y));
  }

  *ra = r < 0.0 ? r + 2.0*PI : r;
  *dec = d;
}

// Julian centuries since J2000.0, false until date/time are set
static bool julianCenturies(double *t) {
  if (!site.isDateTimeReady()) return false;
  JulianDate now = site.getDateTime();
  *t = ((now.day - 2451545.0) + now.hour/24.0)/36525.0;
  return true;
}

// the client's target, J2000 in radians
static double targetRA, targetDec;
static bool hasRA = false, hasDec = false;

// write the client's target into OnStepX as JNow, RA and Dec at the same instant
static void writeTarget() {
  double t;
  if (!hasRA || !hasDec) return;
  double r = targetRA, d = targetDec;
  // without date/time pass the values on unconverted, OnStepX then handles that state as usual
  if (julianCenturies(&t)) apparentPlace(t, &r, &d);
  Coordinate target = goTo.getGotoTarget();
  target.r = r;
  target.d = d;
  goTo.setGotoTarget(&target);
}

// ask OnStepX for one coordinate at the highest precision, result in radians
static bool readCoordinate(CommandProcessor &processor, char axis, bool isDec, double *value) {
  char command[3] = {'G', axis, 0};
  char parameter[2] = {'H', 0};
  char reply[80] = "";
  bool suppressFrame = false, numericReply = true;
  if (processor.command(reply, command, parameter, &suppressFrame, &numericReply) != CE_NONE || numericReply) return false;
  if (isDec) { if (!convert.dmsToDouble(value, reply, true)) return false; *value = degToRad(*value); }
  else       { if (!convert.hmsToDouble(value, reply)) return false;       *value = hrsToRad(*value); }
  return true;
}

// RA and Dec are separate requests: both are read and converted together on the first one,
// the other one is answered from that sample if it follows within this time
#define J2000_SAMPLE_MS 500UL

struct Sample { double ra, dec; unsigned long time; bool unreadRA, unreadDec; };
static Sample position, target;

static bool replyCoordinate(CommandProcessor &processor, Sample &s, char raAxis, char decAxis, bool isDec, bool highest, char *reply) {
  bool &unread = isDec ? s.unreadDec : s.unreadRA;
  if (!unread || millis() - s.time > J2000_SAMPLE_MS) {
    double t, r, d;
    if (!julianCenturies(&t)) return false;
    if (!readCoordinate(processor, raAxis, false, &r) || !readCoordinate(processor, decAxis, true, &d)) return false;
    meanPlace(t, &r, &d);
    s = {r, d, millis(), true, true};
  }
  unread = false;

  PrecisionMode precision = highest ? PM_HIGHEST : PM_HIGH;
  if (isDec) convert.doubleToDms(reply, radToDeg(s.dec), false, true, precision);
  else convert.doubleToHms(reply, radToHrs(s.ra), false, precision, true);
  return true;
}

CommandError j2000Command(CommandProcessor &processor, char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply) {
  char c0 = command[0], c1 = command[1];

  // set target RA or Dec, an unreadable value passes on so OnStepX reports the error
  if (c0 == 'S' && (c1 == 'r' || c1 == 'd')) {
    double value;
    if (c1 == 'r' && convert.hmsToDouble(&value, parameter)) { targetRA = hrsToRad(value); hasRA = true; target.unreadRA = target.unreadDec = false; return CE_NONE; }
    if (c1 == 'd' && convert.dmsToDouble(&value, parameter, true)) { targetDec = degToRad(value); hasDec = true; target.unreadRA = target.unreadDec = false; return CE_NONE; }
  } else

  // library commands can select another target, so drop the client's one (:LW saves it)
  if (c0 == 'L' && c1 != 'W') hasRA = hasDec = false; else

  // sync, goto, pier side, align and save use the target
  if ((c0 == 'C' && (c1 == 'S' || c1 == 'M')) || (c0 == 'M' && (c1 == 'S' || c1 == 'D')) ||
      (c0 == 'A' && c1 == '+') || (c0 == 'L' && c1 == 'W')) writeTarget(); else

  if (c0 == 'G' && (c1 == 'R' || c1 == 'D' || c1 == 'r' || c1 == 'd')) {
    bool isTarget = (c1 == 'r' || c1 == 'd');
    bool isDec = (c1 == 'D' || c1 == 'd');
    char alternate = isDec ? 'e' : 'a';
    bool highest = (parameter[0] == 'H' || parameter[0] == alternate);
    if (parameter[0] == 0 || (highest && parameter[1] == 0)) {
      if (isTarget) writeTarget();
      if (replyCoordinate(processor, isTarget ? target : position, isTarget ? 'r' : 'R', isTarget ? 'd' : 'D', isDec, highest, reply)) {
        *numericReply = false;
        return CE_NONE;
      }
    }
  }

  return processor.command(reply, command, parameter, suppressFrame, numericReply);
}

#endif
