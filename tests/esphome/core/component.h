namespace esphome {
namespace setup_priority { constexpr float DATA=1; }
struct Component {
 virtual void setup(){} virtual void loop(){} virtual void dump_config(){}
 virtual float get_setup_priority() const{return 0;}
};
}
