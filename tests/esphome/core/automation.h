#include <functional>
namespace esphome {
template<class T> struct Trigger { void trigger(T){} };
template<class T> struct CallbackManager {
 std::function<T> cb;
 void add(std::function<T> f){cb=f;}
 void call(std::string s){if(cb)cb(s);}
};
}
