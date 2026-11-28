#include "httpd_compat.h"

#include <base64.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <cstring>

HttpdCompatServer *gHttpdCompatServer = nullptr;

struct HttpdCompatServer::Route {
  String path;
  HTTPMethod method;
  Handler handler;
  Handler uploadHandler;
};

struct HttpdCompatServer::Context {
  struct Header {
    String name;
    String value;
  };

  static constexpr uint8_t kMaxHeaders = 8;
  TaskHandle_t task = nullptr;
  httpd_req_t *req = nullptr;
  String body;
  Header headers[kMaxHeaders];
  uint8_t headerCount = 0;
  bool bodyLoaded = false;
  bool streaming = false;
  HTTPUpload upload = {};
};

namespace {

const char *statusText(int code) {
  switch (code) {
    case 200: return "200 OK";
    case 204: return "204 No Content";
    case 302: return "302 Found";
    case 400: return "400 Bad Request";
    case 401: return "401 Unauthorized";
    case 404: return "404 Not Found";
    case 500: return "500 Internal Server Error";
    case 503: return "503 Service Unavailable";
    default: return nullptr;
  }
}

}  // namespace

HttpdCompatServer::HttpdCompatServer(uint16_t port)
    : port_(port), contexts_(new Context[kContextCount]) {
  contextMutex_ = xSemaphoreCreateMutex();
  gHttpdCompatServer = this;
}

HttpdCompatServer::~HttpdCompatServer() {
  stop();
  if (contextMutex_) vSemaphoreDelete(contextMutex_);
}

void HttpdCompatServer::on(const char *path, HTTPMethod method,
                           Handler handler, Handler uploadHandler) {
  auto route = std::make_unique<Route>();
  route->path = path;
  route->method = method;
  route->handler = std::move(handler);
  route->uploadHandler = std::move(uploadHandler);
  routes_.push_back(std::move(route));
}

void HttpdCompatServer::onNotFound(Handler handler) {
  notFound_ = std::move(handler);
}

httpd_method_t HttpdCompatServer::mapMethod(HTTPMethod method) {
  switch (method) {
    case HTTP_GET: return HTTP_GET;
    case HTTP_POST: return HTTP_POST;
    case HTTP_PUT: return HTTP_PUT;
    case HTTP_DELETE: return HTTP_DELETE;
    case HTTP_OPTIONS: return HTTP_OPTIONS;
    default: return static_cast<httpd_method_t>(HTTP_ANY);
  }
}

void HttpdCompatServer::begin() {
  if (handle_) return;
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = port_;
  config.max_open_sockets = 7;
  config.max_uri_handlers = 40;
  config.stack_size = 10240;
  config.recv_wait_timeout = 5;
  config.send_wait_timeout = 3;
  config.lru_purge_enable = true;
  if (httpd_start(&handle_, &config) != ESP_OK) {
    handle_ = nullptr;
    return;
  }
  for (auto &route : routes_) {
    httpd_uri_t uri = {};
    uri.uri = route->path.c_str();
    uri.method = mapMethod(route->method);
    uri.handler = dispatch;
    uri.user_ctx = route.get();
    httpd_register_uri_handler(handle_, &uri);
  }
  if (notFound_) {
    static const char wildcard[] = "/*";
    httpd_uri_t uri = {};
    uri.uri = wildcard;
    uri.method = static_cast<httpd_method_t>(HTTP_ANY);
    uri.handler = dispatchNotFound;
    uri.user_ctx = this;
    httpd_register_uri_handler(handle_, &uri);
  }
}

void HttpdCompatServer::stop() {
  if (!handle_) return;
  httpd_stop(handle_);
  handle_ = nullptr;
}

HttpdCompatServer::Context *HttpdCompatServer::reserveContext(
    httpd_req_t *req) {
  if (!contextMutex_ ||
      xSemaphoreTake(contextMutex_, pdMS_TO_TICKS(1000)) != pdTRUE)
    return nullptr;
  const TaskHandle_t task = xTaskGetCurrentTaskHandle();
  Context *found = nullptr;
  for (uint8_t i = 0; i < kContextCount; ++i) {
    if (!contexts_[i].task) {
      found = &contexts_[i];
      found->task = task;
      found->req = req;
      found->body = "";
      found->headerCount = 0;
      found->bodyLoaded = false;
      found->streaming = false;
      found->upload = {};
      break;
    }
  }
  xSemaphoreGive(contextMutex_);
  return found;
}

void HttpdCompatServer::releaseContext(Context *context) {
  if (!context || !contextMutex_ ||
      xSemaphoreTake(contextMutex_, pdMS_TO_TICKS(1000)) != pdTRUE)
    return;
  context->task = nullptr;
  context->req = nullptr;
  context->body = "";
  context->headerCount = 0;
  context->upload = {};
  xSemaphoreGive(contextMutex_);
}

HttpdCompatServer::Context *HttpdCompatServer::currentContext() {
  if (!contextMutex_ ||
      xSemaphoreTake(contextMutex_, pdMS_TO_TICKS(500)) != pdTRUE)
    return nullptr;
  const TaskHandle_t task = xTaskGetCurrentTaskHandle();
  Context *found = nullptr;
  for (uint8_t i = 0; i < kContextCount; ++i) {
    if (contexts_[i].task == task) {
      found = &contexts_[i];
      break;
    }
  }
  xSemaphoreGive(contextMutex_);
  return found;
}

esp_err_t HttpdCompatServer::dispatch(httpd_req_t *req) {
  auto *route = static_cast<Route *>(req->user_ctx);
  if (!route) return ESP_ERR_INVALID_ARG;
  extern HttpdCompatServer *gHttpdCompatServer;
  HttpdCompatServer *owner = gHttpdCompatServer;
  if (!owner) return ESP_FAIL;
  ++owner->activeRequests_;
  Context *context = owner->reserveContext(req);
  if (!context) {
    --owner->activeRequests_;
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "server busy");
    return ESP_OK;
  }
  if (route->uploadHandler)
    owner->processUpload(*route, req, *context);
  if (route->handler) route->handler();
  owner->releaseContext(context);
  --owner->activeRequests_;
  return ESP_OK;
}

esp_err_t HttpdCompatServer::dispatchNotFound(httpd_req_t *req) {
  auto *owner = static_cast<HttpdCompatServer *>(req->user_ctx);
  if (!owner) return ESP_ERR_INVALID_ARG;
  ++owner->activeRequests_;
  Context *context = owner->reserveContext(req);
  if (!context) {
    --owner->activeRequests_;
    return ESP_FAIL;
  }
  if (owner->notFound_) owner->notFound_();
  owner->releaseContext(context);
  --owner->activeRequests_;
  return ESP_OK;
}

bool HttpdCompatServer::loadBody(Context &context) {
  if (context.bodyLoaded) return true;
  context.bodyLoaded = true;
  if (!context.req || context.req->content_len <= 0) return true;
  char buffer[512];
  int remaining = context.req->content_len;
  while (remaining > 0) {
    const int wanted = remaining < static_cast<int>(sizeof(buffer))
                           ? remaining
                           : static_cast<int>(sizeof(buffer));
    const int received = httpd_req_recv(context.req, buffer, wanted);
    if (received <= 0) return false;
    context.body.concat(buffer, received);
    remaining -= received;
  }
  return true;
}

String HttpdCompatServer::urlDecode(const String &value) {
  String out;
  out.reserve(value.length());
  for (size_t i = 0; i < value.length(); ++i) {
    char ch = value[i];
    if (ch == '+') {
      out += ' ';
    } else if (ch == '%' && i + 2 < value.length()) {
      auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
      };
      const int hi = hex(value[i + 1]);
      const int lo = hex(value[i + 2]);
      if (hi >= 0 && lo >= 0) {
        out += static_cast<char>((hi << 4) | lo);
        i += 2;
      } else {
        out += ch;
      }
    } else {
      out += ch;
    }
  }
  return out;
}

bool HttpdCompatServer::hasArg(const char *name) {
  return arg(name).length() > 0;
}

String HttpdCompatServer::uri() {
  Context *context = currentContext();
  if (!context || !context->req) return "";
  return String(context->req->uri);
}

bool HttpdCompatServer::isGet() {
  Context *context = currentContext();
  return context && context->req &&
         context->req->method == mapMethod(HTTP_GET);
}

String HttpdCompatServer::arg(const char *name) {
  Context *context = currentContext();
  if (!context || !context->req || !name) return "";
  if (strcmp(name, "plain") == 0) {
    loadBody(*context);
    return context->body;
  }

  const size_t queryLength = httpd_req_get_url_query_len(context->req);
  if (queryLength > 0) {
    char *query = static_cast<char *>(malloc(queryLength + 1));
    if (query &&
        httpd_req_get_url_query_str(context->req, query, queryLength + 1) ==
            ESP_OK) {
      char value[160] = {};
      if (httpd_query_key_value(query, name, value, sizeof(value)) == ESP_OK) {
        free(query);
        return urlDecode(String(value));
      }
    }
    free(query);
  }

  if (!loadBody(*context) || !context->body.length()) return "";
  if (context->body[0] == '{') return "";
  int start = 0;
  while (start < static_cast<int>(context->body.length())) {
    int end = context->body.indexOf('&', start);
    if (end < 0) end = context->body.length();
    const String pair = context->body.substring(start, end);
    const int equal = pair.indexOf('=');
    const String key = equal >= 0 ? pair.substring(0, equal) : pair;
    if (urlDecode(key) == name)
      return equal >= 0 ? urlDecode(pair.substring(equal + 1)) : "";
    start = end + 1;
  }
  return "";
}

HTTPUpload &HttpdCompatServer::upload() {
  Context *context = currentContext();
  static HTTPUpload fallback = {};
  return context ? context->upload : fallback;
}

bool HttpdCompatServer::authenticate(const char *username,
                                     const char *password) {
  Context *context = currentContext();
  if (!context || !context->req) return false;
  char header[320] = {};
  if (httpd_req_get_hdr_value_str(context->req, "Authorization", header,
                                  sizeof(header)) != ESP_OK)
    return false;
  const String expected =
      String("Basic ") + base64::encode(String(username) + ":" + password);
  return expected == header;
}

void HttpdCompatServer::requestAuthentication(
    HTTPAuthMethod mode, const char *realm, const String &authFailMsg) {
  (void)mode;
  Context *context = currentContext();
  if (!context || !context->req) return;
  httpd_resp_set_status(context->req, "401 Unauthorized");
  const String challenge =
      String("Basic realm=\"") + (realm ? realm : "Yuanxi") + "\"";
  httpd_resp_set_hdr(context->req, "WWW-Authenticate", challenge.c_str());
  httpd_resp_sendstr(context->req, authFailMsg.length()
                                      ? authFailMsg.c_str()
                                      : "Authentication required");
}

void HttpdCompatServer::send(int code, const char *contentType,
                             const String &content) {
  Context *context = currentContext();
  if (!context || !context->req) return;
  if (const char *status = statusText(code))
    httpd_resp_set_status(context->req, status);
  if (contentType)
    httpd_resp_set_type(context->req, contentType);
  if (content.length()) {
    httpd_resp_send(context->req, content.c_str(), content.length());
  } else if (!context->streaming) {
    httpd_resp_send(context->req, nullptr, 0);
  }
}

void HttpdCompatServer::send_P(int code, const char *contentType,
                               const char *content) {
  Context *context = currentContext();
  if (!context || !context->req) return;
  if (const char *status = statusText(code))
    httpd_resp_set_status(context->req, status);
  if (contentType)
    httpd_resp_set_type(context->req, contentType);
  httpd_resp_send(context->req, content, HTTPD_RESP_USE_STRLEN);
}

void HttpdCompatServer::sendHeader(const String &name, const String &value,
                                   bool first) {
  (void)first;
  Context *context = currentContext();
  if (!context || !context->req ||
      context->headerCount >= Context::kMaxHeaders)
    return;
  Context::Header &header = context->headers[context->headerCount++];
  header.name = name;
  header.value = value;
  httpd_resp_set_hdr(context->req, header.name.c_str(),
                     header.value.c_str());
}

void HttpdCompatServer::setContentLength(size_t length) {
  (void)length;
  Context *context = currentContext();
  if (context) context->streaming = true;
}

void HttpdCompatServer::sendContent(const char *content) {
  sendContent(content, content ? strlen(content) : 0);
}

void HttpdCompatServer::sendContent(const char *content, size_t length) {
  Context *context = currentContext();
  if (!context || !context->req) return;
  if (!content || length == 0)
    httpd_resp_send_chunk(context->req, nullptr, 0);
  else
    httpd_resp_send_chunk(context->req, content, length);
}

void HttpdCompatServer::processUpload(Route &route, httpd_req_t *req,
                                      Context &context) {
  if (!route.uploadHandler || req->content_len <= 0) return;
  context.upload.status = UPLOAD_FILE_START;
  context.upload.filename = "firmware.bin";
  char disposition[256] = {};
  if (httpd_req_get_hdr_value_str(req, "Content-Disposition", disposition,
                                  sizeof(disposition)) == ESP_OK) {
    const int marker = String(disposition).indexOf("filename=");
    if (marker >= 0) {
      String name = String(disposition).substring(marker + 9);
      name.replace("\"", "");
      if (name.length()) context.upload.filename = name;
    }
  }
  context.upload.totalSize = req->content_len;
  context.upload.currentSize = 0;
  route.uploadHandler();

  int remaining = req->content_len;
  while (remaining > 0) {
    const int wanted = remaining < HTTP_UPLOAD_BUFLEN
                           ? remaining
                           : HTTP_UPLOAD_BUFLEN;
    const int received = httpd_req_recv(
        req, reinterpret_cast<char *>(context.upload.buf), wanted);
    if (received <= 0) {
      context.upload.status = UPLOAD_FILE_ABORTED;
      context.upload.currentSize = 0;
      route.uploadHandler();
      return;
    }
    context.upload.status = UPLOAD_FILE_WRITE;
    context.upload.currentSize = static_cast<size_t>(received);
    route.uploadHandler();
    remaining -= received;
  }
  context.upload.status = UPLOAD_FILE_END;
  context.upload.currentSize = 0;
  route.uploadHandler();
}

