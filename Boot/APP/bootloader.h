#ifndef __BOOTLOADER_H
#define __BOOTLOADER_H

#include <stdint.h>

void BootLoader_Run(void);

void Jump_to_APP(uint32_t app_addr);

#endif
