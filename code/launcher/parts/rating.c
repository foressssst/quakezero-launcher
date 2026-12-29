#define RATE_H 72.0f
#define RATE_CELL 58.0f
#define RATE_STEP 62.0f
#define RATE_TIER 42.0f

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

static void Rate_Cell(int slot, int m, int rating, float x, float y, bool on) {
    float hot = on ? 1.0f : heat[BTN_RATE_0 + slot], mid = y + RATE_H * 0.5f;
    char num[24];

    Button_Set(BTN_RATE_0 + slot, x, y + 10.0f, RATE_CELL, RATE_H - 20.0f, true);
    if (hot > 0.0f) {
        Draw_Round(x, y + 10.0f, RATE_CELL, RATE_H - 20.0f, BUTTON_R, Col_Alpha(COL_P4, hot));
    }
    SDL_snprintf(num, sizeof(num), "%d", rating);
    Draw_Caps(FONT_SV_SIDE, x + (RATE_CELL - Caps_Width(FONT_SV_SIDE, hubModeName[m], 0.9f)) * 0.5f, mid - 9.0f, Col_Mix(COL_W70, COL_WHITE, hot), hubModeName[m], 0.9f);
    Draw_Text(FONT_SV_COUNT, x + (RATE_CELL - Text_Width(FONT_SV_COUNT, num, -1)) * 0.5f, Text_Mid(FONT_SV_COUNT, mid + 10.0f), Col_Mix(COL_W85, COL_WHITE, hot), num, -1);
}

static void Draw_Rating(void) {
    const rates_t* r = Rates_Mine();
    const pic_t* pic;
    int order[HUB_MODES], n = r ? Rates_Order(r, order) : 0, i, mode, most = n > 1 ? SDL_min(n, RATE_MODES) : 0;
    float x, y = FR_Y, w, mid = y + RATE_H * 0.5f, tier = Club_On() ? RATE_TIER + 10.0f : 0.0f, numW, moreW;
    char num[24], more[24], games[96], key[64];

    if (!n || Front_Art()) {
        return;
    }
    mode = order[0];
    for (i = 0; i < most; i++) {
        mode = order[i] == rateMode ? rateMode : mode;
    }
    SDL_snprintf(num, sizeof(num), "%d", Roll_Int("mine", r->rating[mode], false));
    SDL_snprintf(more, sizeof(more), r->spread[mode] > 0 ? "\xC2\xB1%d" : "", r->spread[mode]);
    if (!most) {
        SDL_strlcat(more, more[0] ? "  " : "", sizeof(more));
        SDL_strlcat(more, hubModeName[mode], sizeof(more));
    }
    Rates_Games(r, mode, Club_On(), games, sizeof(games));
    numW = Text_Width(FONT_BIG, num, -1);
    moreW = more[0] ? 8.0f + Text_Width(FONT_SMALL, more, -1) : 0.0f;
    w = 22.0f + tier + SDL_max(numW + moreW, Text_Width(FONT_SV_OF, games, -1)) + (most ? 22.0f + RATE_STEP * (float)most + 10.0f : 24.0f);
    x = (frOpen ? FR_X : COL_LEFT + COL_WIDE - FR_RAIL) - 14.0f - w;
    Button_Set(BTN_RATE, x, y, w, RATE_H, true);
    Draw_Round(x, y, w, RATE_H, PANEL_R, Col_Alpha(Col_Mix(COL_P1, COL_P2, heat[BTN_RATE]), 0.93f));
    Draw_RoundLine(x, y, w, RATE_H, PANEL_R, COL_RING);
    if (tier > 0.0f) {
        SDL_snprintf(key, sizeof(key), "i:%s", hubTierImage[Tier_Of(r->rating[mode])]);
        pic = Pic_Find(key);
        if (pic && pic->img.tex) {
            Draw_Image(&pic->img, x + 20.0f, mid - RATE_TIER * 0.5f, RATE_TIER, RATE_TIER, pic->heat);
        }
    }
    Draw_Text(FONT_BIG, x + 22.0f + tier, Text_Mid(FONT_BIG, mid - 9.0f), COL_WHITE, num, -1);
    Draw_Text(FONT_SMALL, x + 30.0f + tier + numW, Text_Mid(FONT_SMALL, mid - 3.0f), COL_W70, more, -1);
    Draw_Text(FONT_SV_OF, x + 22.0f + tier, Text_Mid(FONT_SV_OF, mid + 16.0f), COL_W85, games, -1);
    for (i = 0; i < most; i++) {
        Rate_Cell(i, order[i], r->rating[order[i]], x + w - 10.0f - RATE_STEP * (float)(most - i), y, order[i] == mode);
    }
}
