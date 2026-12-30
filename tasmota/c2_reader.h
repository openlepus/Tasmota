#pragma once
#include <esp_image_format.h>

// Route only reads made by this task during the Safeboot check.
namespace c2trial {
static thread_local const esp_partition_t *checking = nullptr;
static thread_local unsigned hits = 0;
}
extern "C" esp_err_t __real_bootloader_flash_read(size_t,void*,size_t,bool);
extern "C" esp_err_t __wrap_bootloader_flash_read(size_t src,void *dst,size_t n,bool decrypt) {
  const auto *p = c2trial::checking;
  if (!p) return __real_bootloader_flash_read(src,dst,n,decrypt);
  if (!decrypt || !dst || !n || src < p->address || n > p->size ||
      src - p->address > p->size - n) return ESP_ERR_INVALID_ARG;
  const void *view = nullptr;
  esp_partition_mmap_handle_t h;
  esp_err_t err = esp_partition_mmap(p,src-p->address,n,ESP_PARTITION_MMAP_DATA,&view,&h);
  if (err != ESP_OK) return err;
  memcpy(dst,view,n);
  esp_partition_munmap(h);
  ++c2trial::hits;
  return ESP_OK;
}
namespace c2trial {
static bool validSafe(const esp_partition_t *p) {
  esp_partition_pos_t pos = {p->address,p->size};
  esp_image_metadata_t info{};
  hits=0;
  checking=p;
  esp_err_t result=esp_image_verify(ESP_IMAGE_VERIFY,&pos,&info);
  checking=nullptr;
  return result==ESP_OK && hits>0 && info.image.magic==0xe9 &&
         info.image.chip_id==12 && info.image.hash_appended==1 &&
         info.image_len>=56 && info.image_len<=p->size;
}
}
