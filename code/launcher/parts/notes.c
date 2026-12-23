static float Hub_Hit(int kind, int index, const char* id, float x, float y, float w, float h);

static unsigned char noteInk[NOTES_RUN];
static int noteDeep;

static bool Notes_Whole(const char* p, size_t n) {
    size_t i;

    while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == '\r')) {
        n--;
    }
    if (n < 5 || SDL_strncmp(p, "**", 2) || SDL_strncmp(p + n - 2, "**", 2)) {
        return false;
    }
    for (i = 2; i + 2 < n; i++) {
        if (p[i] == '*') {
            return false;
        }
    }
    return true;
}

static int Notes_Line(const char** cursor, char* line, size_t size, const char** text) {
    const char* p = *cursor;
    const char* end = strchr(p, '\n');
    const char* link = NULL;
    size_t n = end ? (size_t)(end - p) : strlen(p), i = 0, o = 0;
    int kind = LINE_TEXT;
    bool bold = false, code = false;

    *cursor = p + n + (end ? 1 : 0);
    *text = line;
    while (i < n && (p[i] == ' ' || p[i] == '\t')) {
        i++;
    }
    noteDeep = (int)SDL_min(i / 2, 3);
    if (i < n && p[i] == '#') {
        kind = LINE_HEAD;
        while (i < n && (p[i] == '#' || p[i] == ' ')) {
            i++;
        }
    } else if (i + 1 < n && (p[i] == '-' || p[i] == '*') && p[i + 1] == ' ') {
        kind = LINE_BULLET;
        i += 2;
    } else if (Notes_Whole(p + i, n - i)) {
        kind = LINE_TITLE;
    }
    for (; i < n && o < size - 1; i++) {
        if (p[i] == '`') {
            code = !code;
            continue;
        }
        if (p[i] == '\r') {
            continue;
        }
        if (!code && p[i] == '*') {
            if (i + 1 < n && p[i + 1] == '*') {
                bold = !bold;
                i++;
            }
            continue;
        }
        if (!code && !link && p[i] == '[') {
            const char* close = memchr(p + i, ']', n - i);

            if (close && close + 1 < p + n && close[1] == '(' && memchr(close, ')', (size_t)(p + n - close))) {
                link = close;
                continue;
            }
        }
        if (p + i == link) {
            i = (size_t)((const char*)memchr(link, ')', (size_t)(p + n - link)) - p);
            link = NULL;
            continue;
        }
        if (o < NOTES_RUN) {
            noteInk[o] = (unsigned char)(code ? INK_CODE : bold ? INK_BOLD : INK_PLAIN);
        }
        line[o++] = p[i];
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

static int Rich_Run(int from, int to) {
    int end = from + 1;

    while (end < to && noteInk[end] == noteInk[from]) {
        end++;
    }
    return end;
}

static float Rich_Pad(const char* line, int at, int beside) {
    return noteInk[at] == INK_CODE && (beside < 0 || !line[beside] || noteInk[beside] != INK_CODE) ? NOTES_PAD : 0.0f;
}

static float Rich_Width(const char* line, int from, int to) {
    float w = 0.0f;

    while (from < to) {
        int end = Rich_Run(from, to);

        w += Text_Width(noteInk[from] == INK_BOLD ? FONT_NOTEB : FONT_NOTE, line + from, end - from);
        w += Rich_Pad(line, from, from - 1) + Rich_Pad(line, end - 1, end);
        from = end;
    }
    return w;
}

static float Rich_Copy(const char* line, int from, float x, float y, float w) {
    char code[sizeof(hubHits[0].id)];
    int start = from, end = from;

    while (start > 0 && noteInk[start - 1] == INK_CODE) {
        start--;
    }
    while (line[end] && noteInk[end] == INK_CODE) {
        end++;
    }
    if (end - start >= (int)sizeof(code)) {
        return 0.0f;
    }
    SDL_strlcpy(code, line + start, (size_t)(end - start) + 1);
    return Hub_Hit(HIT_COMMAND, 0, code, x, y, w, NOTES_LINE);
}

static void Rich_Draw(const char* line, int from, int to, float x, float y) {
    if (y + NOTES_LINE < hubClipTop || y > hubClipBottom) {
        return;
    }
    while (from < to) {
        int end = Rich_Run(from, to), font = noteInk[from] == INK_BOLD ? FONT_NOTEB : FONT_NOTE;
        float w = Rich_Width(line, from, end);

        if (noteInk[from] == INK_CODE) {
            Draw_Round(x, y + 2.0f, w, NOTES_LINE - 4.0f, 5.0f, Col_Alpha(COL_WHITE, 0.10f + 0.12f * Rich_Copy(line, from, x, y, w)));
        }
        Draw_Text(font, x + Rich_Pad(line, from, from - 1), y + (NOTES_LINE - Font_Height(font)) * 0.5f, noteInk[from] == INK_PLAIN ? COL_W85 : COL_WHITE, line + from,
                  end - from);
        x += w;
        from = end;
    }
}

static float Draw_Rich(float x, float y, float width, const char* line) {
    int at = 0, len = (int)SDL_min(strlen(line), NOTES_RUN - 1);

    while (at < len) {
        int fit = at, p = at;
        float used = 0.0f;

        while (p < len) {
            int word = (int)(Wrap_Unit(line + p) - line);
            float w = Rich_Width(line, fit, word);

            if (used + w > width) {
                if (fit == at) {
                    fit = (int)(Wrap_Split(FONT_NOTE, line + at, line + word, width) - line);
                }
                break;
            }
            used += w;
            fit = p = word;
            while (line[p] == ' ') {
                p++;
            }
        }
        Rich_Draw(line, at, fit, x, y);
        y += NOTES_LINE;
        at = fit;
        while (line[at] == ' ') {
            at++;
        }
    }
    return y;
}

static float Notes_Side(const char* title, float x, float from, float to) {
    float h = 26.0f, y = SDL_clamp(hubClipTop + 24.0f, from, SDL_max(from, to - h));

    if (title[0]) {
        Draw_CapsFit(FONT_BRAND, x, y + h * 0.5f - 1.0f, COL_WHITE, title, TRACK_CAPS, NOTES_SIDE - 20.0f);
        return SDL_max(to, from + h);
    }
    return to;
}

static const char* Notes_Span(const char** stop) {
    const char* p = langNotes[lang][0] ? langNotes[lang] : latestNotes;
    const char* q = langNotes[lang][0] ? "" : latestNotes;
    const char* text;
    char line[64];

    *stop = NULL;
    while (*q) {
        const char* at = q;

        if (Notes_Line(&q, line, sizeof(line), &text) == LINE_HEAD && !SDL_strcasecmp(text, "English")) {
            if (lang != LANG_ES) {
                return q;
            }
            *stop = at;
            break;
        }
    }
    return p;
}

static float Draw_Notes(float x, float y, float width) {
    static char line[NOTES_RUN];
    char title[64] = "";
    const char *stop, *text, *p = Notes_Span(&stop), *q = p;
    float left = x, from = y, w;
    bool first = true;

    while (*q && q != stop && left == x) {
        left += Notes_Line(&q, line, sizeof(line), &text) == LINE_TITLE ? NOTES_SIDE : 0.0f;
    }
    w = SDL_min(width - (left - x), NOTES_W);
    while (*p && p != stop) {
        int kind = Notes_Line(&p, line, sizeof(line), &text);
        float deep = (float)noteDeep * 18.0f;

        if (kind == LINE_BLANK || (kind == LINE_HEAD && !SDL_strcasecmp(text, "Changelog"))) {
            continue;
        }
        if (kind == LINE_HEAD || kind == LINE_TITLE) {
            y = Notes_Side(title, x, from, y);
            title[0] = '\0';
            if (!first) {
                Draw_Hair(x, y + 16.0f, width, COL_P4);
                y += 34.0f;
            }
        }
        switch (kind) {
            case LINE_HEAD:
                y = Draw_Wrapped(FONT_PANEL, x, y, width, 28.0f, COL_WHITE, text) + 8.0f;
                break;
            case LINE_TITLE:
                SDL_strlcpy(title, text, sizeof(title));
                from = y;
                break;
            case LINE_BULLET:
                Draw_Round(left + deep + 1.0f, y + NOTES_LINE * 0.5f - 2.5f, 5.0f, 5.0f, 2.5f, noteDeep ? COL_W40 : COL_W70);
                y = Draw_Rich(left + deep + 18.0f, y, w - deep - 18.0f, text) + 5.0f;
                break;
            default:
                y = Draw_Rich(left, y, w, text) + 7.0f;
                break;
        }
        first = false;
    }
    return Notes_Side(title, x, from, y);
}
