#pragma once
#include <stdint.h>
#include <vector>
#include <cstring>
#include <cmath>
namespace ari {
using Bytes=std::vector<uint8_t>;
inline int le(const Bytes& x,int i){return x[i]+256*x[i+1];}
template<class F> void decode(const Bytes& m,const Bytes& s,F emit){
 if(m.size()<7||m.size()!=5u+m[4]||m[2]!=0x20)return;
 unsigned tag=(m[0]<<16)|(m[1]<<8)|m[3], r=m[5]*256+m[6];

 if(tag==0xff3c00||tag==0x7f3c00){
  if(s.size()<3||s.size()!=1u+s[0])return;
  int b=s[2],w=s.size()>=4?le(s,2):-1;
  if(m[0]==0x7f&&m[4]==6&&r==0x6810&&le(m,7)==0x1069&&le(m,9)==0x4bc0&&s[0]==6&&s[1]==7&&w<=1100&&le(s,4)<=1100)
    emit("delta_t",w-le(s,4),10,0);
  if(m[0]==0x7f&&m[4]==4&&r==0x7547&&le(m,7)==0x1068&&s[0]==5&&s[1]==3&&w<=60)emit("pressure",w,10,3);
  if(m[4]!=2||s[1]!=1)return;
  switch(r){
   case 0x6229:if(s[0]==3&&w<=100)emit("dhw_power_limit",w,1,2);break;
   case 0x6329:if(s[0]==3&&w<=100)emit("ch_power_limit",w,1,2);break;
   case 0x6429:if(s[0]==3&&w<=100)emit("ch_power_min",w,1,2);break;
   case 0x6829:if(s[0]==3&&w<=100)emit("rated_kw",w,1,2);break;
   case 0x4bd1:if(s[0]==3&&w<=65534)emit("ch_hours",w,1,2);break;
   case 0x4cd1:if(s[0]==3&&w<=65534)emit("dhw_hours",w,1,2);break;
   case 0x42d8:if(s[0]==3&&w<=65534)emit("ignitions",w,1,2);break;
   case 0x42d2:if(s[0]==3&&w<=65534)emit("pump_hours",w,1,2);break;
   case 0x40d2:if(s[0]==3&&w<=65534)emit("valve_cycles",w,1,2);break;
   case 0x44d2:if(s[0]==3&&w<=65534)emit("pump_cycles",w,1,2);break;
   case 0x4cd2:if(s[0]==3&&w<=65534)emit("fan_cycles",w,1,2);break;
   case 0xc404:if(s[0]==2&&b<=100)emit("gas_mod",b,1,2);break;
   case 0xc012:if(s[0]==2&&b<=1)emit("diverter",b,1,2);break;
   case 0x46d1:if(s[0]==3&&w<=65534)emit("flame_lifts",w,1,2);break;
   case 0xc928:if(s[0]==2&&b<=100)emit("pump_max",b,1,2);break;
   case 0xca28:if(s[0]==2&&b<=100)emit("pump_min",b,1,2);break;
   case 0xc227:if(s[0]==2&&b<=254)emit("postrun",b,1,2);break;
   case 0xc228:if(s[0]==2&&b<=2)emit("pump_mode",b,1,2);break;
   case 0xc300:if(m[0]==255&&s[0]==2&&b<=100)emit("pump_pwm",b,1,3);break;
   case 0x7547:if(m[0]==255&&s[0]==3&&w<=60)emit("pressure",w,10,3);break;
   case 0x4013:if(s[0]==3&&w<=12000)emit("fan_speed",w,1,4);break;
   case 0x7747:if(s[0]==3&&w<=950)emit("temp_7747",w,10,0);break;
   case 0x6847:if(s[0]==3&&w<=350)emit("power_6847",w,10,1);break;
  }return;
 }
 if(m.size()<8||m[1]!=0xfe)return;
 int a=m[7],t=m.size()>8?le(m,7):-1;
 if(tag==0x37fe20&&(m[4]==11||m[4]==12)){
  int u=le(m,11);
  if(m[4]==11&&r==0x6271&&le(m,9)==0x7163&&le(m,13)==0x7ac6&&t>=100&&t<=300&&u>=100&&u<=300){emit("day",t,10,0);emit("night",u,10,0);}
  if(m[4]==12&&r==0x6126&&le(m,9)==0x2662&&le(m,13)==0x267d&&t>=400&&t<=650&&u>=100&&u<=450){emit("dhw_comfort",t,10,0);emit("dhw_eco",u,10,0);}
  return;
 }
 if(tag==0x37fe0e&&m[4]==8){
  if(r==0x6426&&le(m,9)==20&&le(m,11)==150&&t>=20&&t<=150)emit("antifreeze",t,10,0);
  if(r==0x712b&&le(m,9)==1440&&le(m,11)==28860&&t>=1440&&t<=28860&&t%60==0)emit("thermal_interval",t/60,1,2);
 }
 if(tag==0x37fe0e&&m[4]==5&&r==0x0b20&&a<=1&&!m[8]&&m[9]==1)emit("dhw_thermal",a,1,0);
 if(tag==0x37fe0f&&m[4]==4&&r==0x0520&&a<=1&&!m[8])emit("auto_function",a,1,0);
 if(tag==0x37fe0f&&m[4]==13&&r==0x0120&&a<=1&&!m[8]&&le(m,9)==0x2664&&!m[13]&&le(m,14)==0x230f)emit("heating",a,1,0);
 switch((uint64_t(tag)<<24)|(m[4]<<16)|r){
 case 0x37fe0e086126ULL:if(t>0&&t<1000)emit("dhw_comfort",t,10,0);break;
 case 0x37fe0f056126ULL:if(t>0&&t<1000)emit("dhw_comfort",t,10,0);break;
 case 0x37fe0e086571ULL:if(t>0&&t<1000)emit("co_setting",t,10,0);break;
 case 0x37fe0f056571ULL:if(t>0&&t<1000)emit("co_setting",t,10,0);break;
 case 0x37fe0e086271ULL:if(t>0&&t<1000)emit("day",t,10,0);break;
 case 0x37fe0f056271ULL:if(t>0&&t<1000)emit("day",t,10,0);break;
 case 0x37fe0e086371ULL:if(t>0&&t<1000)emit("night",t,10,0);break;
 case 0x37fe0f056371ULL:if(t>0&&t<1000)emit("night",t,10,0);break;
 case 0x37fe0e05c028ULL:if(a<=2)emit("dhw_mode",a,1,0);break;
 case 0x37fe0f04c028ULL:if(a<=2)emit("dhw_mode",a,1,0);break;
 case 0x37fe0e05c679ULL:if(a<=3)emit("zone_mode",a,1,0);break;
 case 0x37fe0f04c679ULL:if(a<=3)emit("zone_mode",a,1,0);break;
 case 0x70fe20030990ULL:if(a<=1)emit("override",a,1,0);break;
 case 0x70fe20070990ULL:if(a<=1)emit("override",a,1,0);break;
 case 0x37fe0e086226ULL:if(t>0&&t<1000)emit("dhw_eco",t,10,0);break;
 case 0x37fe0f056226ULL:if(t>0&&t<1000)emit("dhw_eco",t,10,0);break;
 case 0x37fe0f040990ULL:if(a<=1)emit("override",a,1,0);break;
 case 0x37fe0e050990ULL:if(a<=1)emit("override",a,1,0);break;
 case 0x37fe0e050520ULL:if(a<=1)emit("auto_function",a,1,0);break;
 case 0x37fe0e050120ULL:if(a<=1)emit("heating",a,1,0);break;
 case 0x37fe0f040120ULL:if(a<=1)emit("heating",a,1,0);break;
 case 0x37fe0e086996ULL:if(t>=100&&t<=300)emit("room_setpoint",t,10,0);break;
 case 0x37fe0f056996ULL:if(t>=100&&t<=300)emit("room_setpoint",t,10,0);break;
 case 0x37fe0e050220ULL:if(a<=1)emit("dhw",a,1,0);break;
 case 0x37fe0f040220ULL:if(a<=1)emit("dhw",a,1,0);break;
 }
}

struct Register{const char* key;int id;};
constexpr Register reads[]={
 {"fan_speed",0x4013},
 {"dhw_power_limit",0x6229},
 {"ch_power_limit",0x6329},
 {"ch_power_min",0x6429},
 {"rated_kw",0x6829},
 {"power_6847",0x6847},
 {"pressure",0x7547},
 {"temp_7747",0x7747},
 {"ch_hours",0x4bd1},
 {"dhw_hours",0x4cd1},
 {"ignitions",0x42d8},
 {"pump_hours",0x42d2},
 {"valve_cycles",0x40d2},
 {"pump_cycles",0x44d2},
 {"fan_cycles",0x4cd2},
 {"gas_mod",0xc404},
 {"diverter",0xc012},
 {"flame_lifts",0x46d1},
 {"pump_max",0xc928},
 {"pump_min",0xca28},
 {"postrun",0xc227},
 {"pump_mode",0xc228},
 {"pump_pwm",0xc300},
};
struct Param{const char* key;int id,lo,hi,step;};
constexpr Param params[]={
 {"co_setting",0x6571,350,820,10},
 {"dhw_comfort",0x6126,400,650,10},
 {"dhw_eco",0x6226,100,450,10},
 {"day",0x6271,100,300,5},
 {"night",0x6371,100,300,5},
 {"dhw_mode",0xc028,0,2,0},
 {"zone_mode",0xc679,2,3,0},
 {"heating",0x0120,0,1,0},
 {"auto_function",0x0520,0,1,0},
 {"room_setpoint",0x0990,100,300,5},
 {"cancel_override",0x0990,0,0,0},
 {"dhw",0x0220,0,1,0},
};
inline Bytes command(const char* key,bool write,double x){
 if(!key)return {};
 if(!write){
  for(auto &r:reads)if(!strcmp(key,r.key))return {0x3c,0x20,0,2,uint8_t(r.id>>8),uint8_t(r.id)};
  if(!strcmp(key,"thermal_interval"))return {0xfe,0x20,1,2,0x71,0x2b};
  if(!strcmp(key,"antifreeze"))return {0xfe,0x20,1,2,0x64,0x26};
  if(!strcmp(key,"target"))return {0xfe,0x20,1,2,0x69,0x96};
 }
 for(auto &p:params)if(!strcmp(key,p.key)){
  uint8_t h=p.id>>8,l=p.id&255;
  if(!write)return {0xfe,0x20,1,2,h,l};
  if(!std::isfinite(x))return {};
  double n=p.step?x*10:x;
  if(n<p.lo||n>p.hi||n!=int(n)||(p.step&&int(n)%p.step))return {};
  if(!p.step)return {0xfe,0x20,0x20,3,h,l,uint8_t(n)};
  uint8_t a=int(n)&255,b=int(n)>>8;
  if(p.id==0x0990)return {0xfe,0x20,0x20,7,h,l,1,0x69,0x97,a,b};
  return {0xfe,0x20,0x20,4,h,l,a,b};
 }
 return {};
}
inline const char* ack(const Bytes& m){
 if(m.size()<8||m[0]!=255||m[1]!=254||m[2]!=32||m[3]!=32||m.size()!=5u+m[4])return nullptr;
 for(auto &p:params)if(m[5]*256+m[6]==p.id&&m[4]==(p.step?(p.id==0x0990?7:4):3))return p.key;
 return nullptr;
}
}
