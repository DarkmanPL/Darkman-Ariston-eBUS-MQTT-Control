#pragma once
namespace profile {
constexpr const char* modes[]={"Comfort off","Scheduled","Always on","off"};
constexpr const char* profiles[]={"Off","Economy","Comfort","Unknown"};
constexpr const char* seasons[]={"Off","Summer","Heating only","Winter"};
constexpr const char* details=R"({"profile":"%s","comfort":%s,"eco":%s,"boiler_target":%s,"tank_heating":"%s"})";
constexpr const char* measurement="measured_at";
constexpr const char* stateRoot="";
}
