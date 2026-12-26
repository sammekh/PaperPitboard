#pragma once

#include <DataSource.h>
#include <stdint.h>

// A data service over HTTPS. One connection serves all requests until close().
class HttpSource : public DataSource {
 public:
  struct Service {
    const char* base;   // "https://api.openf1.org/v1/"
    const char* extra;  // parameter added to every request, or nullptr
    uint16_t gapMs;     // pause before each request, to stay below the service's limit
  };

  HttpSource(const Service& service, Progress& progress) : service(service), progress(progress) {}
  ~HttpSource() override { close(); }

  Problem get(const char* path, ByteSink& sink) override;
  void close();

 private:
  static int onEvent(void* event);
  int once(const char* url, ByteSink& sink);  // the HTTP status, or < 0
  bool wait(int seconds, bool busy);          // false: stopped
  Problem whyNoAnswer() const;

  const Service& service;
  Progress& progress;
  void* client = nullptr;
  bool connected = false;  // a request went through on this connection
  int retryAfter = 0;
  static HttpSource* open;  // one connection at a time: each needs a lot of memory
};

extern const HttpSource::Service OPENF1, JOLPICA;
