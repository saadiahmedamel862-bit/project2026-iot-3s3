
#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ============== WiFi Configuration ==============
// ⚠️ CHANGE THESE TO YOUR WIFI CREDENTIALS!
const char* ssid = "Freebox-56244B";         // <-- Change this!
const char* password = "vivos89-adhortemur9-desumi-commisces45";  // <-- Change this!

// ============== Pin Definitions ==============
#define LED_PIN 21  // Built-in LED on XIAO ESP32S3

// ============== Camera Pin Definitions for XIAO ESP32S3 Sense ==============
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     10
#define SIOD_GPIO_NUM     40
#define SIOC_GPIO_NUM     39

#define Y9_GPIO_NUM       48
#define Y8_GPIO_NUM       11
#define Y7_GPIO_NUM       12
#define Y6_GPIO_NUM       14
#define Y5_GPIO_NUM       16
#define Y4_GPIO_NUM       18
#define Y3_GPIO_NUM       17
#define Y2_GPIO_NUM       15
#define VSYNC_GPIO_NUM    38
#define HREF_GPIO_NUM     47
#define PCLK_GPIO_NUM     13

// ============== Global Variables ==============
bool ledState = false;
httpd_handle_t stream_httpd = NULL;
httpd_handle_t camera_httpd = NULL;

// ============== MIME Types ==============
#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

// ============== Camera Initialization ==============
void initCamera() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.frame_size = FRAMESIZE_QVGA;  // 320x240 for smooth streaming
    config.pixel_format = PIXFORMAT_JPEG;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.jpeg_quality = 12;  // 0-63, lower = higher quality
    config.fb_count = 2;

    // Check for PSRAM
    if(psramFound()){
        config.jpeg_quality = 10;
        config.fb_count = 2;
        config.grab_mode = CAMERA_GRAB_LATEST;
        Serial.println("PSRAM found! Using high quality settings.");
    } else {
        config.frame_size = FRAMESIZE_QVGA;
        config.fb_location = CAMERA_FB_IN_DRAM;
        config.fb_count = 1;
        Serial.println("No PSRAM found. Using lower quality settings.");
    }

    // Initialize camera
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera init failed with error 0x%x\n", err);
        return;
    }

    // Camera settings
    sensor_t * s = esp_camera_sensor_get();
    s->set_brightness(s, 0);     // -2 to 2
    s->set_contrast(s, 0);       // -2 to 2
    s->set_saturation(s, 0);     // -2 to 2
    s->set_special_effect(s, 0); // 0 = No Effect
    s->set_whitebal(s, 1);       // 0 = disable, 1 = enable
    s->set_awb_gain(s, 1);       // 0 = disable, 1 = enable
    s->set_wb_mode(s, 0);        // 0 to 4
    s->set_exposure_ctrl(s, 1);  // 0 = disable, 1 = enable
    s->set_aec2(s, 0);           // 0 = disable, 1 = enable
    s->set_gain_ctrl(s, 1);      // 0 = disable, 1 = enable
    s->set_agc_gain(s, 0);       // 0 to 30
    s->set_gainceiling(s, (gainceiling_t)0); // 0 to 6
    s->set_bpc(s, 0);            // 0 = disable, 1 = enable
    s->set_wpc(s, 1);            // 0 = disable, 1 = enable
    s->set_raw_gma(s, 1);        // 0 = disable, 1 = enable
    s->set_lenc(s, 1);           // 0 = disable, 1 = enable
    s->set_hmirror(s, 0);        // 0 = disable, 1 = enable
    s->set_vflip(s, 0);          // 0 = disable, 1 = enable
    s->set_dcw(s, 1);            // 0 = disable, 1 = enable
    s->set_colorbar(s, 0);       // 0 = disable, 1 = enable

    Serial.println("Camera initialized successfully!");
}

// ============== HTTP Handlers ==============

// Status page handler
static esp_err_t index_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    
    char html[2048];
    snprintf(html, sizeof(html),
        "<!DOCTYPE html><html><head>"
        "<meta name='viewport' content='width=device-width, initial-scale=1'>"
        "<title>XIAO ESP32S3 Camera</title>"
        "<style>"
        "body{font-family:Arial;text-align:center;background:#1a1a2e;color:white;margin:0;padding:20px;}"
        ".container{max-width:600px;margin:0 auto;}"
        "h1{color:#00d4ff;}"
        ".status{background:#16213e;padding:20px;border-radius:10px;margin:20px 0;}"
        ".btn{background:#00d4ff;color:#1a1a2e;border:none;padding:15px 30px;margin:10px;"
        "border-radius:8px;font-size:18px;cursor:pointer;}"
        ".btn:hover{background:#00a8cc;}"
        ".btn-off{background:#ff6b6b;}"
        ".btn-off:hover{background:#ee5a5a;}"
        "img{max-width:100%%;border-radius:10px;margin:20px 0;}"
        ".led-status{font-size:24px;padding:10px;border-radius:5px;}"
        ".led-on{background:#4ade80;color:#000;}"
        ".led-off{background:#6b7280;}"
        "</style></head><body>"
        "<div class='container'>"
        "<h1>🎥 XIAO ESP32S3 Sense</h1>"
        "<div class='status'>"
        "<p>📡 IP Address: <strong>%s</strong></p>"
        "<p>📺 Stream URL: <a href='/stream' style='color:#00d4ff;'>http://%s/stream</a></p>"
        "<p class='led-status %s'>💡 LED: %s</p>"
        "</div>"
        "<h2>Live Preview</h2>"
        "<img src='/stream' alt='Camera Stream'>"
        "<h2>LED Control</h2>"
        "<button class='btn' onclick=\"fetch('/led/on')\">💡 ON</button>"
        "<button class='btn btn-off' onclick=\"fetch('/led/off')\">OFF</button>"
        "<button class='btn' onclick=\"fetch('/led/toggle')\">🔄 Toggle</button>"
        "<br><br>"
        "<button class='btn' onclick='location.reload()'>🔄 Refresh</button>"
        "</div></body></html>",
        WiFi.localIP().toString().c_str(),
        WiFi.localIP().toString().c_str(),
        ledState ? "led-on" : "led-off",
        ledState ? "ON" : "OFF"
    );
    
    return httpd_resp_send(req, html, strlen(html));
}

// MJPEG stream handler
static esp_err_t stream_handler(httpd_req_t *req) {
    camera_fb_t * fb = NULL;
    esp_err_t res = ESP_OK;
    size_t _jpg_buf_len = 0;
    uint8_t * _jpg_buf = NULL;
    char part_buf[64];

    httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "X-Framerate", "15");

    while(true) {
        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("Camera capture failed");
            res = ESP_FAIL;
        } else {
            _jpg_buf_len = fb->len;
            _jpg_buf = fb->buf;
        }

        if(res == ESP_OK) {
            res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
        }
        if(res == ESP_OK) {
            size_t hlen = snprintf(part_buf, 64, _STREAM_PART, _jpg_buf_len);
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if(res == ESP_OK) {
            res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
        }
        
        if(fb) {
            esp_camera_fb_return(fb);
            fb = NULL;
            _jpg_buf = NULL;
        }
        
        if(res != ESP_OK) {
            break;
        }
        
        // Small delay to control frame rate (~15 fps)
        delay(66);
    }
    return res;
}

// Single capture handler
static esp_err_t capture_handler(httpd_req_t *req) {
    camera_fb_t * fb = NULL;
    esp_err_t res = ESP_OK;

    fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("Camera capture failed");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");

    res = httpd_resp_send(req, (const char *)fb->buf, fb->len);
    esp_camera_fb_return(fb);
    return res;
}

// LED ON handler
static esp_err_t led_on_handler(httpd_req_t *req) {
    ledState = true;
    digitalWrite(LED_PIN, HIGH);
    Serial.println("LED turned ON");
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, "{\"led\":\"on\",\"success\":true}", -1);
}

// LED OFF handler
static esp_err_t led_off_handler(httpd_req_t *req) {
    ledState = false;
    digitalWrite(LED_PIN, LOW);
    Serial.println("LED turned OFF");
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, "{\"led\":\"off\",\"success\":true}", -1);
}

// LED Toggle handler
static esp_err_t led_toggle_handler(httpd_req_t *req) {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    Serial.printf("LED toggled to: %s\n", ledState ? "ON" : "OFF");
    
    char response[64];
    snprintf(response, sizeof(response), "{\"led\":\"%s\",\"success\":true}", ledState ? "on" : "off");
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, response, -1);
}

// LED Status handler
static esp_err_t led_status_handler(httpd_req_t *req) {
    char response[64];
    snprintf(response, sizeof(response), "{\"led\":\"%s\"}", ledState ? "on" : "off");
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, response, -1);
}

// ============== Start HTTP Server ==============
void startCameraServer() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;

    // URI handlers
    httpd_uri_t index_uri = {
        .uri       = "/",
        .method    = HTTP_GET,
        .handler   = index_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t stream_uri = {
        .uri       = "/stream",
        .method    = HTTP_GET,
        .handler   = stream_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t capture_uri = {
        .uri       = "/capture",
        .method    = HTTP_GET,
        .handler   = capture_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t led_on_uri = {
        .uri       = "/led/on",
        .method    = HTTP_GET,
        .handler   = led_on_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t led_off_uri = {
        .uri       = "/led/off",
        .method    = HTTP_GET,
        .handler   = led_off_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t led_toggle_uri = {
        .uri       = "/led/toggle",
        .method    = HTTP_GET,
        .handler   = led_toggle_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t led_status_uri = {
        .uri       = "/led/status",
        .method    = HTTP_GET,
        .handler   = led_status_handler,
        .user_ctx  = NULL
    };

    Serial.println("Starting web server...");
    if (httpd_start(&camera_httpd, &config) == ESP_OK) {
        httpd_register_uri_handler(camera_httpd, &index_uri);
        httpd_register_uri_handler(camera_httpd, &capture_uri);
        httpd_register_uri_handler(camera_httpd, &led_on_uri);
        httpd_register_uri_handler(camera_httpd, &led_off_uri);
        httpd_register_uri_handler(camera_httpd, &led_toggle_uri);
        httpd_register_uri_handler(camera_httpd, &led_status_uri);
        Serial.println("HTTP server started on port 80");
    }

    // Start stream server on different port
    config.server_port = 81;
    config.ctrl_port = 32769;
    
    if (httpd_start(&stream_httpd, &config) == ESP_OK) {
        httpd_register_uri_handler(stream_httpd, &stream_uri);
        Serial.println("Stream server started on port 81");
    }
}

// ============== Setup ==============
void setup() {
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();
    
    Serial.println("==========================================");
    Serial.println("  XIAO ESP32S3 Sense - Camera + LED");
    Serial.println("==========================================");
    
    // Initialize LED
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    Serial.println("✓ LED initialized on GPIO 21");
    
    // Initialize Camera
    Serial.println("Initializing camera...");
    initCamera();
    
    // Connect to WiFi
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    WiFi.setSleep(false);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n✓ WiFi connected!");
        Serial.println();
        Serial.println("==========================================");
        Serial.print("  📡 Camera Ready! Go to: http://");
        Serial.println(WiFi.localIP());
        Serial.println("==========================================");
        Serial.println();
        Serial.println("Available endpoints:");
        Serial.printf("  • http://%s/         - Web interface\n", WiFi.localIP().toString().c_str());
        Serial.printf("  • http://%s/stream   - Video stream\n", WiFi.localIP().toString().c_str());
        Serial.printf("  • http://%s/capture  - Single image\n", WiFi.localIP().toString().c_str());
        Serial.printf("  • http://%s/led/on   - LED ON\n", WiFi.localIP().toString().c_str());
        Serial.printf("  • http://%s/led/off  - LED OFF\n", WiFi.localIP().toString().c_str());
        Serial.printf("  • http://%s/led/toggle - Toggle LED\n", WiFi.localIP().toString().c_str());
        Serial.printf("  • http://%s/led/status - LED status\n", WiFi.localIP().toString().c_str());
        Serial.println();
        
        // Start HTTP server
        startCameraServer();
        
        // Blink LED 3 times to indicate ready
        for (int i = 0; i < 3; i++) {
            digitalWrite(LED_PIN, HIGH);
            delay(200);
            digitalWrite(LED_PIN, LOW);
            delay(200);
        }
    } else {
        Serial.println("\n✗ WiFi connection failed!");
        Serial.println("Please check your SSID and password.");
    }
}

// ============== Main Loop ==============
void loop() {
    // Check WiFi connection
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected! Reconnecting...");
        WiFi.begin(ssid, password);
        delay(5000);
    }
    delay(10);
}
