static bool Version_Parts(const char* s, long parts[5]) {
    static const char* const stages[] = {"-beta-", "-preview-"};
    int i, k;

    parts[0] = parts[1] = parts[2] = parts[4] = 0;
    parts[3] = 2;
    for (i = 0; i < 3 && *s >= '0' && *s <= '9'; i++) {
        parts[i] = strtol(s, (char**)&s, 10);
        if (*s == '.' && i < 2) {
            s++;
        }
    }
    for (k = 0; i && k < 2; k++) {
        size_t n = strlen(stages[k]);

        if (!strncmp(s, stages[k], n) && s[n] >= '0' && s[n] <= '9') {
            parts[3] = k;
            parts[4] = strtol(s + n, (char**)&s, 10);
        }
    }
    return i && !*s;
}

static int Version_Compare(const char* a, const char* b) {
    long x[5], y[5];
    int i;

    Version_Parts(a, x);
    Version_Parts(b, y);
    for (i = 0; i < 5; i++) {
        if (x[i] != y[i]) {
            return x[i] < y[i] ? -1 : 1;
        }
    }
    return 0;
}

static const char* Version_Shown(const char* version) {
    if (installedShown[0] && !SDL_strcmp(version, installedVersion)) {
        return installedShown;
    }
    if (latestShown[0] && !SDL_strcmp(version, latestVersion)) {
        return latestShown;
    }
    return SDL_strcmp(version, "4.0.1") ? version : "4.0.0 Hotfix";
}

static const char* Json_Value(const char* text, const char* key) {
    const char* p = strstr(text, key);

    if (!p) {
        return NULL;
    }
    p += strlen(key);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ':') {
        p++;
    }
    return p;
}

static void Json_Text(const char* p, char* out, int size);

static void Lang_Use(int id) {
    lang = id;
    texts = textsLang[id];
}

static int Lang_Find(const char* code) {
    int i;

    for (i = 0; code && i < LANG_COUNT; i++) {
        if (!SDL_strcasecmp(code, langCodes[i])) {
            return i;
        }
    }
    return -1;
}

static int Lang_Detect(void) {
    SDL_Locale** locales;
    int count = 0, i, found = -1;

    locales = SDL_GetPreferredLocales(&count);
    for (i = 0; locales && i < count && found < 0; i++) {
        const char* c = locales[i]->country;

        if (!locales[i]->language) {
            continue;
        }
        if (!SDL_strcasecmp(locales[i]->language, "zh") && c && (!SDL_strcasecmp(c, "TW") || !SDL_strcasecmp(c, "HK") || !SDL_strcasecmp(c, "MO"))) {
            continue;
        }
        found = Lang_Find(locales[i]->language);
    }
    SDL_free(locales);
    return found >= 0 ? found : LANG_EN;
}

static void Texts_Load(void) {
    static const unsigned char* const files[LANG_COUNT] = {localeEs, localeEn, localePt, localeRu, localeDe, localeZh, localeJa, localeUk};
    char key[64], value[1024];
    int i, l;

    for (l = 0; l < LANG_COUNT; l++) {
        for (i = 0; i < TXT_COUNT; i++) {
            const char* p;

            SDL_snprintf(key, sizeof(key), "\"%s\"", textIds[i]);
            p = Json_Value((const char*)files[l], key);
            if (!p) {
                p = Json_Value((const char*)(l == LANG_ES ? localeEs : localeEn), key);
            }
            Json_Text(p, value, sizeof(value));
            textsLang[l][i] = SDL_strdup(value[0] ? value : textIds[i]);
        }
    }
    Lang_Use(Lang_Detect());
#ifdef LAUNCHER_SHOT
    if (Lang_Find(SDL_getenv("LAUNCHER_LANG")) >= 0) {
        Lang_Use(Lang_Find(SDL_getenv("LAUNCHER_LANG")));
    }
#endif
}

static void Json_Text(const char* p, char* out, int size) {
    int n = 0;

    out[0] = '\0';
    if (!p || *p != '"') {
        return;
    }
    for (p++; *p && *p != '"' && n < size - 4; p++) {
        if (*p != '\\') {
            if ((unsigned char)*p >= 0x20) {
                out[n++] = *p;
            }
            continue;
        }
        if (!*++p) {
            break;
        }
        if (*p == 'n') {
            out[n++] = '\n';
        } else if (*p == 't') {
            out[n++] = ' ';
        } else if (*p == 'u') {
            unsigned cp = 0;
            int i;

            for (i = 1; i <= 4 && p[i]; i++) {
                cp = (cp << 4) | (unsigned)(p[i] <= '9' ? p[i] - '0' : (p[i] | 0x20) - 'a' + 10);
            }
            if (i <= 4) {
                break;
            }
            p += 4;
            if (cp >= 0xd800 && cp <= 0xdbff && p[1] == '\\' && p[2] == 'u' && SDL_isxdigit((unsigned char)p[3]) &&
                SDL_isxdigit((unsigned char)p[4]) && SDL_isxdigit((unsigned char)p[5]) && SDL_isxdigit((unsigned char)p[6])) {
                unsigned low = 0;

                for (i = 3; i <= 6; i++) {
                    low = (low << 4) | (unsigned)Hex_Digit(p[i]);
                }
                if (low >= 0xdc00 && low <= 0xdfff) {
                    cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
                    p += 6;
                }
            }
            if (cp >= 0x20 && (cp < 0xd800 || cp > 0xdfff)) {
                n += Utf8_Put(out + n, cp);
            }
        } else if (*p != 'r' && *p != 'b' && *p != 'f') {
            out[n++] = *p;
        }
    }
    out[n] = '\0';
}

static void Job_Add(size_t bytes) {
    jobBytes += (Sint64)bytes;
    SDL_SetAtomicInt(&jobKb, (int)(jobBytes >> 10));
}

typedef bool (*sink_t)(void* ctx, const void* data, size_t n);

typedef struct {
    Uint32 h[8];
    Uint64 bits;
    unsigned char block[64];
    size_t used;
} sha_t;

static const Uint32 shaK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
    0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
    0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
    0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
    0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

#define SHA_ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void Sha_Block(sha_t* sha, const unsigned char* p) {
    Uint32 w[64], a, b, c, d, e, f, g, h, t1, t2;
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = (Uint32)p[i * 4] << 24 | (Uint32)p[i * 4 + 1] << 16 | (Uint32)p[i * 4 + 2] << 8 | (Uint32)p[i * 4 + 3];
    }
    for (i = 16; i < 64; i++) {
        w[i] = (SHA_ROR(w[i - 2], 17) ^ SHA_ROR(w[i - 2], 19) ^ (w[i - 2] >> 10)) + w[i - 7] +
               (SHA_ROR(w[i - 15], 7) ^ SHA_ROR(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 16];
    }
    a = sha->h[0];
    b = sha->h[1];
    c = sha->h[2];
    d = sha->h[3];
    e = sha->h[4];
    f = sha->h[5];
    g = sha->h[6];
    h = sha->h[7];
    for (i = 0; i < 64; i++) {
        t1 = h + (SHA_ROR(e, 6) ^ SHA_ROR(e, 11) ^ SHA_ROR(e, 25)) + ((e & f) ^ (~e & g)) + shaK[i] + w[i];
        t2 = (SHA_ROR(a, 2) ^ SHA_ROR(a, 13) ^ SHA_ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    sha->h[0] += a;
    sha->h[1] += b;
    sha->h[2] += c;
    sha->h[3] += d;
    sha->h[4] += e;
    sha->h[5] += f;
    sha->h[6] += g;
    sha->h[7] += h;
}

static void Sha_Init(sha_t* sha) {
    static const Uint32 start[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

    memcpy(sha->h, start, sizeof(start));
    sha->bits = 0;
    sha->used = 0;
}

static void Sha_Update(sha_t* sha, const void* data, size_t n) {
    const unsigned char* p = data;

    sha->bits += (Uint64)n * 8;
    while (n > 0) {
        size_t take = 64 - sha->used;

        if (take > n) {
            take = n;
        }
        memcpy(sha->block + sha->used, p, take);
        sha->used += take;
        p += take;
        n -= take;
        if (sha->used == 64) {
            Sha_Block(sha, sha->block);
            sha->used = 0;
        }
    }
}

static void Sha_Final(sha_t* sha, unsigned char* digest) {
    int i;

    sha->block[sha->used++] = 0x80;
    if (sha->used > 56) {
        memset(sha->block + sha->used, 0, 64 - sha->used);
        Sha_Block(sha, sha->block);
        sha->used = 0;
    }
    memset(sha->block + sha->used, 0, 56 - sha->used);
    for (i = 0; i < 8; i++) {
        sha->block[56 + i] = (unsigned char)(sha->bits >> (56 - i * 8));
    }
    Sha_Block(sha, sha->block);
    for (i = 0; i < 32; i++) {
        digest[i] = (unsigned char)(sha->h[i / 4] >> (24 - (i % 4) * 8));
    }
}

static SDL_SpinLock httpNoteLock;

static void Http_Note(const char* address, const char* kind, long code) {
    char path[1200], line[640];
    SDL_Time now;
    SDL_DateTime dt;
    SDL_IOStream* io;
    int cut = 0, len;

    if (!basePath[0]) {
        return;
    }
    while (address[cut] && address[cut] != '?' && address[cut] != '#' && cut < 400) {
        cut++;
    }
    SDL_zero(dt);
    if (SDL_GetCurrentTime(&now)) {
        SDL_TimeToDateTime(now, &dt, true);
    }
    len = SDL_snprintf(line, sizeof(line), "%04d-%02d-%02d %02d:%02d:%02d %.*s %s %ld\n", dt.year, dt.month, dt.day, dt.hour, dt.minute,
                       dt.second, cut, address, kind, code);
    if (len <= 0) {
        return;
    }
    len = SDL_min(len, (int)sizeof(line) - 1);
    SDL_snprintf(path, sizeof(path), "%sbaseqz/launcher.log", basePath);
    SDL_LockSpinlock(&httpNoteLock);
    io = SDL_IOFromFile(path, "ab");
    if (io && SDL_GetIOSize(io) > 262144) {
        SDL_CloseIO(io);
        io = SDL_IOFromFile(path, "wb");
    }
    if (io) {
        SDL_WriteIO(io, line, (size_t)len);
        SDL_CloseIO(io);
    }
    SDL_UnlockSpinlock(&httpNoteLock);
}

#ifdef _WIN32
static HINTERNET Http_Open(const char* address, const char* body, HINTERNET* session, HINTERNET* connect, int wait, long* code) {
    URL_COMPONENTS uc;
    wchar_t url[1024], host[256], path[1024];
    HINTERNET request = NULL;
    DWORD status = 0, statusLen = sizeof(status);

    *session = NULL;
    *connect = NULL;
    if (!MultiByteToWideChar(CP_UTF8, 0, address, -1, url, 1024)) {
        return NULL;
    }
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(url, 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) {
        return NULL;
    }
    *session = WinHttpOpen(L"quakezero", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (*session) {
        WinHttpSetTimeouts(*session, 5000, 5000, 5000, wait);
        *connect = WinHttpConnect(*session, host, uc.nPort, 0);
    }
    if (*connect) {
        request = WinHttpOpenRequest(*connect, body ? L"POST" : L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    }
    if (request &&
        (body ? WinHttpSendRequest(request, L"Content-Type: application/json\r\n", (DWORD)-1L, (LPVOID)body, (DWORD)SDL_strlen(body),
                                   (DWORD)SDL_strlen(body), 0)
              : WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) &&
        WinHttpReceiveResponse(request, NULL) &&
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status,
                            &statusLen, WINHTTP_NO_HEADER_INDEX) &&
        status == 200) {
        return request;
    }
    if (status) {
        Http_Note(address, "http", (long)status);
    } else {
        Http_Note(address, "error", (long)GetLastError());
    }
    *code = (long)status;
    if (request) {
        WinHttpCloseHandle(request);
    }
    return NULL;
}

static void Http_Close(HINTERNET session, HINTERNET connect, HINTERNET request) {
    if (request) {
        WinHttpCloseHandle(request);
    }
    if (connect) {
        WinHttpCloseHandle(connect);
    }
    if (session) {
        WinHttpCloseHandle(session);
    }
}

static bool Http_Send(const char* address, const char* body, int wait, sink_t sink, void* ctx, long* code) {
    HINTERNET session, connect;
    HINTERNET request = Http_Open(address, body, &session, &connect, wait, code);
    unsigned char* block = request ? malloc(ZIP_BLOCK) : NULL;
    DWORD got = 0;
    bool ok = block != NULL;

    while (ok) {
        if (!WinHttpReadData(request, block, ZIP_BLOCK, &got)) {
            ok = false;
        } else if (!got) {
            break;
        } else {
            ok = sink(ctx, block, got);
        }
    }
    free(block);
    Http_Close(session, connect, request);
    return ok;
}

static bool Link_Save(const char* exe, const char* dir, const char* path, const wchar_t* args, int show) {
    wchar_t target[1024], work[1024], link[1024];
    IShellLinkW* shell = NULL;
    IPersistFile* file = NULL;
    HRESULT init;
    wchar_t* c;
    bool ok = false;

    if (!MultiByteToWideChar(CP_UTF8, 0, exe, -1, target, 1024) || !MultiByteToWideChar(CP_UTF8, 0, dir, -1, work, 1024) ||
        !MultiByteToWideChar(CP_UTF8, 0, path, -1, link, 1024)) {
        return false;
    }
    for (c = target; *c; c++) {
        if (*c == L'/') {
            *c = L'\\';
        }
    }
    for (c = work; *c; c++) {
        if (*c == L'/') {
            *c = L'\\';
        }
    }
    init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void**)&shell))) {
        IShellLinkW_SetPath(shell, target);
        IShellLinkW_SetWorkingDirectory(shell, work);
        if (args) {
            IShellLinkW_SetArguments(shell, args);
        }
        if (show) {
            IShellLinkW_SetShowCmd(shell, show);
        }
        if (SUCCEEDED(IShellLinkW_QueryInterface(shell, &IID_IPersistFile, (void**)&file))) {
            ok = SUCCEEDED(IPersistFile_Save(file, link, TRUE));
            IPersistFile_Release(file);
        }
        IShellLinkW_Release(shell);
    }
    if (SUCCEEDED(init)) {
        CoUninitialize();
    }
    return ok;
}

#ifdef LAUNCHER_SHOT
static bool Programs_Folder(char* out, size_t size) {
    const char* option = SDL_getenv("LAUNCHER_PROGRAMAS");

    if (!option || !option[0]) {
        return false;
    }
    SDL_strlcpy(out, option, size);
    return true;
}
#else
static bool Programs_Folder(char* out, size_t size) {
    wchar_t wide[MAX_PATH];

    return SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, wide)) &&
           WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, (int)size, NULL, NULL) != 0;
}
#endif

static bool Shortcut_Make(const char* exe, const char* dir, const char* desktop) {
    char path[1200];
    bool ok = false;

    if (Programs_Folder(path, sizeof(path))) {
        SDL_strlcat(path, "\\" LINK_NAME, sizeof(path));
        ok = Link_Save(exe, dir, path, NULL, 0);
    }
    if (desktop) {
        SDL_snprintf(path, sizeof(path), "%s" LINK_NAME, desktop);
        ok = Link_Save(exe, dir, path, NULL, 0) && ok;
    }
    return ok;
}

#ifdef LAUNCHER_SHOT
static bool Autostart_Path(char* out, size_t size) {
    const char* option = SDL_getenv("LAUNCHER_PROGRAMAS");

    if (!option || !option[0]) {
        return false;
    }
    SDL_snprintf(out, size, "%s\\inicio.lnk", option);
    return true;
}
#else
static bool Autostart_Path(char* out, size_t size) {
    wchar_t wide[MAX_PATH];
    char dir[1024];

    if (FAILED(SHGetFolderPathW(NULL, CSIDL_STARTUP, NULL, 0, wide)) ||
        !WideCharToMultiByte(CP_UTF8, 0, wide, -1, dir, sizeof(dir), NULL, NULL)) {
        return false;
    }
    SDL_snprintf(out, size, "%s\\" LINK_NAME, dir);
    return true;
}
#endif

static bool Autostart_Make(const char* path) {
    return Link_Save(selfPath, basePath, path, L"--startup", SW_SHOWMINNOACTIVE);
}

#ifdef LAUNCHER_SHOT
#define CLASSES L"Software\\quakezero-prueba\\Classes\\"
#else
#define CLASSES L"Software\\Classes\\"
#endif
#define DEMO_EXT CLASSES L".dm_91"
#define DEMO_PROGID L"quakezero.demo"
#define DEMO_CLASS CLASSES DEMO_PROGID
#define DEMO_LEGACY L"ioquakelive.demo"

static bool Reg_Read(const wchar_t* key, const wchar_t* name, wchar_t* out, DWORD size) {
    DWORD bytes = size * sizeof(wchar_t);

    if (RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_SZ, NULL, out, &bytes) != ERROR_SUCCESS) {
        out[0] = L'\0';
        return false;
    }
    return true;
}

static bool Reg_Write(const wchar_t* key, const wchar_t* name, const wchar_t* value) {
    return RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, value, (DWORD)((wcslen(value) + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}

static bool Demos_Command(wchar_t* out, size_t size) {
    wchar_t self[1024];

    return MultiByteToWideChar(CP_UTF8, 0, selfPath, -1, self, 1024) && _snwprintf(out, size, L"\"%ls\" \"%%1\"", self) > 0;
}

static bool Demos_On(void) {
    wchar_t want[1100], have[1100];

    return Demos_Command(want, 1100) && Reg_Read(DEMO_EXT, NULL, have, 1100) && !wcscmp(have, DEMO_PROGID) &&
           Reg_Read(DEMO_CLASS L"\\shell\\open\\command", NULL, have, 1100) && !wcscmp(have, want);
}

static bool Demos_Set(bool on) {
    wchar_t command[1100], icon[1100], have[64];
    bool ok;

    if (!on) {
        if (Reg_Read(DEMO_EXT, NULL, have, 64) && !wcscmp(have, DEMO_PROGID)) {
            RegDeleteKeyValueW(HKEY_CURRENT_USER, DEMO_EXT, NULL);
        }
        RegDeleteKeyValueW(HKEY_CURRENT_USER, DEMO_EXT L"\\OpenWithProgids", DEMO_PROGID);
        RegDeleteTreeW(HKEY_CURRENT_USER, DEMO_CLASS);
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
        return true;
    }
    if (!Demos_Command(command, 1100) || !MultiByteToWideChar(CP_UTF8, 0, selfPath, -1, icon, 1024)) {
        return false;
    }
    wcscat(icon, L",0");
    ok = Reg_Write(DEMO_CLASS L"\\shell\\open\\command", NULL, command) && Reg_Write(DEMO_CLASS L"\\DefaultIcon", NULL, icon) &&
         Reg_Write(DEMO_EXT L"\\OpenWithProgids", DEMO_PROGID, L"") && Reg_Write(DEMO_EXT, NULL, DEMO_PROGID);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    return ok;
}
#else
#define CURL_WRITEDATA 10001
#define CURL_URL 10002
#define CURL_USERAGENT 10018
#define CURL_POSTFIELDS 10015
#define CURL_WRITEFUNCTION 20011
#define CURL_LOW_SPEED_LIMIT 19
#define CURL_LOW_SPEED_TIME 20
#define CURL_FAILONERROR 45
#define CURL_FOLLOWLOCATION 52
#define CURL_CONNECTTIMEOUT 78
#define CURL_NOSIGNAL 99
#define CURL_PROTOCOLS 181
#define CURL_REDIR_PROTOCOLS 182
#define CURL_PROTO_HTTPS 2L
#define CURL_RESPONSE_CODE 0x200002
#define CURL_POSTFIELDSIZE 60
#define CURL_HTTPHEADER 10023

typedef struct {
    sink_t sink;
    void* ctx;
} relay_t;

static void* (*curlInit)(void);
static int (*curlSetopt)(void*, int, ...);
static int (*curlPerform)(void*);
static int (*curlGetinfo)(void*, int, ...);
static void (*curlCleanup)(void*);
static void* (*curlSlistAppend)(void*, const char*);
static void (*curlSlistFree)(void*);

static void Curl_Load(void) {
    static const char* const names[] = {"libcurl.so.4", "libcurl.so", "libcurl-gnutls.so.4", "libcurl.4.dylib", "/usr/lib/libcurl.4.dylib",
                                        "libcurl.dylib"};
    SDL_SharedObject* lib = NULL;
    int (*globalInit)(long);
    int i;

    for (i = 0; i < (int)SDL_arraysize(names) && !lib; i++) {
        lib = SDL_LoadObject(names[i]);
    }
    if (!lib) {
        return;
    }
    globalInit = (int (*)(long))SDL_LoadFunction(lib, "curl_global_init");
    curlInit = (void* (*)(void))SDL_LoadFunction(lib, "curl_easy_init");
    curlSetopt = (int (*)(void*, int, ...))SDL_LoadFunction(lib, "curl_easy_setopt");
    curlPerform = (int (*)(void*))SDL_LoadFunction(lib, "curl_easy_perform");
    curlGetinfo = (int (*)(void*, int, ...))SDL_LoadFunction(lib, "curl_easy_getinfo");
    curlCleanup = (void (*)(void*))SDL_LoadFunction(lib, "curl_easy_cleanup");
    curlSlistAppend = (void* (*)(void*, const char*))SDL_LoadFunction(lib, "curl_slist_append");
    curlSlistFree = (void (*)(void*))SDL_LoadFunction(lib, "curl_slist_free_all");
    if (!globalInit || globalInit(3) != 0 || !curlInit || !curlSetopt || !curlPerform || !curlGetinfo || !curlCleanup) {
        curlInit = NULL;
    }
}

static size_t Curl_Write(char* data, size_t size, size_t count, void* user) {
    relay_t* relay = user;

    return relay->sink(relay->ctx, data, size * count) ? size * count : 0;
}

static bool Http_Send(const char* address, const char* body, int wait, sink_t sink, void* ctx, long* code) {
    relay_t relay;
    void* curl;
    int result;
    bool ok;

    if (SDL_strncmp(address, "https://", 8)) {
        return false;
    }
    if (!curlInit || (curl = curlInit()) == NULL) {
        Http_Note(address, "nocurl", 0);
        return false;
    }
    relay.sink = sink;
    relay.ctx = ctx;
    curlSetopt(curl, CURL_URL, address);
    curlSetopt(curl, CURL_WRITEFUNCTION, Curl_Write);
    curlSetopt(curl, CURL_WRITEDATA, &relay);
    curlSetopt(curl, CURL_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_REDIR_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_FOLLOWLOCATION, 1L);
    curlSetopt(curl, CURL_FAILONERROR, 1L);
    curlSetopt(curl, CURL_NOSIGNAL, 1L);
    curlSetopt(curl, CURL_CONNECTTIMEOUT, 5L);
    curlSetopt(curl, CURL_LOW_SPEED_LIMIT, 1L);
    curlSetopt(curl, CURL_LOW_SPEED_TIME, (long)(wait / 1000));
    curlSetopt(curl, CURL_USERAGENT, "quakezero");
    if (body) {
        curlSetopt(curl, CURL_POSTFIELDS, body);
    }
    result = curlPerform(curl);
    if (curlGetinfo(curl, CURL_RESPONSE_CODE, code) != 0) {
        *code = 0;
    }
    ok = result == 0 && *code == 200;
    if (!ok) {
        if (*code && *code != 200) {
            Http_Note(address, "http", *code);
        } else {
            Http_Note(address, "curl", (long)result);
        }
    }
    curlCleanup(curl);
    return ok;
}

#ifdef __APPLE__
static bool Autostart_Path(char* out, size_t size) {
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);

    if (!home) {
        return false;
    }
    SDL_snprintf(out, size, "%sLibrary/LaunchAgents/com.quakezero.launcher.plist", home);
    return true;
}

static bool Autostart_Make(const char* path) {
    char text[2600], dir[1200];
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    int n;

    if (!home || strpbrk(selfPath, "<>&")) {
        return false;
    }
    SDL_snprintf(dir, sizeof(dir), "%sLibrary/LaunchAgents", home);
    SDL_CreateDirectory(dir);
    n = SDL_snprintf(text, sizeof(text),
                     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                     "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                     "<plist version=\"1.0\">\n<dict>\n<key>Label</key>\n<string>com.quakezero.launcher</string>\n"
                     "<key>ProgramArguments</key>\n<array>\n<string>%s</string>\n<string>--startup</string>\n</array>\n"
                     "<key>RunAtLoad</key>\n<true/>\n</dict>\n</plist>\n",
                     selfPath);
    return n > 0 && n < (int)sizeof(text) && SDL_SaveFile(path, text, (size_t)n);
}

static bool Shortcut_Make(const char* exe, const char* dir, const char* desktop) {
    char app[1200], link[1200];
    struct stat st;

    (void)exe;
    if (!desktop) {
        return false;
    }
    SDL_snprintf(app, sizeof(app), "%s/" SELF_APP, dir);
    SDL_snprintf(link, sizeof(link), "%s" LINK_NAME, desktop);
    if (lstat(link, &st) == 0) {
        if (!S_ISLNK(st.st_mode)) {
            return false;
        }
        unlink(link);
    }
    return symlink(app, link) == 0;
}
#else
static bool Desktop_Plain(const char* text) {
    return !strpbrk(text, "\n\r\"`$\\%");
}

static bool Desktop_Write(const char* path, const char* exe, const char* args, const char* dir, const char* icon) {
    char text[4200];
    int n = SDL_snprintf(text, sizeof(text),
                         "[Desktop Entry]\nType=Application\nName=Quake Zero\nExec=\"%s\"%s\nPath=%s\nIcon=%s\nTerminal=false\n"
                         "Categories=Game;\nStartupWMClass=quakezero\n",
                         exe, args, dir, icon);

    return n > 0 && n < (int)sizeof(text) && SDL_SaveFile(path, text, (size_t)n) && chmod(path, 0755) == 0;
}

static bool Shortcut_Make(const char* exe, const char* dir, const char* desktop) {
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    char icon[1200], path[1200];
    bool ok;

    if (!home || !Desktop_Plain(exe) || !Desktop_Plain(dir) || !Desktop_Plain(home)) {
        return false;
    }
    SDL_snprintf(path, sizeof(path), "%s.local/share/icons", home);
    SDL_CreateDirectory(path);
    SDL_snprintf(icon, sizeof(icon), "%s/quakezero.png", path);
    if (!SDL_SaveFile(icon, launcherLogo, launcherLogoSize)) {
        return false;
    }
    SDL_snprintf(path, sizeof(path), "%s.local/share/applications", home);
    SDL_CreateDirectory(path);
    SDL_strlcat(path, "/" LINK_NAME, sizeof(path));
    ok = Desktop_Write(path, exe, "", dir, icon);
    if (desktop) {
        SDL_snprintf(path, sizeof(path), "%s" LINK_NAME, desktop);
        ok = Desktop_Write(path, exe, "", dir, icon) && ok;
    }
    return ok;
}

static bool Autostart_Path(char* out, size_t size) {
    const char* config = SDL_getenv("XDG_CONFIG_HOME");
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);

    if (config && config[0] == '/') {
        SDL_snprintf(out, size, "%s/autostart/" LINK_NAME, config);
    } else if (home) {
        SDL_snprintf(out, size, "%s.config/autostart/" LINK_NAME, home);
    } else {
        return false;
    }
    return true;
}

static bool Autostart_Make(const char* path) {
    char dir[1200], icon[1200];
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    char* cut;

    if (!home || !Desktop_Plain(selfPath) || !Desktop_Plain(basePath)) {
        return false;
    }
    SDL_strlcpy(dir, path, sizeof(dir));
    cut = strrchr(dir, '/');
    if (cut) {
        *cut = '\0';
        SDL_CreateDirectory(dir);
    }
    SDL_snprintf(icon, sizeof(icon), "%s.local/share/icons/quakezero.png", home);
    if (!SDL_GetPathInfo(icon, NULL)) {
        SDL_SaveFile(icon, launcherLogo, launcherLogoSize);
    }
    return Desktop_Write(path, selfPath, " --startup", basePath, icon);
}
#endif

static bool Demos_On(void) {
    return false;
}

static bool Demos_Set(bool on) {
    return !on;
}
#endif

static bool Autostart_On(void) {
    char path[1200];
    SDL_PathInfo info;

    return Autostart_Path(path, sizeof(path)) && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool Autostart_Set(bool on) {
    char path[1200];

    if (!Autostart_Path(path, sizeof(path))) {
        return false;
    }
    if (!on) {
        SDL_RemovePath(path);
        return true;
    }
    return Autostart_Make(path);
}

typedef struct {
    char* out;
    int size;
    int total;
} text_t;

static bool Text_Sink(void* ctx, const void* data, size_t n) {
    text_t* text = ctx;
    size_t room = (size_t)(text->size - 1 - text->total);

    if (n > room) {
        n = room;
    }
    memcpy(text->out + text->total, data, n);
    text->total += (int)n;
    return text->total < text->size - 1;
}

static bool Http_Fetch(const char* address, int wait, sink_t sink, void* ctx) {
    long code = 0;

    return Http_Send(address, NULL, wait, sink, ctx, &code);
}

static bool Http_Ask(const char* address, const char* body, char* out, int size, long* code) {
    text_t text;

    text.out = out;
    text.size = size;
    text.total = 0;
    *code = 0;
    Http_Send(address, body, 5000, Text_Sink, &text, code);
    out[text.total] = '\0';
    return text.total > 0;
}

static bool Http_Post(const char* address, const char* body, char* out, int size) {
    long code;

    return Http_Ask(address, body, out, size, &code);
}

static bool Http_Get(const char* address, char* out, int size) {
    return Http_Post(address, NULL, out, size);
}

#ifdef _WIN32
static long Http_Upload(const char* address, const void* body, size_t len, const char* type, char* out, int size) {
    URL_COMPONENTS uc;
    wchar_t url[1024], host[256], path[1024], header[160];
    char head[160];
    HINTERNET session = NULL, connect = NULL, request = NULL;
    DWORD status = 0, statusLen = sizeof(status), got = 0;
    int total = 0;

    out[0] = '\0';
    SDL_snprintf(head, sizeof(head), "Content-Type: %s\r\n", type);
    if (!MultiByteToWideChar(CP_UTF8, 0, address, -1, url, 1024) || !MultiByteToWideChar(CP_UTF8, 0, head, -1, header, 160)) {
        return 0;
    }
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(url, 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) {
        return 0;
    }
    session = WinHttpOpen(L"quakezero", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session) {
        WinHttpSetTimeouts(session, 10000, 10000, 60000, 60000);
        connect = WinHttpConnect(session, host, uc.nPort, 0);
    }
    if (connect) {
        request = WinHttpOpenRequest(connect, L"POST", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    }
    if (request && WinHttpSendRequest(request, header, (DWORD)-1L, (LPVOID)body, (DWORD)len, (DWORD)len, 0) &&
        WinHttpReceiveResponse(request, NULL) &&
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status,
                            &statusLen, WINHTTP_NO_HEADER_INDEX)) {
        while (total < size - 1 && WinHttpReadData(request, out + total, (DWORD)(size - 1 - total), &got) && got) {
            total += (int)got;
        }
        out[total] = '\0';
    }
    if (!status) {
        Http_Note(address, "error", (long)GetLastError());
    } else if (status != 200) {
        Http_Note(address, "http", (long)status);
    }
    Http_Close(session, connect, request);
    return (long)status;
}
#else
static long Http_Upload(const char* address, const void* body, size_t len, const char* type, char* out, int size) {
    text_t text;
    relay_t relay;
    void* curl;
    void* headers;
    char head[160];
    long code = 0;
    int result;

    out[0] = '\0';
    if (SDL_strncmp(address, "https://", 8) || !curlInit || !curlSlistAppend || !curlSlistFree || (curl = curlInit()) == NULL) {
        return 0;
    }
    text.out = out;
    text.size = size;
    text.total = 0;
    relay.sink = Text_Sink;
    relay.ctx = &text;
    SDL_snprintf(head, sizeof(head), "Content-Type: %s", type);
    headers = curlSlistAppend(NULL, head);
    curlSetopt(curl, CURL_URL, address);
    curlSetopt(curl, CURL_WRITEFUNCTION, Curl_Write);
    curlSetopt(curl, CURL_WRITEDATA, &relay);
    curlSetopt(curl, CURL_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_REDIR_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_NOSIGNAL, 1L);
    curlSetopt(curl, CURL_CONNECTTIMEOUT, 10L);
    curlSetopt(curl, CURL_LOW_SPEED_LIMIT, 1L);
    curlSetopt(curl, CURL_LOW_SPEED_TIME, 60L);
    curlSetopt(curl, CURL_USERAGENT, "quakezero");
    curlSetopt(curl, CURL_HTTPHEADER, headers);
    curlSetopt(curl, CURL_POSTFIELDSIZE, (long)len);
    curlSetopt(curl, CURL_POSTFIELDS, body);
    result = curlPerform(curl);
    if (curlGetinfo(curl, CURL_RESPONSE_CODE, &code) != 0) {
        code = 0;
    }
    if (result != 0 && !code) {
        Http_Note(address, "curl", (long)result);
    } else if (code != 200) {
        Http_Note(address, "http", code);
    }
    curlCleanup(curl);
    curlSlistFree(headers);
    out[text.total < size ? text.total : size - 1] = '\0';
    return code;
}
#endif

typedef struct {
    SDL_IOStream* out;
    sha_t sha;
} save_t;

static bool Save_Sink(void* ctx, const void* data, size_t n) {
    save_t* save = ctx;

    Sha_Update(&save->sha, data, n);
    Job_Add(n);
    return SDL_WriteIO(save->out, data, n) == n && !SDL_GetAtomicInt(&jobStop);
}

static bool Http_File(const char* address, const char* path, char* hashHex) {
    save_t save;
    unsigned char digest[32];
    bool ok;
    int i;

    save.out = SDL_IOFromFile(path, "wb");
    if (!save.out) {
        return false;
    }
    Sha_Init(&save.sha);
    ok = Http_Fetch(address, 30000, Save_Sink, &save);
    if (!SDL_CloseIO(save.out)) {
        ok = false;
    }
    Sha_Final(&save.sha, digest);
    for (i = 0; ok && i < 32; i++) {
        SDL_snprintf(hashHex + i * 2, 3, "%02x", digest[i]);
    }
    return ok;
}

static bool Release_Tag(const char* json, char* tag, int size) {
    const char* p = Json_Value(json, "\"tag_name\"");
    long parts[5];
    int n;

    tag[0] = '\0';
    if (!p || *p++ != '"') {
        return false;
    }
    for (n = 0; n < size - 1 && p[n] && p[n] != '"'; n++) {
        if ((p[n] < '0' || p[n] > '9') && (p[n] < 'a' || p[n] > 'z') && p[n] != '.' && p[n] != '-') {
            return false;
        }
        tag[n] = p[n];
    }
    tag[n] = '\0';
    return n && p[n] == '"' && Version_Parts(tag[0] == 'v' ? tag + 1 : tag, parts);
}

static void Files_Line(const char* line, const char* key, char* out, size_t size) {
    size_t n = strlen(key), i;

    if (strncmp(line, key, n)) {
        return;
    }
    line += n;
    for (i = 0; line[i] && line[i] != '\n' && line[i] != '\r'; i++) {
        if (i >= size - 1 || (!SDL_isalnum((unsigned char)line[i]) && line[i] != '.' && line[i] != '-' && line[i] != ' ')) {
            out[0] = '\0';
            return;
        }
        out[i] = line[i];
    }
    out[i] = '\0';
}

static bool Files_Read(const char* text, pack_t* pack) {
    const char* p;
    char* end;
    size_t n = strlen(PACKAGE);
    bool found = false;
    int i;

    for (p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
        Files_Line(p, "#name ", pack->name, sizeof(pack->name));
        if (found || strncmp(p, PACKAGE, n) || p[n] != ' ') {
            continue;
        }
        pack->size = (Sint64)SDL_strtoll(p + n + 1, &end, 10);
        while (*end == ' ') {
            end++;
        }
        for (i = 0; i < 64 && SDL_isxdigit((unsigned char)end[i]); i++) {
            pack->hash[i] = (char)SDL_tolower((unsigned char)end[i]);
        }
        pack->hash[i] = '\0';
        if (i != 64 || pack->size <= 0) {
            pack->hash[0] = '\0';
            return false;
        }
        found = true;
    }
    return found;
}

static bool Files_Find(pack_t* pack) {
    char url[256], text[2048], sig[256];

    if (!FILES_ROOT[0]) {
        return false;
    }
    SDL_snprintf(url, sizeof(url), FILES_ROOT "%s/files.txt", pack->dir);
    if (!Http_Get(url, text, sizeof(text))) {
        return false;
    }
    SDL_snprintf(url, sizeof(url), FILES_ROOT "%s/files.txt.sig", pack->dir);
    if (!Http_Get(url, sig, sizeof(sig))) {
        pack->unsignedYet = true;
        return false;
    }
    if (!Files_Check(pack->version, text, sig) || !Files_Read(text, pack)) {
        return false;
    }
    SDL_snprintf(pack->url, sizeof(pack->url), FILES_ROOT "%s/" PACKAGE, pack->dir);
    return true;
}

static bool Package_Mirror(const char* version, pack_t* pack) {
    SDL_zerop(pack);
    SDL_strlcpy(pack->version, version, sizeof(pack->version));
    SDL_snprintf(pack->dir, sizeof(pack->dir), "v%s", version);
    return Files_Find(pack);
}

static bool Package_Find(const char* json, pack_t* pack) {
    char tag[32];

    SDL_zerop(pack);
    return Release_Tag(json, tag, sizeof(tag)) && Package_Mirror(tag[0] == 'v' ? tag + 1 : tag, pack);
}

static bool Update_Order(const pack_t* pack, const char* installed, bool previews, bool beta) {
    int order = Version_Compare(pack->version, installed);
    bool back = (!previews && SDL_strstr(installed, "-preview-")) || (!beta && SDL_strstr(installed, "-beta-"));

    return !pack->unsignedYet && (order > 0 || (order < 0 && back && pack->url[0]));
}

static bool Beta_Code(const char* text, char* out, size_t size) {
    static const char shape[] = "QZ-xxxx-xxxx-xxxx";
    size_t i;

    out[0] = '\0';
    while (SDL_isspace((unsigned char)*text)) {
        text++;
    }
    for (i = 0; shape[i] && i < size - 1; i++) {
        int c = SDL_toupper((unsigned char)text[i]);

        if (shape[i] == 'x' ? !SDL_isalnum(c) : c != shape[i]) {
            out[0] = '\0';
            return false;
        }
        out[i] = (char)c;
    }
    out[i] = '\0';
    for (text += i; SDL_isspace((unsigned char)*text); text++) {
    }
    if (*text) {
        out[0] = '\0';
    }
    return !*text;
}

static bool Beta_Read(const char* text, char* version, size_t versionSize, char* dir, size_t dirSize) {
    const char* space = strchr(text, ' ');
    long parts[5];
    size_t i;

    if (!space || (size_t)(space - text) >= versionSize || dirSize < 33) {
        return false;
    }
    SDL_strlcpy(version, text, (size_t)(space - text) + 1);
    for (i = 0; i < 32 && SDL_isxdigit((unsigned char)space[1 + i]); i++) {
        dir[i] = space[1 + i];
    }
    dir[i] = '\0';
    return i == 32 && !SDL_isalnum((unsigned char)space[33]) && Version_Parts(version, parts) && !parts[3];
}

static bool Beta_Fetch(pack_t* pack) {
    unsigned char digest[32];
    char url[256], text[128], dir[40], name[65];
    sha_t sha;
    int i;

    SDL_zerop(pack);
    betaOver = false;
    if (!checkCode[0]) {
        return false;
    }
    Sha_Init(&sha);
    Sha_Update(&sha, checkCode, strlen(checkCode));
    Sha_Final(&sha, digest);
    for (i = 0; i < 32; i++) {
        SDL_snprintf(name + i * 2, 3, "%02x", digest[i]);
    }
    SDL_snprintf(url, sizeof(url), FILES_ROOT "beta/%s.txt", name);
    if (!Http_Get(url, text, sizeof(text))) {
        return false;
    }
    betaOver = !strncmp(text, "none", 4);
    if (betaOver || !Beta_Read(text, pack->version, sizeof(pack->version), dir, sizeof(dir))) {
        return betaOver;
    }
    SDL_snprintf(pack->dir, sizeof(pack->dir), "beta/%s", dir);
    Files_Find(pack);
    return true;
}

static void Notes_Fetch(const char* json) {
    char name[32], url[512];
    const char* p;
    int l;

    for (l = 0; l < LANG_COUNT && !SDL_GetAtomicInt(&checkStop); l++) {
        notesFetched[0] = '\0';
#ifdef LAUNCHER_SHOT
        {
            const char* dir = SDL_getenv("LAUNCHER_NOTAS");

            if (dir && dir[0]) {
                char path[1024];
                char* text;

                SDL_snprintf(path, sizeof(path), "%s/notas-%s.md", dir, langCodes[l]);
                text = SDL_LoadFile(path, NULL);
                if (text) {
                    SDL_strlcpy(notesFetched, text, sizeof(notesFetched));
                    SDL_free(text);
                }
                SDL_strlcpy(notesNew[l], notesFetched, sizeof(notesNew[l]));
                continue;
            }
        }
#endif
        SDL_snprintf(name, sizeof(name), "\"notas-%s.md\"", langCodes[l]);
        p = strstr(json, name);
        if (betaDir[0]) {
            SDL_snprintf(url, sizeof(url), FILES_ROOT "%s/notas-%s.md", betaDir, langCodes[l]);
        } else if (p) {
            Json_Text(Json_Value(p, "\"browser_download_url\""), url, sizeof(url));
        } else if (!latestNotes[0]) {
            SDL_snprintf(url, sizeof(url), NOTES_URL "%s/notas-%s.md", latestTag, langCodes[l]);
        } else {
            url[0] = '\0';
        }
        if ((betaDir[0] || !SDL_strncmp(url, NOTES_URL, sizeof(NOTES_URL) - 1)) && !Http_Get(url, notesFetched, sizeof(notesFetched))) {
            notesFetched[0] = '\0';
        }
        SDL_strlcpy(notesNew[l], notesFetched, sizeof(notesNew[l]));
    }
}

static void Notes_Publish(void) {
    if (SDL_GetAtomicInt(&notesReady)) {
        SDL_memcpy(langNotes, notesNew, sizeof(langNotes));
        SDL_SetAtomicInt(&notesReady, 0);
    }
}

static bool Release_Fetch(char* out, int size) {
    char tag[32];
#ifdef LAUNCHER_SHOT
    const char* local = SDL_getenv("LAUNCHER_JSON");

    if (local && local[0]) {
        char* text = SDL_LoadFile(local, NULL);

        if (!text) {
            return false;
        }
        SDL_strlcpy(out, text, (size_t)size);
        SDL_free(text);
        return true;
    }
#endif
    if (Http_Get(betaChannel ? BETA_API : STABLE_API, out, size) && Release_Tag(out, tag, sizeof(tag))) {
        return true;
    }
    return Http_Get(betaChannel ? BETA_MIRROR : STABLE_MIRROR, out, size) && Release_Tag(out, tag, sizeof(tag));
}

static int SDLCALL Check_Thread(void* unused) {
    char season[64];
    pack_t beta;

    (void)unused;
    if (Http_Get(FILES_ROOT "launcher/temporada.txt", season, sizeof(season))) {
        SDL_SetAtomicInt(&seasonRemote, !SDL_strncmp(season, "navidad", 7) ? SEASON_ON : !SDL_strncmp(season, "ninguna", 7) ? SEASON_OFF : SEASON_AUTO);
    }
    if (!Release_Fetch(httpText, sizeof(httpText)) || !Release_Tag(httpText, latestTag, sizeof(latestTag))) {
        SDL_SetAtomicInt(&checkState, CHECK_FAILED);
        SDL_SetAtomicInt(&checkAlive, 0);
        return 0;
    }
    SDL_strlcpy(latestVersion, latestTag[0] == 'v' ? latestTag + 1 : latestTag, sizeof(latestVersion));
    Json_Text(Json_Value(httpText, "\"body\""), latestNotes, sizeof(latestNotes));
    Package_Find(httpText, &packLatest);
    betaDir[0] = '\0';
    Beta_Fetch(&beta);
    if (beta.url[0] && Version_Compare(beta.version, latestVersion) > 0) {
        packLatest = beta;
        SDL_strlcpy(betaDir, beta.dir, sizeof(betaDir));
        SDL_strlcpy(latestVersion, beta.version, sizeof(latestVersion));
        latestNotes[0] = '\0';
    }
    SDL_strlcpy(latestShown, packLatest.name, sizeof(latestShown));
    updateAvailable = Update_Order(&packLatest, installedVersion, betaChannel, checkCode[0] && !betaOver);
#ifdef LAUNCHER_SHOT
    Notes_Fetch(httpText);
    SDL_SetAtomicInt(&notesReady, 1);
    SDL_SetAtomicInt(&checkState, CHECK_DONE);
#else
    SDL_SetAtomicInt(&checkState, CHECK_DONE);
    Notes_Fetch(httpText);
    SDL_SetAtomicInt(&notesReady, 1);
#endif
    SDL_SetAtomicInt(&checkAlive, 0);
    return 0;
}

static bool File_Exists(const char* name) {
    char path[1024];
    SDL_PathInfo info;

    SDL_snprintf(path, sizeof(path), "%s%s", basePath, name);
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool Path_IsFile(const char* path) {
    SDL_PathInfo info;

    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool Path_Same(const char* a, const char* b) {
    for (; *a && *b; a++, b++) {
        int x = *a == '\\' ? '/' : SDL_tolower((unsigned char)*a);
        int y = *b == '\\' ? '/' : SDL_tolower((unsigned char)*b);

        if (x != y) {
            return false;
        }
    }
    return !*a && !*b;
}
