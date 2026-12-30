#pragma once
#include <esp_ota_ops.h>
#include <esp_app_desc.h>
#include <nvs.h>
#include <esp_timer.h>
#include <esp_system.h>
#include <cstring>

#include "c2_reader.h"
bool EspPrepRestartToSafeBoot(void);
namespace c2trial {
enum class State { Layout, Timer, Mapping, Selection, Readback, Start, Armed, InvalidSafe, Confirmed };
static State state = State::Layout;
static esp_timer_handle_t timer;
static constexpr uint64_t window_us = 300000000;
static void restart(void*) { esp_restart(); }

static bool matches(const esp_partition_t *p, int type, int subtype,
                    unsigned offset, unsigned size, const char *label) {
  return p && p->type == type && p->subtype == subtype && p->address == offset &&
         p->size == size && !strcmp(p->label, label) && !p->encrypted;
}

static bool mapped(const esp_partition_t *p, bool require_blank) {
  const void *ptr = nullptr;
  esp_partition_mmap_handle_t handle;
  if (esp_partition_mmap(p, 0, p->size, ESP_PARTITION_MMAP_DATA, &ptr, &handle) != ESP_OK)
    return false;
  auto b = static_cast<const volatile unsigned char *>(ptr);
  bool blank = true;
  for (unsigned i=0; i<p->size; ++i) {
    if (b[i] != 0xff) { blank = false; break; }
  }
  esp_partition_munmap(handle);
  return blank == require_blank;
}

static bool receipt(bool save) {
  const auto *desc = esp_app_get_description();
  if (!desc) return false;
  nvs_handle_t handle;
  if (nvs_open("c2trial",save?NVS_READWRITE:NVS_READONLY,&handle)!=ESP_OK) return false;
  const auto *id = desc->app_elf_sha256;
  uint8_t actual[32]={};
  size_t len=sizeof(actual);
  bool ok = !save || (nvs_set_blob(handle,"accepted",id,32)==ESP_OK && nvs_commit(handle)==ESP_OK);
  ok = ok && nvs_get_blob(handle,"accepted",actual,&len)==ESP_OK &&
       len==32 && !memcmp(actual,id,32);
  nvs_close(handle);
  return ok;
}
static void confirm() {
  if (state!=State::Armed || esp_timer_get_time()>=270000000LL) return;
  const auto *run=esp_ota_get_running_partition();
  if (!run || esp_ota_set_boot_partition(run)!=ESP_OK) return;
  if (esp_ota_get_boot_partition()!=run || !receipt(true)) {
    EspPrepRestartToSafeBoot();
    return;
  }
  if (esp_timer_stop(timer)==ESP_OK) state=State::Confirmed;
}

static State prepare() {
  const auto *run = esp_ota_get_running_partition();
  const auto *safe = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
  const auto *meta = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, nullptr);
  if (esp_ota_get_app_partition_count() != 1 ||
      !matches(run,0,16,0xe0000,0x2d0000,"app0") ||
      !matches(safe,0,0,0x10000,0xd0000,"safeboot") ||
      !matches(meta,1,0,0xe000,0x2000,"otadata")) return State::Layout;
  if (receipt(false) && esp_ota_get_boot_partition()==run) return State::Confirmed;
  esp_timer_create_args_t args{};
  args.callback = restart;
  args.name = "c2return";
  if (esp_timer_create(&args,&timer) != ESP_OK) return State::Timer;
  if (!mapped(meta,false)) return State::Mapping;
  if (!validSafe(safe)) return State::InvalidSafe;
  if (!EspPrepRestartToSafeBoot()) return State::Selection;
  if (!mapped(meta,true) || esp_ota_get_boot_partition() != safe) return State::Readback;
  if (esp_timer_start_once(timer,window_us) != ESP_OK) return State::Start;
  return State::Armed;
}
}
