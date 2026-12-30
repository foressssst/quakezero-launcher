#define PAST_FILE "baseqz/elo.txt"

typedef struct {
    eloLine_t line;
    int rating, games;
} past_t;

static past_t pastMode[HUB_MODES];
static char pastWho[24];

static const rates_t* Rates_Mine(void) {
    if (!rateHome) {
        return NULL;
    }
    if (Club_On()) {
        return &meProfile.rates;
    }
    return qlMine.status == PRO_READY ? &qlMine.rates : NULL;
}

static void Rates_Want(void) {
    bool seen = hubOpen && hubTab == HUB_PROFILE && Steam_IdValid(hubWho), mine = seen && !SDL_strcmp(hubWho, meProfile.steamId);

    if (meProfile.status == PRO_LOADING) {
        return;
    }
    if (Steam_IdValid(meProfile.steamId) && (mine || (rateHome && !Club_On() && Nav_Shown()))) {
        SDL_strlcpy(slotMine.want, meProfile.steamId, sizeof(slotMine.want));
    }
    if (seen && !mine) {
        SDL_strlcpy(slotSeen.want, hubWho, sizeof(slotSeen.want));
    }
}

static void Stats_Want(void) {
    if (hubOpen && hubTab == HUB_PROFILE && Steam_IdValid(hubWho) && meProfile.status != PRO_LOADING && (!Club_On() || (Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_MISSING))) {
        SDL_strlcpy(slotNames.want, hubWho, sizeof(slotNames.want));
        if (SDL_strcmp(hubWho, meProfile.steamId)) {
            SDL_strlcpy(slotWhere.want, hubWho, sizeof(slotWhere.want));
        }
    }
}

static void Rates_Refresh(void) {
    slotMine.again = slotMine.have[0] != '\0';
    if (rateHome && Club_On() && SDL_GetAtomicInt(&meState) == 0) {
        Me_Start();
    }
}

static bool Past_Same(const past_t* o, int rating, int games) {
    return o->line.count && o->rating == rating && o->games == games;
}

static void Past_Add(past_t* o, int rating, int games, const char* date) {
    if (!Past_Same(o, rating, games)) {
        Line_Add(&o->line, rating, o->line.count ? rating - o->rating : 0, date);
        o->rating = rating;
        o->games = games;
    }
}

static void Past_Load(const char* id) {
    char path[1100], line[96], who[24], mode[16], date[12];
    int m, rating, games;
    char *text, *p, *end;

    SDL_memset(pastMode, 0, sizeof(pastMode));
    SDL_strlcpy(pastWho, id, sizeof(pastWho));
    SDL_snprintf(path, sizeof(path), "%s" PAST_FILE, basePath);
    text = SDL_LoadFile(path, NULL);
    for (p = text; p && *p; p = end ? end + 1 : NULL) {
        end = strchr(p, '\n');
        SDL_strlcpy(line, p, end ? SDL_min(sizeof(line), (size_t)(end - p) + 1) : sizeof(line));
        if (SDL_sscanf(line, "%23s %15s %d %d %11s", who, mode, &rating, &games, date) == 5 && !SDL_strcmp(who, id) && (m = Mode_Index(mode)) >= 0) {
            Past_Add(&pastMode[m], rating, games, date);
        }
    }
    SDL_free(text);
}

static void Past_Keep(void) {
    static Uint64 at;
    char path[1100], line[96], date[12];
    SDL_IOStream* out = NULL;
    SDL_DateTime now;
    SDL_Time t;
    int m;

    if (Steam_IdValid(meProfile.steamId) && SDL_strcmp(pastWho, meProfile.steamId)) {
        Past_Load(meProfile.steamId);
    }
    if (slotMine.at == at || qlMine.status != PRO_READY || !pastWho[0] || SDL_strcmp(slotMine.have, pastWho)) {
        return;
    }
    at = slotMine.at;
    if (!SDL_GetCurrentTime(&t) || !SDL_TimeToDateTime(t, &now, true)) {
        return;
    }
    SDL_snprintf(date, sizeof(date), "%04d-%02d-%02d", now.year % 10000, now.month % 100, now.day % 100);
    for (m = 0; m < HUB_MODES; m++) {
        int rating = qlMine.rates.rating[m], games = qlMine.rates.games[m];

        if (!qlMine.rates.rated[m] || Past_Same(&pastMode[m], rating, games)) {
            continue;
        }
        if (!out) {
            SDL_snprintf(path, sizeof(path), "%s" PAST_FILE, basePath);
            out = SDL_IOFromFile(path, "ab");
            if (!out) {
                return;
            }
        }
        SDL_snprintf(line, sizeof(line), "%s %s %d %d %s\n", pastWho, hubModeId[m], rating, games, date);
        SDL_WriteIO(out, line, SDL_strlen(line));
        Past_Add(&pastMode[m], rating, games, date);
    }
    if (out) {
        SDL_CloseIO(out);
    }
}

static int Rates_Order(const rates_t* r, int* order) {
    int m, i, n = 0;

    for (m = 0; m < HUB_MODES; m++) {
        if (r->rated[m] && r->games[m] > 0) {
            for (i = n++; i > 0 && r->games[order[i - 1]] < r->games[m]; i--) {
                order[i] = order[i - 1];
            }
            order[i] = m;
        }
    }
    return n;
}

static void Rates_Choose(int slot) {
    const rates_t* r = Rates_Mine();
    int order[HUB_MODES];

    if (r && slot < Rates_Order(r, order)) {
        rateMode = order[slot];
        Settings_Save();
    }
}

static void Rates_Games(const rates_t* r, int m, bool club, char* out, size_t size) {
    int played = r->wins[m] + r->losses[m] + r->draws[m];
    char num[48];

    if (club && played > 0) {
        SDL_snprintf(num, sizeof(num), T(TXT_HUB_WINRATE), (int)SDL_lroundf((float)r->wins[m] * 100.0f / (float)played));
        SDL_snprintf(out, size, "%d-%d   %s", r->wins[m], r->losses[m], num);
        return;
    }
    Num_Text(r->games[m], num, sizeof(num));
    if (club) {
        SDL_snprintf(out, size, T(r->games[m] == 1 ? TXT_HUB_COUNT_ALL_ONE : TXT_HUB_COUNT_ALL), num);
    } else {
        SDL_snprintf(out, size, T(r->games[m] == 1 ? TXT_RATE_COUNT_ONE : TXT_RATE_COUNT), num);
    }
}

static void Rate_Tier(int rating, float x, float mid, float side) {
    char key[64];
    const pic_t* pic;

    SDL_snprintf(key, sizeof(key), "i:%s", hubTierImage[Tier_Of(rating)]);
    pic = Pic_Find(key);
    if (pic && pic->img.tex) {
        Draw_Image(&pic->img, x, mid - side * 0.5f, side, side, pic->heat);
    }
}

static void Rate_Hero(const rates_t* r, const int* order, int n, int mode, float right) {
    float y = BASE_Y - 172.0f, x, w;
    char line[96], games[64];
    int i;

    Rates_Games(r, mode, false, games, sizeof(games));
    if (Club_On()) {
        SDL_snprintf(line, sizeof(line), T(r->games[mode] == 1 ? TXT_HUB_COUNT_ALL_ONE : TXT_HUB_COUNT_ALL), "%s");
        Num_Text(r->games[mode], line, sizeof(line));
        SDL_snprintf(games, sizeof(games), T(r->games[mode] == 1 ? TXT_HUB_COUNT_ALL_ONE : TXT_HUB_COUNT_ALL), line);
    }
    SDL_snprintf(line, sizeof(line), "%s - %s", hubModeName[mode], games);
    Draw_Caps(FONT_NAV, right - Caps_Width(FONT_NAV, line, TRACK_CAPS), y + 8.0f, COL_W85, line, TRACK_CAPS);
    y += 24.0f;
    SDL_snprintf(line, sizeof(line), "%d", Roll_Int("mine", r->rating[mode], false));
    w = Text_Width(FONT_HERO, line, -1);
    Draw_Text(FONT_HERO, right - w, Text_Mid(FONT_HERO, y + TITLE_H * 0.5f), COL_WHITE, line, -1);
    if (Club_On()) {
        Rate_Tier(r->rating[mode], right - w - 62.0f, y + TITLE_H * 0.5f, 48.0f);
    }
    Button_Set(BTN_RATE, right - w - 70.0f, y, w + 78.0f, TITLE_H, true);
    y += TITLE_H + 6.0f;
    x = right;
    for (i = n - 1; i >= 0 && n > 1; i--) {
        const char* text = hubModeName[order[i]];
        bool on = order[i] == mode;

        w = Caps_Width(FONT_NAV, text, TRACK_NAV);
        x -= w;
        Button_Set(BTN_RATE_0 + i, x - 11.0f, y, w + 22.0f, JOIN_H, true);
        Draw_Caps(FONT_NAV, x, y + JOIN_H * 0.5f, on ? COL_WHITE : Col_Mix(COL_NAV, COL_WHITE, heat[BTN_RATE_0 + i]), text, TRACK_NAV);
        if (on) {
            Draw_Rect(x, y + JOIN_H * 0.5f + 14.0f, w, 2.0f, COL_WHITE);
        }
        x -= 22.0f;
    }
}

static void Draw_Rating(void) {
    const rates_t* r = Rates_Mine();
    int order[HUB_MODES], n = r ? Rates_Order(r, order) : 0, i, mode;
    float right = (frOpen ? FR_X : COL_LEFT + COL_WIDE - FR_RAIL) - 24.0f;

    if (!n || Front_Art()) {
        return;
    }
    n = SDL_min(n, 3);
    mode = order[0];
    for (i = 0; i < n; i++) {
        mode = order[i] == rateMode ? rateMode : mode;
    }
    Rate_Hero(r, order, n, mode, right);
}
