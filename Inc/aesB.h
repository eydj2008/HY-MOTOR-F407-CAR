
//aesB.h

#ifndef MY_AES_H
#define MY_AES_H

#define  DEBUGA                  3
#define  V300

#define  HEAD_BYTE_VAL           16
#define  AES_BLOCKSIZE           16

/**
 * 参数 p: 明文的字符串数组。
 * 参数 plen: 明文的长度,长度必须为16的倍数。
 * 参数 key: 密钥的字符串数组。
 */
int aes(char *p, int plen, char *key);

/**
 * 参数 c: 密文的字符串数组。
 * 参数 clen: 密文的长度,长度必须为16的倍数。
 * 参数 key: 密钥的字符串数组。
 */
int deAes(char *c, int clen, char *key);


void MessageBoxFunc(char *str, u32 x);

#endif


