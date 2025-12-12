#pragma once
#include <stdint.h>
#include <utility>
#include <vector>
#include <string>

#include "esp_err.h"
#include "esp_log.h"
#include "esp_http_client.h"


/* REQUEST METHOD*/
/// @brief The method used with the request.
enum http_method{
    GET = HTTP_METHOD_GET,    
    POST = HTTP_METHOD_POST,     
    PUT = HTTP_METHOD_PUT,     
    PATCH = HTTP_METHOD_PATCH,     
    DELETE = HTTP_METHOD_DELETE,
    HEAD = HTTP_METHOD_HEAD, 
};

/* HEADERS */
/// @brief A struct holding the headers of an HTTP(S) request.
///        Headers with a default value are members (like user_agent and accept).
///        The rest of the headers can be declared in the member: other_headers.
struct HTTPHeaders {
    std::string user_agent = "esp-idf/1.0 esp32"; 
    std::string accept = "*/*"; 
    std::vector<std::pair<std::string, std::string>> other_headers = {}; // Example: { {"Accept-Encoding", "deflate, gzip"}, {"Accept-Language", "en-US,en;q=0.5"} }
};

/* REQUEST */

/// @brief A struct holding the information needed to make a HTTP(S) request.
struct HTTPRequestConfig {
    std::string url = ""; // Full URL (including protocol)
    http_method method = http_method::GET;
    HTTPHeaders headers;
    std::string body = "";

    /// @brief Set all relevant info from this struct to the handler (e.g. url, method, headers, body).
    /// @param handle 
    /// @return 
    esp_err_t set_http_client(esp_http_client_handle_t& handle){
        const char* log_tag = "HTTPRequestConfig";

        /* URL AND METHOD */
        esp_http_client_set_url(handle, url.c_str());
        esp_http_client_set_method(handle, (esp_http_client_method_t) method);

        /* HEADERS */
        // Known header members
        { // User-Agent
            esp_err_t ret;
            ret = esp_http_client_set_header(handle, "User-Agent", headers.user_agent.c_str());
            if(ret != ESP_OK){
                ESP_LOGE(log_tag, "Error(%d): Failed to set User-Agent header to %s", ret, headers.user_agent.c_str());
                return ret;
            }
        }

        { // Accept
            esp_err_t ret;
            ret = esp_http_client_set_header(handle, "Accept", headers.accept.c_str());
            if(ret != ESP_OK){
                ESP_LOGE(log_tag, "Error(%d): Failed to set Accept header to %s", ret, headers.user_agent.c_str());
                return ret;
            }
        }

        // Rest of headers
        for(std::pair<std::string, std::string> header : headers.other_headers){
            esp_err_t ret;
            ret = esp_http_client_set_header(handle, header.first.c_str(), header.second.c_str());
            if(ret != ESP_OK){
                ESP_LOGE(log_tag, "Error(%d): Failed to set %s to %s", ret, header.first.c_str(), header.second.c_str());
                return ret;
            }
            
        }

        /* BODY */
        {
            esp_err_t ret;
            ret = esp_http_client_set_post_field(handle, body.c_str(), body.length());
            if(ret != ESP_OK){
                ESP_LOGE(log_tag, "Error (%d): Failed to set body", ret);
                ESP_LOGE(log_tag, "Body: %s", body.c_str());
                return ret;
            }
        }

        return ESP_OK;
    }
};





