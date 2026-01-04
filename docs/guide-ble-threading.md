# BLE Task Architecture and Threading Best Practices Guide

## Table of Contents
1. [Overview](#overview)
2. [NimBLE Host Task](#nimble-host-task)
3. [FreeRTOS Task Creation](#freertos-task-creation)
4. [Queue-based Communication](#queue-based-communication)
5. [Event Callbacks](#event-callbacks)
6. [Thread Safety](#thread-safety)
7. [Task Priorities](#task-priorities)
8. [Stack Sizes](#stack-sizes)
9. [Common Pitfalls](#common-pitfalls)
10. [Code Snippets](#code-snippets)
11. [Code References](#code-references)

## Overview

The ESP-IDF NimBLE stack uses a multi-threaded architecture built on FreeRTOS. Understanding this threading model is critical for building reliable BLE applications.

### BLE Stack Threading Model

The NimBLE BLE stack runs in its own dedicated task, separate from application tasks. This separation provides:

- **Isolation**: BLE operations don't block application logic
- **Concurrency**: Application can process data while BLE handles radio operations
- **Modularity**: Clear separation between BLE protocol handling and application logic

### Key Components

1. **NimBLE Host Task**: Dedicated FreeRTOS task running the BLE protocol stack
2. **Application Tasks**: User-defined tasks for application logic (UART handling, data processing, etc.)
3. **Event Callbacks**: Functions invoked by NimBLE host task to notify application of BLE events
4. **Queues**: FreeRTOS queues for inter-task communication

## NimBLE Host Task

### How the BLE Host Task is Created

The NimBLE host task is created using the `nimble_port_freertos_init()` function, which sets up and launches the BLE stack in a dedicated FreeRTOS task.

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:507`

```c
void
app_main(void)
{
    // ... NVS and stack initialization ...

    ret = nimble_port_init();
    if (ret != ESP_OK) {
        MODLOG_DFLT(ERROR, "Failed to init nimble %d \n", ret);
        return;
    }

    // Configure the host callbacks
    ble_hs_cfg.reset_cb = ble_spp_client_on_reset;
    ble_hs_cfg.sync_cb = ble_spp_client_on_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    // Create and start the NimBLE host task
    nimble_port_freertos_init(ble_spp_client_host_task);
}
```

### Host Task Function

The host task function is simple - it calls `nimble_port_run()` which blocks until `nimble_port_stop()` is called.

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:391-398`

```c
void ble_spp_client_host_task(void *param)
{
    ESP_LOGI(tag, "BLE Host Task Started");
    /* This function will return only when nimble_port_stop() is executed */
    nimble_port_run();

    nimble_port_freertos_deinit();
}
```

**Reference**: `ESP-IDF examples/bluetooth/nimble/blecent/main/main.c:1000-1007`

```c
void blecent_host_task(void *param)
{
    ESP_LOGI(tag, "BLE Host Task Started");
    /* This function will return only when nimble_port_stop() is executed */
    nimble_port_run();

    nimble_port_freertos_deinit();
}
```

### Important Notes

- The host task runs continuously until `nimble_port_stop()` is called
- `nimble_port_run()` is a blocking call that processes BLE events
- All BLE event callbacks are executed in the context of this host task
- The host task priority and stack size are configured in the NimBLE component configuration

## FreeRTOS Task Creation

### Creating Application Tasks

Application tasks are created using the standard FreeRTOS `xTaskCreate()` API. These tasks handle application-specific logic like UART communication, data processing, or sensor reading.

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:462`

```c
xTaskCreate(ble_client_uart_task, "uTask", 4096, (void *)UART_NUM_0, 8, NULL);
```

### Task Creation Parameters

```c
BaseType_t xTaskCreate(
    TaskFunction_t pvTaskCode,    // Pointer to task entry function
    const char * const pcName,     // Descriptive name for task
    unsigned short usStackDepth,   // Stack size in words (bytes/4 on ESP32)
    void *pvParameters,            // Parameter passed to task
    UBaseType_t uxPriority,        // Task priority (0 = lowest)
    TaskHandle_t *pxCreatedTask    // Optional handle to created task
);
```

### Example: UART Task for BLE SPP

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:399-443`

```c
void ble_client_uart_task(void *pvParameters)
{
    ESP_LOGI(tag, "BLE client UART task started");
    int rc;
    int i;
    uart_event_t event;
    for (;;) {
        //Waiting for UART event.
        if (xQueueReceive(spp_common_uart_queue, (void * )&event, (TickType_t)portMAX_DELAY)) {
            switch (event.type) {
            //Event of UART receiving data
            case UART_DATA:
                if (event.size) {
                    /* Writing characteristics */
                    uint8_t *temp = NULL;
                    temp = (uint8_t *)malloc(sizeof(uint8_t) * event.size);
                    if (temp == NULL) {
                        ESP_LOGE(tag, "malloc failed,%s L#%d", __func__, __LINE__);
                        break;
                    }
                    memset(temp, 0x0, event.size);
                    uart_read_bytes(UART_NUM_0, temp, event.size, portMAX_DELAY);
                    for ( i = 0; i <= CONFIG_BT_NIMBLE_MAX_CONNECTIONS; i++) {
                        if (attribute_handle[i] != 0) {
                            // Call BLE GATT write from application task
                            rc = ble_gattc_write_flat(i, attribute_handle[i], temp, event.size, NULL, NULL);
                            if (rc == 0) {
                                ESP_LOGI(tag, "Write in uart task success!");
                            } else {
                                ESP_LOGI(tag, "Error in writing characteristic rc=%d", rc);
                            }
                            vTaskDelay(10);
                        }
                    }
                    free(temp);
                }
                break;
            default:
                break;
            }
        }
    }
    vTaskDelete(NULL);
}
```

## Queue-based Communication

### FreeRTOS Queues

Queues are the primary mechanism for passing data between tasks in a thread-safe manner. They are FIFO (First-In-First-Out) structures that allow tasks to communicate without explicit locking.

### Queue Declaration

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:23`

```c
QueueHandle_t spp_common_uart_queue = NULL;
```

### Queue Creation

Queues are typically created during driver initialization. For example, the UART driver creates a queue for UART events:

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:444-463`

```c
static void ble_spp_uart_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_RTS,
        .rx_flow_ctrl_thresh = 122,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // Install UART driver, and get the queue.
    // Queue size: 10 events
    uart_driver_install(UART_NUM_0, 4096, 8192, 10, &spp_common_uart_queue, 0);

    // Set UART parameters
    uart_param_config(UART_NUM_0, &uart_config);

    // Set UART pins (use default pins)
    uart_set_pin(UART_NUM_0, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    // Create task to handle UART events
    xTaskCreate(ble_client_uart_task, "uTask", 4096, (void *)UART_NUM_0, 8, NULL);
}
```

### Queue Operations

**Sending to Queue** (from ISR or task):
```c
// From task context
xQueueSend(queue_handle, &item, timeout_ticks);

// From ISR context
BaseType_t xHigherPriorityTaskWoken = pdFALSE;
xQueueSendFromISR(queue_handle, &item, &xHigherPriorityTaskWoken);
portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
```

**Receiving from Queue**:
```c
// Block indefinitely waiting for item
xQueueReceive(queue_handle, &item, portMAX_DELAY);

// Wait for specified timeout
xQueueReceive(queue_handle, &item, pdMS_TO_TICKS(1000)); // 1 second timeout

// Non-blocking receive
xQueueReceive(queue_handle, &item, 0);
```

### Best Practices for Queues

1. **Size appropriately**: Queue size depends on expected event rate and processing speed
2. **Use timeouts**: Avoid `portMAX_DELAY` in production code unless you're certain it's safe
3. **Handle queue full**: Check return values from `xQueueSend()` and handle queue full scenarios
4. **Avoid large items**: Pass pointers or handles instead of large structures
5. **Memory management**: If passing pointers, ensure proper memory ownership transfer

## Event Callbacks

### Understanding Callback Context

**CRITICAL**: All BLE event callbacks are executed in the context of the NimBLE host task, not your application task.

### GAP Event Callback

The GAP (Generic Access Profile) event callback is registered when initiating operations like scanning or connecting.

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:268-370`

```c
/**
 * The nimble host executes this callback when a GAP event occurs.  The
 * application associates a GAP event callback with each connection that is
 * established.  ble_spp_client uses the same callback for all connections.
 *
 * @param event                 The event being signalled.
 * @param arg                   Application-specified argument; unused by
 *                                  ble_spp_client.
 *
 * @return                      0 if the application successfully handled the
 *                                  event; nonzero on failure.  The semantics
 *                                  of the return code is specific to the
 *                                  particular GAP event being signalled.
 */
static int
ble_spp_client_gap_event(struct ble_gap_event *event, void *arg)
{
    struct ble_gap_conn_desc desc;
    struct ble_hs_adv_fields fields;
    int rc;

    switch (event->type) {
    case BLE_GAP_EVENT_DISC:
        rc = ble_hs_adv_parse_fields(&fields, event->disc.data,
                                     event->disc.length_data);
        if (rc != 0) {
            return 0;
        }

        /* An advertisement report was received during GAP discovery. */
        print_adv_fields(&fields);

        /* Try to connect to the advertiser if it looks interesting. */
        ble_spp_client_connect_if_interesting(&event->disc);
        return 0;

    case BLE_GAP_EVENT_CONNECT:
        /* A new connection was established or a connection attempt failed. */
        if (event->connect.status == 0) {
            /* Connection successfully established. */
            MODLOG_DFLT(INFO, "Connection established ");
            rc = ble_gap_conn_find(event->connect.conn_handle, &desc);
            assert(rc == 0);

            // Store connected address
            memcpy(&connected_addr[event->connect.conn_handle].val, desc.peer_id_addr.val,
                   PEER_ADDR_VAL_SIZE);
            print_conn_desc(&desc);

            /* Remember peer. */
            rc = peer_add(event->connect.conn_handle);
            if (rc != 0) {
                MODLOG_DFLT(ERROR, "Failed to add peer; rc=%d\n", rc);
                return 0;
            }

            /* Perform service discovery. */
            rc = peer_disc_all(event->connect.conn_handle,
                               ble_spp_client_on_disc_complete, NULL);
            if (rc != 0) {
                MODLOG_DFLT(ERROR, "Failed to discover services; rc=%d\n", rc);
                return 0;
            }
        } else {
            /* Connection attempt failed; resume scanning. */
            MODLOG_DFLT(ERROR, "Error: Connection failed; status=%d\n",
                        event->connect.status);
            ble_spp_client_scan();
        }
        return 0;

    case BLE_GAP_EVENT_DISCONNECT:
        /* Connection terminated. */
        MODLOG_DFLT(INFO, "disconnect; reason=%d ", event->disconnect.reason);
        print_conn_desc(&event->disconnect.conn);

        /* Forget about peer. */
        memset(&connected_addr[event->disconnect.conn.conn_handle].val, 0, PEER_ADDR_VAL_SIZE);
        attribute_handle[event->disconnect.conn.conn_handle] = 0;
        peer_delete(event->disconnect.conn.conn_handle);

        /* Resume scanning. */
        ble_spp_client_scan();
        return 0;

    case BLE_GAP_EVENT_NOTIFY_RX:
        /* Peer sent us a notification or indication. */
        MODLOG_DFLT(INFO, "received %s; conn_handle=%d attr_handle=%d "
                    "attr_len=%d\n",
                    event->notify_rx.indication ?
                    "indication" :
                    "notification",
                    event->notify_rx.conn_handle,
                    event->notify_rx.attr_handle,
                    OS_MBUF_PKTLEN(event->notify_rx.om));

        /* Attribute data is contained in event->notify_rx.om. Use
         * `os_mbuf_copydata` to copy the data received in notification mbuf */
        return 0;

    case BLE_GAP_EVENT_MTU:
        MODLOG_DFLT(INFO, "mtu update event; conn_handle=%d cid=%d mtu=%d\n",
                    event->mtu.conn_handle,
                    event->mtu.channel_id,
                    event->mtu.value);
        return 0;

    default:
        return 0;
    }
}
```

### Service Discovery Callback

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:97-121`

```c
/**
 * Called when service discovery of the specified peer has completed.
 */
static void
ble_spp_client_on_disc_complete(const struct peer *peer, int status, void *arg)
{
    if (status != 0) {
        /* Service discovery failed.  Terminate the connection. */
        MODLOG_DFLT(ERROR, "Error: Service discovery failed; status=%d "
                    "conn_handle=%d\n", status, peer->conn_handle);
        ble_gap_terminate(peer->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        return;
    }

    /* Service discovery has completed successfully.  Now we have a complete
     * list of services, characteristics, and descriptors that the peer
     * supports.
     */
    MODLOG_DFLT(INFO, "Service discovery complete; status=%d "
                "conn_handle=%d\n", status, peer->conn_handle);

    ble_spp_client_set_handle(peer);
    ble_spp_client_write_subscribe(peer);

#if CONFIG_BT_NIMBLE_MAX_CONNECTIONS > 1
    ble_spp_client_scan();
#endif
}
```

### Sync and Reset Callbacks

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:372-389`

```c
static void
ble_spp_client_on_reset(int reason)
{
    MODLOG_DFLT(ERROR, "Resetting state; reason=%d\n", reason);
}

static void
ble_spp_client_on_sync(void)
{
    int rc;

    /* Make sure we have proper identity address set (public preferred) */
    rc = ble_hs_util_ensure_addr(0);
    assert(rc == 0);

    /* Begin scanning for a peripheral to connect to. */
    ble_spp_client_scan();
}
```

### Callback Registration

Callbacks are registered via the `ble_hs_cfg` configuration structure:

```c
// In app_main()
ble_hs_cfg.reset_cb = ble_spp_client_on_reset;
ble_hs_cfg.sync_cb = ble_spp_client_on_sync;
ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
```

## Thread Safety

### What's Safe to Call from Callbacks

Since callbacks run in the NimBLE host task context, you must be careful about what operations you perform in callbacks.

#### SAFE Operations in Callbacks

1. **BLE API calls**: Most NimBLE APIs can be called from callbacks
   - `ble_gattc_read()`, `ble_gattc_write_flat()`
   - `ble_gap_terminate()`
   - `peer_add()`, `peer_delete()`
   - `ble_gap_disc()`, `ble_gap_connect()`

2. **Logging**: ESP-IDF logging is thread-safe
   - `ESP_LOGI()`, `ESP_LOGE()`, etc.

3. **FreeRTOS queue operations**: Queues are thread-safe
   - `xQueueSend()`, `xQueueSendFromISR()`

4. **Fast, non-blocking operations**:
   - Setting flags
   - Simple state updates
   - Copying small amounts of data

#### UNSAFE Operations in Callbacks

1. **Blocking operations**:
   - ❌ Long computations
   - ❌ Waiting on mutexes/semaphores with long timeouts
   - ❌ File I/O
   - ❌ Network operations

2. **Memory-intensive operations**:
   - ❌ Large memory allocations (can cause heap fragmentation)
   - ❌ Processing large data buffers

3. **Task delay operations**:
   - ❌ `vTaskDelay()` - blocks the entire BLE stack!
   - ❌ Busy-wait loops

### Best Practice: Defer Heavy Work to Application Tasks

**Reference**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:345-358`

```c
case BLE_GAP_EVENT_NOTIFY_RX:
    /* Peer sent us a notification or indication. */
    MODLOG_DFLT(INFO, "received %s; conn_handle=%d attr_handle=%d "
                "attr_len=%d\n",
                event->notify_rx.indication ?
                "indication" :
                "notification",
                event->notify_rx.conn_handle,
                event->notify_rx.attr_handle,
                OS_MBUF_PKTLEN(event->notify_rx.om));

    /* Attribute data is contained in event->notify_rx.om. Use
     * `os_mbuf_copydata` to copy the data received in notification mbuf */

    // BEST PRACTICE: Copy data and send to application task via queue
    // Don't process heavy data here!

    return 0;
```

### Thread-Safe Patterns

#### Pattern 1: Callback → Queue → Application Task

```c
// In callback (NimBLE host task context)
static int gap_event_callback(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_NOTIFY_RX:
        {
            // Copy data to a buffer
            ble_data_t data;
            data.conn_handle = event->notify_rx.conn_handle;
            data.attr_handle = event->notify_rx.attr_handle;
            data.len = OS_MBUF_PKTLEN(event->notify_rx.om);

            // Copy mbuf data to buffer
            os_mbuf_copydata(event->notify_rx.om, 0, data.len, data.buffer);

            // Send to application task via queue (non-blocking preferred)
            if (xQueueSend(app_data_queue, &data, 0) != pdTRUE) {
                ESP_LOGW(TAG, "Queue full, data dropped");
            }
        }
        return 0;
    }
}

// In application task
void app_data_task(void *param)
{
    ble_data_t data;

    for (;;) {
        if (xQueueReceive(app_data_queue, &data, portMAX_DELAY)) {
            // Process data here (in application task context)
            process_ble_data(&data);
        }
    }
}
```

#### Pattern 2: Using Event Groups

```c
// Global event group
EventGroupHandle_t ble_event_group;
#define BLE_CONNECTED_BIT    BIT0
#define BLE_DISCONNECTED_BIT BIT1
#define DATA_RECEIVED_BIT    BIT2

// In callback
case BLE_GAP_EVENT_CONNECT:
    if (event->connect.status == 0) {
        xEventGroupSetBits(ble_event_group, BLE_CONNECTED_BIT);
    }
    return 0;

// In application task
void app_task(void *param)
{
    EventBits_t bits;

    for (;;) {
        bits = xEventGroupWaitBits(ble_event_group,
                                    BLE_CONNECTED_BIT | BLE_DISCONNECTED_BIT,
                                    pdTRUE,  // Clear bits on exit
                                    pdFALSE, // Wait for any bit
                                    portMAX_DELAY);

        if (bits & BLE_CONNECTED_BIT) {
            // Handle connection
        }
        if (bits & BLE_DISCONNECTED_BIT) {
            // Handle disconnection
        }
    }
}
```

#### Pattern 3: Shared State with Proper Locking

```c
// Global state protected by mutex
typedef struct {
    SemaphoreHandle_t mutex;
    uint16_t conn_handle;
    bool connected;
    uint16_t mtu;
} ble_state_t;

ble_state_t g_ble_state;

// Initialize in app_main()
g_ble_state.mutex = xSemaphoreCreateMutex();

// Update from callback
case BLE_GAP_EVENT_CONNECT:
    if (event->connect.status == 0) {
        if (xSemaphoreTake(g_ble_state.mutex, pdMS_TO_TICKS(100))) {
            g_ble_state.connected = true;
            g_ble_state.conn_handle = event->connect.conn_handle;
            xSemaphoreGive(g_ble_state.mutex);
        }
    }
    return 0;

// Read from application task
void app_task(void *param)
{
    if (xSemaphoreTake(g_ble_state.mutex, pdMS_TO_TICKS(100))) {
        if (g_ble_state.connected) {
            // Use connection state
            uint16_t handle = g_ble_state.conn_handle;
            xSemaphoreGive(g_ble_state.mutex);

            // Do something with handle
        } else {
            xSemaphoreGive(g_ble_state.mutex);
        }
    }
}
```

## Task Priorities

### Priority Hierarchy

FreeRTOS uses numeric priorities where **higher numbers = higher priority**. Priority 0 is the idle task priority.

### Recommended Priority Levels

Based on analysis of ESP-IDF examples:

| Task Type | Priority | Rationale |
|-----------|----------|-----------|
| NimBLE Host Task | Configurable (typically 10-20) | Configured via `CONFIG_BT_NIMBLE_TASK_PRIORITY` |
| HCI UART RX Task | 12 | Higher than NimBLE for radio timing |
| Application BLE Tasks | 8-10 | Below NimBLE, above general tasks |
| UART/Console Tasks | 3-8 | Lower than BLE, higher than background |
| Background Processing | 1-3 | Low priority work |
| Idle Task | 0 | System idle task |

### Examples from ESP-IDF

**Reference**: Task priority examples from grep results

```c
// UART task for BLE SPP - Priority 8
xTaskCreate(ble_client_uart_task, "uTask", 4096, (void *)UART_NUM_0, 8, NULL);

// BLE L2CAP task - Priority 10
xTaskCreate(ble_coc_cent_task, "ble_coc_cent_task", 4096, NULL, 10, NULL);

// Throughput test tasks - Priority 10
xTaskCreate(throughput_task, "throughput_task", 4096, (void *) peer, 10, NULL);
xTaskCreate(notify_task, "notify_task", 4096, NULL, 10, NULL);

// Console/CLI task - Priority 3
xTaskCreate(scli_task, "scli_cli", 4096, (void *) 0, 3, &cli_task);

// HCI UART RX task - Priority 12 (highest application priority)
xTaskCreate(hci_uart_rx_task, "hci_uart_rx_task", 2048, NULL, 12, &s_rx_task_hdl);

// Proximity sensor tasks - Priority 10
xTaskCreate(ble_prox_cent_path_loss_task, "ble_prox_cent_path_loss_task", 4096, NULL, 10, NULL);
xTaskCreate(ble_prox_cent_link_loss_task, "ble_prox_cent_link_loss_task", 4096, NULL, 10, NULL);
```

### Priority Selection Guidelines

1. **Time-Critical BLE Operations**: Priority 10-12
   - Direct BLE data handling
   - L2CAP COC data transfer
   - Throughput-critical paths

2. **Standard BLE Application Tasks**: Priority 8-10
   - UART-to-BLE bridging
   - Sensor data collection for BLE transmission
   - BLE data processing

3. **User Interface/Console**: Priority 3-5
   - CLI/Console tasks
   - Button handling
   - LED updates

4. **Background Work**: Priority 1-3
   - Logging
   - Statistics collection
   - Housekeeping

### NimBLE Host Task Priority Configuration

The NimBLE host task priority is configured via menuconfig:

```
CONFIG_BT_NIMBLE_TASK_PRIORITY=1  // Default (relative to other components)
```

**Note**: The actual priority depends on ESP-IDF component configuration. Check your `sdkconfig` file for the configured value.

### Priority Inversion

Be aware of **priority inversion**: when a high-priority task waits for a resource held by a low-priority task.

**Solution**: Use FreeRTOS **priority inheritance mutexes**:
```c
SemaphoreHandle_t mutex = xSemaphoreCreateMutex(); // Has priority inheritance
```

## Stack Sizes

### Recommended Stack Sizes

Based on ESP-IDF examples:

| Task Type | Stack Size (bytes) | Notes |
|-----------|-------------------|-------|
| NimBLE Host Task | Configurable | `CONFIG_BT_NIMBLE_TASK_STACK_SIZE` |
| BLE Application Tasks | 4096 | Standard for most BLE tasks |
| UART Tasks | 4096 | Sufficient for buffer handling |
| HCI UART RX | 2048 | Minimal processing |
| Simple Tasks | 2048 | For lightweight processing |

### Examples from ESP-IDF

**Reference**: Stack size examples from grep results

```c
// Standard BLE application tasks - 4096 bytes
xTaskCreate(ble_client_uart_task, "uTask", 4096, (void *)UART_NUM_0, 8, NULL);
xTaskCreate(ble_coc_cent_task, "ble_coc_cent_task", 4096, NULL, 10, NULL);
xTaskCreate(throughput_task, "throughput_task", 4096, (void *) peer, 10, NULL);
xTaskCreate(notify_task, "notify_task", 4096, NULL, 10, NULL);
xTaskCreate(scli_task, "scli_cli", 4096, (void *) 0, 3, &cli_task);
xTaskCreate(ble_prox_cent_path_loss_task, "ble_prox_cent_path_loss_task", 4096, NULL, 10, NULL);

// Lightweight task - 2048 bytes
xTaskCreate(hci_uart_rx_task, "hci_uart_rx_task", 2048, NULL, 12, &s_rx_task_hdl);
```

### Stack Size Guidelines

1. **Start with 4096 bytes** for most BLE application tasks
2. **Monitor stack usage** with `uxTaskGetStackHighWaterMark()`
3. **Increase if needed** based on:
   - Deep call stacks
   - Large local variables
   - Recursive functions
   - Heavy logging

4. **Decrease cautiously** only after measuring actual usage

### Stack Overflow Detection

Enable stack overflow checking in menuconfig:
```
CONFIG_FREERTOS_CHECK_STACKOVERFLOW=2  // Method 2 (most thorough)
```

### Monitoring Stack Usage

```c
void monitor_task_stack(TaskHandle_t task_handle, const char *task_name)
{
    UBaseType_t high_water_mark = uxTaskGetStackHighWaterMark(task_handle);
    ESP_LOGI(TAG, "%s stack high water mark: %d bytes remaining",
             task_name, high_water_mark * sizeof(StackType_t));
}

// In your task or periodic monitoring function
void ble_app_task(void *param)
{
    TaskHandle_t current_task = xTaskGetCurrentTaskHandle();

    for (;;) {
        // Do work...

        // Periodically check stack usage
        monitor_task_stack(current_task, "ble_app_task");

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
```

### NimBLE Host Stack Size Configuration

The NimBLE host task stack size is configured via menuconfig:

```
CONFIG_BT_NIMBLE_TASK_STACK_SIZE=4096  // Default in many examples
```

## Common Pitfalls

### 1. Blocking in Callbacks

**❌ WRONG**: Blocking the BLE stack
```c
static int gap_event_callback(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_NOTIFY_RX:
        // ❌ DON'T DO THIS - blocks entire BLE stack!
        vTaskDelay(pdMS_TO_TICKS(1000));

        // ❌ DON'T DO THIS - heavy processing in callback
        process_large_data_buffer(data, 10000);

        // ❌ DON'T DO THIS - waiting on mutex with timeout
        xSemaphoreTake(mutex, pdMS_TO_TICKS(5000));

        return 0;
    }
}
```

**✅ CORRECT**: Defer work to application task
```c
static int gap_event_callback(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_NOTIFY_RX:
        // ✅ Quick copy and queue to app task
        ble_data_event_t evt = {
            .conn_handle = event->notify_rx.conn_handle,
            .attr_handle = event->notify_rx.attr_handle,
        };
        os_mbuf_copydata(event->notify_rx.om, 0,
                        OS_MBUF_PKTLEN(event->notify_rx.om),
                        evt.data);
        evt.len = OS_MBUF_PKTLEN(event->notify_rx.om);

        xQueueSend(app_queue, &evt, 0); // Non-blocking
        return 0;
    }
}

// Process in application task
void app_task(void *param)
{
    ble_data_event_t evt;

    for (;;) {
        if (xQueueReceive(app_queue, &evt, portMAX_DELAY)) {
            // ✅ Safe to do heavy work here
            process_large_data_buffer(evt.data, evt.len);
        }
    }
}
```

### 2. Memory Allocation Issues

**❌ WRONG**: Allocating large buffers on stack
```c
void ble_app_task(void *param)
{
    // ❌ 8KB on stack - likely to overflow!
    uint8_t large_buffer[8192];

    for (;;) {
        // Use buffer...
    }
}
```

**✅ CORRECT**: Allocate on heap or use static
```c
void ble_app_task(void *param)
{
    // ✅ Option 1: Allocate on heap
    uint8_t *large_buffer = malloc(8192);
    if (large_buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate buffer");
        vTaskDelete(NULL);
        return;
    }

    for (;;) {
        // Use buffer...
    }

    free(large_buffer);
}

// ✅ Option 2: Static allocation (if memory allows)
static uint8_t large_buffer[8192];

void ble_app_task(void *param)
{
    for (;;) {
        // Use buffer...
    }
}
```

### 3. Improper Queue Error Handling

**❌ WRONG**: Ignoring queue full condition
```c
ble_data_t data;
// ❌ If queue is full, data is silently lost
xQueueSend(queue, &data, 0);
```

**✅ CORRECT**: Handle queue full condition
```c
ble_data_t data;
if (xQueueSend(queue, &data, 0) != pdTRUE) {
    ESP_LOGW(TAG, "Queue full, data dropped");
    // Optionally: implement backpressure mechanism
    // Or: use xQueueSend with timeout
}

// Alternative: Wait with timeout
if (xQueueSend(queue, &data, pdMS_TO_TICKS(100)) != pdTRUE) {
    ESP_LOGE(TAG, "Failed to queue data after timeout");
}
```

### 4. Incorrect mbuf Handling

**❌ WRONG**: Using mbuf data after callback returns
```c
static int gap_event_callback(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_NOTIFY_RX:
        // ❌ DON'T save the mbuf pointer!
        saved_mbuf = event->notify_rx.om; // This will be freed after callback!
        return 0;
    }
}
```

**✅ CORRECT**: Copy mbuf data before callback returns
```c
static int gap_event_callback(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_NOTIFY_RX:
        // ✅ Copy data from mbuf
        uint16_t len = OS_MBUF_PKTLEN(event->notify_rx.om);
        uint8_t *data = malloc(len);
        if (data != NULL) {
            os_mbuf_copydata(event->notify_rx.om, 0, len, data);
            // Now safe to use 'data' later
            // Remember to free it when done!
        }
        return 0;
    }
}
```

### 5. Race Conditions on Shared State

**❌ WRONG**: Accessing shared state without protection
```c
// Global state
uint16_t g_conn_handle = 0;
bool g_connected = false;

// In callback (NimBLE task)
case BLE_GAP_EVENT_CONNECT:
    g_connected = true;  // ❌ Race condition!
    g_conn_handle = event->connect.conn_handle;
    return 0;

// In application task
void app_task(void *param)
{
    if (g_connected) {  // ❌ Race condition!
        ble_gattc_write_flat(g_conn_handle, ...);  // ❌ May use stale/invalid handle
    }
}
```

**✅ CORRECT**: Protect with mutex or use atomic operations
```c
// Global state with mutex
SemaphoreHandle_t g_state_mutex;
uint16_t g_conn_handle = 0;
bool g_connected = false;

// Initialize in app_main()
g_state_mutex = xSemaphoreCreateMutex();

// In callback (NimBLE task)
case BLE_GAP_EVENT_CONNECT:
    if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(100))) {
        g_connected = true;
        g_conn_handle = event->connect.conn_handle;
        xSemaphoreGive(g_state_mutex);
    }
    return 0;

// In application task
void app_task(void *param)
{
    bool connected;
    uint16_t conn_handle;

    if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(100))) {
        connected = g_connected;
        conn_handle = g_conn_handle;
        xSemaphoreGive(g_state_mutex);
    }

    if (connected) {
        ble_gattc_write_flat(conn_handle, ...);
    }
}
```

### 6. Calling BLE APIs Before Stack Ready

**❌ WRONG**: Calling BLE APIs before sync callback
```c
void app_main(void)
{
    nimble_port_init();

    // ❌ Stack not ready yet!
    ble_gap_disc(...);  // Will fail

    nimble_port_freertos_init(host_task);
}
```

**✅ CORRECT**: Wait for sync callback
```c
static void on_sync(void)
{
    int rc;

    // Make sure we have proper identity address set
    rc = ble_hs_util_ensure_addr(0);
    assert(rc == 0);

    // ✅ Stack is ready, safe to start BLE operations
    ble_gap_disc(...);
}

void app_main(void)
{
    nimble_port_init();

    // Register callbacks
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;

    nimble_port_freertos_init(host_task);

    // BLE operations will start in on_sync callback
}
```

### 7. Not Handling Connection Handle Invalidation

**❌ WRONG**: Using stale connection handle
```c
uint16_t g_conn_handle = 0;

case BLE_GAP_EVENT_CONNECT:
    g_conn_handle = event->connect.conn_handle;
    return 0;

case BLE_GAP_EVENT_DISCONNECT:
    // ❌ Forgot to invalidate handle!
    return 0;

// Later in app task
ble_gattc_write_flat(g_conn_handle, ...);  // ❌ May write to wrong/dead connection
```

**✅ CORRECT**: Properly manage connection lifecycle
```c
#define INVALID_CONN_HANDLE 0xFFFF
uint16_t g_conn_handle = INVALID_CONN_HANDLE;

case BLE_GAP_EVENT_CONNECT:
    if (event->connect.status == 0) {
        g_conn_handle = event->connect.conn_handle;
    }
    return 0;

case BLE_GAP_EVENT_DISCONNECT:
    g_conn_handle = INVALID_CONN_HANDLE;  // ✅ Invalidate on disconnect
    return 0;

// Later in app task
if (g_conn_handle != INVALID_CONN_HANDLE) {
    ble_gattc_write_flat(g_conn_handle, ...);
}
```

## Code Snippets

### Complete Example: BLE Data Processing Task

```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "host/ble_hs.h"

#define TAG "BLE_APP"
#define APP_QUEUE_SIZE 10
#define INVALID_CONN_HANDLE 0xFFFF

// Data structure for queue
typedef struct {
    uint16_t conn_handle;
    uint16_t attr_handle;
    uint8_t data[512];
    uint16_t len;
} ble_data_event_t;

// Global state
static QueueHandle_t app_data_queue;
static SemaphoreHandle_t conn_state_mutex;
static uint16_t g_conn_handle = INVALID_CONN_HANDLE;
static bool g_connected = false;

// Initialize queues and mutexes
void app_init(void)
{
    app_data_queue = xQueueCreate(APP_QUEUE_SIZE, sizeof(ble_data_event_t));
    if (app_data_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create app data queue");
        return;
    }

    conn_state_mutex = xSemaphoreCreateMutex();
    if (conn_state_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create mutex");
        return;
    }
}

// GAP event callback (runs in NimBLE host task)
static int gap_event_handler(struct ble_gap_event *event, void *arg)
{
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            ESP_LOGI(TAG, "Connection established");

            // Update connection state with mutex protection
            if (xSemaphoreTake(conn_state_mutex, pdMS_TO_TICKS(100))) {
                g_connected = true;
                g_conn_handle = event->connect.conn_handle;
                xSemaphoreGive(conn_state_mutex);
            }

            // Perform service discovery
            peer_disc_all(event->connect.conn_handle, on_disc_complete, NULL);
        } else {
            ESP_LOGE(TAG, "Connection failed; status=%d", event->connect.status);
        }
        return 0;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "Disconnected; reason=%d", event->disconnect.reason);

        // Update connection state
        if (xSemaphoreTake(conn_state_mutex, pdMS_TO_TICKS(100))) {
            g_connected = false;
            g_conn_handle = INVALID_CONN_HANDLE;
            xSemaphoreGive(conn_state_mutex);
        }

        // Clean up and restart scanning
        peer_delete(event->disconnect.conn.conn_handle);
        ble_gap_disc(...);
        return 0;

    case BLE_GAP_EVENT_NOTIFY_RX:
        {
            ESP_LOGI(TAG, "Notification received; conn_handle=%d attr_handle=%d len=%d",
                     event->notify_rx.conn_handle,
                     event->notify_rx.attr_handle,
                     OS_MBUF_PKTLEN(event->notify_rx.om));

            // Copy data and queue to application task
            ble_data_event_t evt;
            evt.conn_handle = event->notify_rx.conn_handle;
            evt.attr_handle = event->notify_rx.attr_handle;
            evt.len = OS_MBUF_PKTLEN(event->notify_rx.om);

            if (evt.len > sizeof(evt.data)) {
                ESP_LOGW(TAG, "Data truncated: %d > %d", evt.len, sizeof(evt.data));
                evt.len = sizeof(evt.data);
            }

            // Copy mbuf data to event structure
            os_mbuf_copydata(event->notify_rx.om, 0, evt.len, evt.data);

            // Queue to application task (non-blocking)
            if (xQueueSend(app_data_queue, &evt, 0) != pdTRUE) {
                ESP_LOGW(TAG, "Queue full, notification dropped");
            }
        }
        return 0;

    case BLE_GAP_EVENT_MTU:
        ESP_LOGI(TAG, "MTU update; conn_handle=%d mtu=%d",
                 event->mtu.conn_handle,
                 event->mtu.value);
        return 0;

    default:
        return 0;
    }
}

// Application data processing task
void app_data_task(void *param)
{
    ble_data_event_t evt;

    ESP_LOGI(TAG, "App data task started");

    for (;;) {
        // Block waiting for data
        if (xQueueReceive(app_data_queue, &evt, portMAX_DELAY)) {
            ESP_LOGI(TAG, "Processing data: conn=%d attr=%d len=%d",
                     evt.conn_handle, evt.attr_handle, evt.len);

            // Process the data (safe to do heavy work here)
            process_ble_data(&evt);

            // Example: Send response back via BLE
            uint8_t response[20] = "ACK";

            // Get current connection state safely
            bool connected;
            uint16_t conn_handle;
            if (xSemaphoreTake(conn_state_mutex, pdMS_TO_TICKS(100))) {
                connected = g_connected;
                conn_handle = g_conn_handle;
                xSemaphoreGive(conn_state_mutex);
            }

            if (connected) {
                int rc = ble_gattc_write_flat(conn_handle, evt.attr_handle,
                                              response, sizeof(response),
                                              NULL, NULL);
                if (rc != 0) {
                    ESP_LOGE(TAG, "Write failed; rc=%d", rc);
                }
            }
        }
    }
}

// Start the application
void app_start(void)
{
    // Initialize queues and mutexes
    app_init();

    // Create application task
    xTaskCreate(app_data_task, "app_data", 4096, NULL, 8, NULL);

    ESP_LOGI(TAG, "App started");
}
```

### Queue-based Command Processing

```c
// Command types
typedef enum {
    CMD_CONNECT,
    CMD_DISCONNECT,
    CMD_READ_CHAR,
    CMD_WRITE_CHAR,
} ble_cmd_type_t;

// Command structure
typedef struct {
    ble_cmd_type_t type;
    union {
        struct {
            ble_addr_t addr;
        } connect;
        struct {
            uint16_t conn_handle;
            uint16_t attr_handle;
        } read;
        struct {
            uint16_t conn_handle;
            uint16_t attr_handle;
            uint8_t data[512];
            uint16_t len;
        } write;
    };
} ble_cmd_t;

static QueueHandle_t cmd_queue;

// Command processing task
void ble_command_task(void *param)
{
    ble_cmd_t cmd;

    for (;;) {
        if (xQueueReceive(cmd_queue, &cmd, portMAX_DELAY)) {
            switch (cmd.type) {
            case CMD_CONNECT:
                ESP_LOGI(TAG, "Executing connect command");
                ble_gap_connect(BLE_OWN_ADDR_PUBLIC, &cmd.connect.addr,
                               30000, NULL, gap_event_handler, NULL);
                break;

            case CMD_READ_CHAR:
                ESP_LOGI(TAG, "Executing read command");
                ble_gattc_read(cmd.read.conn_handle, cmd.read.attr_handle,
                              on_read_complete, NULL);
                break;

            case CMD_WRITE_CHAR:
                ESP_LOGI(TAG, "Executing write command; len=%d", cmd.write.len);
                ble_gattc_write_flat(cmd.write.conn_handle,
                                    cmd.write.attr_handle,
                                    cmd.write.data, cmd.write.len,
                                    on_write_complete, NULL);
                break;

            default:
                ESP_LOGW(TAG, "Unknown command type: %d", cmd.type);
                break;
            }
        }
    }
}

// API to queue commands from other tasks
int ble_queue_connect(ble_addr_t *addr)
{
    ble_cmd_t cmd = {
        .type = CMD_CONNECT,
    };
    memcpy(&cmd.connect.addr, addr, sizeof(ble_addr_t));

    if (xQueueSend(cmd_queue, &cmd, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ESP_LOGE(TAG, "Failed to queue connect command");
        return -1;
    }
    return 0;
}

int ble_queue_write(uint16_t conn_handle, uint16_t attr_handle,
                    const uint8_t *data, uint16_t len)
{
    if (len > 512) {
        ESP_LOGE(TAG, "Data too large: %d", len);
        return -1;
    }

    ble_cmd_t cmd = {
        .type = CMD_WRITE_CHAR,
    };
    cmd.write.conn_handle = conn_handle;
    cmd.write.attr_handle = attr_handle;
    cmd.write.len = len;
    memcpy(cmd.write.data, data, len);

    if (xQueueSend(cmd_queue, &cmd, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ESP_LOGE(TAG, "Failed to queue write command");
        return -1;
    }
    return 0;
}
```

### Stack Usage Monitoring

```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#define TAG "STACK_MON"

// Monitor task stack usage
void monitor_stack_usage(void)
{
    TaskStatus_t *task_array;
    UBaseType_t task_count;
    UBaseType_t i;

    // Get task count
    task_count = uxTaskGetNumberOfTasks();

    // Allocate array for task status
    task_array = pvPortMalloc(task_count * sizeof(TaskStatus_t));
    if (task_array == NULL) {
        ESP_LOGE(TAG, "Failed to allocate task array");
        return;
    }

    // Get task status
    task_count = uxTaskGetSystemState(task_array, task_count, NULL);

    ESP_LOGI(TAG, "=== Task Stack Usage ===");
    ESP_LOGI(TAG, "%-20s Priority  Stack(HWM)", "Task Name");
    ESP_LOGI(TAG, "----------------------------------------");

    for (i = 0; i < task_count; i++) {
        UBaseType_t stack_hwm = task_array[i].usStackHighWaterMark;
        ESP_LOGI(TAG, "%-20s %8d  %8d",
                 task_array[i].pcTaskName,
                 task_array[i].uxCurrentPriority,
                 stack_hwm * sizeof(StackType_t));

        // Warn if less than 512 bytes remaining
        if (stack_hwm * sizeof(StackType_t) < 512) {
            ESP_LOGW(TAG, "  ^ LOW STACK WARNING!");
        }
    }

    vPortFree(task_array);
}

// Periodic monitoring task
void stack_monitor_task(void *param)
{
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(10000)); // Every 10 seconds
        monitor_stack_usage();
    }
}

// Start monitoring
void start_stack_monitoring(void)
{
    xTaskCreate(stack_monitor_task, "stack_mon", 3072, NULL, 1, NULL);
}
```

## Code References

### Primary References

1. **BLE SPP Client Main**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c`
   - Complete example of task creation, queue-based UART handling, and BLE integration
   - Lines 23, 391-443, 462: Queue declaration, host task, UART task creation
   - Lines 268-370: Comprehensive GAP event handling

2. **BLE Central Main**: `ESP-IDF examples/bluetooth/nimble/blecent/main/main.c`
   - Host task setup and initialization patterns
   - Lines 1000-1007: Host task function
   - Lines 709-976: Extensive GAP event handling with multiple event types
   - Lines 1046-1102: Application main setup

3. **BLE SPP Client README**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/README.md`
   - Architecture overview and event processing explanation
   - Queue and task descriptions

### Task Creation Examples

- **UART Tasks (Priority 8, Stack 4096)**:
  - `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:462`
  - `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_server/main/main.c:408`

- **BLE L2CAP Tasks (Priority 10, Stack 4096)**:
  - `ESP-IDF examples/bluetooth/nimble/ble_l2cap_coc/coc_blecent/main/main.c:571`

- **Throughput Tasks (Priority 10, Stack 4096)**:
  - `ESP-IDF examples/bluetooth/nimble/throughput_app/blecent_throughput/main/main.c:430`
  - `ESP-IDF examples/bluetooth/nimble/throughput_app/bleprph_throughput/main/main.c:510`

- **Console/CLI Tasks (Priority 3, Stack 4096)**:
  - `ESP-IDF examples/bluetooth/nimble/common/nimble_peripheral_utils/scli.c:137`

- **HCI UART RX Task (Priority 12, Stack 2048)**:
  - `ESP-IDF examples/bluetooth/nimble/bleprph_host_only/main/uart_driver.c:235`

### Queue Examples

- **Queue Declaration**:
  - `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:23`
  - `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_server/main/main.c:23`

- **UART Queue Creation and Usage**:
  - `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:444-463`
  - `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:399-443`

### NimBLE Port Initialization

All examples follow this pattern for NimBLE initialization. See any of these files:
- `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:507`
- `ESP-IDF examples/bluetooth/nimble/blecent/main/main.c:1089`
- `ESP-IDF examples/bluetooth/nimble/bleprph/main/main.c:616`
- And many more (see grep results for complete list)

### Event Callback Patterns

- **Service Discovery Callback**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:97-121`
- **GAP Event Handler**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:268-370`
- **Sync/Reset Callbacks**: `ESP-IDF examples/bluetooth/nimble/ble_spp/spp_client/main/main.c:372-389`
- **GATT Read/Write Callbacks**: `ESP-IDF examples/bluetooth/nimble/blecent/main/main.c:84-407`

---

## Summary

This guide provides a comprehensive overview of BLE task architecture and threading best practices for ESP-IDF with NimBLE. Key takeaways:

1. **Separate BLE and Application Tasks**: NimBLE runs in its own task; create application tasks for heavy processing
2. **Use Queues for Communication**: FreeRTOS queues provide thread-safe inter-task communication
3. **Keep Callbacks Fast**: BLE event callbacks run in NimBLE host task - defer heavy work to application tasks
4. **Protect Shared State**: Use mutexes to protect state accessed from multiple tasks
5. **Choose Priorities Wisely**: BLE tasks typically priority 8-12, UI/console tasks 3-5, background 1-3
6. **Allocate Sufficient Stack**: Start with 4096 bytes for BLE tasks, monitor and adjust as needed
7. **Handle mbufs Correctly**: Always copy data from mbufs before callbacks return
8. **Wait for Stack Ready**: Only call BLE APIs after the sync callback

Following these patterns will lead to robust, reliable BLE applications on ESP-IDF.
