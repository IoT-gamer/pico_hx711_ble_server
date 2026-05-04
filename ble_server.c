#include "ble_server.h"
#include <stdio.h>
#include <string.h>
#include "btstack.h"
#include "pico/stdlib.h"
#include "hx711.h" 
#include "hx711_profile.h"   // The generated GATT profile header

static hci_con_handle_t server_con_handle = HCI_CON_HANDLE_INVALID;
extern hx711_config_t hx; // Reference to the load cell in main.c

// Advertising Data 
static uint8_t adv_data[] = {
    0x02, BLUETOOTH_DATA_TYPE_FLAGS, 0x06,
    0x0B, BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME, 
    'P', 'i', 'c', 'o', '-', 'H', 'X', '7', '1', '1',
    0x03, BLUETOOTH_DATA_TYPE_COMPLETE_LIST_OF_16_BIT_SERVICE_CLASS_UUIDS, 0x10, 0xFF
};
static const uint8_t adv_data_len = sizeof(adv_data);

// Forward Declarations
static uint16_t att_read_callback(hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t offset, uint8_t * buffer, uint16_t buffer_size);
static int att_write_callback(hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t transaction_mode, uint16_t offset, uint8_t *buffer, uint16_t buffer_size);

void ble_server_init(btstack_packet_handler_t att_packet_handler) {
    att_server_init(profile_data, att_read_callback, att_write_callback);
    att_server_register_packet_handler(att_packet_handler);
}

void ble_server_start_advertising(void) {
    uint16_t adv_int = 800; 
    bd_addr_t null_addr;
    memset(null_addr, 0, 6);
    gap_advertisements_set_params(adv_int, adv_int, 0, 0, null_addr, 0x07, 0x00);
    gap_advertisements_set_data(adv_data_len, (uint8_t*) adv_data);
    gap_advertisements_enable(1);
}

void ble_server_stop_advertising(void) {
    gap_advertisements_enable(0);
}

void ble_server_handle_hci_event(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size) {
    if (packet_type != HCI_EVENT_PACKET) return;
    uint8_t event_type = hci_event_packet_get_type(packet);

    switch (event_type) {
        case HCI_EVENT_LE_META:
            if (hci_event_le_meta_get_subevent_code(packet) == HCI_SUBEVENT_LE_CONNECTION_COMPLETE) {
                server_con_handle = hci_subevent_le_connection_complete_get_connection_handle(packet);
                printf("BLE Client Connected.\n");
                ble_server_stop_advertising();
            }
            break;
        case HCI_EVENT_DISCONNECTION_COMPLETE:
            if (hci_event_disconnection_complete_get_connection_handle(packet) == server_con_handle) {
                server_con_handle = HCI_CON_HANDLE_INVALID;
                printf("BLE Client Disconnected.\n");
                ble_server_start_advertising();
            }
            break;
    }
}

void ble_server_notify_weight(float weight) {
    if (server_con_handle == HCI_CON_HANDLE_INVALID) return;
    
    // Convert float to byte array pointer 
    uint8_t *data_ptr = (uint8_t *)&weight;
    uint16_t data_len = sizeof(float); // 4 bytes

    att_server_notify(server_con_handle, ATT_CHARACTERISTIC_0000FF11_0000_1000_8000_00805F9B34FB_01_VALUE_HANDLE, data_ptr, data_len);
}

static uint16_t att_read_callback(hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t offset, uint8_t * buffer, uint16_t buffer_size) {
    return 0; // No read characteristics defined in this basic version
}

static int att_write_callback(hci_con_handle_t connection_handle, uint16_t att_handle, uint16_t transaction_mode, uint16_t offset, uint8_t *buffer, uint16_t buffer_size) {
    // Handle incoming commands 
    if (att_handle == ATT_CHARACTERISTIC_0000FF12_0000_1000_8000_00805F9B34FB_01_VALUE_HANDLE) {
        if (buffer_size < 1) return 0;
        
        uint8_t cmd = buffer[0];
        if (cmd == 0x01) {
            printf("Remote Tare Command Received!\n");
            hx711_tare(&hx, 5); // Quick tare to avoid locking BLE thread 
        }
    }
    return 0;
}