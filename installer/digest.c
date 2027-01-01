/* Write the update files for a release. Commands:
     digest              hash the installer, and sign it when a key exists
     digest keygen       create the signing key and ide/update_key.h
     digest backup FILE  copy the private key to FILE
     digest restore FILE bring that copy back on another computer
     digest selftest     sign and verify with a temporary key
   The private key lives in the Windows key store of the current user. */
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <bcrypt.h>
#include <ncrypt.h>
#include <stdio.h>
#include <string.h>
#include "../version.h"
#include "../ide/update_key.h"
#include "../ide/signature.inc"
#define KEY_NAME L"VisualC release signing"
typedef struct { BCRYPT_ECCKEY_BLOB head; BYTE point[96]; } KeyBlob;
static int open_key(NCRYPT_PROV_HANDLE *store,NCRYPT_KEY_HANDLE *key) {
    return !NCryptOpenStorageProvider(store,MS_KEY_STORAGE_PROVIDER,0) && !NCryptOpenKey(*store,key,KEY_NAME,0,0);
}
/* A NULL name makes a temporary key that Windows never stores. */
static int make_key(NCRYPT_PROV_HANDLE store,PCWSTR name,NCRYPT_KEY_HANDLE *key) {
    DWORD policy=NCRYPT_ALLOW_EXPORT_FLAG|NCRYPT_ALLOW_PLAINTEXT_EXPORT_FLAG;
    return !NCryptCreatePersistedKey(store,key,BCRYPT_ECDSA_P256_ALGORITHM,name,0,0) &&
        !NCryptSetProperty(*key,NCRYPT_EXPORT_POLICY_PROPERTY,(PBYTE)&policy,sizeof policy,NCRYPT_PERSIST_FLAG) && !NCryptFinalizeKey(*key,0);
}
static int public_half(NCRYPT_KEY_HANDLE key,BYTE *out) {
    KeyBlob blob; DWORD n=0;
    if(NCryptExportKey(key,0,BCRYPT_ECCPUBLIC_BLOB,NULL,(PBYTE)&blob,sizeof blob,&n,0) || blob.head.cbKey!=32) return 0;
    memcpy(out,blob.point,64); return 1;
}
static int sign(NCRYPT_KEY_HANDLE key,const char *version,const char *digest,char *out) {
    char text[120]; BYTE hash[32],sig[64]; DWORD n=0;
    int len=sprintf(text,"VisualC %s %s",version,digest);
    if(!sha256(text,(ULONG)len,hash) || NCryptSignHash(key,NULL,hash,32,sig,64,&n,0) || n!=64) return 0;
    for(int i=0;i<64;i++) sprintf(out+2*i,"%02x",sig[i]);
    return 1;
}
static int write_header(const BYTE *point) {
    FILE *f=fopen("ide/update_key.h","wb");
    if(!f) return 0;
    fputs("/* Public half of the release signing key, written by installer\\keygen.cmd.\n"
        "   While it is zero, updates are checked by SHA-256 only. */\nstatic const unsigned char updateKey[64]={",f);
    for(int i=0;i<64;i++) fprintf(f,"%s%u",i?i%16?",":",\n    ":"\n    ",point[i]);
    fputs("\n};\n",f); return !fclose(f);
}
static int fail(const char *why) { fprintf(stderr,"%s\n",why); return 1; }
static int selftest(void) {
    NCRYPT_PROV_HANDLE store=0; NCRYPT_KEY_HANDLE key=0; BYTE point[64]; char sig[129],digest[65];
    memset(digest,'a',64); digest[64]=0;
    if(NCryptOpenStorageProvider(&store,MS_KEY_STORAGE_PROVIDER,0) || !make_key(store,NULL,&key) || !public_half(key,point) || !sign(key,"1.2.3",digest,sig)) return fail("Cannot sign");
    if(!verify_release(point,"1.2.3",digest,sig)) return fail("A valid signature was rejected");
    if(verify_release(point,"1.2.4",digest,sig)) return fail("A changed version was accepted");
    digest[5]='b'; if(verify_release(point,"1.2.3",digest,sig)) return fail("A changed digest was accepted");
    puts("Signing test passed"); return 0;
}
static int key_command(const char *what,const char *file) {
    NCRYPT_PROV_HANDLE store=0; NCRYPT_KEY_HANDLE key=0; BYTE point[64]; KeyBlob blob; DWORD n=0;
    int exists=open_key(&store,&key);
    if(!store) return fail("Cannot open the Windows key store");
    if(!strcmp(what,"backup")) {
        if(!exists || NCryptExportKey(key,0,BCRYPT_ECCPRIVATE_BLOB,NULL,(PBYTE)&blob,sizeof blob,&n,0)) return fail("No signing key to copy");
        FILE *f=fopen(file,"wbx"); if(!f) return fail("Cannot create the file, or it already exists");
        int ok=fwrite(&blob,1,n,f)==n; ok=!fclose(f) && ok; SecureZeroMemory(&blob,sizeof blob);
        return ok?puts("Keep this file offline. Anyone who has it can sign updates."),0:fail("Cannot write the file");
    }
    if(exists) return fail("A signing key already exists. It was not changed.");
    if(!strcmp(what,"restore")) {
        FILE *f=fopen(file,"rb"); if(!f) return fail("Cannot read the file");
        n=(DWORD)fread(&blob,1,sizeof blob,f); fclose(f);
        BCryptBuffer part={(ULONG)sizeof KEY_NAME,NCRYPTBUFFER_PKCS_KEY_NAME,KEY_NAME}; BCryptBufferDesc name={BCRYPTBUFFER_VERSION,1,&part};
        int ok=n==sizeof blob && !NCryptImportKey(store,0,BCRYPT_ECCPRIVATE_BLOB,&name,&key,(PBYTE)&blob,n,0);
        SecureZeroMemory(&blob,sizeof blob);
        if(!ok) return fail("This is not a signing key backup");
    } else if(!make_key(store,KEY_NAME,&key)) return fail("Cannot create the signing key");
    if(!public_half(key,point) || !write_header(point)) return fail("Cannot write ide/update_key.h");
    puts("Wrote ide/update_key.h. Commit it and rebuild before packaging."); return 0;
}
int main(int argc,char **argv) {
    if(argc==2 && !strcmp(argv[1],"selftest")) return selftest();
    if(argc==2 && !strcmp(argv[1],"keygen")) return key_command("keygen",NULL);
    if(argc==3 && (!strcmp(argv[1],"backup") || !strcmp(argv[1],"restore"))) return key_command(argv[1],argv[2]);
    if(argc!=1) return fail("Use keygen, backup FILE, restore FILE or selftest");
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    FILE *in=fopen("installer/output/VisualC-Setup-x64.exe","rb");
    if(!in || BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0 ||
        BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)<0) return 1;
    static BYTE data[65536]; BYTE digest[32]; char hex[65],sig[129];
    size_t n;
    while((n=fread(data,1,sizeof data,in))!=0)
        if(BCryptHashData(hash,data,(ULONG)n,0)<0) return 2;
    if(ferror(in) || fclose(in) || BCryptFinishHash(hash,digest,sizeof digest,0)<0) return 3;
    BCryptDestroyHash(hash); BCryptCloseAlgorithmProvider(alg,0);
    for(int j=0;j<32;j++) sprintf(hex+2*j,"%02x",digest[j]);
    FILE *out=fopen("installer/output/VisualC.update","wb");
    if(!out) return 4;
    fprintf(out,"%s %s\n",VC_VERSION,hex);
    if(ferror(out) || fclose(out)) return 4;
    remove("installer/output/VisualC.signed");
    if(!has_key(updateKey)) { puts("No signing key. Updates are checked by SHA-256 only."); return 0; }
    /* Installed copies with a key accept nothing else, so stop here
       instead of publishing a release they would refuse. */
    NCRYPT_PROV_HANDLE store=0; NCRYPT_KEY_HANDLE key=0;
    if(!open_key(&store,&key)) return fail("This computer does not have the release signing key");
    if(!sign(key,VC_VERSION,hex,sig) || !verify_release(updateKey,VC_VERSION,hex,sig)) return fail("The signing key does not match ide/update_key.h");
    out=fopen("installer/output/VisualC.signed","wb");
    if(!out) return 4;
    fprintf(out,"%s %s %s\n",VC_VERSION,hex,sig);
    return ferror(out) || fclose(out)?4:0;
}
