#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
  #include <windows.h>
  #include <wincrypt.h>
  #pragma comment(lib, "advapi32.lib")
#else
  /* OpenSSL EVP included inside compute helpers */
#endif

/* ── portable hash context ── */
typedef enum { ALG_MD5, ALG_SHA1, ALG_SHA256, ALG_SHA512, ALG_ALL } Algorithm;

/* ── result buffer sizes ── */
#define MD5_HEX    33
#define SHA1_HEX   41
#define SHA256_HEX 65
#define SHA512_HEX 129

/* ═══════════════════════════════════════════════════
   HASH COMPUTATION
   ═══════════════════════════════════════════════════ */

#ifdef _WIN32
/* ---------- Windows CryptoAPI helpers ---------- */
static int win_hash(ALG_ID algId, const unsigned char *data, size_t len,
                    unsigned char *out, DWORD *outLen)
{
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    int ok = 0;

    if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_AES,
                             CRYPT_VERIFYCONTEXT))
        return 0;
    if (!CryptCreateHash(hProv, algId, 0, 0, &hHash)) goto done;
    if (!CryptHashData(hHash, data, (DWORD)len, 0))   goto done;
    if (!CryptGetHashParam(hHash, HP_HASHVAL, out, outLen, 0)) goto done;
    ok = 1;
done:
    if (hHash) CryptDestroyHash(hHash);
    if (hProv) CryptReleaseContext(hProv, 0);
    return ok;
}

static void compute_md5   (const unsigned char *d,size_t l,char *hex){
    unsigned char h[16]; DWORD s=16;
    win_hash(CALG_MD5,d,l,h,&s);
    for(int i=0;i<16;i++) sprintf(hex+i*2,"%02x",h[i]); hex[32]=0;
}
static void compute_sha1  (const unsigned char *d,size_t l,char *hex){
    unsigned char h[20]; DWORD s=20;
    win_hash(CALG_SHA1,d,l,h,&s);
    for(int i=0;i<20;i++) sprintf(hex+i*2,"%02x",h[i]); hex[40]=0;
}
static void compute_sha256(const unsigned char *d,size_t l,char *hex){
    unsigned char h[32]; DWORD s=32;
    win_hash(CALG_SHA_256,d,l,h,&s);
    for(int i=0;i<32;i++) sprintf(hex+i*2,"%02x",h[i]); hex[64]=0;
}
static void compute_sha512(const unsigned char *d,size_t l,char *hex){
    unsigned char h[64]; DWORD s=64;
    win_hash(CALG_SHA_512,d,l,h,&s);
    for(int i=0;i<64;i++) sprintf(hex+i*2,"%02x",h[i]); hex[128]=0;
}

#else
/* ---------- OpenSSL EVP helpers (compatible with OpenSSL 1.x and 3.x) ---------- */
#include <openssl/evp.h>

static void evp_hash(const EVP_MD *md, const unsigned char *d, size_t l,
                     unsigned char *out, unsigned int *outLen)
{
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(ctx, md, NULL);
    EVP_DigestUpdate(ctx, d, l);
    EVP_DigestFinal_ex(ctx, out, outLen);
    EVP_MD_CTX_free(ctx);
}

static void hex_encode(const unsigned char *h, int n, char *hex)
{
    for (int i = 0; i < n; i++) {
        sprintf(hex + i * 2, "%02x", h[i]);
    }
    hex[n * 2] = 0;
}

static void compute_md5   (const unsigned char *d,size_t l,char *hex){
    unsigned char h[16]; unsigned int s=16;
    evp_hash(EVP_md5(),   d,l,h,&s); hex_encode(h,16,hex);
}
static void compute_sha1  (const unsigned char *d,size_t l,char *hex){
    unsigned char h[20]; unsigned int s=20;
    evp_hash(EVP_sha1(),  d,l,h,&s); hex_encode(h,20,hex);
}
static void compute_sha256(const unsigned char *d,size_t l,char *hex){
    unsigned char h[32]; unsigned int s=32;
    evp_hash(EVP_sha256(),d,l,h,&s); hex_encode(h,32,hex);
}
static void compute_sha512(const unsigned char *d,size_t l,char *hex){
    unsigned char h[64]; unsigned int s=64;
    evp_hash(EVP_sha512(),d,l,h,&s); hex_encode(h,64,hex);
}
#endif

/* ── load file into heap buffer ── */
static unsigned char *load_file(const char *path, size_t *outLen)
{
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "Error: cannot open file '%s'\n", path); return NULL; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz < 0) { fclose(f); return NULL; }
    unsigned char *buf = (unsigned char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    *outLen = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    return buf;
}

/* ── case-insensitive string compare ── */
static int ci_eq(const char *a, const char *b)
{
    while (*a && *b)
        if (tolower((unsigned char)*a++) != tolower((unsigned char)*b++)) return 0;
    return *a == 0 && *b == 0;
}

/* ── detect algo from hash length ── */
static Algorithm detect_algo(const char *hash)
{
    size_t n = strlen(hash);
    if (n == 32)  return ALG_MD5;
    if (n == 40)  return ALG_SHA1;
    if (n == 64)  return ALG_SHA256;
    if (n == 128) return ALG_SHA512;
    return ALG_SHA256; /* fallback */
}

/* ═══════════════════════════════════════════════════
   PRINT / CHECK HELPERS
   ═══════════════════════════════════════════════════ */

static void print_hash(const char *algo, const char *hex,
                       const char *check, int *matched)
{
    /* algo label + hash on its own line */
    printf("[%s] %s\n", algo, hex);

    /* result tag only when checking */
    if (check) {
        if (ci_eq(hex, check)) {
            printf("[+] MATCH\n");
            if (matched) *matched = 1;
        } else {
            printf("[-] NO MATCH\n");
        }
    }
}

static void run_hashes(Algorithm alg, const unsigned char *data, size_t len,
                       const char *label, const char *check, int auto_detect)
{
    char md5h[MD5_HEX], sha1h[SHA1_HEX], sha256h[SHA256_HEX], sha512h[SHA512_HEX];
    int matched = 0;

    /* When -c is given without -a, detect the right algo from hash length */
    Algorithm effective = alg;
    if (check && auto_detect && alg == ALG_SHA256) {
        effective = detect_algo(check);
    }

    /* Source label */
    printf("Source : %s\n", label);

    if (effective == ALG_ALL) {
        compute_md5   (data,len,md5h);
        compute_sha1  (data,len,sha1h);
        compute_sha256(data,len,sha256h);
        compute_sha512(data,len,sha512h);
        print_hash("MD5",    md5h,    check, &matched);
        print_hash("SHA1",   sha1h,   check, &matched);
        print_hash("SHA256", sha256h, check, &matched);
        print_hash("SHA512", sha512h, check, &matched);
        if (check && !matched)
            printf("[-] NO MATCH (none of the algorithms matched)\n");
    } else {
        switch (effective) {
            case ALG_MD5:    compute_md5   (data,len,md5h);    print_hash("MD5",    md5h,    check, &matched); break;
            case ALG_SHA1:   compute_sha1  (data,len,sha1h);   print_hash("SHA1",   sha1h,   check, &matched); break;
            case ALG_SHA512: compute_sha512(data,len,sha512h); print_hash("SHA512", sha512h, check, &matched); break;
            default:         compute_sha256(data,len,sha256h); print_hash("SHA256", sha256h, check, &matched); break;
        }
    }
    printf("\n");
}

/* ═══════════════════════════════════════════════════
   USAGE
   ═══════════════════════════════════════════════════ */

static void usage(const char *argv0)
{
    printf("Usage: %s [OPTIONS] <input1> [input2]\n\n", argv0);
    printf("Options:\n");
    printf("  -a <algo>   Algorithm: md5, sha1, sha256 (default), sha512\n");
    printf("              Use 'all' to show all algorithms at once\n");
    printf("  -s          Treat inputs as strings (not files)\n");
    printf("  -c <hash>   Check computed hash against <hash> and report MATCH / NO MATCH\n");
    printf("              Algorithm is auto-detected from hash length when -a is omitted\n");
    printf("  -h, --help  Show this help\n\n");
    printf("Examples:\n");
    printf("  hashcheck file.zip\n");
    printf("  hashcheck -a all file.zip\n");
    printf("  hashcheck -a md5 file.zip\n");
    printf("  hashcheck file1.zip file2.zip\n");
    printf("  hashcheck -s \"hello world\"\n");
    printf("  hashcheck -s -a sha1 \"hello\" \"world\"\n");
    printf("  hashcheck file.zip -c \"d8e8fca2dc0f896fd7cb4cb0031ba249\"\n");
    printf("  hashcheck -a sha256 file.zip -c \"<expected_hash>\"\n");
    printf("  hashcheck -s \"hello\" -c \"<expected_hash>\"\n");
}

/* ═══════════════════════════════════════════════════
   MAIN
   ═══════════════════════════════════════════════════ */

int main(int argc, char *argv[])
{
    Algorithm alg  = ALG_SHA256;
    int       str  = 0;          /* -s flag */
    int       auto_detect = 1;   /* auto-detect algo from -c hash length */
    const char *check = NULL;    /* -c value */

    /* Collect non-flag positional args */
    const char *inputs[64];
    int ninputs = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 ||
            strcmp(argv[i], "--help") == 0 ||
            strcmp(argv[i], "-help") == 0) { usage(argv[0]); return 0; }
        else if (strcmp(argv[i], "-s") == 0) { str = 1; }
        else if (strcmp(argv[i], "-a") == 0) {
            if (++i >= argc) { fprintf(stderr,"Error: -a needs an argument\n"); return 1; }
            auto_detect = 0;
            if      (ci_eq(argv[i],"md5"))    alg = ALG_MD5;
            else if (ci_eq(argv[i],"sha1"))   alg = ALG_SHA1;
            else if (ci_eq(argv[i],"sha256")) alg = ALG_SHA256;
            else if (ci_eq(argv[i],"sha512")) alg = ALG_SHA512;
            else if (ci_eq(argv[i],"all"))    alg = ALG_ALL;
            else { fprintf(stderr,"Error: unknown algorithm '%s'\n",argv[i]); return 1; }
        }
        else if (strcmp(argv[i], "-c") == 0) {
            if (++i >= argc) { fprintf(stderr,"Error: -c needs an argument\n"); return 1; }
            check = argv[i];
        }
        else if (argv[i][0] == '-') {
            fprintf(stderr,"Error: unknown option '%s'\n",argv[i]); return 1;
        }
        else {
            if (ninputs < 64) inputs[ninputs++] = argv[i];
        }
    }

    if (ninputs == 0) { usage(argv[0]); return 1; }

    /* blank line to separate output from the prompt */
    printf("\n");

    /* ── two-input comparison mode (no -c supplied) ── */
    if (ninputs == 2 && check == NULL) {
        /* compute hash for each input */
        char hex[2][SHA512_HEX];
        char label[2][512];

        for (int i = 0; i < 2; i++) {
            const unsigned char *data;
            size_t len;
            unsigned char *fbuf = NULL;

            if (str) {
                data = (const unsigned char *)inputs[i];
                len  = strlen(inputs[i]);
                snprintf(label[i], sizeof(label[i]), "\"%s\"", inputs[i]);
            } else {
                fbuf = load_file(inputs[i], &len);
                if (!fbuf) return 1;
                data = fbuf;
                snprintf(label[i], sizeof(label[i]), "%s", inputs[i]);
            }

            /* compute the chosen algo (ALG_ALL defaults to SHA256 for comparison) */
            Algorithm cmp_alg = (alg == ALG_ALL) ? ALG_SHA256 : alg;
            switch (cmp_alg) {
                case ALG_MD5:    compute_md5   (data,len,hex[i]); break;
                case ALG_SHA1:   compute_sha1  (data,len,hex[i]); break;
                case ALG_SHA512: compute_sha512(data,len,hex[i]); break;
                default:         compute_sha256(data,len,hex[i]); break;
            }

            /* determine label string for algo */
            const char *alabel = (cmp_alg==ALG_MD5)?"MD5":(cmp_alg==ALG_SHA1)?"SHA1":(cmp_alg==ALG_SHA512)?"SHA512":"SHA256";
            printf("Source : %s\n[%s] %s\n\n", label[i], alabel, hex[i]);

            if (fbuf) free(fbuf);
        }

        /* compare */
        if (ci_eq(hex[0], hex[1]))
            printf("[+] MATCH  : both inputs are identical\n\n");
        else
            printf("[-] NO MATCH  : inputs differ\n\n");

        return 0;
    }

    /* ── single-input (or multi-input with -c) mode ── */
    for (int i = 0; i < ninputs; i++) {
        if (str) {
            const unsigned char *data = (const unsigned char *)inputs[i];
            size_t len = strlen(inputs[i]);
            char label[256];
            snprintf(label, sizeof(label), "\"%s\"", inputs[i]);
            run_hashes(alg, data, len, label, check, auto_detect);
        } else {
            size_t len = 0;
            unsigned char *data = load_file(inputs[i], &len);
            if (!data) return 1;
            run_hashes(alg, data, len, inputs[i], check, auto_detect);
            free(data);
        }
    }

    return 0;
}
