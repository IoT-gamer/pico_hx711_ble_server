#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "btstack.h"
#include "hx711.h"
#include "ble_server.h"

#define HEARTBEAT_PERIOD_MS 250 // Broadcast 4 times a second

// HX711 Pins 
#define CLOCK_PIN 14
#define DATA_PIN 15

hx711_config_t hx;
static btstack_timer_source_t heartbeat;
static btstack_packet_callback_registration_t hci_event_callback_registration;

// Polling loop
static void heartbeat_handler(btstack_timer_source_t *ts) {
    if (hx711_is_ready(&hx)) {
        // Read units (short average to keep loop fast) 
        float weight = (float)hx711_get_units(&hx, 2); 
        ble_server_notify_weight(weight);
        printf("Weight: %.2f\n", weight);
    }

    btstack_run_loop_set_timer(ts, HEARTBEAT_PERIOD_MS);
    btstack_run_loop_add_timer(ts);
}

// BLE Event Handler 
static void packet_handler(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size) {
    if (packet_type != HCI_EVENT_PACKET) return;

    switch (hci_event_packet_get_type(packet)) {
        case BTSTACK_EVENT_STATE:
            if (btstack_event_state_get_state(packet) == HCI_STATE_WORKING) {
                ble_server_start_advertising();
                printf("BLE Ready and Advertising.\n");
            }
            break;
        case HCI_EVENT_LE_META:
        case HCI_EVENT_DISCONNECTION_COMPLETE:
            ble_server_handle_hci_event(packet_type, channel, packet, size);
            break;
    }
}

int main() {
    stdio_init_all();
    sleep_ms(2000);

    printf("--- Pico 2W HX711 BLE ---\n");

    // Init CYW43 Architecture 
    if (cyw43_arch_init()) {
        printf("Error: Failed to init CYW43.\n");
        return -1;
    }

    // Init HX711 
    hx711_init(&hx, CLOCK_PIN, DATA_PIN);
    hx711_set_scale(&hx, 2280.f); // Update with your actual scale 
    
    printf("Taring scale... please wait.\n");
    hx711_tare(&hx, 10); 
    printf("Tare complete. Offset: %ld\n", hx.offset);

    // Setup BLE Stack 
    l2cap_init();
    sm_init();
    ble_server_init(packet_handler);

    hci_event_callback_registration.callback = &packet_handler;
    hci_add_event_handler(&hci_event_callback_registration);

    // Start Timer 
    heartbeat.process = &heartbeat_handler;
    btstack_run_loop_set_timer(&heartbeat, HEARTBEAT_PERIOD_MS);
    btstack_run_loop_add_timer(&heartbeat);

    hci_power_control(HCI_POWER_ON); 

    printf("Starting BTstack...\n");
    btstack_run_loop_execute();

    return 0;
}