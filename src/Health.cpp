#include <esp_attr.h>
#include <esp_system.h>
#include <esp_private/panic_internal.h>
#include <riscv/rvruntime-frames.h>
#include <esp_heap_caps.h>
#include <cJSON.h>
#include <cstdio>
namespace {
struct Snapshot {
 uint32_t magic,kind,pc,ra,cause,stage,trace[12];
};
RTC_NOINIT_ATTR static volatile Snapshot rtc;
static Snapshot prev{};
constexpr uint32_t magic=0x41524933;
}
extern "C" void __real_esp_panic_handler(panic_info_t*);
extern "C" void IRAM_ATTR __wrap_esp_panic_handler(panic_info_t* info){
 if(info && info->frame){
  auto *f=static_cast<const RvExcFrame*>(info->frame);
  rtc.kind=info->exception+1;
  rtc.pc=f->mepc;rtc.ra=f->ra;rtc.cause=f->mcause;
  uint32_t sp=f->sp;
  if(sp>=0x3fc80000 && sp<0x3fce0000-1024 && (sp&3)==0){
   auto p=reinterpret_cast<volatile const uint32_t*>(sp);
   for(int i=0,j=0;i<256&&j<12;i++){
    uint32_t a=p[i];
    if((a>=0x42000000&&a<0x42200000)||(a>=0x40380000&&a<0x403e0000))rtc.trace[j++]=a;
   }
  }
  rtc.magic=magic;
 }
 __real_esp_panic_handler(info);
}
extern "C" void healthBoot(){
 if(rtc.magic==magic && esp_reset_reason()!=ESP_RST_POWERON){
  prev.kind=rtc.kind;prev.pc=rtc.pc;prev.ra=rtc.ra;prev.cause=rtc.cause;prev.stage=rtc.stage;
  for(int i=0;i<12;i++)prev.trace[i]=rtc.trace[i];
 }
 rtc.magic=0;rtc.stage=0;rtc.kind=0;rtc.pc=0;rtc.ra=0;rtc.cause=0;
 for(int i=0;i<12;i++)rtc.trace[i]=0;
 rtc.magic=magic;
}
void healthStage(unsigned n){rtc.stage=n;}
#include <atomic>
static std::atomic<unsigned> busDrops{0},mqttErrors{0};
void countBusDrop(){busDrops.fetch_add(1,std::memory_order_relaxed);}
void countMqttError(){mqttErrors.fetch_add(1,std::memory_order_relaxed);}
void healthJson(cJSON* doc){
 cJSON_AddNumberToObject(doc,"bus_drops",busDrops.load());
 cJSON_AddNumberToObject(doc,"mqtt_errors",mqttErrors.load());
 cJSON_AddNumberToObject(doc,"reason",esp_reset_reason());
 cJSON_AddNumberToObject(doc,"min_heap",esp_get_minimum_free_heap_size());
 cJSON_AddNumberToObject(doc,"largest",heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
 cJSON_AddNumberToObject(doc,"last_http",prev.stage);
 if(prev.kind){
  char buf[180];
  int n=snprintf(buf,sizeof(buf),"%lu %lu %08lx %08lx",(unsigned long)prev.kind,(unsigned long)prev.cause,(unsigned long)prev.pc,(unsigned long)prev.ra);
  for(unsigned a:prev.trace)if(a&&n>0&&n<160)n+=snprintf(buf+n,sizeof(buf)-n," %08x",a);
  cJSON_AddStringToObject(doc,"fault",buf);
 }
}
