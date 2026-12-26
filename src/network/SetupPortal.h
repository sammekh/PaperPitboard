#pragma once

// The setup page on the phone. The device opens its own network, the phone joins
// it by QR code, and every web address leads to the page (a captive portal). The
// page sends the network, its password and the phone's time zone to NetTask.
class SetupPortal {
 public:
  void begin(void* accessPoint) { ap = accessPoint; }  // its esp_netif_t
  void start();
  void stop();
  bool running() const { return server || dns; }

 private:
  void* ap = nullptr;
  void* server = nullptr;
  void* dns = nullptr;
};
