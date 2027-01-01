#include "about.h"
#include "bytes.h"

double machine_about_gigabytes(void) { return (double)machine_about_bytes() / (1024.0 * 1024.0 * 1024.0); }
