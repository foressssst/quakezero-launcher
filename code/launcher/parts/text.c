static Uint32 Text_Code(const char** text) {
    const unsigned char* p = (const unsigned char*)*text;
    Uint32 c = *p++;

    if (c >= 0xf0 && p[0] && p[1] && p[2]) {
        c = ((c & 0x07) << 18) | ((Uint32)(p[0] & 0x3f) << 12) | ((Uint32)(p[1] & 0x3f) << 6) | (p[2] & 0x3f);
        p += 3;
    } else if (c >= 0xe0 && p[0] && p[1]) {
        c = ((c & 0x0f) << 12) | ((Uint32)(p[0] & 0x3f) << 6) | (p[1] & 0x3f);
        p += 2;
    } else if (c >= 0xc0 && p[0]) {
        c = ((c & 0x1f) << 6) | (p[0] & 0x3f);
        p += 1;
    }
    *text = (const char*)p;
    return c;
}

static int Utf8_Put(char* out, Uint32 c) {
    if (c < 0x80) {
        out[0] = (char)c;
        return 1;
    }
    if (c < 0x800) {
        out[0] = (char)(0xc0 | (c >> 6));
        out[1] = (char)(0x80 | (c & 0x3f));
        return 2;
    }
    if (c < 0x10000) {
        out[0] = (char)(0xe0 | (c >> 12));
        out[1] = (char)(0x80 | ((c >> 6) & 0x3f));
        out[2] = (char)(0x80 | (c & 0x3f));
        return 3;
    }
    out[0] = (char)(0xf0 | (c >> 18));
    out[1] = (char)(0x80 | ((c >> 12) & 0x3f));
    out[2] = (char)(0x80 | ((c >> 6) & 0x3f));
    out[3] = (char)(0x80 | (c & 0x3f));
    return 4;
}

static Uint32 Upper_Cp(Uint32 c) {
    if (c >= 'a' && c <= 'z') {
        return c - 32;
    }
    if (c < 0xe0) {
        return c;
    }
    if (c <= 0xfe) {
        return c == 0xf7 ? c : c - 32;
    }
    if (c == 0xff) {
        return 0x178;
    }
    if (c <= 0x17f) {
        if (c == 0x138 || c == 0x149 || c == 0x17f) {
            return c;
        }
        if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e)) {
            return (c & 1) ? c : c - 1;
        }
        return (c & 1) ? c - 1 : c;
    }
    if (c >= 0x3b1 && c <= 0x3cb) {
        return c == 0x3c2 ? 0x3a3 : c - 0x20;
    }
    if (c == 0x3ac) {
        return 0x386;
    }
    if (c >= 0x3ad && c <= 0x3af) {
        return c - 0x25;
    }
    if (c == 0x3cc) {
        return 0x38c;
    }
    if (c == 0x3cd || c == 0x3ce) {
        return c - 0x3f;
    }
    if (c >= 0x430 && c <= 0x44f) {
        return c - 0x20;
    }
    if (c >= 0x450 && c <= 0x45f) {
        return c - 0x50;
    }
    if ((c >= 0x460 && c <= 0x481) || (c >= 0x48a && c <= 0x4bf) || (c >= 0x4d0 && c <= 0x52f) || (c >= 0x1e00 && c <= 0x1e95) ||
        (c >= 0x1ea0 && c <= 0x1eff)) {
        return (c & 1) ? c - 1 : c;
    }
    if (c >= 0x4c1 && c <= 0x4ce) {
        return (c & 1) ? c : c - 1;
    }
    if (c >= 0x561 && c <= 0x586) {
        return c - 0x30;
    }
    if (c >= 0xff41 && c <= 0xff5a) {
        return c - 0x20;
    }
    return c;
}

static int Text_Next(const char** text) {
    Uint32 c = Text_Code(text);

    switch (c) {
        case 0x2018:
        case 0x2019:
            return '\'';
        case 0x201c:
        case 0x201d:
            return '"';
        case 0x2013:
        case 0x2014:
            return '-';
        case 0x2022:
            return 0xb7;
        case 0x2026:
            return '.';
        case 0x2192:
            return '>';
        default:
            break;
    }
    return c < 32 ? '?' : (int)c;
}

static float Text_Width(int fontIndex, const char* text, int bytes) {
    const char* end = bytes < 0 ? text + strlen(text) : text + bytes;
    float w = 0.0f;
    int count = 0;

    if (!fontsReady) {
        return (float)(end - text) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    }
    while (text < end && *text) {
        SDL_Texture* tex;

        w += Glyph_Get(fontIndex, (Uint32)Text_Next(&text), &tex)->advance;
        count++;
    }
    if (count > 1) {
        w += (float)(count - 1) * textTrack * uiScale;
    }
    return w / uiScale;
}

static const char* Text_Upper(const char* text) {
    static char out[4][192];
    static int slot;
    char* o = out[slot = (slot + 1) & 3];
    size_t n = 0;

    while (*text) {
        const char* start = text;
        Uint32 c = Text_Code(&text);
        Uint32 u = Upper_Cp(c);
        size_t len = (size_t)(text - start);
        char enc[4];

        if (n + len >= sizeof(out[0])) {
            break;
        }
        if (u != c && (size_t)Utf8_Put(enc, u) == len) {
            SDL_memcpy(o + n, enc, len);
        } else {
            SDL_memcpy(o + n, start, len);
        }
        n += len;
    }
    o[n] = 0;
    return o;
}

static const char* Text_Fit(int fontIndex, const char* text, float width) {
    static char out[512];
    int n = (int)strlen(text), cut;
    float dots;

    if (Text_Width(fontIndex, text, n) <= width) {
        return text;
    }
    dots = Text_Width(fontIndex, "...", -1);
    while (n > 0 && Text_Width(fontIndex, text, n) + dots > width) {
        n--;
        while (n > 0 && ((unsigned char)text[n] & 0xc0) == 0x80) {
            n--;
        }
    }
    cut = n;
    while (cut > n / 2 && text[cut] != ' ') {
        cut--;
    }
    if (cut > n / 2) {
        n = cut;
    }
    while (n > 0 && (text[n - 1] == ' ' || text[n - 1] == ',' || text[n - 1] == '(' || text[n - 1] == ':' || text[n - 1] == '.')) {
        n--;
    }
    if (n > (int)sizeof(out) - 4) {
        n = (int)sizeof(out) - 4;
    }
    memcpy(out, text, (size_t)n);
    memcpy(out + n, "...", 4);
    return out;
}

static void Draw_Glyph(int fontIndex, Uint32 cp, float* px, float py, Uint32 rgba, SDL_Texture** last, bool track);

static void Draw_Text(int fontIndex, float x, float y, Uint32 rgba, const char* text, int bytes) {
    const char* end = bytes < 0 ? text + strlen(text) : text + bytes;
    font_t* font = &fonts[fontIndex];
    SDL_Texture* last = NULL;
    float px, py;

    Xf_Pick(x, y, 0.0f, 0.0f);
    rgba = Col_Fade(rgba);
    px = SDL_roundf(Px_X(x));
    py = SDL_roundf(Px_Y(y) + font->ascent * xfS);

    if (!fontsReady) {
        char line[256];

        SDL_snprintf(line, sizeof(line), "%.*s", (int)(end - text), text);
        Draw_Color(rgba);
        SDL_RenderDebugText(renderer, Px_X(x), Px_Y(y), line);
        return;
    }
    while (text < end && *text) {
        Uint32 cp = (Uint32)Text_Next(&text);

        Draw_Glyph(fontIndex, cp, &px, py, rgba, &last, true);
    }
}

static void Draw_Glyph(int fontIndex, Uint32 cp, float* px, float py, Uint32 rgba, SDL_Texture** last, bool track) {
    SDL_Texture* tex;
    const glyph_t* g = Glyph_Get(fontIndex, cp, &tex);
    const cell_t* cell;
    float base = SDL_floorf(*px);
    int shift = (int)((*px - base) * FONT_SHIFTS + 0.5f);

    if (shift >= FONT_SHIFTS) {
        shift = 0;
        base += 1.0f;
    }
    cell = &g->cells[shift];
    if (cell->w > 0 && cell->h > 0) {
        SDL_FRect src, dst;

        if (g->color) {
            *last = NULL;
            SDL_SetTextureColorMod(tex, 255, 255, 255);
            SDL_SetTextureAlphaMod(tex, (Uint8)rgba);
        } else if (tex != *last) {
            *last = tex;
            SDL_SetTextureColorMod(tex, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
            SDL_SetTextureAlphaMod(tex, (Uint8)rgba);
        }
        src.x = (float)cell->ax;
        src.y = (float)cell->ay;
        src.w = (float)cell->w;
        src.h = (float)cell->h;
        dst.x = base + (float)cell->ox * xfS;
        dst.y = py + (float)cell->oy * xfS;
        dst.w = src.w * xfS;
        dst.h = src.h * xfS;
        SDL_RenderTexture(renderer, tex, &src, &dst);
    }
    if (track || g->advance > 0.0f) {
        *px += (g->advance + textTrack * uiScale) * xfS;
    }
}

static int Hex_Digit(char c) {
    return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10;
}

static Uint32 Name_Readable(int r, int g, int b) {
    float lum = (0.299f * (float)r + 0.587f * (float)g + 0.114f * (float)b) / 255.0f;

    if (lum > 0.85f) {
        return 0;
    }
    if (lum > 0.55f) {
        float f = 0.55f / lum;

        r = (int)SDL_roundf((float)r * f);
        g = (int)SDL_roundf((float)g * f);
        b = (int)SDL_roundf((float)b * f);
    }
    return ((Uint32)r << 24) | ((Uint32)g << 16) | ((Uint32)b << 8) | 0xFFu;
}

static int Name_Code(const char* p, Uint32* col) {
    static const Uint32 digits[10] = {0x5a6d7d, 0xcc0000, 0x008800, 0x998800, 0x2855cc, 0x2b8f83, 0x8a2be2, 0, 0x5a6d7d, 0x606060};
    static const Uint32 letters[26] = {0xcc0000, 0xcc3600, 0xcc6600, 0xcc9500, 0x998800, 0x7a9500, 0x559500, 0x2e9500, 0x008800,
                                       0x00954a, 0x00956b, 0x00958c, 0x2b8f83, 0x0077b8, 0x0066cc, 0x2855cc, 0x2233cc, 0x4422cc,
                                       0x6622cc, 0x8a2be2, 0x8a2be2, 0xb02299, 0xb02277, 0xcc2255, 0,        0x606060};
    unsigned char c;
    Uint32 rgb;

    if (p[0] != '^' || !p[1]) {
        return 0;
    }
    c = (unsigned char)p[1];
    if (c == 'x' || c == 'X') {
        if (c == 'x' && SDL_isxdigit((unsigned char)p[2]) && SDL_isxdigit((unsigned char)p[3]) && SDL_isxdigit((unsigned char)p[4])) {
            *col = Name_Readable(Hex_Digit(p[2]) * 17, Hex_Digit(p[3]) * 17, Hex_Digit(p[4]) * 17);
            return 5;
        }
        return 0;
    }
    if (SDL_isdigit(c)) {
        rgb = digits[c - '0'];
    } else if (SDL_isalpha(c)) {
        rgb = letters[SDL_tolower(c) - 'a'];
    } else {
        return 0;
    }
    *col = rgb ? (rgb << 8) | 0xFFu : 0;
    return 2;
}

static void Name_Plain(const char* raw, char* out, size_t size) {
    size_t n = 0;
    Uint32 col;
    int skip;

    while (*raw == ' ') {
        raw++;
    }
    while (*raw) {
        const char* start = raw;
        size_t len;

        if ((skip = Name_Code(raw, &col)) > 0) {
            raw += skip;
            continue;
        }
        Text_Code(&raw);
        len = (size_t)(raw - start);
        if (n + len >= size) {
            break;
        }
        SDL_memcpy(out + n, start, len);
        n += len;
    }
    while (n > 0 && out[n - 1] == ' ') {
        n--;
    }
    out[n] = '\0';
}

static int Arabic_Forms(Uint32 c, Uint32* base) {
    static const Uint16 starts[42] = {0xfe80, 0xfe81, 0xfe83, 0xfe85, 0xfe87, 0xfe89, 0xfe8d, 0xfe8f, 0xfe93, 0xfe95, 0xfe99,
                                      0xfe9d, 0xfea1, 0xfea5, 0xfea9, 0xfeab, 0xfead, 0xfeaf, 0xfeb1, 0xfeb5, 0xfeb9, 0xfebd,
                                      0xfec1, 0xfec5, 0xfec9, 0xfecd, 0,      0,      0,      0,      0,      0,      0xfed1,
                                      0xfed5, 0xfed9, 0xfedd, 0xfee1, 0xfee5, 0xfee9, 0xfeed, 0xfeef, 0xfef1};
    static const Uint8 forms[42] = {1, 2, 2, 2, 2, 4, 2, 4, 2, 4, 4, 4, 4, 4, 2, 2, 2, 2, 4, 4, 4,
                                    4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 4};

    if (c < 0x621 || c > 0x64a) {
        return 0;
    }
    *base = starts[c - 0x621];
    return forms[c - 0x621];
}

static bool Rune_Mark(Uint32 c) {
    return (c >= 0x300 && c <= 0x36f) || (c >= 0x483 && c <= 0x489) || (c >= 0x591 && c <= 0x5bd) || (c >= 0x610 && c <= 0x61a) ||
           (c >= 0x64b && c <= 0x65f) || c == 0x670 || (c >= 0x6d6 && c <= 0x6ed) || (c >= 0x20d0 && c <= 0x20ff);
}

static bool Rune_Rtl(Uint32 c) {
    return (c >= 0x590 && c <= 0x8ff && !Rune_Mark(c)) || (c >= 0xfb1d && c <= 0xfdff) || (c >= 0xfe70 && c <= 0xfefc);
}

static bool Rune_Neutral(Uint32 c) {
    return c == ' ' || (c < 0x80 && !SDL_isalnum((int)c)) || (c >= 0xa0 && c <= 0xbf) || (c >= 0x2000 && c <= 0x2bff);
}

static int Arabic_Shape(nameRune_t* r, int n) {
    nameRune_t src[NAME_RUNES];
    Uint32 base = 0, other;
    int i, j, k, m = 0, forms;
    bool joinPrev, joinNext;

    SDL_memcpy(src, r, (size_t)n * sizeof(*r));
    for (i = 0; i < n; i++) {
        if (!src[i].cp) {
            continue;
        }
        r[m] = src[i];
        forms = src[i].cp == 0x640 ? 4 : Arabic_Forms(src[i].cp, &base);
        if (forms) {
            for (j = i - 1; j >= 0 && Rune_Mark(src[j].cp); j--) {
            }
            for (k = i + 1; k < n && Rune_Mark(src[k].cp); k++) {
            }
            joinPrev = forms >= 2 && j >= 0 && (src[j].cp == 0x640 || Arabic_Forms(src[j].cp, &other) == 4);
            joinNext = forms == 4 && k < n && (src[k].cp == 0x640 || Arabic_Forms(src[k].cp, &other) >= 2);
            if (src[i].cp == 0x644 && k < n &&
                (src[k].cp == 0x622 || src[k].cp == 0x623 || src[k].cp == 0x625 || src[k].cp == 0x627)) {
                r[m].cp = (src[k].cp == 0x622 ? 0xfef5 : src[k].cp == 0x623 ? 0xfef7 : src[k].cp == 0x625 ? 0xfef9 : 0xfefb) +
                          (joinPrev ? 1 : 0);
                src[k].cp = 0;
            } else if (src[i].cp != 0x640 && base) {
                r[m].cp = base + (forms == 4 && joinPrev && joinNext ? 3 : forms == 4 && joinNext ? 2 : joinPrev ? 1 : 0);
            }
        }
        m++;
    }
    return m;
}

static void Runes_Reorder(nameRune_t* r, int n) {
    nameRune_t tmp[NAME_RUNES];
    int i, j, end, last, k, o;

    for (i = 0; i < n;) {
        if (!Rune_Rtl(r[i].cp)) {
            i++;
            continue;
        }
        end = i + 1;
        for (j = i + 1; j < n; j++) {
            if (Rune_Rtl(r[j].cp) || (Rune_Mark(r[j].cp) && end == j)) {
                end = j + 1;
            } else if (!Rune_Neutral(r[j].cp) && !Rune_Mark(r[j].cp)) {
                break;
            }
        }
        SDL_memcpy(tmp, r + i, (size_t)(end - i) * sizeof(*r));
        o = i;
        for (last = end - i - 1; last >= 0; last = k - 1) {
            for (k = last; k > 0 && Rune_Mark(tmp[k].cp); k--) {
            }
            SDL_memcpy(r + o, tmp + k, (size_t)(last - k + 1) * sizeof(*r));
            o += last - k + 1;
        }
        i = end;
    }
}


static int Name_Runes(const char* raw, nameRune_t* out, int max) {
    Uint32 col = 0, code;
    int n = 0, skip, i;

    while (*raw && n < max) {
        Uint32 c;

        if ((skip = Name_Code(raw, &code)) > 0) {
            col = code;
            raw += skip;
            continue;
        }
        c = (Uint32)Text_Next(&raw);
        c = Upper_Cp(c);
        if (Glyph_Ignored(c)) {
            continue;
        }
        out[n].cp = c;
        out[n].col = col;
        n++;
    }
    while (n > 0 && out[n - 1].cp == ' ') {
        n--;
    }
    for (i = 0; i < n && out[i].cp == ' '; i++) {
    }
    if (i > 0) {
        SDL_memmove(out, out + i, (size_t)(n - i) * sizeof(*out));
        n -= i;
    }
    n = Arabic_Shape(out, n);
    Runes_Reorder(out, n);
    return n;
}

static float Runes_Width(int fontIndex, const nameRune_t* r, int n) {
    float w = 0.0f;
    int i;

    for (i = 0; i < n; i++) {
        SDL_Texture* tex;
        const glyph_t* g = Glyph_Get(fontIndex, r[i].cp, &tex);

        if (g->advance > 0.0f) {
            w += g->advance + textTrack * uiScale;
        }
    }
    return w / uiScale;
}

static void Draw_Runes(int fontIndex, float x, float y, Uint32 rgba, const nameRune_t* r, int n) {
    SDL_Texture* last = NULL;
    Uint32 lastCol = 0;
    float px, py;
    int i;

    if (!fontsReady) {
        return;
    }
    Xf_Pick(x, y, 0.0f, 0.0f);
    rgba = Col_Fade(rgba);
    px = SDL_roundf(Px_X(x));
    py = SDL_roundf(Px_Y(y) + fonts[fontIndex].ascent * xfS);
    for (i = 0; i < n; i++) {
        Uint32 col = r[i].col && !runePlain ? ((r[i].col & 0xFFFFFF00u) | (rgba & 0xFFu)) : rgba;

        if (col != lastCol) {
            lastCol = col;
            last = NULL;
        }
        Draw_Glyph(fontIndex, r[i].cp, &px, py, col, &last, false);
    }
}

static float Text_Mid(int fontIndex, float mid) {
    if (!fontsReady) {
        return mid - (float)SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * 0.5f;
    }
    return mid + (fonts[fontIndex].cap * 0.5f - fonts[fontIndex].ascent) / uiScale;
}

static float Font_Height(int fontIndex) {
    return fontsReady ? fonts[fontIndex].height / uiScale : (float)SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 4.0f;
}

static float Notes_Fade(float y, float lineH) {
    float mid = y + lineH * 0.5f, a = 1.0f, d;

    if (notesScroll > 0.5f) {
        d = (mid - notesTop) / 30.0f;
        a = d < a ? d : a;
    }
    if (notesHeight - notesView - notesScroll > 0.5f) {
        d = (notesLow - mid) / 30.0f;
        a = d < a ? d : a;
    }
    return a < 0.0f ? 0.0f : a;
}

static Uint32 Wrap_Peek(const char* s, const char** next) {
    const char* q = s;
    Uint32 c = SDL_StepUTF8(&q, NULL);

    *next = q > s ? q : s + 1;
    return c;
}

static bool Wrap_Cjk(Uint32 c) {
    return (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF) ||
           (c >= 0xFF00 && c <= 0xFFEF) || c >= 0x20000;
}

static bool Wrap_Closing(Uint32 c) {
    return c == 0x3001 || c == 0x3002 || c == 0x300D || c == 0x300F || c == 0x3011 || c == 0x30FC || c == 0xFF01 ||
           c == 0xFF09 || c == 0xFF0C || c == 0xFF0E || c == 0xFF1A || c == 0xFF1B || c == 0xFF1F;
}

static bool Wrap_Opening(Uint32 c) {
    return c == 0x300C || c == 0x300E || c == 0x3010 || c == 0xFF08;
}

static const char* Wrap_Unit(const char* p) {
    const char* q = p;
    const char* n;
    Uint32 c = Wrap_Peek(q, &n);

    if (Wrap_Cjk(c)) {
        while (Wrap_Opening(c) && *n) {
            q = n;
            c = Wrap_Peek(q, &n);
        }
        q = n;
    } else {
        while (*q && *q != ' ' && !Wrap_Cjk(c)) {
            q = n;
            c = *q ? Wrap_Peek(q, &n) : 0;
        }
        if (q == p) {
            return n;
        }
    }
    while (*q && Wrap_Closing(Wrap_Peek(q, &n))) {
        q = n;
    }
    return q;
}

static const char* Wrap_Split(int fontIndex, const char* text, const char* end, float width) {
    const char* fit = NULL;
    const char* q = text;
    const char* n;

    while (q < end) {
        Wrap_Peek(q, &n);
        if (fit && Text_Width(fontIndex, text, (int)(n - text)) > width) {
            break;
        }
        fit = n;
        q = n;
    }
    return fit ? fit : end;
}

static float Draw_Wrapped(int fontIndex, float x, float y, float width, float lineH, Uint32 rgba, const char* text) {
    while (*text) {
        const char* p = text;
        const char* fit = NULL;
        float fade;

        while (*p) {
            const char* word = Wrap_Unit(p);

            if (Text_Width(fontIndex, text, (int)(word - text)) > width) {
                if (!fit) {
                    fit = Wrap_Split(fontIndex, text, word, width);
                }
                break;
            }
            fit = word;
            p = word;
            while (*p == ' ') {
                p++;
            }
        }
        if (!fit) {
            fit = text + strlen(text);
        }
        fade = wrapPlain ? 1.0f : notesDry ? 0.0f : Notes_Fade(y, lineH);
        if (fade > 0.0f && (wrapPlain || (y + lineH > notesTop && y < notesLow))) {
            Draw_Text(fontIndex, x, y + (lineH - Font_Height(fontIndex)) * 0.5f, Col_Alpha(rgba, fade), text, (int)(fit - text));
        }
        y += lineH;
        text = fit;
        while (*text == ' ') {
            text++;
        }
    }
    return y;
}

static float Draw_Para(int fontIndex, float x, float y, float width, float lineH, Uint32 rgba, const char* text) {
    char part[1024];
    const char *end, *start = text;

    wrapPlain = true;
    for (;;) {
        size_t n, i, o = 0;

        end = strchr(text, '\n');
        n = end ? (size_t)(end - text) : strlen(text);
        for (i = 0; i < n && o < sizeof(part) - 1; i++) {
            if (text[i] != '\r') {
                part[o++] = text[i];
            }
        }
        part[o] = '\0';
        y = o || (!end && text == start) ? Draw_Wrapped(fontIndex, x, y, width, lineH, rgba, part) : y + lineH * 0.5f;
        if (!end) {
            break;
        }
        text = end + 1;
    }
    wrapPlain = false;
    return y;
}

static int Notes_Line(const char** cursor, char* line, size_t size, const char** text) {
    const char* p = *cursor;
    const char* end = strchr(p, '\n');
    size_t n = end ? (size_t)(end - p) : strlen(p);
    size_t i = 0, o = 0;
    int kind = LINE_TEXT;

    *cursor = p + n + (end ? 1 : 0);
    *text = line;
    while (i < n && (p[i] == ' ' || p[i] == '\t')) {
        i++;
    }
    if (i < n && p[i] == '#') {
        kind = LINE_HEAD;
        while (i < n && (p[i] == '#' || p[i] == ' ')) {
            i++;
        }
    } else if (i + 1 < n && (p[i] == '-' || p[i] == '*') && p[i + 1] == ' ') {
        kind = LINE_BULLET;
        i += 2;
    }
    for (; i < n && o < size - 1; i++) {
        if (p[i] == '[') {
            const char* close = memchr(p + i, ']', n - i);
            const char* stop = close && close + 1 < p + n && close[1] == '(' ? memchr(close, ')', (size_t)(p + n - close)) : NULL;

            if (stop) {
                for (i++; p + i < close && o < size - 1; i++) {
                    if (p[i] != '*' && p[i] != '`') {
                        line[o++] = p[i];
                    }
                }
                i = (size_t)(stop - p);
                continue;
            }
        }
        if (p[i] != '\r' && p[i] != '*' && p[i] != '`') {
            line[o++] = p[i];
        }
    }
    while (o > 0 && line[o - 1] == ' ') {
        o--;
    }
    line[o] = '\0';
    if (!o || (o >= 3 && strspn(line, "-") == o)) {
        return LINE_BLANK;
    }
    return kind;
}

static float Draw_Notes(float x, float y, float width, float alpha) {
    char line[512];
    const char* p = langNotes[lang][0] ? langNotes[lang] : latestNotes;
    const char* q = langNotes[lang][0] ? "" : latestNotes;
    const char* end = NULL;
    const char* text;
    bool first = true;

    while (*q) {
        const char* at = q;

        if (Notes_Line(&q, line, sizeof(line), &text) == LINE_HEAD && !SDL_strcasecmp(text, "English")) {
            if (lang != LANG_ES) {
                p = q;
            } else {
                end = at;
            }
            break;
        }
    }
    while (*p && p != end) {
        switch (Notes_Line(&p, line, sizeof(line), &text)) {
            case LINE_BLANK:
                continue;
            case LINE_HEAD:
                if (!SDL_strcasecmp(text, "Changelog")) {
                    continue;
                }
                textTrack = TRACK_CAPS;
                y = Draw_Wrapped(FONT_BRAND, x, y + (first ? 0.0f : 22.0f), width, 28.0f, Col_Alpha(COL_WHITE, alpha), Text_Upper(text)) + 6.0f;
                textTrack = 0.0f;
                break;
            case LINE_BULLET:
                if (!notesDry) {
                    Draw_Round(x + 1.0f, y + NOTES_LINE * 0.5f - 3.0f, 6.0f, 6.0f, 3.0f, Col_Alpha(COL_W40, alpha * Notes_Fade(y, NOTES_LINE)));
                }
                y = Draw_Wrapped(FONT_BODY, x + 20.0f, y, width - 20.0f, NOTES_LINE, Col_Alpha(COL_W85, alpha), text) + 8.0f;
                break;
            default:
                y = Draw_Wrapped(FONT_BODY, x, y, width, NOTES_LINE, Col_Alpha(COL_W85, alpha), text) + 8.0f;
                break;
        }
        first = false;
    }
    return y;
}
