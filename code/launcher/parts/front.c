static bool Front_Art(void) {
    return !gameFound || install.active || setup.step != STEP_NONE || (serversLoaded && !serverCount) || (serversFailed && !serversLoaded);
}

static const listed_t* Front_Server(void) {
    int i;

    for (i = 0; i < srvCount && frontAddr[0]; i++) {
        if (!SDL_strcmp(srvList[i].s.addr, frontAddr)) {
            return &srvList[i];
        }
    }
    return NULL;
}

static int SDLCALL Back_Thread(void* unused) {
    char pak[1100], file[64];
    unsigned char* rgba;
    int w = 0, h = 0, outW = (int)SDL_ceilf(UI_W * uiScale), outH = (int)SDL_ceilf(UI_H * uiScale);

    (void)unused;
    SDL_snprintf(pak, sizeof(pak), "%s" PAK_GAME, basePath);
    SDL_snprintf(file, sizeof(file), "levelshots/%s.jpg", backJob);
    rgba = Back_Decode(pak, file, backJob, &w, &h);
    if (rgba && w < BACK_MIN) {
        free(rgba);
        rgba = NULL;
    }
    if (rgba && w > outW && h > outH) {
        unsigned char* fit = Pixels_Fit(rgba, w, h, outW, outH);

        if (fit) {
            free(rgba);
            rgba = fit;
            w = outW;
            h = outH;
        }
    }
    backPixels = rgba;
    backW = w;
    backH = h;
    SDL_SetAtomicInt(&backState, 2);
    Wake();
    return 0;
}

static void Back_Take(void) {
    if (backThread) {
        SDL_WaitThread(backThread, NULL);
        backThread = NULL;
    }
    if (backOld.tex) {
        SDL_DestroyTexture(backOld.tex);
    }
    backOld = backNow;
    SDL_zero(backNow);
    if (backPixels) {
        Image_Make(&backNow, backPixels, backW, backH, UI_W);
        free(backPixels);
        backPixels = NULL;
    }
    SDL_strlcpy(backMap, backJob, sizeof(backMap));
    backHeat = 0.0f;
    SDL_SetAtomicInt(&backState, 0);
}

static const char* Back_Want(void) {
    const listed_t* l = Front_Server();
    const char* want = l ? l->s.map : backLast;

    return Front_Art() || !Shot_Name(want) || !SDL_strcasecmp(want, backMap) ? NULL : want;
}

static void Back_Poll(void) {
    const char* want;

    if (SDL_GetAtomicInt(&backState) == 2) {
        Back_Take();
    } else if (backOld.tex && backHeat >= 1.0f) {
        SDL_DestroyTexture(backOld.tex);
        SDL_zero(backOld);
    }
    want = Back_Want();
    if (!want || SDL_GetAtomicInt(&backState) != 0) {
        return;
    }
    if (SDL_strcasecmp(want, backLast)) {
        SDL_strlcpy(backLast, want, sizeof(backLast));
#ifndef LAUNCHER_SHOT
        if (!frontTurn) {
            Settings_Save();
        }
#endif
    }
    SDL_strlcpy(backJob, want, sizeof(backJob));
    SDL_SetAtomicInt(&backState, 1);
    backThread = SDL_CreateThread(Back_Thread, "fondo", NULL);
    if (!backThread) {
        SDL_SetAtomicInt(&backState, 0);
    }
}

static void Back_Image(const image_t* image, float alpha) {
    Draw_RoundCrop(image, 0.0f, 0.0f, UI_W, UI_H, 0.0f, Col_Gray(1.0f, alpha), 1.0f, 0.5f);
}

static void Shade_Down(float y, float h, float from, float to) {
    Draw_Shade(0.0f, y, UI_W, h, from, to, true);
}

static void Draw_Back(void) {
    bool art = Front_Art();
    float left = 0.40f + 0.32f * frontDim;

    if (art || !backNow.tex) {
        if (backOld.tex && !art && backHeat < 1.0f) {
            Back_Image(&backOld, 1.0f);
        }
        if (art || backMap[0]) {
            Back_Image(&hero, art ? 1.0f : backHeat);
        }
    } else {
        if (backOld.tex && backHeat < 1.0f) {
            Back_Image(&backOld, 1.0f);
        }
        Back_Image(&backNow, backHeat);
    }
    Shade_Down(0.0f, 160.0f, 0.90f, 0.0f);
    if (art) {
        Shade_Down(ART_END - 150.0f, 150.0f, 0.0f, 1.0f);
        Shade_Down(ART_END, UI_H - ART_END, 1.0f, 1.0f);
    } else {
        Draw_Shade(0.0f, 0.0f, 200.0f, UI_H, left, left, false);
        Draw_Shade(200.0f, 0.0f, 510.0f, UI_H, left, 0.0f, false);
        Shade_Down(BASE_Y - 350.0f, 330.0f, 0.0f, 0.96f);
        Shade_Down(BASE_Y - 20.0f, UI_H - BASE_Y + 20.0f, 0.96f, 0.98f);
    }
    if (hubHeat > 0.0f) {
        Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(COL_PAGE, 0.62f * hubHeat));
    }
}

static bool Front_Held(void) {
    return boxOpen || hubOpen || hotButton == BTN_FRONT_JOIN || hotButton == BTN_FRONT_INFO ||
           (hotButton >= BTN_SIDE_0 && hotButton <= BTN_SIDE_LAST) || (hotButton >= BTN_MAN_0 && hotButton <= BTN_MAN_MORE);
}

static Uint64 Front_TurnEvery(void) {
#ifdef LAUNCHER_SHOT
    const char* v = SDL_getenv("LAUNCHER_VUELTA");

    if (v) {
        return SDL_strtoull(v, NULL, 10);
    }
#endif
    return FRONT_TURN;
}

static void Front_Turn(void) {
    const listed_t* now = Front_Server();
    int picks[FAV_MAX], pass, i, n = 0;

    if (!frontTurn || !now || !frontTurnAt || Front_Held()) {
        frontTurnAt = Anim_Now();
        return;
    }
    if (SDL_GetTicks() - frontTurnAt < Front_TurnEvery()) {
        return;
    }
    frontTurnAt = Anim_Now();
    for (pass = 0; pass < (now->s.players > 0 && Fav_Find(now->s.addr) >= 0 ? 1 : 2) && !n; pass++) {
        for (i = 0; i < srvCount && n < FAV_MAX; i++) {
            const listed_t* l = &srvList[i];

            if (l != now && l->ping >= 0 && (pass || l->s.players > 0) && Fav_Find(l->s.addr) >= 0 && Srv_Pass(l)) {
                picks[n++] = i;
            }
        }
    }
    if (n) {
        SDL_strlcpy(frontAddr, srvList[picks[SDL_rand(n)]].s.addr, sizeof(frontAddr));
#ifdef LAUNCHER_SHOT
        SDL_Log("vuelta: %s de %d", frontAddr, n);
#endif
    }
}

static const listed_t* Front_Choose(void) {
    const listed_t* l;

    Front_Servers();
    Front_Turn();
    l = Front_Server();
    if (!l && sideCount) {
        l = &srvList[sidePick[0]];
        SDL_strlcpy(frontAddr, l->s.addr, sizeof(frontAddr));
    }
    return l;
}

typedef struct {
    char work[64];
    const char* text;
    const image_t* icon;
    float done;
} play_t;

static float Big_Need(const char* text, const image_t* icon) {
    return Caps_Width(FONT_PLAY, text, TRACK_BUTTON) + (icon && icon->tex ? STEAM_ICON + 12.0f : 0.0f) + 64.0f;
}

static void Play_State(play_t* p) {
    SDL_zerop(p);
    p->text = T(TXT_PLAY);
    if (Update_Busy()) {
        p->done = Job_Done();
        if (SDL_GetAtomicInt(&jobPhase) == PHASE_DOWNLOAD) {
            SDL_snprintf(p->work, sizeof(p->work), T(TXT_DOWNLOADING), (int)(p->done * 100.0f));
        } else {
            SDL_strlcpy(p->work, T(TXT_INSTALLING), sizeof(p->work));
        }
    } else if (steamLaunch) {
        p->text = T(TXT_PLAY_STEAM);
        p->done = steamMissing ? 0.35f : 0.8f;
        SDL_strlcpy(p->work, T(TXT_STEAM_OPENING), sizeof(p->work));
    } else if (License_No()) {
        p->text = T(TXT_LICENSE_BUY);
        p->icon = &iconSteam;
    } else if (steamMissing) {
        p->text = T(TXT_PLAY_STEAM);
        p->icon = &iconSteam;
    }
}

static float Front_PlayWidth(float least) {
    play_t p;

    Play_State(&p);
    return SDL_max(least, SDL_max(Big_Need(p.text, p.icon), p.work[0] ? Big_Need(p.work, NULL) : 0.0f));
}

static void Front_Play(float x, float y, float width) {
    play_t p;

    Play_State(&p);
    Draw_Big(BTN_PLAY, x, y, width, p.text, Play_Ready(), p.done, p.work[0] ? p.work : NULL, p.icon);
}

static float Glass_Width(const char* text) {
    return Caps_Width(FONT_SMALLB, text, TRACK_BUTTON) + 36.0f;
}

static void Draw_Glass(int index, float x, float y, float h, const char* text, bool ready) {
    float w = Glass_Width(text), hot = ready ? heat[index] : 0.0f;

    Button_Set(index, x, y, w, h, ready);
    Draw_Round(x, y, w, h, PILL, Col_Alpha(COL_WHITE, 0.13f + 0.10f * hot));
    Draw_Caps(FONT_SMALLB, x + 18.0f, y + h * 0.5f, ready ? COL_WHITE : COL_W40, text, TRACK_BUTTON);
}

static float Draw_Link(int index, float x, float mid, const char* text) {
    float w = Text_Width(FONT_BODY, text, -1), hot = heat[index];
    Uint32 ink = Col_Mix(COL_W85, COL_WHITE, hot);

    Button_Set(index, x - 6.0f, mid - 15.0f, w + MORE_ICON + 14.0f, 30.0f, true);
    Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, mid), ink, text, -1);
    Draw_Spin(&iconMore, x + w + 2.0f + 2.0f * hot, mid - MORE_ICON * 0.5f, 90.0f, ink);
    return w + MORE_ICON + 4.0f;
}

static float Link_Width(const char* text) {
    return Text_Width(FONT_BODY, text, -1) + MORE_ICON + 4.0f;
}

static const char* Notes_First(char* line, size_t size) {
    const char* p = langNotes[lang][0] ? langNotes[lang] : latestNotes;
    const char* text;
    bool skip = !langNotes[lang][0] && lang != LANG_ES && SDL_strstr(latestNotes, "English");

    while (*p) {
        int kind = Notes_Line(&p, line, size, &text);

        if (kind == LINE_HEAD) {
            skip = skip && SDL_strcasecmp(text, "English");
        } else if (kind != LINE_BLANK && kind != LINE_TITLE && !skip && SDL_strlen(text) >= NEWS_LEAST) {
            return text;
        }
    }
    return NULL;
}

static void Front_News(float x, float y, float width, int lines) {
    char head[96], line[512];
    const char* text = Notes_First(line, sizeof(line));

    if (!text) {
        return;
    }
    SDL_snprintf(head, sizeof(head), T(TXT_WHATS_NEW), Version_Shown(latestVersion));
    Draw_CapsFit(FONT_BOXBTN, x, y + 9.0f, COL_WHITE, head, TRACK_CAPS, width);
    y += 28.0f;
    if (lines) {
        wrapMost = lines;
        y = Draw_Para(FONT_BODY, x, y, width, 23.0f, COL_W85, text);
        wrapMost = 0;
        y += 6.0f;
    }
    Draw_Link(BTN_NEWS, x, y + 13.0f, T(TXT_HUB_SEE_ALL));
}

static bool Front_HasMen(void) {
    return frontLive.count > 0 && !SDL_strcmp(frontLive.addr, frontAddr) && !Front_Art();
}

static void Front_Man(int slot, float x, float y) {
    const player_t* pl = &frontLive.men[slot];
    float hot = heat[BTN_MAN_0 + slot], mid = y + MAN_ROW * 0.5f, sw = 0.0f, nx = x + 10.0f + MAN_FACE;
    char num[16];

    Button_Set(BTN_MAN_0 + slot, x - 8.0f, y, MAN_W, MAN_ROW, true);
    if (hot > 0.0f) {
        Draw_Round(x - 8.0f, y, MAN_W, MAN_ROW, ITEM_R, Col_Alpha(COL_WHITE, 0.13f * hot));
    }
    Player_Face(pl, x, mid);
    if (pl->clan) {
        nx += Clan_Badge(pl->clanPic, pl->clanTag, nx, mid);
    }
    if (pl->team != 3) {
        SDL_snprintf(num, sizeof(num), "%d", pl->score);
        sw = Text_Width(FONT_SV_SCORE, num, -1) + 12.0f;
        Draw_Text(FONT_SV_SCORE, x + MAN_W - 4.0f - sw, Text_Mid(FONT_SV_SCORE, mid), COL_W85, num, -1);
    }
    Draw_NameFit(FONT_SV_NAME, nx, mid, pl->team == 3 ? COL_NAV : COL_WHITE, pl->raw, 0.5f, x + MAN_W - 16.0f - sw - nx);
}

static void Front_Men(float x, float low) {
    int n = SDL_min(frontLive.count, FRONT_MEN), i;
    float keep = slideFade, top = low - MAN_ROW * (float)n;
    char more[16];

    if (!Front_HasMen()) {
        return;
    }
    slideFade *= frontHeat;
    Draw_Caps(FONT_BOXBTN, x, top - 16.0f, COL_WHITE, T(TXT_COL_PLAYERS), TRACK_CAPS);
    for (i = 0; i < n; i++) {
        float y = top + MAN_ROW * (float)i;

        if (i == FRONT_MEN - 1 && frontLive.count > FRONT_MEN) {
            SDL_snprintf(more, sizeof(more), "+%d", frontLive.count - i);
            Button_Set(BTN_MAN_MORE, x - 8.0f, y, MAN_W, MAN_ROW, true);
            Draw_Round(x - 8.0f, y, MAN_W, MAN_ROW, ITEM_R, Col_Alpha(COL_WHITE, 0.13f * heat[BTN_MAN_MORE]));
            Draw_Text(FONT_SV_COUNT, x + 2.0f, Text_Mid(FONT_SV_COUNT, y + MAN_ROW * 0.5f), COL_W85, more, -1);
        } else {
            Front_Man(i, x, y);
        }
    }
    slideFade = keep;
}

static void Front_Title(const listed_t* l, float x, float y, float width) {
    char rest[96], line[96];
    const server_t* s = &l->s;
    const char* big = Front_Name(s->name, rest, sizeof(rest));
    float tw;

    Front_Men(x, y - 22.0f);
    Button_Set(BTN_FRONT_INFO, x - 8.0f, y - 4.0f, width + 16.0f, TITLE_H + 28.0f, true);
    Srv_Where(s, line, sizeof(line));
    Draw_CapsFit(FONT_NAV, x, y + 8.0f, COL_W85, line, TRACK_CAPS, width);
    y += 24.0f;
    tw = Draw_CapsFit(FONT_HERO, x - 2.0f, y + TITLE_H * 0.5f, COL_WHITE, big, 0.6f, width - (l->club ? BOX_SEAL + 16.0f : 0.0f));
    if (l->club) {
        Draw_Seal(x + tw + 14.0f, y + TITLE_H * 0.5f, BOX_SEAL);
    }
    y += TITLE_H + 6.0f;
    tw = 18.0f + Draw_Count(0.0f, 0.0f, s, false, false);
    Draw_Round(x, y + JOIN_H * 0.5f - 4.0f, 8.0f, 8.0f, 4.0f, s->players > 0 ? COL_OK : COL_DOT);
    Draw_Count(x + tw, y + JOIN_H * 0.5f, s, true, false);
    x += tw + 20.0f;
    Draw_Glass(BTN_FRONT_JOIN, x, y, JOIN_H, T(TXT_JOIN), Join_Ready());
}

static bool Front_Due(void) {
    const listed_t* l = Front_Server();

    if (!l || l->s.players <= 0 || boxOpen || hubOpen || Front_Art() || gameProcess) {
        return false;
    }
#ifndef LAUNCHER_SHOT
    if (SDL_GetWindowFlags(window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED)) {
        return false;
    }
#endif
    return SDL_strcmp(frontAsked, l->s.addr) || l->club != frontClub || SDL_GetTicks() - frontAskedAt > FRONT_EVERY;
}

static void Front_Wait(float x, float mid) {
    if (!sideCount) {
        Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, mid), COL_W85, T(serversFailed ? TXT_SERVERS_FAILED : serversLoaded ? TXT_WORLD_EMPTY : TXT_SERVERS_LOADING), -1);
    }
}

static void Front_Head(float x, float mid, float right) {
    Draw_Caps(FONT_BOXBTN, x, mid, COL_WHITE, T(TXT_SERVERS_SIDE), TRACK_CAPS);
    Front_Wait(x, mid + 28.0f);
    if (srvCount) {
        Draw_Link(BTN_SERVERS, right - Link_Width(T(TXT_SEE_ALL)), mid, T(TXT_SEE_ALL));
    }
}

static void Front_Line(int slot, float x, float y, float w, float h) {
    const listed_t* l = &srvList[sidePick[slot]];
    const server_t* s = &l->s;
    char line[96];
    bool on = !SDL_strcmp(s->addr, frontAddr);
    float hot = SDL_max(heat[BTN_SIDE_0 + slot], on ? 1.0f : 0.0f), mid = y + h * 0.5f, tx = x + 78.0f, right = x + w - 14.0f, tw;
    float room = right - Draw_Count(0.0f, 0.0f, s, false, false) - 14.0f - tx;

    Button_Set(BTN_SIDE_0 + slot, x, y, w, h, true);
    if (hot > 0.0f) {
        Draw_Round(x, y, w, h, BUTTON_R, Col_Alpha(COL_WHITE, 0.12f * hot));
    }
    Draw_Thumb(s->map, x + 12.0f, mid - 16.0f, 54.0f, 32.0f);
    tw = Draw_CapsFit(FONT_SV_SIDE, tx, mid - 8.0f, COL_WHITE, Front_Short(s->name), 0.88f, room - (l->club ? SEAL_ICON + 6.0f : 0.0f));
    if (l->club) {
        Draw_Seal(tx + tw + 6.0f, mid - 8.0f, SEAL_ICON);
    }
    Srv_Where(s, line, sizeof(line));
    Draw_CapsFit(FONT_SV_META, tx, mid + 9.0f, COL_W85, line, 1.0f, room);
    Draw_Count(right, mid, s, true, false);
}

static void Front_Tell(float x, float y, float width, int lines, float low) {
    float used = Draw_Notices(x, y, width, true);

    if (used > 0.0f) {
        y += used + 6.0f;
        lines = SDL_min(lines, 1);
    }
    if (y + 58.0f + (float)lines * 23.0f <= low) {
        Front_News(x, y, width, lines);
    }
}

static void Front_Cover(void) {
    float w = Front_PlayWidth(300.0f), y = BASE_Y, used = Renderer_Width(), side = 372.0f, right = COL_LEFT + COL_WIDE;
    float steam = steamMissing && Status_Shown() ? Glass_Width(T(TXT_FR_OPEN_STEAM)) : 0.0f, wide = used + steam + (used > 0.0f && steam > 0.0f ? 10.0f : 0.0f);
    int i;

    Front_Play((UI_W - w) * 0.5f, y, w);
    Draw_Renderer((UI_W - wide) * 0.5f, y + PLAY_H + 16.0f, 32.0f);
    if (steam > 0.0f) {
        Draw_Glass(BTN_FRONT_STEAM, (UI_W + wide) * 0.5f - steam, y + PLAY_H + 16.0f, 32.0f, T(TXT_FR_OPEN_STEAM), true);
    }
    Draw_Status(UI_W * 0.5f, y + PLAY_H + (wide > 0.0f ? 72.0f : 28.0f));
    Front_Tell(COL_LEFT, y, side, 3, UI_H);
    Front_Head(right - side, y + 9.0f, right);
    for (i = 0; i < SDL_min(sideCount, 3); i++) {
        Front_Line(i, right - side - 12.0f, y + 26.0f + 46.0f * (float)i, side + 24.0f, 44.0f);
    }
}

static void Draw_Front(void) {
    const listed_t* l;

    if (!gameFound || setup.step != STEP_NONE) {
        return;
    }
    l = Front_Choose();
    if (l && !Front_Art()) {
        Front_Title(l, COL_LEFT, BASE_Y - 172.0f, 640.0f);
    }
    Front_Cover();
    Draw_Rating();
}
