#include "md5.h"

#include <string.h>

#define F(x, y, z) (((x) & (y)) | (~(x) & (z)))

#define G(x, y, z) (((x) & (z)) | ((y) & ~(z)))

#define H(x, y, z) ((x) ^ (y) ^ (z))

#define I(x, y, z) ((y) ^ ((x) | ~(z)))

#define LEFTROTATE(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

#define FF(a, b, c, d, x, s, ac)                  \
    do                                            \
    {                                             \
        (a) += F(b, c, d) + (x) + (uint32_t)(ac); \
        (a) = LEFTROTATE(a, s);                   \
        (a) += (b);                               \
    } while (0)

#define GG(a, b, c, d, x, s, ac)                  \
    do                                            \
    {                                             \
        (a) += G(b, c, d) + (x) + (uint32_t)(ac); \
        (a) = LEFTROTATE(a, s);                   \
        (a) += (b);                               \
    } while (0)

#define HH(a, b, c, d, x, s, ac)                  \
    do                                            \
    {                                             \
        (a) += H(b, c, d) + (x) + (uint32_t)(ac); \
        (a) = LEFTROTATE(a, s);                   \
        (a) += (b);                               \
    } while (0)

#define II(a, b, c, d, x, s, ac)                  \
    do                                            \
    {                                             \
        (a) += I(b, c, d) + (x) + (uint32_t)(ac); \
        (a) = LEFTROTATE(a, s);                   \
        (a) += (b);                               \
    } while (0)

void MD5_Init(MD5_CTX *ctx)
{

    ctx->total[0] = 0;
    ctx->total[1] = 0;

    ctx->state[0] = 0x67452301;
    ctx->state[1] = 0xEFCDAB89;
    ctx->state[2] = 0x98BADCFE;
    ctx->state[3] = 0x10325476;
}

static void md5_process_block(MD5_CTX *ctx, const uint8_t block[64])
{

    uint32_t a = ctx->state[0];
    uint32_t b = ctx->state[1];
    uint32_t c = ctx->state[2];
    uint32_t d = ctx->state[3];

    uint32_t M[16];
    for (int i = 0; i < 16; i++)
    {
        M[i] = (uint32_t)block[i * 4] | ((uint32_t)block[i * 4 + 1] << 8) | ((uint32_t)block[i * 4 + 2] << 16) | ((uint32_t)block[i * 4 + 3] << 24);
    }

    FF(a, b, c, d, M[0], 7, 0xD76AA478);
    FF(d, a, b, c, M[1], 12, 0xE8C7B756);
    FF(c, d, a, b, M[2], 17, 0x242070DB);
    FF(b, c, d, a, M[3], 22, 0xC1BDCEEE);
    FF(a, b, c, d, M[4], 7, 0xF57C0FAF);
    FF(d, a, b, c, M[5], 12, 0x4787C62A);
    FF(c, d, a, b, M[6], 17, 0xA8304613);
    FF(b, c, d, a, M[7], 22, 0xFD469501);
    FF(a, b, c, d, M[8], 7, 0x698098D8);
    FF(d, a, b, c, M[9], 12, 0x8B44F7AF);
    FF(c, d, a, b, M[10], 17, 0xFFFF5BB1);
    FF(b, c, d, a, M[11], 22, 0x895CD7BE);
    FF(a, b, c, d, M[12], 7, 0x6B901122);
    FF(d, a, b, c, M[13], 12, 0xFD987193);
    FF(c, d, a, b, M[14], 17, 0xA679438E);
    FF(b, c, d, a, M[15], 22, 0x49B40821);

    GG(a, b, c, d, M[1], 5, 0xF61E2562);
    GG(d, a, b, c, M[6], 9, 0xC040B340);
    GG(c, d, a, b, M[11], 14, 0x265E5A51);
    GG(b, c, d, a, M[0], 20, 0xE9B6C7AA);
    GG(a, b, c, d, M[5], 5, 0xD62F105D);
    GG(d, a, b, c, M[10], 9, 0x02441453);
    GG(c, d, a, b, M[15], 14, 0xD8A1E681);
    GG(b, c, d, a, M[4], 20, 0xE7D3FBC8);
    GG(a, b, c, d, M[9], 5, 0x21E1CDE6);
    GG(d, a, b, c, M[14], 9, 0xC33707D6);
    GG(c, d, a, b, M[3], 14, 0xF4D50D87);
    GG(b, c, d, a, M[8], 20, 0x455A14ED);
    GG(a, b, c, d, M[13], 5, 0xA9E3E905);
    GG(d, a, b, c, M[2], 9, 0xFCEFA3F8);
    GG(c, d, a, b, M[7], 14, 0x676F02D9);
    GG(b, c, d, a, M[12], 20, 0x8D2A4C8A);

    HH(a, b, c, d, M[5], 4, 0xFFFA3942);
    HH(d, a, b, c, M[8], 11, 0x8771F681);
    HH(c, d, a, b, M[11], 16, 0x6D9D6122);
    HH(b, c, d, a, M[14], 23, 0xFDE5380C);
    HH(a, b, c, d, M[1], 4, 0xA4BEEA44);
    HH(d, a, b, c, M[4], 11, 0x4BDECFA9);
    HH(c, d, a, b, M[7], 16, 0xF6BB4B60);
    HH(b, c, d, a, M[10], 23, 0xBEBFBC70);
    HH(a, b, c, d, M[13], 4, 0x289B7EC6);
    HH(d, a, b, c, M[0], 11, 0xEAA127FA);
    HH(c, d, a, b, M[3], 16, 0xD4EF3085);
    HH(b, c, d, a, M[6], 23, 0x04881D05);
    HH(a, b, c, d, M[9], 4, 0xD9D4D039);
    HH(d, a, b, c, M[12], 11, 0xE6DB99E5);
    HH(c, d, a, b, M[15], 16, 0x1FA27CF8);
    HH(b, c, d, a, M[2], 23, 0xC4AC5665);

    II(a, b, c, d, M[0], 6, 0xF4292244);
    II(d, a, b, c, M[7], 10, 0x432AFF97);
    II(c, d, a, b, M[14], 15, 0xAB9423A7);
    II(b, c, d, a, M[5], 21, 0xFC93A039);
    II(a, b, c, d, M[12], 6, 0x655B59C3);
    II(d, a, b, c, M[3], 10, 0x8F0CCC92);
    II(c, d, a, b, M[10], 15, 0xFFEFF47D);
    II(b, c, d, a, M[1], 21, 0x85845DD1);
    II(a, b, c, d, M[8], 6, 0x6FA87E4F);
    II(d, a, b, c, M[15], 10, 0xFE2CE6E0);
    II(c, d, a, b, M[6], 15, 0xA3014314);
    II(b, c, d, a, M[13], 21, 0x4E0811A1);
    II(a, b, c, d, M[4], 6, 0xF7537E82);
    II(d, a, b, c, M[11], 10, 0xBD3AF235);
    II(c, d, a, b, M[2], 15, 0x2AD7D2BB);
    II(b, c, d, a, M[9], 21, 0xEB86D391);

    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
}

void MD5_Update(MD5_CTX *ctx, const uint8_t *data, uint32_t len)
{

    uint32_t fill = ctx->total[0] & 0x3F;

    ctx->total[0] += len;

    if (ctx->total[0] < len)
        ctx->total[1]++;

    if (fill > 0)
    {

        uint32_t left = 64 - fill;
        if (len < left)
        {

            memcpy(ctx->buffer + fill, data, len);
            return;
        }

        memcpy(ctx->buffer + fill, data, left);
        md5_process_block(ctx, ctx->buffer);

        data += left;
        len -= left;
    }

    while (len >= 64)
    {
        md5_process_block(ctx, data);
        data += 64;
        len -= 64;
    }

    if (len > 0)
        memcpy(ctx->buffer, data, len);
}

void MD5_Final(uint8_t digest[MD5_HASH_SIZE], MD5_CTX *ctx)
{

    uint32_t fill = ctx->total[0] & 0x3F;
    uint32_t pad_len = (fill < 56) ? (56 - fill) : (120 - fill);

    uint8_t padding[64] = {0x80};

    uint64_t bits = (uint64_t)ctx->total[1] * 8 * 0x100000000ULL + (uint64_t)ctx->total[0] * 8;

    MD5_Update(ctx, padding, pad_len);

    uint8_t len_buf[8];
    for (int i = 0; i < 8; i++)
        len_buf[i] = (uint8_t)(bits >> (i * 8));
    MD5_Update(ctx, len_buf, 8);

    for (int i = 0; i < 4; i++)
    {
        digest[i * 4 + 0] = (uint8_t)(ctx->state[i]);
        digest[i * 4 + 1] = (uint8_t)(ctx->state[i] >> 8);
        digest[i * 4 + 2] = (uint8_t)(ctx->state[i] >> 16);
        digest[i * 4 + 3] = (uint8_t)(ctx->state[i] >> 24);
    }
}

void MD5_Compute(const uint8_t *data, uint32_t len, uint8_t digest[MD5_HASH_SIZE])
{

    MD5_CTX ctx;
    MD5_Init(&ctx);
    MD5_Update(&ctx, data, len);
    MD5_Final(digest, &ctx);
}

void MD5_HexStr(const uint8_t digest[MD5_HASH_SIZE], char hex_out[33])
{

    static const char hex_chars[] = "0123456789abcdef";

    for (int i = 0; i < MD5_HASH_SIZE; i++)
    {
        hex_out[i * 2] = hex_chars[digest[i] >> 4];
        hex_out[i * 2 + 1] = hex_chars[digest[i] & 0x0F];
    }

    hex_out[32] = '\0';
}
