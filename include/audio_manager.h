#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include "driver/i2s_std.h"

extern i2s_chan_handle_t s_tx_handle;

void i2s_audio_init(void);

#endif // AUDIO_MANAGER_H
