static void Draw_Page(void) {
    Draw_Color(COL_PAGE);
    SDL_RenderClear(renderer);
}

static void Draw_Shadow(float x, float y, float w, float h, float radius, float alpha) {
    int i;

    for (i = 1; i <= 6; i++) {
        float g = (float)i * 2.5f;

        Draw_Round(x - g, y - g + 3.0f, w + g * 2.0f, h + g * 2.0f, radius + g, Col_Alpha(COL_SHADE, alpha));
    }
}

static bool Season_On(void) {
    int remote = SDL_GetAtomicInt(&seasonRemote);
    SDL_Time now;
    SDL_DateTime date;
    const char* force = SDL_getenv("LAUNCHER_TEMPORADA");

    if (force && force[0]) {
        return !SDL_strcmp(force, "navidad");
    }
    if (remote) {
        return remote == SEASON_ON;
    }
    if (!SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now - (SDL_Time)3 * 3600 * SDL_NS_PER_SECOND, &date, false)) {
        return false;
    }
    return date.month == 12 && date.day >= 13 && date.day <= 25;
}

static bool Snow_Wanted(void) {
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_TEMPORADA") && SDL_getenv("LAUNCHER_TEMPORADA")[0]) {
        return Season_On();
    }
#endif
#ifdef _WIN32
    BOOL animate = TRUE;

    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0) && !animate) {
        return false;
    }
#endif
    return Season_On() && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED));
}

#define HAT_SIZE 0.86f
#define SNOWCAP_MAX 320

static image_t hat;


static void Cap_Point(SDL_Vertex* v, float x, float y, Uint32 rgba, float alpha) {
    v->position.x = Px_X(x);
    v->position.y = Px_Y(y);
    v->color.r = (float)((rgba >> 24) & 255) / 255.0f;
    v->color.g = (float)((rgba >> 16) & 255) / 255.0f;
    v->color.b = (float)((rgba >> 8) & 255) / 255.0f;
    v->color.a = (float)(rgba & 255) / 255.0f * alpha;
    v->tex_coord.x = v->tex_coord.y = 0.0f;
}

#define SNOW_COUNT 110
#define SNOW_SURFACES 2

typedef struct {
    float x, y, z, r, vx, vy, phase, flutter, amp, rest, melt, sx;
    int on;
} flake_t;

typedef struct {
    float x, y, w, seed;
    bool live;
} snowSurface_t;

static flake_t flakes[SNOW_COUNT];
static snowSurface_t snowSurfaces[SNOW_SURFACES], snowSeen[SNOW_SURFACES];
static bool snowReady;
static Uint64 snowLast;
static float snowClock;

static float Snow_CapLow(float px, float x, float y, float w) {
    float d = SDL_min(px - x, x + w - px);

    return d < PANEL_R ? y + PANEL_R - SDL_sqrtf(SDL_max(PANEL_R * PANEL_R - (PANEL_R - d) * (PANEL_R - d), 0.0f)) : y;
}

static float Snow_CapTop(float px, float x, float y, float w, float seed) {
    float d = SDL_min(px - x, x + w - px), edge = SDL_clamp(d / 10.0f, 0.0f, 1.0f);
    float high = 6.2f + 2.0f * SDL_sinf(px * 0.043f + seed) + 1.3f * SDL_sinf(px * 0.113f + seed * 2.1f) + 0.8f * SDL_sinf(px * 0.29f + seed * 3.7f);

    return Snow_CapLow(px, x, y, w) - (2.5f + (high - 2.5f) * edge) - 3.0f * (1.0f - edge);
}

static float Snow_Wind(float t, float y) {
    float gust = SDL_sinf(t * 0.19f + 1.1f);

    gust = gust > 0.0f ? gust * gust * gust * 34.0f : 0.0f;
    return 9.0f * SDL_sinf(t * 0.11f) + 6.0f * SDL_sinf(t * 0.31f + y * 0.004f) + gust;
}

static void Snow_Seed(flake_t* f, int slot, bool anywhere) {
    f->z = ((float)slot + SDL_randf()) / (float)SNOW_COUNT;
    f->r = 0.7f + 2.6f * f->z * f->z + SDL_randf() * 0.5f;
    f->x = -40.0f + SDL_randf() * (UI_W + 80.0f);
    f->y = anywhere ? SDL_randf() * UI_H : -6.0f - SDL_randf() * 60.0f;
    f->vx = 0.0f;
    f->vy = 14.0f + 46.0f * f->z;
    f->phase = SDL_randf() * 6.2832f;
    f->flutter = 0.8f + SDL_randf() * 1.6f;
    f->amp = 2.0f + 7.0f * f->z;
    f->rest = f->sx = 0.0f;
    f->melt = 2.5f + SDL_randf() * 4.0f;
    f->on = -1;
}

static void Snow_Draw(void) {
    Uint64 now = SDL_GetTicks();
    float dt = snowLast ? SDL_min((float)(now - snowLast) / 1000.0f, 0.1f) : 0.0f, mx = -999.0f, my = -999.0f;
    int i, s;

    snowLast = now;
    snowClock += dt;
    if (!snowReady) {
        for (i = 0; i < SNOW_COUNT; i++) {
            Snow_Seed(&flakes[i], i, true);
        }
        snowReady = true;
    }
    if (SDL_GetMouseFocus() == window) {
        SDL_GetMouseState(&mx, &my);
        mx /= uiScale;
        my /= uiScale;
    }
    SDL_memcpy(snowSeen, snowSurfaces, sizeof(snowSeen));
    for (s = 0; s < SNOW_SURFACES; s++) {
        snowSurfaces[s].live = false;
    }
    for (i = 0; i < SNOW_COUNT; i++) {
        flake_t* f = &flakes[i];
        float alpha = 0.22f + 0.62f * f->z, wind, fall, dx, dy, d, oldy;

        if (f->on >= 0) {
            if (!snowSeen[f->on].live) {
                f->x = snowSeen[f->on].x + f->sx;
                f->on = -1;
                f->vy = 0.0f;
            } else {
                f->rest += dt;
                if (f->rest > f->melt + 1.2f) {
                    Snow_Seed(f, i, false);
                }
                continue;
            }
        }
        wind = Snow_Wind(snowClock, f->y) * (0.35f + 0.65f * f->z);
        fall = 14.0f + 46.0f * f->z + 5.0f * f->r;
        f->vx += (wind - f->vx) * (0.8f + 2.2f * (1.0f - f->z)) * dt;
        f->vy += (fall - f->vy) * 1.5f * dt;
        dx = f->x - mx;
        dy = f->y - my;
        d = SDL_sqrtf(dx * dx + dy * dy);
        if (d < 80.0f && d > 0.5f) {
            float push = (1.0f - d / 80.0f) * (1.0f - d / 80.0f) * 900.0f * dt;

            f->vx += dx / d * push;
            f->vy += dy / d * push;
        }
        f->phase += f->flutter * dt;
        oldy = f->y;
        f->x += (f->vx + f->amp * f->flutter * SDL_cosf(f->phase)) * dt;
        f->y += (f->vy + 0.35f * f->amp * f->flutter * SDL_sinf(f->phase * 1.7f)) * dt;
        if (f->z > 0.25f && f->z < 0.85f) {
            for (s = 0; s < SNOW_SURFACES; s++) {
                snowSurface_t* sf = &snowSeen[s];
                float top;

                if (!sf->live || f->x < sf->x + 6.0f || f->x > sf->x + sf->w - 6.0f) {
                    continue;
                }
                top = Snow_CapTop(f->x, sf->x, sf->y, sf->w, sf->seed) - f->r * 0.4f;
                if (oldy < top && f->y >= top) {
                    f->on = s;
                    f->sx = f->x - sf->x;
                    f->rest = 0.0f;
                    break;
                }
            }
            if (f->on >= 0) {
                continue;
            }
        }
        if (f->y > UI_H + 10.0f || f->x < -60.0f || f->x > UI_W + 60.0f) {
            Snow_Seed(f, i, false);
            continue;
        }
        if (f->z > 0.75f) {
            Draw_Round(f->x - f->r * 2.2f, f->y - f->r * 2.2f, f->r * 4.4f, f->r * 4.4f, f->r * 2.2f, Col_Alpha(COL_WHITE, alpha * 0.16f));
        }
        Draw_Round(f->x - f->r, f->y - f->r, f->r * 2.0f, f->r * 2.0f, f->r, Col_Alpha(COL_WHITE, alpha));
    }
}

static void Snow_Landed(int id, float x, float y, float w, float seed) {
    int i;

    for (i = 0; i < SNOW_COUNT; i++) {
        flake_t* f = &flakes[i];
        float alpha = 0.3f + 0.6f * f->z, px, top;

        if (f->on != id) {
            continue;
        }
        if (f->rest > f->melt) {
            alpha *= SDL_max(0.0f, 1.0f - (f->rest - f->melt) / 1.2f);
        }
        px = x + f->sx;
        top = Snow_CapTop(px, x, y, w, seed) - f->r * 0.4f;
        Draw_Round(px - f->r, top - f->r, f->r * 2.0f, f->r * 2.0f, f->r, Col_Alpha(COL_WHITE, alpha));
    }
}

static void Draw_Snow(int id, float x, float y, float w, float seed) {
    static SDL_Vertex v[SNOWCAP_MAX * 6];
    static int idx[SNOWCAP_MAX * 18];
    float alpha;
    int n, i, k, pass, nv = 0, ni = 0;

    if (!Season_On() || id >= SNOW_SURFACES || w < PANEL_R * 3.0f) {
        return;
    }
    alpha = slideFade;
    if (alpha <= 0.0f) {
        return;
    }
    if (alpha >= 1.0f) {
        snowSurfaces[id].x = x;
        snowSurfaces[id].y = y;
        snowSurfaces[id].w = w;
        snowSurfaces[id].seed = seed;
        snowSurfaces[id].live = true;
    }
    n = SDL_min((int)(w / 5.0f) + 1, SNOWCAP_MAX - 1);
    for (pass = 0; pass < 2; pass++) {
        int first = nv;

        for (i = 0; i <= n; i++) {
            float px = x + w * (float)i / (float)n, low = Snow_CapLow(px, x, y, w) + 1.5f, high = Snow_CapTop(px, x, y, w, seed);

            if (pass == 0) {
                Cap_Point(&v[nv++], px, high + 1.4f, COL_BLACK, 0.0f);
                Cap_Point(&v[nv++], px, high + 2.4f, 0x0000004Du, alpha);
                Cap_Point(&v[nv++], px, low + 1.6f, 0x0000004Du, alpha);
            } else {
                Cap_Point(&v[nv++], px, high - 0.8f, COL_PURE, 0.0f);
                Cap_Point(&v[nv++], px, high + 0.2f, COL_PURE, alpha);
                Cap_Point(&v[nv++], px, low, 0xC9D3DCFFu, alpha);
            }
        }
        for (i = 0; i < n; i++) {
            for (k = 0; k < 2; k++) {
                int a = first + i * 3 + k;

                idx[ni++] = a;
                idx[ni++] = a + 3;
                idx[ni++] = a + 4;
                idx[ni++] = a;
                idx[ni++] = a + 4;
                idx[ni++] = a + 1;
            }
        }
    }
    SDL_RenderGeometry(renderer, NULL, v, nv, idx, ni);
    if (Snow_Wanted()) {
        Snow_Landed(id, x, y, w, seed);
    }
}

static void Draw_Sheet(float x, float y, float w, float h, Uint32 fill) {
    h += PANEL_R * 2.0f;
    Draw_Shadow(x, y, w, h, PANEL_R, 1.0f);
    Draw_Round(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, PANEL_R + 1.0f, COL_RING);
    Draw_Round(x, y, w, h, PANEL_R, fill);
}

static void Draw_Dialog(float x, float y, float w, float h) {
    Draw_Shadow(x, y, w, h, BOX_R, 1.0f);
    Draw_Round(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, BOX_R + 1.0f, COL_P3);
    Draw_Round(x, y, w, h, BOX_R, COL_P1);
}

static void Draw_Strip(float x, float y, float w, Uint32 fill) {
    Draw_Round(x, y, w, HEAD_H, PANEL_R, fill);
    Draw_Rect(x, y + HEAD_H - PANEL_R, w, PANEL_R, fill);
    Draw_Hair(x, y + HEAD_H - 1.0f, w, COL_RING);
}

static float Caps_Width(int fontIndex, const char* text, float track) {
    float w;

    textTrack = track;
    w = Text_Width(fontIndex, Text_Upper(text), -1) - track;
    textTrack = 0.0f;
    return w;
}

static void Draw_Caps(int fontIndex, float x, float mid, Uint32 rgba, const char* text, float track) {
    textTrack = track;
    Draw_Text(fontIndex, x, Text_Mid(fontIndex, mid), rgba, Text_Upper(text), -1);
    textTrack = 0.0f;
}

static void Draw_Cane(float x, float y, float w, float h) {
    SDL_Rect clip, keep;
    bool had = SDL_RenderClipEnabled(renderer);
    float shift = Snow_Wanted() ? (float)(SDL_GetTicks() % 1000) / 1000.0f * 12.0f : 0.0f, s;

    if (had) {
        SDL_GetRenderClipRect(renderer, &keep);
    }
    clip.x = (int)SDL_ceilf(Px_X(x + 1.0f));
    clip.y = (int)SDL_floorf(Px_Y(y));
    clip.w = (int)SDL_floorf(Px_X(x + w - 1.0f)) - clip.x;
    clip.h = (int)SDL_ceilf(Px_Y(y + h)) - clip.y;
    SDL_SetRenderClipRect(renderer, &clip);
    for (s = x - 12.0f + shift; s < x + w + 6.0f; s += 12.0f) {
        SDL_Vertex v[4];
        int i, order[6] = {0, 1, 2, 0, 2, 3};
        float px[4] = {s, s + 6.0f, s + 6.0f - h, s - h}, py[4] = {y, y, y + h, y + h};

        for (i = 0; i < 4; i++) {
            Cap_Point(&v[i], px[i], py[i], COL_RED, slideFade);
        }
        SDL_RenderGeometry(renderer, NULL, v, 4, order, 6);
    }
    SDL_SetRenderClipRect(renderer, had ? &keep : NULL);
}

static float Draw_Big(int index, float x, float y, float width, const char* text, bool ready, float done, const char* work, const image_t* icon) {
    float h = PLAY_H, mid = y + PLAY_H * 0.5f, w, tw, iw = icon && icon->tex ? STEAM_ICON + 12.0f : 0.0f;
    float hot = ready && !work ? heat[index] : 0.0f;

    tw = Caps_Width(FONT_PLAY, text, TRACK_BUTTON);
    w = SDL_max(width, tw + iw + 64.0f);
    x += width - w;
    Button_Set(index, x, y, w, h, ready && !work);
    if (work) {
        done = SDL_clamp(done, 0.0f, 1.0f);
        Draw_Round(x, y, w, h, PILL, COL_P3);
        Draw_Round(x + 18.0f, y + h - 13.0f, w - 36.0f, 4.0f, 2.0f, COL_P4);
        if ((w - 36.0f) * done >= 4.0f) {
            Draw_Round(x + 18.0f, y + h - 13.0f, (w - 36.0f) * done, 4.0f, 2.0f, COL_WHITE);
            if (Season_On()) {
                Draw_Cane(x + 18.0f, y + h - 13.0f, (w - 36.0f) * done, 4.0f);
            }
        }
        Draw_Caps(FONT_PLAY, x + (w - Caps_Width(FONT_PLAY, work, TRACK_BUTTON)) * 0.5f, mid - 5.0f, COL_WHITE, work, TRACK_BUTTON);
        return w;
    }
    Draw_Round(x, y, w, h, PILL, ready ? Col_Mix(COL_WHITE, COL_PURE, hot) : COL_P3);
    if (iw > 0.0f) {
        Draw_Icon(icon, x + (w - tw - iw) * 0.5f, mid - STEAM_ICON * 0.5f, STEAM_ICON, ready ? COL_INK : COL_W70);
    }
    Draw_Caps(FONT_PLAY, x + (w - tw + iw) * 0.5f, mid, ready ? COL_INK : COL_W70, text, TRACK_BUTTON);
    return w;
}

static float pillA = 1.0f;

static bool Nav_Shown(void) {
    return gameFound && !install.active && setup.step == STEP_NONE;
}

static int Nav_Active(void) {
    int i;

    if (!hubOpen) {
        return 0;
    }
    for (i = 1; i < NAV_ITEMS; i++) {
        if (navTabs[i] == hubTab) {
            return i;
        }
    }
    return -1;
}

static float Draw_CapsFit(int fontIndex, float x, float mid, Uint32 rgba, const char* text, float track, float width);
static float Name_Width(int fontIndex, const char* raw, float track, float most);

static float Nav_MoreWidth(void) {
    return Caps_Width(FONT_NAV, T(TXT_NAV_MORE), TRACK_NAV) + 4.0f + MORE_ICON;
}

static float Nav_Text(int* count) {
    float total = 0.0f;
    int i;

    *count = 0;
    for (i = 0; i < NAV_ITEMS; i++) {
        if (Nav_Has(i) && !Nav_Folded(i)) {
            total += Caps_Width(FONT_NAV, T(navNames[i]), TRACK_NAV);
            ++*count;
        }
    }
    if (Club_On()) {
        total += Nav_MoreWidth();
        ++*count;
    }
    return total;
}

static bool Me_SteamId(char* out, size_t size);

static float topMe, topFind, topLeft;
static bool topName;

static const char* Me_Name(void) {
    return Club_On() && meProfile.raw[0] ? meProfile.raw : frMeName;
}

static float Me_Width(void) {
    float w = topName && Me_Name()[0] ? Name_Width(FONT_SV_NAME, Me_Name(), 0.5f, TOP_NAME) : 0.0f;

    return TOP_FACE + 8.0f + (w > 0.0f ? w + 18.0f : 0.0f);
}

static void Top_Fit(void) {
    char id[24];
    bool shown = Nav_Shown(), me = shown && Me_SteamId(id, sizeof(id)), find = shown && Club_On();
    int n = 0, k;
    float nav = shown ? Nav_Text(&n) : 0.0f, room;

    for (k = 0; k < 2; k++) {
        topName = k < 1;
        topMe = me ? Me_Width() : 0.0f;
        topLeft = CTRL_R - CTRL_W * (shown ? 3.0f : 2.0f) - (me ? topMe + TOP_GAP : 0.0f);
        room = topLeft - 36.0f - NAV_X - nav - 18.0f * (float)(n - 1);
        if (room >= (find ? FIND_THIN : -8.0f)) {
            break;
        }
    }
    topFind = find ? SDL_clamp(room, FIND_THIN, FIND_WIDE) : 0.0f;
    topLeft -= find ? topFind + 8.0f : 0.0f;
}

static float Nav_Gap(void) {
    int n;
    float total = Nav_Text(&n);

    return n < 2 ? NAV_GAP : SDL_clamp((topLeft - 28.0f - NAV_X - total) / (float)(n - 1), 10.0f, NAV_GAP);
}

static void Nav_More(float x, float gap, bool live) {
    float lit = moreHeat, w = Nav_MoreWidth(), arrow = x + w - MORE_ICON;
    int i;

    moreX = x;
    for (i = 0; i < NAV_ITEMS; i++) {
        if (Nav_Folded(i)) {
            navX[i] = x - NAV_PILL;
            navW[i] = w + NAV_PILL * 2.0f;
            lit = SDL_max(lit, navLit[i]);
        }
    }
    lit = SDL_max(lit, heat[BTN_NAV_MORE]);
    Draw_Caps(FONT_NAV, x, TOP_MID, Col_Mix(COL_NAV, COL_WHITE, lit), T(TXT_NAV_MORE), TRACK_NAV);
    Draw_Spin(&iconMore, arrow, TOP_MID - MORE_ICON * 0.5f, moreHeat * 180.0f - 180.0f, Col_Mix(COL_NAV, COL_WHITE, lit));
    Button_Set(BTN_NAV_MORE, x - gap * 0.5f, TOP_MID - 18.0f, w + gap, 36.0f, live);
}

static void Draw_Nav(void) {
    float x = NAV_X, gap = Nav_Gap();
    bool live = Nav_Shown() && !boxOpen;
    int i;

    Buttons_Hide(BTN_NAV_0, BTN_NAV_MORE);
    if (!Nav_Shown()) {
        pillX = -1.0f;
        return;
    }
    if (pillX >= 0.0f && pillA > 0.0f) {
        Draw_Rect(pillX + NAV_PILL, TOP_MID + 16.0f, pillW - NAV_PILL * 2.0f, 2.0f, Col_Alpha(COL_WHITE, pillA));
    }
    for (i = 0; i < NAV_ITEMS; i++) {
        const char* text = T(navNames[i]);
        float tw = Caps_Width(FONT_NAV, text, TRACK_NAV);

        navW[i] = 0.0f;
        if (!Nav_Has(i) || Nav_Folded(i)) {
            continue;
        }
        navX[i] = x - NAV_PILL;
        navW[i] = tw + NAV_PILL * 2.0f;
        Draw_Caps(FONT_NAV, x, TOP_MID, Col_Mix(COL_NAV, COL_WHITE, SDL_max(navLit[i], heat[BTN_NAV_0 + i])), text, TRACK_NAV);
        Button_Set(BTN_NAV_0 + i, x - gap * 0.5f, TOP_MID - 18.0f, tw + gap, 36.0f, live);
        x += tw + gap;
    }
    if (Club_On()) {
        Nav_More(x, gap, live);
    }
}

static void Draw_Top(void) {
    const button_t* b;
    float x;
    int i;

    Top_Fit();
    Draw_Image(&logo, LOGO_X, TOP_MID - LOGO * 0.5f, LOGO, LOGO, 1.0f);
    if (Season_On()) {
        Draw_ImageAt(&hat, LOGO_X + LOGO * (0.04f - HAT_SIZE * 0.5f), TOP_MID - LOGO * (0.55f + HAT_SIZE * 0.5f), LOGO * HAT_SIZE, LOGO * HAT_SIZE, 1.0f, false);
    }
    Draw_Caps(FONT_BRAND, LOGO_X + LOGO + 14.0f, TOP_MID, COL_WHITE, install.active ? "Quake Zero installer" : "Quake Zero", TRACK_CAPS);
    Button_Set(BTN_LOGO, LOGO_X - 6.0f, TOP_MID - 20.0f, LOGO + 26.0f + Caps_Width(FONT_BRAND, "Quake Zero", TRACK_CAPS), 40.0f, Nav_Shown() && hubOpen);
    Draw_Nav();

    x = topLeft + (topFind > 0.0f ? topFind + 8.0f : 0.0f);
    Button_Set(BTN_DISCORD, x, CTRL_Y, CTRL_W, CTRL_H, true);
    Button_Set(BTN_LANG, x + CTRL_W, CTRL_Y, CTRL_W, CTRL_H, langFlags[lang].tex != NULL);
    Button_Set(BTN_OPTS, x + CTRL_W * 2.0f, CTRL_Y, CTRL_W, CTRL_H, Nav_Shown());
    Button_Set(BTN_MIN, WIN_R - CTRL_W * 2.0f, CTRL_Y, CTRL_W, CTRL_H, true);
    Button_Set(BTN_CLOSE, WIN_R - CTRL_W, CTRL_Y, CTRL_W, CTRL_H, true);
    for (i = BTN_DISCORD; i <= BTN_CLOSE; i++) {
        float lit = (i == BTN_OPTS && optsOpen) || (i == BTN_LANG && langOpen) ? 1.0f : heat[i];

        if (lit <= 0.0f || !buttons[i].visible) {
            continue;
        }
        b = &buttons[i];
        Draw_Round(b->x, b->y, b->w, b->h, ITEM_R, Col_Alpha(COL_P2, lit));
    }
    b = &buttons[BTN_DISCORD];
    if (b->visible) {
        Draw_Icon(&iconDiscord, b->x + (b->w - DISCORD_ICON) * 0.5f, b->y + (b->h - DISCORD_ICON) * 0.5f, DISCORD_ICON, COL_WHITE);
    }
    b = &buttons[BTN_OPTS];
    if (b->visible) {
        Draw_Spin(&iconGear, b->x + (b->w - GEAR_ICON) * 0.5f, b->y + (b->h - GEAR_ICON) * 0.5f, 0.0f, COL_WHITE);
    }
    b = &buttons[BTN_LANG];
    if (b->visible) {
        Draw_Image(&langFlags[lang], b->x + (b->w - TOP_FLAG) * 0.5f, b->y + (b->h - TOP_FLAG) * 0.5f, TOP_FLAG, TOP_FLAG, 1.0f);
    }
    b = &buttons[BTN_MIN];
    Draw_Rect(b->x + 16.0f, b->y + b->h * 0.5f, 12.0f, 1.0f, COL_WHITE);
    b = &buttons[BTN_CLOSE];
    Draw_Spin(&iconSlash, b->x + (b->w - CLOSE_ICON) * 0.5f, b->y + (b->h - CLOSE_ICON) * 0.5f, 0.0f, COL_WHITE);
    Draw_Spin(&iconSlash, b->x + (b->w - CLOSE_ICON) * 0.5f, b->y + (b->h - CLOSE_ICON) * 0.5f, 90.0f, COL_WHITE);
}

static void Draw_Row(float x, float mid, Uint32 dot, Uint32 rgba, const char* text, float width) {
    Draw_Round(x, mid - 4.0f, 8.0f, 8.0f, 4.0f, dot);
    Draw_Text(FONT_TEXT, x + 18.0f, Text_Mid(FONT_TEXT, mid), rgba, Text_Fit(FONT_TEXT, text, width - 18.0f), -1);
}

static Uint32 Col_Gray(float level, float alpha) {
    Uint32 v = (Uint32)(SDL_clamp(level, 0.0f, 1.0f) * 255.0f + 0.5f);

    return (v << 24) | (v << 16) | (v << 8) | (Uint32)(SDL_clamp(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
}

static float Draw_CapsFit(int fontIndex, float x, float mid, Uint32 rgba, const char* text, float track, float width) {
    const char* fit;

    textTrack = track;
    fit = Text_Fit(fontIndex, Text_Upper(text), width);
    width = Text_Width(fontIndex, fit, -1);
    Draw_Text(fontIndex, x, Text_Mid(fontIndex, mid), rgba, fit, -1);
    textTrack = 0.0f;
    return width;
}

static float Name_Width(int fontIndex, const char* raw, float track, float most) {
    nameRune_t r[NAME_RUNES + 3];
    float w;

    textTrack = track;
    w = Runes_Width(fontIndex, r, Name_Runes(raw, r, NAME_RUNES));
    textTrack = 0.0f;
    return SDL_min(w, most);
}

static float Draw_NameFit(int fontIndex, float x, float mid, Uint32 rgba, const char* raw, float track, float width) {
    nameRune_t r[NAME_RUNES + 3];
    int n, i;

    textTrack = track;
    n = Name_Runes(raw, r, NAME_RUNES);
    if (Runes_Width(fontIndex, r, n) > width) {
        float dots = Text_Width(fontIndex, "...", -1) + track;

        while (n > 0 && Runes_Width(fontIndex, r, n) + dots > width) {
            n--;
        }
        while (n > 0 && (r[n - 1].cp == ' ' || Rune_Mark(r[n - 1].cp))) {
            n--;
        }
        for (i = 0; i < 3; i++) {
            r[n].cp = '.';
            r[n].col = 0;
            n++;
        }
    }
    Draw_Runes(fontIndex, x, Text_Mid(fontIndex, mid), rgba, r, n);
    width = Runes_Width(fontIndex, r, n);
    textTrack = 0.0f;
    return width;
}

static void Draw_Thumb(const char* map, float x, float y, float w, float h) {
    const shot_t* shot = Shot_Find(map);
    const shot_t* fallback = Shot_Find("*default");

    Draw_Round(x, y, w, h, THUMB_R, COL_P4);
    if (shot) {
        Draw_RoundImage(&shot->mini, x, y, w, h, THUMB_R, Col_Gray(1.0f, shot->heat));
    } else if (fallback && !Shot_Pending(map)) {
        Draw_RoundImage(&fallback->mini, x, y, w, h, THUMB_R, Col_Gray(1.0f, fallback->heat));
    }
}

static float Draw_Count(float right, float mid, const server_t* s, bool draw, bool compact) {
    char num[16], rest[32];
    int bold = FONT_SV_COUNT, thin = compact ? FONT_SV_COUNT : FONT_SV_OF;
    float nw, rw;

    SDL_snprintf(num, sizeof(num), "%d", Roll_Int(s->addr, s->players, false));
    SDL_snprintf(rest, sizeof(rest), " %s %d", T(TXT_OF), s->max);
    nw = Text_Width(bold, num, -1);
    rw = Text_Width(thin, rest, -1);
    if (draw) {
        Draw_Text(bold, right - rw - nw, Text_Mid(bold, mid), COL_WHITE, num, -1);
        Draw_Text(thin, right - rw, Text_Mid(thin, mid), COL_NAV, rest, -1);
    }
    return nw + rw;
}

static void Draw_Fill(float x, float y, float w, const server_t* s) {
    float k = s->max > 0 ? SDL_clamp(Roll_Get(s->addr, (float)s->players, false) / (float)s->max, 0.0f, 1.0f) : 0.0f;

    Draw_Round(x, y, w, 4.0f, 2.0f, Col_Alpha(COL_BLACK, 0.28f));
    if (k > 0.0f) {
        Draw_Round(x, y, SDL_max(4.0f, w * k), 4.0f, 2.0f, COL_OK);
    }
}

static const char* Text_Split(int fontIndex, const char* text, float room, char* head, size_t size) {
    static const char* const seps[2] = {" | ", " "};
    const char *p, *cut = NULL;
    int i;

    if (Text_Width(fontIndex, text, -1) <= room) {
        return NULL;
    }
    for (i = 0; i < 2 && !cut; i++) {
        for (p = SDL_strstr(text, seps[i]); p; p = SDL_strstr(p + 1, seps[i])) {
            if (p > text && Text_Width(fontIndex, text, (int)(p - text)) <= room) {
                cut = p;
            }
        }
    }
    if (!cut) {
        return NULL;
    }
    SDL_strlcpy(head, text, SDL_min((size_t)(cut - text) + 1, size));
    cut += SDL_strlen(seps[i - 1]);
    while (*cut == ' ') {
        cut++;
    }
    return *cut ? cut : NULL;
}

static void Draw_Seal(float x, float mid, float size) {
    Draw_Image(&iconSeal, x, mid - size * 0.5f, size, size, 1.0f);
}

static void Map_Back(const char* map, float x, float y, float w, float h, float radius, float hot) {
    const shot_t* shot = Shot_Find(map);

    if (shot) {
        Draw_Banner(&shot->soft, x, y, w, h, radius, shot->heat * (0.72f + 0.28f * hot), 0.66f);
    }
}

static const char* Front_Name(const char* name, char* rest, size_t size) {
    const char* cut = SDL_strstr(name, " | ");

    if (cut && (size_t)(cut - name) < size) {
        SDL_strlcpy(rest, name, (size_t)(cut - name) + 1);
        if (SDL_strcasestr(rest, "quakeclub.") || (SDL_strchr(rest, '/') && SDL_strchr(rest, '.'))) {
            return cut + 3;
        }
    }
    rest[0] = '\0';
    return name;
}

static const char* Front_Short(const char* name) {
    char rest[96];

    return Front_Name(name, rest, sizeof(rest));
}

static int Fav_Find(const char* addr);
static int Rec_Find(const char* addr);
static bool Srv_Pass(const listed_t* l);
static bool Srv_IsTyped(const char* addr);
static void Srv_Where(const server_t* s, char* out, size_t size);
static void Draw_Star(float cx, float cy, float r, Uint32 rgba);

static bool Side_Taken(int index, bool map) {
    int i;

    for (i = 0; i < sideCount; i++) {
        if (sidePick[i] == index || (map && !SDL_strcasecmp(srvList[sidePick[i]].s.map, srvList[index].s.map))) {
            return true;
        }
    }
    return false;
}

static bool Side_Closed(const listed_t* l) {
    return l->club && SDL_strcasestr(l->s.name, "privado");
}

static int Side_Rank(int index) {
    int k = srvList[index].club ? Srv_Club(srvList[index].s.addr) : -1, rec = Rec_Find(srvList[index].s.addr);
    int fav = favOwn ? Fav_Find(srvList[index].s.addr) : -1;

    if (fav >= 0) {
        return fav;
    }
    return rec >= 0 ? -1 - rec : k >= 0 ? k : SRV_MAX + index;
}

static bool Side_Fits(int index, int pass) {
    const listed_t* l = &srvList[index];
    bool busy = l->s.players > 0;

    if ((l->loose && (l->ping < 0 || Srv_IsTyped(l->s.addr))) || (l->locked && Fav_Find(l->s.addr) < 0)) {
        return false;
    }
    return busy == (pass == 0 || pass == 2) && Srv_Pass(l) && (Fav_Find(l->s.addr) >= 0) == (pass < 2) && !Side_Taken(index, pass == 3) &&
           (pass != 3 || !Side_Closed(l));
}

static void Side_Pick(void) {
    int i, pass = 0;

    sideCount = 0;
    while (pass < 5 && sideCount < SIDE_ROWS) {
        int best = -1;

        for (i = 0; i < srvCount; i++) {
            if (Side_Fits(i, pass) && (best < 0 || Side_Rank(i) < Side_Rank(best))) {
                best = i;
            }
        }
        if (best >= 0) {
            sidePick[sideCount++] = best;
        } else {
            pass++;
        }
    }
}

static void Front_Servers(void) {
    World_Want(300000);
    Srv_Build();
    Ping_Want(300000);
    Side_Pick();
}

static const char* const rendererNames[2] = {"Vulkan", "OpenGL"};

static float Renderer_Seg(int i) {
    return Caps_Width(FONT_SMALLB, rendererNames[i], TRACK_BUTTON) + 28.0f;
}

static float Renderer_Width(void) {
    return Renderer_Shown() ? Renderer_Seg(0) + Renderer_Seg(1) + 6.0f : 0.0f;
}

static float Draw_Renderer(float x, float y, float h) {
    float w = Renderer_Width();
    bool missing = SDL_GetAtomicInt(&vulkanState) == VULKAN_MISSING, vulkan = Renderer_Vulkan();
    int i;

    Button_Set(BTN_REND_0, 0.0f, 0.0f, 0.0f, 0.0f, false);
    Button_Set(BTN_REND_1, 0.0f, 0.0f, 0.0f, 0.0f, false);
    if (w <= 0.0f) {
        return 0.0f;
    }
    Draw_Round(x, y, w, h, PILL, Col_Alpha(COL_WHITE, 0.10f));
    x += 3.0f;
    for (i = 0; i < 2; i++) {
        bool on = (i == 0) == vulkan, ready = !on && (i == 1 || !missing);
        float hot = ready ? heat[BTN_REND_0 + i] : 0.0f, seg = Renderer_Seg(i);

        Button_Set(BTN_REND_0 + i, x, y + 3.0f, seg, h - 6.0f, ready);
        if (on) {
            Draw_Round(x, y + 3.0f, seg, h - 6.0f, PILL, Col_Alpha(COL_WHITE, 0.90f));
        } else if (hot > 0.0f) {
            Draw_Round(x, y + 3.0f, seg, h - 6.0f, PILL, Col_Alpha(COL_WHITE, 0.12f * hot));
        }
        Draw_Caps(FONT_SMALLB, x + 14.0f, y + h * 0.5f, on ? COL_INK : i == 0 && missing ? COL_W40 : Col_Mix(COL_W85, COL_WHITE, hot),
                  rendererNames[i], TRACK_BUTTON);
        x += seg;
    }
    return w + 16.0f;
}

static bool Status_Shown(void) {
    return gameFound && !install.active && setup.step == STEP_NONE && !Update_Busy() && !steamLaunch;
}

static float Para_Height(int font, float width, float lineH, const char* text);

static void Draw_Switch(float x, float mid, bool on, float fade) {
    float y = mid - SWITCH_H * 0.5f, knob = SWITCH_H - 6.0f;

    Draw_Round(x, y, SWITCH_W, SWITCH_H, SWITCH_H * 0.5f, Col_Alpha(COL_WHITE, on ? fade : 0.20f * fade));
    Draw_Round(on ? x + SWITCH_W - knob - 3.0f : x + 3.0f, y + 3.0f, knob, knob, knob * 0.5f, Col_Alpha(on ? COL_INK : COL_W70, fade));
}

static void Draw_AutoTip(float x, float bottom, float open) {
    const char* text = T(TXT_AUTO_TIP);
    float h = Para_Height(FONT_BODY, AUTO_TIP_W - 36.0f, 22.0f, text) + 28.0f, keep = slideFade;

    if (open <= 0.0f) {
        return;
    }
    slideFade *= open;
    Draw_Round(x, bottom - h, AUTO_TIP_W, h, ROW_R, COL_P1);
    Draw_RoundLine(x, bottom - h, AUTO_TIP_W, h, ROW_R, COL_LINE);
    Draw_Para(FONT_BODY, x + 18.0f, bottom - h + 14.0f, AUTO_TIP_W - 36.0f, 22.0f, COL_W85, text);
    slideFade = keep;
}

static void Draw_Status(float center, float mid) {
    int state = SDL_GetAtomicInt(&checkState);
    const char* label = T(TXT_AUTO_UPDATE);
    const char* text = state == CHECK_RUNNING ? T(TXT_CHECKING) : state == CHECK_FAILED ? T(TXT_CHECK_FAILED) : Version_Shown(installedVersion);
    float tw = Text_Width(FONT_SMALL, text, -1), lw = Text_Width(FONT_SMALL, label, -1), w = tw + 25.0f + lw + 10.0f + SWITCH_W;
    float hot = heat[BTN_AUTO], x;

    Button_Set(BTN_AUTO, 0.0f, 0.0f, 0.0f, 0.0f, false);
    if (!Status_Shown()) {
        return;
    }
    if (w > AUTO_ROOM) {
        Draw_Text(FONT_SMALL, center - tw * 0.5f, Text_Mid(FONT_SMALL, mid), COL_W85, text, -1);
        return;
    }
    x = center - w * 0.5f;
    Draw_Text(FONT_SMALL, x, Text_Mid(FONT_SMALL, mid), COL_W85, text, -1);
    x += tw + 11.0f;
    Draw_Round(x, mid - 1.5f, 3.0f, 3.0f, 1.5f, COL_W70);
    x += 14.0f;
    Button_Set(BTN_AUTO, x - 8.0f, mid - 15.0f, lw + SWITCH_W + 26.0f, 30.0f, true);
    Draw_Text(FONT_SMALL, x, Text_Mid(FONT_SMALL, mid), Col_Mix(COL_W85, COL_WHITE, hot), label, -1);
    Draw_Switch(x + lw + 10.0f, mid, autoUpdateOn, 1.0f);
    Draw_AutoTip(center - AUTO_TIP_W * 0.5f, mid - 22.0f, SDL_clamp((hot - 0.5f) * 2.0f, 0.0f, 1.0f));
}

static float Notice_Para(float x, float y, float width, Uint32 dot, Uint32 ink, const char* text, bool draw) {
    if (draw) {
        Draw_Round(x, y + 8.0f, 8.0f, 8.0f, 4.0f, dot);
        Draw_Para(FONT_TEXT, x + 18.0f, y, width - 18.0f, 24.0f, ink, text);
    }
    return Para_Height(FONT_TEXT, width - 18.0f, 24.0f, text) + 8.0f;
}

static float Notice_Pill(int index, float x, float y, const char* text, const char* strong, bool draw) {
    float tw = Text_Width(FONT_BODY, text, -1), w = tw + 28.0f + (strong ? Text_Width(FONT_SMALLB, strong, -1) + 14.0f : 0.0f), mid = y + 15.0f;

    if (draw) {
        Button_Set(index, x, y, w, 30.0f, true);
        Draw_Round(x, y, w, 30.0f, ITEM_R, Col_Mix(COL_P3, COL_P4, heat[index]));
        Draw_Text(FONT_BODY, x + 14.0f, Text_Mid(FONT_BODY, mid), strong ? COL_W85 : COL_WHITE, text, -1);
        if (strong) {
            Draw_Text(FONT_SMALLB, x + 28.0f + tw, Text_Mid(FONT_SMALLB, mid), COL_WHITE, strong, -1);
        }
    }
    return 38.0f;
}

static float Draw_Notices(float x, float y, float width, bool draw) {
    char line[96];
    bool beta = SDL_strstr(latestVersion, "-preview-") != NULL, fresh = SDL_GetAtomicInt(&checkState) == CHECK_DONE && updateAvailable;
    float top = y;

    if (draw) {
        Button_Set(BTN_UPDATE, 0.0f, 0.0f, 0.0f, 0.0f, false);
        Button_Set(BTN_CRASH, 0.0f, 0.0f, 0.0f, 0.0f, false);
    }
    if (Update_Busy()) {
        return 0.0f;
    }
    if (install.fail != FAIL_NONE) {
        y += Notice_Para(x, y, width, COL_MAL, COL_WHITE, T(TXT_FAIL_FOLDER + install.fail - 1), draw);
    }
    if (gameFound && vulkanFound && SDL_GetAtomicInt(&vulkanState) == VULKAN_MISSING) {
        y += Notice_Para(x, y, width, COL_DOT, COL_W85, T(TXT_NO_VULKAN), draw);
    }
    if (License_No()) {
        y += Notice_Para(x, y, width, COL_MAL, COL_WHITE, T(TXT_NO_LICENSE), draw);
    }
    if (!Status_Shown()) {
        return y - top;
    }
    if (crashAt && !Game_Open()) {
        y += Notice_Pill(BTN_CRASH, x, y, T(TXT_CRASH_NOTICE), T(TXT_CRASH_REPORT), draw);
    } else if (fresh && Game_Open()) {
        SDL_snprintf(line, sizeof(line), T(!autoUpdateOn ? TXT_NEW_VERSION_OFF : beta ? TXT_UPDATE_ON_CLOSE_BETA : TXT_UPDATE_ON_CLOSE),
                     Version_Shown(latestVersion));
        y += Notice_Para(x, y, width, COL_DOT, COL_W85, line, draw);
    } else if (fresh) {
        SDL_snprintf(line, sizeof(line), T(beta ? TXT_PATCH_OUT_BETA : TXT_PATCH_OUT), Version_Shown(latestVersion));
        y += Notice_Pill(BTN_UPDATE, x, y, line, NULL, draw);
    }
    return y - top;
}

static void Draw_Path(float x, float y, float width, Uint32 rgba, const char* path) {
    char shown[1024];
    const char* p = shown;
    float dots = Text_Width(FONT_BODY, "...", -1);
#ifdef _WIN32
    char* c;
#endif

    SDL_strlcpy(shown, path, sizeof(shown));
#ifdef _WIN32
    for (c = shown; *c; c++) {
        if (*c == '/') {
            *c = '\\';
        }
    }
#endif
    if (Text_Width(FONT_BODY, shown, -1) <= width) {
        Draw_Text(FONT_BODY, x, y, rgba, shown, -1);
        return;
    }
    while (*p && (Text_Width(FONT_BODY, p, -1) > width - dots || (*p != '\\' && *p != '/'))) {
        Text_Next(&p);
    }
    Draw_Text(FONT_BODY, x, y, rgba, "...", -1);
    Draw_Text(FONT_BODY, x + dots, y, rgba, p, -1);
}

static void Size_Text(Sint64 bytes, char* out, size_t size) {
    double mb = (double)bytes / 1048576.0;

    if (mb >= 1024.0) {
        SDL_snprintf(out, size, "%.1f GB", mb / 1024.0);
    } else if (mb >= 10.0) {
        SDL_snprintf(out, size, "%.0f MB", mb);
    } else {
        SDL_snprintf(out, size, "%.1f MB", mb);
    }
    Point_Text(out);
}

static bool Instance_Take(void) {
    Uint32 hash = 2166136261u;
    const char* p;
    char name[128];

    for (p = basePath; *p; p++) {
        hash = (hash ^ (Uint32)SDL_tolower((unsigned char)*p)) * 16777619u;
    }
#ifdef _WIN32
    {
        wchar_t wide[128];
        DWORD got;

        SDL_snprintf(name, sizeof(name), "Local\\quakezero-launcher-%08x", hash);
        if (!MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 128)) {
            return true;
        }
        instanceLock = CreateMutexW(NULL, FALSE, wide);
        if (!instanceLock) {
            return true;
        }
        got = WaitForSingleObject(instanceLock, waitLock ? 15000 : 0);
        if (got == WAIT_OBJECT_0 || got == WAIT_ABANDONED) {
            return true;
        }
        {
            HWND other = FindWindowW(NULL, L"Quake Zero Launcher");

            if (other) {
                if (IsIconic(other)) {
                    ShowWindow(other, SW_RESTORE);
                } else if (!IsWindowVisible(other)) {
                    ShowWindow(other, SW_SHOW);
                }
                SetForegroundWindow(other);
            }
        }
        return false;
    }
#else
    {
        int i;

        SDL_snprintf(name, sizeof(name), "/tmp/quakezero-launcher-%u-%08x.lock", (unsigned)getuid(), hash);
        instanceLock = open(name, O_RDWR | O_CREAT, 0600);
        if (instanceLock < 0) {
            return true;
        }
        for (i = 0;; i++) {
            if (flock(instanceLock, LOCK_EX | LOCK_NB) == 0) {
                return true;
            }
            if (!waitLock || i >= 300) {
                return false;
            }
            SDL_Delay(50);
        }
    }
#endif
}

static float Step_Ease(void) {
    float t = 1.0f - stepHeat;

    return 1.0f - t * t * t * t * t;
}

static void Slide_Begin(float x, float fade) {
    if (stepHeat < 1.0f && stepDir) {
        slideX = x;
        slideFade = fade;
    }
}

static void Slide_End(void) {
    slideX = 0.0f;
    slideFade = 1.0f;
}

static int Step_Index(int step) {
    return step == STEP_NONE ? 0 : step == STEP_FILES ? 1 : step == STEP_PREFS ? 3 : 2;
}

static float Set_Para(int fontIndex, float y, float lineH, Uint32 rgba, const char* text) {
    wrapCenter = true;
    y = Draw_Para(fontIndex, (UI_W - SET_TEXT) * 0.5f, y, SET_TEXT, lineH, rgba, text);
    wrapCenter = false;
    return y;
}

static float Set_Title(float mid, const char* title) {
    float w = SDL_min(Caps_Width(FONT_HERO, title, 0.6f), COL_WIDE);

    Draw_CapsFit(FONT_HERO, (UI_W - w) * 0.5f, mid, COL_WHITE, title, 0.6f, w + 1.0f);
    return mid + 36.0f;
}

static float Set_Choice(int index, float y, float h, bool on, const char* label, const char* detail) {
    float mid = y + h * 0.5f, x = SET_X - 16.0f, w = SET_W + 32.0f;

    Button_Set(index, x, y, w, h, true);
    if (heat[index] > 0.0f) {
        Draw_Round(x, y, w, h, ROW_R, Col_Alpha(COL_WHITE, 0.07f * heat[index]));
    }
    Draw_Text(FONT_HEAD, SET_X, Text_Mid(FONT_HEAD, detail ? mid - 10.0f : mid), COL_WHITE, label, -1);
    if (detail) {
        Draw_Text(FONT_BODY, SET_X, Text_Mid(FONT_BODY, mid + 10.0f), COL_W70, detail, -1);
    }
    Draw_Switch(SET_X + SET_W - SWITCH_W, mid, on, 1.0f);
    return y + h;
}

static void Set_Stages(int at, int from, float ease) {
    float x = (UI_W - (SET_STAGE_W + SET_STAGE_GAP) * SET_STAGES + SET_STAGE_GAP) * 0.5f;
    int i;

    for (i = 0; i < SET_STAGES; i++) {
        float fill = i <= SDL_min(at, from) ? 1.0f : i <= at ? ease : i <= from ? 1.0f - ease : 0.0f;

        Draw_Round(x, SET_STAGE_Y, SET_STAGE_W, 4.0f, 2.0f, COL_P4);
        if (fill > 0.0f) {
            Draw_Round(x, SET_STAGE_Y, SDL_max(4.0f, SET_STAGE_W * fill), 4.0f, 2.0f, COL_WHITE);
        }
        x += SET_STAGE_W + SET_STAGE_GAP;
    }
}

static float Draw_PakExample(float y) {
    y = Set_Para(FONT_BODY, y, 25.0f, COL_W85, T(TXT_PAK_EXAMPLE)) + 4.0f;
    Draw_Round(SET_X, y, SET_W, 76.0f, ROW_R, Col_Alpha(COL_WHITE, 0.10f));
    Draw_Path(SET_X + 14.0f, y + 12.0f, SET_W - 28.0f, COL_W85, PAK_EXAMPLE);
    Draw_Round(SET_X + 16.0f, y + 44.0f, 14.0f, 18.0f, 3.0f, COL_W85);
    Draw_Text(FONT_HEAD, SET_X + 40.0f, Text_Mid(FONT_HEAD, y + 53.0f), COL_WHITE, "pak00.pk3", -1);
    return Set_Para(FONT_BODY, y + 84.0f, 25.0f, COL_W85, T(TXT_PAK_STEAM));
}

static float Second_Width(const char* text) {
    return Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 48.0f;
}

static void Draw_Second(int index, float x, float y, float h, const char* text, bool ready) {
    float w = Second_Width(text), hot = ready ? heat[index] : 0.0f;

    Button_Set(index, x, y, w, h, ready);
    Draw_Round(x, y, w, h, PILL, Col_Mix(COL_P3, COL_P4, hot));
    Draw_Caps(FONT_BOXBTN, x + 24.0f, y + h * 0.5f, ready ? Col_Mix(COL_W85, COL_WHITE, hot) : COL_W40, text, TRACK_BUTTON);
}

static float Draw_PathRow(int index, float y, const char* path, const char* button, bool ready) {
    float bw = Second_Width(button), fw = SET_W - bw - 10.0f;

    Draw_Round(SET_X, y, fw, FIELD_H, ROW_R, Col_Alpha(COL_WHITE, 0.10f));
    Draw_Path(SET_X + 14.0f, Text_Mid(FONT_BODY, y + FIELD_H * 0.5f), fw - 28.0f, COL_WHITE, path);
    Draw_Second(index, SET_X + SET_W - bw, y, FIELD_H, button, ready);
    return y + FIELD_H;
}

static bool Setup_Body(int step, bool scanning, const char** next, const char** alt, const char** note) {
    char line[256], size[32];
    bool missing = step == STEP_FILES && !scanning && !setup.found;
    float y;
    int i;

    *next = *alt = *note = NULL;
    y = Set_Title(missing || step == STEP_PREFS ? SET_HIGH : SET_MID, T(TXT_TITLE_FILES + step - 1));
    if (scanning) {
        Set_Para(FONT_TEXT, y, 28.0f, COL_W85, T(TXT_SCANNING));
        return false;
    }
    switch (step) {
        case STEP_FILES:
            if (setup.found) {
                y = Set_Para(FONT_TEXT, y, 28.0f, COL_W85, T(TXT_FILES_FOUND));
                y = Draw_PathRow(BTN_ALT, y + 12.0f, setup.pak, T(TXT_CHOOSE_OTHER), SDL_GetAtomicInt(&jobRun) != RUN_BUSY);
                *note = T(setup.canLink ? TXT_FILES_SAFE : TXT_PAK_COPY);
                *next = T(TXT_NEXT);
            } else {
                y = Set_Para(FONT_BODY, y, 25.0f, setup.wrongFile ? COL_WHITE : COL_W85, T(setup.wrongFile ? TXT_WRONG_FILE : TXT_FILES_MISSING));
                y = Set_Para(FONT_BODY, y + 10.0f, 25.0f, COL_W85, T(TXT_FILES_HOW));
                y = Draw_PakExample(y + 10.0f);
                *next = T(TXT_FIND_PAK);
                *alt = T(TXT_SEARCH_AGAIN);
            }
            if (setup.wrongFile && setup.found) {
                *note = T(TXT_WRONG_FILE);
            }
            if (setup.failed) {
                *note = T(TXT_PAK_FAILED);
            }
            break;
        case STEP_SETTINGS:
            if (!setup.count[KIND_CONFIG] && !setup.count[KIND_HUD]) {
                y = Set_Para(FONT_TEXT, y, 28.0f, COL_W85, T(TXT_NO_SETTINGS));
                *next = T(TXT_NEXT);
                break;
            }
            y = Set_Para(FONT_TEXT, y, 28.0f, COL_W85, T(TXT_SETTINGS_INTRO)) + 12.0f;
            for (i = KIND_CONFIG; i <= KIND_HUD; i++) {
                if (setup.count[i]) {
                    SDL_snprintf(line, sizeof(line), T(setup.count[i] == 1 ? TXT_FILE_ONE : TXT_FILE_MANY), setup.count[i]);
                    y = Set_Choice(BTN_OPT_A + i, y, SET_ROW_TALL, setup.want[i], T(i == KIND_CONFIG ? TXT_CONFIG : TXT_HUD), line);
                }
            }
            *note = T(setup.failed ? TXT_FILES_FAILED : TXT_UNCHANGED);
            if (Setup_Wants(KIND_CONFIG) || Setup_Wants(KIND_HUD)) {
                *next = T(TXT_IMPORT);
                *alt = T(TXT_SKIP);
            } else {
                *next = T(TXT_NEXT);
            }
            break;
        case STEP_PREFS:
            y = Set_Para(FONT_TEXT, y, 28.0f, COL_W85, T(TXT_PREFS_INTRO)) + 12.0f;
            y = Set_Choice(BTN_OPT_A, y, SET_ROW, prefShortcut, T(TXT_SHORTCUT), NULL);
#ifdef _WIN32
            y = Set_Choice(BTN_OPT_D, y, SET_ROW, prefDemos, T(TXT_DEMOS_OPEN), NULL);
#endif
            y = Set_Choice(BTN_OPT_B, y, SET_ROW, prefStartup, T(TXT_STARTUP), NULL);
            y = Set_Choice(BTN_OPT_C, y, SET_ROW, prefBeta, T(TXT_BETA), NULL);
            *next = T(TXT_FINISH);
            break;
        default:
            if (setup.count[KIND_DEMOS]) {
                Size_Text(setup.bytes[KIND_DEMOS], size, sizeof(size));
                SDL_snprintf(line, sizeof(line), T(setup.count[KIND_DEMOS] == 1 ? TXT_DEMO_ONE : TXT_DEMO_MANY), setup.count[KIND_DEMOS], size);
                y = Set_Para(FONT_TEXT, y, 28.0f, COL_W85, line);
            } else {
                y = Set_Para(FONT_TEXT, y, 28.0f, COL_W85, T(TXT_NO_DEMOS));
            }
            if (setup.user[0]) {
                y = Set_Choice(BTN_OPT_A, y + 12.0f, SET_ROW, setup.share, T(TXT_SHARE), NULL);
            }
            if (!setup.share && !setup.count[KIND_DEMOS]) {
                *next = T(TXT_NEXT);
                break;
            }
            if (setup.share) {
                *note = T(setup.failed ? TXT_SHARE_FAILED : TXT_SHARE_NOTE);
            } else {
                *note = T(setup.failed ? TXT_DEMOS_FAILED : setup.canLink ? TXT_NO_SPACE : TXT_DEMOS_COPY);
            }
            *next = T(setup.share ? TXT_SHARE_GO : TXT_IMPORT);
            *alt = T(TXT_SKIP);
            break;
    }
    setupBodyEnd = y;
    return true;
}

static void Setup_Note(const char* note) {
    if (note) {
        Set_Para(FONT_BODY, setupBodyEnd + 18.0f, 25.0f, setup.failed || setup.wrongFile ? COL_WHITE : COL_W85, note);
    }
}

static void Draw_Setup(void) {
    char work[64];
    int run = SDL_GetAtomicInt(&jobRun);
    bool scanning = run == RUN_BUSY && jobKind == JOB_SCAN;
    bool working = run == RUN_BUSY && !scanning;
    float ease = Step_Ease(), gone = 1.0f - stepHeat * 10.0f, fade = SDL_clamp((stepHeat - 0.1f) * 8.0f, 0.0f, 1.0f);
    bool back = setup.step > STEP_FILES;
    float x;
    const char* next;
    const char* alt;
    const char* note;

    Buttons_Hide(BTN_PLAY, BTN_OPT_D);
    Set_Stages(Step_Index(setup.step), stepHeat < 1.0f && stepDir ? Step_Index(stepFrom) : Step_Index(setup.step), ease);
    if (gone > 0.0f && stepDir && stepFrom != STEP_NONE && stepFrom != setup.step) {
        button_t keep[BTN_COUNT];

        SDL_memcpy(keep, buttons, sizeof(keep));
        Slide_Begin(-(float)stepDir * 100.0f * ease, gone);
        Setup_Body(stepFrom, false, &next, &alt, &note);
        Setup_Note(note);
        SDL_memcpy(buttons, keep, sizeof(keep));
    }
    Slide_Begin((float)stepDir * 100.0f * (1.0f - ease), fade);
    if (!Setup_Body(setup.step, scanning, &next, &alt, &note)) {
        Slide_End();
        return;
    }
    if (working) {
        Slide_End();
        SDL_snprintf(work, sizeof(work), T(TXT_WORKING), (int)(Job_Done() * 100.0f));
        Draw_Big(BTN_NEXT, (UI_W - SET_PLAY_W) * 0.5f, SET_PLAY_Y, SET_PLAY_W, next, false, Job_Done(), work, NULL);
        Buttons_Hide(BTN_NEXT, BTN_OPT_D);
        return;
    }
    Setup_Note(note);
    Slide_End();
    Draw_Big(BTN_NEXT, (UI_W - SET_PLAY_W) * 0.5f, SET_PLAY_Y, SET_PLAY_W, next, true, 0.0f, NULL, NULL);
    x = (UI_W - (back ? Second_Width(T(TXT_BACK)) : 0.0f) - (alt ? Second_Width(alt) : 0.0f) - (back && alt ? 10.0f : 0.0f)) * 0.5f;
    if (back) {
        Draw_Second(BTN_BACK, x, SET_PLAY_Y + PLAY_H + 14.0f, SET_SECOND_H, T(TXT_BACK), true);
        x += Second_Width(T(TXT_BACK)) + 10.0f;
    }
    if (alt) {
        Draw_Second(BTN_ALT, x, SET_PLAY_Y + PLAY_H + 14.0f, SET_SECOND_H, alt, true);
    }
}

static void Draw_Install(void) {
    char line[128];
    float x = (UI_W - SET_PLAY_W) * 0.5f, y;
    bool busy = SDL_GetAtomicInt(&jobRun) == RUN_BUSY || install.done;
    const char* note;

    Buttons_Hide(BTN_PLAY, BTN_OPT_D);
    note = install.fail != FAIL_NONE ? T(TXT_FAIL_FOLDER + install.fail - 1) : install.adopt ? T(TXT_ADOPT) : Local_Fresh() ? T(TXT_FROM_FILE) : NULL;
    if (!install.adopt) {
        Set_Stages(0, 0, 1.0f);
    }
    y = Set_Title(SET_MID, T(TXT_INSTALL_TITLE));
    y = Set_Para(FONT_TEXT, y, 28.0f, COL_W85, T(TXT_INSTALL_WHERE));
    y = Draw_PathRow(BTN_ALT, y + 12.0f, install.dir, T(TXT_CHANGE_FOLDER), !busy);
    if (busy) {
        float done = install.done ? 1.0f : Job_Done();

        if (!install.done && SDL_GetAtomicInt(&jobPhase) == PHASE_DOWNLOAD) {
            SDL_snprintf(line, sizeof(line), T(TXT_DOWNLOADING), (int)(done * 100.0f));
        } else {
            SDL_strlcpy(line, T(TXT_INSTALLING), sizeof(line));
        }
        Draw_Big(BTN_NEXT, x, SET_PLAY_Y, SET_PLAY_W, T(TXT_INSTALL), false, done, line, NULL);
        return;
    }
    if (note) {
        Set_Para(FONT_BODY, y + 18.0f, 25.0f, install.fail != FAIL_NONE ? COL_WHITE : COL_W85, note);
    }
    Draw_Big(BTN_NEXT, x, SET_PLAY_Y, SET_PLAY_W, T(TXT_INSTALL), true, 0.0f, NULL, NULL);
}

static float Menu_Drop(float open) {
    return (open - 1.0f) * 6.0f;
}

static void Menu_Sheet(float x, float y, float w, float h, float open) {
    Draw_Shadow(x, y, w, h, PANEL_R, open);
    Draw_Round(x, y, w, h, PANEL_R, Col_Alpha(COL_P1, 0.97f * open));
    Draw_RoundLine(x, y, w, h, PANEL_R, Col_Alpha(COL_WHITE, 0.08f * open));
}

static float Menu_Low(void) {
    float opts = optsHeat * optsHeat * (3.0f - 2.0f * optsHeat), flags = langHeat * langHeat * (3.0f - 2.0f * langHeat), more = moreHeat * moreHeat * (3.0f - 2.0f * moreHeat);
    float low = 0.0f;

    low = SDL_max(low, opts * (OPTS_HEAD + OPTS_ROW * 7.0f + 56.0f));
    low = SDL_max(low, flags * (OPTS_ROW * LANG_COUNT + 32.0f));
    return SDL_max(low, more * 62.0f);
}

static float Menu_Clear(void) {
    float open = SDL_max(optsHeat, langHeat);

    return 1.0f - open * open * (3.0f - 2.0f * open);
}

static void Draw_MenuBack(void) {
    float open = SDL_max(optsHeat, SDL_max(langHeat, moreHeat)), low;

    if (open <= 0.0f) {
        return;
    }
    low = BAR_H + Menu_Low();
    slideFade = SDL_min(1.0f, open * 1.5f);
    Draw_Shade(0.0f, 0.0f, UI_W, low, 0.96f, 0.94f, true);
    Draw_Shade(0.0f, low, UI_W, SDL_max(90.0f, low * 0.45f), 0.94f, 0.0f, true);
    slideFade = 1.0f;
}

static void Menu_Item(const button_t* b, float hot, float open) {
    if (hot > 0.0f) {
        Draw_Round(b->x, b->y + Menu_Drop(open), b->w, b->h, BUTTON_R, Col_Alpha(COL_WHITE, 0.10f * open * hot));
    }
}

static void Draw_More(void) {
    float open = moreHeat * moreHeat * (3.0f - 2.0f * moreHeat), at = moreX, mid = BAR_H + 22.0f + Menu_Drop(open);
    int i, active = Nav_Active();

    if (open <= 0.0f || !Club_On() || !Nav_Shown()) {
        return;
    }
    for (i = 0; i < NAV_ITEMS; i++) {
        const char* text = T(navNames[i]);
        float tw = Caps_Width(FONT_NAV, text, TRACK_NAV), hot = heat[BTN_NAV_0 + i];

        if (!Nav_Folded(i)) {
            continue;
        }
        Button_Set(BTN_NAV_0 + i, at - NAV_GAP * 0.5f, mid - 18.0f, tw + NAV_GAP, 36.0f, moreOpen);
        Draw_Caps(FONT_NAV, at, mid, Col_Alpha(i == active ? COL_WHITE : Col_Mix(COL_NAV, COL_WHITE, hot), open), text, TRACK_NAV);
        if (i == active) {
            Draw_Rect(at, mid + 16.0f, tw, 2.0f, Col_Alpha(COL_WHITE, open));
        }
        at += tw + NAV_GAP;
    }
}

static bool Option_On(int i) {
    const bool on[] = {betaChannel, autoUpdateOn, startupOn, trayOnGame, betaCode[0] && !betaOff, frontTurn, rateHome, watchOn, demosOn, qlNameOn};

    return i >= OPTS_TOGGLES && on[i - OPTS_TOGGLES];
}

static void Option_Row(int i, float x, float y, float w, float open, bool armed) {
    static const int labels[OPTS_ROWS] = {TXT_OPEN_FOLDER, TXT_RUN_SETUP, TXT_REPAIR, TXT_CHECK_NOW, TXT_OPT_COMMANDS, TXT_REPORT_MENU, TXT_BETA, TXT_AUTO_UPDATE, TXT_STARTUP, TXT_TRAY_GAME, TXT_CLOSED_BETA, TXT_FRONT_TURN, TXT_RATE_HOME, TXT_WATCH,
#ifdef _WIN32
                                          TXT_DEMOS_OPEN, TXT_QL_NAME
#endif
    };
    float mid = y + Menu_Drop(open) + OPTS_ROW * 0.5f, hot = heat[BTN_MENU_0 + i];
    bool on = Option_On(i);

    Button_Set(BTN_MENU_0 + i, x - 14.0f, y, w + 28.0f, OPTS_ROW, optsOpen);
    if (open <= 0.0f) {
        return;
    }
    Menu_Item(&buttons[BTN_MENU_0 + i], hot, open);
    Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, mid), Col_Alpha(on || armed ? COL_WHITE : Col_Mix(COL_W85, COL_WHITE, hot), open),
              Text_Fit(FONT_BODY, T(armed ? TXT_SETUP_CONFIRM : labels[i]), w - (i >= OPTS_TOGGLES ? SWITCH_W + 10.0f : 0.0f)), -1);
    if (i >= OPTS_TOGGLES) {
        Draw_Switch(x + w - SWITCH_W, mid, on, open);
    }
}

static void Draw_Options(void) {
    static const int heads[4] = {TXT_SET_UPDATES, TXT_SET_GAME, TXT_SET_LAUNCHER, TXT_SET_HELP};
    static const int groups[4][7] = {{3, 7, 6, 10, -1, -1, -1}, {0, 2, 1, -1, -1, -1, -1}, {8, 9, 11, 12, 13, 14, 15}, {4, 5, -1, -1, -1, -1, -1}};
    float open = optsHeat * optsHeat * (3.0f - 2.0f * optsHeat), w = (COL_WIDE - OPTS_GAP * 3.0f) * 0.25f;
    int g, k;

    if (!optsOpen || (setupArmed && SDL_GetTicks() - setupArmed > 4000)) {
        setupArmed = 0;
    }
    for (g = 0; g < 4; g++) {
        float x = COL_LEFT + (w + OPTS_GAP) * (float)g, y = BAR_H + 14.0f;

        if (open > 0.0f) {
            Draw_Caps(FONT_BOXBTN, x, y + Menu_Drop(open) + OPTS_HEAD * 0.5f, Col_Alpha(COL_WHITE, open), T(heads[g]), TRACK_CAPS);
        }
        y += OPTS_HEAD;
        for (k = 0; k < (int)SDL_arraysize(groups[0]); k++) {
            if (groups[g][k] >= 0 && groups[g][k] < OPTS_ROWS) {
                Option_Row(groups[g][k], x, y, w, open, groups[g][k] == 1 && setupArmed);
                y += OPTS_ROW;
            }
        }
    }
}

static void Draw_Languages(void) {
    float open = langHeat * langHeat * (3.0f - 2.0f * langHeat);
    float drop = Menu_Drop(open);
    int i;

    for (i = 0; i < LANG_COUNT; i++) {
        Button_Set(BTN_LANG_0 + i, LANG_X + MENU_PAD, OPTS_Y + MENU_PAD + OPTS_ROW * (float)i, LANG_W - MENU_PAD * 2.0f, OPTS_ROW, langOpen);
    }
    if (open <= 0.0f) {
        return;
    }
    for (i = 0; i < LANG_COUNT; i++) {
        const button_t* b = &buttons[BTN_LANG_0 + i];
        float mid = b->y + drop + b->h * 0.5f, hot = heat[BTN_LANG_0 + i];

        Menu_Item(b, hot, open);
        Draw_Image(&langFlags[i], b->x + 12.0f, mid - FLAG_SIDE * 0.5f, FLAG_SIDE, FLAG_SIDE, open);
        Draw_Text(FONT_BODY, b->x + 22.0f + FLAG_SIDE, Text_Mid(FONT_BODY, mid), Col_Alpha(i == lang ? COL_WHITE : Col_Mix(COL_W70, COL_WHITE, hot), open),
                  textsLang[i][TXT_LANG_NAME], -1);
        if (i == lang) {
            Draw_Spin(&iconCheck, b->x + b->w - 14.0f - CHECK_ICON, mid - CHECK_ICON * 0.5f, 0.0f, Col_Alpha(COL_WHITE, open));
        }
    }
}

static float Button_Width(const char* text) {
    return Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 40.0f;
}

static float Draw_ButtonPad(int index, float x, float y, const char* text, bool primary, bool ready, float pad) {
    float w = Button_Width(text) - (20.0f - pad) * 2.0f, hot = ready ? heat[index] : 0.0f;
    Uint32 fill = primary ? (ready ? Col_Mix(COL_WHITE, COL_PURE, hot) : COL_P3) : Col_Mix(COL_P3, COL_P4, hot);

    Button_Set(index, x, y, w, BOX_BTN_H, ready);
    Draw_Round(x, y, w, BOX_BTN_H, PILL, fill);
    Draw_Caps(FONT_BOXBTN, x + pad, y + BOX_BTN_H * 0.5f, primary && ready ? COL_INK : COL_W85, text, TRACK_BUTTON);
    return w;
}

static float Draw_Button(int index, float x, float y, const char* text, bool primary, bool ready) {
    return Draw_ButtonPad(index, x, y, text, primary, ready, 20.0f);
}

static frAvatar_t* Fr_Avatar(Uint64 id);
static void Fr_Icon(float x, float mid, Uint32 rgba);

static const char* const faceModels[] = {"anarki", "biker", "bitterman", "bones", "crash", "doom", "grunt", "hunter", "james", "janet", "keel", "klesk", "lucy",
                                         "major", "mynx", "orbb", "ranger", "razor", "sarge", "slash", "sorlag", "tankjr", "uriel", "visor", "xaero"};
static Uint32 faceAsked;

static void Face_Pics(void) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(faceModels); i++) {
        if (faceAsked & (1u << i)) {
            Pic_Want("m:", faceModels[i]);
        }
    }
}

static const frAvatar_t* Steam_Face(const char* steamId, bool big) {
    Uint64 id = Steam_IdValid(steamId) ? (Uint64)SDL_strtoull(steamId, NULL, 10) : 0;
    const frAvatar_t* av = id ? Fr_Avatar(id) : NULL;
    int slot, i, last = STEAMF_FACES;

    if (!id || (av && av->img.tex && !big)) {
        return av;
    }
    slot = SteamF_Face(id, big);
    i = SDL_max(slot, 0);
    last = slot < 0 ? last : slot + 1;
    for (; i < last; i++) {
        if (steamFaces[i].id == id && steamFaces[i].big == big && steamFaces[i].img.tex) {
            return &steamFaces[i];
        }
    }
    return av && av->img.tex ? av : NULL;
}

static void Face_Blank(const char* name, float x, float y, float side, float radius, float level) {
    char key[sizeof(pics[0].key)], clean[96];
    unsigned pick = 0;
    const pic_t* pic;
    const char* p;

    Name_Plain(name, clean, sizeof(clean));
    Draw_Round(x, y, side, side, radius, Col_Mix(COL_PAGE, COL_P1, level));
    for (p = clean; *p; p++) {
        pick = pick * 31u + (unsigned char)*p;
    }
    pick %= SDL_arraysize(faceModels);
    faceAsked |= 1u << pick;
    SDL_snprintf(key, sizeof(key), "m:%s", faceModels[pick]);
    pic = Pic_Find(key);
    if (pic && pic->img.tex) {
        Draw_RoundImage(&pic->img, x, y, side, side, radius, Col_Gray(level, pic->heat));
    }
}

static void Face_Draw(const char* name, const char* avatar, const char* steamId, float x, float y, float side, float radius, float level) {
    bool big = side > 40.0f;
    char key[sizeof(pics[0].key)];
    const pic_t* pic;
    const image_t* img = NULL;
    float lit = 0.0f;
    bool wait = false;

    avatar = SDL_strstr(avatar, FACE_GENERIC) ? "" : avatar;
    SDL_snprintf(key, sizeof(key), "%s%s", big ? "A:" : "a:", avatar);
    pic = avatar[0] ? Pic_Find(key) : NULL;
    if (pic && pic->img.tex) {
        img = &pic->img;
        lit = pic->heat;
    } else if (!avatar[0] || (pic ? pic->done : picCount >= PIC_MAX)) {
        const frAvatar_t* av = Steam_Face(steamId, big);

        if (av) {
            img = &av->img;
            lit = av->heat;
        } else {
            wait = Steam_IdValid(steamId) && SteamF_FaceWait(SDL_strtoull(steamId, NULL, 10), big);
        }
    } else {
        wait = true;
    }
    if (img || wait) {
        Draw_Round(x, y, side, side, radius, Col_Mix(COL_PAGE, COL_P2, level));
    } else {
        Face_Blank(name, x, y, side, radius, level);
    }
    if (img) {
        Draw_RoundImage(img, x, y, side, side, radius, Col_Gray(level, lit));
    }
}

static void Player_Face(const player_t* pl, float x, float mid) {
    Face_Draw(pl->raw[0] ? pl->raw : pl->name, pl->avatar, pl->steamId, x, mid - 12.0f, 24.0f, 6.0f, 1.0f);
}

static float Clan_Badge(const char* url, const char* clanTag, float x, float mid) {
    char key[sizeof(pics[0].key)];
    const pic_t* pic;

    SDL_snprintf(key, sizeof(key), "c:%s", url[0] ? url : CLAN_DEFAULT);
    pic = Pic_Find(key);
    Draw_Round(x, mid - 7.0f, 28.0f, 14.0f, 4.0f, COL_P3);
    if (pic && pic->img.tex) {
        Draw_RoundImage(&pic->img, x, mid - 7.0f, 28.0f, 14.0f, 4.0f, Col_Gray(1.0f, pic->heat));
    } else if (pic && pic->done) {
        const char* tag = Text_Fit(FONT_TINY, Text_Upper(clanTag), 24.0f);

        Draw_Text(FONT_TINY, x + (28.0f - Text_Width(FONT_TINY, tag, -1)) * 0.5f, Text_Mid(FONT_TINY, mid), COL_W85, tag, -1);
    }
    return 36.0f;
}

static float Player_Badges(const player_t* pl, float x, float mid) {
    char key[sizeof(pics[0].key)];
    const pic_t* pic;

    Player_Face(pl, x, mid);
    x += 32.0f;
    if (pl->country[0]) {
        SDL_snprintf(key, sizeof(key), "f:%s", pl->country);
        pic = Pic_Find(key);
        if (pic && pic->img.tex) {
            Draw_Image(&pic->img, x, mid - FLAG_SIDE * 0.5f, FLAG_SIDE, FLAG_SIDE, pic->heat);
            x += FLAG_SIDE + 8.0f;
        }
    }
    if (pl->clan) {
        x += Clan_Badge(pl->clanPic, pl->clanTag, x, mid);
    }
    return x;
}

static float Box_List(float x, float y, float w, int which, bool draw) {
    static const int titles[4] = {TXT_COL_PLAYERS, TXT_RED_TEAM, TXT_BLUE_TEAM, TXT_SPECTATORS};
    char num[16];
    float row = y + 30.0f;
    int i, n = 0;

    for (i = 0; i < liveCount; i++) {
        const player_t* pl = &livePlayers[i];

        if (which ? pl->team != which : pl->team == 3) {
            continue;
        }
        if (draw) {
            float mid = row + BOX_ROW * 0.5f, sw = 0.0f, nx, room, top = SDL_max(row, boxClipTop), bottom = SDL_min(row + BOX_ROW, boxClipBottom);
            bool can = pl->steamId[0] && boxOpen && bottom > top;

            Button_Set(BTN_PLR_0 + i, x, top, w, bottom - top, can);
            if (can && heat[BTN_PLR_0 + i] > 0.0f) {
                Draw_Round(x, row + 2.0f, w, BOX_ROW - 4.0f, 6.0f, Col_Alpha(COL_P3, heat[BTN_PLR_0 + i]));
            }
            if (which != 3) {
                SDL_snprintf(num, sizeof(num), "%d", pl->score);
                sw = Text_Width(FONT_SV_SCORE, num, -1) + 12.0f;
                Draw_Text(FONT_SV_SCORE, x + w - 6.0f - sw + 12.0f, Text_Mid(FONT_SV_SCORE, mid), COL_WHITE, num, -1);
            }
            nx = Player_Badges(pl, x + 6.0f, mid);
            room = x + w - 6.0f - sw - nx - (pl->qz ? SEAL_ICON + 6.0f : 0.0f);
            nx += Draw_NameFit(FONT_SV_NAME, nx, mid, which == 3 ? COL_W70 : COL_WHITE, pl->raw, 0.5f, room);
            if (pl->qz) {
                Draw_Seal(nx + 6.0f, mid, SEAL_ICON);
            }
        }
        row += BOX_ROW;
        n++;
    }
    if (draw) {
        float mid = y + 12.0f, hx = x + 6.0f;

        if (which == 1 || which == 2) {
            Draw_Round(hx, mid - 5.0f, 10.0f, 10.0f, 2.0f, which == 1 ? COL_RED : COL_BLUE);
            hx += 18.0f;
        }
        Draw_Caps(FONT_SV_HEAD, hx, mid, COL_W70, T(titles[which]), 1.1f);
        SDL_snprintf(num, sizeof(num), "%d", n);
        Draw_Text(FONT_SV_HEAD, x + w - 6.0f - Text_Width(FONT_SV_HEAD, num, -1), Text_Mid(FONT_SV_HEAD, mid), COL_W70, num, -1);
    }
    return row;
}

static float Box_Body(float x, float y, float w, bool draw) {
    float top = y, half = (w - 24.0f) * 0.5f;
    int i, red = 0, blue = 0, spec = 0, play = 0;

    if (boxInvite && Fr_CanInvite()) {
        return Box_Invite(x, y, w, draw);
    }
    if (boxForeign && liveFailed) {
        return Box_Friends(x, y, w, draw);
    }
    if (!liveLoaded && !liveFailed) {
        if (draw) {
            for (i = 0; i < 2; i++) {
                float cx = x + 6.0f + (float)i * (half + 24.0f);
                int k;

                Draw_Round(cx, y + 6.0f, 90.0f, 12.0f, 6.0f, COL_P3);
                for (k = 0; k < 4; k++) {
                    float ky = y + 30.0f + (float)k * BOX_ROW + BOX_ROW * 0.5f;

                    Draw_Round(cx, ky - 12.0f, 24.0f, 24.0f, 6.0f, COL_P3);
                    Draw_Round(cx + 32.0f, ky - 6.0f, 90.0f + (float)((k * 31) % 60), 12.0f, 6.0f, COL_P3);
                }
            }
        }
        return 30.0f + 4.0f * BOX_ROW;
    }
    if (liveFailed) {
        return 8.0f;
    }
    for (i = 0; i < liveCount; i++) {
        int team = livePlayers[i].team;

        red += team == 1;
        blue += team == 2;
        spec += team == 3;
        play += team != 3;
    }
    if (!play && !spec) {
        if (draw) {
            const char* none = T(TXT_NOBODY);

            Draw_Text(FONT_SMALL, x + (w - Text_Width(FONT_SMALL, none, -1)) * 0.5f, Text_Mid(FONT_SMALL, y + 30.0f), COL_W70, none, -1);
        }
        return 56.0f;
    }
    if (Mode_Teams(boxServer.mode) && (red || blue)) {
        y = SDL_max(Box_List(x, y, half, 1, draw), Box_List(x + half + 24.0f, y, half, 2, draw));
    } else if (play) {
        y = Box_List(x, y, w, 0, draw);
    }
    if (spec) {
        y = Box_List(x, y > top ? y + 18.0f : y, w, 3, draw);
    }
    return y - top;
}

static void Score_Side(float center, float mid, int team, int score) {
    char num[16];
    float lw = 16.0f + Caps_Width(FONT_SV_HEAD, T(team == 1 ? TXT_RED_TEAM : TXT_BLUE_TEAM), 0.92f), nw;

    SDL_snprintf(num, sizeof(num), "%d", score);
    nw = Text_Width(FONT_SCORE, num, -1);
    Draw_Round(center - lw * 0.5f, mid - 40.5f, 9.0f, 9.0f, 2.0f, team == 1 ? COL_RED : COL_BLUE);
    Draw_Caps(FONT_SV_HEAD, center - lw * 0.5f + 16.0f, mid - 36.0f, COL_W85, T(team == 1 ? TXT_RED_TEAM : TXT_BLUE_TEAM), 0.92f);
    Draw_Text(FONT_SCORE, center - nw * 0.5f, Text_Mid(FONT_SCORE, mid), COL_WHITE, num, -1);
}

static void Box_Score(float cx, float mid) {
    char num[16];
    float dw = Text_Width(FONT_SCORE, "-", -1), aw, bw;

    SDL_snprintf(num, sizeof(num), "%d", liveScore[0]);
    aw = SDL_max(Text_Width(FONT_SCORE, num, -1), 16.0f + Caps_Width(FONT_SV_HEAD, T(TXT_RED_TEAM), 0.92f));
    SDL_snprintf(num, sizeof(num), "%d", liveScore[1]);
    bw = SDL_max(Text_Width(FONT_SCORE, num, -1), 16.0f + Caps_Width(FONT_SV_HEAD, T(TXT_BLUE_TEAM), 0.92f));
    Score_Side(cx - dw * 0.5f - 22.0f - aw * 0.5f, mid, 1, liveScore[0]);
    Draw_Text(FONT_SCORE, cx - dw * 0.5f, Text_Mid(FONT_SCORE, mid), Col_Alpha(COL_WHITE, 0.5f), "-", -1);
    Score_Side(cx + dw * 0.5f + 22.0f + bw * 0.5f, mid, 2, liveScore[1]);
}

static bool Box_Title(float x, float mid, float room) {
    char upper[sizeof(boxServer.name)], head[sizeof(boxServer.name)];
    const char* rest;
    float seal = boxForeign ? 0.0f : BOX_SEAL + 8.0f, wide;

    SDL_strlcpy(upper, Text_Upper(boxServer.name), sizeof(upper));
    textTrack = TRACK_CAPS;
    rest = Text_Split(FONT_BOXNAME, upper, room - seal, head, sizeof(head));
    textTrack = 0.0f;
    if (rest) {
        Draw_CapsFit(FONT_BOXNAME, x, mid - 24.0f, COL_WHITE, head, TRACK_CAPS, room);
    }
    wide = Draw_CapsFit(FONT_BOXNAME, x, mid, COL_WHITE, rest ? rest : upper, TRACK_CAPS, room - seal);
    if (!boxForeign) {
        Draw_Seal(x + wide + 8.0f, mid, BOX_SEAL);
    }
    return rest != NULL;
}

static void Addr_Copy(const char* addr) {
    char line[128];

    if (!Fr_Addr(addr) || !SDL_SetClipboardText(addr)) {
        return;
    }
    SDL_snprintf(line, sizeof(line), T(TXT_ADDR_COPIED), addr);
    Toast(line);
}

static void Addr_Hit(int hit) {
    if (hit >= BTN_SIDE_0 && hit <= BTN_SIDE_LAST && hit - BTN_SIDE_0 < sideCount && sidePick[hit - BTN_SIDE_0] < srvCount) {
        Addr_Copy(srvList[sidePick[hit - BTN_SIDE_0]].s.addr);
    } else if (hit >= BTN_HUB_ROW_0 && hit < BTN_HUB_ROW_0 + hubHitCount) {
        const hubHit_t* h = &hubHits[hit - BTN_HUB_ROW_0];

        if (h->kind == HIT_SERVER || h->kind == HIT_SERVER_JOIN || h->kind == HIT_SERVER_FAV) {
            Addr_Copy(h->id);
        }
    } else if (hit == BTN_BOX_ADDR) {
        Addr_Copy(boxServer.addr);
    }
}

static void Draw_CopyIcon(float x, float mid, Uint32 ink, Uint32 back) {
    Draw_Round(x + 4.0f, mid - 7.0f, 9.0f, 10.0f, 2.0f, ink);
    Draw_Round(x + 5.5f, mid - 5.5f, 6.0f, 7.0f, 1.0f, back);
    Draw_Round(x - 1.5f, mid - 4.5f, 12.0f, 13.0f, 3.0f, back);
    Draw_Round(x, mid - 3.0f, 9.0f, 10.0f, 2.0f, ink);
    Draw_Round(x + 1.5f, mid - 1.5f, 6.0f, 7.0f, 1.0f, back);
}

static Uint32 Box_Round(int index, float cx, float cy) {
    float hot = boxOpen ? heat[index] : 0.0f;

    Button_Set(index, cx - 15.0f, cy - 15.0f, 30.0f, 30.0f, boxOpen);
    Draw_Round(cx - 15.0f, cy - 15.0f, 30.0f, 30.0f, PILL, Col_Mix(COL_P2, COL_P4, hot));
    return Col_Mix(COL_W70, COL_WHITE, hot);
}

static void Box_Tools(float right, float mid) {
    float turn = SDL_min(Anim_Since(boxAgainAt) / AGAIN_TIME, 1.0f);
    Uint32 ink = Box_Round(BTN_BOX_STAR, right - 15.0f, mid);

    Draw_Star(right - 15.0f, mid, 7.0f, Fav_Find(boxServer.addr) >= 0 ? COL_WHITE : Col_Alpha(ink, 0.5f));
    ink = Box_Round(BTN_BOX_AGAIN, right - 53.0f, mid);
    Draw_Spin(&iconAgain, right - 53.0f - AGAIN_ICON * 0.5f, mid - AGAIN_ICON * 0.5f, 360.0f * turn * (2.0f - turn), ink);
}

static void Box_Addr(float right, float mid) {
    float h = 30.0f, w, x, hot;
    Uint32 ink, back;

    if (!Fr_Addr(boxServer.addr)) {
        Buttons_Hide(BTN_BOX_ADDR, BTN_BOX_AGAIN);
        return;
    }
    w = Caps_Width(FONT_SV_HEAD, boxServer.addr, 1.1f) + 50.0f;
    x = right - w;
    hot = boxOpen ? heat[BTN_BOX_ADDR] : 0.0f;
    back = Col_Mix(COL_P2, COL_P4, hot);
    ink = Col_Mix(COL_W70, COL_WHITE, hot);
    Button_Set(BTN_BOX_ADDR, x, mid - h * 0.5f, w, h, boxOpen);
    Draw_Round(x, mid - h * 0.5f, w, h, PILL, back);
    Draw_Caps(FONT_SV_HEAD, x + 14.0f, mid, ink, boxServer.addr, 1.1f);
    Draw_CopyIcon(x + w - 26.0f, mid, ink, back);
    Box_Tools(x - 8.0f, mid);
}

static void Draw_Box(void) {
    char line[160];
    const shot_t* shot = Shot_Find(boxServer.map);
    const shot_t* fallback = Shot_Find("*default");
    float e = boxHeat * boxHeat * (3.0f - 2.0f * boxHeat), content, bodyH, h, x, y, top, fy, cw, bx, most;
    SDL_Rect clip;
    bool two;
    int men = liveLoaded ? liveCount : boxServer.players;

    if (e <= 0.0f) {
        return;
    }
    Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(COL_BLACK, 0.6f * e));
    content = Box_Body(0.0f, 0.0f, BOX_W - 48.0f, false);
    bodyH = SDL_min(content, UI_H - 48.0f - COVER_H - 18.0f - BOX_FOOT);
    h = COVER_H + 18.0f + bodyH + BOX_FOOT;
    x = (UI_W - BOX_W) * 0.5f;
    y = (UI_H - h) * 0.5f + (1.0f - e) * 16.0f;
    slideFade = e;
    Draw_Dialog(x, y, BOX_W, h);
    Draw_Round(x, y, BOX_W, COVER_H + BOX_R, BOX_R, COL_P3);
    if (shot) {
        Draw_RoundImage(&shot->img, x, y, BOX_W, COVER_H + BOX_R, BOX_R, Col_Gray(0.45f, shot->heat));
    } else if (fallback && !Shot_Pending(boxServer.map)) {
        Draw_RoundImage(&fallback->img, x, y, BOX_W, COVER_H + BOX_R, BOX_R, Col_Gray(0.45f, fallback->heat));
    }
    Draw_Rect(x, y + COVER_H, BOX_W, BOX_R, COL_P1);
    if (liveLoaded && !boxForeign) {
        SDL_snprintf(line, sizeof(line), "%s \xc2\xb7 %d %s %d", T(Live_State(liveGame)), men, T(TXT_OF), boxServer.max);
    } else if (boxServer.max > 0) {
        SDL_snprintf(line, sizeof(line), "%d %s %d", men, T(TXT_OF), boxServer.max);
    } else {
        line[0] = '\0';
    }
    Draw_Caps(FONT_SV_HEAD, x + 24.0f, y + 28.0f, COL_W85, line, 1.1f);
    Box_Addr(x + BOX_W - 24.0f, y + 28.0f);
    two = Box_Title(x + 24.0f, y + COVER_H - 46.0f, BOX_W - 48.0f);
    if (liveLoaded && Mode_Teams(boxServer.mode) && Live_State(liveGame) == TXT_STATE_PLAYING && liveScore[0] >= 0 && liveScore[1] >= 0) {
        Box_Score(x + BOX_W * 0.5f, y + COVER_H * 0.5f - (two ? 12.0f : 0.0f));
    }
    if (boxServer.mode[0]) {
        SDL_snprintf(line, sizeof(line), "%s - %s", boxServer.mode, boxServer.map);
    } else {
        SDL_strlcpy(line, boxServer.map, sizeof(line));
    }
    Draw_CapsFit(FONT_SV_MAP, x + 24.0f, y + COVER_H - 22.0f, COL_W70, line, 0.72f, BOX_W - 48.0f);
    top = y + COVER_H + 18.0f;
    most = SDL_max(0.0f, content - bodyH);
    boxMost = most;
    boxGoal = SDL_clamp(boxGoal, 0.0f, most);
    boxView = SDL_clamp(boxView, -PULL_MAX, most + PULL_MAX);
    clip.x = (int)(x * uiScale);
    clip.y = (int)(top * uiScale);
    clip.w = (int)(BOX_W * uiScale);
    clip.h = (int)(bodyH * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    boxClipTop = top;
    boxClipBottom = top + bodyH;
    Box_Body(x + 24.0f, top - boxView, BOX_W - 48.0f, true);
    SDL_SetRenderClipRect(renderer, NULL);
    if (most > 0.0f) {
        float thumb = SDL_max(30.0f, bodyH * bodyH / content);

        Draw_Round(x + BOX_W - 12.0f, top + (bodyH - thumb) * boxView / most, 3.0f, thumb, 1.5f, COL_DOT);
    }
    fy = y + h - 24.0f - BOX_BTN_H;
    cw = Draw_Button(BTN_CONNECT, x + 24.0f, fy, T(TXT_JOIN), true, boxOpen && Join_Ready());
    bx = x + 24.0f + cw + 10.0f;
    if (!boxForeign) {
        bx += Draw_Button(BTN_SEE_SERVER, bx, fy, T(TXT_SEE_SERVER), false, boxOpen) + 10.0f;
    }
    if (Fr_CanInvite()) {
        Draw_Button(BTN_INVITE, bx, fy, T(boxInvite ? TXT_COL_PLAYERS : TXT_INVITE), false, boxOpen);
    }
    Draw_Button(BTN_BOX_CLOSE, x + BOX_W - 24.0f - Button_Width(T(TXT_CLOSE)), fy, T(TXT_CLOSE), false, boxOpen);
    Button_Set(BTN_BOX, x, y, BOX_W, h, boxOpen);
    Button_Set(BTN_VEIL, 0.0f, 0.0f, UI_W, UI_H, boxOpen);
    slideFade = 1.0f;
}


static bool Me_SteamId(char* out, size_t size) {
    Uint64 id = SteamF_Me();

    if (Steam_IdValid(meProfile.steamId)) {
        SDL_strlcpy(out, meProfile.steamId, size);
        return true;
    }
    SDL_snprintf(out, size, "%llu", (unsigned long long)id);
    return id && Steam_IdValid(out);
}

static void Me_Face(const char* id, float x, float y) {
    if (!meProfile.avatar[0] && !Steam_IdValid(id) && !frMeName[0]) {
        Draw_Round(x, y, TOP_FACE, TOP_FACE, ITEM_R, COL_P4);
        Fr_Icon(x + (TOP_FACE - 18.0f) * 0.5f, y + TOP_FACE * 0.5f, COL_W85);
        return;
    }
    Face_Draw(frMeName, meProfile.avatar, id, x, y, TOP_FACE, ITEM_R, 1.0f);
}

static const char* Find_Tail(int font, const char* text, float room) {
    while (*text && Text_Width(font, text, -1) > room) {
        text++;
        while ((*text & 0xC0) == 0x80) {
            text++;
        }
    }
    return text;
}

static void Draw_Find(void) {
    float lit = findOpen ? 1.0f : heat[BTN_SEARCH], tx = topLeft + 24.0f + SEARCH_ICON;
    const char* text = findOpen ? Find_Tail(FONT_SMALL, findText, topFind - 42.0f - SEARCH_ICON) : "";

    Button_Set(BTN_SEARCH, topLeft, CTRL_Y, topFind, CTRL_H, topFind > 0.0f);
    if (topFind <= 0.0f) {
        return;
    }
    Draw_Round(topLeft, CTRL_Y, topFind, CTRL_H, PILL, Col_Alpha(COL_WHITE, 0.09f + 0.09f * lit));
    Draw_RoundLine(topLeft, CTRL_Y, topFind, CTRL_H, PILL, Col_Alpha(COL_WHITE, 0.14f + 0.46f * findHeat));
    Draw_Icon(&iconSearch, topLeft + 15.0f, TOP_MID - SEARCH_ICON * 0.5f, SEARCH_ICON, COL_WHITE);
    Draw_Text(FONT_SMALL, tx, Text_Mid(FONT_SMALL, TOP_MID), text[0] ? COL_WHITE : findOpen ? COL_W70 : COL_W85, text[0] ? text : T(TXT_SEARCH), -1);
    if (findOpen && findTyping && (SDL_GetTicks() / 530) % 2 == 0) {
        Draw_Rect(tx + (text[0] ? Text_Width(FONT_SMALL, text, -1) + 2.0f : -4.0f), TOP_MID - 9.0f, 1.5f, 18.0f, COL_WHITE);
    }
}

static void Draw_Me(void) {
    char id[24];

    if (topMe > 0.0f && Me_SteamId(id, sizeof(id))) {
        float x = CTRL_R - topMe, lit = hubOpen && hubTab == HUB_PROFILE && !SDL_strcmp(hubWho, id) ? 1.0f : heat[BTN_ME];

        Button_Set(BTN_ME, x, CTRL_Y, topMe, CTRL_H, true);
        Draw_Round(x, CTRL_Y, topMe, CTRL_H, 13.0f, Col_Alpha(COL_WHITE, 0.09f + 0.09f * lit));
        Me_Face(id, x + 4.0f, CTRL_Y + 4.0f);
        if (topMe > TOP_FACE + 8.0f) {
            Draw_NameFit(FONT_SV_NAME, x + TOP_FACE + 14.0f, TOP_MID, COL_WHITE, Me_Name(), 0.5f, TOP_NAME);
        }
    } else {
        Button_Set(BTN_ME, 0.0f, 0.0f, 0.0f, 0.0f, false);
    }
    Draw_Find();
}

static float hubClipTop, hubClipBottom = UI_H, hubMouseX = -1.0f, hubMouseY = -1.0f;
static bool hubLive;
static int hubFrom = HUB_PROFILE;
static SDL_Vertex chartV[HUB_CHART_PTS * 4];
static int chartI[HUB_CHART_PTS * 18];

static Uint32 Hsl(float h, float s, float l) {
    float c = (1.0f - SDL_fabsf(2.0f * l - 1.0f)) * s, hp = SDL_fmodf(h, 360.0f) / 60.0f;
    float x = c * (1.0f - SDL_fabsf(SDL_fmodf(hp, 2.0f) - 1.0f)), m = l - c * 0.5f, r = 0.0f, g = 0.0f, b = 0.0f;

    if (hp < 1.0f) {
        r = c;
        g = x;
    } else if (hp < 2.0f) {
        r = x;
        g = c;
    } else if (hp < 3.0f) {
        g = c;
        b = x;
    } else if (hp < 4.0f) {
        g = x;
        b = c;
    } else if (hp < 5.0f) {
        r = x;
        b = c;
    } else {
        r = c;
        b = x;
    }
    return ((Uint32)SDL_lroundf((r + m) * 255.0f) << 24) | ((Uint32)SDL_lroundf((g + m) * 255.0f) << 16) |
           ((Uint32)SDL_lroundf((b + m) * 255.0f) << 8) | 0xFF;
}
