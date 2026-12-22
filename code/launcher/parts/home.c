static void Draw_Page(void) {
    Draw_Color(COL_PAGE);
    SDL_RenderClear(renderer);
}

static void Draw_Hero(const image_t* image, float alpha) {
    const float* box = artBox;

    Draw_ImageAt(image, box[0] - ART_PAD + artX, box[1] - ART_PAD + artY, box[2] + ART_PAD * 2.0f, box[3] + ART_PAD * 2.0f, alpha, false);
}

static void Draw_Fall(float top, float bottom, float from, float to) {
    SDL_Vertex v[(FALL_STEPS + 1) * 2];
    int idx[FALL_STEPS * 6], i;

    SDL_zeroa(v);
    for (i = 0; i <= FALL_STEPS; i++) {
        float t = (float)i / (float)FALL_STEPS, y = Px_Y(top + (bottom - top) * t);
        SDL_FColor c = { 0.0f, 0.0f, 0.0f, from + (to - from) * t * t * (3.0f - 2.0f * t) };

        v[i * 2].position.x = Px_X(0.0f);
        v[i * 2 + 1].position.x = Px_X(UI_W);
        v[i * 2].position.y = v[i * 2 + 1].position.y = y;
        v[i * 2].color = v[i * 2 + 1].color = c;
    }
    for (i = 0; i < FALL_STEPS; i++) {
        int* q = idx + i * 6;

        q[0] = i * 2;
        q[1] = i * 2 + 1;
        q[2] = i * 2 + 2;
        q[3] = i * 2 + 1;
        q[4] = i * 2 + 3;
        q[5] = i * 2 + 2;
    }
    SDL_RenderGeometry(renderer, NULL, v, (FALL_STEPS + 1) * 2, idx, FALL_STEPS * 6);
}

static void Draw_Art(void) {
    if (hero.tex) {
        Draw_Hero(&hero, 1.0f);
        Draw_Fall(0.0f, FALL_H, FALL_A, 0.0f);
        Draw_Fall(SINK_TOP, SINK_BOTTOM, 0.0f, 1.0f);
        Draw_Rect(0.0f, SINK_BOTTOM, UI_W, UI_H - SINK_BOTTOM, COL_BLACK);
    }
}

static SDL_Texture* Blur_Step(SDL_Texture* from, int w, int h) {
    SDL_Texture* to = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h);

    if (to && SDL_SetRenderTarget(renderer, to)) {
        SDL_SetTextureScaleMode(to, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(to, SDL_BLENDMODE_NONE);
        SDL_RenderTexture(renderer, from, NULL, NULL);
        return to;
    }
    if (to) {
        SDL_DestroyTexture(to);
    }
    return NULL;
}

static void Art_Blur(void) {
    SDL_BlendMode mode = SDL_BLENDMODE_BLEND;
    SDL_Texture* cur;
    int w, h, i;

    if (heroSoft.tex) {
        SDL_DestroyTexture(heroSoft.tex);
        heroSoft.tex = NULL;
    }
    if (!hero.tex) {
        return;
    }
    SDL_GetTextureBlendMode(hero.tex, &mode);
    SDL_SetTextureBlendMode(hero.tex, SDL_BLENDMODE_NONE);
    SDL_SetTextureAlphaMod(hero.tex, 255);
    cur = hero.tex;
    w = hero.w;
    h = hero.h;
    for (i = 0; i < 5 && cur; i++) {
        SDL_Texture* next;

        w = SDL_max(w / 2, 1);
        h = SDL_max(h / 2, 1);
        next = Blur_Step(cur, w, h);
        if (cur != hero.tex) {
            SDL_DestroyTexture(cur);
        }
        cur = next;
    }
    if (cur) {
        SDL_Texture* up = Blur_Step(cur, w * 4, h * 4);

        SDL_DestroyTexture(cur);
        cur = up;
    }
    SDL_SetRenderTarget(renderer, NULL);
    SDL_SetTextureBlendMode(hero.tex, mode);
    if (cur) {
        SDL_SetTextureBlendMode(cur, SDL_BLENDMODE_BLEND);
        heroSoft.tex = cur;
        heroSoft.w = w * 4;
        heroSoft.h = h * 4;
    }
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
    return date.month == 12 && date.day >= 13 && date.day <= 28;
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

static SDL_Texture* lights;
static image_t hat;
static const Uint32 lightsHue[] = {0x00F7A5FFu, 0x00FFFFFFu, 0xF70094FFu};

static void Lights_Load(void) {
    SDL_IOStream* io = SDL_IOFromConstMem(launcherLights, sizeof(launcherLights));
    SDL_Surface* file = io ? SDL_LoadPNG_IO(io, true) : NULL;

    if (!file) {
        return;
    }
    lights = SDL_CreateTextureFromSurface(renderer, file);
    SDL_DestroySurface(file);
    if (lights) {
        SDL_SetTextureBlendMode(lights, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(lights, SDL_SCALEMODE_LINEAR);
    }
}

static void Lights_Sprite(float cx, float cy, float w, float h, float sx, float sy, float sw, float sh, Uint32 rgba) {
    SDL_FRect src, dst;

    rgba = Col_Fade(rgba);
    if (!(rgba & 255)) {
        return;
    }
    src.x = sx * 2.0f;
    src.y = sy * 2.0f;
    src.w = sw * 2.0f;
    src.h = sh * 2.0f;
    dst.x = Px_X(cx - w * 0.5f);
    dst.y = Px_Y(cy - h * 0.5f);
    dst.w = Px_X(cx + w * 0.5f) - dst.x;
    dst.h = Px_Y(cy + h * 0.5f) - dst.y;
    SDL_SetTextureColorMod(lights, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
    SDL_SetTextureAlphaMod(lights, (Uint8)rgba);
    SDL_RenderTexture(renderer, lights, &src, &dst);
}

static Uint64 lightsStart;
static float lightsSeg[24][5], lightsAt[64][2];
static int lightsSegs, lightsCount;
static bool lightsVaried;

static void Lights_Vary(void) {
    float x = COL_LEFT + BAR_R, end = COL_LEFT + COL_WIDE - BAR_R, y = 0.0f, at;
    int s;

    lightsSegs = lightsCount = 0;
    while (x < end && lightsSegs < (int)SDL_arraysize(lightsSeg)) {
        float x1 = x + 110.0f + SDL_randf() * 170.0f, y1, sag;

        if (x1 > end - 70.0f) {
            x1 = end;
        }
        y1 = x1 >= end ? 0.0f : SDL_randf() * 6.0f;
        sag = (5.0f + SDL_randf() * 9.0f) * SDL_min(1.0f, (x1 - x) / 200.0f);
        lightsSeg[lightsSegs][0] = x;
        lightsSeg[lightsSegs][1] = y;
        lightsSeg[lightsSegs][2] = x1;
        lightsSeg[lightsSegs][3] = y1;
        lightsSeg[lightsSegs][4] = (y + y1) * 0.5f + sag * 2.0f;
        lightsSegs++;
        x = x1;
        y = y1;
    }
    for (at = COL_LEFT + BAR_R + 8.0f + SDL_randf() * 10.0f; at < end - 6.0f && lightsCount < (int)SDL_arraysize(lightsAt); at += 30.0f + SDL_randf() * 8.0f) {
        for (s = 0; s < lightsSegs; s++) {
            const float* g = lightsSeg[s];
            float u, w;

            if (at < g[0] || at > g[2]) {
                continue;
            }
            u = (at - g[0]) / (g[2] - g[0]);
            w = 1.0f - u;
            lightsAt[lightsCount][0] = at;
            lightsAt[lightsCount][1] = w * w * g[1] + 2.0f * w * u * g[4] + u * u * g[3];
            lightsCount++;
            break;
        }
    }
    lightsVaried = true;
}

static void Lights_Bulb(float x, float y, int index) {
    int n = index + 1, hue = n & 1 ? 1 : n % 4 == 2 ? 2 : 0;
    float period = n % 3 == 1 ? 1.4f : n & 1 ? 1.8f : hue == 2 ? 1.1f : 2.0f, lit = 1.0f, on = 1.0f;
    Uint32 color = lightsHue[hue];

    if (Snow_Wanted()) {
        Uint64 now = SDL_GetTicks();

        if (!lightsStart) {
            lightsStart = now;
        }
        lit = 0.5f + 0.5f * SDL_cosf((float)(now % 3600000) / 1000.0f / period * 6.2832f);
        on = SDL_clamp(((float)(now - lightsStart) / 1000.0f - 0.35f - (float)index * 0.03f) / 0.12f, 0.0f, 1.0f);
    }
    Lights_Sprite(x, y + 16.0f, 58.0f, 58.0f, 0.0f, 0.0f, 64.0f, 64.0f, Col_Alpha(color, (0.2f + 0.8f * lit) * 0.85f * on));
    Draw_Round(x - 4.5f, y + 4.0f, 9.0f, 21.0f, 4.5f, Col_Mix(Col_Alpha(Col_Mix(color, COL_BLACK, 0.6f), 1.0f), Col_Alpha(color, 0.4f + 0.6f * lit), on));
    Draw_Round(x - 3.75f, y - 0.5f, 7.5f, 7.0f, 2.2f, 0x222222FFu);
}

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
#define SNOW_SURFACES 3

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

    if (!Season_On() || w < PANEL_R * 3.0f) {
        return;
    }
    Xf_Pick(x, y - 12.0f, w, 24.0f);
    alpha = slideFade * xfA;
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

static void Draw_Lights(void) {
    float keep = slideFade;
    int s, i, j;

    if (!lights || !Season_On() || hubHeat >= 1.0f) {
        return;
    }
    if (!lightsVaried) {
        Lights_Vary();
    }
    slideFade = keep * (1.0f - hubHeat);
    Xf_Pick(COL_LEFT, 0.0f, COL_WIDE, BAR_H);
    for (s = 0; s < lightsSegs; s++) {
        const float* g = lightsSeg[s];
        SDL_Vertex v[4 * 17];
        int idx[18 * 16], ni = 0;
        Uint32 wire = Col_Fade(0x222222FFu);

        for (j = 0; j <= 16; j++) {
            static const float off[4] = {1.6f, 0.8f, -0.8f, -1.6f};
            float u = (float)j / 16.0f, w = 1.0f - u;
            float px = g[0] + (g[2] - g[0]) * u, py = BAR_H + 1.0f + w * w * g[1] + 2.0f * w * u * g[4] + u * u * g[3];
            float slope = (2.0f * w * (g[4] - g[1]) + 2.0f * u * (g[3] - g[4])) / (g[2] - g[0]), len = SDL_sqrtf(1.0f + slope * slope);
            int k;

            for (k = 0; k < 4; k++) {
                SDL_Vertex* q = &v[j * 4 + k];

                q->position.x = Px_X(px + slope / len * off[k]);
                q->position.y = Px_Y(py - off[k] / len);
                q->color.r = (float)(wire >> 24) / 255.0f;
                q->color.g = (float)((wire >> 16) & 255) / 255.0f;
                q->color.b = (float)((wire >> 8) & 255) / 255.0f;
                q->color.a = k == 1 || k == 2 ? (float)(wire & 255) / 255.0f : 0.0f;
                q->tex_coord.x = q->tex_coord.y = 0.0f;
                if (j < 16 && k < 3) {
                    int a = j * 4 + k;

                    idx[ni++] = a;
                    idx[ni++] = a + 4;
                    idx[ni++] = a + 5;
                    idx[ni++] = a;
                    idx[ni++] = a + 5;
                    idx[ni++] = a + 1;
                }
            }
        }
        SDL_RenderGeometry(renderer, NULL, v, 68, idx, ni);
    }
    for (i = 0; i < lightsCount; i++) {
        Lights_Bulb(lightsAt[i][0], BAR_H + 1.0f + lightsAt[i][1], i);
    }
    slideFade = keep;
}

static void Draw_Sheet(float x, float y, float w, float h, Uint32 fill) {
    h += PANEL_R * 2.0f;
    Draw_Shadow(x, y, w, h, PANEL_R, 1.0f);
    Draw_Round(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, PANEL_R + 1.0f, COL_RING);
    Draw_Round(x, y, w, h, PANEL_R, fill);
}

static void Draw_Strip(float x, float y, float w, Uint32 fill) {
    Draw_Round(x, y, w, HEAD_H, PANEL_R, fill);
    Draw_Rect(x, y + HEAD_H - PANEL_R, w, PANEL_R, fill);
    Draw_Rect(x, y + HEAD_H - 1.0f, w, 2.0f, COL_P4);
}

static void Draw_Bar(void) {
    Draw_Shadow(COL_LEFT, -BAR_R, COL_WIDE, BAR_H + BAR_R, BAR_R, 1.0f);
    Draw_Round(COL_LEFT - 1.0f, -BAR_R, COL_WIDE + 2.0f, BAR_H + BAR_R + 1.0f, BAR_R + 1.0f, COL_RING);
    Draw_Round(COL_LEFT, -BAR_R, COL_WIDE, BAR_H + BAR_R, BAR_R, COL_P1);
}

static void Draw_Panel(void) {
    Draw_Sheet(COL_X, PANEL_Y, COL_W, PANEL_END - PANEL_Y, COL_P1);
    Draw_Strip(COL_X, PANEL_Y, COL_W, COL_P2);
    Draw_Snow(0, COL_X, PANEL_Y, COL_W, 1.3f);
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

static void Draw_Label(float x, float width, Uint32 rgba, const char* text) {
    textTrack = TRACK_HEAD;
    Draw_Text(FONT_PANEL, x, Text_Mid(FONT_PANEL, PANEL_Y + HEAD_H * 0.5f), rgba, Text_Fit(FONT_PANEL, Text_Upper(text), width), -1);
    textTrack = 0.0f;
}

static void Draw_Cane(float x, float y, float w, float h) {
    SDL_Rect clip, keep;
    bool had = SDL_RenderClipEnabled(renderer);
    float shift = Snow_Wanted() ? (float)(SDL_GetTicks() % 1000) / 1000.0f * 12.0f : 0.0f, s;

    if (had) {
        SDL_GetRenderClipRect(renderer, &keep);
    }
    Xf_Pick(x, y, w, h);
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
            Cap_Point(&v[i], px[i], py[i], COL_RED, slideFade * xfA);
        }
        SDL_RenderGeometry(renderer, NULL, v, 4, order, 6);
    }
    SDL_SetRenderClipRect(renderer, had ? &keep : NULL);
}

static float Draw_Big(int index, const char* text, bool ready, float done, const char* work, const image_t* icon) {
    float x = SIDE_X, y = PLAY_Y, h = PLAY_H, mid = PLAY_Y + PLAY_H * 0.5f, w, tw, iw = icon && icon->tex ? STEAM_ICON + 12.0f : 0.0f;
    float hot = ready && !work ? heat[index] : 0.0f;

    tw = Caps_Width(FONT_PLAY, text, TRACK_BUTTON);
    w = SDL_max(SIDE_W, tw + iw + 64.0f);
    Button_Set(index, x, y, w, h, ready && !work);
    if (work) {
        done = SDL_clamp(done, 0.0f, 1.0f);
        Draw_Round(x, y, w, h, BUTTON_R, COL_P3);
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
    Draw_Round(x, y, w, h, BUTTON_R, ready ? Col_Mix(COL_WHITE, COL_PURE, hot) : COL_P3);
    if (iw > 0.0f) {
        Draw_Icon(icon, x + (w - tw - iw) * 0.5f, mid - STEAM_ICON * 0.5f, STEAM_ICON, ready ? COL_INK : COL_W70);
    }
    Draw_Caps(FONT_PLAY, x + (w - tw + iw) * 0.5f, mid, ready ? COL_INK : COL_W70, text, TRACK_BUTTON);
    return w;
}

static float Draw_Title(const char* over, const char* title) {
    Draw_Label(IN_X, TEXT_W, COL_WHITE, title);
    if (over) {
        Draw_Text(FONT_BODY, IN_X, Text_Mid(FONT_BODY, BODY_TOP + 34.0f), COL_W70, over, -1);
        return BODY_TOP + 60.0f;
    }
    return BODY_TOP + 26.0f;
}

static const int navNames[NAV_ITEMS] = {TXT_NAV_HOME, TXT_HUB_SERVERS, TXT_HUB_RANKING, TXT_NAV_CLANS, TXT_DEMOS, TXT_NAV_MATCHES, TXT_NAV_COMMANDS};
static const int navTabs[NAV_ITEMS] = {-1, HUB_SERVERS, HUB_RANKING, HUB_CLANS, HUB_DEMOS, HUB_MATCHES, HUB_COMMANDS};
static float pillA = 1.0f;

static bool Nav_Shown(void) {
    return gameFound && !install.active && setup.step == STEP_NONE;
}

static bool Nav_Has(int i) {
    return (navTabs[i] != HUB_MATCHES && navTabs[i] != HUB_RANKING && navTabs[i] != HUB_CLANS) || Club_On();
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

static float Nav_Gap(void) {
    float total = 0.0f, room = CTRL_R - CTRL_W * 7.0f - 16.0f - NAV_X;
    int i, n = 0;

    for (i = 0; i < NAV_ITEMS; i++) {
        if (Nav_Has(i)) {
            total += Caps_Width(FONT_NAV, T(navNames[i]), TRACK_NAV);
            n++;
        }
    }
    if (n < 2) {
        return NAV_GAP;
    }
    return SDL_clamp((room - total) / (float)(n - 1), 10.0f, NAV_GAP);
}

static void Draw_Nav(void) {
    float x = NAV_X, gap = Nav_Gap();
    bool live = Nav_Shown() && !boxOpen;
    int i;

    Buttons_Hide(BTN_NAV_0, BTN_NAV_LAST);
    if (!Nav_Shown()) {
        pillX = -1.0f;
        return;
    }
    for (i = 0; i < NAV_ITEMS; i++) {
        float tw = Caps_Width(FONT_NAV, T(navNames[i]), TRACK_NAV);

        if (!Nav_Has(i)) {
            navW[i] = 0.0f;
            continue;
        }
        navX[i] = x - NAV_PILL;
        navW[i] = tw + NAV_PILL * 2.0f;
        x += tw + gap;
    }
    if (pillX >= 0.0f && pillA > 0.0f) {
        Draw_Rect(pillX + NAV_PILL, BAR_H - 3.0f, pillW - NAV_PILL * 2.0f, 3.0f, Col_Alpha(COL_WHITE, pillA));
    }
    x = NAV_X;
    for (i = 0; i < NAV_ITEMS; i++) {
        const char* text = T(navNames[i]);
        float tw = Caps_Width(FONT_NAV, text, TRACK_NAV);

        if (!Nav_Has(i)) {
            continue;
        }
        Draw_Caps(FONT_NAV, x, TOP_MID, Col_Mix(COL_W70, COL_WHITE, SDL_max(navLit[i], heat[BTN_NAV_0 + i])), text, TRACK_NAV);
        Button_Set(BTN_NAV_0 + i, x - gap * 0.5f, TOP_MID - 18.0f, tw + gap, 36.0f, live);
        x += tw + gap;
    }
}

static void Draw_Top(void) {
    const button_t* b;
    int i;

    Draw_Lights();
    Draw_Bar();
    Draw_Image(&logo, LOGO_X, TOP_MID - LOGO * 0.5f, LOGO, LOGO, 1.0f);
    if (Season_On()) {
        Draw_ImageAt(&hat, LOGO_X + LOGO * (0.04f - HAT_SIZE * 0.5f), TOP_MID - LOGO * (0.55f + HAT_SIZE * 0.5f), LOGO * HAT_SIZE, LOGO * HAT_SIZE, 1.0f, false);
    }
    Draw_Caps(FONT_BRAND, LOGO_X + LOGO + 14.0f, TOP_MID, COL_WHITE, install.active ? "Quake Zero installer" : "Quake Zero", TRACK_CAPS);
    Draw_Nav();

    Button_Set(BTN_DISCORD, CTRL_R - CTRL_W * 5.0f, CTRL_Y, CTRL_W, CTRL_H, true);
    Button_Set(BTN_OPTS, CTRL_R - CTRL_W * 4.0f, CTRL_Y, CTRL_W, CTRL_H, gameFound && !install.active && setup.step == STEP_NONE);
    Button_Set(BTN_LANG, CTRL_R - CTRL_W * 3.0f, CTRL_Y, CTRL_W, CTRL_H, langFlags[lang].tex != NULL);
    Button_Set(BTN_MIN, CTRL_R - CTRL_W * 2.0f, CTRL_Y, CTRL_W, CTRL_H, true);
    Button_Set(BTN_CLOSE, CTRL_R - CTRL_W, CTRL_Y, CTRL_W, CTRL_H, true);
    for (i = BTN_DISCORD; i <= BTN_CLOSE; i++) {
        float lit = (i == BTN_OPTS && optsOpen) || (i == BTN_LANG && langOpen) ? 1.0f : heat[i];

        if (lit <= 0.0f || !buttons[i].visible) {
            continue;
        }
        b = &buttons[i];
        Draw_Round(b->x, b->y, b->w, b->h, ITEM_R, Col_Alpha(COL_HUSH, lit));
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
        Draw_Image(&langFlags[lang], b->x + (b->w - FLAG_SIDE) * 0.5f, b->y + (b->h - FLAG_SIDE) * 0.5f, FLAG_SIDE, FLAG_SIDE, 1.0f);
    }
    Draw_Rect(CTRL_R - CTRL_W * 2.0f, TOP_MID - 8.0f, 1.0f, 16.0f, COL_LINE);
    b = &buttons[BTN_MIN];
    Draw_Rect(b->x + 16.0f, b->y + 18.0f, 12.0f, 1.0f, COL_WHITE);
    b = &buttons[BTN_CLOSE];
    Draw_Spin(&iconSlash, b->x + (b->w - CLOSE_ICON) * 0.5f, b->y + (b->h - CLOSE_ICON) * 0.5f, 0.0f, COL_WHITE);
    Draw_Spin(&iconSlash, b->x + (b->w - CLOSE_ICON) * 0.5f, b->y + (b->h - CLOSE_ICON) * 0.5f, 90.0f, COL_WHITE);
}

static void Draw_Feed(float alpha) {
    char line[96];
    float width = TEXT_W - 20.0f;
    SDL_Rect clip;

    notesTop = BODY_TOP + 20.0f;
    notesLow = Renderer_Shown() ? PLAY_Y - 16.0f : PANEL_END - 16.0f;
    if (alpha <= 0.0f) {
        notesHeight = notesView = 0.0f;
        return;
    }
    SDL_snprintf(line, sizeof(line), T(TXT_WHATS_NEW), latestVersion);
    Draw_Label(IN_X, TEXT_W, Col_Alpha(COL_WHITE, alpha), line);
    notesDry = true;
    notesHeight = Draw_Notes(0.0f, 0.0f, width, 0.0f) - 8.0f;
    notesDry = false;
    notesView = SDL_min(notesHeight, notesLow - notesTop);
    clip.x = (int)(COL_X * uiScale);
    clip.y = (int)(notesTop * uiScale);
    clip.w = (int)((SIDE_X - 24.0f - COL_X) * uiScale);
    clip.h = (int)((notesLow - notesTop) * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    Draw_Notes(IN_X, notesTop - notesScroll, width, alpha);
    SDL_SetRenderClipRect(renderer, NULL);
    if (notesHeight > notesView + 0.5f) {
        thumbH = notesView * notesView / notesHeight;
        thumbY = notesTop + (notesView - thumbH) * SDL_clamp(notesScroll / (notesHeight - notesView), 0.0f, 1.0f);
        Draw_Round(IN_X + TEXT_W - 4.0f, thumbY, 4.0f, thumbH, 2.0f, Col_Alpha(dragMode == 2 ? COL_W70 : COL_DOT, alpha));
    }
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

    Draw_Round(x, y, w, h, 4.0f, COL_P4);
    if (shot) {
        Draw_RoundImage(&shot->mini, x, y, w, h, 4.0f, Col_Gray(1.0f, shot->heat));
    } else if (fallback && !Shot_Pending(map)) {
        Draw_RoundImage(&fallback->mini, x, y, w, h, 4.0f, Col_Gray(1.0f, fallback->heat));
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
        Draw_Text(thin, right - rw, Text_Mid(thin, mid), COL_W70, rest, -1);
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

static void Side_Row(const listed_t* l, float x, float y, float w, float hot) {
    const server_t* s = &l->s;
    char line[64], head[sizeof(s->name)];
    float tx = x + 12.0f + SIDE_THUMB_W + 14.0f, bw = SDL_max(Draw_Count(0.0f, 0.0f, s, false, true), 52.0f);
    float room = x + w - 14.0f - bw - 16.0f - tx, seal = l->club ? SEAL_ICON + 6.0f : 0.0f, block, top, at;
    const char *rest, *last;

    textTrack = 0.88f;
    rest = Text_Split(FONT_SV_SIDE, s->name, room, head, sizeof(head));
    block = SIDE_LINE * (rest ? 2.0f : 1.0f) + 19.0f;
    top = y + (SIDE_ROW_H - block) * 0.5f;
    Draw_Round(x, y, w, SIDE_ROW_H, BUTTON_R, Col_Mix(COL_P3, COL_P4, hot));
    Draw_Thumb(s->map, x + 12.0f, y + (SIDE_ROW_H - SIDE_THUMB_H) * 0.5f, SIDE_THUMB_W, SIDE_THUMB_H);
    if (rest) {
        Draw_Text(FONT_SV_SIDE, tx, Text_Mid(FONT_SV_SIDE, top + SIDE_LINE * 0.5f), COL_WHITE, Text_Fit(FONT_SV_SIDE, head, room), -1);
    }
    at = top + SIDE_LINE * (rest ? 1.5f : 0.5f);
    last = Text_Fit(FONT_SV_SIDE, rest ? rest : s->name, room - seal);
    Draw_Text(FONT_SV_SIDE, tx, Text_Mid(FONT_SV_SIDE, at), COL_WHITE, last, -1);
    if (l->club) {
        Draw_Seal(tx + Text_Width(FONT_SV_SIDE, last, -1) + 6.0f, at, SEAL_ICON);
    }
    textTrack = 0.0f;
    SDL_snprintf(line, sizeof(line), "%s - %s", s->mode, Map_Title(s->map));
    Draw_CapsFit(FONT_SV_META, tx, top + block - 9.0f, COL_W70, line, 1.2f, room);
    Draw_Count(x + w - 14.0f, top + SIDE_LINE * 0.5f, s, true, true);
    Draw_Fill(x + w - 14.0f - bw, top + block - 11.0f, bw, s);
}

static void Draw_SideHead(void) {
    float mid = PANEL_Y + HEAD_H * 0.5f, x = SIDE_X, w = SIDE_W, sw = Text_Width(FONT_BODY, T(TXT_SEE_ALL), -1), hot = heat[BTN_SERVERS];
    Uint32 link = Col_Mix(COL_W70, COL_WHITE, hot);

    Draw_Label(x, w - sw - MORE_ICON - 24.0f, COL_WHITE, T(TXT_SERVERS_SIDE));
    if (!srvCount) {
        return;
    }
    Button_Set(BTN_SERVERS, x + w - sw - MORE_ICON - 12.0f, mid - 16.0f, sw + MORE_ICON + 12.0f, 32.0f, true);
    Draw_Text(FONT_BODY, x + w - sw - MORE_ICON - 4.0f, Text_Mid(FONT_BODY, mid), link, T(TXT_SEE_ALL), -1);
    Draw_Spin(&iconMore, x + w - MORE_ICON + 2.0f * hot, mid - MORE_ICON * 0.5f, 90.0f, link);
}

static int Fav_Find(const char* addr);
static bool Srv_Pass(const listed_t* l);

static void Side_Pick(void) {
    int i, pass;

    sideCount = 0;
    for (pass = 0; pass < 4; pass++) {
        for (i = 0; i < srvCount && sideCount < SIDE_ROWS; i++) {
            if (Srv_Pass(&srvList[i]) && (Fav_Find(srvList[i].s.addr) >= 0) == (pass < 2) && (srvList[i].s.players > 0) == (pass % 2 == 0)) {
                sidePick[sideCount++] = i;
            }
        }
    }
}

static void Draw_SideServers(float y) {
    float x = SIDE_X, w = SIDE_W;
    int i, n;

    World_Want(300000);
    Srv_Build();
    Ping_Want(300000);
    Side_Pick();
    n = (int)((PLAY_Y - 52.0f - y + SIDE_GAP) / (SIDE_ROW_H + SIDE_GAP));
    n = SDL_min(n, sideCount);
    if (n > 0 && !waveServers) {
        waveServers = true;
        waveSide.at = Anim_Now();
    }
    waveSide.top = y;
    waveNow = &waveSide;
    for (i = 0; i < n; i++) {
        float ry = y + (float)i * (SIDE_ROW_H + SIDE_GAP);

        Button_Set(BTN_SIDE_0 + i, x, ry, w, SIDE_ROW_H, true);
        Side_Row(&srvList[sidePick[i]], x, ry, w, heat[BTN_SIDE_0 + i]);
    }
    waveNow = NULL;
}

static void Draw_Status(void);

static void Draw_Renderer(void) {
    static const char* const names[2] = {"Vulkan", "OpenGL"};
    float seg[2], w, x, y = PLAY_Y + (PLAY_H - BOX_BTN_H) * 0.5f, h = BOX_BTN_H - 8.0f;
    bool missing = SDL_GetAtomicInt(&vulkanState) == VULKAN_MISSING, vulkan = Renderer_Vulkan();
    int i;

    Button_Set(BTN_REND_0, 0.0f, 0.0f, 0.0f, 0.0f, false);
    Button_Set(BTN_REND_1, 0.0f, 0.0f, 0.0f, 0.0f, false);
    if (!Renderer_Shown()) {
        return;
    }
    for (i = 0; i < 2; i++) {
        seg[i] = Caps_Width(FONT_BOXBTN, names[i], TRACK_BUTTON) + 36.0f;
    }
    w = seg[0] + seg[1] + 8.0f;
    x = SIDE_X - 16.0f - w;
    Draw_Round(x, y, w, BOX_BTN_H, BUTTON_R, COL_P3);
    x += 4.0f;
    for (i = 0; i < 2; i++) {
        bool on = (i == 0) == vulkan, ready = !on && (i == 1 || !missing);
        float hot = ready ? heat[BTN_REND_0 + i] : 0.0f;

        Button_Set(BTN_REND_0 + i, x, y + 4.0f, seg[i], h, ready);
        if (on) {
            Draw_Round(x, y + 4.0f, seg[i], h, ITEM_R, COL_WHITE);
        } else if (hot > 0.0f) {
            Draw_Round(x, y + 4.0f, seg[i], h, ITEM_R, Col_Alpha(COL_P4, hot));
        }
        Draw_Caps(FONT_BOXBTN, x + 18.0f, y + BOX_BTN_H * 0.5f, on ? COL_INK : i == 0 && missing ? COL_W40 : Col_Mix(COL_W70, COL_WHITE, hot),
                  names[i], TRACK_BUTTON);
        x += seg[i];
    }
}

static void Draw_Card(void) {
    char work[64];
    float x = SIDE_X, row = BODY_TOP + 32.0f;
    bool busy = Update_Busy(), ready = Play_Ready(), steam = steamMissing && !busy;

    if (gameFound) {
        Draw_SideHead();
    }

    if (busy) {
        if (SDL_GetAtomicInt(&jobPhase) == PHASE_DOWNLOAD) {
            SDL_snprintf(work, sizeof(work), T(TXT_DOWNLOADING), (int)(Job_Done() * 100.0f));
        } else {
            SDL_strlcpy(work, T(TXT_INSTALLING), sizeof(work));
        }
    }

    if (!busy) {
        if (install.fail != FAIL_NONE) {
            Draw_Row(x, row, COL_MAL, COL_WHITE, T(TXT_FAIL_FOLDER + install.fail - 1), SIDE_W);
            row += 36.0f;
        }
        if (gameFound && vulkanFound && SDL_GetAtomicInt(&vulkanState) == VULKAN_MISSING) {
            Draw_Round(x, row - 4.0f, 8.0f, 8.0f, 4.0f, COL_DOT);
            row = Draw_Para(FONT_TEXT, x + 18.0f, row - 12.0f, SIDE_W - 18.0f, 24.0f, COL_W70, T(TXT_NO_VULKAN)) + 24.0f;
        }
        if (License_No()) {
            Draw_Round(x, row - 4.0f, 8.0f, 8.0f, 4.0f, COL_MAL);
            row = Draw_Para(FONT_TEXT, x + 18.0f, row - 12.0f, SIDE_W - 18.0f, 24.0f, COL_WHITE, T(TXT_NO_LICENSE)) + 24.0f;
        }
    }
    if (serversLoaded && gameFound) {
        Draw_SideServers(row - 18.0f);
    } else if (gameFound) {
        Draw_Text(FONT_SMALL, x, Text_Mid(FONT_SMALL, row), COL_W70, Text_Fit(FONT_SMALL, T(serversFailed ? TXT_SERVERS_FAILED : TXT_SERVERS_LOADING), SIDE_W), -1);
    }

    Draw_Status();
    Draw_Renderer();
    if (steamLaunch && !busy) {
        Draw_Big(BTN_PLAY, T(TXT_PLAY_STEAM), ready, steamMissing ? 0.35f : 0.8f, T(TXT_STEAM_OPENING), NULL);
        return;
    }
    if (License_No() && !busy) {
        Draw_Big(BTN_PLAY, T(TXT_LICENSE_BUY), ready, 0.0f, NULL, &iconSteam);
        return;
    }
    Draw_Big(BTN_PLAY, T(steam ? TXT_PLAY_STEAM : TXT_PLAY), ready, busy ? Job_Done() : 0.0f, busy ? work : NULL, steam ? &iconSteam : NULL);
}

static void Draw_Status(void) {
    char line[96];
    int state = SDL_GetAtomicInt(&checkState);
    float x = SIDE_X, mid = PLAY_Y - 26.0f;

    Button_Set(BTN_UPDATE, 0.0f, 0.0f, 0.0f, 0.0f, false);
    Button_Set(BTN_CRASH, 0.0f, 0.0f, 0.0f, 0.0f, false);
    if (!gameFound || install.active || setup.step != STEP_NONE || Update_Busy() || steamLaunch) {
        return;
    }
    if (crashAt && !Game_Open()) {
        float tw = Text_Width(FONT_BODY, T(TXT_CRASH_NOTICE), -1), w = tw + Text_Width(FONT_SMALLB, T(TXT_CRASH_REPORT), -1) + 42.0f;

        Button_Set(BTN_CRASH, x, mid - 15.0f, w, 30.0f, true);
        Draw_Round(x, mid - 15.0f, w, 30.0f, ITEM_R, Col_Mix(COL_P3, COL_P4, heat[BTN_CRASH]));
        Draw_Text(FONT_BODY, x + 14.0f, Text_Mid(FONT_BODY, mid), COL_W85, T(TXT_CRASH_NOTICE), -1);
        Draw_Text(FONT_SMALLB, x + 28.0f + tw, Text_Mid(FONT_SMALLB, mid), COL_WHITE, T(TXT_CRASH_REPORT), -1);
        return;
    }
    if (state == CHECK_DONE && updateAvailable && Game_Open()) {
        SDL_snprintf(line, sizeof(line), T(SDL_strstr(latestVersion, "-preview-") ? TXT_UPDATE_ON_CLOSE_BETA : TXT_UPDATE_ON_CLOSE),
                     latestVersion);
        Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, mid), COL_W70, line, -1);
        return;
    }
    if (state == CHECK_DONE && updateAvailable) {
        float w;

        SDL_snprintf(line, sizeof(line), T(SDL_strstr(latestVersion, "-preview-") ? TXT_PATCH_OUT_BETA : TXT_PATCH_OUT), latestVersion);
        w = Text_Width(FONT_BODY, line, -1) + 28.0f;
        Button_Set(BTN_UPDATE, x, mid - 15.0f, w, 30.0f, true);
        Draw_Round(x, mid - 15.0f, w, 30.0f, ITEM_R, Col_Mix(COL_P3, COL_P4, heat[BTN_UPDATE]));
        Draw_Text(FONT_BODY, x + 14.0f, Text_Mid(FONT_BODY, mid), COL_WHITE, line, -1);
        return;
    }
    Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, mid), COL_W70, T(state == CHECK_RUNNING ? TXT_CHECKING : state == CHECK_FAILED ? TXT_CHECK_FAILED : TXT_UPTODATE), -1);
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
}

static void Draw_Check(int index, float x, float y, float w, bool on, const char* label, const char* detail) {
    Button_Set(index, x, y, w, 44.0f, true);
    if (heat[index] > 0.0f) {
        Draw_Round(x, y, w, 44.0f, ROW_R, Col_Alpha(COL_P3, heat[index]));
    }
    if (on) {
        Draw_Round(x + 12.0f, y + 11.0f, 22.0f, 22.0f, 6.0f, COL_WHITE);
        Draw_Spin(&iconCheck, x + 15.0f, y + 14.0f, 0.0f, COL_INK);
    } else {
        Draw_Round(x + 12.0f, y + 11.0f, 22.0f, 22.0f, 6.0f, COL_P1);
        Draw_RoundLine(x + 12.0f, y + 11.0f, 22.0f, 22.0f, 6.0f, COL_W40);
    }
    Draw_Text(FONT_HEAD, x + 48.0f, Text_Mid(FONT_HEAD, y + 22.0f), COL_WHITE, label, -1);
    Draw_Text(FONT_TEXT, x + 62.0f + Text_Width(FONT_HEAD, label, -1), Text_Mid(FONT_TEXT, y + 22.0f), COL_W70, detail, -1);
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
    SDL_Rect clip;

    if (stepHeat >= 1.0f || !stepDir) {
        return;
    }
    slideX = x;
    slideFade = fade;
    clip.x = (int)(COL_X * uiScale);
    clip.y = (int)(PANEL_Y * uiScale);
    clip.w = (int)(COL_W * uiScale);
    clip.h = (int)((UI_H - PANEL_Y) * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    slideClip = true;
}

static void Slide_End(void) {
    if (slideClip) {
        SDL_SetRenderClipRect(renderer, NULL);
        slideClip = false;
    }
    slideX = 0.0f;
    slideFade = 1.0f;
}

static int Step_Index(int step) {
    return step == STEP_NONE ? 0 : step == STEP_FILES ? 1 : step == STEP_PREFS ? 3 : 2;
}

static void Draw_StepMark(float x, float y, float size, int number, int at) {
    char num[4];
    float r = size * 0.5f;

    if (number == at) {
        Draw_Round(x, y, size, size, r, COL_WHITE);
    } else {
        Draw_Round(x, y, size, size, r, COL_P1);
        Draw_RoundLine(x, y, size, size, r, number < at ? COL_WHITE : COL_W40);
    }
    if (number < at) {
        Draw_Spin(&iconCheck, x + r - CHECK_ICON * 0.5f, y + r - CHECK_ICON * 0.5f, 0.0f, COL_WHITE);
        return;
    }
    SDL_snprintf(num, sizeof(num), "%d", number + 1);
    Draw_Text(FONT_HEAD, x + (size - Text_Width(FONT_HEAD, num, -1)) * 0.5f, Text_Mid(FONT_HEAD, y + r), number == at ? COL_INK : COL_W85, num, -1);
}

static void Draw_Guide(float x, float y, float w, int active) {
    int i;

    for (i = 0; i < GUIDE_STEPS; i++, y += GUIDE_ROW) {
        Draw_StepMark(x, y + 4.0f, 28.0f, i, active);
        Draw_Text(FONT_HEAD, x + 44.0f, Text_Mid(FONT_HEAD, y + 9.0f), COL_WHITE, T(TXT_GUIDE_GET + i * 2), -1);
        Draw_Text(FONT_BODY, x + 44.0f, Text_Mid(FONT_BODY, y + 32.0f), COL_W70, Text_Fit(FONT_BODY, T(TXT_GUIDE_GET_DETAIL + i * 2), w - 44.0f), -1);
    }
}

static void Draw_PakExample(float x, float bottom, float w) {
    float y = bottom - PAK_BOX_H;

    Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, y + 10.0f), COL_W70, T(TXT_PAK_EXAMPLE), -1);
    y += 28.0f;
    Draw_Round(x, y, w, 76.0f, ROW_R, COL_P3);
    Draw_Path(x + 14.0f, y + 12.0f, w - 28.0f, COL_W70, PAK_EXAMPLE);
    Draw_Round(x + 16.0f, y + 44.0f, 14.0f, 18.0f, 3.0f, COL_W85);
    Draw_Text(FONT_HEAD, x + 40.0f, Text_Mid(FONT_HEAD, y + 53.0f), COL_WHITE, "pak00.pk3", -1);
    Draw_Para(FONT_BODY, x, y + 88.0f, w, 25.0f, COL_W70, T(TXT_PAK_STEAM));
}

static float Second_Width(const char* text) {
    return Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 48.0f;
}

static void Draw_Second(int index, float x, float y, float h, const char* text, bool ready) {
    float w = Second_Width(text), hot = ready ? heat[index] : 0.0f;

    Button_Set(index, x, y, w, h, ready);
    Draw_Round(x, y, w, h, BUTTON_R, Col_Mix(COL_P3, COL_P4, hot));
    Draw_Caps(FONT_BOXBTN, x + 24.0f, y + h * 0.5f, ready ? Col_Mix(COL_W85, COL_WHITE, hot) : COL_W40, text, TRACK_BUTTON);
}

static float Draw_PathRow(int index, float x, float y, float w, const char* path, const char* button, bool ready) {
    float bw = Second_Width(button), fw = w - bw - 10.0f;

    Draw_Round(x, y, fw, FIELD_H, ROW_R, COL_P2);
    Draw_Path(x + 14.0f, Text_Mid(FONT_BODY, y + FIELD_H * 0.5f), fw - 28.0f, COL_WHITE, path);
    Draw_Second(index, x + w - bw, y, FIELD_H, button, ready);
    return y + FIELD_H;
}

static bool Setup_Body(int step, bool scanning, const char** next, const char** alt, const char** note) {
    char line[256], size[32];
    float x = IN_X, w = TEXT_W, y;
    int i;

    *next = *alt = *note = NULL;
    y = Draw_Title(NULL, T(TXT_TITLE_FILES + step - 1));
    if (scanning) {
        Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_SCANNING));
        return false;
    }
    switch (step) {
        case STEP_FILES:
            if (setup.found) {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_FILES_FOUND));
                y = Draw_PathRow(BTN_ALT, x, y + 12.0f, w, setup.pak, T(TXT_CHOOSE_OTHER), SDL_GetAtomicInt(&jobRun) != RUN_BUSY);
                *note = T(setup.canLink ? TXT_FILES_SAFE : TXT_PAK_COPY);
                *next = T(TXT_NEXT);
            } else {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_FILES_MISSING));
                y = Draw_Para(FONT_TEXT, x, y + 12.0f, w, 28.0f, COL_W70, T(TXT_FILES_HOW));
                Draw_PakExample(SIDE_X, BODY_TOP + 30.0f + PAK_BOX_H, SIDE_W);
                *next = T(TXT_FIND_PAK);
                *alt = T(TXT_SEARCH_AGAIN);
            }
            if (setup.wrongFile) {
                *note = T(TXT_WRONG_FILE);
            }
            if (setup.failed) {
                *note = T(TXT_PAK_FAILED);
            }
            break;
        case STEP_SETTINGS:
            if (!setup.count[KIND_CONFIG] && !setup.count[KIND_HUD]) {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_NO_SETTINGS));
                *next = T(TXT_NEXT);
                break;
            }
            y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_SETTINGS_INTRO)) + 12.0f;
            for (i = KIND_CONFIG; i <= KIND_HUD; i++) {
                if (setup.count[i]) {
                    SDL_snprintf(line, sizeof(line), T(setup.count[i] == 1 ? TXT_FILE_ONE : TXT_FILE_MANY), setup.count[i]);
                    Draw_Check(BTN_OPT_A + i, x - 12.0f, y, w + 24.0f, setup.want[i], T(i == KIND_CONFIG ? TXT_CONFIG : TXT_HUD), line);
                    y += 48.0f;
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
            y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_PREFS_INTRO)) + 12.0f;
#ifdef _WIN32
            {
                float half = (w + 24.0f) * 0.5f;

                Draw_Check(BTN_OPT_A, x - 12.0f, y, half - 6.0f, prefShortcut, T(TXT_SHORTCUT), "");
                Draw_Check(BTN_OPT_D, x - 6.0f + half, y, half - 6.0f, prefDemos, T(TXT_DEMOS_OPEN), "");
                Draw_Check(BTN_OPT_B, x - 12.0f, y + 48.0f, half - 6.0f, prefStartup, T(TXT_STARTUP), "");
                Draw_Check(BTN_OPT_C, x - 6.0f + half, y + 48.0f, half - 6.0f, prefBeta, T(TXT_BETA), "");
                y += 96.0f;
            }
#else
            Draw_Check(BTN_OPT_A, x - 12.0f, y, w + 24.0f, prefShortcut, T(TXT_SHORTCUT), "");
            Draw_Check(BTN_OPT_B, x - 12.0f, y + 48.0f, w + 24.0f, prefStartup, T(TXT_STARTUP), "");
            Draw_Check(BTN_OPT_C, x - 12.0f, y + 96.0f, w + 24.0f, prefBeta, T(TXT_BETA), "");
            y += 144.0f;
#endif
            *next = T(TXT_FINISH);
            break;
        default:
            if (setup.count[KIND_DEMOS]) {
                Size_Text(setup.bytes[KIND_DEMOS], size, sizeof(size));
                SDL_snprintf(line, sizeof(line), T(setup.count[KIND_DEMOS] == 1 ? TXT_DEMO_ONE : TXT_DEMO_MANY), setup.count[KIND_DEMOS], size);
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, line);
            } else {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_NO_DEMOS));
            }
            if (setup.user[0]) {
                Draw_Check(BTN_OPT_A, x - 12.0f, y + 12.0f, w + 24.0f, setup.share, T(TXT_SHARE), "");
                y += 60.0f;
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
        Draw_Para(FONT_BODY, IN_X, setupBodyEnd + 18.0f, TEXT_W, 25.0f, setup.failed || setup.wrongFile ? COL_WHITE : COL_W70, note);
    }
}

static void Draw_Setup(void) {
    char work[64];
    int run = SDL_GetAtomicInt(&jobRun);
    bool scanning = run == RUN_BUSY && jobKind == JOB_SCAN;
    bool working = run == RUN_BUSY && !scanning;
    float gap = (SIDE_W - MARK_HEAD * GUIDE_STEPS) / (GUIDE_STEPS - 1), by = PANEL_Y + (HEAD_H - MARK_HEAD) * 0.5f;
    float ease = Step_Ease(), fade = SDL_min(1.0f, stepHeat * 5.0f);
    int at = Step_Index(setup.step), from = Step_Index(stepFrom);
    const char* next;
    const char* alt;
    const char* note;
    int i;

    Buttons_Hide(BTN_PLAY, BTN_OPT_D);
    for (i = 0; i < GUIDE_STEPS; i++) {
        float bx = SIDE_X + (MARK_HEAD + gap) * (float)i;

        if (i < GUIDE_STEPS - 1) {
            float lx = bx + MARK_HEAD + 8.0f, lw = gap - 16.0f, fill = i < at ? 1.0f : 0.0f;

            if (stepHeat < 1.0f && stepDir && from != at && i == (stepDir > 0 ? at - 1 : at)) {
                fill = stepDir > 0 ? ease : 1.0f - ease;
            }
            Draw_Rect(lx, by + MARK_HEAD * 0.5f - 1.0f, lw, 2.0f, COL_DOT);
            if (fill > 0.0f) {
                Draw_Rect(lx, by + MARK_HEAD * 0.5f - 1.0f, lw * fill, 2.0f, COL_WHITE);
            }
        }
        Draw_StepMark(bx, by, MARK_HEAD, i, at);
    }
    if (stepHeat < 1.0f && fade < 1.0f && stepDir && stepFrom != STEP_NONE && stepFrom != setup.step) {
        button_t keep[BTN_COUNT];

        SDL_memcpy(keep, buttons, sizeof(keep));
        Slide_Begin(-(float)stepDir * 100.0f * ease, 1.0f - fade);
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
        Draw_Big(BTN_NEXT, next, false, Job_Done(), work, NULL);
        Buttons_Hide(BTN_NEXT, BTN_OPT_D);
        return;
    }
    Setup_Note(note);
    Slide_End();
    Draw_Big(BTN_NEXT, next, true, 0.0f, NULL, NULL);
    if (alt) {
        Draw_Second(BTN_ALT, SIDE_X - 12.0f - Second_Width(alt), PLAY_Y, PLAY_H, alt, true);
    }
    if (setup.step > STEP_FILES) {
        Draw_Second(BTN_BACK, IN_X, PLAY_Y, PLAY_H, T(TXT_BACK), true);
    }
}

static void Draw_Install(void) {
    char line[128];
    float x = IN_X, w = TEXT_W, y;
    bool busy = SDL_GetAtomicInt(&jobRun) == RUN_BUSY || install.done;
    const char* note;

    Buttons_Hide(BTN_PLAY, BTN_OPT_D);
    note = install.fail != FAIL_NONE ? T(TXT_FAIL_FOLDER + install.fail - 1) : install.adopt ? T(TXT_ADOPT) : Local_Fresh() ? T(TXT_FROM_FILE) : NULL;
    y = Draw_Title(NULL, T(TXT_INSTALL_TITLE));
    if (!install.adopt) {
        Draw_Guide(SIDE_X, BODY_TOP + 30.0f, SIDE_W, 0);
    }
    y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_INSTALL_WHERE));
    y = Draw_PathRow(BTN_ALT, x, y + 12.0f, w, install.dir, T(TXT_CHANGE_FOLDER), !busy);
    if (busy) {
        float done = install.done ? 1.0f : Job_Done();

        if (!install.done && SDL_GetAtomicInt(&jobPhase) == PHASE_DOWNLOAD) {
            SDL_snprintf(line, sizeof(line), T(TXT_DOWNLOADING), (int)(done * 100.0f));
        } else {
            SDL_strlcpy(line, T(TXT_INSTALLING), sizeof(line));
        }
        Draw_Big(BTN_NEXT, T(TXT_INSTALL), false, done, line, NULL);
        return;
    }
    if (note) {
        Draw_Para(FONT_BODY, x, y + 18.0f, w, 25.0f, install.fail != FAIL_NONE ? COL_WHITE : COL_W70, note);
    }
    Draw_Big(BTN_NEXT, T(TXT_INSTALL), true, 0.0f, NULL, NULL);
}

static void Draw_Options(void) {
    static const int labels[OPTS_ROWS] = {TXT_OPEN_FOLDER, TXT_RUN_SETUP, TXT_REPAIR, TXT_CHECK_NOW, TXT_OPT_COMMANDS, TXT_REPORT_MENU, TXT_BETA, TXT_AUTO_UPDATE, TXT_STARTUP, TXT_TRAY_GAME,
#ifdef _WIN32
                                          TXT_DEMOS_OPEN, TXT_QL_NAME
#endif
    };
    float open = optsHeat * optsHeat * (3.0f - 2.0f * optsHeat);
    float drop = (open - 1.0f) * 6.0f;
    bool armed;
    int i;

    if (!optsOpen || (setupArmed && SDL_GetTicks() - setupArmed > 4000)) {
        setupArmed = 0;
    }
    armed = setupArmed != 0;
    for (i = 0; i < OPTS_ROWS; i++) {
        float y = OPTS_Y + MENU_PAD + OPTS_ROW * (float)i + (i >= OPTS_ACTIONS ? OPTS_GAP : 0.0f);

        Button_Set(BTN_MENU_0 + i, OPTS_X + MENU_PAD, y, OPTS_W - MENU_PAD * 2.0f, OPTS_ROW, optsOpen);
    }
    if (open <= 0.0f) {
        return;
    }
    Draw_Shadow(OPTS_X, OPTS_Y + drop, OPTS_W, OPTS_H, BUTTON_R, open);
    Draw_Round(OPTS_X - 1.0f, OPTS_Y + drop - 1.0f, OPTS_W + 2.0f, OPTS_H + 2.0f, BUTTON_R + 1.0f, Col_Alpha(COL_RING, open));
    Draw_Round(OPTS_X, OPTS_Y + drop, OPTS_W, OPTS_H, BUTTON_R, Col_Alpha(COL_P3, open));
    Draw_Rect(OPTS_X + MENU_PAD + 10.0f, OPTS_Y + drop + MENU_PAD + OPTS_ROW * (float)OPTS_ACTIONS + OPTS_GAP * 0.5f, OPTS_W - MENU_PAD * 2.0f - 20.0f, 1.0f,
              Col_Alpha(COL_LINE, open));
    for (i = 0; i < OPTS_ROWS; i++) {
        const button_t* b = &buttons[BTN_MENU_0 + i];
        float mid = b->y + drop + b->h * 0.5f, hot = heat[BTN_MENU_0 + i];
        bool on = i == 6 ? betaChannel : i == 7 ? autoUpdateOn : i == 8 ? startupOn : i == 9 ? trayOnGame : i == 10 ? demosOn : i == 11 ? qlNameOn : false;

        if (hot > 0.0f) {
            Draw_Round(b->x, b->y + drop, b->w, b->h, ITEM_R, Col_Alpha(COL_P4, open * hot));
        }
        Draw_Text(FONT_TEXT, b->x + 14.0f, Text_Mid(FONT_TEXT, mid), Col_Alpha(on || (armed && i == 1) ? COL_WHITE : Col_Mix(COL_W70, COL_WHITE, hot), open),
                  T(armed && i == 1 ? TXT_SETUP_CONFIRM : labels[i]), -1);
        if (i >= OPTS_ACTIONS) {
            float sw = 30.0f, sh = 18.0f, sx = b->x + b->w - 14.0f - sw, sy = mid - sh * 0.5f;

            Draw_Round(sx, sy, sw, sh, sh * 0.5f, Col_Alpha(on ? COL_WHITE : COL_P4, open));
            Draw_Round(on ? sx + sw - sh + 3.0f : sx + 3.0f, sy + 3.0f, sh - 6.0f, sh - 6.0f, (sh - 6.0f) * 0.5f, Col_Alpha(on ? COL_INK : COL_W70, open));
        }
    }
}

static void Draw_Languages(void) {
    float open = langHeat * langHeat * (3.0f - 2.0f * langHeat);
    float drop = (open - 1.0f) * 6.0f;
    int i;

    for (i = 0; i < LANG_COUNT; i++) {
        Button_Set(BTN_LANG_0 + i, LANG_X + MENU_PAD, OPTS_Y + MENU_PAD + OPTS_ROW * (float)i, LANG_W - MENU_PAD * 2.0f, OPTS_ROW, langOpen);
    }
    if (open <= 0.0f) {
        return;
    }
    Draw_Shadow(LANG_X, OPTS_Y + drop, LANG_W, LANG_H, BUTTON_R, open);
    Draw_Round(LANG_X - 1.0f, OPTS_Y + drop - 1.0f, LANG_W + 2.0f, LANG_H + 2.0f, BUTTON_R + 1.0f, Col_Alpha(COL_RING, open));
    Draw_Round(LANG_X, OPTS_Y + drop, LANG_W, LANG_H, BUTTON_R, Col_Alpha(COL_P3, open));
    for (i = 0; i < LANG_COUNT; i++) {
        const button_t* b = &buttons[BTN_LANG_0 + i];
        float mid = b->y + drop + b->h * 0.5f, hot = heat[BTN_LANG_0 + i];

        if (hot > 0.0f) {
            Draw_Round(b->x, b->y + drop, b->w, b->h, ITEM_R, Col_Alpha(COL_P4, open * hot));
        }
        Draw_Image(&langFlags[i], b->x + 12.0f, mid - FLAG_SIDE * 0.5f, FLAG_SIDE, FLAG_SIDE, open);
        Draw_Text(FONT_TEXT, b->x + 22.0f + FLAG_SIDE, Text_Mid(FONT_TEXT, mid), Col_Alpha(i == lang ? COL_WHITE : Col_Mix(COL_W70, COL_WHITE, hot), open),
                  textsLang[i][TXT_LANG_NAME], -1);
        if (i == lang) {
            Draw_Spin(&iconCheck, b->x + b->w - 14.0f - CHECK_ICON, mid - CHECK_ICON * 0.5f, 0.0f, Col_Alpha(COL_WHITE, open));
        }
    }
}

static float Button_Width(const char* text) {
    return Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 40.0f;
}

static float Draw_Button(int index, float x, float y, const char* text, bool primary, bool ready) {
    float w = Button_Width(text), hot = ready ? heat[index] : 0.0f;
    Uint32 fill = primary ? (ready ? Col_Mix(COL_WHITE, COL_PURE, hot) : COL_P3) : Col_Mix(COL_P3, COL_P4, hot);

    Button_Set(index, x, y, w, BOX_BTN_H, ready);
    Draw_Round(x, y, w, BOX_BTN_H, BUTTON_R, fill);
    Draw_Caps(FONT_BOXBTN, x + 20.0f, y + BOX_BTN_H * 0.5f, primary && ready ? COL_INK : COL_W85, text, TRACK_BUTTON);
    return w;
}

static Uint32 Col_Hue(const char* name) {
    float c = (1.0f - SDL_fabsf(2.0f * 0.22f - 1.0f)) * 0.32f, m = 0.22f - c * 0.5f, h, x, r, g, b;
    unsigned hue = 0;
    int k;

    for (; *name; name++) {
        hue = (hue * 31u + (unsigned char)*name) % 360u;
    }
    h = (float)hue / 60.0f;
    x = c * (1.0f - SDL_fabsf(SDL_fmodf(h, 2.0f) - 1.0f));
    k = (int)h;
    r = k == 0 || k == 5 ? c : k == 1 || k == 4 ? x : 0.0f;
    g = k == 1 || k == 2 ? c : k == 0 || k == 3 ? x : 0.0f;
    b = k == 3 || k == 4 ? c : k == 2 || k == 5 ? x : 0.0f;
    return ((Uint32)((r + m) * 255.0f + 0.5f) << 24) | ((Uint32)((g + m) * 255.0f + 0.5f) << 16) | ((Uint32)((b + m) * 255.0f + 0.5f) << 8) | 0xFFu;
}

static float Player_Badges(const player_t* pl, float x, float mid) {
    char key[sizeof(pics[0].key)], initial[2] = {'?', '\0'};
    const pic_t* pic;
    const char* c;

    SDL_snprintf(key, sizeof(key), "a:%s", pl->avatar);
    pic = pl->avatar[0] ? Pic_Find(key) : NULL;
    if (pic && pic->img.tex) {
        Draw_RoundImage(&pic->img, x, mid - 12.0f, 24.0f, 24.0f, 6.0f, Col_Gray(1.0f, pic->heat));
    } else {
        for (c = pl->name; *c; c++) {
            if (SDL_isalnum((unsigned char)*c)) {
                initial[0] = (char)SDL_toupper((unsigned char)*c);
                break;
            }
        }
        Draw_Round(x, mid - 12.0f, 24.0f, 24.0f, 6.0f, Col_Hue(pl->name));
        Draw_Text(FONT_TINY, x + (24.0f - Text_Width(FONT_TINY, initial, -1)) * 0.5f, Text_Mid(FONT_TINY, mid), Col_Alpha(COL_WHITE, 0.7f), initial, -1);
    }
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
        SDL_snprintf(key, sizeof(key), "c:%s", pl->clanPic[0] ? pl->clanPic : CLAN_DEFAULT);
        pic = Pic_Find(key);
        Draw_Round(x, mid - 7.0f, 28.0f, 14.0f, 4.0f, COL_P3);
        if (pic && pic->img.tex) {
            Draw_RoundImage(&pic->img, x, mid - 7.0f, 28.0f, 14.0f, 4.0f, Col_Gray(1.0f, pic->heat));
        } else if (pic && pic->done) {
            const char* tag = Text_Fit(FONT_TINY, Text_Upper(pl->clanTag), 24.0f);

            Draw_Text(FONT_TINY, x + (28.0f - Text_Width(FONT_TINY, tag, -1)) * 0.5f, Text_Mid(FONT_TINY, mid), COL_W85, tag, -1);
        }
        x += 36.0f;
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
            bool can = pl->steamId[0] && boxOpen && bottom > top && Club_On();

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

static void Box_Addr(float right, float mid) {
    float h = 30.0f, w, x, hot;
    Uint32 ink, back;

    if (!Fr_Addr(boxServer.addr)) {
        Button_Set(BTN_BOX_ADDR, 0.0f, 0.0f, 0.0f, 0.0f, false);
        return;
    }
    w = Caps_Width(FONT_SV_HEAD, boxServer.addr, 1.1f) + 50.0f;
    x = right - w;
    hot = boxOpen ? heat[BTN_BOX_ADDR] : 0.0f;
    back = Col_Mix(COL_P2, COL_P4, hot);
    ink = Col_Mix(COL_W70, COL_WHITE, hot);
    Button_Set(BTN_BOX_ADDR, x, mid - h * 0.5f, w, h, boxOpen);
    Draw_Round(x, mid - h * 0.5f, w, h, 8.0f, back);
    Draw_Caps(FONT_SV_HEAD, x + 14.0f, mid, ink, boxServer.addr, 1.1f);
    Draw_CopyIcon(x + w - 26.0f, mid, ink, back);
}

static void Draw_Box(void) {
    char line[160];
    const shot_t* shot = Shot_Find(boxServer.map);
    const shot_t* fallback = Shot_Find("*default");
    float e = boxHeat * boxHeat * (3.0f - 2.0f * boxHeat), content, bodyH, h, x, y, top, fy, cw, bx, most;
    SDL_Rect clip;
    bool two;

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
    Draw_Round(x, y, BOX_W, h, BOX_R, COL_P2);
    Draw_Round(x, y, BOX_W, COVER_H + BOX_R, BOX_R, COL_P3);
    if (shot) {
        Draw_RoundImage(&shot->img, x, y, BOX_W, COVER_H + BOX_R, BOX_R, Col_Gray(0.45f, shot->heat));
    } else if (fallback && !Shot_Pending(boxServer.map)) {
        Draw_RoundImage(&fallback->img, x, y, BOX_W, COVER_H + BOX_R, BOX_R, Col_Gray(0.45f, fallback->heat));
    }
    Draw_Rect(x, y + COVER_H, BOX_W, BOX_R, COL_P2);
    if (liveLoaded && !boxForeign) {
        SDL_snprintf(line, sizeof(line), "%s \xc2\xb7 %d %s %d", T(Live_State(liveGame)), boxServer.players, T(TXT_OF), boxServer.max);
    } else if (boxServer.max > 0) {
        SDL_snprintf(line, sizeof(line), "%d %s %d", boxServer.players, T(TXT_OF), boxServer.max);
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


static frAvatar_t* Fr_Avatar(Uint64 id);

static bool Me_SteamId(char* out, size_t size) {
    Uint64 id = SteamF_Me();

    if (Steam_IdValid(meProfile.steamId)) {
        SDL_strlcpy(out, meProfile.steamId, size);
        return true;
    }
    SDL_snprintf(out, size, "%llu", (unsigned long long)id);
    return id && Steam_IdValid(out);
}

static void Draw_Me(void) {
    bool shown = gameFound && !install.active && setup.step == STEP_NONE;
    char id[24];

    if (shown && Me_SteamId(id, sizeof(id))) {
        char key[sizeof(pics[0].key)];
        const frAvatar_t* av = Fr_Avatar(SDL_strtoull(id, NULL, 10));
        const pic_t* pic = NULL;
        float x = CTRL_R - CTRL_W * 6.0f, mid = TOP_MID;

        Button_Set(BTN_ME, x, CTRL_Y, CTRL_W, CTRL_H, true);
        if (heat[BTN_ME] > 0.0f) {
            Draw_Round(x, CTRL_Y, CTRL_W, CTRL_H, ITEM_R, Col_Alpha(COL_HUSH, heat[BTN_ME]));
        }
        if (!(av && av->img.tex) && meProfile.avatar[0]) {
            SDL_snprintf(key, sizeof(key), "a:%s", meProfile.avatar);
            pic = Pic_Find(key);
        }
        x += (CTRL_W - 24.0f) * 0.5f;
        if (av && av->img.tex) {
            Draw_RoundImage(&av->img, x, mid - 12.0f, 24.0f, 24.0f, 5.0f, COL_WHITE);
        } else if (pic && pic->img.tex) {
            Draw_RoundImage(&pic->img, x, mid - 12.0f, 24.0f, 24.0f, 5.0f, Col_Gray(1.0f, pic->heat));
        } else if (frMeName[0]) {
            const char* q = frMeName;
            const char* up;
            char first[8];

            Text_Code(&q);
            SDL_strlcpy(first, frMeName, SDL_min(sizeof(first), (size_t)(q - frMeName) + 1));
            up = Text_Upper(first);
            Draw_Round(x, mid - 12.0f, 24.0f, 24.0f, 5.0f, Col_Mix(COL_P2, Col_Hue(frMeName), 1.0f));
            Draw_Text(FONT_TINY, x + (24.0f - Text_Width(FONT_TINY, up, -1)) * 0.5f, Text_Mid(FONT_TINY, mid), Col_Gray(0.95f, 1.0f), up, -1);
        } else {
            Draw_Round(x, mid - 12.0f, 24.0f, 24.0f, 5.0f, COL_P3);
        }
    } else {
        Button_Set(BTN_ME, 0.0f, 0.0f, 0.0f, 0.0f, false);
    }
    if (shown && Club_On()) {
        float x = CTRL_R - CTRL_W * 7.0f;

        Button_Set(BTN_SEARCH, x, CTRL_Y, CTRL_W, CTRL_H, true);
        if (hubOpen && hubTab == HUB_SEARCH) {
            Draw_Round(x, CTRL_Y, CTRL_W, CTRL_H, ITEM_R, Col_Alpha(COL_WHITE, 0.09f));
        } else if (heat[BTN_SEARCH] > 0.0f) {
            Draw_Round(x, CTRL_Y, CTRL_W, CTRL_H, ITEM_R, Col_Alpha(COL_HUSH, heat[BTN_SEARCH]));
        }
        Draw_Icon(&iconSearch, x + (CTRL_W - SEARCH_ICON) * 0.5f, TOP_MID - SEARCH_ICON * 0.5f, SEARCH_ICON, COL_WHITE);
    } else {
        Button_Set(BTN_SEARCH, 0.0f, 0.0f, 0.0f, 0.0f, false);
    }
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
