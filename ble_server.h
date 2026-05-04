#ifndef BLE_SERVER_H
#define BLE_SERVER_H

#include "btstack.h"
#include <stdbool.h>

void ble_server_init(btstack_packet_handler_t att_packet_handler);
void ble_server_start_advertising(void);
void ble_server_stop_advertising(void);
void ble_server_handle_hci_event(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size);

// Sends a single float representing the weight
void ble_server_notify_weight(float weight);

#endif // BLE_SERVER_H