#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#define WIFI_CONNECTED_BIT      BIT0
#define SMARTCONFIG_DONE_BIT    BIT1

extern EventGroupHandle_t s_wifi_event_group;

void hardware_init(void);
void wifi_init_sta(void);

#endif // WIFI_MANAGER_H
