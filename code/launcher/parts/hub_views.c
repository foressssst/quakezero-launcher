#define CARD_R (hubClub ? 16.0f : HUB_R)
#define CELL_R (hubClub ? 8.0f : BUTTON_R)
#define LINE_R (hubClub ? 8.0f : ROW_R)
#define SHOT_R (hubClub ? 6.0f : THUMB_R)
#define KEY_R (hubClub ? 8.0f : PILL)
#define TILE_PAD (hubClub ? 18.0f : 14.0f)
#define TILE_ROW 128.0f
#define TILE_HIGH 150.0f
#define LIST_X (hubClub ? HUB_IN + HUB_PAD : HUB_IN)
#define LIST_W (hubClub ? HUB_CW - HUB_PAD * 2.0f : HUB_CW)
#define TABS_H 44.0f
#define TABS_TWO 78.0f

static void Hub_Tone(int hue) {
    if (hue < 0 && hubClub) {
        tone.p1 = 0x24211DFF;
        tone.p2 = 0x2F2B27FF;
        tone.p3 = 0x393531FF;
        tone.p4 = 0x44403BFF;
        tone.ink = 0xF2F0E9FF;
        tone.ink2 = 0xA5A199FF;
        tone.gold = Hsl(42.0f, 0.49f, 0.58f);
        return;
    }
    if (hue < 0) {
        tone.p1 = COL_P1;
        tone.p2 = COL_P2;
        tone.p3 = COL_P3;
        tone.p4 = COL_P4;
        tone.ink = COL_WHITE;
        tone.ink2 = COL_W70;
        tone.gold = Hsl(42.0f, 0.49f, 0.58f);
        return;
    }
    tone.p1 = Hsl((float)hue, 0.14f, 0.125f);
    tone.p2 = Hsl((float)hue, 0.12f, 0.165f);
    tone.p3 = Hsl((float)hue, 0.11f, 0.205f);
    tone.p4 = Hsl((float)hue, 0.10f, 0.245f);
    tone.ink = Hsl((float)hue, 0.24f, 0.93f);
    tone.ink2 = Hsl((float)hue, 0.12f, 0.64f);
    tone.gold = Hsl((float)hue, 0.62f, 0.62f);
}

static void View_Shift(float dy) {
    SDL_Rect r;
    int w, h;

    if (dy == 0.0f || !SDL_GetCurrentRenderOutputSize(renderer, &w, &h)) {
        SDL_SetRenderViewport(renderer, NULL);
        return;
    }
    r.x = 0;
    r.y = (int)SDL_roundf(dy * uiScale);
    r.w = w;
    r.h = h;
    SDL_SetRenderViewport(renderer, &r);
}

static void Hub_Plain(int font, float x, float mid, Uint32 rgba, const char* text, float track) {
    textTrack = track;
    Draw_Text(font, x, Text_Mid(font, mid), rgba, text, -1);
    textTrack = 0.0f;
}

static float Plain_Width(int font, const char* text, float track) {
    float w;

    textTrack = track;
    w = Text_Width(font, text, -1) - (text[0] ? track : 0.0f);
    textTrack = 0.0f;
    return w;
}

static void Hub_Fit(int font, float x, float mid, Uint32 rgba, const char* text, float width) {
    Draw_Text(font, x, Text_Mid(font, mid), rgba, Text_Fit(font, text, width), -1);
}

static void Hub_Center(int font, float cx, float mid, Uint32 rgba, const char* text) {
    Draw_Text(font, cx - Text_Width(font, text, -1) * 0.5f, Text_Mid(font, mid), rgba, text, -1);
}

static void Hub_CapsCenter(int font, float cx, float mid, Uint32 rgba, const char* text, float track) {
    Draw_Caps(font, cx - Caps_Width(font, text, track) * 0.5f, mid, rgba, text, track);
}

static void Hub_Set(int index, float x, float y, float w, float h) {
    float y0 = SDL_max(y, hubClipTop), y1 = SDL_min(y + h, hubClipBottom);

    Button_Set(index, x, y0, w, y1 - y0, hubLive && y1 > y0);
}

static float Hub_Hit(int kind, int index, const char* id, float x, float y, float w, float h) {
    int slot = hubHitCount;

    if (slot >= HUB_ROWS) {
        return 0.0f;
    }
    hubHits[slot].kind = kind;
    hubHits[slot].index = index;
    SDL_strlcpy(hubHits[slot].id, id ? id : "", sizeof(hubHits[slot].id));
    hubHitCount++;
    Hub_Set(BTN_HUB_ROW_0 + slot, x, y, w, h);
    return heat[BTN_HUB_ROW_0 + slot];
}

static bool Hub_Visible(float y, float h) {
    return y + h > hubClipTop && y < hubClipBottom;
}

static void Acc_Text(float acc, char* out, size_t size) {
    char* comma;

    SDL_snprintf(out, size, "%.1f", acc);
    comma = SDL_strchr(out, '.');
    if (comma) {
        *comma = ',';
        if (comma[1] == '0' && !comma[2]) {
            *comma = '\0';
        }
    }
}

static const char* Map_Title(const char* map) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubMaps); i++) {
        if (!SDL_strcasecmp(map, hubMaps[i][0])) {
            return hubMaps[i][1];
        }
    }
    return map;
}

static const char* Country_Name(const char* code) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubCountries); i++) {
        if (!SDL_strcmp(code, hubCountries[i].code)) {
            return T(hubCountries[i].text);
        }
    }
    return code;
}

static const pic_t* Pic_Get(const char* kind, const char* value) {
    char key[sizeof(pics[0].key)];
    const pic_t* pic;

    if (!value[0]) {
        return NULL;
    }
    SDL_snprintf(key, sizeof(key), "%s%s", kind, value);
    pic = Pic_Find(key);
    return pic && pic->img.tex ? pic : NULL;
}

static void Hub_Icon(const char* path, float cx, float cy, float side) {
    const pic_t* pic = Pic_Get("i:", path);
    float w = side, h = side;

    if (!pic) {
        return;
    }
    if (pic->img.w > pic->img.h) {
        h = side * (float)pic->img.h / (float)pic->img.w;
    } else if (pic->img.h > pic->img.w) {
        w = side * (float)pic->img.w / (float)pic->img.h;
    }
    Draw_Image(&pic->img, cx - w * 0.5f, cy - h * 0.5f, w, h, pic->heat);
}

static void Hub_RowBack(float x, float y, float w, float h, float hot) {
    if (hot > 0.0f) {
        Draw_Round(x, y, w, h, LINE_R, Col_Alpha(tone.p3, hot));
    }
}

static void Map_Row(const char* map, float x, float y, float w, float h, float hot) {
    if (hubClub) {
        Hub_RowBack(x, y, w, h, hot);
        return;
    }
    if (hot > 0.0f) {
        Draw_Round(x, y + 2.0f, w, h - 4.0f, ROW_R, Col_Alpha(tone.p3, hot));
    }
    Map_Back(map, x, y + 2.0f, w, h - 4.0f, ROW_R, hot);
}

static void Hub_Shot(const char* map, float x, float y, float w, float h, float radius, float gray) {
    const shot_t* shot = map[0] ? Shot_Find(map) : NULL;
    const shot_t* fallback = Shot_Find("*default");

    Draw_Round(x, y, w, h, radius, tone.p4);
    if (!shot && fallback && (!map[0] || !Shot_Pending(map))) {
        shot = fallback;
    }
    if (shot) {
        Draw_RoundImage(w > THUMB_W * 1.2f ? &shot->img : &shot->mini, x, y, w, h, radius, Col_Gray(gray, shot->heat));
    }
}

static float Row_Size(void) {
    return rowsTight ? ROW_TIGHT : SRV_ROW;
}

static void Row_Shot(const char* map, float x, float mid) {
    float w = rowsTight ? 46.0f : 64.0f, h = rowsTight ? 28.0f : 40.0f;

    Hub_Shot(map, x, mid - h * 0.5f, w, h, SHOT_R, 1.0f);
}

static float Hub_Initial(const char* raw, float x, float y, float side, float radius, int font) {
    char clean[96], initial[2] = {'?', '\0'};
    const char* c;

    Server_Name(raw, clean, sizeof(clean));
    for (c = clean; *c; c++) {
        if (SDL_isalnum((unsigned char)*c)) {
            initial[0] = (char)SDL_toupper((unsigned char)*c);
            break;
        }
    }
    Draw_Round(x, y, side, side, radius, Col_Hue(clean));
    Draw_Text(font, x + (side - Text_Width(font, initial, -1)) * 0.5f, Text_Mid(font, y + side * 0.5f), Col_Alpha(COL_WHITE, 0.7f), initial, -1);
    return side;
}

static float Hub_Badges(const char* raw, const char* avatar, const char* country, bool clan, const char* clanPic, const char* clanTag, float x,
                        float mid) {
    player_t pl;

    SDL_zero(pl);
    Server_Name(raw, pl.name, sizeof(pl.name));
    SDL_strlcpy(pl.avatar, avatar, sizeof(pl.avatar));
    SDL_strlcpy(pl.country, country, sizeof(pl.country));
    SDL_strlcpy(pl.clanPic, clanPic, sizeof(pl.clanPic));
    SDL_strlcpy(pl.clanTag, clanTag, sizeof(pl.clanTag));
    pl.clan = clan;
    return Player_Badges(&pl, x, mid);
}

static float Hub_Button(int index, float x, float y, const char* text, Uint32 fill, Uint32 hotFill) {
    float w = Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 36.0f;

    Hub_Set(index, x, y, w, 40.0f);
    Draw_Round(x, y, w, 40.0f, KEY_R, Col_Mix(fill, hotFill, hubLive ? heat[index] : 0.0f));
    Draw_Caps(FONT_BOXBTN, x + 18.0f, y + 20.0f, Col_Mix(tone.ink2, tone.ink, hubLive ? heat[index] : 0.0f), text, TRACK_BUTTON);
    return w;
}

static float Hub_Chip(int index, float x, float mid, float h, const char* text, bool on) {
    float tw = Caps_Width(FONT_HUB_SEASON, text, 0.78f), w = tw + SDL_max(28.0f, h * 0.9f), hot = hubLive ? heat[index] : 0.0f;

    if (on) {
        Draw_Round(x, mid - h * 0.5f, w, h, PILL, tone.ink);
    } else {
        Draw_RoundLine(x, mid - h * 0.5f, w, h, PILL, Col_Alpha(COL_PURE, 0.12f + 0.16f * hot));
    }
    Draw_Caps(FONT_HUB_SEASON, x + (w - tw) * 0.5f, mid, on ? COL_INK : Col_Mix(tone.ink2, tone.ink, hot), text, 0.78f);
    Hub_Set(index, x, mid - h * 0.5f, w, h);
    return w;
}

static void Hub_Chips(int first, int count, const char* const* names, int selected, float x, float mid) {
    int i;

    for (i = 0; i < count; i++) {
        x += Hub_Chip(first + i, x, mid, CHIP_H, names[i], i == selected) + 8.0f;
    }
}

static float Hub_Tabs(int first, int count, const char* const* names, int selected, float x, float mid, int font, float track, float gap) {
    int i;

    for (i = 0; i < count; i++) {
        float w = Caps_Width(font, names[i], track);
        Uint32 c = i == selected ? tone.ink : Col_Mix(tone.ink2, tone.ink, heat[first + i] * 0.7f);

        Draw_Caps(font, x, mid, c, names[i], track);
        Hub_Set(first + i, x - 6.0f, mid - 14.0f, w + 12.0f, 28.0f);
        x += w + gap;
    }
    return x;
}

static void Club_Tabs(int first, int count, const char* const* names, int selected, float y) {
    Hub_Tabs(first, count, names, selected, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
}

static void Club_Subs(int first, int count, const char* const* names, int selected, float y) {
    Hub_Tabs(first, count, names, selected, HUB_IN, y + 44.0f, FONT_HUB_SEASON, 0.78f, 20.0f);
}

static void Find_Box(float y, float w, const char* text, const char* hint) {
    float mid = y + FIND_H * 0.5f, tx = HUB_IN + 20.0f + SEARCH_ICON + 12.0f, room = w - (tx - HUB_IN) - 20.0f;

    Draw_Round(HUB_IN, y, w, FIND_H, PILL, tone.p2);
    Draw_RoundLine(HUB_IN, y, w, FIND_H, PILL, Col_Alpha(COL_PURE, text[0] ? 0.32f : 0.12f));
    Draw_Icon(&iconSearch, HUB_IN + 20.0f, mid - SEARCH_ICON * 0.5f, SEARCH_ICON, tone.ink2);
    if (!text[0]) {
        Draw_Text(FONT_HUB_BIO, tx, Text_Mid(FONT_HUB_BIO, mid), Col_Alpha(tone.ink2, 0.8f), Text_Width(FONT_HUB_BIO, hint, -1) > room ? T(TXT_SEARCH) : hint, -1);
    }
    text = Find_Tail(FONT_HUB_BIO, text, room - 8.0f);
    if (text[0]) {
        Draw_Text(FONT_HUB_BIO, tx, Text_Mid(FONT_HUB_BIO, mid), tone.ink, text, -1);
    }
    if (findTyping && (SDL_GetTicks() / 530) % 2 == 0) {
        Draw_Rect(tx + (text[0] ? Text_Width(FONT_HUB_BIO, text, -1) + 2.0f : -5.0f), mid - 10.0f, 2.0f, 20.0f, tone.ink);
    }
}

static float Hub_Card(float y, float h, const char* title, const char* aside) {
    if (hubClub) {
        Draw_Round(HUB_IN, y, HUB_CW, h, CARD_R, tone.p2);
        if (title) {
            Draw_Caps(FONT_HUB_SECTION, HUB_IN + HUB_PAD, y + HUB_PAD + 12.0f, tone.ink, title, 0.8f);
        }
        if (aside) {
            Draw_Caps(FONT_HUB_ASIDE, HUB_IN + HUB_CW - HUB_PAD - Caps_Width(FONT_HUB_ASIDE, aside, 1.2f), y + HUB_PAD + 12.0f, tone.ink2, aside, 1.2f);
        }
        return y + HUB_PAD + (title ? 24.0f : 0.0f);
    }
    if (!title) {
        return y + 4.0f;
    }
    Draw_Shadow(HUB_IN, y, HUB_CW, h, HUB_R, 0.3f);
    Draw_Round(HUB_IN, y, HUB_CW, h, HUB_R, tone.p2);
    Draw_Strip(HUB_IN, y, HUB_CW, tone.p3);
    Draw_Caps(FONT_HUB_SECTION, HUB_IN + HUB_PAD, y + HEAD_H * 0.5f, tone.ink, title, 0.8f);
    if (aside) {
        Draw_Caps(FONT_HUB_ASIDE, HUB_IN + HUB_CW - HUB_PAD - Caps_Width(FONT_HUB_ASIDE, aside, 1.2f), y + HEAD_H * 0.5f, tone.ink2, aside, 1.2f);
    }
    return y + HUB_PAD + 24.0f;
}

static float Para_Height(int font, float width, float lineH, const char* text) {
    return Draw_Para(font, 0.0f, -100000.0f, width, lineH, 0, text) + 100000.0f;
}

static float Hub_Empty(float x, float y, float width, const char* text, bool draw) {
    float h = Para_Height(FONT_HUB_BIO, width, 24.0f, text);

    if (draw) {
        Draw_Para(FONT_HUB_BIO, x, y, width, 24.0f, tone.ink2, text);
    }
    return h;
}

static float Hub_Note(float y, const char* text) {
    Draw_Para(FONT_HUB_BIO, HUB_IN, y, HUB_CW, 24.0f, tone.ink2, text);
    return y + 24.0f;
}

static const char* Season_Name(int season) {
    static char name[24];

    SDL_snprintf(name, sizeof(name), T(TXT_HUB_SEASON), season + 1);
    return name;
}

static float Hub_Roles(float x, float mid, bool draw) {
    static const struct {
        int role;
        const char* name;
        Uint32 color;
    } list[4] = {{ROLE_FOUNDER, NULL, 0xC9A84CFF}, {ROLE_DEV, "DEV", 0xB9B7C4FF}, {ROLE_ADMIN, "ADMIN", 0xE84393FF}, {ROLE_MOD, "MOD", 0x5B9CF6FF}};
    float from = x;
    int i;

    for (i = 0; i < 4; i++) {
        const char* name = list[i].name ? list[i].name : T(TXT_CLAN_FOUNDER);

        if (!(hubPlayer.roles & list[i].role)) {
            continue;
        }
        x += 16.0f;
        if (draw) {
            Draw_Round(x, mid - 3.5f, 7.0f, 7.0f, 3.5f, list[i].color);
            Draw_Caps(FONT_HUB_DATA, x + 14.0f, mid, tone.ink, name, 0.92f);
        }
        x += 14.0f + Caps_Width(FONT_HUB_DATA, name, 0.92f);
    }
    return x - from;
}

static float Hub_Honors(float x, float y, float w, bool draw) {
    const hubPlayer_t* pl = &hubPlayer;
    float px = x, py = y;
    int i;

    for (i = 0; i < pl->badges; i++) {
        const pic_t* pic = Pic_Get("t:", pl->badge[i]);

        if (px > x && px + BADGE_W > x + w) {
            px = x;
            py += BADGE_H + 12.0f;
        }
        if (draw && Hub_Visible(py, BADGE_H)) {
            if (pic) {
                float k = SDL_min(BADGE_W / (float)pic->img.w, BADGE_H / (float)pic->img.h), iw = (float)pic->img.w * k, ih = (float)pic->img.h * k;

                Draw_RoundImage(&pic->img, px + (BADGE_W - iw) * 0.5f, py + (BADGE_H - ih) * 0.5f, iw, ih, 4.0f, Col_Gray(1.0f, pic->heat));
            } else {
                Draw_Round(px, py, BADGE_W, BADGE_H, 4.0f, tone.p3);
            }
        }
        px += BADGE_W + 12.0f;
    }
    return py + BADGE_H - y;
}

static const char* Link_Name(int which) {
    static char name[64];
    const char* url = hubPlayer.link[which];
    const char* at = SDL_strstr(url, which ? "twitch.tv/" : "/@");
    size_t n;

    if (!at) {
        return which ? "Twitch" : "YouTube";
    }
    at += which ? 10 : 1;
    for (n = 0; at[n] && !SDL_strchr("/?#", at[n]); n++) {
    }
    SDL_strlcpy(name, at, SDL_min(sizeof(name), n + 1));
    return name[0] ? name : which ? "Twitch" : "YouTube";
}

static bool Link_Good(int which) {
    const char* url = hubPlayer.link[which];

    return !SDL_strncmp(url, "https://", 8) && SDL_strstr(url, which ? "twitch.tv/" : "youtu");
}

static void Hub_Links(float x, float y) {
    int i;

    for (i = 0; i < 2; i++) {
        static const char* const sites[2] = {"YouTube", "Twitch"};
        const char* name;
        float w, sw, hot;

        if (!Link_Good(i)) {
            continue;
        }
        name = Link_Name(i);
        sw = Caps_Width(FONT_HUB_WEAPON, sites[i], 0.88f);
        w = 24.0f + sw + (SDL_strcasecmp(name, sites[i]) ? 7.0f + Text_Width(FONT_HUB_DATO, name, -1) : 0.0f);
        hot = Hub_Hit(HIT_LINK, i, "", x, y, w, 30.0f);
        Draw_Round(x, y, w, 30.0f, PILL, Col_Mix(tone.p3, tone.p4, hot));
        Draw_Caps(FONT_HUB_WEAPON, x + 12.0f, y + 15.0f, tone.ink2, sites[i], 0.88f);
        if (SDL_strcasecmp(name, sites[i])) {
            Draw_Text(FONT_HUB_DATO, x + 12.0f + sw + 7.0f, Text_Mid(FONT_HUB_DATO, y + 15.0f), tone.ink, name, -1);
        }
        x += w + 8.0f;
    }
}

static float Hub_Header(float y) {
    const hubPlayer_t* pl = &hubPlayer;
    const pic_t* pic;
    char line[200], clean[96];
    float cover = pl->banner[0] ? SDL_floorf(HUB_CW * 215.0f / 1000.0f) : 72.0f, strip, top, tx, mid, bw, ax, ay, x, room, honors, extra = 0.0f;
    bool title = pl->title[0] != '\0', links = Link_Good(0) || Link_Good(1);

    strip = 16.0f + 36.0f + (title ? 24.0f : 0.0f) + 10.0f + 16.0f + 18.0f;
    honors = pl->badges ? Hub_Honors(HUB_IN + 28.0f, 0.0f, HUB_CW - 56.0f, false) : 0.0f;
    extra += pl->badges ? 20.0f + honors + (links ? 0.0f : 22.0f) : 0.0f;
    extra += links ? 18.0f + 30.0f + 22.0f : 0.0f;
    top = y + cover;
    if (extra > 0.0f) {
        Draw_Round(HUB_IN, y, HUB_CW, cover + strip + extra, CARD_R, tone.p2);
    }
    Draw_Round(HUB_IN, y, HUB_CW, cover + strip, CARD_R, tone.p3);
    if (extra > 0.0f) {
        Draw_Rect(HUB_IN, top + strip - CARD_R, HUB_CW, CARD_R, tone.p3);
    }
    pic = Pic_Get("B:", pl->banner);
    if (pic) {
        Draw_RoundMove(&pic->img, HUB_IN, y, HUB_CW, cover, CARD_R, Col_Gray(1.0f, pic->heat), (float)pl->coverX, (float)pl->coverY);
        Draw_Rect(HUB_IN, top, HUB_CW, 1.0f, tone.p3);
    }
    ax = HUB_IN + 28.0f;
    ay = top + 16.0f - 54.0f;
    pic = Pic_Get("A:", pl->avatar);
    if (pic) {
        Draw_RoundImage(&pic->img, ax, ay, 104.0f, 104.0f, CELL_R, Col_Gray(1.0f, pic->heat));
    } else {
        Hub_Initial(pl->raw, ax, ay, 104.0f, CELL_R, FONT_HUB_INITIAL);
    }
    tx = ax + 104.0f + 18.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SITE), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_SITE, HUB_IN + HUB_CW - 28.0f - bw, top + (strip - 40.0f) * 0.5f, T(TXT_HUB_SITE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    mid = top + 16.0f + 18.0f;
    room = HUB_IN + HUB_CW - 28.0f - bw - 24.0f - tx;
    x = Draw_NameFit(FONT_HUB_NAME, tx, mid, tone.ink, Text_Upper(pl->raw), 1.2f, room - Hub_Roles(0.0f, 0.0f, false));
    Hub_Roles(tx + x, mid, true);
    mid += 18.0f;
    if (title) {
        Draw_CapsFit(FONT_HUB_TITLE, tx, mid + 6.0f + 9.0f, pl->titleColor, pl->title, 0.42f, room);
        mid += 24.0f;
    }
    mid += 10.0f + 8.0f;
    x = tx;
    pic = Pic_Get("f:", pl->country);
    if (pic) {
        Draw_Image(&pic->img, x, mid - 8.0f, 16.0f, 16.0f, pic->heat);
        x += 22.0f;
    }
    Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, Country_Name(pl->country), 0.48f);
    x += Caps_Width(FONT_HUB_DATA, Country_Name(pl->country), 0.48f) + 16.0f;
    if (pl->clan) {
        pic = Pic_Get("c:", pl->flag[0] ? pl->flag : CLAN_DEFAULT);
        Draw_Round(x, mid - 7.0f, 28.0f, 14.0f, 4.0f, tone.p4);
        if (pic) {
            Draw_RoundImage(&pic->img, x, mid - 7.0f, 28.0f, 14.0f, 4.0f, Col_Gray(1.0f, pic->heat));
        }
        x += 34.0f;
        Server_Name(pl->clanName, clean, sizeof(clean));
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, clean, 0.48f);
        x += Caps_Width(FONT_HUB_DATA, clean, 0.48f) + 16.0f;
    }
    if (pl->sinceMonth) {
        Date_Text(clean, sizeof(clean), T(TXT_DATE_MONTH_YEAR), -1, 0, pl->sinceMonth, pl->sinceYear);
        SDL_snprintf(line, sizeof(line), T(TXT_HUB_SINCE), clean);
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink2, line, 0.48f);
    }
    y = top + strip;
    if (pl->badges) {
        Hub_Honors(HUB_IN + 28.0f, y + 20.0f, HUB_CW - 56.0f, true);
        y += 20.0f + honors;
    }
    if (links) {
        Hub_Links(HUB_IN + 28.0f, y + 18.0f);
    }
    return top + strip + extra;
}

static int Caps_Wrap(int font, float x, float mid, float step, Uint32 rgba, const char* text, float track, float width, bool draw) {
    char part[128];
    const char* start = text;
    int lines = 0;

    while (*start) {
        const char* end = NULL;
        const char* p;

        for (p = start; *p; p++) {
            if (*p == ' ') {
                SDL_strlcpy(part, start, SDL_min(sizeof(part), (size_t)(p - start + 1)));
                if (Caps_Width(font, part, track) + track > width) {
                    break;
                }
                end = p;
            }
        }
        if (!*p && Caps_Width(font, start, track) + track <= width) {
            end = p;
        }
        if (!end) {
            end = SDL_strchr(start, ' ');
            if (!end) {
                end = start + SDL_strlen(start);
            }
        }
        SDL_strlcpy(part, start, SDL_min(sizeof(part), (size_t)(end - start + 1)));
        if (draw) {
            Draw_CapsFit(font, x, mid + step * (float)lines, rgba, part, track, width);
        }
        lines++;
        start = *end ? end + 1 : end;
    }
    return SDL_max(lines, 1);
}

static float Hub_Tile(float x, float y, float w, float h, const char* label, Uint32 fill) {
    Draw_Round(x, y, w, h, CELL_R, fill);
    return 15.75f * (float)(Caps_Wrap(FONT_HUB_LABEL, x + TILE_PAD, y + 24.3f, 15.75f, tone.ink2, label, 1.05f, w - TILE_PAD * 2.0f, true) - 1);
}

static void Hub_Figure(float x, float mid, float w, const char* text) {
    int font = Text_Width(FONT_HUB_FIGURE, text, -1) + 0.28f * (float)SDL_strlen(text) > w ? FONT_HUB_RANKNUM : FONT_HUB_FIGURE;

    Hub_Plain(font, x, mid, tone.ink, Text_Fit(font, text, w), 0.28f);
}

static void Hub_Mark(float x, float mid, int why, int left) {
    char line[48];
    Uint32 c = why == WHY_INACTIVE ? 0x8D867CFF : why == WHY_BANNED ? 0xCD6448FF : tone.gold;
    float w;

    if (why == WHY_NONE) {
        return;
    }
    if (why == WHY_PLACEMENT && left > 0) {
        SDL_snprintf(line, sizeof(line), "%s %d", T(TXT_HUB_CALIBRATING), left);
    } else {
        SDL_strlcpy(line, T(why == WHY_PLACEMENT ? TXT_HUB_CALIBRATING : why == WHY_INACTIVE ? TXT_HUB_INACTIVE : TXT_HUB_BANNED), sizeof(line));
    }
    c = Col_Alpha(c, 0.85f);
    w = Caps_Width(FONT_HUB_MARK, line, 0.7f) + 8.0f;
    Draw_Rect(x, mid - 8.5f, w, 1.0f, c);
    Draw_Rect(x, mid + 7.5f, w, 1.0f, c);
    Draw_Rect(x, mid - 7.5f, 1.0f, 15.0f, c);
    Draw_Rect(x + w - 1.0f, mid - 7.5f, 1.0f, 15.0f, c);
    Draw_Caps(FONT_HUB_MARK, x + 4.0f, mid, c, line, 0.7f);
}

static float Hub_StatsCard(float y) {
    const hubStats_t* st = &hubStats;
    const hubPlayer_t* pl = &hubPlayer;
    const char* mode = hubModeName[hubMode];
    char aside[96], line[96], a[24], b[24];
    bool closed = hubSeason < HUB_SEASONS - 1, clutch = hubMode == 0 && !closed;
    int elo, wins, losses, draws, games, rate, n = clutch ? 6 : 5;
    float inner = HUB_CW - HUB_PAD * 2.0f, unit = (inner - 10.0f * (float)(n - 1)) / (1.55f + (float)(n - 1)), x, w, ty, o, h;

    if (closed) {
        elo = st->elo;
        wins = st->wins;
        losses = st->losses;
        draws = st->draws;
    } else {
        elo = pl->rates.rating[hubMode];
        wins = pl->rates.wins[hubMode];
        losses = pl->rates.losses[hubMode];
        draws = pl->rates.draws[hubMode];
    }
    games = wins + losses + draws;
    rate = games > 0 ? (int)SDL_floorf((float)wins * 100.0f / (float)games + 0.5f) : 0;
    SDL_snprintf(aside, sizeof(aside), "%s \xc2\xb7 %s", Text_Upper(mode), Season_Name(hubSeason));
    h = TILE_HIGH + 15.75f * (float)(Caps_Wrap(FONT_HUB_LABEL, 0.0f, 0.0f, 0.0f, 0, T(TXT_HUB_FAV), 1.05f, unit - TILE_PAD * 2.0f, false) - 1);
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + h, T(TXT_HUB_STATS), aside) + 16.0f;
    x = HUB_IN + HUB_PAD;

    w = unit * 1.55f;
    Hub_Tile(x, ty, w, h, T(TXT_HUB_TIER), tone.p3);
    ty += (h - TILE_HIGH) * 0.5f;
    Hub_Icon(hubTierImage[Tier_Of(elo)], x + TILE_PAD + 28.0f, ty + 88.3f, 56.0f);
    SDL_snprintf(line, sizeof(line), "%d", Roll_Int("elo", elo, true));
    Hub_Plain(FONT_HUB_FIGURE, x + TILE_PAD + 56.0f + 16.0f, ty + 81.0f, tone.ink, line, 0.28f);
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_ELO), Text_Upper(mode));
    Draw_Caps(FONT_HUB_LABEL, x + TILE_PAD + 56.0f + 16.0f, ty + 103.0f, tone.ink2, line, 0.84f);
    Hub_Mark(x + TILE_PAD + 56.0f + 16.0f + Caps_Width(FONT_HUB_LABEL, line, 0.84f) + 6.0f, ty + 103.0f, st->why, st->left);
    ty -= (h - TILE_HIGH) * 0.5f;
    x += w + 10.0f;

    w = unit;
    if (!closed && st->haveRank && st->rank > 0) {
        float hot = hubLive ? heat[BTN_HUB_RANKLINK] : 0.0f;

        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_GLOBAL), Col_Mix(tone.p3, tone.p4, hot));
        Hub_Set(BTN_HUB_RANKLINK, x, ty, w, h);
        SDL_snprintf(line, sizeof(line), "#%d", Roll_Int("rank", st->rank, true));
        Num_Text(st->total, a, sizeof(a));
        SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_PLAYERS), a);
    } else if (closed) {
        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_GLOBAL), tone.p3);
        if (st->haveRank && st->rank > 0) {
            SDL_snprintf(line, sizeof(line), "#%d", st->rank);
            Num_Text(st->total, a, sizeof(a));
            SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_PLAYERS_IN), a, Season_Name(hubSeason));
        } else {
            SDL_strlcpy(line, T(TXT_HUB_UNRANKED), sizeof(line));
            if (st->played > 0) {
                SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_FEWER), st->minGames, Season_Name(hubSeason));
            } else {
                SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_DIDNT), Season_Name(hubSeason));
            }
        }
    } else {
        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_GLOBAL), tone.p3);
        if (st->why == WHY_PLACEMENT) {
            SDL_snprintf(line, sizeof(line), "%d", st->left);
        } else {
            SDL_strlcpy(line, T(TXT_HUB_UNRANKED), sizeof(line));
        }
        SDL_strlcpy(aside, T(st->why == WHY_PLACEMENT ? TXT_HUB_TO_ENTER : TXT_HUB_COME_BACK), sizeof(aside));
    }
    Hub_Figure(x + TILE_PAD, ty + o + 59.3f, w - TILE_PAD * 2.0f, line);
    Caps_Wrap(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 85.4f, 14.7f, tone.ink2, aside, 0.84f, w - TILE_PAD * 2.0f, true);
    x += w + 10.0f;

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_RECORD), tone.p3);
    SDL_snprintf(line, sizeof(line), "%d-%d", Roll_Int("wins", wins, true), Roll_Int("losses", losses, true));
    Hub_Figure(x + TILE_PAD, ty + o + 59.3f, w - TILE_PAD * 2.0f, line);
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_WINRATE), Roll_Int("rate", rate, true));
    o += 14.7f * (float)(Caps_Wrap(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 85.4f, 14.7f, tone.ink2, line, 0.84f, w - TILE_PAD * 2.0f, true) - 1);
    Draw_Round(x + TILE_PAD, ty + o + 106.7f, w - TILE_PAD * 2.0f, 4.0f, 2.0f, tone.p1);
    if (rate > 0) {
        Draw_Round(x + TILE_PAD, ty + o + 106.7f, SDL_max(4.0f, (w - TILE_PAD * 2.0f) * Roll_Get("rate", (float)rate, true) / 100.0f), 4.0f, 2.0f, tone.ink);
    }
    x += w + 10.0f;

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_KD), tone.p3);
    SDL_snprintf(line, sizeof(line), "%.2f", Roll_Get("kd", st->kills > 0 ? (float)st->kills / (float)SDL_max(st->deaths, 1) : 0.0f, true));
    Hub_Figure(x + TILE_PAD, ty + o + 59.3f, w - TILE_PAD * 2.0f, line);
    Num_Text(st->kills, a, sizeof(a));
    Num_Text(st->deaths, b, sizeof(b));
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_FRAGS), a, b);
    Caps_Wrap(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 85.4f, 14.7f, tone.ink2, line, 0.84f, w - TILE_PAD * 2.0f, true);
    x += w + 10.0f;

    if (clutch) {
        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_CLUTCH), tone.p3);
        if (st->haveClutch) {
            Num_Text(st->clutches, line, sizeof(line));
            Num_Text(st->lastAlive, a, sizeof(a));
            SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_CLUTCH_OF), a);
        } else {
            SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            SDL_strlcpy(aside, T(TXT_HUB_CLUTCH_SOON), sizeof(aside));
        }
        Hub_Figure(x + TILE_PAD, ty + o + 59.3f, w - TILE_PAD * 2.0f, line);
        Caps_Wrap(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 85.4f, 14.7f, tone.ink2, aside, 0.84f, w - TILE_PAD * 2.0f, true);
        x += w + 10.0f;
    }

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_FAV), tone.p3);
    Hub_Shot(st->favMap[0] ? st->favMap : "", x + TILE_PAD, ty + o + 44.6f, w - TILE_PAD * 2.0f, 64.0f, 6.0f, 1.0f);
    Draw_CapsFit(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 128.0f, tone.ink2, st->favMap[0] ? Map_Title(st->favMap) : T(TXT_HUB_FAV_NONE), 0.84f, w - TILE_PAD * 2.0f);
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + h;
}

static int Chart_Points(const hubStats_t* st, float x, float y, float w, float h, float* px, float* py, float* lo, float* hi) {
    float minE = 1e9f, maxE = -1e9f, range, pad, m[HUB_ELO_MAX], d[HUB_ELO_MAX], vy[HUB_ELO_MAX], step;
    int n = st->eloCount, i, k, sub, count = 0;

    for (i = 0; i < n; i++) {
        minE = SDL_min(minE, (float)st->eloValue[i]);
        maxE = SDL_max(maxE, (float)st->eloValue[i]);
    }
    range = maxE - minE > 0.0f ? maxE - minE : 100.0f;
    pad = range * 0.15f;
    *lo = minE - pad;
    *hi = maxE + pad;
    step = w / (float)(n - 1);
    for (i = 0; i < n; i++) {
        vy[i] = y + 8.0f + (1.0f - ((float)st->eloValue[i] - *lo) / (*hi - *lo)) * (h - 16.0f);
    }
    for (i = 0; i < n - 1; i++) {
        d[i] = (vy[i + 1] - vy[i]) / step;
    }
    m[0] = d[0];
    m[n - 1] = d[n - 2];
    for (i = 1; i < n - 1; i++) {
        m[i] = d[i - 1] * d[i] <= 0.0f ? 0.0f : (d[i - 1] + d[i]) * 0.5f;
    }
    for (i = 0; i < n - 1; i++) {
        if (d[i] == 0.0f) {
            m[i] = m[i + 1] = 0.0f;
        } else {
            float a = m[i] / d[i], b = m[i + 1] / d[i], s = a * a + b * b;

            if (s > 9.0f) {
                float t = 3.0f / SDL_sqrtf(s);

                m[i] = t * a * d[i];
                m[i + 1] = t * b * d[i];
            }
        }
    }
    sub = n < 50 ? 8 : n < 200 ? 3 : 1;
    while ((n - 1) * sub + 1 > HUB_CHART_PTS && sub > 1) {
        sub--;
    }
    for (i = 0; i < n - 1 && count < HUB_CHART_PTS - 1; i++) {
        for (k = 0; k < sub && count < HUB_CHART_PTS - 1; k++) {
            float t = (float)k / (float)sub, t2 = t * t, t3 = t2 * t;

            px[count] = x + step * ((float)i + t);
            py[count] = (2.0f * t3 - 3.0f * t2 + 1.0f) * vy[i] + (t3 - 2.0f * t2 + t) * step * m[i] + (-2.0f * t3 + 3.0f * t2) * vy[i + 1] +
                        (t3 - t2) * step * m[i + 1];
            count++;
        }
    }
    px[count] = x + w;
    py[count] = vy[n - 1];
    return count + 1;
}

static SDL_FColor Chart_Color(Uint32 rgba, float alpha) {
    SDL_FColor c;

    rgba = Col_Fade(rgba);
    c.r = (float)((rgba >> 24) & 255) / 255.0f;
    c.g = (float)((rgba >> 16) & 255) / 255.0f;
    c.b = (float)((rgba >> 8) & 255) / 255.0f;
    c.a = (float)(rgba & 255) / 255.0f * alpha;
    return c;
}

static void Chart_Vertex(int i, float x, float y, SDL_FColor c) {
    chartV[i].position.x = SDL_roundf(x * uiScale * 4.0f) / 4.0f;
    chartV[i].position.y = SDL_roundf(y * uiScale * 4.0f) / 4.0f;
    chartV[i].color = c;
    chartV[i].tex_coord.x = 0.0f;
    chartV[i].tex_coord.y = 0.0f;
}

static void Hub_Chart(float x, float y, float w, float h) {
    static float px[HUB_CHART_PTS], py[HUB_CHART_PTS];
    const hubStats_t* st = &hubStats;
    SDL_FColor fill, line, clear;
    float lo, hi, half = 1.25f, feather = 0.6f / uiScale;
    char text[48], num[24];
    int n, i, nv = 0, ni = 0;

    fill = Chart_Color(tone.gold, 0.08f);
    line = Chart_Color(tone.gold, 1.0f);
    clear = Chart_Color(tone.gold, 0.0f);

    n = Chart_Points(st, x, y, w, h, px, py, &lo, &hi);
    for (i = 0; i < n; i++) {
        Chart_Vertex(nv++, px[i], py[i], fill);
        Chart_Vertex(nv++, px[i], y + h, fill);
    }
    for (i = 0; i < n - 1; i++) {
        chartI[ni++] = i * 2;
        chartI[ni++] = i * 2 + 2;
        chartI[ni++] = i * 2 + 1;
        chartI[ni++] = i * 2 + 1;
        chartI[ni++] = i * 2 + 2;
        chartI[ni++] = i * 2 + 3;
    }
    SDL_RenderGeometry(renderer, NULL, chartV, nv, chartI, ni);
    nv = ni = 0;
    for (i = 0; i < n; i++) {
        float dx = px[SDL_min(i + 1, n - 1)] - px[SDL_max(i - 1, 0)], dy = py[SDL_min(i + 1, n - 1)] - py[SDL_max(i - 1, 0)];
        float len = SDL_sqrtf(dx * dx + dy * dy), nx = len > 0.0f ? -dy / len : 0.0f, ny = len > 0.0f ? dx / len : 1.0f;

        Chart_Vertex(nv++, px[i] + nx * (half + feather), py[i] + ny * (half + feather), clear);
        Chart_Vertex(nv++, px[i] + nx * (half - feather), py[i] + ny * (half - feather), line);
        Chart_Vertex(nv++, px[i] - nx * (half - feather), py[i] - ny * (half - feather), line);
        Chart_Vertex(nv++, px[i] - nx * (half + feather), py[i] - ny * (half + feather), clear);
    }
    for (i = 0; i < n - 1; i++) {
        int k, a = i * 4, b = i * 4 + 4;

        for (k = 0; k < 3; k++) {
            chartI[ni++] = a + k;
            chartI[ni++] = b + k;
            chartI[ni++] = a + k + 1;
            chartI[ni++] = a + k + 1;
            chartI[ni++] = b + k;
            chartI[ni++] = b + k + 1;
        }
    }
    SDL_RenderGeometry(renderer, NULL, chartV, nv, chartI, ni);
    Num_Text((int)SDL_roundf(hi), num, sizeof(num));
    Hub_Plain(FONT_HUB_AXIS, x + 8.0f, y + 6.0f + 6.0f, tone.ink2, num, 0.0f);
    Num_Text((int)SDL_roundf(lo), num, sizeof(num));
    Hub_Plain(FONT_HUB_AXIS, x + 8.0f, y + h - 6.0f - 6.0f, tone.ink2, num, 0.0f);
    if (hubLive && hubMouseX >= x && hubMouseX <= x + w && hubMouseY >= y && hubMouseY <= y + h && hubMouseY >= hubClipTop &&
        hubMouseY <= hubClipBottom) {
        int k = (int)SDL_floorf((hubMouseX - x) / w * (float)(st->eloCount - 1) + 0.5f);
        float dx, dy, gw, gh, gx, w1, w2, w3 = 0.0f;
        const char* change = NULL;
        char up[32];

        k = SDL_clamp(k, 0, st->eloCount - 1);
        dx = x + w * (float)k / (float)(st->eloCount - 1);
        dy = y + 8.0f + (1.0f - ((float)st->eloValue[k] - lo) / (hi - lo)) * (h - 16.0f);
        Draw_Round(dx - 5.0f, dy - 5.0f, 10.0f, 10.0f, 5.0f, tone.p2);
        Draw_Round(dx - 3.0f, dy - 3.0f, 6.0f, 6.0f, 3.0f, tone.gold);
        Num_Text(st->eloValue[k], num, sizeof(num));
        SDL_snprintf(text, sizeof(text), T(TXT_HUB_ELO_AT), num);
        w1 = Text_Width(FONT_HUB_GLOBEB, text, -1);
        w2 = Text_Width(FONT_HUB_GLOBE, st->eloDate[k], -1);
        if (st->eloChange[k] != 0) {
            SDL_snprintf(up, sizeof(up), T(st->eloChange[k] > 0 ? TXT_HUB_UP : TXT_HUB_DOWN), SDL_abs(st->eloChange[k]));
            change = up;
            w3 = Text_Width(FONT_HUB_GLOBE, up, -1);
        }
        gw = SDL_max(w1, SDL_max(w2, w3)) + 20.0f;
        gh = 12.0f + 16.0f + 1.0f + 15.0f + (change ? 16.0f : 0.0f);
        gx = (dx - x) / w > 0.75f ? dx - gw : dx;
        Draw_Round(gx, y + 8.0f, gw, gh, 6.0f, tone.p4);
        Hub_Plain(FONT_HUB_GLOBEB, gx + 10.0f, y + 8.0f + 6.0f + 8.0f, tone.ink, text, 0.0f);
        Hub_Plain(FONT_HUB_GLOBE, gx + 10.0f, y + 8.0f + 6.0f + 17.0f + 7.5f, tone.ink2, st->eloDate[k], 0.0f);
        if (change) {
            Hub_Plain(FONT_HUB_GLOBE, gx + 10.0f, y + 8.0f + 6.0f + 33.0f + 7.5f, st->eloChange[k] > 0 ? COL_OK : COL_MAL, change, 0.0f);
        }
    }
}

static float Hub_HistoryCard(float y) {
    const char* note = NULL;
    float body = 140.0f, ty;

    if (hubSeason == 0) {
        note = T(TXT_HUB_HISTORY_S1);
    } else if (hubStats.eloCount < 2) {
        note = T(TXT_HUB_HISTORY_FEW);
    }
    if (note) {
        body = Hub_Empty(0.0f, 0.0f, HUB_CW - HUB_PAD * 2.0f, note, false);
    }
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_HUB_HISTORY), NULL) + 16.0f;
    if (note) {
        Hub_Empty(HUB_IN + HUB_PAD, ty, HUB_CW - HUB_PAD * 2.0f, note, true);
    } else if (Hub_Visible(ty, body)) {
        Hub_Chart(HUB_IN + HUB_PAD, ty, HUB_CW - HUB_PAD * 2.0f, body);
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static int Name_Lines(int font, const char* text, float width, char* first, size_t size, const char** rest) {
    const char* p;
    const char* cut = NULL;
    char probe[96];

    *rest = NULL;
    if (Caps_Width(font, text, 0.66f) <= width) {
        SDL_strlcpy(first, text, size);
        return 1;
    }
    for (p = text; *p; p++) {
        if (*p == ' ') {
            SDL_strlcpy(probe, text, SDL_min(sizeof(probe), (size_t)(p - text + 1)));
            if (Caps_Width(font, probe, 0.66f) <= width) {
                cut = p;
            }
        }
    }
    if (!cut) {
        SDL_strlcpy(first, text, size);
        return 1;
    }
    SDL_strlcpy(first, text, SDL_min(size, (size_t)(cut - text + 1)));
    *rest = cut + 1;
    return 2;
}

static float Hub_Grid(float x, float y, float w, int count, const int* order, const char* const* names, const char* const* icons, const char* const* data,
                      bool draw) {
    float col = (w - 10.0f * 7.0f) / 8.0f, rowH = 0.0f, top = y;
    int i;

    for (i = 0; i < count; i++) {
        char first[96];
        const char* rest;
        int lines = Name_Lines(FONT_HUB_WEAPON, names[order[i]], col, first, sizeof(first), &rest);
        float h = 36.0f + 6.0f + 13.75f * (float)lines + 6.0f + 16.0f, cx = x + (col + 10.0f) * (float)(i % 8) + col * 0.5f;

        if (i % 8 == 0 && i) {
            y += rowH + 22.0f;
            rowH = 0.0f;
        }
        rowH = SDL_max(rowH, h);
        if (draw && Hub_Visible(y, h)) {
            Hub_Icon(icons[order[i]], cx, y + 18.0f, 36.0f);
            Hub_CapsCenter(FONT_HUB_WEAPON, cx, y + 42.0f + 6.9f, tone.ink, first, 0.66f);
            if (rest) {
                Hub_CapsCenter(FONT_HUB_WEAPON, cx, y + 42.0f + 13.75f + 6.9f, tone.ink, rest, 0.66f);
            }
            Hub_Center(FONT_HUB_DATO, cx, y + 42.0f + 13.75f * (float)lines + 6.0f + 8.0f, tone.ink2, data[i]);
        }
    }
    return count ? y + rowH - top : 0.0f;
}

static float Hub_IconsCard(float y, bool medals) {
    static char data[16][32];
    const char* list[16];
    const hubStats_t* st = &hubStats;
    const char* note;
    char text[160];
    int order[16], count = 0, i;
    float body, ty, inner = HUB_CW - HUB_PAD * 2.0f;

    if (medals) {
        for (i = 0; i < st->medalCount; i++) {
            order[count] = st->medalOrder[i];
            Num_Text(st->medal[order[count]], data[count], sizeof(data[0]));
            list[count] = data[count];
            count++;
        }
    } else {
        for (i = 0; i < st->weaponCount; i++) {
            char acc[16];
            int k = st->weaponOrder[i];

            if (k == 8) {
                continue;
            }
            Acc_Text(st->weapons[k].acc, acc, sizeof(acc));
            SDL_snprintf(data[count], sizeof(data[0]), T(TXT_HUB_ACC), acc);
            list[count] = data[count];
            order[count++] = k;
        }
    }
    if (!count) {
        if (hubSeason < HUB_SEASONS - 1) {
            SDL_snprintf(text, sizeof(text), T(medals ? TXT_HUB_NO_MEDALS_IN : TXT_HUB_NO_WEAPONS_IN), hubModeName[hubMode], Season_Name(hubSeason));
        } else {
            SDL_snprintf(text, sizeof(text), T(medals ? TXT_HUB_NO_MEDALS : TXT_HUB_NO_WEAPONS), hubModeName[hubMode]);
        }
        note = text;
        body = Hub_Empty(0.0f, 0.0f, inner, note, false);
        ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(medals ? TXT_HUB_MEDALS : TXT_HUB_ACCURACY), NULL) + 16.0f;
        Hub_Empty(HUB_IN + HUB_PAD, ty, inner, note, true);
        return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
    }
    body = Hub_Grid(0.0f, 0.0f, inner, count, order, medals ? hubMedalName : hubWeaponName, medals ? hubMedalIcon : hubWeaponIcon, list, false);
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 18.0f + body, T(medals ? TXT_HUB_MEDALS : TXT_HUB_ACCURACY), NULL) + 18.0f;
    Hub_Grid(HUB_IN + HUB_PAD, ty, inner, count, order, medals ? hubMedalName : hubWeaponName, medals ? hubMedalIcon : hubWeaponIcon, list, true);
    return y + HUB_PAD * 2.0f + 24.0f + 18.0f + body;
}

static void Game_Columns(float x, float w, float* col) {
    float fr = (w - 432.0f - 84.0f) / 2.6f;

    col[0] = x;
    col[1] = col[0] + 40.0f + 14.0f;
    col[2] = col[1] + 64.0f + 14.0f;
    col[3] = col[2] + fr * 1.8f + 14.0f;
    col[4] = col[3] + fr * 0.8f + 14.0f;
    col[5] = col[4] + 144.0f + 14.0f;
    col[6] = col[5] + 72.0f + 14.0f;
    col[7] = col[6] + 112.0f;
}

static void Hub_GameHead(float x, float w, float mid) {
    static const int labels[5] = {TXT_HUB_COL_SERVER, TXT_HUB_COL_VS, TXT_HUB_COL_FRAGS, TXT_HUB_COL_ELO, TXT_HUB_COL_DATE};
    float col[8];
    int i;

    Game_Columns(x + 8.0f, w - 16.0f, col);
    for (i = 0; i < 5; i++) {
        Draw_Caps(FONT_HUB_MONO, col[2 + i], mid, tone.ink2, T(labels[i]), 1.6f);
    }
}

static void Hub_GameRow(const hubGame_t* g, int index, float x, float y, float w) {
    char line[96];
    float col[8], mid = y + GAME_ROW * 0.5f, hot;
    Uint32 c;

    hot = Hub_Hit(HIT_MATCH, index, g->id, x, y, w, GAME_ROW);
    Map_Row(g->map, x, y, w, GAME_ROW, hot);
    Game_Columns(x + 8.0f, w - 16.0f, col);
    c = g->win ? COL_OK : g->draw ? tone.ink2 : COL_MAL;
    Hub_Center(FONT_HUB_RESULT, col[0] + 20.0f, mid, c, g->win ? "W" : g->draw ? "E" : "L");
    Hub_Shot(g->map, col[1], mid - 20.0f, 64.0f, 40.0f, SHOT_R, 1.0f);
    Draw_CapsFit(FONT_HUB_SEASON, col[2], mid - 8.0f, tone.ink, g->server, 0.4f, col[3] - col[2] - 14.0f);
    SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(g->mode), Map_Title(g->map));
    Draw_CapsFit(FONT_HUB_MAPLINE, col[2], mid + 9.0f, tone.ink2, line, 0.69f, col[3] - col[2] - 14.0f);
    if (g->rival[0]) {
        Draw_NameFit(FONT_HUB_RIVAL, col[3], mid, tone.ink, g->rival, 0.6f, col[4] - col[3] - 14.0f);
    } else {
        Hub_Plain(FONT_HUB_RIVAL, col[3], mid, tone.ink2, "-", 0.0f);
    }
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_GAME_FRAGS), g->kills, g->deaths);
    Hub_Fit(FONT_HUB_DATO, col[4], mid, tone.ink2, line, col[5] - col[4] - 14.0f);
    if (g->counts && g->elo != 0) {
        SDL_snprintf(line, sizeof(line), "%+d", g->elo);
        Hub_Plain(FONT_HUB_GLOBEB, col[5], mid, g->elo > 0 ? COL_OK : COL_MAL, line, 0.0f);
    } else {
        Hub_Plain(FONT_HUB_GLOBEB, col[5], mid, tone.ink2, "-", 0.0f);
    }
    line[0] = '\0';
    if (g->month) {
        Date_Text(line, sizeof(line), T(TXT_DATE_DAY_MONTH), -1, g->day, g->month, 0);
    }
    Hub_Fit(FONT_HUB_DATO, col[6], mid, tone.ink2, line, col[7] - col[6]);
}

static float Hub_RecentCard(float y) {
    const hubStats_t* st = &hubStats;
    char text[160];
    float body, ty, x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, bw;
    int i;

    if (!st->gameCount) {
        if (hubSeason < HUB_SEASONS - 1) {
            SDL_snprintf(text, sizeof(text), T(TXT_HUB_NO_GAMES_IN), hubModeName[hubMode], Season_Name(hubSeason));
        } else {
            SDL_snprintf(text, sizeof(text), T(TXT_HUB_NO_GAMES), hubModeName[hubMode]);
        }
        body = Hub_Empty(0.0f, 0.0f, w, text, false);
        ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_HUB_RECENT), NULL) + 16.0f;
        Hub_Empty(x, ty, w, text, true);
        return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
    }
    body = 28.0f + (float)st->gameCount * GAME_ROW;
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_HUB_RECENT), NULL) + 16.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SEE_ALL), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_ALL, HUB_IN + HUB_CW - HUB_PAD - bw, y + HUB_PAD - 8.0f, T(TXT_HUB_SEE_ALL), tone.p3, tone.p4);
    Hub_GameHead(x, w, ty + 10.0f);
    for (i = 0; i < st->gameCount; i++) {
        float ry = ty + 28.0f + GAME_ROW * (float)i;

        if (Hub_Visible(ry, GAME_ROW)) {
            Hub_GameRow(&st->games[i], i, x, ry, w);
        }
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static float Hub_Status(float y, const slot_t* s, int failText) {
    int status = *(const int*)s->shown;

    if (!Slot_Ready(s)) {
        return Hub_Note(y, T(TXT_HUB_LOADING));
    }
    return Hub_Note(y, T(status == PRO_MISSING ? TXT_PRO_MISSING : failText));
}

static float Hub_SeenView(float y);
static float Rate_Card(float y);

static float Hub_ProfileView(float y) {
    static const char* modes[HUB_MODES];
    static const char* seasons[HUB_SEASONS];
    static char seasonText[HUB_SEASONS][24];
    float bio;
    int i;

    if (!hubWho[0]) {
        return Hub_Note(y, T(TXT_PRO_MISSING));
    }
    if (!Club_On() || (Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_MISSING)) {
        return Hub_SeenView(y);
    }
    if (!Slot_Ready(&slotPlayer) || hubPlayer.status != PRO_READY) {
        return Hub_Status(y, &slotPlayer, TXT_PRO_FAILED);
    }
    for (i = 0; i < HUB_MODES; i++) {
        modes[i] = hubModeName[i];
    }
    for (i = 0; i < HUB_SEASONS; i++) {
        SDL_strlcpy(seasonText[i], Season_Name(i), sizeof(seasonText[i]));
        seasons[i] = seasonText[i];
    }
    y = Hub_Header(y) + HUB_SECTION;
    if (hubPlayer.bio[0]) {
        bio = Para_Height(FONT_HUB_BIO, HUB_CW - HUB_PAD * 2.0f, 24.0f, hubPlayer.bio);
        Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 12.0f + bio, T(TXT_HUB_ABOUT), NULL);
        Draw_Para(FONT_HUB_BIO, HUB_IN + HUB_PAD, y + HUB_PAD + 24.0f + 12.0f, HUB_CW - HUB_PAD * 2.0f, 24.0f, tone.ink, hubPlayer.bio);
        y += HUB_PAD * 2.0f + 24.0f + 12.0f + bio + HUB_SECTION;
    }
    Club_Tabs(BTN_HUB_MODE_0, HUB_MODES, modes, hubMode, y);
    Club_Subs(BTN_HUB_SEASON_0, HUB_SEASONS, seasons, hubSeason, y);
    y += TABS_TWO;
    if (!Slot_Ready(&slotStats) || hubStats.status != PRO_READY) {
        return Hub_Status(y, &slotStats, TXT_HUB_FAILED);
    }
    y = Hub_StatsCard(y) + HUB_SECTION;
    y = Hub_HistoryCard(y) + HUB_SECTION;
    y = Hub_IconsCard(y, false) + HUB_SECTION;
    y = Hub_IconsCard(y, true) + HUB_SECTION;
    y = Hub_ProDemos(Hub_RecentCard(y));
    return Rate_Card(y);
}

static float Hub_Pages(float y, int page, int pages) {
    char line[48];
    float pw, nw, mid = y + 20.0f;

    if (pages <= 1) {
        return y;
    }
    pw = Hub_Button(BTN_HUB_PREV, HUB_IN + HUB_PAD, y, T(TXT_HUB_PREV), tone.p3, tone.p4);
    nw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_NEXT), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_NEXT, HUB_IN + HUB_CW - HUB_PAD - nw, y, T(TXT_HUB_NEXT), tone.p3, tone.p4);
    if (page <= 1) {
        buttons[BTN_HUB_PREV].visible = false;
    }
    if (page >= pages) {
        buttons[BTN_HUB_NEXT].visible = false;
    }
    (void)pw;
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_PAGE), page, pages);
    Hub_Center(FONT_HUB_DATO, HUB_IN + HUB_CW * 0.5f, mid, tone.ink2, line);
    return y + 40.0f;
}

static float Hub_GamesView(float y) {
    static const char* modes[HUB_MODES + 1];
    const hubGames_t* gs = &hubGames;
    const char* modeName = hubGamesMode ? hubModeName[hubGamesMode - 1] : NULL;
    char line[128], num[24];
    float x = LIST_X, w = LIST_W, ty, body;
    int i;

    if (!hubWho[0]) {
        return Hub_Note(y, T(TXT_PRO_MISSING));
    }
    modes[0] = T(TXT_HUB_ALL);
    for (i = 0; i < HUB_MODES; i++) {
        modes[i + 1] = hubModeName[i];
    }
    if (Slot_Ready(&slotGames) && gs->status == PRO_READY) {
        Num_Text(gs->total, num, sizeof(num));
        if (!gs->total) {
            if (modeName) {
                SDL_snprintf(line, sizeof(line), T(TXT_HUB_NO_GAMES), modeName);
            } else {
                SDL_strlcpy(line, T(TXT_HUB_NONE_YET), sizeof(line));
            }
        } else if (modeName) {
            SDL_snprintf(line, sizeof(line), T(gs->total == 1 ? TXT_HUB_COUNT_MODE_ONE : TXT_HUB_COUNT_MODE), num, modeName);
        } else {
            SDL_snprintf(line, sizeof(line), T(gs->total == 1 ? TXT_HUB_COUNT_ALL_ONE : TXT_HUB_COUNT_ALL), num);
        }
        Hub_Plain(FONT_HUB_BIO, HUB_IN + HUB_CW - Plain_Width(FONT_HUB_BIO, line, 0.0f), y + 10.0f, tone.ink2, line, 0.0f);
    }
    Club_Tabs(BTN_HUB_MODE_0, HUB_MODES + 1, modes, hubGamesMode, y);
    y += TABS_H;
    if (!Slot_Ready(&slotGames) || gs->status != PRO_READY) {
        return Hub_Status(y, &slotGames, TXT_HUB_FAILED);
    }
    if (!gs->count) {
        if (modeName) {
            SDL_snprintf(line, sizeof(line), T(TXT_HUB_EMPTY_MODE), modeName);
        } else {
            SDL_strlcpy(line, T(TXT_HUB_EMPTY_ALL), sizeof(line));
        }
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    body = 28.0f + (float)gs->count * 54.0f + (gs->pages > 1 ? 24.0f + 40.0f : 0.0f);
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    Hub_GameHead(x, w, ty + 10.0f);
    for (i = 0; i < gs->count; i++) {
        float ry = ty + 28.0f + GAME_ROW * (float)i;

        if (Hub_Visible(ry, GAME_ROW)) {
            Hub_GameRow(&gs->games[i], i, x, ry, w);
        }
    }
    Hub_Pages(ty + 28.0f + 54.0f * (float)gs->count + 24.0f, gs->page, gs->pages);
    return y + HUB_PAD * 2.0f + body;
}

static float Demo_WatchWidth(void) {
    return 32.0f;
}

static void Demo_Columns(float x, float w, float* col) {
    float bw = Demo_WatchWidth(), fr = (w - 64.0f - 92.0f - 44.0f - 64.0f - bw - 8.0f - 32.0f - 14.0f * 6.0f) / 2.5f;

    col[0] = x;
    col[1] = col[0] + 64.0f + 14.0f;
    col[2] = col[1] + fr * 1.5f + 14.0f;
    col[3] = col[2] + fr + 14.0f;
    col[4] = col[3] + 92.0f + 14.0f;
    col[5] = col[4] + 44.0f + 14.0f;
    col[6] = col[5] + 64.0f + 14.0f;
    col[7] = col[6] + bw + 8.0f;
    col[8] = col[7] + 32.0f;
}

static void Demo_Head(float x, float w, float mid) {
    static const int labels[5] = {TXT_HUB_COL_SERVER, TXT_DEMO_BY, TXT_DEMO_RESULT, TXT_DEMO_TIME, TXT_DEMO_SIZE};
    float col[9];
    int i;

    Demo_Columns(x + 8.0f, w - 16.0f, col);
    for (i = 0; i < 5; i++) {
        Draw_Caps(FONT_HUB_MONO, col[1 + i], mid, tone.ink2, T(labels[i]), 1.6f);
    }
}

static void Date_Text(char* out, size_t size, const char* pattern, int weekday, int day, int month, int year) {
    size_t n = 0;

    while (*pattern && n + 1 < size) {
        const char* add = NULL;
        char number[16];

        if (pattern[0] == '{' && pattern[1] && pattern[2] == '}') {
            switch (pattern[1]) {
                case 'W':
                    add = weekday >= 0 && weekday < 7 ? T(TXT_DAY_0 + weekday) : "";
                    break;
                case 'M':
                    add = month >= 1 && month <= 12 ? T(TXT_MONTHF_1 + month - 1) : "";
                    break;
                case 'L':
                    add = month >= 1 && month <= 12 ? T(TXT_MONTH_1 + month - 1) : "";
                    break;
                case 'm':
                    SDL_snprintf(number, sizeof(number), "%d", month);
                    add = number;
                    break;
                case 'd':
                    SDL_snprintf(number, sizeof(number), "%d", day);
                    add = number;
                    break;
                case 'y':
                    SDL_snprintf(number, sizeof(number), "%d", year);
                    add = number;
                    break;
                default:
                    break;
            }
        }
        if (add) {
            n += SDL_strlcpy(out + n, add, size - n);
            if (n >= size) {
                n = size - 1;
            }
            pattern += 3;
        } else {
            out[n++] = *pattern++;
        }
    }
    out[n] = '\0';
}

static void Demo_Size(int bytes, char* out, size_t size) {
    if (bytes >= 1024 * 1024) {
        int tenths = (int)((float)bytes / (1024.0f * 1024.0f) * 10.0f + 0.5f);

        SDL_snprintf(out, size, T(TXT_SIZE_MB), tenths / 10, tenths % 10);
    } else {
        SDL_snprintf(out, size, T(TXT_SIZE_KB), SDL_max(1, (bytes + 512) / 1024));
    }
}

static void Demo_DayName(const char* day, char* out, size_t size) {
    SDL_DateTime now, ago;
    SDL_Time t;
    char today[12] = "", yesterday[12] = "";
    int y, m, d, wd;

    if (SDL_GetCurrentTime(&t) && SDL_TimeToDateTime(t, &now, true) && SDL_TimeToDateTime(t - (SDL_Time)86400 * SDL_NS_PER_SECOND, &ago, true)) {
        SDL_snprintf(today, sizeof(today), "%04d-%02d-%02d", now.year, now.month, now.day);
        SDL_snprintf(yesterday, sizeof(yesterday), "%04d-%02d-%02d", ago.year, ago.month, ago.day);
    }
    if (!SDL_strcmp(day, today)) {
        SDL_strlcpy(out, T(TXT_DEMO_TODAY), size);
    } else if (!SDL_strcmp(day, yesterday)) {
        SDL_strlcpy(out, T(TXT_DEMO_YESTERDAY), size);
    } else if (SDL_sscanf(day, "%d-%d-%d", &y, &m, &d) == 3 && m >= 1 && m <= 12 && (wd = SDL_GetDayOfWeek(y, m, d)) >= 0) {
        Date_Text(out, size, T(TXT_DATE_WEEKDAY), wd, d, m, y);
    } else {
        SDL_strlcpy(out, day, size);
    }
}

static float Row_Fill(int kind, int index, bool profile, float x, float y, float w, float h, Uint32* ink) {
    float hot = Hub_Hit(kind, index, profile ? "p" : "", x, y, w, h);

    Draw_Round(x, y, w, h, hubClub ? 8.0f : ITEM_R, Col_Mix(tone.p3, tone.p4, hot));
    *ink = Col_Mix(tone.ink2, tone.ink, hot);
    return hot;
}

static void Demo_Row(const hubDemos_t* ds, int index, bool profile, float x, float y, float w) {
    const hubDemo_t* d = &ds->demos[index];
    char line[160];
    float col[9], mid = y + Row_Size() * 0.5f, nx, bh = 32.0f, by = mid - bh * 0.5f;
    bool busy = Demo_Busy() && !SDL_strcmp(demoName, d->local), failed = demoFail[0] && !SDL_strcmp(demoFail, d->local);
    Uint32 ink;

    Map_Row(d->map, x, y, w, Row_Size(), 0.0f);
    Demo_Columns(x + 8.0f, w - 16.0f, col);
    Row_Shot(d->map, col[0], mid);
    SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(d->mode), Map_Title(d->map));
    if (!rowsTight) {
        Draw_CapsFit(FONT_HUB_SEASON, col[1], mid - 8.0f, tone.ink, d->server[0] ? d->server : "-", 0.4f, col[2] - col[1] - 14.0f);
    }
    if (failed) {
        Hub_Fit(FONT_HUB_DATO, col[1], rowsTight ? mid : mid + 9.0f, COL_MAL, T(TXT_DEMO_FAILED), col[2] - col[1] - 14.0f);
    } else if (rowsTight) {
        nx = col[1];
        if (d->server[0]) {
            nx += Draw_CapsFit(FONT_HUB_SEASON, nx, mid, tone.ink, Front_Short(d->server), 0.4f, (col[2] - col[1]) * 0.5f) + 10.0f;
        }
        Draw_CapsFit(FONT_HUB_MAPLINE, nx, mid, tone.ink2, line, 0.69f, col[2] - nx - 14.0f);
    } else {
        Draw_CapsFit(FONT_HUB_MAPLINE, col[1], mid + 9.0f, tone.ink2, line, 0.69f, col[2] - col[1] - 14.0f);
    }
    if (d->raw[0]) {
        float hot = 0.0f, end;

        nx = Hub_Badges(d->raw, d->avatar, d->country, d->clan, d->clanPic, d->clanTag, col[2], mid);
        end = col[3] - 14.0f;
        if (d->steamId[0] && SDL_strcmp(d->steamId, hubDemoWho)) {
            hot = Hub_Hit(HIT_PLAYER, index, d->steamId, col[2], mid - 14.0f, end - col[2], 28.0f);
        }
        Draw_NameFit(FONT_HUB_RIVAL, nx, mid, Col_Mix(tone.ink, COL_PURE, hot), d->raw, 0.6f, end - nx);
    } else {
        Hub_Plain(FONT_HUB_RIVAL, col[2], mid, tone.ink2, "-", 0.0f);
    }
    if (d->spec) {
        Hub_Plain(FONT_HUB_DATO, col[3], mid, tone.ink2, T(TXT_DEMO_LOOKING), 0.0f);
    } else if (d->result && d->score) {
        float rw = Caps_Width(FONT_HUB_GLOBEB, "W", 0.0f) + 8.0f;

        Hub_Plain(FONT_HUB_GLOBEB, col[3], mid, d->result == 1 ? COL_OK : COL_MAL, d->result == 1 ? "W" : "L", 0.0f);
        SDL_snprintf(line, sizeof(line), "%d-%d", d->result == 1 ? d->hi : d->lo, d->result == 1 ? d->lo : d->hi);
        Hub_Plain(FONT_HUB_DATO, col[3] + rw, mid, tone.ink, line, 0.0f);
    } else {
        Hub_Fit(FONT_HUB_DATO, col[3], mid, tone.ink2, T(TXT_DEMO_NO_RESULT), col[4] - col[3] - 14.0f);
    }
    Hub_Plain(FONT_HUB_DATO, col[4], mid, tone.ink2, d->hour[0] ? d->hour : "-", 0.0f);
    Demo_Size(d->bytes, line, sizeof(line));
    Hub_Plain(FONT_HUB_DATO, col[5], mid, tone.ink2, line, 0.0f);
    Row_Fill(HIT_DEMO_PLAY, index, profile, col[6], by, col[7] - 8.0f - col[6], bh, &ink);
    if (busy && demoWatch) {
        float p = Demo_Progress();

        Draw_Round(col[6], by + bh * (1.0f - p), 32.0f, bh * p, ITEM_R, Col_Alpha(COL_GOLD, 0.35f));
    }
    Draw_Spin(&iconPlay, col[6] + (32.0f - CHECK_ICON) * 0.5f + 1.0f, mid - CHECK_ICON * 0.5f, 0.0f, ink);
    if (d->have) {
        Draw_Round(col[7], by, 32.0f, bh, ITEM_R, Col_Alpha(tone.p3, 0.5f));
        Draw_Spin(&iconCheck, col[7] + (32.0f - CHECK_ICON) * 0.5f, mid - CHECK_ICON * 0.5f, 0.0f, COL_OK);
    } else {
        float ax = col[7] + 16.0f;

        Row_Fill(HIT_DEMO_GET, index, profile, col[7], by, 32.0f, bh, &ink);
        if (busy && !demoWatch) {
            float p = Demo_Progress();

            Draw_Round(col[7], by + bh * (1.0f - p), 32.0f, bh * p, ITEM_R, Col_Alpha(COL_GOLD, 0.35f));
        }
        if (failed) {
            ink = COL_MAL;
        }
        Draw_Rect(ax - 1.0f, mid - 8.0f, 2.0f, 11.0f, ink);
        Draw_Spin(&iconMore, ax - MORE_ICON * 0.5f, mid - MORE_ICON * 0.5f + 1.0f, 180.0f, ink);
        Draw_Rect(ax - 7.0f, mid + 8.0f, 14.0f, 2.0f, ink);
    }
}

static char foldDays[DAYS_MAX][12];
static int foldCount;

static int Day_Folded(const char* day) {
    int i;

    for (i = foldCount - 1; i >= 0 && SDL_strcmp(foldDays[i], day); i--) {
    }
    return i;
}

static void Day_Toggle(const char* day) {
    int i = Day_Folded(day);

    if (i >= 0) {
        SDL_memmove(foldDays[i], foldDays[i + 1], (size_t)(foldCount - i - 1) * sizeof(foldDays[0]));
        foldCount--;
    } else if (foldCount < DAYS_MAX) {
        SDL_strlcpy(foldDays[foldCount++], day, sizeof(foldDays[0]));
    }
}

static void Day_Head(const char* day, int count, bool first, float x, float y, float w) {
    char name[64], more[16];
    bool folded = Day_Folded(day) >= 0;
    float mid = y + DEMO_DAY * 0.5f + 4.0f, at = x + 8.0f, hot;

    if (!first) {
        Draw_Hair(x + 8.0f, y + 6.0f, w - 16.0f, Col_Alpha(tone.ink2, 0.18f));
    }
    hot = Hub_Hit(HIT_DAY, 0, day, x, y + 8.0f, w, DEMO_DAY - 8.0f);
    Demo_DayName(day, name, sizeof(name));
    Draw_Caps(FONT_HUB_SEASON, at, mid, folded ? Col_Mix(tone.ink2, tone.ink, hot) : tone.ink, name, 0.78f);
    at += Caps_Width(FONT_HUB_SEASON, name, 0.78f) + 6.0f;
    Draw_Spin(&iconMore, at, mid - MORE_ICON * 0.5f, folded ? 90.0f : 180.0f, Col_Mix(Col_Alpha(tone.ink2, 0.6f), tone.ink, hot));
    if (folded) {
        SDL_snprintf(more, sizeof(more), "%d", count);
        Hub_Plain(FONT_HUB_DATO, at + MORE_ICON + 6.0f, mid, tone.ink2, more, 0.0f);
    }
}

static int demoFirst, demoLast = -1;

static float Demo_ListHeight(const hubDemos_t* ds, int count) {
    float h = 28.0f;
    int i;

    for (i = 0; i < count; i++) {
        h += !i || SDL_strcmp(ds->demos[i].day, ds->demos[i - 1].day) ? DEMO_DAY : 0.0f;
        h += Day_Folded(ds->demos[i].day) < 0 ? Row_Size() : 0.0f;
    }
    return h;
}

static float Demo_List(const hubDemos_t* ds, int count, bool profile, float x, float y, float w) {
    int i, n;

    demoFirst = count;
    demoLast = -1;
    Demo_Head(x, w, y + 10.0f);
    y += 28.0f;
    for (i = 0; i < count; i++) {
        if (!i || SDL_strcmp(ds->demos[i].day, ds->demos[i - 1].day)) {
            for (n = 1; i + n < count && !SDL_strcmp(ds->demos[i].day, ds->demos[i + n].day); n++) {
            }
            if (Hub_Visible(y, DEMO_DAY)) {
                Day_Head(ds->demos[i].day, n, !i, x, y, w);
            }
            y += DEMO_DAY;
        }
        if (Day_Folded(ds->demos[i].day) >= 0) {
            continue;
        }
        if (Hub_Visible(y, Row_Size())) {
            Demo_Row(ds, i, profile, x, y, w);
            demoFirst = SDL_min(demoFirst, i);
            demoLast = i;
        }
        y += Row_Size();
    }
    return y;
}

typedef struct {
    char file[128], title[128], map[32], mode[16], day[12], hour[8];
    Sint64 bytes;
    SDL_Time when;
} localDemo_t;
static localDemo_t localDemos[LOCAL_MAX];
static int localCount;

static bool Local_Word(const char* s, size_t most, bool digits) {
    size_t n = SDL_strlen(s), i;

    if (n < 2 || n >= most) {
        return false;
    }
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];

        if (!SDL_isalpha(c) && !(digits && (SDL_isdigit(c) || c == '_'))) {
            return false;
        }
    }
    return true;
}

static void Local_Parse(localDemo_t* d) {
    char base[128], *p, sep;
    const char* field[6];
    int n = 0;
    size_t i;

    SDL_strlcpy(base, d->file, sizeof(base));
    p = SDL_strrchr(base, '.');
    if (p) {
        *p = '\0';
    }
    SDL_strlcpy(d->title, base, sizeof(d->title));
    d->map[0] = d->mode[0] = '\0';
    sep = SDL_strchr(base, '~') ? '~' : '-';
    p = base;
    while (n < 6) {
        char* cut = SDL_strchr(p, sep);

        field[n++] = p;
        if (!cut) {
            break;
        }
        *cut = '\0';
        p = cut + 1;
    }
    if (sep == '~' && n >= 4) {
        field[0] = field[2];
        field[1] = field[3];
    } else if (sep == '-' && n >= 5 && !SDL_strcasecmp(field[1], "vs")) {
        int k = 4;

        while (k < n && !SDL_isdigit((unsigned char)field[k][0])) {
            k++;
        }
        if (k >= n) {
            return;
        }
        field[0] = "Duel";
        field[1] = field[k - 1];
    } else if (sep == '-' && n >= 3) {
        int k = 2;

        while (k < n && !SDL_isdigit((unsigned char)field[k][0])) {
            k++;
        }
        if (k >= n) {
            return;
        }
        field[1] = field[k - 1];
    } else {
        return;
    }
    if (!Local_Word(field[0], sizeof(d->mode), false) || !Local_Word(field[1], sizeof(d->map), true)) {
        return;
    }
    SDL_strlcpy(d->mode, field[0], sizeof(d->mode));
    SDL_strlcpy(d->map, field[1], sizeof(d->map));
    for (i = 0; d->map[i]; i++) {
        d->map[i] = (char)SDL_tolower((unsigned char)d->map[i]);
    }
}

static SDL_EnumerationResult SDLCALL Local_Each(void* data, const char* dir, const char* name) {
    char path[1200];
    const char* ext = SDL_strrchr(name, '.');
    SDL_PathInfo info;
    SDL_DateTime dt;
    localDemo_t* d;

    (void)data;
    if (!ext || SDL_strncasecmp(ext, ".dm_", 4) || SDL_strlen(name) >= sizeof(localDemos[0].file) || !Demo_SafeName(name)) {
        return SDL_ENUM_CONTINUE;
    }
    SDL_snprintf(path, sizeof(path), "%s%s", dir, name);
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) {
        return SDL_ENUM_CONTINUE;
    }
    if (localCount < LOCAL_MAX) {
        d = &localDemos[localCount++];
    } else {
        int i, oldest = 0;

        for (i = 1; i < localCount; i++) {
            if (localDemos[i].when < localDemos[oldest].when) {
                oldest = i;
            }
        }
        if (info.modify_time <= localDemos[oldest].when) {
            return SDL_ENUM_CONTINUE;
        }
        d = &localDemos[oldest];
    }
    SDL_zerop(d);
    SDL_strlcpy(d->file, name, sizeof(d->file));
    d->bytes = (Sint64)info.size;
    d->when = info.modify_time;
    if (SDL_TimeToDateTime(info.modify_time, &dt, true)) {
        SDL_snprintf(d->day, sizeof(d->day), "%04d-%02d-%02d", dt.year, dt.month, dt.day);
        SDL_snprintf(d->hour, sizeof(d->hour), "%02d:%02d", dt.hour, dt.minute);
    }
    Local_Parse(d);
    return SDL_ENUM_CONTINUE;
}

static int SDLCALL Local_Order(const void* a, const void* b) {
    const localDemo_t* x = (const localDemo_t*)a;
    const localDemo_t* y = (const localDemo_t*)b;
    int by = sortBy[SORT_LOCAL].col, d = 0;

    if (by == 0) {
        d = SDL_strcasecmp(x->map[0] ? x->map : x->title, y->map[0] ? y->map : y->title);
    } else if (by == 2) {
        d = x->bytes < y->bytes ? 1 : x->bytes > y->bytes ? -1 : 0;
    } else {
        d = x->when < y->when ? 1 : x->when > y->when ? -1 : 0;
    }
    if (d) {
        return d * Sort_Sign(SORT_LOCAL);
    }
    return x->when < y->when ? 1 : x->when > y->when ? -1 : SDL_strcmp(x->file, y->file);
}

static void Local_Scan(void) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%sbaseqz/demos", basePath);
    localCount = 0;
    SDL_EnumerateDirectory(path, Local_Each, NULL);
    if (localCount > 1) {
        SDL_qsort(localDemos, (size_t)localCount, sizeof(localDemos[0]), Local_Order);
    }
    localAt = SDL_GetTicks();
}

static void Local_Folder(void) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%sbaseqz/demos", basePath);
    SDL_CreateDirectory(path);
    Path_Reveal(path);
}

static void Local_Row(const localDemo_t* d, int index, float x, float y, const float* col, bool days) {
    char line[160], size[24], when[24];
    float mid = y + Row_Size() * 0.5f, bh = 32.0f, by = mid - bh * 0.5f;
    Uint32 ink;

    Map_Row(d->map, x, y, LIST_W, Row_Size(), 0.0f);
    Row_Shot(d->map, x + 8.0f, mid);
    if (d->map[0]) {
        SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(d->mode), Map_Title(d->map));
        Draw_CapsFit(FONT_HUB_SEASON, col[0], rowsTight ? mid : mid - 8.0f, tone.ink, line, 0.4f, col[1] - col[0] - 14.0f);
        if (!rowsTight) {
            Hub_Fit(FONT_HUB_DATO, col[0], mid + 10.0f, tone.ink2, d->file, col[1] - col[0] - 14.0f);
        }
    } else {
        Hub_Fit(FONT_HUB_RIVAL, col[0], mid, tone.ink, d->title, col[1] - col[0] - 14.0f);
    }
    if (!days && d->day[0] && d->hour[0]) {
        SDL_snprintf(when, sizeof(when), "%.2s-%.2s %s", d->day + 8, d->day + 5, d->hour);
    } else {
        SDL_strlcpy(when, d->hour[0] ? d->hour : "-", sizeof(when));
    }
    Hub_Plain(FONT_HUB_DATO, col[1], mid, tone.ink2, when, 0.0f);
    Demo_Size((int)SDL_min(d->bytes, (Sint64)SDL_MAX_SINT32), size, sizeof(size));
    Hub_Plain(FONT_HUB_DATO, col[2], mid, tone.ink2, size, 0.0f);
    Row_Fill(HIT_LOCAL_PLAY, index, false, col[3], by, 32.0f, bh, &ink);
    Draw_Spin(&iconPlay, col[3] + (32.0f - CHECK_ICON) * 0.5f + 1.0f, mid - CHECK_ICON * 0.5f, 0.0f, ink);
}

static float Local_View(float y, float top) {
    float x = LIST_X, w = LIST_W, bw = Caps_Width(FONT_BOXBTN, T(TXT_DEMO_FOLDER), TRACK_BUTTON) + 36.0f;
    float col[4], ty, body, ry;
    int i, n;
    bool days = sortBy[SORT_LOCAL].col == 1;

    Hub_Button(BTN_HUB_FOLDER, HUB_IN + HUB_CW - bw, hubClub ? top - 10.0f : top, T(TXT_DEMO_FOLDER), tone.p3, tone.p4);
    if (!localAt || SDL_GetTicks() - localAt > 5000) {
        Local_Scan();
    }
    if (!localCount) {
        body = Hub_Empty(0.0f, 0.0f, w, T(TXT_DEMO_LOCAL_EMPTY), false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + (hubClub ? HUB_PAD : 8.0f), w, T(TXT_DEMO_LOCAL_EMPTY), true);
        return y + HUB_PAD * 2.0f + body;
    }
    for (body = 28.0f, i = 0; i < localCount; i++) {
        body += days && (!i || SDL_strcmp(localDemos[i].day, localDemos[i - 1].day)) ? DEMO_DAY : 0.0f;
        body += !days || Day_Folded(localDemos[i].day) < 0 ? Row_Size() : 0.0f;
    }
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    col[3] = x + w - 8.0f - 32.0f;
    col[2] = col[3] - 14.0f - 72.0f;
    col[1] = col[2] - 14.0f - (days ? 56.0f : 104.0f);
    col[0] = x + 8.0f + 64.0f + 14.0f;
    Sort_Head(SORT_LOCAL, 0, col[0], 0.0f, ty, 0, T(TXT_DEMO_NAME));
    Sort_Head(SORT_LOCAL, 1, col[1], 0.0f, ty, 0, T(TXT_DEMO_TIME));
    Sort_Head(SORT_LOCAL, 2, col[2], 0.0f, ty, 0, T(TXT_DEMO_SIZE));
    ry = ty + 28.0f;
    for (i = 0; i < localCount; i++) {
        if (days && (!i || SDL_strcmp(localDemos[i].day, localDemos[i - 1].day))) {
            for (n = 1; i + n < localCount && !SDL_strcmp(localDemos[i].day, localDemos[i + n].day); n++) {
            }
            if (Hub_Visible(ry, DEMO_DAY)) {
                Day_Head(localDemos[i].day, n, !i, x, ry, w);
            }
            ry += DEMO_DAY;
        }
        if (days && Day_Folded(localDemos[i].day) >= 0) {
            continue;
        }
        if (Hub_Visible(ry, Row_Size())) {
            Local_Row(&localDemos[i], i, x, ry, col, days);
        }
        ry += Row_Size();
    }
    return y + HUB_PAD * 2.0f + body;
}

static float Hub_DemosView(float y) {
    static const char* modes[HUB_DEMO_MODES + 1];
    const char* tabs[3] = {T(TXT_DEMO_LOCAL), T(TXT_DEMO_CLUB), T(TXT_DEMO_MINE)};
    const hubDemos_t* ds = &hubDemos;
    const char* modeName = hubDemoMode ? hubModeName[hubDemoModes[hubDemoMode - 1]] : NULL;
    char line[128];
    float x = LIST_X, w = LIST_W, ty, body;
    bool mine = Club_On();
    int i, selected = hubDemoLocal ? 0 : !hubDemoWho[0] ? 1 : mine && !SDL_strcmp(hubDemoWho, meProfile.steamId) ? 2 : -1;

    if (!mine) {
        return Local_View(y + SEG_H + 20.0f, y);
    }
    Club_Tabs(BTN_HUB_SUB_0, 3, tabs, selected, y);
    if (hubDemoLocal) {
        return Local_View(y + TABS_H, y);
    }
    modes[0] = T(TXT_HUB_ALL);
    for (i = 0; i < HUB_DEMO_MODES; i++) {
        modes[i + 1] = hubModeName[hubDemoModes[i]];
    }
    Club_Subs(BTN_HUB_MODE_0, HUB_DEMO_MODES + 1, modes, hubDemoMode, y);
    y += TABS_TWO;
    if (!Slot_Ready(&slotDemos) || ds->status != PRO_READY) {
        return Hub_Status(y, &slotDemos, TXT_HUB_FAILED);
    }
    if (!ds->count) {
        if (modeName) {
            SDL_snprintf(line, sizeof(line), T(TXT_DEMO_EMPTY_MODE), modeName);
        } else {
            SDL_strlcpy(line, T(TXT_DEMO_EMPTY), sizeof(line));
        }
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    body = Demo_ListHeight(ds, ds->count) + (ds->pages > 1 ? 24.0f + 40.0f : 0.0f);
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    Hub_Pages(Demo_List(ds, ds->count, false, x, ty, w) + 24.0f, ds->page, ds->pages);
    return y + HUB_PAD * 2.0f + body;
}

static float Hub_ProDemos(float y) {
    const hubDemos_t* ds = &hubProDemos;
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, body, ty, bw;
    int count;

    if (!Slot_Ready(&slotProDemos) || ds->status != PRO_READY) {
        return y;
    }
    y += HUB_SECTION;
    count = SDL_min(ds->count, HUB_DEMO_MINI);
    if (!count) {
        body = Hub_Empty(0.0f, 0.0f, w, T(TXT_DEMO_EMPTY), false);
        ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_DEMOS), NULL) + 16.0f;
        Hub_Empty(x, ty, w, T(TXT_DEMO_EMPTY), true);
        return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
    }
    body = Demo_ListHeight(ds, count);
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_DEMOS), NULL) + 16.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SEE_ALL), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_DEMOS_ALL, HUB_IN + HUB_CW - HUB_PAD - bw, y + HUB_PAD - 8.0f, T(TXT_HUB_SEE_ALL), tone.p3, tone.p4);
    Demo_List(ds, count, true, x, ty, w);
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static void Rank_Columns(float x, float w, bool clutch, const int* labels, float* col, float* width) {
    static const float fixedCa[9] = {52.0f, 0.0f, 144.0f, 80.0f, 104.0f, 72.0f, 48.0f, 64.0f, 56.0f};
    static const float fixed[7] = {52.0f, 0.0f, 144.0f, 80.0f, 48.0f, 64.0f, 56.0f};
    int n = clutch ? 9 : 7, i;
    float sum = 0.0f, f[9];

    for (i = 0; i < n; i++) {
        f[i] = clutch ? fixedCa[i] : fixed[i];
        if (i > 1) {
            f[i] = SDL_max(f[i], Caps_Width(FONT_HUB_MONO, T(labels[i]), 1.6f) + 8.0f);
        }
        sum += f[i];
    }
    for (i = 0; i < n; i++) {
        width[i] = i == 1 ? w - sum - 10.0f * (float)(n - 1) : f[i];
        col[i] = i ? col[i - 1] + width[i - 1] + 10.0f : x;
    }
}

static float Hub_RankView(float y) {
    static const char* modes[HUB_RANK_MODES];
    const hubRanking_t* rk = &hubRank;
    int mode = hubRankModes[hubRankMode], labels[9], n, i, pages;
    bool clutch = mode == 0;
    float col[9], width[9], x = LIST_X, w = LIST_W, ty, body;
    char line[128], num[24];

    for (i = 0; i < HUB_RANK_MODES; i++) {
        modes[i] = hubModeName[hubRankModes[i]];
    }
    Club_Tabs(BTN_HUB_MODE_0, HUB_RANK_MODES, modes, hubRankMode, y);
    y += TABS_H;
    if (!Slot_Ready(&slotRank) || rk->status != PRO_READY) {
        return Hub_Status(y, &slotRank, TXT_HUB_FAILED);
    }
    if (!rk->count) {
        SDL_snprintf(line, sizeof(line), T(TXT_HUB_RANK_EMPTY), hubModeName[mode]);
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    pages = (rk->total + HUB_RANK_PAGE - 1) / HUB_RANK_PAGE;
    body = 28.0f + (float)rk->count * RANK_ROW + (pages > 1 ? 24.0f + 40.0f : 0.0f);
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    n = 0;
    labels[n++] = TXT_HUB_COL_RANK;
    labels[n++] = TXT_HUB_COL_PLAYER;
    labels[n++] = TXT_HUB_COL_GAMES;
    labels[n++] = TXT_HUB_COL_WINS;
    if (clutch) {
        labels[n++] = TXT_HUB_COL_UEP;
        labels[n++] = TXT_HUB_COL_CLUTCH;
    }
    labels[n++] = TXT_HUB_TIER;
    labels[n++] = TXT_HUB_COL_ELO;
    labels[n++] = TXT_HUB_COL_KD;
    Rank_Columns(x + 8.0f, w - 16.0f, clutch, labels, col, width);
    for (i = 0; i < n; i++) {
        if (i == 1) {
            Draw_Caps(FONT_HUB_MONO, col[i], ty + 10.0f, tone.ink2, T(labels[i]), 1.6f);
        } else {
            Hub_CapsCenter(FONT_HUB_MONO, col[i] + width[i] * 0.5f, ty + 10.0f, tone.ink2, T(labels[i]), 1.6f);
        }
    }
    for (i = 0; i < rk->count; i++) {
        const hubRank_t* r = &rk->rows[i];
        const pic_t* cover = r->banner[0] ? Pic_Get("R:", r->banner) : NULL;
        float ry = ty + 28.0f + RANK_ROW * (float)i, mid = ry + RANK_ROW * 0.5f, hot, nx, fade = slideFade;
        int c = 2;

        if (!Hub_Visible(ry, RANK_ROW)) {
            continue;
        }
        hot = Hub_Hit(HIT_PLAYER, i, r->steamId, x, ry, w, RANK_ROW);
        if (r->inactive) {
            slideFade = fade * (0.45f + 0.45f * hot);
        }
        if (cover) {
            Draw_Banner(&cover->img, x, ry + 1.0f, w, RANK_ROW - 2.0f, LINE_R, (0.46f + 0.24f * hot) * cover->heat, 1.0f);
        } else {
            Hub_RowBack(x, ry, w, RANK_ROW, hot);
        }
        SDL_strlcpy(line, r->rank > 0 ? "" : "\xe2\x80\x94", sizeof(line));
        if (r->rank > 0) {
            SDL_snprintf(line, sizeof(line), "#%d", r->rank);
        }
        if (cover) {
            Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), line);
        }
        Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid, r->rank > 0 ? tone.ink : tone.ink2, line);
        nx = Hub_Badges(r->raw, r->avatar, r->country, r->clan, r->clanPic, r->clanTag, col[1], mid);
        if (cover) {
            runePlain = true;
            Draw_NameFit(FONT_HUB_RANKNAME, nx, mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), r->raw, 0.0f, col[1] + width[1] - nx);
            runePlain = false;
        }
        Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, r->raw, 0.0f, col[1] + width[1] - nx);
        SDL_snprintf(line, sizeof(line), "%d", r->games);
        Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
        c++;
        if (r->haveWin) {
            SDL_snprintf(line, sizeof(line), "%d %%", r->winRate);
        } else {
            SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
        }
        Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
        c++;
        if (clutch) {
            if (r->haveLast && r->counted >= HUB_RANK_LEAST) {
                SDL_snprintf(line, sizeof(line), "%.2f", (double)r->lastAlive / (double)r->counted);
            } else {
                SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            }
            Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
            c++;
            if (r->haveClutch && r->lastAlive > 0 && r->counted >= HUB_RANK_LEAST) {
                SDL_snprintf(line, sizeof(line), "%d %%", (int)SDL_floorf((float)r->clutches * 100.0f / (float)r->lastAlive + 0.5f));
            } else {
                SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            }
            Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
            c++;
        }
        Hub_Icon(hubTierImage[Tier_Of(r->rating)], col[c] + width[c] * 0.5f, mid, 24.0f);
        c++;
        SDL_snprintf(line, sizeof(line), "%d", r->rating);
        Hub_Center(FONT_HUB_RANKNUM, col[c] + width[c] * 0.5f, mid, tone.ink, line);
        c++;
        SDL_snprintf(num, sizeof(num), "%.2f", r->kd);
        Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, num);
        slideFade = fade;
    }
    Hub_Pages(ty + 28.0f + RANK_ROW * (float)rk->count + 24.0f, hubRankPage, pages);
    return y + HUB_PAD * 2.0f + body;
}

static float Clan_Flag(const char* avatar, float x, float mid, float w, float h, float radius) {
    const pic_t* pic = Pic_Get("c:", avatar[0] ? avatar : CLAN_DEFAULT_URL);

    if (pic) {
        Draw_RoundImage(&pic->img, x, mid - h * 0.5f, w, h, radius, Col_Gray(1.0f, pic->heat));
    } else {
        Draw_Round(x, mid - h * 0.5f, w, h, radius, tone.p3);
    }
    return x + w;
}

static void Clan_Columns(float x, float w, float* col, float* width) {
    static const float fixed[6] = {52.0f, 0.0f, 96.0f, 48.0f, 64.0f, 56.0f};
    float sum = 0.0f;
    int i;

    for (i = 0; i < 6; i++) {
        sum += fixed[i];
    }
    for (i = 0; i < 6; i++) {
        width[i] = i == 1 ? w - sum - 50.0f : fixed[i];
        col[i] = i ? col[i - 1] + width[i - 1] + 10.0f : x;
    }
}

static void Clan_Head(float ty, const float* col, const float* width) {
    static const int labels[6] = {TXT_HUB_COL_RANK, TXT_CLAN_COL, TXT_CLAN_PEOPLE, TXT_HUB_TIER, TXT_HUB_COL_ELO, TXT_HUB_COL_KD};
    int i;

    for (i = 0; i < 6; i++) {
        Sort_Head(SORT_CLANS, i, col[i], width[i], ty, i == 1 ? 0 : 1, T(labels[i]));
    }
}

static int SDLCALL Clan_Order(const void* a, const void* b) {
    int ia = *(const int*)a, ib = *(const int*)b, d = 0;
    const hubClan_t* x = &hubClans.clans[ia];
    const hubClan_t* y = &hubClans.clans[ib];

    switch (sortBy[SORT_CLANS].col) {
        case 0:
            if (x->ranked != y->ranked) {
                return x->ranked ? -1 : 1;
            }
            d = x->rank - y->rank;
            break;
        case 1:
            d = Name_Order(x->name, y->name);
            break;
        case 2:
            d = y->members - x->members;
            break;
        case 5:
            d = Sort_Floats(y->kd, x->kd);
            break;
        default:
            d = y->elo - x->elo;
            break;
    }
    return d ? d * Sort_Sign(SORT_CLANS) : ia - ib;
}

static float Clan_Pill(float x, float mid, bool draw) {
    const char* text = T(TXT_HUB_UNRANKED);
    float w = Caps_Width(FONT_HUB_MARK, text, 1.2f) + 18.0f;

    if (draw) {
        Draw_Round(x, mid - 9.0f, w, 18.0f, 9.0f, tone.p3);
        Draw_Caps(FONT_HUB_MARK, x + 9.0f, mid, tone.ink2, text, 1.2f);
    }
    return w;
}

static void Clan_Row(int index, float x, float y, float w, const float* col, const float* width) {
    const hubClan_t* c = &hubClans.clans[index];
    const pic_t* pic;
    float mid = y + CLAN_ROW * 0.5f, hot, nx, room, fade = slideFade, pill = c->ranked ? 0.0f : Clan_Pill(0.0f, 0.0f, false) + 10.0f;
    char line[48];

    hot = Hub_Hit(HIT_CLAN, index, "", x, y, w, CLAN_ROW);
    if (!c->ranked) {
        slideFade = fade * (0.45f + 0.35f * hot);
    }
    Hub_RowBack(x, y, w, CLAN_ROW, hot);
    if (c->ranked) {
        SDL_snprintf(line, sizeof(line), "#%d", c->rank);
        Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid, tone.ink, line);
    } else {
        Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid, tone.ink2, "\xe2\x80\x94");
    }
    nx = Clan_Flag(c->avatar, col[1], mid, 44.0f, 22.0f, 6.0f) + 10.0f;
    pic = c->country[0] ? Pic_Get("f:", c->country) : NULL;
    if (pic) {
        Draw_Image(&pic->img, nx, mid - FLAG_SIDE * 0.5f, FLAG_SIDE, FLAG_SIDE, pic->heat);
    }
    nx += FLAG_SIDE + 10.0f;
    room = col[1] + width[1] - nx - pill;
    nx += Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, c->name, 0.0f, room);
    if (!c->ranked) {
        Clan_Pill(nx + 10.0f, mid, true);
    }
    SDL_snprintf(line, sizeof(line), "%d", c->members);
    Hub_Center(FONT_HUB_RANKSTAT, col[2] + width[2] * 0.5f, mid, tone.ink2, line);
    Hub_Icon(hubTierImage[Tier_Of(c->elo)], col[3] + width[3] * 0.5f, mid, 24.0f);
    SDL_snprintf(line, sizeof(line), "%d", c->elo);
    Hub_Center(FONT_HUB_RANKNUM, col[4] + width[4] * 0.5f, mid, tone.ink, line);
    SDL_snprintf(line, sizeof(line), "%.2f", c->kd);
    Hub_Center(FONT_HUB_RANKSTAT, col[5] + width[5] * 0.5f, mid, tone.ink2, line);
    slideFade = fade;
}

static float Hub_ClansView(float y) {
    static const char* modes[HUB_RANK_MODES];
    const hubClans_t* cs = &hubClans;
    float col[6], width[6], x = LIST_X, w = LIST_W, ty, body;
    char line[160];
    int i, order[HUB_CLAN_MAX];

    for (i = 0; i < HUB_RANK_MODES; i++) {
        modes[i] = hubModeName[hubRankModes[i]];
    }
    Club_Tabs(BTN_HUB_MODE_0, HUB_RANK_MODES, modes, hubClansMode, y);
    y += TABS_H;
    if (!Slot_Ready(&slotClans) || cs->status != PRO_READY) {
        return Hub_Status(y, &slotClans, TXT_HUB_FAILED);
    }
    if (!cs->count) {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_NONE_IN), Text_Upper(hubModeName[hubRankModes[hubClansMode]]));
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    body = 28.0f + (float)cs->count * CLAN_ROW;
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    Clan_Columns(x + 8.0f, w - 16.0f, col, width);
    Clan_Head(ty, col, width);
    for (i = 0; i < cs->count; i++) {
        order[i] = i;
    }
    SDL_qsort(order, (size_t)cs->count, sizeof(order[0]), Clan_Order);
    for (i = 0; i < cs->count; i++) {
        float ry = ty + 28.0f + CLAN_ROW * (float)i;

        if (Hub_Visible(ry, CLAN_ROW)) {
            Clan_Row(order[i], x, ry, w, col, width);
        }
    }
    return y + HUB_PAD * 2.0f + body;
}

static const char* Clan_People(int count) {
    static char line[48];

    if (count == 1) {
        SDL_strlcpy(line, T(TXT_CLAN_ONE), sizeof(line));
    } else {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_MANY), count);
    }
    return line;
}

static float Clan_Header(float y) {
    const hubClanPage_t* cp = &hubClan;
    const pic_t* pic;
    char line[200], clean[96];
    float cover = SDL_floorf(HUB_CW * 215.0f / 1000.0f), strip, top, tx, mid, bw, ax, ay, x;
    bool title = cp->title[0] != '\0';

    strip = 16.0f + 36.0f + (title ? 24.0f : 0.0f) + 10.0f + 16.0f + 18.0f;
    Draw_Round(HUB_IN, y, HUB_CW, cover + strip, CARD_R, tone.p3);
    pic = cp->banner[0] ? Pic_Get("B:", cp->banner) : NULL;
    if (pic) {
        Draw_RoundImage(&pic->img, HUB_IN, y, HUB_CW, cover + CARD_R, CARD_R, Col_Gray(1.0f, pic->heat));
    } else if ((pic = Pic_Get("z:", cp->avatar[0] ? cp->avatar : CLAN_DEFAULT_URL)) != NULL) {
        Draw_RoundZoom(&pic->img, HUB_IN, y, HUB_CW, cover + CARD_R, CARD_R, Col_Gray(1.0f, pic->heat), 1.25f);
        Draw_Round(HUB_IN, y, HUB_CW, cover + CARD_R, CARD_R, Col_Alpha(COL_BLACK, 0.3f * pic->heat));
    }
    Draw_Rect(HUB_IN, y + cover, HUB_CW, CARD_R, tone.p3);
    top = y + cover;
    ax = HUB_IN + 28.0f;
    ay = top + 16.0f - 54.0f;
    pic = Pic_Get("R:", cp->avatar[0] ? cp->avatar : CLAN_DEFAULT_URL);
    Draw_Round(ax, ay, 176.0f, 94.0f, CELL_R, tone.p4);
    if (pic) {
        Draw_RoundZoom(&pic->img, ax, ay, 176.0f, 94.0f, CELL_R, Col_Gray(1.0f, pic->heat), 1.12f);
    }
    tx = ax + 176.0f + 18.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SITE), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_SITE, HUB_IN + HUB_CW - 28.0f - bw, top + (strip - 40.0f) * 0.5f, T(TXT_HUB_SITE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    mid = top + 16.0f + 18.0f;
    Draw_NameFit(FONT_HUB_NAME, tx, mid, tone.ink, Text_Upper(cp->name), 1.2f, HUB_IN + HUB_CW - 28.0f - bw - 24.0f - tx);
    mid += 18.0f;
    if (title) {
        Draw_CapsFit(FONT_HUB_TITLE, tx, mid + 6.0f + 9.0f, cp->titleColor, cp->title, 0.42f, HUB_IN + HUB_CW - 28.0f - bw - 24.0f - tx);
        mid += 24.0f;
    }
    mid += 10.0f + 8.0f;
    x = tx;
    if (cp->country[0]) {
        pic = Pic_Get("f:", cp->country);
        if (pic) {
            Draw_Image(&pic->img, x, mid - 8.0f, 16.0f, 16.0f, pic->heat);
            x += 22.0f;
        }
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, Country_Name(cp->country), 0.48f);
        x += Caps_Width(FONT_HUB_DATA, Country_Name(cp->country), 0.48f) + 16.0f;
    }
    Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, Clan_People(cp->members), 0.48f);
    x += Caps_Width(FONT_HUB_DATA, Clan_People(cp->members), 0.48f) + 16.0f;
    if (cp->sinceMonth) {
        Date_Text(clean, sizeof(clean), T(TXT_DATE_MONTH_YEAR), -1, 0, cp->sinceMonth, cp->sinceYear);
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_FORMED), clean);
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink2, line, 0.48f);
    }
    return top + strip;
}

static float Clan_Person(float x, float ty, float w, float h, int label, const char* steamId, const char* raw, const char* avatar, int elo, bool haveElo) {
    char line[64];
    const pic_t* pic;
    float hot = Hub_Hit(HIT_PLAYER, 0, steamId, x, ty, w, h), o;

    o = Hub_Tile(x, ty, w, h, T(label), Col_Mix(tone.p3, tone.p4, hot));
    pic = avatar[0] ? Pic_Get("A:", avatar) : NULL;
    if (pic) {
        Draw_RoundImage(&pic->img, x + TILE_PAD, ty + o + 38.0f, 48.0f, 48.0f, CELL_R, Col_Gray(1.0f, pic->heat));
    } else {
        Hub_Initial(raw, x + TILE_PAD, ty + o + 38.0f, 48.0f, CELL_R, FONT_HUB_RANKNAME);
    }
    Draw_NameFit(FONT_HUB_RANKNAME, x + TILE_PAD, ty + o + 104.0f, tone.ink, Text_Upper(raw), 0.0f, w - TILE_PAD * 2.0f);
    if (haveElo) {
        SDL_snprintf(line, sizeof(line), "%d %s ELO", elo, Text_Upper(hubModeName[hubClanModes[hubClanMode]]));
        Draw_CapsFit(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 125.0f, tone.ink2, line, 0.84f, w - TILE_PAD * 2.0f);
    }
    return o;
}

static float Clan_StatsCard(float y) {
    const hubClanPage_t* cp = &hubClan;
    char mode[16], line[96], sub[96];
    int losses = SDL_max(0, cp->played - cp->wins), rate = cp->played > 0 ? (int)SDL_floorf((float)cp->wins * 100.0f / (float)cp->played + 0.5f) : 0;
    int n = cp->star >= 0 ? 5 : 4;
    float inner = HUB_CW - HUB_PAD * 2.0f, unit = (inner - 10.0f * (float)(n - 1)) / (1.55f + (float)(n - 1)), x, w, ty, o, h = TILE_HIGH, hot;

    SDL_strlcpy(mode, Text_Upper(hubModeName[hubClanModes[hubClanMode]]), sizeof(mode));
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + h, T(TXT_HUB_STATS), mode) + 16.0f;
    x = HUB_IN + HUB_PAD;

    w = unit * 1.55f;
    Hub_Tile(x, ty, w, h, T(TXT_HUB_TIER), tone.p3);
    Hub_Icon(hubTierImage[Tier_Of(cp->elo)], x + TILE_PAD + 28.0f, ty + 88.3f, 56.0f);
    SDL_snprintf(line, sizeof(line), "%d", cp->elo);
    Hub_Plain(FONT_HUB_FIGURE, x + TILE_PAD + 56.0f + 16.0f, ty + 81.0f, tone.ink, line, 0.28f);
    SDL_snprintf(line, sizeof(line), T(TXT_CLAN_AVG_ELO), mode);
    Draw_CapsFit(FONT_HUB_LABEL, x + TILE_PAD + 56.0f + 16.0f, ty + 103.0f, tone.ink2, line, 0.84f, w - TILE_PAD * 2.0f - 56.0f - 16.0f);
    x += w + 10.0f;

    w = unit;
    if (cp->rank > 0) {
        hot = hubLive ? heat[BTN_HUB_RANKLINK] : 0.0f;
        o = Hub_Tile(x, ty, w, h, T(TXT_CLAN_RANKING), Col_Mix(tone.p3, tone.p4, hot));
        Hub_Set(BTN_HUB_RANKLINK, x, ty, w, h);
        SDL_snprintf(line, sizeof(line), "#%d", cp->rank);
        SDL_snprintf(sub, sizeof(sub), T(TXT_CLAN_TOTAL), cp->total);
    } else {
        o = Hub_Tile(x, ty, w, h, T(TXT_CLAN_RANKING), tone.p3);
        SDL_strlcpy(line, T(TXT_HUB_UNRANKED), sizeof(line));
        SDL_snprintf(sub, sizeof(sub), T(TXT_CLAN_NOT_IN), mode);
    }
    Hub_Figure(x + TILE_PAD, ty + o + 59.3f, w - TILE_PAD * 2.0f, line);
    Caps_Wrap(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 85.4f, 14.7f, tone.ink2, sub, 0.84f, w - TILE_PAD * 2.0f, true);
    x += w + 10.0f;

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_RECORD), tone.p3);
    SDL_snprintf(line, sizeof(line), "%d-%d", cp->wins, losses);
    Hub_Figure(x + TILE_PAD, ty + o + 59.3f, w - TILE_PAD * 2.0f, line);
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_WINRATE), rate);
    o += 14.7f * (float)(Caps_Wrap(FONT_HUB_LABEL, x + TILE_PAD, ty + o + 85.4f, 14.7f, tone.ink2, line, 0.84f, w - TILE_PAD * 2.0f, true) - 1);
    Draw_Round(x + TILE_PAD, ty + o + 106.7f, w - TILE_PAD * 2.0f, 4.0f, 2.0f, tone.p1);
    if (rate > 0) {
        Draw_Round(x + TILE_PAD, ty + o + 106.7f, SDL_max(4.0f, (w - TILE_PAD * 2.0f) * (float)rate / 100.0f), 4.0f, 2.0f, tone.ink);
    }
    x += w + 10.0f;

    if (cp->founder >= 0) {
        const hubMember_t* f = &cp->men[cp->founder];

        Clan_Person(x, ty, w, h, TXT_CLAN_FOUNDER, f->steamId, cp->founderRaw[0] ? cp->founderRaw : f->raw, f->avatar, f->rating, true);
    } else {
        Clan_Person(x, ty, w, h, TXT_CLAN_FOUNDER, cp->founderId, cp->founderRaw, "", 0, false);
    }
    x += w + 10.0f;

    if (cp->star >= 0) {
        const hubMember_t* s = &cp->men[cp->star];

        Clan_Person(x, ty, w, h, TXT_CLAN_STAR, s->steamId, s->raw, s->avatar, s->rating, true);
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + h;
}

static void Roster_Columns(float x, float w, float* col, float* width) {
    static const float fixed[5] = {52.0f, 0.0f, 48.0f, 64.0f, 88.0f};
    float sum = 0.0f;
    int i;

    for (i = 0; i < 5; i++) {
        sum += fixed[i];
    }
    for (i = 0; i < 5; i++) {
        width[i] = i == 1 ? w - sum - 48.0f : fixed[i];
        col[i] = i ? col[i - 1] + width[i - 1] + 12.0f : x;
    }
}

static int SDLCALL Roster_Order(const void* a, const void* b) {
    static const int weight[4] = {0, 1, 3, 2};
    int ia = *(const int*)a, ib = *(const int*)b, d = 0;
    const hubMember_t* x = &hubClan.men[ia];
    const hubMember_t* y = &hubClan.men[ib];

    switch (sortBy[SORT_ROSTER].col) {
        case 0:
            if ((x->rank > 0) != (y->rank > 0)) {
                return x->rank > 0 ? -1 : 1;
            }
            d = x->rank - y->rank;
            break;
        case 1:
            d = Name_Order(x->raw, y->raw);
            break;
        case 4:
            d = weight[x->role & 3] - weight[y->role & 3];
            break;
        default:
            d = y->rating - x->rating;
            break;
    }
    return d ? d * Sort_Sign(SORT_ROSTER) : ia - ib;
}

static float Clan_RosterCard(float y) {
    static const int roles[4] = {TXT_CLAN_FOUNDER, TXT_CLAN_ADMIN, TXT_CLAN_MEMBER, TXT_CLAN_MOD};
    const hubClanPage_t* cp = &hubClan;
    float col[5], width[5], x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body, nx;
    char line[48];
    int i, order[HUB_CLAN_MEN];

    body = 28.0f + (float)cp->count * ROSTER_ROW;
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_CLAN_ROSTER), Text_Upper(Clan_People(cp->members))) + 16.0f;
    Roster_Columns(x + 8.0f, w - 16.0f, col, width);
    Sort_Head(SORT_ROSTER, 0, col[0], width[0], ty, 0, T(TXT_HUB_COL_RANK));
    Sort_Head(SORT_ROSTER, 1, col[1], width[1], ty, 0, T(TXT_HUB_COL_PLAYER));
    Sort_Head(SORT_ROSTER, 2, col[2], width[2], ty, 1, T(TXT_HUB_TIER));
    Sort_Head(SORT_ROSTER, 3, col[3], width[3], ty, 2, T(TXT_HUB_COL_ELO));
    Sort_Head(SORT_ROSTER, 4, col[4], width[4], ty, 2, T(TXT_CLAN_ROLE));
    for (i = 0; i < cp->count; i++) {
        order[i] = i;
    }
    SDL_qsort(order, (size_t)cp->count, sizeof(order[0]), Roster_Order);
    for (i = 0; i < cp->count; i++) {
        const hubMember_t* m = &cp->men[order[i]];
        const pic_t* cover = m->banner[0] ? Pic_Get("R:", m->banner) : NULL;
        float ry = ty + 28.0f + ROSTER_ROW * (float)i, mid = ry + ROSTER_ROW * 0.5f, hot;
        const char* role = T(roles[m->role]);
        Uint32 rankInk = tone.ink;

        if (!Hub_Visible(ry, ROSTER_ROW)) {
            continue;
        }
        hot = Hub_Hit(HIT_PLAYER, i, m->steamId, x, ry, w, ROSTER_ROW);
        if (cover) {
            Draw_Banner(&cover->img, x, ry + 1.0f, w, ROSTER_ROW - 2.0f, LINE_R, (0.46f + 0.24f * hot) * cover->heat, 1.0f);
        } else {
            Hub_RowBack(x, ry, w, ROSTER_ROW, hot);
        }
        if (m->rank > 0) {
            SDL_snprintf(line, sizeof(line), "#%d", m->rank);
        } else if (m->why == WHY_PLACEMENT) {
            if (m->left > 0) {
                SDL_snprintf(line, sizeof(line), "%d", m->left);
            } else {
                SDL_strlcpy(line, T(TXT_CLAN_CAL), sizeof(line));
            }
            rankInk = tone.gold;
        } else {
            SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            rankInk = tone.ink2;
        }
        if (cover) {
            Hub_Plain(FONT_HUB_RANKNUM, col[0], mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), line, 0.0f);
        }
        Hub_Plain(FONT_HUB_RANKNUM, col[0], mid, rankInk, line, 0.0f);
        nx = Hub_Badges(m->raw, m->avatar, m->country, true, cp->avatar, cp->tag, col[1], mid);
        if (cover) {
            runePlain = true;
            Draw_NameFit(FONT_HUB_RANKNAME, nx, mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), m->raw, 0.0f, col[1] + width[1] - nx);
            runePlain = false;
        }
        Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, m->raw, 0.0f, col[1] + width[1] - nx);
        Hub_Icon(hubTierImage[Tier_Of(m->rating)], col[2] + width[2] * 0.5f, mid, 24.0f);
        SDL_snprintf(line, sizeof(line), "%d", m->rating);
        Hub_Plain(FONT_HUB_RANKNUM, col[3] + width[3] - Plain_Width(FONT_HUB_RANKNUM, line, 0.0f), mid, tone.ink, line, 0.0f);
        Draw_Caps(FONT_HUB_MONO, col[4] + width[4] - Caps_Width(FONT_HUB_MONO, role, 1.6f), mid, tone.ink2, role, 1.6f);
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static void Clan_GameColumns(float x, float w, float* col) {
    float fr = w - 40.0f - 64.0f - 96.0f - 120.0f - 14.0f * 5.0f;

    col[0] = x;
    col[1] = col[0] + 40.0f + 14.0f;
    col[2] = col[1] + 64.0f + 14.0f;
    col[3] = col[2] + fr * 0.55f + 14.0f;
    col[4] = col[3] + fr * 0.45f + 14.0f;
    col[5] = col[4] + 96.0f + 14.0f;
    col[6] = col[5] + 120.0f;
}

static const char* Clan_Avatar(const char* steamId) {
    int i;

    for (i = 0; i < hubClan.count; i++) {
        if (!SDL_strcmp(hubClan.men[i].steamId, steamId)) {
            return hubClan.men[i].avatar;
        }
    }
    return "";
}

static void Clan_GameRow(const hubClanGame_t* g, int index, float x, float y, float w) {
    char line[256];
    float col[7], mid = y + GAME_ROW * 0.5f, hot, fx;
    Uint32 c;
    int i;

    hot = Hub_Hit(HIT_MATCH, index, g->id, x, y, w, GAME_ROW);
    Map_Row(g->map, x, y, w, GAME_ROW, hot);
    Clan_GameColumns(x + 8.0f, w - 16.0f, col);
    c = g->draw ? tone.ink2 : g->win ? COL_OK : COL_MAL;
    Hub_Center(FONT_HUB_RESULT, col[0] + 20.0f, mid, c, g->draw ? "-" : g->win ? "W" : "L");
    Hub_Shot(g->map, col[1], mid - 20.0f, 64.0f, 40.0f, SHOT_R, 1.0f);
    Draw_CapsFit(FONT_HUB_SEASON, col[2], mid - 8.0f, tone.ink, g->server[0] ? g->server : T(TXT_CLAN_NO_SERVER), 0.4f, col[3] - col[2] - 14.0f);
    SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(g->mode), Map_Title(g->map));
    Draw_CapsFit(FONT_HUB_MAPLINE, col[2], mid + 9.0f, tone.ink2, line, 0.69f, col[3] - col[2] - 14.0f);
    fx = col[3];
    for (i = 0; i < g->faces; i++) {
        const char* avatar = Clan_Avatar(g->steamIds[i]);
        const pic_t* pic = avatar[0] ? Pic_Get("a:", avatar) : NULL;

        Draw_Round(fx - 1.0f, mid - 11.0f, 22.0f, 22.0f, 6.0f, tone.p2);
        if (pic) {
            Draw_RoundImage(&pic->img, fx, mid - 10.0f, 20.0f, 20.0f, 5.0f, Col_Gray(1.0f, pic->heat));
        } else {
            Draw_Round(fx, mid - 10.0f, 20.0f, 20.0f, 5.0f, tone.p4);
        }
        fx += 14.0f;
    }
    fx += g->faces ? 12.0f : 0.0f;
    if (g->people <= 1) {
        SDL_strlcpy(line, g->first, sizeof(line));
    } else if (g->people == 2) {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_TWO), g->first, g->second);
    } else {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_MORE), g->first, g->second, g->people - 2);
    }
    Draw_NameFit(FONT_HUB_SEASON, fx, mid, tone.ink, line, 0.4f, col[4] - fx - 14.0f);
    SDL_snprintf(line, sizeof(line), "%d-%d", g->ours, g->theirs);
    Hub_Plain(FONT_HUB_GLOBEB, col[4], mid, tone.ink, line, 0.0f);
    line[0] = '\0';
    if (g->month) {
        Date_Text(line, sizeof(line), T(TXT_DATE_DAY_MONTH), -1, g->day, g->month, 0);
    }
    Hub_Fit(FONT_HUB_DATO, col[5], mid, tone.ink2, line, col[6] - col[5]);
}

static float Clan_GamesCard(float y) {
    const hubClanPage_t* cp = &hubClan;
    float col[7], x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body;
    int i;

    body = 28.0f + (float)cp->gameCount * GAME_ROW;
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_CLAN_TOGETHER), Text_Upper(hubModeName[hubClanModes[hubClanMode]])) + 16.0f;
    Clan_GameColumns(x + 8.0f, w - 16.0f, col);
    Draw_Caps(FONT_HUB_MONO, col[2], ty + 10.0f, tone.ink2, T(TXT_HUB_COL_SERVER), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[3], ty + 10.0f, tone.ink2, T(TXT_CLAN_OF), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[4], ty + 10.0f, tone.ink2, T(TXT_CLAN_SCORE), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[5], ty + 10.0f, tone.ink2, T(TXT_HUB_COL_DATE), 1.6f);
    for (i = 0; i < cp->gameCount; i++) {
        float ry = ty + 28.0f + GAME_ROW * (float)i;

        if (Hub_Visible(ry, GAME_ROW)) {
            Clan_GameRow(&cp->games[i], i, x, ry, w);
        }
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static float Hub_ClanView(float y) {
    static const char* modes[5];
    const hubClanPage_t* cp = &hubClan;
    float about;
    int i;

    if (!Slot_Ready(&slotClan) || cp->status != PRO_READY) {
        return Hub_Status(y, &slotClan, TXT_HUB_FAILED);
    }
    for (i = 0; i < 5; i++) {
        modes[i] = hubModeName[hubClanModes[i]];
    }
    y = Clan_Header(y) + HUB_SECTION;
    if (cp->about[0]) {
        about = Para_Height(FONT_HUB_BIO, HUB_CW - HUB_PAD * 2.0f, 24.0f, cp->about);
        Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 12.0f + about, T(TXT_CLAN_ABOUT), NULL);
        Draw_Para(FONT_HUB_BIO, HUB_IN + HUB_PAD, y + HUB_PAD + 24.0f + 12.0f, HUB_CW - HUB_PAD * 2.0f, 24.0f, tone.ink, cp->about);
        y += HUB_PAD * 2.0f + 24.0f + 12.0f + about + HUB_SECTION;
    }
    Club_Tabs(BTN_HUB_MODE_0, 5, modes, hubClanMode, y);
    y += TABS_H;
    y = Clan_StatsCard(y) + HUB_SECTION;
    y = Clan_RosterCard(y);
    if (cp->gameCount) {
        y = Clan_GamesCard(y + HUB_SECTION);
    }
    return y;
}

static bool Find_Match(const char* text) {
    char plain[160];

    Server_Name(text, plain, sizeof(plain));
    return SDL_strcasestr(plain, findText) != NULL;
}
