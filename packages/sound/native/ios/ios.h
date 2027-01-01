// velvet/sound (internal), iOS: what the device (device.m) needs of the app's audio session (session.m).
#ifndef VSND_IOS_H
#define VSND_IOS_H

#include "../device.h"

// Begins to hear what the system says of the session, and of the app, and turns it into rests (`vsnd_rest`). Once is enough; on
// any thread.
void vsnd_session_listen(void);
// How often the system's sound service has ended: a device that was opened at another count plays no more.
int32_t vsnd_session_age(void);

#endif
