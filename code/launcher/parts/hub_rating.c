#define SEEN_H 104.0f
#define SEEN_FACE 64.0f

static int Fr_Find(Uint64 id);

static const slot_t* Rate_Slot(void) {
    return SDL_strcmp(hubWho, meProfile.steamId) ? &slotSeen : &slotMine;
}

static float Rate_Card(float y) {
    const slot_t* s = Rate_Slot();
    const rates_t* r = &((const qlRates_t*)s->shown)->rates;
    float x = HUB_IN + HUB_PAD, w = (HUB_CW - HUB_PAD * 2.0f - 20.0f) / 3.0f, ty, o, h;
    int order[HUB_MODES], n, i;
    char line[96], num[24];

    if (!Slot_Ready(s) || *(const int*)s->shown != PRO_READY) {
        return y;
    }
    y += HUB_SECTION;
    n = Rates_Order(r, order);
    h = HUB_PAD * 2.0f + 40.0f + (TILE_ROW - 14.0f) * (float)((n + 2) / 3) + 10.0f * (float)((n + 2) / 3 - 1);
    ty = Hub_Card(y, h, "QLStats", T(TXT_RATE_PUBLIC)) + 16.0f;
    for (i = 0; i < n; i++) {
        int m = order[i];
        float tx = x + (w + 10.0f) * (float)(i % 3), top = ty + (TILE_ROW - 4.0f) * (float)(i / 3);

        o = Hub_Tile(tx, top, w, TILE_ROW - 14.0f, hubModeName[m], tone.p3);
        SDL_snprintf(line, sizeof(line), "%d", r->rating[m]);
        Hub_Figure(tx + TILE_PAD, top + o + 59.3f, w - TILE_PAD * 2.0f, line);
        SDL_snprintf(num, sizeof(num), "\xC2\xB1%d", r->spread[m]);
        Draw_Text(FONT_HUB_BIO, tx + TILE_PAD + Text_Width(FONT_HUB_FIGURE, line, -1) + 10.0f, Text_Mid(FONT_HUB_BIO, top + o + 63.0f), tone.ink2, num, -1);
        Num_Text(r->games[m], num, sizeof(num));
        SDL_snprintf(line, sizeof(line), T(r->games[m] == 1 ? TXT_HUB_COUNT_ALL_ONE : TXT_HUB_COUNT_ALL), num);
        Caps_Wrap(FONT_HUB_LABEL, tx + TILE_PAD, top + o + 88.0f, 14.7f, tone.ink2, line, 0.84f, w - TILE_PAD * 2.0f, true);
    }
    return y + h;
}

static const char* Seen_Name(void) {
    Uint64 id = SDL_strtoull(hubWho, NULL, 10);
    int i = Fr_Find(id);

    if (!SDL_strcmp(hubWho, meProfile.steamId)) {
        return Me_Name();
    }
    if (i >= 0) {
        return frList[i].name;
    }
    for (i = 0; i < liveCount; i++) {
        if (!SDL_strcmp(livePlayers[i].steamId, hubWho)) {
            return livePlayers[i].raw;
        }
    }
    return "";
}

static float Seen_Header(float y) {
    const frAvatar_t* av = Fr_Avatar(SDL_strtoull(hubWho, NULL, 10));
    float x = HUB_IN + HUB_CW - 28.0f, ax = HUB_IN + 20.0f, ay = y + (SEEN_H - SEEN_FACE) * 0.5f, by = y + (SEEN_H - 40.0f) * 0.5f, tx = ax + SEEN_FACE + 18.0f;

    Draw_Round(HUB_IN, y, HUB_CW, SEEN_H, HUB_R, tone.p3);
    if (av && av->img.tex) {
        Draw_RoundImage(&av->img, ax, ay, SEEN_FACE, SEEN_FACE, BUTTON_R, Col_Gray(1.0f, av->heat));
    } else if (Seen_Name()[0]) {
        Hub_Initial(Seen_Name(), ax, ay, SEEN_FACE, BUTTON_R, FONT_HUB_INITIAL);
    } else {
        Draw_Round(ax, ay, SEEN_FACE, SEEN_FACE, BUTTON_R, tone.p4);
        Fr_Icon(ax + (SEEN_FACE - 18.0f) * 0.5f, ay + SEEN_FACE * 0.5f, tone.ink);
    }
    x -= Caps_Width(FONT_BOXBTN, T(TXT_FR_STEAM_PAGE), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_STEAM, x, by, T(TXT_FR_STEAM_PAGE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    if (*(const int*)Rate_Slot()->shown == PRO_READY) {
        x -= Caps_Width(FONT_BOXBTN, T(TXT_RATE_SITE), TRACK_BUTTON) + 46.0f;
        Hub_Button(BTN_HUB_QLSTATS, x, by, T(TXT_RATE_SITE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    }
    Draw_NameFit(FONT_HUB_NAME, tx, y + SEEN_H * 0.5f, tone.ink, Text_Upper(Seen_Name()), 1.2f, x - 24.0f - tx);
    return y + SEEN_H;
}

static float Seen_Club(float y) {
    bool mine = !SDL_strcmp(hubWho, meProfile.steamId);
    const char* text = T(mine ? TXT_RATE_CLUB : TXT_PRO_MISSING);
    float bw = mine ? Caps_Width(FONT_BOXBTN, T(TXT_HUB_SITE), TRACK_BUTTON) + 36.0f : 0.0f;
    float w = HUB_CW - HUB_PAD * 2.0f - (mine ? bw + 24.0f : 0.0f), body = SDL_max(Hub_Empty(0.0f, 0.0f, w, text, false), mine ? 40.0f : 0.0f);
    float ty = Hub_Card(y, HUB_PAD * 2.0f + 40.0f + body, "Quake Club", NULL) + 16.0f;

    Hub_Empty(HUB_IN + HUB_PAD, ty, w, text, true);
    if (mine) {
        Hub_Button(BTN_HUB_SITE, HUB_IN + HUB_CW - HUB_PAD - bw, ty, T(TXT_HUB_SITE), tone.p3, tone.p4);
    }
    return y + HUB_PAD * 2.0f + 40.0f + body;
}

static float Hub_SeenView(float y) {
    const slot_t* s = Rate_Slot();
    int status = *(const int*)s->shown;

    y = Seen_Header(y);
    if (!Slot_Ready(s)) {
        y = Hub_Note(y + HUB_SECTION, T(TXT_HUB_LOADING));
    } else if (status != PRO_READY) {
        y = Hub_Note(y + HUB_SECTION, T(status == PRO_MISSING ? TXT_RATE_NONE : TXT_RATE_FAILED));
    } else {
        y = Rate_Card(y);
    }
    return Seen_Club(y + HUB_SECTION);
}
