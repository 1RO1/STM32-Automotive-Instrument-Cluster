#ifndef __MD5_H
#define __MD5_H

#include <stdint.h>

#define MD5_HASH_SIZE 16

typedef struct
{
    uint32_t total[2];

    uint32_t state[4];

    uint8_t buffer[64];

} MD5_CTX;

void MD5_Init(MD5_CTX *ctx);

void MD5_Update(MD5_CTX *ctx, const uint8_t *data, uint32_t len);

void MD5_Final(uint8_t digest[MD5_HASH_SIZE], MD5_CTX *ctx);

void MD5_Compute(const uint8_t *data, uint32_t len, uint8_t digest[MD5_HASH_SIZE]);

void MD5_HexStr(const uint8_t digest[MD5_HASH_SIZE], char hex_out[33]);

#endif
