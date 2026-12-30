#pragma once
#include <esp_flash.h>
#include <nvs_flash.h>
extern "C" esp_err_t __real_esp_flash_read(esp_flash_t*,void*,uint32_t,uint32_t);
extern "C" esp_err_t __wrap_esp_flash_read(esp_flash_t *chip,void *buf,uint32_t off,uint32_t len){
  if (esp_flash_default_chip && (!chip || chip==esp_flash_default_chip)) {
    esp_flash_t single=*esp_flash_default_chip;
    single.read_mode=SPI_FLASH_FASTRD;
    return __real_esp_flash_read(&single,buf,off,len);
  }
  return __real_esp_flash_read(chip,buf,off,len);
}
// Do not let Arduino erase NVS on an initialization error.
extern "C" esp_err_t __real_nvs_flash_init(void);
extern "C" esp_err_t __wrap_nvs_flash_init(void){
  esp_err_t e=__real_nvs_flash_init();
  if(e==ESP_ERR_NVS_NO_FREE_PAGES || e==ESP_ERR_NVS_NEW_VERSION_FOUND) return ESP_FAIL;
  return e;
}
