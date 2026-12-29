static bool Pak_ReadAt(SDL_IOStream* io, Sint64 offset, void* out, size_t size) {
    return SDL_SeekIO(io, offset, SDL_IO_SEEK_SET) == offset && SDL_ReadIO(io, out, size) == size;
}

static unsigned char* Zip_Dir(SDL_IOStream* io, unsigned* count, unsigned* dirSize, char* note, size_t noteSize) {
    Sint64 total = SDL_GetIOSize(io);
    size_t tailSize = total < ZIP_TAIL ? (size_t)(total < 0 ? 0 : total) : ZIP_TAIL;
    unsigned char* tail = tailSize >= 22 ? malloc(tailSize) : NULL;
    unsigned char* dir = NULL;
    int i;

    if (note && noteSize) {
        note[0] = '\0';
    }
    if (!tail || !Pak_ReadAt(io, total - (Sint64)tailSize, tail, tailSize)) {
        free(tail);
        return NULL;
    }
    for (i = (int)tailSize - 22; i >= 0; i--) {
        if (Rd32(tail + i) == 0x06054b50) {
            break;
        }
    }
    if (i >= 0) {
        size_t n = Rd16(tail + i + 20);

        *count = Rd16(tail + i + 10);
        *dirSize = Rd32(tail + i + 12);
        if (note && noteSize) {
            n = SDL_min(n, tailSize - (size_t)i - 22);
            n = SDL_min(n, noteSize - 1);
            memcpy(note, tail + i + 22, n);
            note[n] = '\0';
        }
        if (*dirSize && *dirSize < PAK_MAX_FILE) {
            dir = malloc(*dirSize);
        }
        if (dir && !Pak_ReadAt(io, Rd32(tail + i + 16), dir, *dirSize)) {
            free(dir);
            dir = NULL;
        }
    }
    free(tail);
    return dir;
}

static unsigned char* Pak_Read(const char* pak, const char* name, size_t* outSize) {
    char path[1024];
    unsigned char local[30];
    unsigned char* dir;
    unsigned char* packed = NULL;
    unsigned char* out = NULL;
    unsigned char* p;
    SDL_IOStream* io;
    size_t nameLen = strlen(name);
    unsigned count = 0, dirSize = 0, method = 0, packedSize = 0, size = 0, header = 0, k;
    bool found = false;

    SDL_snprintf(path, sizeof(path), "%s%s", pak[0] == '/' || (pak[0] && pak[1] == ':') ? "" : basePath, pak);
    io = SDL_IOFromFile(path, "rb");
    if (!io && pak[0] != '/' && !(pak[0] && pak[1] == ':')) {
        SDL_snprintf(path, sizeof(path), "%s" BIN_DIR "%s", basePath, pak);
        io = SDL_IOFromFile(path, "rb");
    }
    if (!io) {
        return NULL;
    }
    dir = Zip_Dir(io, &count, &dirSize, NULL, 0);
    if (!dir) {
        SDL_CloseIO(io);
        return NULL;
    }
    p = dir;
    for (k = 0; k < count && p + 46 <= dir + dirSize && Rd32(p) == 0x02014b50; k++) {
        unsigned n = Rd16(p + 28);

        if (p + 46 + n > dir + dirSize) {
            break;
        }
        if (n == nameLen && !SDL_strncasecmp((const char*)p + 46, name, n)) {
            method = Rd16(p + 10);
            packedSize = Rd32(p + 20);
            size = Rd32(p + 24);
            header = Rd32(p + 42);
            found = true;
            break;
        }
        p += 46 + n + Rd16(p + 30) + Rd16(p + 32);
    }
    free(dir);
    if (found && size && size < PAK_MAX_FILE && packedSize < PAK_MAX_FILE && Pak_ReadAt(io, header, local, sizeof(local)) &&
        Rd32(local) == 0x04034b50) {
        packed = malloc(packedSize ? packedSize : 1);
        if (packed && Pak_ReadAt(io, (Sint64)header + 30 + Rd16(local + 26) + Rd16(local + 28), packed, packedSize)) {
            if (method == 0 && packedSize == size) {
                out = packed;
                packed = NULL;
            } else if (method == 8) {
                z_stream zs;

                memset(&zs, 0, sizeof(zs));
                out = malloc(size);
                if (out && inflateInit2(&zs, -MAX_WBITS) == Z_OK) {
                    int result;

                    zs.next_in = packed;
                    zs.avail_in = packedSize;
                    zs.next_out = out;
                    zs.avail_out = size;
                    result = inflate(&zs, Z_FINISH);
                    inflateEnd(&zs);
                    if (result != Z_STREAM_END) {
                        free(out);
                        out = NULL;
                    }
                } else {
                    free(out);
                    out = NULL;
                }
            }
        }
    }
    free(packed);
    SDL_CloseIO(io);
    if (out && outSize) {
        *outSize = size;
    }
    return out;
}

static unsigned char* Font_Raster(font_t* font, const stbtt_fontinfo* info, float pixels, bool em, int last, int* outH) {
    const int atlasW = 1024;
    float scale = em ? stbtt_ScaleForMappingEmToPixels(info, pixels) : stbtt_ScaleForPixelHeight(info, pixels);
    int ascent, descent, gap, c, s, x = 1, y = 1, rowH = 0, atlasH;
    unsigned char* alpha;

    stbtt_GetFontVMetrics(info, &ascent, &descent, &gap);
    font->scale = scale;
    font->em = scale * (float)(info->data[info->head + 18] << 8 | info->data[info->head + 19]);
    font->ascent = ascent * scale;
    font->height = (ascent - descent + gap) * scale;
    for (c = 32; c <= last; c++) {
        glyph_t* g = &font->glyphs[c - 32];
        int index = stbtt_FindGlyphIndex(info, c);
        int advance, bearing;

        stbtt_GetGlyphHMetrics(info, index, &advance, &bearing);
        g->advance = advance * scale;
        for (s = 0; s < FONT_SHIFTS; s++) {
            cell_t* cell = &g->cells[s];
            int x0, y0, x1, y1;

            stbtt_GetGlyphBitmapBoxSubpixel(info, index, scale, scale, (float)s / FONT_SHIFTS, 0.0f, &x0, &y0, &x1, &y1);
            cell->w = x1 - x0;
            cell->h = y1 - y0;
            cell->ox = x0;
            cell->oy = y0;
            if (x + cell->w + 1 > atlasW) {
                x = 1;
                y += rowH + 1;
                rowH = 0;
            }
            cell->ax = x;
            cell->ay = y;
            x += cell->w + 1;
            if (cell->h > rowH) {
                rowH = cell->h;
            }
        }
    }
    font->cap = (float)-font->glyphs['H' - 32].cells[0].oy;
    atlasH = y + rowH + 1;
    alpha = calloc((size_t)atlasW, (size_t)atlasH);
    if (!alpha) {
        return NULL;
    }
    for (c = 32; c <= last; c++) {
        glyph_t* g = &font->glyphs[c - 32];
        int index = stbtt_FindGlyphIndex(info, c);

        for (s = 0; s < FONT_SHIFTS; s++) {
            const cell_t* cell = &g->cells[s];

            if (cell->w > 0 && cell->h > 0) {
                stbtt_MakeGlyphBitmapSubpixel(info, alpha + (size_t)cell->ay * atlasW + cell->ax, cell->w, cell->h, atlasW, scale, scale,
                                          (float)s / FONT_SHIFTS, 0.0f, index);
            }
        }
    }
    *outH = atlasH;
    return alpha;
}

static unsigned char Glyph_Ink(int face, unsigned char a) {
    static unsigned char ink[2][256];
    static bool ready;

    if (!ready) {
        int i;

        for (i = 0; i < 256; i++) {
            ink[0][i] = (unsigned char)(SDL_powf((float)i / 255.0f, TEXT_INK) * 255.0f + 0.5f);
            ink[1][i] = (unsigned char)(SDL_powf((float)i / 255.0f, TEXT_INK_OUTFIT) * 255.0f + 0.5f);
        }
        ready = true;
    }
    return ink[face >= FACE_DISPLAY][a];
}

static SDL_Surface* Font_Paint(int face, const unsigned char* alpha, int atlasH) {
    const int atlasW = 1024;
    SDL_Surface* surface = SDL_CreateSurface(atlasW, atlasH, SDL_PIXELFORMAT_RGBA32);
    int i, j;

    for (i = 0; surface && i < atlasH; i++) {
        Uint8* row = (Uint8*)surface->pixels + (size_t)i * surface->pitch;

        for (j = 0; j < atlasW; j++) {
            row[j * 4 + 0] = 255;
            row[j * 4 + 1] = 255;
            row[j * 4 + 2] = 255;
            row[j * 4 + 3] = Glyph_Ink(face, alpha[(size_t)i * atlasW + j]);
        }
    }
    return surface;
}

static bool Font_Upload(font_t* font, SDL_Surface* surface) {
    if (!surface) {
        return false;
    }
    font->tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (!font->tex) {
        return false;
    }
    SDL_SetTextureBlendMode(font->tex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(font->tex, SDL_SCALEMODE_NEAREST);
    return true;
}

static SDL_Surface* Font_Sheet(font_t* font, const stbtt_fontinfo* info, float pixels, bool em, int last) {
    int h = 0;
    unsigned char* alpha = Font_Raster(font, info, pixels, em, last, &h);
    SDL_Surface* surface = alpha ? Font_Paint(font->face, alpha, h) : NULL;

    free(alpha);
    return surface;
}

static const float fontSizes[FONT_COUNT] = {
    19.0f, 19.0f, 20.0f, 18.0f, 18.0f, 17.0f, 38.0f, 28.0f, 15.0f, 16.0f, 18.0f, 17.0f, 11.0f, 54.0f, 12.5f, 13.0f, 11.0f, 14.0f, 10.0f, 14.0f,
    12.0f, 11.0f, 12.0f, 14.0f, 30.0f, 14.0f, 12.0f, 16.0f, 13.0f, 20.0f, 12.0f, 10.5f, 28.0f, 15.0f, 10.0f, 11.0f, 13.0f, 15.0f, 11.5f, 10.0f,
    26.0f, 14.0f, 14.0f, 12.0f, 10.0f, 12.0f, 13.0f, 14.875f, 14.875f, 11.0f, 13.0f, 15.5f, 15.5f, 68.0f, 40.0f
};
static const int fontFaces[FONT_COUNT] = {
    FACE_DISPLAY, FACE_DISPLAY, FACE_DISPLAY, FACE_BOLD, FACE_TEXT, FACE_TEXT, FACE_DISPLAY, FACE_DISPLAY, FACE_TEXT, FACE_BOLD,
    FACE_DISPLAY, FACE_DISPLAY, FACE_DISPLAY, FACE_DISPLAY, FACE_STRONG, FACE_STRONG, FACE_STRONG, FACE_REGULAR, FACE_MEDIUM, FACE_DISPLAY,
    FACE_REGULAR, FACE_DISPLAY, FACE_DISPLAY, FACE_DISPLAY, FACE_STRONG, FACE_STRONG, FACE_DISPLAY, FACE_STRONG, FACE_STRONG, FACE_DISPLAY,
    FACE_STRONG, FACE_STRONG, FACE_STRONG, FACE_TEXT, FACE_TEXT, FACE_STRONG, FACE_TEXT, FACE_STRONG, FACE_DISPLAY, FACE_MEDIUM,
    FACE_DISPLAY, FACE_TEXT, FACE_BOLD, FACE_DISPLAY, FACE_DISPLAY, FACE_TEXT, FACE_BOLD, FACE_REGULAR, FACE_DISPLAY, FACE_REGULAR,
    FACE_DISPLAY, FACE_TEXT, FACE_BOLD, FACE_STRONG, FACE_STRONG
};

static void Fonts_Load(void) {
    static const unsigned char* const data[FACE_COUNT] = {launcherFontText,    launcherFontBold,   launcherFontDisplay,
                                                          launcherFontRegular, launcherFontMedium, launcherFontStrong};
    int i;

    fontsReady = true;
    for (i = 0; fontsReady && i < FACE_COUNT; i++) {
        fontsReady = stbtt_InitFont(&faceInfo[i], data[i], 0) != 0;
    }
    for (i = 0; fontsReady && i < FONT_HUB_FIRST; i++) {
        fonts[i].face = fontFaces[i];
        fontsReady = Font_Upload(&fonts[i], Font_Sheet(&fonts[i], &faceInfo[fontFaces[i]], fontSizes[i] * uiScale, i >= FONT_SV_NAME, 255));
    }
}

static bool Fallback_Load(fallback_t* fb) {
    char path[1100];
    size_t size = 0;
    int offset = 0;

    if (fb->tried) {
        return fb->data != NULL;
    }
    fb->tried = true;
#ifdef _WIN32
    SDL_snprintf(path, sizeof(path), "%s\\Fonts\\%s", SDL_getenv("WINDIR") ? SDL_getenv("WINDIR") : "C:\\Windows", fb->file);
#else
    SDL_strlcpy(path, fb->file, sizeof(path));
#endif
    fb->data = SDL_LoadFile(path, &size);
    if (!fb->data) {
        return false;
    }
    if (size > 16 && !SDL_memcmp(fb->data, "ttcf", 4)) {
        offset = (int)(((Uint32)fb->data[12] << 24) | ((Uint32)fb->data[13] << 16) | ((Uint32)fb->data[14] << 8) | fb->data[15]);
        if ((size_t)offset >= size) {
            offset = -1;
        }
    }
    if (size < 64 || offset < 0 || !stbtt_InitFont(&fb->info, fb->data, offset)) {
        SDL_free(fb->data);
        fb->data = NULL;
        return false;
    }
    return true;
}

static bool Glyph_Ignored(Uint32 c) {
    return (c >= 0x200b && c <= 0x200f) || (c >= 0x202a && c <= 0x202e) || (c >= 0x2060 && c <= 0x2064) ||
           (c >= 0xfe00 && c <= 0xfe0f) || c == 0xfeff || (c >= 0xe0000 && c <= 0xe007f) || (c >= 0xe0100 && c <= 0xe01ef);
}

static bool Extra_Page(void) {
    unsigned char* zero;
    SDL_Texture* tex;

    if (extraPageCount >= EXTRA_PAGES) {
        return false;
    }
    tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, EXTRA_SIDE, EXTRA_SIDE);
    if (!tex) {
        return false;
    }
    zero = calloc((size_t)EXTRA_SIDE * EXTRA_SIDE, 4);
    if (!zero) {
        SDL_DestroyTexture(tex);
        return false;
    }
    SDL_UpdateTexture(tex, NULL, zero, EXTRA_SIDE * 4);
    free(zero);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
    extraPages[extraPageCount++] = tex;
    extraX = extraY = 1;
    extraRow = 0;
    return true;
}

static bool Extra_Place(const stbtt_fontinfo* info, int index, float scale, glyph_t* g) {
    int s;

    for (s = 0; s < FONT_SHIFTS; s++) {
        cell_t* cell = &g->cells[s];
        int x0, y0, x1, y1;

        stbtt_GetGlyphBitmapBoxSubpixel(info, index, scale, scale, (float)s / FONT_SHIFTS, 0.0f, &x0, &y0, &x1, &y1);
        cell->w = SDL_clamp(x1 - x0, 0, 255);
        cell->h = SDL_clamp(y1 - y0, 0, 255);
        cell->ox = x0;
        cell->oy = y0;
        if (extraX + cell->w + 1 > EXTRA_SIDE) {
            extraX = 1;
            extraY += extraRow + 1;
            extraRow = 0;
        }
        if (extraY + cell->h + 1 > EXTRA_SIDE) {
            return false;
        }
        cell->ax = extraX;
        cell->ay = extraY;
        extraX += cell->w + 1;
        if (cell->h > extraRow) {
            extraRow = cell->h;
        }
    }
    return true;
}

static bool Fallback_Preferred(const fallback_t* fb) {
    static const char* const zh[] = {"msyh", "PingFang", "Hiragino Sans GB"};
    static const char* const ja[] = {"YuGoth", "ヒラギノ", "NotoSansCJK"};
    const char* const* names = lang == LANG_ZH ? zh : lang == LANG_JA ? ja : NULL;
    int i;

    for (i = 0; names && i < 3; i++) {
        if (SDL_strstr(fb->file, names[i])) {
            return true;
        }
    }
    return false;
}

static int Glyph_Bake(const font_t* font, Uint32 cp, glyph_t* g) {
    const stbtt_fontinfo* info = &faceInfo[font->face];
    float scale = font->scale;
    int index = stbtt_FindGlyphIndex(info, (int)cp), pass, i, s, advance, bearing, page;
    bool bold = font->face == FACE_BOLD || font->face == FACE_DISPLAY || font->face == FACE_STRONG;
    unsigned char* alpha;
    unsigned char* rgba;

    for (pass = 0; !index && pass < 3; pass++) {
        for (i = 0; !index && i < (int)SDL_arraysize(fallbacks); i++) {
            fallback_t* fb = &fallbacks[i];

            if ((pass == 0 ? !Fallback_Preferred(fb) || fb->bold != bold : (pass == 1) != (fb->bold == bold)) || !Fallback_Load(fb)) {
                continue;
            }
            index = stbtt_FindGlyphIndex(&fb->info, (int)cp);
            if (index) {
                info = &fb->info;
                scale = stbtt_ScaleForMappingEmToPixels(info, font->em);
            }
        }
    }
    if (!index || (!extraPageCount && !Extra_Page())) {
        return -1;
    }
    stbtt_GetGlyphHMetrics(info, index, &advance, &bearing);
    g->advance = advance * scale;
    if (!Extra_Place(info, index, scale, g) && (!Extra_Page() || !Extra_Place(info, index, scale, g))) {
        return -1;
    }
    page = extraPageCount - 1;
    alpha = malloc(255 * 255);
    rgba = malloc(255 * 255 * 4);
    for (s = 0; alpha && rgba && s < FONT_SHIFTS; s++) {
        const cell_t* cell = &g->cells[s];
        SDL_Rect r;

        if (cell->w <= 0 || cell->h <= 0) {
            continue;
        }
        SDL_memset(alpha, 0, (size_t)cell->w * cell->h);
        stbtt_MakeGlyphBitmapSubpixel(info, alpha, cell->w, cell->h, cell->w, scale, scale, (float)s / FONT_SHIFTS, 0.0f, index);
        for (i = 0; i < cell->w * cell->h; i++) {
            rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255;
            rgba[i * 4 + 3] = Glyph_Ink(font->face, alpha[i]);
        }
        r.x = cell->ax;
        r.y = cell->ay;
        r.w = cell->w;
        r.h = cell->h;
        SDL_UpdateTexture(extraPages[page], &r, rgba, cell->w * 4);
    }
    free(alpha);
    free(rgba);
    return page;
}

static void Pixels_Halve(unsigned char* p, int* w, int* h);
static unsigned char* Pixels_Fit(const unsigned char* rgba, int w, int h, int outW, int outH);

static bool Emoji_Default(Uint32 cp) {
    static const Uint32 ranges[][2] = {
        {0x231a, 0x231b}, {0x23e9, 0x23ec}, {0x23f0, 0x23f0}, {0x23f3, 0x23f3}, {0x25fd, 0x25fe}, {0x2614, 0x2615},
        {0x2648, 0x2653}, {0x267f, 0x267f}, {0x2693, 0x2693}, {0x26a1, 0x26a1}, {0x26aa, 0x26ab}, {0x26bd, 0x26be},
        {0x26c4, 0x26c5}, {0x26ce, 0x26ce}, {0x26d4, 0x26d4}, {0x26ea, 0x26ea}, {0x26f2, 0x26f3}, {0x26f5, 0x26f5},
        {0x26fa, 0x26fa}, {0x26fd, 0x26fd}, {0x2705, 0x2705}, {0x270a, 0x270b}, {0x2728, 0x2728}, {0x274c, 0x274c},
        {0x274e, 0x274e}, {0x2753, 0x2755}, {0x2757, 0x2757}, {0x2795, 0x2797}, {0x27b0, 0x27b0}, {0x27bf, 0x27bf},
        {0x2b1b, 0x2b1c}, {0x2b50, 0x2b50}, {0x2b55, 0x2b55},
    };
    int i;

    if (cp >= 0x1f000 && cp < 0x1fb00) {
        return true;
    }
    for (i = 0; i < (int)SDL_arraysize(ranges); i++) {
        if (cp >= ranges[i][0] && cp <= ranges[i][1]) {
            return true;
        }
    }
    return false;
}

static int Glyph_Emoji(const font_t* font, Uint32 cp, glyph_t* g) {
    char name[32];
    size_t size = 0;
    unsigned char* file;
    unsigned char* rgba = NULL;
    unsigned char* fit = NULL;
    SDL_IOStream* io;
    SDL_Surface* png;
    SDL_Surface* surface;
    int n, w, h, y, s, page = -1;
    SDL_Rect r;

    if (!Emoji_Default(cp)) {
        return -1;
    }
    SDL_snprintf(name, sizeof(name), "emoji/%04x.png", (unsigned)cp);
    file = Pak_Read(PAK_OURS, name, &size);
    if (!file) {
        return -1;
    }
    io = SDL_IOFromConstMem(file, size);
    png = io ? SDL_LoadPNG_IO(io, true) : NULL;
    surface = png ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_RGBA32) : NULL;
    free(file);
    if (png) {
        SDL_DestroySurface(png);
    }
    if (!surface) {
        return -1;
    }
    n = SDL_clamp((int)SDL_roundf(font->em), 1, 254);
    w = surface->w;
    h = surface->h;
    rgba = malloc((size_t)w * h * 4);
    if (rgba) {
        for (y = 0; y < h; y++) {
            memcpy(rgba + (size_t)y * w * 4, (Uint8*)surface->pixels + (size_t)y * surface->pitch, (size_t)w * 4);
        }
        while (w / 2 >= n && h / 2 >= n) {
            Pixels_Halve(rgba, &w, &h);
        }
        fit = Pixels_Fit(rgba, w, h, n, n);
    }
    SDL_DestroySurface(surface);
    free(rgba);
    if (!fit || (!extraPageCount && !Extra_Page())) {
        free(fit);
        return -1;
    }
    if (extraX + n + 1 > EXTRA_SIDE) {
        extraX = 1;
        extraY += extraRow + 1;
        extraRow = 0;
    }
    if (extraY + n + 1 > EXTRA_SIDE && !Extra_Page()) {
        free(fit);
        return -1;
    }
    page = extraPageCount - 1;
    for (s = 0; s < FONT_SHIFTS; s++) {
        g->cells[s].ax = extraX;
        g->cells[s].ay = extraY;
        g->cells[s].w = n;
        g->cells[s].h = n;
        g->cells[s].ox = 0;
        g->cells[s].oy = -(int)SDL_roundf((font->cap + (float)n) * 0.5f);
    }
    r.x = extraX;
    r.y = extraY;
    r.w = n;
    r.h = n;
    SDL_UpdateTexture(extraPages[page], &r, fit, n * 4);
    free(fit);
    extraX += n + 1;
    if (n > extraRow) {
        extraRow = n;
    }
    g->advance = (float)n * 1.1f;
    g->color = true;
    return page;
}

static const glyph_t* Glyph_Get(int fontIndex, Uint32 cp, SDL_Texture** tex) {
    static const glyph_t none = {0};
    font_t* font = &fonts[fontIndex];
    unsigned slot;
    extra_t* e;

    *tex = font->tex;
    if (cp >= 32 && cp < 256) {
        return &font->glyphs[cp - 32];
    }
    if (Glyph_Ignored(cp)) {
        return &none;
    }
    slot = (cp * 2654435761u + (unsigned)fontIndex * 40503u) & (EXTRA_SLOTS - 1);
    while (extraSlots[slot]) {
        e = &extras[extraSlots[slot] - 1];
        if (e->cp == cp && e->font == fontIndex) {
            if (e->page < 0) {
                return &font->glyphs['?' - 32];
            }
            *tex = extraPages[e->page];
            return &e->glyph;
        }
        slot = (slot + 1) & (EXTRA_SLOTS - 1);
    }
    if (extraCount >= EXTRA_MAX) {
        return &font->glyphs['?' - 32];
    }
    e = &extras[extraCount];
    e->cp = cp;
    e->font = fontIndex;
    e->page = Glyph_Emoji(font, cp, &e->glyph);
    if (e->page < 0) {
        e->page = Glyph_Bake(font, cp, &e->glyph);
    }
    extraSlots[slot] = (Uint16)++extraCount;
    if (e->page < 0) {
        return &font->glyphs['?' - 32];
    }
    *tex = extraPages[e->page];
    return &e->glyph;
}

static void Pixels_Halve(unsigned char* p, int* w, int* h) {
    int sw = *w, nw = *w / 2, nh = *h / 2, x, y, c;

    for (y = 0; y < nh; y++) {
        for (x = 0; x < nw; x++) {
            const unsigned char* s0 = p + ((size_t)(y * 2) * sw + x * 2) * 4;
            const unsigned char* s1 = s0 + 4;
            const unsigned char* s2 = s0 + (size_t)sw * 4;
            const unsigned char* s3 = s2 + 4;
            unsigned a = (unsigned)s0[3] + s1[3] + s2[3] + s3[3];
            unsigned char px[4];

            for (c = 0; c < 3; c++) {
                px[c] = a ? (unsigned char)(((unsigned)s0[c] * s0[3] + (unsigned)s1[c] * s1[3] + (unsigned)s2[c] * s2[3] +
                                             (unsigned)s3[c] * s3[3] + a / 2) /
                                            a)
                          : 0;
            }
            px[3] = (unsigned char)((a + 2) / 4);
            memcpy(p + ((size_t)y * nw + x) * 4, px, 4);
        }
    }
    *w = nw;
    *h = nh;
}

static float Kernel(float x) {
    if (x < 0.0f) {
        x = -x;
    }
    if (x < 0.0001f) {
        return 1.0f;
    }
    if (x >= 3.0f) {
        return 0.0f;
    }
    x *= SDL_PI_F;
    return 3.0f * SDL_sinf(x) * SDL_sinf(x / 3.0f) / (x * x);
}

static bool Pixels_Stretch(const unsigned char* from, int fromN, size_t fromStep, size_t fromLine, unsigned char* to, int toN, size_t toStep,
                           size_t toLine, int lines, float start, float span) {
    float scale = span / (float)toN, wide = scale > 1.0f ? scale : 1.0f;
    int taps = (int)(wide * 6.0f) + 2, i, j, k, c;
    float* weights = malloc((size_t)toN * taps * sizeof(float));
    int* first = malloc((size_t)toN * sizeof(int));

    if (!weights || !first) {
        free(weights);
        free(first);
        return false;
    }
    for (j = 0; j < toN; j++) {
        float center = start + ((float)j + 0.5f) * scale - 0.5f, sum = 0.0f;

        first[j] = (int)SDL_floorf(center - wide * 3.0f) + 1;
        for (k = 0; k < taps; k++) {
            float w = Kernel(((float)(first[j] + k) - center) / wide);

            weights[(size_t)j * taps + k] = w;
            sum += w;
        }
        for (k = 0; k < taps; k++) {
            weights[(size_t)j * taps + k] /= sum;
        }
    }
    for (i = 0; i < lines; i++) {
        const unsigned char* src = from + (size_t)i * fromLine;
        unsigned char* dst = to + (size_t)i * toLine;

        for (j = 0; j < toN; j++) {
            float acc[4] = {0.0f, 0.0f, 0.0f, 0.0f};

            for (k = 0; k < taps; k++) {
                const unsigned char* px = src + (size_t)SDL_clamp(first[j] + k, 0, fromN - 1) * fromStep;
                float w = weights[(size_t)j * taps + k];

                for (c = 0; c < 4; c++) {
                    acc[c] += (float)px[c] * w;
                }
            }
            for (c = 0; c < 4; c++) {
                dst[(size_t)j * toStep + c] = (unsigned char)SDL_clamp(acc[c] + 0.5f, 0.0f, 255.0f);
            }
        }
    }
    free(weights);
    free(first);
    return true;
}

static unsigned char* Pixels_Fit(const unsigned char* rgba, int w, int h, int outW, int outH) {
    float want, cw = (float)w, ch = (float)h, x0, y0;
    unsigned char* mid;
    unsigned char* out;

    if (outW < 1 || outH < 1) {
        return NULL;
    }
    want = (float)outW / (float)outH;
    if (cw / ch > want) {
        cw = ch * want;
    } else {
        ch = cw / want;
    }
    x0 = ((float)w - cw) * 0.5f;
    y0 = ((float)h - ch) * 0.5f;
    if (w >= outW && h >= outH && cw <= (float)outW * ART_SNAP) {
        cw = (float)outW;
        ch = (float)outH;
        x0 = (float)((w - outW) / 2);
        y0 = (float)((h - outH) / 2);
    }
    mid = malloc((size_t)outW * h * 4);
    out = malloc((size_t)outW * outH * 4);
    if (!mid || !out || !Pixels_Stretch(rgba, w, 4, (size_t)w * 4, mid, outW, 4, (size_t)outW * 4, h, x0, cw) ||
        !Pixels_Stretch(mid, h, (size_t)outW * 4, 4, out, outH, (size_t)outW * 4, 4, outW, y0, ch)) {
        free(out);
        out = NULL;
    }
    free(mid);
    return out;
}

static void Pixels_Shrink(unsigned char* rgba, int* w, int* h, float target) {
    int want = (int)(target * uiScale + 0.5f);

    while (*w / 2 >= want && *h / 2 >= 1) {
        Pixels_Halve(rgba, w, h);
    }
}

static void Image_Upload(image_t* image, unsigned char* rgba, int w, int h) {
    SDL_Surface* surface = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, rgba, w * 4);

    if (!surface) {
        return;
    }
    image->tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (image->tex) {
        SDL_SetTextureBlendMode(image->tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(image->tex, SDL_SCALEMODE_LINEAR);
        image->w = w;
        image->h = h;
    }
}

static void Image_Make(image_t* image, unsigned char* rgba, int w, int h, float target) {
    Pixels_Shrink(rgba, &w, &h, target);
    Image_Upload(image, rgba, w, h);
}

static void Pixels_Smear(unsigned char* p, int count, int stride) {
    unsigned char last[3], here[3];
    int i, c;

    memcpy(last, p, 3);
    for (i = 0; i < count; i++) {
        const unsigned char* next = p + (size_t)SDL_min(i + 1, count - 1) * stride;
        unsigned char* at = p + (size_t)i * stride;

        memcpy(here, at, 3);
        for (c = 0; c < 3; c++) {
            at[c] = (unsigned char)((last[c] + here[c] * 2 + next[c]) / 4);
        }
        memcpy(last, here, 3);
    }
}

static bool Pixels_Soft(unsigned char* rgba, int* outW, int* outH) {
    unsigned long long light = 0;
    int i, n, w = *outW, h = *outH;

    while (w >= SOFT_W * 2 || h >= SOFT_W * 2) {
        Pixels_Halve(rgba, &w, &h);
    }
    if (w < 2 || h < 2) {
        return false;
    }
    for (i = 0; i < h; i++) {
        Pixels_Smear(rgba + (size_t)i * w * 4, w, 4);
    }
    for (i = 0; i < w; i++) {
        Pixels_Smear(rgba + (size_t)i * 4, h, w * 4);
    }
    n = w * h;
    for (i = 0; i < n; i++) {
        light += (rgba[i * 4] * 3u + rgba[i * 4 + 1] * 6u + rgba[i * 4 + 2]) / 10u;
    }
    light = SDL_max(light / (unsigned)n, SOFT_LIGHT);
    for (i = 0; i < n * 4; i++) {
        if (i % 4 != 3) {
            unsigned c = (unsigned)(rgba[i] * SOFT_LIGHT / light);

            rgba[i] = (unsigned char)(c * SOFT_PEAK / (c + SOFT_PEAK));
        }
    }
    *outW = w;
    *outH = h;
    return true;
}

static void Image_FromJpeg(image_t* image, const unsigned char* file, size_t size, const float* box) {
    int outW = (int)(SDL_roundf((box[0] + box[2]) * uiScale) - SDL_roundf(box[0] * uiScale));
    int outH = (int)(SDL_roundf((box[1] + box[3]) * uiScale) - SDL_roundf(box[1] * uiScale));
    unsigned char* rgb;
    unsigned char* rgba;
    unsigned char* fit;
    int w = 0, h = 0, i, n;

    rgb = Launcher_DecodeJpeg(file, (unsigned long)size, &w, &h, 1);
    if (!rgb) {
        return;
    }
    n = w * h;
    rgba = malloc((size_t)n * 4);
    if (rgba) {
        for (i = 0; i < n; i++) {
            rgba[i * 4 + 0] = rgb[i * 3 + 0];
            rgba[i * 4 + 1] = rgb[i * 3 + 1];
            rgba[i * 4 + 2] = rgb[i * 3 + 2];
            rgba[i * 4 + 3] = 255;
        }
        while (w / 2 >= outW && h / 2 >= outH) {
            Pixels_Halve(rgba, &w, &h);
        }
        fit = Pixels_Fit(rgba, w, h, outW, outH);
        if (fit) {
            Image_Make(image, fit, outW, outH, (float)outW);
            free(fit);
        } else {
            Image_Make(image, rgba, w, h, box[2]);
        }
        free(rgba);
    }
    free(rgb);
}

static void Image_LoadHero(void) {
    char path[1024];
    size_t size = 0;
    unsigned char* file;

    SDL_snprintf(path, sizeof(path), "%s%s", basePath, ART_CUSTOM);
    file = SDL_LoadFile(path, &size);
    if (file) {
        Image_FromJpeg(&hero, file, size, artBox);
        SDL_free(file);
    }
    if (!hero.tex && install.local) {
        unsigned char* art = Pak_Read(install.zip, ART_CUSTOM, &size);

        if (art) {
            Image_FromJpeg(&hero, art, size, artBox);
            free(art);
        }
    }
    if (!hero.tex) {
        Image_FromJpeg(&hero, launcherArt, sizeof(launcherArt), artBox);
    }
}

static bool Gif_Is(const unsigned char* d, size_t size) {
    return size > 13 && (!SDL_memcmp(d, "GIF87a", 6) || !SDL_memcmp(d, "GIF89a", 6));
}

static unsigned char* Gif_Frame(const unsigned char* d, size_t size, size_t at, const unsigned char* pal, int colors, int clear, int gw, int gh) {
    static const int first[4] = {0, 4, 2, 1}, step[4] = {8, 8, 4, 2};
    Uint16 prefix[4096];
    Uint8 suffix[4096], stack[4097];
    unsigned char* rgba;
    int x, y, w, h, flags, low, width, next, last = -1, begin = 0, px = 0, py = 0, pass = 0, left, bits = 0, room = 0;
    Uint32 hold = 0;

    if (size - at < 11) {
        return NULL;
    }
    x = d[at] | d[at + 1] << 8;
    y = d[at + 2] | d[at + 3] << 8;
    w = d[at + 4] | d[at + 5] << 8;
    h = d[at + 6] | d[at + 7] << 8;
    flags = d[at + 8];
    at += 9;
    if (flags & 0x80) {
        colors = 2 << (flags & 7);
        pal = d + at;
        at += (size_t)colors * 3;
    }
    if (!pal || at >= size || w < 1 || h < 1 || x + w > gw || y + h > gh) {
        return NULL;
    }
    low = d[at++];
    rgba = low >= 2 && low <= 8 ? calloc((size_t)gw * gh, 4) : NULL;
    if (!rgba) {
        return NULL;
    }
    left = w * h;
    width = low + 1;
    next = (1 << low) + 2;
    while (left > 0) {
        int code, in, n = 0;

        while (bits < width) {
            if (!room) {
                room = at < size ? d[at++] : 0;
                if (!room) {
                    free(rgba);
                    return NULL;
                }
            }
            if (at >= size) {
                free(rgba);
                return NULL;
            }
            hold |= (Uint32)d[at++] << bits;
            bits += 8;
            room--;
        }
        code = (int)(hold & ((1u << width) - 1));
        hold >>= width;
        bits -= width;
        if (code == 1 << low) {
            width = low + 1;
            next = (1 << low) + 2;
            last = -1;
            continue;
        }
        if (code == (1 << low) + 1 || code > next || (last < 0 && code >= 1 << low) || (code == next && last < 0)) {
            free(rgba);
            return NULL;
        }
        in = code;
        if (code == next) {
            stack[n++] = (Uint8)begin;
            code = last;
        }
        while (code >= 1 << low && n < 4096) {
            stack[n++] = suffix[code];
            code = prefix[code];
        }
        begin = code & 255;
        stack[n++] = (Uint8)begin;
        if (last >= 0 && next < 4096) {
            prefix[next] = (Uint16)last;
            suffix[next] = (Uint8)begin;
            next++;
            if (next == 1 << width && width < 12) {
                width++;
            }
        }
        last = in;
        while (n > 0 && left > 0) {
            int c = stack[--n];
            unsigned char* p = rgba + ((size_t)(y + py) * gw + x + px) * 4;

            if (c != clear && c < colors) {
                p[0] = pal[c * 3];
                p[1] = pal[c * 3 + 1];
                p[2] = pal[c * 3 + 2];
                p[3] = 255;
            }
            left--;
            if (++px == w) {
                px = 0;
                py += flags & 0x40 ? step[pass] : 1;
                while ((flags & 0x40) && py >= h && pass < 3) {
                    py = first[++pass];
                }
                if (py >= h) {
                    left = 0;
                }
            }
        }
    }
    return rgba;
}

static unsigned char* Gif_Rgba(const unsigned char* d, size_t size, int* w, int* h) {
    const unsigned char* pal = NULL;
    size_t at = 13;
    int colors = 0, clear = -1;

    if (!Gif_Is(d, size)) {
        return NULL;
    }
    *w = d[6] | d[7] << 8;
    *h = d[8] | d[9] << 8;
    if (*w < 1 || *h < 1 || *w > GIF_SIDE || *h > GIF_SIDE) {
        return NULL;
    }
    if (d[10] & 0x80) {
        colors = 2 << (d[10] & 7);
        pal = d + at;
        at += (size_t)colors * 3;
    }
    while (at + 1 < size) {
        int kind = d[at++];

        if (kind == 0x2C) {
            return Gif_Frame(d, size, at, pal, colors, clear, *w, *h);
        }
        if (kind != 0x21) {
            return NULL;
        }
        if (d[at++] == 0xF9 && at + 5 < size && d[at] == 4) {
            clear = d[at + 1] & 1 ? d[at + 4] : -1;
        }
        while (at < size && d[at]) {
            at += (size_t)d[at] + 1;
        }
        at++;
    }
    return NULL;
}

static unsigned char* Png_Rgba(const unsigned char* data, size_t size, int* w, int* h) {
    SDL_IOStream* io = SDL_IOFromConstMem(data, size);
    SDL_Surface* file = io ? SDL_LoadPNG_IO(io, true) : NULL;
    SDL_Surface* surface = file ? SDL_ConvertSurface(file, SDL_PIXELFORMAT_RGBA32) : NULL;
    unsigned char* rgba = surface ? malloc((size_t)surface->w * surface->h * 4) : NULL;
    int y;

    if (file) {
        SDL_DestroySurface(file);
    }
    for (y = 0; rgba && y < surface->h; y++) {
        memcpy(rgba + (size_t)y * surface->w * 4, (Uint8*)surface->pixels + (size_t)y * surface->pitch, (size_t)surface->w * 4);
    }
    if (surface) {
        *w = surface->w;
        *h = surface->h;
        SDL_DestroySurface(surface);
    }
    return rgba;
}

static void Image_FromPng(image_t* image, const unsigned char* data, unsigned int size, float target) {
    int w = 0, h = 0;
    unsigned char* rgba = Png_Rgba(data, size, &w, &h);

    if (rgba) {
        Image_Make(image, rgba, w, h, target);
        free(rgba);
    }
}

static float Seg_Dist(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    float s = ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy);

    s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
    dx = ax + dx * s - px;
    dy = ay + dy * s - py;
    return SDL_sqrtf(dx * dx + dy * dy);
}

static void Icon_Lines(image_t* image, float size, const float* pts, int count, float weight) {
    int n = (int)(size * uiScale + 0.5f), x, y, sx, sy, i;
    float half = n * weight;
    unsigned char* rgba = n > 0 ? malloc((size_t)n * n * 4) : NULL;

    if (!rgba) {
        return;
    }
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            int hits = 0;

            for (sy = 0; sy < 4; sy++) {
                for (sx = 0; sx < 4; sx++) {
                    float px = x + (sx + 0.5f) * 0.25f, py = y + (sy + 0.5f) * 0.25f;

                    for (i = 0; i + 1 < count; i++) {
                        if (Seg_Dist(px, py, pts[i * 2] * n, pts[i * 2 + 1] * n, pts[i * 2 + 2] * n, pts[i * 2 + 3] * n) <= half) {
                            hits++;
                            break;
                        }
                    }
                }
            }
            rgba[(y * n + x) * 4 + 0] = 255;
            rgba[(y * n + x) * 4 + 1] = 255;
            rgba[(y * n + x) * 4 + 2] = 255;
            rgba[(y * n + x) * 4 + 3] = (unsigned char)(hits * 255 / 16);
        }
    }
    Image_Make(image, rgba, n, n, size);
    free(rgba);
}

static void Icon_Gear(image_t* image, float size) {
    int n = (int)(size * uiScale + 0.5f), x, y, sx, sy;
    unsigned char* rgba = n > 0 ? malloc((size_t)n * n * 4) : NULL;

    if (!rgba) {
        return;
    }
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            int hits = 0;

            for (sy = 0; sy < 4; sy++) {
                for (sx = 0; sx < 4; sx++) {
                    float dx = x + (sx + 0.5f) * 0.25f - n * 0.5f, dy = y + (sy + 0.5f) * 0.25f - n * 0.5f;
                    float d = SDL_sqrtf(dx * dx + dy * dy) / (float)n;
                    float f = (SDL_atan2f(dy, dx) / (2.0f * SDL_PI_F) + 1.0f) * 8.0f;
                    float edge;

                    f -= SDL_floorf(f);
                    edge = (f > 0.25f && f < 0.75f) ? 0.49f : 0.37f;
                    if (d <= edge && d >= 0.15f) {
                        hits++;
                    }
                }
            }
            rgba[(y * n + x) * 4 + 0] = 255;
            rgba[(y * n + x) * 4 + 1] = 255;
            rgba[(y * n + x) * 4 + 2] = 255;
            rgba[(y * n + x) * 4 + 3] = (unsigned char)(hits * 255 / 16);
        }
    }
    Image_Make(image, rgba, n, n, size);
    free(rgba);
}

static void Icon_Search(image_t* image, float size) {
    int n = (int)(size * uiScale + 0.5f), x, y, sx, sy;
    float c = n * 0.42f, r = n * 0.29f, half = n * 0.07f, tip = c + r * 0.72f;
    unsigned char* rgba = n > 0 ? malloc((size_t)n * n * 4) : NULL;

    if (!rgba) {
        return;
    }
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            int hits = 0;

            for (sy = 0; sy < 4; sy++) {
                for (sx = 0; sx < 4; sx++) {
                    float px = x + (sx + 0.5f) * 0.25f, py = y + (sy + 0.5f) * 0.25f;
                    float d = SDL_sqrtf((px - c) * (px - c) + (py - c) * (py - c));

                    if (SDL_fabsf(d - r) <= half || Seg_Dist(px, py, tip, tip, n * 0.9f, n * 0.9f) <= half * 1.2f) {
                        hits++;
                    }
                }
            }
            rgba[(y * n + x) * 4 + 0] = 255;
            rgba[(y * n + x) * 4 + 1] = 255;
            rgba[(y * n + x) * 4 + 2] = 255;
            rgba[(y * n + x) * 4 + 3] = (unsigned char)(hits * 255 / 16);
        }
    }
    Image_Make(image, rgba, n, n, size);
    free(rgba);
}

static void Icon_Again(image_t* image, float size) {
    float pts[40];
    int i, n = 0;

    for (i = 0; i <= 15; i++) {
        float a = (30.0f + 20.0f * (float)i) * SDL_PI_F / 180.0f;

        pts[n++] = 0.5f + 0.34f * SDL_cosf(a);
        pts[n++] = 0.5f + 0.34f * SDL_sinf(a);
    }
    pts[n] = pts[n - 2];
    pts[n + 1] = pts[n - 1] - 0.26f;
    pts[n + 2] = pts[n - 2];
    pts[n + 3] = pts[n - 1];
    pts[n + 4] = pts[n - 2] - 0.26f;
    pts[n + 5] = pts[n - 1];
    Icon_Lines(image, size, pts, n / 2 + 3, 0.055f);
}

static void Icons_Load(void) {
    static const float more[6] = {0.2f, 0.64f, 0.5f, 0.36f, 0.8f, 0.64f};
    static const float check[6] = {0.2f, 0.52f, 0.42f, 0.74f, 0.8f, 0.3f};
    static const float slash[4] = {0.1f, 0.1f, 0.9f, 0.9f};
    static const float play[8] = {0.3f, 0.2f, 0.8f, 0.5f, 0.3f, 0.8f, 0.3f, 0.2f};

    Icon_Lines(&iconMore, MORE_ICON, more, 3, 0.065f);
    Icon_Lines(&iconCheck, CHECK_ICON, check, 3, 0.09f);
    Icon_Lines(&iconSlash, CLOSE_ICON, slash, 2, 0.05f);
    Icon_Lines(&iconPlay, CHECK_ICON, play, 4, 0.065f);
    Icon_Lines(&iconSort, SORT_ICON, more, 3, 0.11f);
    Icon_Gear(&iconGear, GEAR_ICON);
    Icon_Search(&iconSearch, SEARCH_ICON);
    Icon_Again(&iconAgain, AGAIN_ICON);
}

static void Draw_Color(Uint32 rgba) {
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8), (Uint8)rgba);
}

static Uint32 Col_Fade(Uint32 rgba) {
    float a = slideFade;

    return a >= 1.0f ? rgba : (rgba & 0xFFFFFF00u) | (Uint32)((float)(rgba & 255) * a + 0.5f);
}

static float Px_X(float x) {
    return (x + slideX) * uiScale;
}

static float Px_Y(float y) {
    return y * uiScale;
}

static float Anim_Since(Uint64 at) {
    return at ? (float)(SDL_GetTicks() - at) / 1000.0f : 99.0f;
}

static Uint64 Anim_Now(void) {
    return SDL_max(SDL_GetTicks(), 1);
}

static float Roll_Get(const char* key, float goal, bool fromZero) {
    roll_t* r = NULL;
    float t, e, shown;
    int i;

    for (i = 0; i < rollCount && !r; i++) {
        if (!SDL_strcmp(rolls[i].key, key)) {
            r = &rolls[i];
        }
    }
    if (!r) {
        r = &rolls[rollCount < ROLL_MAX ? rollCount++ : (int)(SDL_GetTicks() % ROLL_MAX)];
        SDL_strlcpy(r->key, key, sizeof(r->key));
        r->from = r->goal = fromZero ? 0.0f : goal;
        r->at = 0;
    }
    t = SDL_min(Anim_Since(r->at) / 0.7f, 1.0f);
    e = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
    shown = r->from + (r->goal - r->from) * e;
    if (goal != r->goal) {
        r->from = shown;
        r->goal = goal;
        r->at = Anim_Now();
        rollUntil = r->at + 750;
    }
    return shown;
}

static int Roll_Int(const char* key, int goal, bool fromZero) {
    return (int)SDL_roundf(Roll_Get(key, (float)goal, fromZero));
}

static void Toast(const char* text) {
    int i;

    for (i = TOAST_MAX - 1; i > 0; i--) {
        toasts[i] = toasts[i - 1];
    }
    SDL_strlcpy(toasts[0].text, text, sizeof(toasts[0].text));
    toasts[0].at = Anim_Now();
    toasts[0].y = -1.0f;
}

static bool Glide(float* value, float goal, float rate, float snap) {
    float d = goal - *value;

    if (SDL_fabsf(d) <= snap) {
        *value = goal;
        return false;
    }
    *value += d * SDL_min(1.0f, rate);
    return true;
}

static bool Toast_Update(float dt) {
    bool moving = false;
    int i, slot = 0;

    for (i = 0; i < TOAST_MAX; i++) {
        float goal = TOP_MID * 2.0f + 12.0f + (float)slot * (TOAST_H + 8.0f);

        if (!toasts[i].at) {
            continue;
        }
        if (Anim_Since(toasts[i].at) >= TOAST_LIFE) {
            toasts[i].at = 0;
            continue;
        }
        if (toasts[i].y < 0.0f) {
            toasts[i].y = goal;
        }
        Glide(&toasts[i].y, goal, dt * 12.0f, 0.05f);
        moving = true;
        slot++;
#ifdef LAUNCHER_SHOT
        if (SDL_getenv("LAUNCHER_TOAST")) {
            toasts[i].at = SDL_GetTicks() - 1000;
            toasts[i].y = goal;
            moving = false;
        }
#endif
    }
    return moving;
}

static void Draw_Rect(float x, float y, float w, float h, Uint32 rgba) {
    SDL_FRect r;

    rgba = Col_Fade(rgba);
    r.x = SDL_roundf(Px_X(x));
    r.y = SDL_roundf(Px_Y(y));
    r.w = SDL_roundf(Px_X(x + w)) - r.x;
    r.h = SDL_roundf(Px_Y(y + h)) - r.y;
    Draw_Color(rgba);
    SDL_RenderFillRect(renderer, &r);
}

static void Draw_Hair(float x, float y, float w, Uint32 rgba) {
    Draw_Rect(x, SDL_floorf(y * uiScale) / uiScale, w, SDL_max(1.0f, SDL_floorf(uiScale)) / uiScale, rgba);
}

static Uint32 Col_Mix(Uint32 a, Uint32 b, float t) {
    Uint32 out = 0;
    int shift;

    for (shift = 24; shift >= 0; shift -= 8) {
        float ca = (float)((a >> shift) & 255), cb = (float)((b >> shift) & 255);

        out |= (Uint32)(ca + (cb - ca) * t + 0.5f) << shift;
    }
    return out;
}

static Uint32 Col_Alpha(Uint32 rgba, float alpha) {
    return (rgba & 0xFFFFFF00u) | (Uint32)((float)(rgba & 255) * alpha + 0.5f);
}

static bool shapeFlat;

static void Shape_Make(shape_t* s, float x, float y, float w, float h, float radius) {
    static const float start[4] = {180.0f, 270.0f, 0.0f, 90.0f};
    float x0, y0, x1, y1, r;
    float nx[SHAPE_MAX], ny[SHAPE_MAX];
    int steps, corner, i;

    x0 = SDL_roundf(Px_X(x));
    y0 = SDL_roundf(Px_Y(y));
    x1 = SDL_roundf(Px_X(x + w));
    y1 = SDL_roundf(Px_Y(y + h));
    r = SDL_min(radius * uiScale, SDL_min(x1 - x0, y1 - y0) * 0.5f);

    if (r < 1.0f) {
        r = 0.0f;
    }
    steps = r > 0.0f ? SDL_clamp((int)SDL_ceilf(r * 0.6f), 2, (SHAPE_MAX / 4) - 1) : 0;
    s->n = 0;
    for (corner = 0; corner < 4; corner++) {
        float turn = shapeFlat && corner >= 2 ? 0.0f : r;
        float cx = corner == 0 || corner == 3 ? x0 + turn : x1 - turn;
        float cy = corner < 2 ? y0 + turn : y1 - turn;

        for (i = 0; i <= (turn > 0.0f ? steps : 0); i++) {
            float a = (start[corner] + (steps ? 90.0f * (float)i / (float)steps : 0.0f)) * SDL_PI_F / 180.0f;
            float px = cx + turn * SDL_cosf(a), py = cy + turn * SDL_sinf(a);

            if (s->n > 0 && SDL_fabsf(px - s->x[s->n - 1]) < 0.01f && SDL_fabsf(py - s->y[s->n - 1]) < 0.01f) {
                continue;
            }
            s->x[s->n] = px;
            s->y[s->n] = py;
            s->n++;
        }
    }
    if (s->n > 2 && SDL_fabsf(s->x[s->n - 1] - s->x[0]) < 0.01f && SDL_fabsf(s->y[s->n - 1] - s->y[0]) < 0.01f) {
        s->n--;
    }
    for (i = 0; i < s->n; i++) {
        int j = (i + 1) % s->n;
        float dx = s->x[j] - s->x[i], dy = s->y[j] - s->y[i], len = SDL_sqrtf(dx * dx + dy * dy);

        nx[i] = len > 0.0f ? dy / len : 0.0f;
        ny[i] = len > 0.0f ? -dx / len : 0.0f;
    }
    for (i = 0; i < s->n; i++) {
        int k = (i + s->n - 1) % s->n;
        float d = 1.0f + nx[k] * nx[i] + ny[k] * ny[i];

        s->mx[i] = d > 0.01f ? (nx[k] + nx[i]) / d : nx[i];
        s->my[i] = d > 0.01f ? (ny[k] + ny[i]) / d : ny[i];
    }
}

static void Mesh_Point(mesh_t* m, float x, float y, Uint32 rgba, float alpha) {
    SDL_Vertex* v = &m->v[m->nv++];

    v->position.x = x;
    v->position.y = y;
    v->color.r = (float)((rgba >> 24) & 255) / 255.0f;
    v->color.g = (float)((rgba >> 16) & 255) / 255.0f;
    v->color.b = (float)((rgba >> 8) & 255) / 255.0f;
    v->color.a = (float)(rgba & 255) / 255.0f * alpha;
    v->tex_coord.x = 0.0f;
    v->tex_coord.y = 0.0f;
}

static void Mesh_Tri(mesh_t* m, int a, int b, int c) {
    m->idx[m->ni++] = a;
    m->idx[m->ni++] = b;
    m->idx[m->ni++] = c;
}

static void Mesh_Ring(mesh_t* m, const shape_t* s, float da, float aa, float db, float ab, Uint32 rgba) {
    int base = m->nv, i;

    for (i = 0; i < s->n; i++) {
        Mesh_Point(m, s->x[i] + s->mx[i] * da, s->y[i] + s->my[i] * da, rgba, aa);
        Mesh_Point(m, s->x[i] + s->mx[i] * db, s->y[i] + s->my[i] * db, rgba, ab);
    }
    for (i = 0; i < s->n; i++) {
        int a = base + i * 2, b = base + (i + 1) % s->n * 2;

        Mesh_Tri(m, a, b, b + 1);
        Mesh_Tri(m, a, b + 1, a + 1);
    }
}

static void Mesh_Fill(mesh_t* m, const shape_t* s, Uint32 rgba) {
    float cx = 0.0f, cy = 0.0f;
    int i;

    m->nv = m->ni = 0;
    for (i = 0; i < s->n; i++) {
        cx += s->x[i];
        cy += s->y[i];
    }
    Mesh_Point(m, cx / (float)s->n, cy / (float)s->n, rgba, 1.0f);
    for (i = 0; i < s->n; i++) {
        Mesh_Point(m, s->x[i] - s->mx[i] * 0.5f, s->y[i] - s->my[i] * 0.5f, rgba, 1.0f);
    }
    for (i = 0; i < s->n; i++) {
        Mesh_Tri(m, 0, 1 + i, 1 + (i + 1) % s->n);
    }
    Mesh_Ring(m, s, -0.5f, 1.0f, 0.5f, 0.0f, rgba);
}

static void Draw_Round(float x, float y, float w, float h, float radius, Uint32 rgba) {
    shape_t s;
    mesh_t m;

    rgba = Col_Fade(rgba);
    if (w <= 0.0f || h <= 0.0f || !(rgba & 255)) {
        return;
    }
    Shape_Make(&s, x, y, w, h, radius);
    Mesh_Fill(&m, &s, rgba);
    SDL_RenderGeometry(renderer, NULL, m.v, m.nv, m.idx, m.ni);
}

static void Draw_RoundLine(float x, float y, float w, float h, float radius, Uint32 rgba) {
    shape_t s;
    mesh_t m;

    rgba = Col_Fade(rgba);
    if (w <= 0.0f || h <= 0.0f || !(rgba & 255)) {
        return;
    }
    Shape_Make(&s, x, y, w, h, radius);
    m.nv = m.ni = 0;
    Mesh_Ring(&m, &s, 0.5f, 0.0f, -0.5f, 1.0f, rgba);
    Mesh_Ring(&m, &s, -0.5f, 1.0f, -1.5f, 0.0f, rgba);
    SDL_RenderGeometry(renderer, NULL, m.v, m.nv, m.idx, m.ni);
}

static void Draw_ImageAt(const image_t* image, float x, float y, float w, float h, float alpha, bool snap) {
    SDL_FRect src, dst;
    float want, have;

    if (!image->tex || w <= 0.0f || h <= 0.0f) {
        return;
    }
    want = w / h;
    have = (float)image->w / (float)image->h;
    if (have > want) {
        src.h = (float)image->h;
        src.w = src.h * want;
        src.x = ((float)image->w - src.w) * 0.5f;
        src.y = 0.0f;
    } else {
        src.w = (float)image->w;
        src.h = src.w / want;
        src.x = 0.0f;
        src.y = ((float)image->h - src.h) * 0.5f;
    }
    alpha *= slideFade;
    if (snap) {
        dst.x = SDL_roundf(Px_X(x));
        dst.y = SDL_roundf(Px_Y(y));
        dst.w = SDL_roundf(Px_X(x + w)) - dst.x;
        dst.h = SDL_roundf(Px_Y(y + h)) - dst.y;
    } else {
        dst.x = Px_X(x);
        dst.y = Px_Y(y);
        dst.w = Px_X(x + w) - dst.x;
        dst.h = Px_Y(y + h) - dst.y;
    }
    SDL_SetTextureAlphaMod(image->tex, (Uint8)(alpha * 255.0f + 0.5f));
    SDL_RenderTexture(renderer, image->tex, image->w == (int)dst.w && image->h == (int)dst.h ? NULL : &src, &dst);
}

static void Draw_Image(const image_t* image, float x, float y, float w, float h, float alpha) {
    Draw_ImageAt(image, x, y, w, h, alpha, true);
}

static float cropX, cropY;

static void Draw_RoundCrop(const image_t* image, float x, float y, float w, float h, float radius, Uint32 rgba, float zoom, float anchor) {
    shape_t s;
    mesh_t m;
    float want, have, u0 = 0.0f, v0 = 0.0f, uw = 1.0f, vh = 1.0f, x0, y0, x1, y1;
    int i;

    rgba = Col_Fade(rgba);
    if (!image->tex || w <= 0.0f || h <= 0.0f || !(rgba & 255)) {
        return;
    }
    want = w / h;
    have = (float)image->w / (float)image->h;
    if (have > want) {
        uw = want / have;
        u0 = (1.0f - uw) * 0.5f;
    } else {
        vh = have / want;
        v0 = (1.0f - vh) * anchor;
    }
    u0 += uw * (1.0f - 1.0f / zoom) * 0.5f;
    v0 += vh * (1.0f - 1.0f / zoom) * 0.5f;
    uw /= zoom;
    vh /= zoom;
    u0 = SDL_clamp(u0 - cropX * uw / w, 0.0f, 1.0f - uw);
    v0 = SDL_clamp(v0 - cropY * vh / h, 0.0f, 1.0f - vh);
    Shape_Make(&s, x, y, w, h, radius);
    Mesh_Fill(&m, &s, rgba);
    x0 = SDL_roundf(Px_X(x));
    y0 = SDL_roundf(Px_Y(y));
    x1 = SDL_roundf(Px_X(x + w));
    y1 = SDL_roundf(Px_Y(y + h));
    for (i = 0; i < m.nv; i++) {
        float fx = SDL_clamp((m.v[i].position.x - x0) / (x1 - x0), 0.0f, 1.0f);
        float fy = SDL_clamp((m.v[i].position.y - y0) / (y1 - y0), 0.0f, 1.0f);

        m.v[i].tex_coord.x = u0 + fx * uw;
        m.v[i].tex_coord.y = v0 + fy * vh;
    }
    SDL_RenderGeometry(renderer, image->tex, m.v, m.nv, m.idx, m.ni);
}

static void Draw_Shade(float x, float y, float w, float h, float from, float to, bool down) {
    SDL_Vertex v[(SHADE_STEPS + 1) * 2];
    int idx[SHADE_STEPS * 6], i, k;

    for (i = 0; i <= SHADE_STEPS; i++) {
        float u = (float)i / SHADE_STEPS, a = (from + (to - from) * u * u * (3.0f - 2.0f * u)) * slideFade;

        for (k = 0; k < 2; k++) {
            SDL_Vertex* q = &v[i * 2 + k];

            q->position.x = Px_X(x + (down ? w * (float)k : w * u));
            q->position.y = Px_Y(y + (down ? h * u : h * (float)k));
            q->color.r = q->color.g = q->color.b = SHADE_INK;
            q->color.a = a;
            q->tex_coord.x = q->tex_coord.y = 0.0f;
        }
        if (i < SHADE_STEPS) {
            int* t = &idx[i * 6];

            t[0] = i * 2;
            t[1] = i * 2 + 1;
            t[2] = i * 2 + 2;
            t[3] = i * 2 + 1;
            t[4] = i * 2 + 3;
            t[5] = i * 2 + 2;
        }
    }
    SDL_RenderGeometry(renderer, NULL, v, (SHADE_STEPS + 1) * 2, idx, SHADE_STEPS * 6);
}

static void Draw_RoundZoom(const image_t* image, float x, float y, float w, float h, float radius, Uint32 rgba, float zoom) {
    Draw_RoundCrop(image, x, y, w, h, radius, rgba, zoom, 0.5f);
}

static void Draw_RoundImage(const image_t* image, float x, float y, float w, float h, float radius, Uint32 rgba) {
    Draw_RoundZoom(image, x, y, w, h, radius, rgba, 1.0f);
}

static void Draw_RoundMove(const image_t* image, float x, float y, float w, float h, float radius, Uint32 rgba, float dx, float dy) {
    cropX = dx;
    cropY = dy;
    shapeFlat = true;
    Draw_RoundImage(image, x, y, w, h, radius, rgba);
    shapeFlat = false;
    cropX = cropY = 0.0f;
}

static void Banner_Point(SDL_Vertex* v, float px, float py, const float* box, const float* uv, float alpha) {
    v->position.x = SDL_roundf(Px_X(px));
    v->position.y = SDL_roundf(Px_Y(py));
    v->color.r = v->color.g = v->color.b = 1.0f;
    v->color.a = alpha;
    v->tex_coord.x = uv[0] + (px - box[0]) / box[2] * uv[2];
    v->tex_coord.y = uv[1] + (py - box[1]) / box[3] * uv[3];
}

static void Draw_Banner(const image_t* image, float x, float y, float w, float h, float radius, float alpha, float span) {
    const float box[4] = {x, y, w * span, h};
    const float solid = x + w * 0.22f, gone = x + w * 0.64f;
    float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f}, have;
    SDL_Vertex v[24];
    int idx[64], nv = 1, ni = 0, i, steps = 5;

    alpha *= slideFade;
    if (!image->tex || w <= 0.0f || h <= 0.0f || alpha <= 0.0f) {
        return;
    }
    have = (float)image->w / (float)image->h;
    if (have > w * span / h) {
        uv[2] = w * span / h / have;
        uv[0] = (1.0f - uv[2]) * 0.5f;
    } else {
        uv[3] = have / (w * span / h);
        uv[1] = (1.0f - uv[3]) * 0.3f;
    }
    radius = SDL_min(radius, h * 0.5f);
    Banner_Point(&v[0], x + radius, y + h * 0.5f, box, uv, alpha);
    for (i = 0; i <= steps; i++) {
        float a = SDL_PI_F * (1.5f - 0.5f * (float)i / (float)steps);

        Banner_Point(&v[nv++], x + radius + radius * SDL_cosf(a), y + radius + radius * SDL_sinf(a), box, uv, alpha);
    }
    for (i = 0; i <= steps; i++) {
        float a = SDL_PI_F * (1.0f - 0.5f * (float)i / (float)steps);

        Banner_Point(&v[nv++], x + radius + radius * SDL_cosf(a), y + h - radius + radius * SDL_sinf(a), box, uv, alpha);
    }
    for (i = 1; i < nv - 1; i++) {
        idx[ni++] = 0;
        idx[ni++] = i;
        idx[ni++] = i + 1;
    }
    Banner_Point(&v[nv], x + radius, y, box, uv, alpha);
    Banner_Point(&v[nv + 1], solid, y, box, uv, alpha);
    Banner_Point(&v[nv + 2], gone, y, box, uv, 0.0f);
    Banner_Point(&v[nv + 3], x + radius, y + h, box, uv, alpha);
    Banner_Point(&v[nv + 4], solid, y + h, box, uv, alpha);
    Banner_Point(&v[nv + 5], gone, y + h, box, uv, 0.0f);
    for (i = 0; i < 2; i++) {
        idx[ni++] = nv + i;
        idx[ni++] = nv + i + 1;
        idx[ni++] = nv + i + 4;
        idx[ni++] = nv + i;
        idx[ni++] = nv + i + 4;
        idx[ni++] = nv + i + 3;
    }
    nv += 6;
    SDL_RenderGeometry(renderer, image->tex, v, nv, idx, ni);
}

static void Draw_Spin(const image_t* image, float x, float y, float angle, Uint32 rgba) {
    SDL_FRect dst;

    if (!image->tex) {
        return;
    }
    rgba = Col_Fade(rgba);
    dst.x = SDL_roundf(Px_X(x));
    dst.y = SDL_roundf(Px_Y(y));
    dst.w = (float)image->w;
    dst.h = (float)image->h;
    SDL_SetTextureColorMod(image->tex, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
    SDL_SetTextureAlphaMod(image->tex, (Uint8)rgba);
    SDL_RenderTextureRotated(renderer, image->tex, NULL, &dst, angle, NULL, SDL_FLIP_NONE);
}

static void Draw_Icon(const image_t* image, float x, float y, float size, Uint32 rgba) {
    SDL_FRect dst;

    if (!image->tex) {
        return;
    }
    rgba = Col_Fade(rgba);
    dst.x = SDL_roundf(Px_X(x));
    dst.y = SDL_roundf(Px_Y(y));
    dst.w = SDL_roundf(Px_X(x + size)) - dst.x;
    dst.h = SDL_roundf(Px_Y(y + size)) - dst.y;
    SDL_SetTextureColorMod(image->tex, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
    SDL_SetTextureAlphaMod(image->tex, (Uint8)rgba);
    SDL_RenderTexture(renderer, image->tex, NULL, &dst);
}
