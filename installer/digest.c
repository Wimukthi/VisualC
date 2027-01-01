#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include "../version.h"
int main(void) {
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    FILE *in=fopen("installer/output/VisualC-Setup-x64.exe","rb");
    if(!in || BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0 ||
        BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)<0) return 1;
    BYTE data[65536],digest[32];
    size_t n;
    while((n=fread(data,1,sizeof data,in))!=0)
        if(BCryptHashData(hash,data,(ULONG)n,0)<0) return 2;
    if(ferror(in) || fclose(in) || BCryptFinishHash(hash,digest,sizeof digest,0)<0) return 3;
    BCryptDestroyHash(hash); BCryptCloseAlgorithmProvider(alg,0);
    FILE *out=fopen("installer/output/VisualC.update","wb");
    if(!out) return 4;
    fprintf(out,"%s ",VC_VERSION);
    for(int j=0;j<32;j++) fprintf(out,"%02x",digest[j]);
    fputc('\n',out); return ferror(out) || fclose(out);
}
