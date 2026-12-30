#pragma once
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <algorithm>
#include <array>
#include <cmath>
inline uint32_t tick=100;
inline uint32_t millis(){return tick;}
inline uint32_t micros(){return tick*1000;}
inline void delayMicroseconds(int){}
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
enum {INPUT,OUTPUT,LOW,HIGH};
