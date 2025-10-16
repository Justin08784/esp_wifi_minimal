/*
 * SPDX-FileCopyrightText: 2006-2016 ARM Limited
 * SPDX-FileCopyrightText: 2015-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_wifi.h"
#include "esp_eap_client.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_netif.h"

const char *ca_cert_pem =
    "-----BEGIN CERTIFICATE-----\n"
    "...\n"
    "-----END CERTIFICATE-----";

struct {
    wifi_init_config_t  wifi_cfg;
    wifi_config_t       cfg;
    EventGroupHandle_t  sta_event_group;
    uint16_t            conn_attempts;
    uint16_t            max_conn_attempts;
} g;

void dummy_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    ESP_LOGI("CLIENT", "Unhandled event: %s, ID: %d", event_base, event_id);
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());

    // initialize
    printf(">> init\n");
    memset(&g, 0, sizeof(g));

    ESP_ERROR_CHECK(esp_netif_init());
    g.sta_event_group = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    assert(esp_netif_create_default_wifi_sta());

    wifi_init_config_t wifi_cfg = WIFI_INIT_CONFIG_DEFAULT();
    g.wifi_cfg = wifi_cfg;
    ESP_ERROR_CHECK(esp_wifi_init(&g.wifi_cfg));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, dummy_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID, dummy_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    printf(">> init shit\n");
    g.conn_attempts = 0;
    g.max_conn_attempts = 5;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    // connect
    printf(">> conn\n");

    char *ssid = "eduroam";
    char *outer= "anon@email.edu";
    char *user = "user@email.edu";
    char *pwd =  "password";

    wifi_config_t cfg = {0};
    strncpy((char *)cfg.sta.ssid, ssid, strlen(ssid)+1);
    esp_wifi_set_config(WIFI_IF_STA, &cfg);

    ESP_ERROR_CHECK(esp_eap_client_set_identity((uint8_t *)outer, strlen(outer)));
    ESP_ERROR_CHECK(esp_eap_client_set_username((uint8_t *)user, strlen(user)));
    ESP_ERROR_CHECK(esp_eap_client_set_password((uint8_t *)pwd,  strlen(pwd)));
    ESP_ERROR_CHECK(esp_eap_client_set_ca_cert((const unsigned char*)ca_cert_pem, strlen(ca_cert_pem)));

    ESP_ERROR_CHECK(esp_eap_client_set_eap_methods(ESP_EAP_TYPE_PEAP));
    ESP_ERROR_CHECK(esp_wifi_sta_enterprise_enable());
    ESP_ERROR_CHECK(esp_wifi_start());

    for (;;)
        vTaskDelay(2000/portTICK_PERIOD_MS);

}

