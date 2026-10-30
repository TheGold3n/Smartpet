#pragma once
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <wincrypt.h>
#include <cstdint>
#include <cstring>
#include <vector>
#include <cassert>
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"crypt32.lib")
inline void esp_fill_random(void* p,size_t n){assert(BCryptGenRandom(nullptr,(PUCHAR)p,(ULONG)n,BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0);}
struct mbedtls_md_context_t{};
inline constexpr int MBEDTLS_MD_SHA256=1,MBEDTLS_CIPHER_ID_AES=1,MBEDTLS_GCM_ENCRYPT=1;
inline void mbedtls_md_init(mbedtls_md_context_t*){}
inline const void* mbedtls_md_info_from_type(int){return (void*)1;}
inline int mbedtls_md_setup(mbedtls_md_context_t*,const void*,int){return 0;}
inline void mbedtls_md_free(mbedtls_md_context_t*){}
inline int mbedtls_pkcs5_pbkdf2_hmac(mbedtls_md_context_t*,const unsigned char* pass,size_t plen,const unsigned char* salt,size_t slen,unsigned iter,size_t n,unsigned char* out){
 BCRYPT_ALG_HANDLE h=nullptr; if(BCryptOpenAlgorithmProvider(&h,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG))return -1;
 auto rc=BCryptDeriveKeyPBKDF2(h,(PUCHAR)pass,(ULONG)plen,(PUCHAR)salt,(ULONG)slen,iter,out,(ULONG)n,0);
 BCryptCloseAlgorithmProvider(h,0);return rc? -1:0;
}
struct mbedtls_gcm_context{unsigned char key[32];};
inline void mbedtls_gcm_init(mbedtls_gcm_context*){}
inline void mbedtls_gcm_free(mbedtls_gcm_context*){}
inline int mbedtls_gcm_setkey(mbedtls_gcm_context* c,int,const unsigned char* key,unsigned bits){if(bits!=256)return -1;memcpy(c->key,key,32);return 0;}
inline int gcm(mbedtls_gcm_context* c,bool encrypt,size_t n,const unsigned char* iv,size_t ivn,const unsigned char* aad,size_t aadn,const unsigned char* in,unsigned char* out,size_t tagn,unsigned char* tag){
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_KEY_HANDLE key=nullptr;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_AES_ALGORITHM,nullptr,0))return -1;
 auto rc=BCryptSetProperty(alg,BCRYPT_CHAINING_MODE,(PUCHAR)BCRYPT_CHAIN_MODE_GCM,sizeof(BCRYPT_CHAIN_MODE_GCM),0);
 if(!rc)rc=BCryptGenerateSymmetricKey(alg,&key,nullptr,0,c->key,32,0);
 BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;BCRYPT_INIT_AUTH_MODE_INFO(info);
 info.pbNonce=(PUCHAR)iv;info.cbNonce=(ULONG)ivn;info.pbAuthData=(PUCHAR)aad;info.cbAuthData=(ULONG)aadn;info.pbTag=tag;info.cbTag=(ULONG)tagn;ULONG written=0;
 if(!rc)rc=encrypt?BCryptEncrypt(key,(PUCHAR)in,(ULONG)n,&info,nullptr,0,out,(ULONG)n,&written,0):BCryptDecrypt(key,(PUCHAR)in,(ULONG)n,&info,nullptr,0,out,(ULONG)n,&written,0);
 if(key)BCryptDestroyKey(key);BCryptCloseAlgorithmProvider(alg,0);return rc? -1:0;
}
inline int mbedtls_gcm_crypt_and_tag(mbedtls_gcm_context* c,int,size_t n,const unsigned char* iv,size_t ivn,const unsigned char* aad,size_t aadn,const unsigned char* in,unsigned char* out,size_t tagn,unsigned char* tag){return gcm(c,true,n,iv,ivn,aad,aadn,in,out,tagn,tag);}
inline int mbedtls_gcm_auth_decrypt(mbedtls_gcm_context* c,size_t n,const unsigned char* iv,size_t ivn,const unsigned char* aad,size_t aadn,const unsigned char* tag,size_t tagn,const unsigned char* in,unsigned char* out){return gcm(c,false,n,iv,ivn,aad,aadn,in,out,tagn,(unsigned char*)tag);}
inline int mbedtls_base64_encode(unsigned char* out,size_t cap,size_t* count,const unsigned char* in,size_t n){DWORD size=(DWORD)cap;if(!CryptBinaryToStringA(in,(DWORD)n,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,(char*)out,&size))return -1;*count=size;return 0;}
inline int mbedtls_base64_decode(unsigned char* out,size_t cap,size_t* count,const unsigned char* in,size_t n){DWORD size=(DWORD)cap;if(!CryptStringToBinaryA((const char*)in,(DWORD)n,CRYPT_STRING_BASE64,out,&size,nullptr,nullptr))return -1;*count=size;return 0;}
inline void mbedtls_platform_zeroize(void* p,size_t n){SecureZeroMemory(p,n);}

inline int mbedtls_pkcs5_pbkdf2_hmac_ext(int,const unsigned char* pass,size_t plen,const unsigned char* salt,size_t slen,unsigned iter,size_t n,unsigned char* out){return mbedtls_pkcs5_pbkdf2_hmac(nullptr,pass,plen,salt,slen,iter,n,out);}
