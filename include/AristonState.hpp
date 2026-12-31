#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#ifdef ARISTON_PROFILE
#include "LocalProfile.hpp"
#else
#include "DefaultProfile.hpp"
#endif

namespace ari {
// Only the schedule task accesses these samples. Never extend the life of
// an old measurement by replaying it on a timer.
struct Sample {
  int value = 0;
  uint64_t until = 0;
  bool valid(uint64_t now) const { return now < until; }
  void set(int n, uint64_t now, unsigned ttl) { value=n; until=now+ttl; }
  const char* number(char* out, uint64_t now) const {
    if (!valid(now)) return "null";
    snprintf(out,20,"%.1f",value/10.0);
    return out;
  }
};

struct State {
  Sample heating,dhw,room,target,flame,status,mode,comfort,eco,tank,actual;
  void observe(const char* key,double x,uint64_t now) {
    if (!std::isfinite(x) || x < -100 || x > 10000) return;
    if (!strncmp(key,"ari_",4)) key+=4;
    int t=int(std::round(x*10));
    if (!strcmp(key,"room") && x>=-40 && x<=80) room.set(t,now,900);
    if ((!strcmp(key,"target") || !strcmp(key,"room_setpoint")) && x>=10 && x<=30) target.set(t,now,900);
    if (!strcmp(key,"status") && x>=1 && x<=100) status.set(int(x),now,180);
    if (!strcmp(key,"flame") && (x==0 || x==1)) flame.set(int(x),now,180);
    if (!strcmp(key,"heating") && (x==0 || x==1)) heating.set(int(x),now,900);
    if (!strcmp(key,"dhw") && (x==0 || x==1)) dhw.set(int(x),now,900);
    if (!strcmp(key,"dhw_mode") && (x==0 || x==1 || x==2)) mode.set(int(x),now,900);
    if (!strcmp(key,"dhw_comfort") && x>=40 && x<=65) comfort.set(t,now,2100);
    if (!strcmp(key,"dhw_eco") && x>=10 && x<=45) eco.set(t,now,2100);
    if (!strcmp(key,"dhw_target") && x>=0 && x<=90) actual.set(t,now,900);
    if (!strcmp(key,"temp_7747") && x>=0 && x<=95) tank.set(t,now,2100);
  }

  template<class Send> void render(uint64_t now, Send send) const {
    char body[512], detail[256], a[20],b[20],c[20];
    if (heating.valid(now) && dhw.valid(now))
      send("state/season",profile::seasons[2*heating.value+dhw.value]);
    if (heating.until && target.until && room.until && status.until && flame.until) {
      bool live=heating.valid(now)&&target.valid(now)&&room.valid(now)&&status.valid(now)&&flame.valid(now);
      const char* action=!heating.value?"off":status.value==2&&flame.value?"heating":"idle";
      snprintf(body,sizeof(body),R"({"availability":"%s","code":"%d","flame":"%s","mode":"%s","action":"%s","current":%s,"target":%s})",
        live?"online":"offline",status.value,flame.value?"on":"off",heating.value?"heat":"off",action,
        room.number(a,now),target.number(b,now));
      send("climate/co",body);
    }
    if (!dhw.until || !mode.until || !tank.until || !status.until || !actual.until) return;
    int m=dhw.value?mode.value:3;
    int p=m==3?0:m==2?2:m==0?1:3;
    if (m==1 && actual.valid(now) && comfort.valid(now) && eco.valid(now) && comfort.value!=eco.value)
      p=actual.value==comfort.value?2:actual.value==eco.value?1:3;
    bool live=dhw.valid(now)&&mode.valid(now)&&tank.valid(now)&&status.valid(now)&&
      (m==3 || (actual.valid(now)&&comfort.valid(now)&&eco.valid(now)));
    snprintf(detail,sizeof(detail),profile::details,profile::profiles[p],comfort.number(a,now),
      eco.number(b,now),actual.number(c,now),status.value==4?"on":"off");
    const Sample& setpoint=p==2?comfort:p==1?eco:actual;
    snprintf(body,sizeof(body),R"({"availability":"%s","mode":"%s","current":%s,"target":%s,"details":%s})",
      live?"online":"offline",profile::modes[m],tank.number(a,now),m==3?"null":setpoint.number(b,now),detail);
    send("water_heater/cwu",body);
  }
};

// Compare the numeric part of telemetry separately from its optional timestamp.
struct Cache {
  struct Entry { const char* key=nullptr; int value=0; uint64_t next=0; };
  Entry entries[64]{};
  bool due(const char* key,int value,uint64_t now,bool force=false) {
    for (auto& e:entries) {
      if (e.key && strcmp(e.key,key)) continue;
      if (!force && e.key && e.value==value && now<e.next) return false;
      e={key,value,now+60};
      return true;
    }
    return true;
  }
};
}
