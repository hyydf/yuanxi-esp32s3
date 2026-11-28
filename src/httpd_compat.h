#pragma once

#include <Arduino.h>
#include <WebServer.h>
#ifdef HTTP_ANY
#undef HTTP_ANY
#endif
#include <esp_http_server.h>

#include <functional>
#include <memory>
#include <vector>
#include <atomic>

// ESP-IDF httpd adapter with the subset of Arduino WebServer used by this
// project. Unlike Arduino WebServer, httpd accepts and services multiple
// clients concurrently with bounded receive/send timeouts.
class HttpdCompatServer {
 public:
  using Handler = std::function<void()>;

  explicit HttpdCompatServer(uint16_t port = 80);
  ~HttpdCompatServer();

  void on(const char *path, HTTPMethod method, Handler handler,
          Handler uploadHandler = nullptr);
  void onNotFound(Handler handler);

  void begin();
  void stop();
  void handleClient() {}

  bool hasArg(const char *name);
  String arg(const char *name);
  String uri();
  bool isGet();
  HTTPUpload &upload();

  // Requests currently inside a handler; power management uses this to avoid
  // sleeping while a response is still being written.
  uint16_t activeRequests() const { return activeRequests_.load(); }

  bool authenticate(const char *username, const char *password);
  void requestAuthentication(HTTPAuthMethod mode = BASIC_AUTH,
                             const char *realm = nullptr,
                             const String &authFailMsg = String(""));

  void send(int code, const char *contentType, const String &content);
  void send_P(int code, const char *contentType, const char *content);
  void sendHeader(const String &name, const String &value,
                  bool first = false);
  void setContentLength(size_t length);
  void sendContent(const char *content);
  void sendContent(const char *content, size_t length);

 private:
  struct Route;
  struct Context;

  static esp_err_t dispatch(httpd_req_t *req);
  static esp_err_t dispatchNotFound(httpd_req_t *req);

  Context *reserveContext(httpd_req_t *req);
  void releaseContext(Context *context);
  Context *currentContext();
  static httpd_method_t mapMethod(HTTPMethod method);
  static String urlDecode(const String &value);
  bool loadBody(Context &context);
  void processUpload(Route &route, httpd_req_t *req, Context &context);

  uint16_t port_;
  httpd_handle_t handle_ = nullptr;
  std::vector<std::unique_ptr<Route>> routes_;
  Handler notFound_;
  SemaphoreHandle_t contextMutex_ = nullptr;
  std::unique_ptr<Context[]> contexts_;
  std::atomic<uint16_t> activeRequests_{0};
  static constexpr uint8_t kContextCount = 8;
};
