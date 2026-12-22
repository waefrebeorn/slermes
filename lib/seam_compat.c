/* Compatibility shims: seam-fake call names that the C tree exposes under a
 * different name. Provides the exact symbols the watercup seam fakes reference
 * so the gate links and measures parity (not a port defect). */
#include "cron_health.h"
double cron_parse(const char *raw) { return cron_parse_time(raw); }
