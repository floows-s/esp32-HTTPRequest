/*
    Created-by: Floris Vrij (floows-s)
    Purpose: A class that makes it easy to perform HTTP(s) request with the ESP-IDF.
*/

#pragma once
#include <map>
#include <regex>

#include "HTTPRequestConfig.hpp"

#include "esp_err.h"
#include "esp_http_client.h"

/// Easily perform HTTP(s) request
class HTTPRequest {
public:
    /* CONSTRUCTOR / DESTRUCTOR */
    HTTPRequest(HTTPRequestConfig config);

    /// @brief GET request to URL
    /// @param url 
    HTTPRequest(std::string url);

    ~HTTPRequest();
    
    /* METHODS */
    /// @brief Send request and block until getting a response or error/timeout.
    esp_err_t send_and_wait_for_response();
    static bool is_https_url(const std::string& url);
    static std::string extract_host_from_url(const std::string& url);

    /* GETTERS AND SETTERS */
    std::string get_response() const { return m_response; }
    HTTPRequestConfig get_config() const { return m_config; }
    
    /// @brief Gets a SSL certificate based on the url. 
    ///        Note: The certificates are stored in a static member.
    ///              That means you only need to add it once and it will be available for all HTTPRequest(s).
    /// @param url 
    /// @return The SSL certifcate - empty string when there has been an error
    static const std::string& get_ssl_cert(const std::string& url);

    /// @brief Adds a SSL certificate.
    ///        Note: The certificates are stored in a static member.
    ///              That means you only need to add it once and it will be available for all HTTPRequest(s).
    /// @param host 
    /// @param cert 
    static void add_ssl_cert(std::string host, const std::string& cert);

    /* MEMBERS */
    static const int TIMEOUT_MS = 5000; // Connection timeout

private:
    /* METHODS */
    esp_err_t create_http_client(esp_http_client_handle_t& handle);
    static esp_err_t http_event_handler(esp_http_client_event_t *evt);

    /* MEMBERS */
    static inline const char* m_log_tag = "HTTPRequest"; // Note: i declare this as a char* so i dont have to .c_str() everytime i want to use it
    HTTPRequestConfig m_config;
    esp_http_client_handle_t m_http_client = NULL;
    std::string m_response = ""; 

    /// @brief A map holding the SSL certificates needed to do a HTTPS request.
    ///        Example: {"example.com", "-----BEGIN CERTIFI"(etc.)}.
    ///        Note: this is a static member.
    static inline std::map<std::string, const std::string&> s_ssl_certs; 
};