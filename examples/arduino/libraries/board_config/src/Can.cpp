#include "S31Board.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"

namespace s31 {
static twai_node_handle_t node;
static QueueHandle_t received;
// TWAI owns the descriptor and payload until TX completes, including after a timeout.
static twai_frame_t tx;
static uint8_t payload[64];

static bool IRAM_ATTR onReceive(twai_node_handle_t handle, const twai_rx_done_event_data_t *, void *) {
    CanFrame item = {};
    twai_frame_t frame = {};
    frame.buffer = item.data;
    frame.buffer_len = sizeof(item.data);
    BaseType_t wake = pdFALSE;
    if (twai_node_receive_from_isr(handle, &frame) == ESP_OK && frame.header.fdf) {
        item.id = frame.header.id;
        item.length = twaifd_dlc2len(frame.header.dlc);
        xQueueSendFromISR(received, &item, &wake);
    }
    return wake == pdTRUE;
}

bool beginCan() {
    twai_onchip_node_config_t cfg = {};
    cfg.io_cfg.tx = gpio_num_t(canTx);
    cfg.io_cfg.rx = gpio_num_t(canRx);
    cfg.io_cfg.quanta_clk_out = GPIO_NUM_NC;
    cfg.io_cfg.bus_off_indicator = GPIO_NUM_NC;
    cfg.bit_timing.bitrate = 500000;
    cfg.data_timing.bitrate = 2000000;
    cfg.tx_queue_depth = 4;
    cfg.fail_retry_cnt = 3;
    received = xQueueCreate(8, sizeof(CanFrame));
    twai_event_callbacks_t callbacks = {};
    callbacks.on_rx_done = onReceive;
    return received && twai_new_node_onchip(&cfg, &node) == ESP_OK &&
           twai_node_register_event_callbacks(node, &callbacks, nullptr) == ESP_OK &&
           twai_node_enable(node) == ESP_OK;
}

bool sendCan(const CanFrame &frame, bool bitRateSwitch) {
    if (!node || frame.id > 0x7ff || frame.length > 64 ||
        twaifd_dlc2len(twaifd_len2dlc(frame.length)) != frame.length ||
        twai_node_transmit_wait_all_done(node, 100) != ESP_OK) {
        return false;
    }
    memcpy(payload, frame.data, frame.length);
    tx.header.id = frame.id;
    tx.header.fdf = true;
    tx.header.brs = bitRateSwitch;
    tx.header.dlc = twaifd_len2dlc(frame.length);
    tx.buffer = payload;
    tx.buffer_len = frame.length;
    return twai_node_transmit(node, &tx, 100) == ESP_OK &&
           twai_node_transmit_wait_all_done(node, 100) == ESP_OK;
}

bool readCan(CanFrame &frame) {
    return received && xQueueReceive(received, &frame, 0) == pdTRUE;
}
}
