/* Shared by the IDE, which verifies, and installer\digest.c, which signs.
   A release line is "version sha256 signature". The signature is ECDSA on
   P-256 over the text "VisualC version sha256". */
static int sha256(const void *data,ULONG size,BYTE *out) {
    BCRYPT_ALG_HANDLE alg=NULL; BCRYPT_HASH_HANDLE hash=NULL;
    int ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0 && BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)>=0 &&
        BCryptHashData(hash,(PUCHAR)data,size,0)>=0 && BCryptFinishHash(hash,out,32,0)>=0;
    if(hash) BCryptDestroyHash(hash);
    if(alg) BCryptCloseAlgorithmProvider(alg,0);
    return ok;
}
static int has_key(const BYTE *key) {
    for(int i=0;i<64;i++) if(key[i]) return 1;
    return 0;
}
static int verify_release(const BYTE *key,const char *version,const char *digest,const char *signature) {
    struct { BCRYPT_ECCKEY_BLOB head; BYTE point[64]; } blob={{BCRYPT_ECDSA_PUBLIC_P256_MAGIC,32},{0}};
    char text[120]; BYTE hash[32],sig[64]; unsigned value;
    BCRYPT_ALG_HANDLE alg=NULL; BCRYPT_KEY_HANDLE handle=NULL;
    if(strlen(signature)!=128 || strlen(version)>20 || strlen(digest)!=64) return 0;
    for(int i=0;i<64;i++) { if(sscanf(signature+2*i,"%2x",&value)!=1) return 0; sig[i]=(BYTE)value; }
    memcpy(blob.point,key,64);
    int n=sprintf(text,"VisualC %s %s",version,digest);
    int ok=sha256(text,(ULONG)n,hash) && BCryptOpenAlgorithmProvider(&alg,BCRYPT_ECDSA_P256_ALGORITHM,NULL,0)>=0 &&
        BCryptImportKeyPair(alg,NULL,BCRYPT_ECCPUBLIC_BLOB,&handle,(PUCHAR)&blob,sizeof blob,0)>=0 &&
        BCryptVerifySignature(handle,NULL,hash,32,sig,64,0)>=0;
    if(handle) BCryptDestroyKey(handle);
    if(alg) BCryptCloseAlgorithmProvider(alg,0);
    return ok;
}
