// machine/native: what each system's own file gives to the shared one.
#include <stdint.h>

// Bytes of memory; 0: the system didn't say.
int64_t machine_about_bytes(void);
