#ifndef _MD5_H
#define _MD5_H

#ifdef __cplusplus
extern "C" {
#endif

/* MD5 context. */
typedef struct {
    unsigned long state[4];        /* state (ABCD) */
    unsigned long count[2];        /* number of bits, modulo 2^64 (lsb first) */
    unsigned char buffer[64];      /* input buffer */
} MD5_CTX;

void MD5_InitEx(MD5_CTX* ctx);
void MD5_UpdateEx(MD5_CTX * ctx, const unsigned char*buf, unsigned int len);
void MD5_FinalEx(MD5_CTX *ctx, unsigned char hash[16]);
unsigned char* MD5(unsigned char * buf, unsigned int len, unsigned char hash [16]);

#ifdef __cplusplus
extern "C" {
#endif

#endif
