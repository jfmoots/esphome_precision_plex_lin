#pragma once
#include <cstdio>
#include <string>
inline std::string logs;
template<typename... Args> void record(const char* tag,const char* fmt,Args...args){
 char b[1024]; snprintf(b,sizeof b,fmt,args...); logs+=std::string(tag)+" "+b+"\n";
}
#define ESP_LOGI(...) record(__VA_ARGS__)
#define ESP_LOGW(...) record(__VA_ARGS__)
#define ESP_LOGD(...) ((void)0)
#define ESP_LOGCONFIG(...) ((void)0)
