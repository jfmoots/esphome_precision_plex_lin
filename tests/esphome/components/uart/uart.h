#pragma once
#include <Arduino.h>
namespace esphome::uart {
struct UARTComponent {
 std::deque<uint8_t> rx;
 std::vector<uint8_t> tx;
 size_t available(){return rx.size();}
 bool read_byte(uint8_t *p){*p=rx.front();rx.pop_front();return true;}
 void write_array(const uint8_t *a,size_t n){assert(n==3);tx.push_back(*a);}
 void flush(){}
};
}
