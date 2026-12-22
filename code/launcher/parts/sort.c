static float Hub_Hit(int kind, int index, const char* id, float x, float y, float w, float h);

static bool Sort_Rises(int list, int col) {
    switch (list) {
        case SORT_SERVERS:
            return col != 1;
        case SORT_LOCAL:
            return col == 0;
        case SORT_CLANS:
            return col <= 1;
        case SORT_ROSTER:
            return col <= 1 || col == 4;
        default:
            return col == SORT_NAME;
    }
}

static int Sort_Sign(int list) {
    return sortBy[list].flip ? -1 : 1;
}

static int Sort_Floats(float a, float b) {
    return a < b ? -1 : a > b ? 1 : 0;
}

static int Name_Order(const char* a, const char* b) {
    char x[128], y[128];

    Server_Name(a, x, sizeof(x));
    Server_Name(b, y, sizeof(y));
    return SDL_strcasecmp(x, y);
}

static void Sort_Mark(float x, float mid, bool rising, Uint32 rgba) {
    Draw_Spin(&iconSort, x, mid - SORT_ICON * 0.5f, rising ? 0.0f : 180.0f, rgba);
}

static void Sort_Head(int list, int col, float x, float w, float ty, int align, const char* text) {
    const sortBy_t* s = &sortBy[list];
    bool on = s->col == col;
    float tw = Caps_Width(FONT_HUB_MONO, text, 1.6f), tx, ax, hot;
    Uint32 ink;

    tx = align == 0 ? x : align == 1 ? x + (w - tw) * 0.5f : x + w - tw;
    ax = align == 2 ? tx - SORT_ICON - 6.0f : tx + tw + 6.0f;
    hot = Hub_Hit(HIT_SORT, list * 16 + col, "", SDL_min(tx, ax) - 6.0f, ty + 2.0f, tw + SORT_ICON + 18.0f, 26.0f);
    ink = on ? tone.ink : Col_Mix(tone.ink2, tone.ink, hot * 0.7f);
    Draw_Caps(FONT_HUB_MONO, tx, ty + 10.0f, ink, text, 1.6f);
    if (on) {
        Sort_Mark(ax, ty + 10.0f, Sort_Rises(list, col) != s->flip, ink);
    } else if (hot > 0.0f) {
        Sort_Mark(ax, ty + 10.0f, Sort_Rises(list, col), Col_Alpha(tone.ink2, hot * 0.8f));
    }
}
