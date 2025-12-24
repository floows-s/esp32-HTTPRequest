
/*
    Created-by: Floris Vrij (floows-s)
    Purpose: Source code for the HTTPRequest class.
             A class that makes it easy to execute HTTP(s) request with the ESP-IDF.
*/

#include "HTTPRequest.hpp"

/* CONSTRUCTOR / DESTRUCTOR */
HTTPRequest::HTTPRequest(HTTPRequestConfig config) : m_config(config) {}
HTTPRequest::HTTPRequest(std::string url){
    m_config = {
        .url = url,
        .method = http_method::GET
    };
}

HTTPRequest::~HTTPRequest() {
    if(m_http_client != NULL){
        esp_http_client_cleanup(m_http_client);
        m_http_client = NULL;
    }
}

/* METHODS */
esp_err_t HTTPRequest::send_and_wait_for_response(){
    m_response.clear();

    /* CREATE HTTP_CLIENT*/
    if(m_http_client == NULL){
        esp_err_t result = create_http_client(m_http_client);
        if(result != ESP_OK){
            ESP_LOGE(m_log_tag, "Error: Failed to create esp_http_client");

            // Clean up
            esp_http_client_cleanup(m_http_client);
            m_http_client = NULL;

            return ESP_FAIL;
        }
    }
    
    // Fill http client with the config data
    m_config.set_http_client(m_http_client);

    /* PERFORM HTTP_CLIENT */
    // esp_http_client_perform() is blocking until the request is done
    esp_err_t perform_result = esp_http_client_perform(m_http_client);
    if(perform_result != ESP_OK){
        ESP_LOGE(m_log_tag, "Error(%s): Failed to perform http client", esp_err_to_name(perform_result));

        // Clear response -> there could have been added incomplete data
        m_response.clear();
    }

    /* CLEAN UP */
    esp_http_client_cleanup(m_http_client);
    m_http_client = NULL;

    return perform_result;
}

esp_err_t HTTPRequest::create_http_client(esp_http_client_handle_t& handle){
    /* CONFIG */
    esp_http_client_config_t config = {
        // Note: It is required to set a URL or host & path in the client config.
        //       This will also be set in the (HTTPRequestConfig) set_http_client method.
        .url = m_config.url.c_str(), 
        .timeout_ms = TIMEOUT_MS,
        .event_handler = http_event_handler,
        .user_data = this // Pass 'this' so it can be used in the http_event_handler
    };

    /* SSL CERTIFICATE */
    if(is_https_url(m_config.url)){
        const std::string& result = get_ssl_cert(m_config.url);

        // Check for any error
        if(result.empty()){
            ESP_LOGE(m_log_tag, "Error: Failed to get a SSL certificate for %s", m_config.url.c_str());
            return ESP_FAIL;
        }

        config.cert_pem = get_ssl_cert(m_config.url).c_str();
    }

    /* INIT */
    handle = esp_http_client_init(&config);

    // Check for NULL
    if(handle == NULL){
        ESP_LOGE(m_log_tag, "Error: esp_http_client_init returned NULL");
        return ESP_FAIL;
    }

    return ESP_OK;
}

/* STATIC METHODS */
bool HTTPRequest::is_https_url(const std::string& url){
    return url.starts_with("https://");
}

std::string HTTPRequest::extract_host_from_url(const std::string& url){
    static const std::string empty_string = "";
    
    /*
        Regex explanation
        Capture host or ip-adress from URL.
        Examples: 
                - http://example.com -> example.com
                - https://www.example.com/test -> example.com
                - https://example.com/test -> example.com
                - https://example.com -> example.com
                - https://192.168.3/test -> 192.168.3
    */

    const std::regex rgx("^(?:http(?:s)?:\/\/)?(?:www\.)?([a-zA-Z0-9.-]+)");
    std::smatch match;
    if(!std::regex_search(url, match, rgx)){
        ESP_LOGE(m_log_tag, "Error: Couldnt extract host from given URL");
        ESP_LOGE(m_log_tag, "Given URL: %s", url.c_str());
        return empty_string;
    }

    // Return first result (There should only be one...)
    return match[1];
}

const std::string& HTTPRequest::get_ssl_cert(const std::string& url){
    static const std::string empty_string = "";

    // Give tip about HTTP url
    if(!is_https_url(url)){
        ESP_LOGW(m_log_tag, "Tip: The given URL uses the HTTP protocol which doesnt require a SSL certificate.");
    }

    // Extract host from URL
    const std::string host = extract_host_from_url(url);
    if(host.empty()){
        ESP_LOGE(m_log_tag, "Error: Failed to get SSl certificate. Extracted host from URL is an empty string.");
        ESP_LOGE(m_log_tag, "Given URL: %s", url.c_str());
        return empty_string;
    }

    // Look up entry in ssl_certs map
    const auto cert_it = s_ssl_certs.find(host);

    // Check if there is a entry found
    if(cert_it == s_ssl_certs.end()){
        ESP_LOGW(m_log_tag, "Warning: No SSL certificate entry found for %s", host.c_str());
        return empty_string;
    }

    const std::string& ssl_cert = cert_it->second;
    
    // Check if cert is empty
    if(ssl_cert.empty()){
        ESP_LOGE(m_log_tag, "Error: The found SSL certificate for %s is empty", host.c_str());
        return empty_string; 
    }

    return ssl_cert;
}

void HTTPRequest::add_ssl_cert(std::string host, const std::string& cert) {
    // Sanitize input
    // When host = "https://www.example.com" -> "example.com"
    // Or   host = "www.example.com"         -> "example.com" 
    host = extract_host_from_url(host);

    // Add SSL cert
    s_ssl_certs.insert({host, cert});
}

esp_err_t HTTPRequest::http_event_handler(esp_http_client_event_t *evt){
    HTTPRequest* self = static_cast<HTTPRequest*>(evt->user_data);

    if(self == NULL){
        ESP_LOGE(m_log_tag, "Error: *self is NULL in HTTPRequest::http_event_handler.");
        ESP_LOGE(m_log_tag, "Maybe you forgot to pass 'this' to .user_data in the http client config?");
        return ESP_FAIL;
    }

    if(evt->event_id == HTTP_EVENT_ON_DATA){
        // Append incomming data to the response 
        self->m_response.append((char*)evt->data, (size_t)evt->data_len);
    }

    return ESP_OK;
}