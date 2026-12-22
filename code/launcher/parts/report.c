#define REPORT_URL "https://www.quakeclub.com/api/qz/reporte"
#define REPORT_TEXT 5000
#define REPORT_NAME 40
#define REPORT_IMAGE_MAX (5 * 1024 * 1024)
#define REPORT_LOG_MAX (768 * 1024)
#define REPORT_DUMP_MAX (8 * 1024 * 1024)
#define REPORT_W 980.0f
#define REPORT_H 570.0f
#define REPORT_PAD 30.0f
#define REPORT_LEFT 470.0f
#define REPORT_LINE 24.0f

enum { REPORT_IDLE, REPORT_SENDING, REPORT_DONE, REPORT_NET, REPORT_LIMIT, REPORT_EMPTY };
enum { REPORT_SYSTEM, REPORT_VERSIONS, REPORT_LOGS, REPORT_CRASH, REPORT_CONFIG };

typedef struct {
    char* data;
    size_t len, cap;
    bool bad;
} reportBuf_t;

typedef struct {
    char best[1024];
    SDL_Time at;
} reportShot_t;

static const int reportLabels[REPORT_CHECKS] = {TXT_REPORT_SYSTEM, TXT_REPORT_VERSIONS, TXT_REPORT_LOGS, TXT_REPORT_CRASH, TXT_REPORT_CONFIG};
static float reportHeat, reportTextH, reportScroll, reportViewH, reportViewMost, reportRowH[REPORT_CHECKS];
static char reportText[REPORT_TEXT + 8], reportName[REPORT_NAME + 8], reportPickPath[1024], reportType[96];
static char reportImages[REPORT_IMAGES][1024];
static char reportDraw[16384];
static int reportFocus, reportImageCount, reportId, reportShown;
static bool reportChecks[REPORT_CHECKS], reportPreview, reportHasCrash, reportTyping;
static SDL_AtomicInt reportState, reportPicked;
static SDL_Thread* reportThread;
static reportBuf_t reportBody, reportView;

static void Report_Put(reportBuf_t* b, const void* data, size_t n) {
    if (b->bad) {
        return;
    }
    if (b->len + n + 1 > b->cap) {
        size_t cap = SDL_max(b->cap * 2, b->len + n + 4096);
        char* grown = SDL_realloc(b->data, cap);

        if (!grown) {
            b->bad = true;
            return;
        }
        b->data = grown;
        b->cap = cap;
    }
    SDL_memcpy(b->data + b->len, data, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void Report_Puts(reportBuf_t* b, const char* text) {
    Report_Put(b, text, SDL_strlen(text));
}

static void Report_Free(reportBuf_t* b) {
    SDL_free(b->data);
    SDL_zerop(b);
}

static void Report_Json(reportBuf_t* b, const char* key, const char* value) {
    const unsigned char* p;
    char esc[8];

    Report_Puts(b, b->len > 1 ? ",\n  \"" : "\n  \"");
    Report_Puts(b, key);
    Report_Puts(b, "\": \"");
    for (p = (const unsigned char*)value; *p; p++) {
        if (*p == '"' || *p == '\\') {
            esc[0] = '\\';
            esc[1] = (char)*p;
            Report_Put(b, esc, 2);
        } else if (*p < 0x20 || *p == 0x7f) {
            SDL_snprintf(esc, sizeof(esc), "\\u%04x", *p);
            Report_Puts(b, esc);
        } else {
            Report_Put(b, p, 1);
        }
    }
    Report_Puts(b, "\"");
}

static void Report_Tail(const char* text, const char* key, char* out, size_t size) {
    const char* hit = NULL;
    const char* p = text;
    size_t len = 0;

    while ((p = SDL_strstr(p, key)) != NULL) {
        hit = p;
        p++;
    }
    if (!hit) {
        return;
    }
    hit += SDL_strlen(key);
    while (hit[len] && hit[len] != '\r' && hit[len] != '\n' && len + 1 < size) {
        len++;
    }
    SDL_memcpy(out, hit, len);
    out[len] = '\0';
}

static void Report_Gpu(char* out, size_t size) {
    char path[1200];
    size_t n = 0;
    char* log;

    out[0] = '\0';
    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/qconsole.log", basePath);
    log = SDL_LoadFile(path, &n);
    if (!log) {
        return;
    }
    Report_Tail(log, "VK_RENDERER: ", out, size);
    if (!out[0]) {
        Report_Tail(log, "GL_RENDERER: ", out, size);
    }
    SDL_free(log);
}

static void Report_Cpu(char* out, size_t size) {
    out[0] = '\0';
#ifdef _WIN32
    {
        DWORD bytes = (DWORD)size;

        if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", RRF_RT_REG_SZ, NULL,
                         out, &bytes) != ERROR_SUCCESS) {
            out[0] = '\0';
        }
    }
#elif defined(__linux__)
    {
        size_t n = 0;
        char* info = SDL_LoadFile("/proc/cpuinfo", &n);

        if (info) {
            Report_Tail(info, "model name\t: ", out, size);
            SDL_free(info);
        }
    }
#endif
}

static void Report_Os(char* out, size_t size) {
    out[0] = '\0';
#ifdef _WIN32
    {
        char build[32] = "", version[32] = "";
        DWORD a = sizeof(build), b = sizeof(version);

        RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "CurrentBuildNumber", RRF_RT_REG_SZ, NULL, build, &a);
        RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "DisplayVersion", RRF_RT_REG_SZ, NULL, version, &b);
        if (build[0]) {
            SDL_snprintf(out, size, "build %s%s%s", build, version[0] ? " " : "", version);
        }
    }
#elif defined(__linux__)
    {
        size_t n = 0;
        char* info = SDL_LoadFile("/etc/os-release", &n);

        if (info) {
            Report_Tail(info, "PRETTY_NAME=", out, size);
            SDL_free(info);
        }
    }
#endif
}

static void Report_Datos(reportBuf_t* b) {
    char line[256], extra[160];
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));

    Report_Puts(b, "{");
    if (reportChecks[REPORT_SYSTEM]) {
        Report_Os(extra, sizeof(extra));
        SDL_snprintf(line, sizeof(line), "%s%s%s", SDL_GetPlatform(), extra[0] ? " " : "", extra);
        Report_Json(b, "sistema", line);
        Report_Cpu(extra, sizeof(extra));
        SDL_snprintf(line, sizeof(line), "%s%s%d threads", extra, extra[0] ? ", " : "", SDL_GetNumLogicalCPUCores());
        Report_Json(b, "procesador", line);
        SDL_snprintf(line, sizeof(line), "%d MB", SDL_GetSystemRAM());
        Report_Json(b, "memoria", line);
        Report_Gpu(extra, sizeof(extra));
        if (extra[0]) {
            Report_Json(b, "grafica", extra);
        }
        if (mode) {
            SDL_snprintf(line, sizeof(line), "%dx%d @ %.0f Hz", mode->w, mode->h, mode->refresh_rate);
            Report_Json(b, "pantalla", line);
        }
    }
    if (reportChecks[REPORT_VERSIONS]) {
        Report_Json(b, "version", installedVersion);
        Report_Json(b, "launcher", PRODUCT_VERSION);
        Report_Json(b, "canal", betaChannel ? "beta" : "stable");
        Report_Json(b, "renderer", Renderer_Vulkan() ? "vulkan" : "opengl");
        Report_Json(b, "idioma", langCodes[lang]);
    }
    Report_Puts(b, b->len > 1 ? "\n}" : "}");
}

static char* Report_Log(const char* file, size_t* size) {
    char path[1200];
    char* data;
    char* clean;
    size_t n = 0, from = 0, i;

    *size = 0;
    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/%s", basePath, file);
    data = SDL_LoadFile(path, &n);
    if (!data) {
        return NULL;
    }
    if (n > REPORT_LOG_MAX - 8192) {
        from = n - (REPORT_LOG_MAX - 8192);
        while (from < n && data[from] != '\n') {
            from++;
        }
        if (from < n) {
            from++;
        }
    }
    clean = SDL_malloc((n - from) * 2 + 16);
    if (!clean) {
        SDL_free(data);
        return NULL;
    }
    *size = Crash_Hide(data + from, n - from, clean);
    SDL_free(data);
    for (i = 0; i < *size; i++) {
        if (!clean[i]) {
            clean[i] = ' ';
        }
    }
    if (*size > REPORT_LOG_MAX) {
        *size = REPORT_LOG_MAX;
    }
    return clean;
}

static const char* Report_Kind(const unsigned char* d, size_t n) {
    if (n >= 8 && d[0] == 0x89 && d[1] == 'P' && d[2] == 'N' && d[3] == 'G' && d[4] == 0x0d && d[5] == 0x0a && d[6] == 0x1a && d[7] == 0x0a) {
        return "png";
    }
    if (n >= 3 && d[0] == 0xff && d[1] == 0xd8 && d[2] == 0xff) {
        return "jpg";
    }
    return NULL;
}

static void Report_Size(reportBuf_t* view, const char* field, const char* name, size_t n) {
    char line[200];

    SDL_snprintf(line, sizeof(line), "%s: %s (%d KB)\n", field, name, (int)((n + 1023) / 1024));
    Report_Puts(view, line);
}

static void Report_Part(reportBuf_t* body, const char* bound, const char* field, const char* name, const char* type) {
    Report_Puts(body, "--");
    Report_Puts(body, bound);
    Report_Puts(body, "\r\nContent-Disposition: form-data; name=\"");
    Report_Puts(body, field);
    if (name) {
        Report_Puts(body, "\"; filename=\"");
        Report_Puts(body, name);
        Report_Puts(body, "\"\r\nContent-Type: ");
        Report_Puts(body, type);
    } else {
        Report_Puts(body, "\"");
    }
    Report_Puts(body, "\r\n\r\n");
}

static void Report_File(reportBuf_t* body, reportBuf_t* view, const char* bound, const char* field, const char* name, const char* type,
                        const void* data, size_t n) {
    if (body) {
        Report_Part(body, bound, field, name, type);
        Report_Put(body, data, n);
        Report_Puts(body, "\r\n");
    }
    if (view) {
        Report_Size(view, field, name, n);
    }
}

static void Report_Logs(reportBuf_t* body, reportBuf_t* view, const char* bound, const char* file, const char* name) {
    size_t n;
    char* data = Report_Log(file, &n);

    if (data) {
        Report_File(body, view, bound, "registro", name, "text/plain", data, n);
        SDL_free(data);
    }
}

static void Report_Dump(reportBuf_t* body, reportBuf_t* view, const char* bound) {
    char path[1200], txt[1200];
    SDL_PathInfo dump, crash;
    size_t n = 0;
    unsigned char* data;

    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/crash.dmp", basePath);
    SDL_snprintf(txt, sizeof(txt), "%s" BASE_DIR "/crash.txt", basePath);
    if (!SDL_GetPathInfo(path, &dump) || dump.type != SDL_PATHTYPE_FILE || dump.size > REPORT_DUMP_MAX) {
        return;
    }
    if (!SDL_GetPathInfo(txt, &crash) || dump.modify_time + (SDL_Time)SDL_SECONDS_TO_NS(120) < crash.modify_time) {
        return;
    }
    data = SDL_LoadFile(path, &n);
    if (data && n >= 32 && n <= REPORT_DUMP_MAX && !SDL_memcmp(data, "MDMP", 4)) {
        Report_File(body, view, bound, "volcado", "crash.dmp", "application/octet-stream", data, n);
    }
    SDL_free(data);
}

static bool Report_Build(reportBuf_t* body, reportBuf_t* view) {
    reportBuf_t datos;
    char bound[48], name[32];
    int i;

    SDL_zero(datos);
    SDL_snprintf(bound, sizeof(bound), "qzreporte%08x%08x", (unsigned)SDL_rand_bits(), (unsigned)SDL_rand_bits());
    SDL_snprintf(reportType, sizeof(reportType), "multipart/form-data; boundary=%s", bound);
    Report_Datos(&datos);
    if (body) {
        Report_Part(body, bound, "texto", NULL, NULL);
        Report_Puts(body, reportText);
        Report_Puts(body, "\r\n");
        if (reportName[0]) {
            Report_Part(body, bound, "discord", NULL, NULL);
            Report_Puts(body, reportName);
            Report_Puts(body, "\r\n");
        }
        Report_Part(body, bound, "datos", NULL, NULL);
        Report_Puts(body, datos.data ? datos.data : "{}");
        Report_Puts(body, "\r\n");
    }
    if (view) {
        Report_Puts(view, "texto\n");
        Report_Puts(view, reportText[0] ? reportText : "-");
        Report_Puts(view, "\n\ndiscord\n");
        Report_Puts(view, reportName[0] ? reportName : "-");
        Report_Puts(view, "\n\ndatos\n");
        Report_Puts(view, datos.data ? datos.data : "{}");
        Report_Puts(view, "\n\n");
    }
    Report_Free(&datos);
    if (reportChecks[REPORT_LOGS]) {
        Report_Logs(body, view, bound, "qconsole.log", "qconsole.log");
        Report_Logs(body, view, bound, "launcher.log", "launcher.log");
    }
    if (reportChecks[REPORT_CRASH] && reportHasCrash) {
        Report_Logs(body, view, bound, "crash.txt", "crash.txt");
        Report_Dump(body, view, bound);
    }
    if (reportChecks[REPORT_CONFIG]) {
        Report_Logs(body, view, bound, "qzconfig.cfg", "config.cfg");
    }
    for (i = 0; i < reportImageCount; i++) {
        size_t n = 0;
        void* data = SDL_LoadFile(reportImages[i], &n);
        const char* kind = data ? Report_Kind(data, n) : NULL;

        if (kind && n <= REPORT_IMAGE_MAX) {
            SDL_snprintf(name, sizeof(name), "imagen-%d.%s", i + 1, kind);
            Report_File(body, view, bound, "imagen", name, kind[0] == 'p' ? "image/png" : "image/jpeg", data, n);
        }
        SDL_free(data);
    }
    if (body) {
        Report_Puts(body, "--");
        Report_Puts(body, bound);
        Report_Puts(body, "--\r\n");
    }
    return !(body && body->bad) && !(view && view->bad);
}

static int SDLCALL Report_Thread(void* data) {
    char out[512];
    const char* v;
    long code;
    int id = 0;

    (void)data;
    code = Http_Upload(REPORT_URL, reportBody.data, reportBody.len, reportType, out, sizeof(out));
    if (code == 200 && (v = Json_Value(out, "\"id\"")) != NULL) {
        id = SDL_atoi(v);
    }
    reportId = id;
    SDL_SetAtomicInt(&reportState, id > 0 ? REPORT_DONE : code == 429 ? REPORT_LIMIT : REPORT_NET);
    Wake();
    return 0;
}

static void Report_Send(void) {
    const char* p = reportText;

    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    while (*p == ' ' || *p == '\n' || *p == '\t') {
        p++;
    }
    if (SDL_strlen(p) < 5) {
        reportShown = REPORT_EMPTY;
        reportFocus = 0;
        return;
    }
    Report_Free(&reportBody);
    if (!Report_Build(&reportBody, NULL)) {
        Report_Free(&reportBody);
        reportShown = REPORT_NET;
        return;
    }
    reportShown = REPORT_IDLE;
    SDL_SetAtomicInt(&reportState, REPORT_SENDING);
    reportThread = SDL_CreateThread(Report_Thread, "report", NULL);
    if (!reportThread) {
        SDL_SetAtomicInt(&reportState, REPORT_IDLE);
        Report_Free(&reportBody);
        reportShown = REPORT_NET;
    }
}

static void Report_ViewMake(void) {
    Report_Free(&reportView);
    if (!Report_Build(NULL, &reportView)) {
        Report_Free(&reportView);
    }
    reportScroll = 0.0f;
}

static void Report_AddImage(const char* path) {
    SDL_PathInfo info;
    unsigned char head[8];
    SDL_IOStream* io;
    size_t got;
    int i;

    if (reportImageCount >= REPORT_IMAGES || !path[0]) {
        return;
    }
    for (i = 0; i < reportImageCount; i++) {
        if (!SDL_strcmp(reportImages[i], path)) {
            return;
        }
    }
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || info.size > REPORT_IMAGE_MAX || info.size < 8) {
        return;
    }
    io = SDL_IOFromFile(path, "rb");
    if (!io) {
        return;
    }
    got = SDL_ReadIO(io, head, sizeof(head));
    SDL_CloseIO(io);
    if (!Report_Kind(head, got)) {
        return;
    }
    SDL_strlcpy(reportImages[reportImageCount++], path, sizeof(reportImages[0]));
    reportShown = REPORT_IDLE;
    if (reportPreview) {
        Report_ViewMake();
    }
}

static void SDLCALL Report_PickDone(void* userdata, const char* const* files, int filter) {
    (void)userdata;
    (void)filter;
    if (files && files[0] && !SDL_GetAtomicInt(&reportPicked)) {
        SDL_strlcpy(reportPickPath, files[0], sizeof(reportPickPath));
        SDL_SetAtomicInt(&reportPicked, 1);
        Wake();
    }
}

static SDL_EnumerationResult SDLCALL Report_Shot(void* userdata, const char* dir, const char* name) {
    reportShot_t* shot = userdata;
    const char* dot = SDL_strrchr(name, '.');
    size_t len = SDL_strlen(dir);
    char path[1024];
    SDL_PathInfo info;
    int i;

    if (!dot || (SDL_strcasecmp(dot, ".png") && SDL_strcasecmp(dot, ".jpg") && SDL_strcasecmp(dot, ".jpeg"))) {
        return SDL_ENUM_CONTINUE;
    }
    SDL_snprintf(path, sizeof(path), "%s%s%s", dir, len && (dir[len - 1] == '/' || dir[len - 1] == '\\') ? "" : "/", name);
    for (i = 0; i < reportImageCount; i++) {
        if (!SDL_strcmp(reportImages[i], path)) {
            return SDL_ENUM_CONTINUE;
        }
    }
    if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE && info.size <= REPORT_IMAGE_MAX && info.modify_time > shot->at) {
        shot->at = info.modify_time;
        SDL_strlcpy(shot->best, path, sizeof(shot->best));
    }
    return SDL_ENUM_CONTINUE;
}

static void Report_Recent(void) {
    char dir[1200];
    reportShot_t shot;

    SDL_zero(shot);
    shot.at = -1;
    SDL_snprintf(dir, sizeof(dir), "%s" BASE_DIR "/screenshots", basePath);
    SDL_EnumerateDirectory(dir, Report_Shot, &shot);
    if (shot.best[0]) {
        Report_AddImage(shot.best);
    }
}

static void Report_Open(void) {
    char path[1200];
    SDL_PathInfo info;
    int i;

    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/crash.txt", basePath);
    reportHasCrash = gameFound && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
    for (i = 0; i < REPORT_CHECKS; i++) {
        reportChecks[i] = i != REPORT_CONFIG;
    }
    reportChecks[REPORT_CRASH] = reportHasCrash;
    reportPreview = false;
    reportShown = REPORT_IDLE;
    reportFocus = 0;
    reportScroll = 0.0f;
    reportOpen = true;
    optsOpen = false;
    langOpen = false;
    boxOpen = false;
}

static void Report_Close(void) {
    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    reportOpen = false;
    reportPreview = false;
    Report_Free(&reportView);
}

static void Report_Type(const char* text) {
    char* buf = reportFocus ? reportName : reportText;
    size_t max = reportFocus ? REPORT_NAME : REPORT_TEXT, n = SDL_strlen(buf);
    const unsigned char* p = (const unsigned char*)text;

    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    while (*p) {
        unsigned char c = *p;
        size_t len = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : 4, k;

        for (k = 1; k < len && p[k]; k++) {
        }
        if (k < len) {
            break;
        }
        if (len == 1 && (c == '\r' || c == 0x7f || (c < 0x20 && c != '\n' && c != '\t') || (reportFocus && (c == '\n' || c == '\t')))) {
            p++;
            continue;
        }
        if (n + len > max) {
            break;
        }
        if (c == '\t') {
            buf[n++] = ' ';
        } else {
            SDL_memcpy(buf + n, p, len);
            n += len;
        }
        p += len;
    }
    buf[n] = '\0';
    reportShown = REPORT_IDLE;
}

static void Report_Key(SDL_Keycode key) {
    char* buf = reportFocus ? reportName : reportText;
    bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;

    if (key == SDLK_ESCAPE) {
        Report_Close();
        return;
    }
    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    if (key == SDLK_TAB) {
        reportFocus = !reportFocus;
    } else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && ctrl) {
        Report_Send();
    } else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && !reportFocus) {
        Report_Type("\n");
    } else if (key == SDLK_BACKSPACE) {
        size_t n = SDL_strlen(buf);

        while (n > 0 && ((unsigned char)buf[n - 1] & 0xC0) == 0x80) {
            n--;
        }
        if (n > 0) {
            n--;
        }
        buf[n] = '\0';
    } else if (key == SDLK_V && ctrl) {
        char* clip = SDL_GetClipboardText();

        if (clip) {
            Report_Type(clip);
            SDL_free(clip);
        }
    }
}

static void Report_Wheel(float y) {
    if (reportPreview) {
        reportScroll = SDL_clamp(reportScroll - y * 48.0f, 0.0f, reportViewMost);
    }
}

static void Report_Press(int index) {
    if (index == BTN_REPORT_CANCEL) {
        Report_Close();
        return;
    }
    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    if (index == BTN_REPORT_TEXT || index == BTN_REPORT_NAME) {
        reportFocus = index == BTN_REPORT_NAME;
    } else if (index == BTN_REPORT_ATTACH) {
        static const SDL_DialogFileFilter filters[] = {{"PNG, JPG", "png;jpg;jpeg"}};

        SDL_ShowOpenFileDialog(Report_PickDone, NULL, window, filters, 1, NULL, false);
    } else if (index == BTN_REPORT_RECENT) {
        Report_Recent();
    } else if (index >= BTN_REPORT_IMG_0 && index < BTN_REPORT_IMG_0 + reportImageCount) {
        int i;

        for (i = index - BTN_REPORT_IMG_0; i + 1 < reportImageCount; i++) {
            SDL_strlcpy(reportImages[i], reportImages[i + 1], sizeof(reportImages[0]));
        }
        reportImageCount--;
        if (reportPreview) {
            Report_ViewMake();
        }
    } else if (index >= BTN_REPORT_CHK_0 && index < BTN_REPORT_CHK_0 + REPORT_CHECKS) {
        reportChecks[index - BTN_REPORT_CHK_0] = !reportChecks[index - BTN_REPORT_CHK_0];
    } else if (index == BTN_REPORT_PREVIEW) {
        reportPreview = !reportPreview;
        if (reportPreview) {
            Report_ViewMake();
        } else {
            Report_Free(&reportView);
        }
    } else if (index == BTN_REPORT_SEND) {
        Report_Send();
    }
}

static void Report_Poll(void) {
    int state = SDL_GetAtomicInt(&reportState);

    if (state != REPORT_IDLE && state != REPORT_SENDING) {
        SDL_WaitThread(reportThread, NULL);
        reportThread = NULL;
        Report_Free(&reportBody);
        SDL_SetAtomicInt(&reportState, REPORT_IDLE);
        if (state == REPORT_DONE) {
            char line[200];

            SDL_snprintf(line, sizeof(line), T(TXT_REPORT_DONE), reportId);
            Toast(line);
            if (reportChecks[REPORT_CRASH] && reportHasCrash) {
                Crash_Clear();
            }
            reportText[0] = '\0';
            reportName[0] = '\0';
            reportImageCount = 0;
            Report_Close();
        } else {
            reportShown = state;
        }
    }
    if (SDL_GetAtomicInt(&reportPicked)) {
        Report_AddImage(reportPickPath);
        SDL_SetAtomicInt(&reportPicked, 0);
    }
    if (reportOpen && !SDL_TextInputActive(window)) {
        SDL_StartTextInput(window);
    } else if (!reportOpen && reportTyping && !findTyping) {
        SDL_StopTextInput(window);
    }
    reportTyping = reportOpen;
}

static float Report_Lines(int font, float x, float y, float width, float lineH, Uint32 rgba, const char* text) {
    char* line = reportDraw;
    char* end;

    SDL_strlcpy(reportDraw, text, sizeof(reportDraw));
    wrapPlain = true;
    for (;;) {
        end = SDL_strchr(line, '\n');
        if (end) {
            *end = '\0';
        }
        y = line[0] ? Draw_Wrapped(font, x, y, width, lineH, rgba, line) : y + lineH;
        if (!end) {
            break;
        }
        line = end + 1;
    }
    wrapPlain = false;
    return y;
}

static void Report_Clip(float x, float y, float w, float h) {
    SDL_Rect clip;

    clip.x = (int)(x * uiScale);
    clip.y = (int)(y * uiScale);
    clip.w = (int)(w * uiScale);
    clip.h = (int)(h * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
}

static void Report_Field(int index, float x, float y, float w, float h, bool focus) {
    Button_Set(index, x, y, w, h, true);
    Draw_Round(x, y, w, h, ITEM_R, COL_P1);
    Draw_RoundLine(x, y, w, h, ITEM_R, focus ? COL_W70 : Col_Mix(COL_P4, COL_W40, heat[index]));
}
