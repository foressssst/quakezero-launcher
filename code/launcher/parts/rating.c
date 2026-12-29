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
