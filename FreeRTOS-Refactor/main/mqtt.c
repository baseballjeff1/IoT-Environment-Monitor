#include "mqtt.h"
#include "secrets.h"
#include "bme280.h"

static const char *TAG = "MQTT";

// Reference the embedded certificate symbols
extern const uint8_t AmazonRootCA1_pem_start[] asm("_binary_AmazonRootCA1_pem_start");
extern const uint8_t Device_Certificate_crt_start[] asm("_binary_Device_Certificate_crt_start");
extern const uint8_t Private_Key_key_start[] asm("_binary_Private_Key_key_start");

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;

    switch ((esp_mqtt_event_id_t)event_id) {

    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "Connected to AWS IoT Core");
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "Disconnected from AWS IoT Core");
        break;

    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "Message published, msg_id=%d", event->msg_id);
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "Subscription acknowledged, msg_id=%d",
                 event->msg_id);
        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "Received MQTT data");
        printf("TOPIC=%.*s\n", event->topic_len, event->topic);
        printf("DATA=%.*s\n", event->data_len, event->data);
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT_EVENT_ERROR");

        if (event->error_handle != NULL) {
            ESP_LOGE(TAG, "Error type: %d",
                     event->error_handle->error_type);

            if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
                ESP_LOGE(TAG, "TLS error: 0x%x",
                         event->error_handle->esp_tls_last_esp_err);
                ESP_LOGE(TAG, "Socket errno: %d",
                         event->error_handle->esp_transport_sock_errno);
            }
        }
        break;

    default:
        ESP_LOGI(TAG, "Other event id: %" PRIi32, event_id);
        break;
    }
}

esp_err_t mqtt_app_start(esp_mqtt_client_handle_t *client)
{
    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker = {
            .address.uri = "mqtts://" AWS_IOT_ENDPOINT ":8883",
            .verification.certificate = (const char *)AmazonRootCA1_pem_start,
        },
        .credentials = {
            .client_id = THING_NAME, // IoT device name
            .authentication = {
                .certificate = (const char *)Device_Certificate_crt_start,
                .key = (const char *)Private_Key_key_start,
            },
        },
    };

    ESP_LOGI(TAG, "[APP] Free memory: %" PRIu32 " bytes", esp_get_free_heap_size());
    *client = esp_mqtt_client_init(&mqtt_cfg);
    /* The last argument may be used to pass data to the event handler, in this example mqtt_event_handler */
    esp_mqtt_client_register_event(*client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(*client);
    
    return ESP_OK;
}
