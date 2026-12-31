#include "AristonState.hpp"
#include <cassert>
#include <map>
#include <string>
#include <iostream>

int main() {
  ari::State s;
  std::map<std::string,std::string> frames;
  auto collect=[&](const char* k,const char* payload){frames[k]=payload;};
  auto observe=[&](const char* k,double v){s.observe(k,v,1);};
  s.render(0,collect);
  assert(frames.empty());
  observe("ari_room",18.5);
  observe("ari_target",21);
  observe("ari_heating",1);
  observe("ari_dhw",1);
  observe("ari_status",2);
  observe("ari_flame",1);
  observe("dhw_mode",1);
  observe("ari_dhw_target",25);
  observe("dhw_eco",25);
  observe("dhw_comfort",50);
  observe("temp_7747",49.5);
  s.render(1,collect);
  auto& co=frames["climate/co"];
  auto& water=frames["water_heater/cwu"];
  auto& season=frames["state/season"];
  assert(frames.size()==3 && season==profile::seasons[3]);
  assert(co.find("\"action\":\"heating\"")!=std::string::npos);
  assert(co.find("\"code\":\"2\"")!=std::string::npos);
  assert(water.find(profile::profiles[1])!=std::string::npos);
  assert(water.find("\"target\":25.0")!=std::string::npos);
  std::cout<<co<<"\n"<<water<<"\n";
  observe("ari_dhw_target",50);
  observe("ari_status",4);
  observe("ari_heating",0);
  s.render(2,collect);
  assert(season==profile::seasons[1]);
  assert(water.find(profile::profiles[2])!=std::string::npos);
  assert(water.find("\"target\":50.0")!=std::string::npos);
  assert(co.find("\"action\":\"off\"")!=std::string::npos);
  observe("ari_dhw",0);
  s.render(2,collect);
  assert(season==profile::seasons[0] && water.find("\"target\":null")!=std::string::npos);
  observe("ari_heating",1);
  s.render(3,collect);
  assert(season==profile::seasons[2]);
  s.render(182,collect);
  assert(co.find("offline")!=std::string::npos && water.find("offline")!=std::string::npos);
  ari::Cache c;
  assert(c.due("room",201,0));
  for (int i=1;i<60;i++) assert(!c.due("room",201,i));
  assert(c.due("room",201,60));
  assert(c.due("room",202,61));
  assert(c.due("room",202,62,true));
  assert(!c.due("room",202,63));
  std::cout<<"PASS state\n";
}
