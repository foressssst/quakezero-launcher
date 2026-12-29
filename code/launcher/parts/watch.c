#define WATCH_EDGE 16.0f
#define WATCH_W 408.0f
#define WATCH_H 216.0f
#define WATCH_EVERY 60000
#define WATCH_SHOW 15000
#define WATCH_AGAIN 600000
#define WATCH_EMPTY 2
#define WATCH_WAIT 2500
#define WATCH_FACES 3

typedef struct {
    Uint64 key;
    int humans;
    bool heard;
    char addr[48];
    srvCard_t card;
} watchAsk_t;

typedef struct {
    Uint64 key, told;
    int empty;
} watchSeen_t;

static watchAsk_t watchAsks[FAV_MAX];
static watchSeen_t watchSeen[FAV_MAX];
static watchAsk_t watchLine[4];
static SDL_AtomicInt watchState;
static SDL_Window* watchWindow;
static SDL_Surface* watchFace[WATCH_FACES];
static int watchAskCount, watchSeenCount, watchLineCount, watchHot;
static Uint64 watchUntil, watchTick, watchWait;
static float watchHeat[WATCH_FACES], watchShown;
static bool watchLeaving;

static const char* Watch_Map(void) {
    return watchLineCount ? watchLine[0].card.map : NULL;
}

static Uint64 Watch_Every(void) {
#ifdef LAUNCHER_SHOT
    const char* v = SDL_getenv("LAUNCHER_AVISO_CADA");

    if (v) {
        return SDL_strtoull(v, NULL, 10);
    }
#endif
    return WATCH_EVERY;
}

static void Watch_Read(pingSocket_t s, const unsigned char* ask, int size) {
    unsigned char reply[1400], again[64];
    struct sockaddr_in from;
    pingLen_t len = sizeof(from);
    Uint64 key;
    int n = (int)recvfrom(s, (char*)reply, sizeof(reply), 0, (struct sockaddr*)&from, &len), i;

    if (n < 9 || reply[0] != 0xFF || reply[1] != 0xFF || reply[2] != 0xFF || reply[3] != 0xFF) {
        return;
    }
    key = ((Uint64)ntohl(from.sin_addr.s_addr) << 16) | ntohs(from.sin_port);
    for (i = 0; i < watchAskCount && watchAsks[i].key != key; i++) {
    }
    if (i == watchAskCount || watchAsks[i].heard) {
        return;
    }
    if (reply[4] == 'A' && size + 4 <= (int)sizeof(again)) {
        SDL_memcpy(again, ask, (size_t)size);
        SDL_memcpy(again + size, reply + 5, 4);
        Ping_Send(s, key, again, size + 4);
    } else if (reply[4] == 'I') {
        watchAsks[i].heard = true;
        watchAsks[i].humans = Ping_Humans(reply + 5, n - 5);
        Info_Read(reply + 5, n - 5, &watchAsks[i].card);
    }
}

static int SDLCALL Watch_Thread(void* unused) {
    static const unsigned char ask[] = "\xFF\xFF\xFF\xFFTSource Engine Query";
    pingSocket_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    int tries, i;

    (void)unused;
    for (tries = 0; tries < 2 && s != PING_BAD; tries++) {
        Uint64 until;

        for (i = 0; i < watchAskCount; i++) {
            if (!watchAsks[i].heard) {
                Ping_Send(s, watchAsks[i].key, ask, (int)sizeof(ask));
            }
        }
        for (until = SDL_GetTicks() + 1000; SDL_GetTicks() < until;) {
            struct timeval wait = {0, 100000};
            fd_set ready;

            FD_ZERO(&ready);
            FD_SET(s, &ready);
            if (select((int)s + 1, &ready, NULL, NULL, &wait) > 0) {
                Watch_Read(s, ask, (int)sizeof(ask));
            }
        }
    }
    if (s != PING_BAD) {
#ifdef _WIN32
        closesocket(s);
#else
        close(s);
#endif
    }
    SDL_SetAtomicInt(&watchState, 2);
    Wake();
    return 0;
}

static watchSeen_t* Watch_Seen(Uint64 key) {
    int i;

    for (i = 0; i < watchSeenCount; i++) {
        if (watchSeen[i].key == key) {
            return &watchSeen[i];
        }
    }
    i = watchSeenCount < FAV_MAX ? watchSeenCount++ : 0;
    SDL_zero(watchSeen[i]);
    watchSeen[i].key = key;
    return &watchSeen[i];
}

static bool Watch_Quiet(void) {
#ifdef _WIN32
    QUERY_USER_NOTIFICATION_STATE state;

    return SUCCEEDED(SHQueryUserNotificationState(&state)) && state != QUNS_ACCEPTS_NOTIFICATIONS;
#else
    return false;
#endif
}

static void Watch_Merge(void) {
    Uint64 now = SDL_GetTicks();
    int i;

    for (i = 0; i < watchAskCount; i++) {
        const watchAsk_t* a = &watchAsks[i];
        watchSeen_t* seen = Watch_Seen(a->key);

        if (a->humans > 0 && seen->empty >= WATCH_EMPTY && Fav_Find(a->addr) >= 0 && (!seen->told || now - seen->told > WATCH_AGAIN) &&
            watchLineCount < (int)SDL_arraysize(watchLine) && !Watch_Quiet()) {
            seen->told = now;
            watchLine[watchLineCount++] = *a;
        }
        if (a->humans >= 0) {
            seen->empty = a->humans ? 0 : SDL_min(seen->empty + 1, WATCH_EMPTY);
        }
    }
}

static void Watch_Ask(void) {
    SDL_Thread* thread;
    int i;

    watchAt = SDL_GetTicks();
    watchAskCount = 0;
    for (i = 0; i < favCount; i++) {
        watchAsk_t* a = &watchAsks[watchAskCount];

        SDL_zerop(a);
        a->key = Ping_Key(favAddr[i]);
        a->humans = -1;
        SDL_strlcpy(a->addr, favAddr[i], sizeof(a->addr));
        watchAskCount += a->key != 0;
    }
    if (!watchAskCount) {
        return;
    }
#ifdef _WIN32
    Ping_Sockets();
#endif
    SDL_SetAtomicInt(&watchState, 1);
    thread = SDL_CreateThread(Watch_Thread, "favoritos", NULL);
    if (thread) {
        SDL_DetachThread(thread);
    } else {
        SDL_SetAtomicInt(&watchState, 0);
    }
}

static void Watch_Join(SDL_FRect* r) {
    r->w = Caps_Width(FONT_SMALLB, T(TXT_JOIN), TRACK_BUTTON) + 40.0f;
    r->h = JOIN_H;
    r->x = WATCH_W - 20.0f - r->w;
    r->y = WATCH_H - 20.0f - r->h;
}

static int Watch_At(float x, float y) {
    SDL_FRect r;

    Watch_Join(&r);
    if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) {
        return 1;
    }
    return x >= WATCH_W - 40.0f && x < WATCH_W && y >= 0.0f && y < 40.0f ? 2 : 0;
}

static void Watch_Where(const watchAsk_t* a, char* out, size_t size) {
    const char* mode = World_Mode(a->card.tags);

    SDL_snprintf(out, size, "%s%s%s", mode, mode[0] ? " - " : "", Map_Title(a->card.map));
}

static void Watch_Paint(int hot) {
    const watchAsk_t* a = &watchLine[0];
    const shot_t* shot = Shot_Find(a->card.map);
    bool club = Srv_Club(a->addr) >= 0;
    float w = WATCH_W, h = WATCH_H, mid, tw;
    char line[96];
    SDL_FRect r;
    Uint32 ink = hot == 2 ? COL_WHITE : COL_W70;

    shot = shot ? shot : Shot_Find("*default");
    Watch_Join(&r);
    mid = r.y + r.h * 0.5f;
    Draw_Rect(0.0f, 0.0f, w, h, COL_P1);
    if (shot) {
        Draw_RoundCrop(&shot->img, 0.0f, 0.0f, w, h, 0.0f, Col_Gray(1.0f, 1.0f), 1.0f, 0.5f);
    }
    Draw_Shade(0.0f, 0.0f, w, 80.0f, 0.90f, 0.0f, true);
    Draw_Shade(0.0f, h - 176.0f, w, 116.0f, 0.0f, 0.86f, true);
    Draw_Shade(0.0f, h - 60.0f, w, 60.0f, 0.86f, 0.96f, true);
    Draw_Image(&logo, 16.0f, 12.0f, 26.0f, 26.0f, 1.0f);
    Draw_Text(FONT_BODY, 52.0f, Text_Mid(FONT_BODY, 25.0f), COL_WHITE, Text_Fit(FONT_BODY, T(TXT_WATCH_HEAD), w - 102.0f), -1);
    Watch_Where(a, line, sizeof(line));
    Draw_CapsFit(FONT_NAV, 20.0f, h - 113.0f, COL_W85, line, TRACK_CAPS, w - 40.0f);
    tw = Draw_CapsFit(FONT_SCORE, 19.0f, h - 83.0f, COL_WHITE, Front_Short(a->card.name[0] ? a->card.name : a->addr), 0.6f, w - 40.0f - (club ? SEAL_ICON + 8.0f : 0.0f));
    if (club) {
        Draw_Seal(27.0f + tw, h - 83.0f, SEAL_ICON);
    }
    SDL_snprintf(line, sizeof(line), "%d", a->humans);
    tw = Text_Width(FONT_SV_COUNT, line, -1);
    Draw_Text(FONT_SV_COUNT, 20.0f, Text_Mid(FONT_SV_COUNT, mid), COL_WHITE, line, -1);
    SDL_snprintf(line, sizeof(line), " %s %d", T(TXT_OF), a->card.max);
    Draw_Text(FONT_SV_OF, 20.0f + tw, Text_Mid(FONT_SV_OF, mid), COL_W85, line, -1);
    Draw_Round(r.x, r.y, r.w, r.h, PILL, hot == 1 ? COL_PURE : Col_Alpha(COL_WHITE, 0.92f));
    Draw_Caps(FONT_SMALLB, r.x + 20.0f, mid, COL_INK, T(TXT_JOIN), TRACK_BUTTON);
    Draw_Spin(&iconSlash, w - 32.0f, 18.0f, 0.0f, ink);
    Draw_Spin(&iconSlash, w - 32.0f, 18.0f, 90.0f, ink);
}

static void Watch_Corners(SDL_Surface* s) {
    float r = PANEL_R * uiScale;
    int x, y, k;

    for (y = 0; y < s->h; y++) {
        Uint8* row = (Uint8*)s->pixels + y * s->pitch;
        float dy = SDL_max(r - (float)y - 0.5f, (float)y + 0.5f - ((float)s->h - r));

        for (x = 0; dy > 0.0f && x < s->w; x++) {
            float dx = SDL_max(r - (float)x - 0.5f, (float)x + 0.5f - ((float)s->w - r)), in;

            if (dx <= 0.0f) {
                continue;
            }
            in = SDL_clamp(r + 0.5f - SDL_sqrtf(dx * dx + dy * dy), 0.0f, 1.0f);
            for (k = 0; k < 4; k++) {
                row[x * 4 + k] = (Uint8)((float)row[x * 4 + k] * in + 0.5f);
            }
        }
    }
}

static SDL_Surface* Watch_Layer(int hot, SDL_PixelFormat format) {
    int w = (int)(WATCH_W * uiScale + 0.5f), h = (int)(WATCH_H * uiScale + 0.5f);
    SDL_Texture* sheet = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h);
    SDL_Surface *pixels = NULL, *made = NULL;
    float keepFade = slideFade, keepSlide = slideX;

    if (sheet && SDL_SetRenderTarget(renderer, sheet)) {
        slideFade = 1.0f;
        slideX = 0.0f;
        Watch_Paint(hot);
        slideFade = keepFade;
        slideX = keepSlide;
        pixels = SDL_RenderReadPixels(renderer, NULL);
        SDL_SetRenderTarget(renderer, NULL);
    }
    if (sheet) {
        SDL_DestroyTexture(sheet);
    }
    if (pixels) {
        made = SDL_ConvertSurface(pixels, format);
        SDL_DestroySurface(pixels);
    }
    if (made) {
        Watch_Corners(made);
    }
    return made;
}

static void Watch_Close(void) {
    int i;

    for (i = 0; i < WATCH_FACES; i++) {
        SDL_DestroySurface(watchFace[i]);
        watchFace[i] = NULL;
    }
    if (watchWindow) {
        SDL_DestroyWindow(watchWindow);
        watchWindow = NULL;
    }
}

static void Watch_Compose(void) {
    SDL_Surface* out = SDL_GetWindowSurface(watchWindow);
    float open = 1.0f - (1.0f - watchShown) * (1.0f - watchShown) * (1.0f - watchShown);
    int fade = (int)((watchLeaving ? watchShown : open) * 256.0f), hot[WATCH_FACES], x, y, i;
    int skip = watchLeaving ? 0 : (int)((1.0f - open) * WATCH_EDGE * uiScale + 0.5f);

    if (!out || SDL_BYTESPERPIXEL(out->format) != 4) {
        return;
    }
    for (i = 1; i < WATCH_FACES; i++) {
        hot[i] = (int)(watchHeat[i] * 256.0f);
    }
    SDL_ClearSurface(out, 0.0f, 0.0f, 0.0f, 0.0f);
    for (y = 0; y < SDL_min(out->h, watchFace[0]->h); y++) {
        const Uint8 *a = (const Uint8*)watchFace[0]->pixels + y * watchFace[0]->pitch, *b = (const Uint8*)watchFace[1]->pixels + y * watchFace[1]->pitch;
        const Uint8* c = (const Uint8*)watchFace[2]->pixels + y * watchFace[2]->pitch;
        Uint8* to = (Uint8*)out->pixels + y * out->pitch + skip * 4;
        int n = SDL_min(out->w - skip, watchFace[0]->w) * 4;

        for (x = 0; x < n; x++) {
            int v = a[x] + (((b[x] - a[x]) * hot[1] + (c[x] - a[x]) * hot[2]) >> 8);

            to[x] = (Uint8)((v * fade) >> 8);
        }
    }
    SDL_UpdateWindowSurface(watchWindow);
}

static bool Watch_Moving(void) {
    int i;

    for (i = 1; watchWindow && i < WATCH_FACES; i++) {
        if (watchHeat[i] != (watchHot == i ? 1.0f : 0.0f)) {
            return true;
        }
    }
    return watchWindow && (watchLeaving || watchShown < 1.0f);
}

static void Watch_Step(void) {
    Uint64 now = SDL_GetTicks();
    float dt = SDL_min((float)(now - watchTick) / 1000.0f, 0.05f);
    int i;

    watchTick = now;
    if (!Watch_Moving()) {
        return;
    }
    watchShown = SDL_clamp(watchShown + (watchLeaving ? -dt / 0.16f : dt / 0.28f), 0.0f, 1.0f);
    for (i = 1; i < WATCH_FACES; i++) {
        watchHeat[i] = SDL_clamp(watchHeat[i] + (watchHot == i ? dt : -dt) / 0.12f, 0.0f, 1.0f);
    }
    Watch_Compose();
#ifdef _WIN32
    DwmFlush();
#endif
}

static void Watch_Open(void) {
    int w = (int)((WATCH_W + WATCH_EDGE) * uiScale + 0.5f), h = (int)(WATCH_H * uiScale + 0.5f), i;
    SDL_Surface* out;
    SDL_Rect area;
    bool ok;

    watchWindow = SDL_CreateWindow("Quake Zero", w, h,
                                   SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN | SDL_WINDOW_UTILITY | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_NOT_FOCUSABLE |
                                       SDL_WINDOW_TRANSPARENT);
    out = watchWindow ? SDL_GetWindowSurface(watchWindow) : NULL;
    ok = out != NULL;
    for (i = 0; ok && i < WATCH_FACES; i++) {
        watchFace[i] = Watch_Layer(i, out->format);
        ok = watchFace[i] != NULL;
    }
    if (!ok) {
        Watch_Close();
        return;
    }
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_AVISO_FOTO")) {
        SDL_SavePNG(watchFace[0], SDL_getenv("LAUNCHER_AVISO_FOTO"));
    }
#endif
    if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area)) {
        SDL_SetWindowPosition(watchWindow, area.x + area.w - w, area.y + area.h - h - (int)(WATCH_EDGE * uiScale));
    }
    watchHot = 0;
    SDL_zeroa(watchHeat);
    watchShown = 0.0f;
    watchLeaving = false;
    watchTick = SDL_GetTicks();
    watchUntil = watchTick + WATCH_SHOW;
    Watch_Compose();
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_AVISO")) {
        return;
    }
#endif
    SDL_ShowWindow(watchWindow);
}

static void Watch_Next(void) {
    Watch_Close();
    watchWait = 0;
    if (watchLineCount) {
        watchLineCount--;
        SDL_memmove(&watchLine[0], &watchLine[1], sizeof(watchLine[0]) * (size_t)watchLineCount);
    }
}

static bool Watch_Ready(void) {
    const char* map = watchLine[0].card.map;

    watchWait = watchWait ? watchWait : SDL_GetTicks();
    return fontsReady && (Shot_Find(map) || !Shot_Name(map) || SDL_GetTicks() - watchWait > WATCH_WAIT);
}

#ifdef LAUNCHER_SHOT
static void Watch_Sample(void) {
    const char* map = SDL_getenv("LAUNCHER_AVISO");
    watchAsk_t* a = &watchLine[0];

    if (!map || !serverCount || watchLineCount || SDL_getenv("LAUNCHER_AVISO_CADA")) {
        return;
    }
    watchOn = true;
    watchLineCount = 1;
    SDL_strlcpy(a->addr, servers[0].addr, sizeof(a->addr));
    SDL_strlcpy(a->card.name, "quakeclub.com/quakezero | CA #1", sizeof(a->card.name));
    SDL_strlcpy(a->card.map, map, sizeof(a->card.map));
    SDL_strlcpy(a->card.tags, "clanarena", sizeof(a->card.tags));
    a->card.max = 32;
    a->humans = 1;
}
#endif

static void Watch_Poll(void) {
#ifdef LAUNCHER_SHOT
    Watch_Sample();
#endif
    if (SDL_GetAtomicInt(&watchState) == 2) {
        if (watchOn && !gameProcess) {
            Watch_Merge();
        }
        SDL_SetAtomicInt(&watchState, 0);
    }
    if (!watchOn || gameProcess) {
        watchSeenCount = watchLineCount = 0;
        Watch_Close();
        return;
    }
    if (watchWindow) {
        watchLeaving = watchLeaving || (SDL_GetTicks() > watchUntil && !watchHot);
        Watch_Step();
        if (watchLeaving && watchShown <= 0.0f) {
            Watch_Next();
        }
    } else if (watchLineCount && Watch_Ready()) {
        Watch_Open();
        if (!watchWindow) {
            Watch_Next();
        }
    }
    if (SDL_GetAtomicInt(&watchState) == 0 && (!watchAt || SDL_GetTicks() - watchAt >= Watch_Every()) && !Game_Open()) {
        Watch_Ask();
    }
}

static bool Watch_Event(const SDL_Event* event) {
    if (!watchWindow || SDL_GetWindowFromEvent(event) != watchWindow) {
        return false;
    }
    switch (event->type) {
        case SDL_EVENT_MOUSE_MOTION:
            watchHot = watchLeaving ? 0 : Watch_At(event->motion.x / uiScale, event->motion.y / uiScale);
            watchUntil = SDL_max(watchUntil, SDL_GetTicks() + WATCH_SHOW / 3);
            break;
        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            watchHot = 0;
            break;
        case SDL_EVENT_WINDOW_EXPOSED:
            SDL_UpdateWindowSurface(watchWindow);
            break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            watchLeaving = true;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event->button.button != SDL_BUTTON_LEFT || watchLeaving) {
                break;
            }
            watchHot = Watch_At(event->button.x / uiScale, event->button.y / uiScale);
            if (watchHot != 2) {
                SDL_strlcpy(frontAddr, watchLine[0].addr, sizeof(frontAddr));
            }
            if (watchHot == 1 && Join_Ready()) {
                SDL_strlcpy(joinNow, watchLine[0].addr, sizeof(joinNow));
            } else if (watchHot != 2) {
                Window_FromTray();
            }
            watchHot = 0;
            watchLeaving = true;
            break;
        default:
            break;
    }
    return true;
}
