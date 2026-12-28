#include "wifi.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "lwip/ip6_addr.h"
#include "lwip/nd6.h"
#include "lwip/netif.h"
#include "lwip/opt.h"
#include "lwip/priv/nd6_priv.h"
#include "sdkconfig.h"

#define WIFI_LINK_UP_BIT BIT0
#define IPV4_READY_BIT BIT1
#define IPV6_READY_BIT BIT2

#if defined(CONFIG_USE_DHCP) && CONFIG_USE_DHCP
#define USE_DHCP_ENABLED 1
#else
#define USE_DHCP_ENABLED 0
#endif

#if defined(CONFIG_LWIP_IPV6) && CONFIG_LWIP_IPV6
#define IPV6_ENABLED 1
#else
#define IPV6_ENABLED 0
#endif

#if IPV6_ENABLED
extern void *esp_netif_get_netif_impl(esp_netif_t *esp_netif);
#endif

static const char *TAG = "wifi";
static EventGroupHandle_t s_wifi_events;
static esp_netif_inherent_config_t s_sta_config;

#if IPV6_ENABLED
static bool ipv6_is_usable(const esp_ip6_addr_t *address) {
    esp_ip6_addr_type_t type = esp_netif_ip6_get_addr_type(address);
    return type == ESP_IP6_ADDR_IS_GLOBAL || type == ESP_IP6_ADDR_IS_UNIQUE_LOCAL;
}

static void format_ipv6(const esp_ip6_addr_t *address, char *out, size_t out_size) {
    snprintf(out, out_size, "%x:%x:%x:%x:%x:%x:%x:%x",
             (unsigned int)ESP_IP6_ADDR_BLOCK1(address),
             (unsigned int)ESP_IP6_ADDR_BLOCK2(address),
             (unsigned int)ESP_IP6_ADDR_BLOCK3(address),
             (unsigned int)ESP_IP6_ADDR_BLOCK4(address),
             (unsigned int)ESP_IP6_ADDR_BLOCK5(address),
             (unsigned int)ESP_IP6_ADDR_BLOCK6(address),
             (unsigned int)ESP_IP6_ADDR_BLOCK7(address),
             (unsigned int)ESP_IP6_ADDR_BLOCK8(address));
}
#endif

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_CONNECTED) {
        xEventGroupSetBits(s_wifi_events, WIFI_LINK_UP_BIT);
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(s_wifi_events, WIFI_LINK_UP_BIT | IPV4_READY_BIT | IPV6_READY_BIT);
        ESP_LOGW(TAG, "Wi-Fi disconnected, reconnecting");
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Got IPv4: " IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(s_wifi_events, IPV4_READY_BIT);
    }
#if IPV6_ENABLED
    else if (event_base == IP_EVENT && event_id == IP_EVENT_GOT_IP6) {
        ip_event_got_ip6_t *event = (ip_event_got_ip6_t *)event_data;
        if (ipv6_is_usable(&event->ip6_info.ip)) {
            char formatted[48] = {0};
            format_ipv6(&event->ip6_info.ip, formatted, sizeof(formatted));
            ESP_LOGI(TAG, "Got IPv6: %s", formatted);
            xEventGroupSetBits(s_wifi_events, IPV6_READY_BIT);
        }
    }
#endif
}

static esp_err_t configure_static_ipv4(esp_netif_t *netif) {
    esp_ip4_addr_t ip = {0};
    esp_ip4_addr_t netmask = {0};
    esp_ip4_addr_t gateway = {0};

    if (esp_netif_str_to_ip4(CONFIG_IPV4, &ip) != ESP_OK) {
        ESP_LOGE(TAG, "Invalid IPV4: %s", CONFIG_IPV4);
        return ESP_ERR_INVALID_ARG;
    }
    if (esp_netif_str_to_ip4(CONFIG_IPV4_NETMASK, &netmask) != ESP_OK) {
        ESP_LOGE(TAG, "Invalid IPV4_NETMASK: %s", CONFIG_IPV4_NETMASK);
        return ESP_ERR_INVALID_ARG;
    }
    if (CONFIG_IPV4_GATEWAY[0] != '\0' &&
        esp_netif_str_to_ip4(CONFIG_IPV4_GATEWAY, &gateway) != ESP_OK) {
        ESP_LOGE(TAG, "Invalid IPV4_GATEWAY: %s", CONFIG_IPV4_GATEWAY);
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = esp_netif_dhcpc_stop(netif);
    if (err != ESP_OK && err != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED &&
        err != ESP_ERR_ESP_NETIF_IF_NOT_READY) {
        ESP_LOGW(TAG, "Failed to stop DHCP client before static IPv4: %s",
                 esp_err_to_name(err));
    }

    esp_netif_ip_info_t ip_info = {
        .ip = ip,
        .netmask = netmask,
        .gw = gateway,
    };
    err = esp_netif_set_ip_info(netif, &ip_info);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set static IPv4: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "Static IPv4: %s netmask %s gateway %s", CONFIG_IPV4,
             CONFIG_IPV4_NETMASK,
             CONFIG_IPV4_GATEWAY[0] != '\0' ? CONFIG_IPV4_GATEWAY : "0.0.0.0");
    return ESP_OK;
}

#if IPV6_ENABLED
static esp_err_t configure_static_ipv6(esp_netif_t *netif) {
    esp_ip6_addr_t address = {0};
    if (esp_netif_str_to_ip6(CONFIG_IPV6, &address) != ESP_OK) {
        ESP_LOGE(TAG, "Invalid IPV6: %s", CONFIG_IPV6);
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t linklocal_err = esp_netif_create_ip6_linklocal(netif);
    if (linklocal_err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to create IPv6 link-local address: %s",
                 esp_err_to_name(linklocal_err));
    }

    esp_err_t err = esp_netif_add_ip6_address(netif, address, true);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add static IPv6 %s: %s", CONFIG_IPV6,
                 esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "Static IPv6: %s", CONFIG_IPV6);
    return ESP_OK;
}

static bool get_preferred_ipv6(esp_netif_t *netif, char *out, size_t out_size) {
    esp_ip6_addr_t addresses[LWIP_IPV6_NUM_ADDRESSES];
    int count = esp_netif_get_all_preferred_ip6(netif, addresses);
    for (int i = 0; i < count; i++) {
        if (ipv6_is_usable(&addresses[i])) {
            format_ipv6(&addresses[i], out, out_size);
            return true;
        }
    }
    return false;
}

typedef struct {
    esp_netif_t *esp_netif;
    esp_ip6_addr_t gateway;
} ipv6_gateway_context_t;

static esp_err_t add_static_ipv6_gateway_exec(void *context) {
    ipv6_gateway_context_t *args = (ipv6_gateway_context_t *)context;
    struct netif *netif = (struct netif *)esp_netif_get_netif_impl(args->esp_netif);
    if (netif == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    ip6_addr_t router_addr;
    memset(&router_addr, 0, sizeof(router_addr));
    for (int i = 0; i < 4; i++) {
        router_addr.addr[i] = args->gateway.addr[i];
    }
    ip6_addr_assign_zone(&router_addr, IP6_UNICAST, netif);
    if (ip6_addr_isany(&router_addr)) {
        return ESP_ERR_INVALID_ARG;
    }

    s8_t neighbor_index = -1;
    s8_t free_neighbor_index = -1;
    for (s8_t i = 0; i < LWIP_ND6_NUM_NEIGHBORS; i++) {
        if (neighbor_cache[i].state != ND6_NO_ENTRY) {
            if (neighbor_cache[i].netif == netif &&
                ip6_addr_cmp(&neighbor_cache[i].next_hop_address, &router_addr)) {
                neighbor_index = i;
                break;
            }
        } else if (free_neighbor_index < 0) {
            free_neighbor_index = i;
        }
    }

    if (neighbor_index < 0) {
        if (free_neighbor_index < 0) {
            return ESP_ERR_NO_MEM;
        }
        neighbor_index = free_neighbor_index;
        memset(&neighbor_cache[neighbor_index], 0,
               sizeof(neighbor_cache[neighbor_index]));
        ip6_addr_set(&neighbor_cache[neighbor_index].next_hop_address, &router_addr);
        neighbor_cache[neighbor_index].netif = netif;
        neighbor_cache[neighbor_index].state = ND6_INCOMPLETE;
        neighbor_cache[neighbor_index].counter.probes_sent = 0;
    }
    neighbor_cache[neighbor_index].isrouter = 1;

    s8_t router_index = -1;
    s8_t free_router_index = -1;
    for (s8_t i = 0; i < LWIP_ND6_NUM_ROUTERS; i++) {
        if (default_router_list[i].neighbor_entry == &neighbor_cache[neighbor_index]) {
            router_index = i;
            break;
        }
        if (default_router_list[i].neighbor_entry == NULL && free_router_index < 0) {
            free_router_index = i;
        }
    }

    if (router_index < 0) {
        if (free_router_index < 0) {
            neighbor_cache[neighbor_index].isrouter = 0;
            return ESP_ERR_NO_MEM;
        }
        router_index = free_router_index;
        default_router_list[router_index].neighbor_entry =
            &neighbor_cache[neighbor_index];
        default_router_list[router_index].flags = 0;
    }
    default_router_list[router_index].invalidation_timer = UINT32_MAX;
    nd6_clear_destination_cache();
    return ESP_OK;
}

static esp_err_t configure_static_ipv6_gateway(esp_netif_t *netif) {
    esp_ip6_addr_t gateway = {0};
    if (esp_netif_str_to_ip6(CONFIG_IPV6_GATEWAY, &gateway) != ESP_OK) {
        ESP_LOGE(TAG, "Invalid IPV6_GATEWAY: %s", CONFIG_IPV6_GATEWAY);
        return ESP_ERR_INVALID_ARG;
    }

    ipv6_gateway_context_t context = {
        .esp_netif = netif,
        .gateway = gateway,
    };
    esp_err_t err = esp_netif_tcpip_exec(add_static_ipv6_gateway_exec, &context);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add static IPv6 gateway %s: %s",
                 CONFIG_IPV6_GATEWAY, esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "Static IPv6 gateway: %s", CONFIG_IPV6_GATEWAY);
    return ESP_OK;
}
#endif

esp_err_t wifi_connect_and_wait(const char *primary_node_ipv4,
                                const char *primary_node_ipv6,
                                network_addresses_t *addresses) {
    if (addresses == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    memset(addresses, 0, sizeof(*addresses));

    if (CONFIG_WIFI_SSID[0] == '\0') {
        ESP_LOGE(TAG, "WIFI_SSID is empty; configure it with menuconfig");
        return ESP_ERR_INVALID_STATE;
    }

    const bool need_ipv4 = primary_node_ipv4 != NULL && primary_node_ipv4[0] != '\0';
    const bool need_ipv6 = primary_node_ipv6 != NULL && primary_node_ipv6[0] != '\0';
    if (!need_ipv4 && !need_ipv6) {
        ESP_LOGE(TAG, "No primary Node address is configured");
        return ESP_ERR_INVALID_STATE;
    }

    const bool static_ipv4 = CONFIG_IPV4[0] != '\0';
    const bool static_ipv6 = CONFIG_IPV6[0] != '\0';
    const bool dhcpv4_enabled = USE_DHCP_ENABLED && !static_ipv4;
    const bool ra_enabled = USE_DHCP_ENABLED && !static_ipv6;

#if !IPV6_ENABLED
    if (need_ipv6 || static_ipv6) {
        ESP_LOGE(TAG, "IPv6 is not enabled in the lwIP configuration");
        return ESP_ERR_NOT_SUPPORTED;
    }
#endif

    if (need_ipv4 && !static_ipv4 && !dhcpv4_enabled) {
        ESP_LOGE(TAG, "IPv4 primary Node is configured but DHCP is disabled and IPV4 is empty");
        return ESP_ERR_INVALID_STATE;
    }
    if (need_ipv6 && !static_ipv6 && !ra_enabled) {
        ESP_LOGE(TAG, "IPv6 primary Node is configured but RA is disabled and IPV6 is empty");
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = esp_netif_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_netif_init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "esp_event_loop_create_default failed: %s", esp_err_to_name(err));
        return err;
    }

    s_sta_config = _g_esp_netif_inherent_sta_config;
    if (dhcpv4_enabled) {
        s_sta_config.flags = (esp_netif_flags_t)(s_sta_config.flags | ESP_NETIF_DHCP_CLIENT);
    } else {
        s_sta_config.flags = (esp_netif_flags_t)(s_sta_config.flags & ~ESP_NETIF_DHCP_CLIENT);
    }
    if (ra_enabled) {
        s_sta_config.flags = (esp_netif_flags_t)(
            s_sta_config.flags | ESP_NETIF_FLAG_IPV6_AUTOCONFIG_ENABLED);
    } else {
        s_sta_config.flags = (esp_netif_flags_t)(
            s_sta_config.flags & ~ESP_NETIF_FLAG_IPV6_AUTOCONFIG_ENABLED);
    }

    esp_netif_config_t netif_config = ESP_NETIF_DEFAULT_WIFI_STA();
    netif_config.base = &s_sta_config;
    esp_netif_t *sta_netif = esp_netif_new(&netif_config);
    if (sta_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create Wi-Fi station netif");
        return ESP_FAIL;
    }

    err = esp_netif_attach_wifi_station(sta_netif);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to attach Wi-Fi station netif: %s", esp_err_to_name(err));
        esp_netif_destroy(sta_netif);
        return err;
    }

    err = esp_wifi_set_default_wifi_sta_handlers();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register default Wi-Fi handlers: %s", esp_err_to_name(err));
        return err;
    }

    s_wifi_events = xEventGroupCreate();
    if (s_wifi_events == NULL) {
        return ESP_ERR_NO_MEM;
    }

    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    err = esp_wifi_init(&init_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL);
    if (err != ESP_OK) {
        return err;
    }
    err = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL);
    if (err != ESP_OK) {
        return err;
    }
#if IPV6_ENABLED
    err = esp_event_handler_register(IP_EVENT, IP_EVENT_GOT_IP6, wifi_event_handler, NULL);
    if (err != ESP_OK) {
        return err;
    }
#endif

    wifi_config_t wifi_config = {0};
    snprintf((char *)wifi_config.sta.ssid, sizeof(wifi_config.sta.ssid), "%s", CONFIG_WIFI_SSID);
    snprintf((char *)wifi_config.sta.password, sizeof(wifi_config.sta.password), "%s",
             CONFIG_WIFI_PASSWORD);
    if (CONFIG_WIFI_PASSWORD[0] == '\0') {
        wifi_config.sta.threshold.authmode = WIFI_AUTH_OPEN;
    } else {
        wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    }

    err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err != ESP_OK) {
        return err;
    }
    err = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    if (err != ESP_OK) {
        return err;
    }
    err = esp_wifi_start();
    if (err != ESP_OK) {
        return err;
    }

    ESP_LOGI(TAG, "Connecting to Wi-Fi SSID: %s", CONFIG_WIFI_SSID);
    xEventGroupWaitBits(s_wifi_events, WIFI_LINK_UP_BIT, pdFALSE, pdTRUE, portMAX_DELAY);

    bool have_ipv4 = false;
    bool have_ipv6 = false;

    if (static_ipv4) {
        err = configure_static_ipv4(sta_netif);
        if (err != ESP_OK) {
            return err;
        }
        have_ipv4 = true;
        xEventGroupSetBits(s_wifi_events, IPV4_READY_BIT);
    }

#if IPV6_ENABLED
    if (static_ipv6) {
        err = configure_static_ipv6(sta_netif);
        if (err != ESP_OK) {
            return err;
        }
        have_ipv6 = true;
        xEventGroupSetBits(s_wifi_events, IPV6_READY_BIT);
    }
    if (CONFIG_IPV6_GATEWAY[0] != '\0') {
        err = configure_static_ipv6_gateway(sta_netif);
        if (err != ESP_OK) {
            return err;
        }
    }
#endif

    EventBits_t wait_bits = 0;
    if (need_ipv4 && !have_ipv4) {
        wait_bits |= IPV4_READY_BIT;
    }
    if (need_ipv6 && !have_ipv6) {
        wait_bits |= IPV6_READY_BIT;
    }
    if (wait_bits != 0) {
        xEventGroupWaitBits(s_wifi_events, wait_bits, pdFALSE, pdFALSE, portMAX_DELAY);
    }

    esp_netif_ip_info_t ip_info = {0};
    if (esp_netif_get_ip_info(sta_netif, &ip_info) == ESP_OK && ip_info.ip.addr != 0) {
        snprintf(addresses->ipv4, sizeof(addresses->ipv4), IPSTR, IP2STR(&ip_info.ip));
    }

#if IPV6_ENABLED
    if (static_ipv6) {
        snprintf(addresses->ipv6, sizeof(addresses->ipv6), "%s", CONFIG_IPV6);
    } else {
        get_preferred_ipv6(sta_netif, addresses->ipv6, sizeof(addresses->ipv6));
    }
#endif

    if (addresses->ipv4[0] == '\0' && addresses->ipv6[0] == '\0') {
        ESP_LOGE(TAG, "No usable IPv4 or IPv6 address is configured");
        return ESP_ERR_INVALID_STATE;
    }

    if (addresses->ipv4[0] != '\0') {
        ESP_LOGI(TAG, "Device IPv4: %s", addresses->ipv4);
    }
    if (addresses->ipv6[0] != '\0') {
        ESP_LOGI(TAG, "Device IPv6: %s", addresses->ipv6);
    }
    return ESP_OK;
}
