#define SEEN_H 136.0f
#define SEEN_FACE 88.0f
#define SEEN_ROW 40.0f

static int Fr_Find(Uint64 id);
static int Srv_Find(const char* addr);

static bool Hub_Seen(void) {
    return !Club_On() || (Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_MISSING);
}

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

static float Past_Card(float y) {
    const rates_t* r = &qlMine.rates;
    const eloLine_t* e;
    const char* note = NULL;
    float body = 140.0f, x = HUB_IN + HUB_CW - HUB_PAD, ty, mid;
    int order[HUB_MODES], n, i, mode;

    if (SDL_strcmp(hubWho, meProfile.steamId) || !Slot_Ready(&slotMine) || qlMine.status != PRO_READY || (n = Rates_Order(r, order)) == 0) {
        return y;
    }
    mode = order[0];
    for (i = 0; i < n; i++) {
        mode = order[i] == rateMode ? rateMode : mode;
    }
    e = &pastMode[mode].line;
    if (e->count < 2) {
        note = T(TXT_RATE_PAST);
        body = Hub_Empty(0.0f, 0.0f, HUB_CW - HUB_PAD * 2.0f, note, false);
    }
    y += HUB_SECTION;
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_HUB_HISTORY), NULL) + 16.0f;
    mid = y + (hubClub ? HUB_PAD + 12.0f : HEAD_H * 0.5f);
    for (i = n - 1; i >= 0; i--) {
        int m = order[i];
        float w = Caps_Width(FONT_HUB_SEASON, hubModeName[m], 0.78f);

        x -= w;
        Draw_Caps(FONT_HUB_SEASON, x, mid, m == mode ? tone.ink : Col_Mix(tone.ink2, tone.ink, heat[BTN_HUB_MODE_0 + m] * 0.7f), hubModeName[m], 0.78f);
        Hub_Set(BTN_HUB_MODE_0 + m, x - 6.0f, mid - 14.0f, w + 12.0f, 28.0f);
        x -= 20.0f;
    }
    if (note) {
        Hub_Empty(HUB_IN + HUB_PAD, ty, HUB_CW - HUB_PAD * 2.0f, note, true);
    } else if (Hub_Visible(ty, body)) {
        Hub_Chart(e, HUB_IN + HUB_PAD, ty, HUB_CW - HUB_PAD * 2.0f, body);
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static bool Names_Ready(void) {
    return slotNames.at && !SDL_strcmp(slotNames.have, hubWho) && qlNames.status == PRO_READY;
}

static const char* Seen_Find(void) {
    int i = Fr_Find(SDL_strtoull(hubWho, NULL, 10));

    if (i >= 0) {
        return frList[i].name;
    }
    for (i = 0; i < liveCount; i++) {
        if (!SDL_strcmp(livePlayers[i].steamId, hubWho)) {
            return livePlayers[i].raw;
        }
    }
    for (i = 0; i < frontLive.count; i++) {
        if (!SDL_strcmp(frontLive.men[i].steamId, hubWho)) {
            return frontLive.men[i].raw;
        }
    }
    return Names_Ready() ? qlNames.names[0].raw : "";
}

static const char* Seen_Name(void) {
    static char who[24], raw[128];
    const char* found;

    if (!SDL_strcmp(hubWho, meProfile.steamId)) {
        return Me_Name();
    }
    found = Seen_Find();
    if (found[0] || SDL_strcmp(who, hubWho)) {
        SDL_strlcpy(who, hubWho, sizeof(who));
        SDL_strlcpy(raw, found, sizeof(raw));
    }
    return raw;
}

static const char* Seen_Where(void) {
    return slotWhere.at && !SDL_strcmp(slotWhere.have, hubWho) && qlWhere.status == PRO_READY ? qlWhere.addr : "";
}

static float Seen_Header(float y) {
    float x = HUB_IN + HUB_CW - 28.0f, ax = HUB_IN + 24.0f, by = y + (SEEN_H - 40.0f) * 0.5f, tx = ax + SEEN_FACE + 22.0f, mid = y + SEEN_H * 0.5f;
    const char *where = Seen_Where(), *name = Seen_Name();
    char line[256];
    int k;

    Draw_Round(HUB_IN, y, HUB_CW, SEEN_H, HUB_R, tone.p3);
    Face_Draw(name, "", hubWho, ax, y + (SEEN_H - SEEN_FACE) * 0.5f, SEEN_FACE, BUTTON_R, 1.0f);
    x -= Caps_Width(FONT_BOXBTN, T(TXT_FR_STEAM_PAGE), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_STEAM, x, by, T(TXT_FR_STEAM_PAGE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    x -= Caps_Width(FONT_BOXBTN, T(TXT_RATE_SITE), TRACK_BUTTON) + 46.0f;
    Hub_Button(BTN_HUB_QLSTATS, x, by, T(TXT_RATE_SITE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    if (where[0]) {
        World_Want(60000);
        k = Srv_Find(where);
        if (Join_Ready()) {
            x -= Caps_Width(FONT_BOXBTN, T(TXT_FR_JOIN), TRACK_BUTTON) + 46.0f;
            Hub_Button(BTN_HUB_JOIN, x, by, T(TXT_FR_JOIN), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
        }
        if (k >= 0) {
            SDL_snprintf(line, sizeof(line), "%s \xC2\xB7 %s", Front_Short(srvList[k].s.name), Map_Title(srvList[k].s.map));
        } else {
            SDL_strlcpy(line, T(TXT_FR_IN_MATCH), sizeof(line));
        }
        mid -= 14.0f;
        Draw_Text(FONT_HUB_BIO, tx, Text_Mid(FONT_HUB_BIO, mid + 34.0f), tone.gold, Text_Fit(FONT_HUB_BIO, line, x - 24.0f - tx), -1);
    }
    Draw_NameFit(FONT_HUB_NAME, tx, mid, tone.ink, name, 1.2f, x - 24.0f - tx);
    return y + SEEN_H;
}

static float Seen_Names(float y) {
    int n = Names_Ready() ? qlNames.count : 0, rows = (n + 2) / 3, i;
    float x = HUB_IN + HUB_PAD, w = (HUB_CW - HUB_PAD * 2.0f - 20.0f) / 3.0f, h = HUB_PAD * 2.0f + 40.0f + (SEEN_ROW + 6.0f) * (float)rows - 6.0f, ty;

    if (!n) {
        return y;
    }
    y += HUB_SECTION;
    ty = Hub_Card(y, h, T(TXT_QL_NAMES), "QLStats") + 16.0f;
    for (i = 0; i < n; i++) {
        const qlName_t* a = &qlNames.names[i];
        float cx = x + (w + 10.0f) * (float)(i % 3), top = ty + (SEEN_ROW + 6.0f) * (float)(i / 3), mid = top + SEEN_ROW * 0.5f, dw = 0.0f;
        char when[48];

        Draw_Round(cx, top, w, SEEN_ROW, KEY_R, tone.p3);
        if (a->year > 0) {
            Date_Text(when, sizeof(when), T(TXT_DATE_MONTH_YEAR), -1, 1, a->month, a->year);
            dw = Text_Width(FONT_HUB_GLOBE, when, -1);
            Draw_Text(FONT_HUB_GLOBE, cx + w - TILE_PAD - dw, Text_Mid(FONT_HUB_GLOBE, mid), tone.ink2, when, -1);
        }
        Draw_NameFit(FONT_SV_NAME, cx + TILE_PAD, mid, tone.ink, a->raw, 0.5f, w - TILE_PAD * 2.0f - dw - 12.0f);
    }
    return y + h;
}

static float Seen_Club(float y) {
    const char* text = T(TXT_RATE_CLUB);
    float bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SITE), TRACK_BUTTON) + 36.0f;
    float w = HUB_CW - HUB_PAD * 2.0f - bw - 24.0f, body = SDL_max(Hub_Empty(0.0f, 0.0f, w, text, false), 40.0f);
    float ty = Hub_Card(y, HUB_PAD * 2.0f + 40.0f + body, "Quake Club", NULL) + 16.0f;

    Hub_Empty(HUB_IN + HUB_PAD, ty, w, text, true);
    Hub_Button(BTN_HUB_SITE, HUB_IN + HUB_CW - HUB_PAD - bw, ty, T(TXT_HUB_SITE), tone.p3, tone.p4);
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
        y = Past_Card(Rate_Card(y));
    }
    y = Seen_Names(y);
    return SDL_strcmp(hubWho, meProfile.steamId) ? y : Seen_Club(y + HUB_SECTION);
}
