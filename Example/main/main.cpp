#include <stdio.h>
#include <iostream>

#include "esp_log.h"
#include "esp_err.h"
#include "esp_event.h"
#include "nvs_flash.h"

#include "HTTPRequest.hpp"

/* SSL CERTIFICATE */
extern const char howsmyssl_cert_start[] asm("_binary_howsmyssl_com_chain_pem_start");
const std::string howsmyssl_cert = std::string(howsmyssl_cert_start);

extern "C" void app_main(void)
{
    const char* log_tag = "app_main";

    // Initialize storage
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize the esp network interface
    ESP_ERROR_CHECK(esp_netif_init());

    // Initialize default esp event loop
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /*
        INIT AND CONNECT WIFI CODE HERE
    */

    // Add SSL certificate(s)
    HTTPRequest::add_ssl_cert("howsmyssl.com", howsmyssl_cert);

    {   /* Example 1*/
        // Note: The only required member is the URL.
        //       Other members set for demonstration purposes.
        HTTPRequestConfig req_config {
            .url = "https://www.howsmyssl.com/",
            .method = http_method::GET,
            .headers = {
                .accept = "text/html",
                .other_headers = {
                    {"Example-Header", "Example_value"}
                }
            }
        };

        HTTPRequest req(req_config);
        esp_err_t req_result = req.send_and_wait_for_response();
        if(req_result != ESP_OK){
            ESP_LOGE(log_tag, "Failed request 1!");
            return;
        }

        std::cout << "Response 1: \n" << req.get_response() << std::endl;
    }

    {   /* Example 2*/
        HTTPRequest req("https://www.howsmyssl.com");
        esp_err_t req_result = req.send_and_wait_for_response();
        if(req_result != ESP_OK){
            ESP_LOGE(log_tag, "Failed request 2!");
            return;
        }

        std::cout << "Response 2: \n" << req.get_response() << std::endl;
    }

    {   /* Example 3*/
        HTTPRequest req({
            .url = "https://www.howsmyssl.com/",
            .method = http_method::GET,
            .headers = {
                .accept = "text/html",
                .other_headers = {
                    {"Example-Header", "example_value"}
                }
            }
        });

        esp_err_t req_result = req.send_and_wait_for_response();
        if(req_result != ESP_OK){
            ESP_LOGE(log_tag, "Failed request 3!");
            return;
        }

        std::cout << "Response 3: \n" << req.get_response() << std::endl;
    }
}