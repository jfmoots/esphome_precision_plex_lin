#include "precision_plex_lin.h"
int main() {
  using namespace precision_plex;
  esphome::uart::UARTComponent uart;
  esphome::precision_plex_lin::PrecisionPlexLinComponent receiver;
  receiver.set_uart_parent(&uart);
  std::string snapshot;
  receiver.add_on_snapshot_callback([&](std::string data){ snapshot = data; });
  receiver.setup();
  tick = 5100;
  uart.rx = {0,85,50,0,0,0,0,0,0,0,0,205};
  receiver.loop();
  assert(coach_state().outputs.valid && coach_state().known_packets_total > 0);
  assert(snapshot.find("outputs_active") != std::string::npos);
  assert(snapshot.find("motion_capable") == std::string::npos);
  assert(snapshot.find("output_control_capable") == std::string::npos);
  coach_state().power.valid = true;
  coach_state().power.last_seen_ms = tick;
  global_analyzer().bedroom_slide_motion("start", false, "test", 5000);
  for (int i = 0; i < 8; ++i) {
    tick += 60;
    uart.rx = {0,85,94,0,85,31};
    receiver.loop();
  }
  assert(uart.tx.empty());
  assert(logs.find("Wireless TP claimed") == std::string::npos);
  puts("Receiver PASS");
}
