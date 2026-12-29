static int Seek_Best(int kinds[3][SEEK_ROWS], const int* n, int* at) {
    int k, i;

    for (k = 0; k < 3; k++) {
        for (i = 0; i < n[k]; i++) {
            const char* name = k == 0 ? hubFind.players[kinds[k][i]].raw : k == 1 ? hubClans.clans[kinds[k][i]].name : srvList[kinds[k][i]].s.name;
            char plain[160];

            Server_Name(name, plain, sizeof(plain));
            if (!SDL_strncasecmp(plain, findText, SDL_strlen(findText))) {
                *at = i;
                return k;
            }
        }
    }
    for (k = 0; k < 3; k++) {
        if (n[k]) {
            *at = 0;
            return k;
        }
    }
    return -1;
}

static int Seek_Players(int* out) {
    bool fresh = Slot_Ready(&slotFind);
    int i, n = 0;

    if (SDL_utf8strlen(findText) < FIND_MIN || !Slot_Shows(&slotFind)) {
        return 0;
    }
    for (i = 0; i < hubFind.count && n < SEEK_ROWS; i++) {
        if (fresh || Find_Match(hubFind.players[i].raw)) {
            out[n++] = i;
        }
    }
    return n;
}

static int Seek_Clans(int* out) {
    int i, n = 0;

    for (i = 0; Slot_Shows(&slotClans) && i < hubClans.count && n < SEEK_ROWS; i++) {
        if (!findText[0] || Find_Match(hubClans.clans[i].name) || Find_Match(hubClans.clans[i].tag)) {
            out[n++] = i;
        }
    }
    return n;
}

static int Seek_Servers(int* out) {
    int i, j, n = 0;

    for (i = 0; i < srvCount; i++) {
        const server_t* s = &srvList[i].s;

        if (findText[0] ? !Find_Match(s->name) && !Find_Match(s->map) : s->players <= 0 || srvList[i].locked) {
            continue;
        }
        for (j = SDL_min(n, SEEK_ROWS - 1); j > 0 && srvList[out[j - 1]].s.players < s->players; j--) {
            out[j] = out[j - 1];
        }
        if (j < SEEK_ROWS) {
            out[j] = i;
            n = SDL_min(n + 1, SEEK_ROWS);
        }
    }
    return n;
}

static void Seek_Add(int kind, int index, float* y, float h, int head) {
    found_t* f = &seekHit[foundCount++];

    f->kind = kind;
    f->index = index;
    f->head = head;
    *y += head ? SEEK_HEAD : 0.0f;
    f->y = *y;
    f->h = h;
    *y += h;
}

static void Seek_List(void) {
    static const int heads[3] = {TXT_SEARCH_PLAYERS, TXT_NAV_CLANS, TXT_HUB_SERVERS};
    int kinds[3][SEEK_ROWS], n[3] = {0, 0, 0}, show[3] = {0, 0, 0}, best, at = -1, k, i;
    bool me = !findText[0] && findTab <= SEEK_PLAYERS && meProfile.status == PRO_READY;
    float y = 0.0f, used;

    foundCount = 0;
    n[0] = findTab == SEEK_ALL || findTab == SEEK_PLAYERS ? Seek_Players(kinds[0]) : 0;
    n[1] = findTab == SEEK_CLANS || (findTab == SEEK_ALL && findText[0]) ? Seek_Clans(kinds[1]) : 0;
    n[2] = findTab == SEEK_ALL || findTab == SEEK_SERVERS ? Seek_Servers(kinds[2]) : 0;
    best = findText[0] ? Seek_Best(kinds, n, &at) : -1;
    if (me || best >= 0) {
        Seek_Add(me ? FOUND_ME : best, me ? 0 : kinds[best][at], &y, SEEK_BEST, me ? TXT_SEARCH_YOU : TXT_SEARCH_BEST);
    }
    used = y;
    for (i = 0; i < SEEK_ROWS; i++) {
        for (k = 0; k < 3; k++) {
            float need = SEEK_ROW + (show[k] ? 0.0f : SEEK_HEAD);

            if (show[k] == i && i < n[k] - (k == best) && used + need <= SEEK_ROOM) {
                show[k]++;
                used += need;
            }
        }
    }
    for (k = 0; k < 3; k++) {
        int done = 0;

        for (i = 0; done < show[k]; i++) {
            if (k != best || i != at) {
                Seek_Add(k, kinds[k][i], &y, SEEK_ROW, done ? 0 : heads[k]);
                done++;
            }
        }
    }
    findPick = SDL_clamp(findPick, 0, SDL_max(foundCount - 1, 0));
}

static const char* Found_Name(const found_t* f) {
    return f->kind == FOUND_ME ? meProfile.raw : f->kind == FOUND_PLAYER ? hubFind.players[f->index].raw : f->kind == FOUND_CLAN ? hubClans.clans[f->index].name : Front_Short(srvList[f->index].s.name);
}

static void Found_Sub(const found_t* f, char* out, size_t size) {
    out[0] = '\0';
    if (f->kind == FOUND_CLAN) {
        const hubClan_t* c = &hubClans.clans[f->index];

        if (c->ranked) {
            SDL_snprintf(out, size, "#%d \xc2\xb7 %s: %d", c->rank, T(TXT_CLAN_MEMBERS), c->members);
        } else {
            SDL_snprintf(out, size, "%s: %d", T(TXT_CLAN_MEMBERS), c->members);
        }
    } else if (f->kind == FOUND_SERVER) {
        const server_t* s = &srvList[f->index].s;

        SDL_snprintf(out, size, "%s \xc2\xb7 %s \xc2\xb7 %d %s %d", s->mode, Map_Title(s->map), s->players, T(TXT_OF), s->max);
    } else {
        SDL_strlcpy(out, T(f->kind == FOUND_ME ? TXT_SEARCH_YOU : TXT_HUB_COL_PLAYER), size);
    }
}

static void Found_Pic(const found_t* f, float cx, float mid, float side) {
    if (f->kind == FOUND_CLAN) {
        Clan_Flag(hubClans.clans[f->index].avatar, cx - side * 0.72f, mid, side * 1.44f, side * 0.72f, 4.0f);
    } else if (f->kind == FOUND_SERVER) {
        Hub_Shot(srvList[f->index].s.map, cx - side * 0.72f, mid - side * 0.405f, side * 1.44f, side * 0.81f, 5.0f, 1.0f);
    } else {
        const char* avatar = f->kind == FOUND_ME ? meProfile.avatar : hubFind.players[f->index].avatar;
        const pic_t* pic = Pic_Get(side > TOP_FACE ? "A:" : "a:", avatar);
        float r = side > TOP_FACE ? 14.0f : 7.0f;

        if (pic) {
            Draw_RoundImage(&pic->img, cx - side * 0.5f, mid - side * 0.5f, side, side, r, Col_Gray(1.0f, pic->heat));
        } else {
            Hub_Initial(Found_Name(f), cx - side * 0.5f, mid - side * 0.5f, side, r, side > TOP_FACE ? FONT_BIG : FONT_TINY);
        }
    }
}

static void Found_Row(int i, float x, float y) {
    const found_t* f = &seekHit[i];
    float top = y + f->y, mid = top + f->h * 0.5f, hot = SDL_max(heat[BTN_FIND_ROW_0 + i], heat[BTN_FIND_PEEK_0 + i]), tx = x + 62.0f, room = SEEK_LIST - 62.0f - 36.0f;
    bool on = i == findPick, big = f->h > SEEK_ROW;
    char line[160];

    if (f->head) {
        Draw_Caps(FONT_SV_HEAD, x + 12.0f, top - SEEK_HEAD * 0.5f + 2.0f, COL_W70, T(f->head), 1.1f);
    }
    Button_Set(BTN_FIND_PEEK_0 + i, x + SEEK_LIST - 34.0f, top, 34.0f, f->h, findOpen);
    Button_Set(BTN_FIND_ROW_0 + i, x, top, SEEK_LIST - 34.0f, f->h, findOpen);
    if (on || hot > 0.0f) {
        Draw_Round(x, top + 1.0f, SEEK_LIST, f->h - 2.0f, ITEM_R, Col_Alpha(on ? COL_P3 : COL_P2, on ? 1.0f : hot));
    }
    Found_Pic(f, x + 34.0f, mid, big ? TOP_FACE : 24.0f);
    Draw_NameFit(FONT_SV_COUNT, tx, big ? mid - 9.0f : mid, COL_WHITE, Found_Name(f), 0.3f, room);
    if (big) {
        Found_Sub(f, line, sizeof(line));
        Draw_Text(FONT_SV_OF, tx, Text_Mid(FONT_SV_OF, mid + 10.0f), COL_W70, Text_Fit(FONT_SV_OF, line, room), -1);
    }
    if (on || hot > 0.0f) {
        Draw_Spin(&iconMore, x + SEEK_LIST - 26.0f, mid - MORE_ICON * 0.5f, 90.0f, Col_Alpha(Col_Mix(COL_W70, COL_WHITE, heat[BTN_FIND_PEEK_0 + i]), on ? 1.0f : hot));
    }
}

static void Found_Act(int slot, int text, bool ready, bool main, float x, float y, float w) {
    int index = BTN_FIND_ACT_0 + slot;
    float mid = y + FR_CARD_ROW * 0.5f, hot = ready ? heat[index] : 0.0f;

    Button_Set(index, x, y, w, FR_CARD_ROW, findOpen && ready);
    if (main) {
        Draw_Round(x + 4.0f, y + 1.0f, w - 8.0f, FR_CARD_ROW - 4.0f, PILL, ready ? Col_Mix(COL_W85, COL_WHITE, hot) : COL_W40);
        Draw_Caps(FONT_BOXBTN, x + (w - Caps_Width(FONT_BOXBTN, T(text), TRACK_BUTTON)) * 0.5f, mid - 1.0f, COL_INK, T(text), TRACK_BUTTON);
        return;
    }
    if (hot > 0.0f) {
        Draw_Round(x, y, w, FR_CARD_ROW, ITEM_R, Col_Alpha(COL_P4, hot));
    }
    Draw_Text(FONT_TEXT, x + 12.0f, Text_Mid(FONT_TEXT, mid), Col_Mix(COL_W85, COL_WHITE, hot), T(text), -1);
}

static void Found_Card(const found_t* f, float x, float y, float w, float h) {
    char line[160];
    float cx = x + w * 0.5f, room = w - 32.0f, tw;
    const char* sub;

    Draw_Round(x, y, w, h, ROW_R, COL_P2);
    if (f->kind == FOUND_SERVER) {
        Hub_Shot(srvList[f->index].s.map, x + 10.0f, y + 10.0f, w - 20.0f, 148.0f, ITEM_R, 1.0f);
    } else {
        Found_Pic(f, cx, y + 86.0f, f->kind == FOUND_CLAN ? 84.0f : 96.0f);
    }
    y += 184.0f;
    tw = Name_Width(FONT_BOXNAME, Found_Name(f), 0.3f, room);
    Draw_NameFit(FONT_BOXNAME, cx - tw * 0.5f, y, COL_WHITE, Found_Name(f), 0.3f, room);
    Found_Sub(f, line, sizeof(line));
    sub = Text_Fit(FONT_SMALL, line, room);
    Draw_Text(FONT_SMALL, cx - Text_Width(FONT_SMALL, sub, -1) * 0.5f, Text_Mid(FONT_SMALL, y + 26.0f), COL_W70, sub, -1);
    Draw_Hair(x + 16.0f, y + 52.0f, w - 32.0f, COL_RING);
    y += 64.0f;
    x += MENU_PAD;
    w -= MENU_PAD * 2.0f;
    if (f->kind == FOUND_CLAN) {
        Found_Act(0, TXT_OPEN, true, true, x, y, w);
    } else if (f->kind == FOUND_SERVER) {
        Found_Act(0, TXT_JOIN, Join_Ready(), true, x, y, w);
        Found_Act(1, TXT_SEE_SERVER, true, false, x, y + FR_CARD_ROW + 4.0f, w);
    } else {
        Found_Act(0, TXT_FR_CLUB, true, true, x, y, w);
        Found_Act(1, TXT_FR_STEAM_PAGE, true, false, x, y + FR_CARD_ROW + 4.0f, w);
    }
}

static void Seek_Tabs(float x, float mid) {
    static const int names[SEEK_TABS] = {TXT_HUB_ALL, TXT_SEARCH_PLAYERS, TXT_NAV_CLANS, TXT_HUB_SERVERS};
    int i;

    for (i = 0; i < SEEK_TABS; i++) {
        const char* text = T(names[i]);
        float w = Caps_Width(FONT_SMALLB, text, 0.8f) + 28.0f, hot = heat[BTN_FIND_TAB_0 + i];
        bool on = i == findTab;

        Button_Set(BTN_FIND_TAB_0 + i, x, mid - CHIP_H * 0.5f, w, CHIP_H, findOpen);
        if (on) {
            Draw_Round(x, mid - CHIP_H * 0.5f, w, CHIP_H, PILL, COL_WHITE);
        } else if (hot > 0.0f) {
            Draw_Round(x, mid - CHIP_H * 0.5f, w, CHIP_H, PILL, Col_Alpha(COL_P3, hot));
        }
        Draw_Caps(FONT_SMALLB, x + 14.0f, mid, on ? COL_INK : Col_Mix(COL_W70, COL_WHITE, hot), text, 0.8f);
        x += w + 4.0f;
    }
}

static void Seek_Empty(float x, float y, float w) {
    bool asks = findTab <= SEEK_PLAYERS, few = SDL_utf8strlen(findText) < FIND_MIN;
    char line[160];

    if (asks && !few && !Slot_Ready(&slotFind)) {
        return;
    }
    if (asks && few) {
        SDL_strlcpy(line, T(TXT_SEARCH_SHORT), sizeof(line));
    } else if (asks && hubFind.status != PRO_READY) {
        SDL_strlcpy(line, T(TXT_HUB_FAILED), sizeof(line));
    } else {
        SDL_snprintf(line, sizeof(line), T(findText[0] ? TXT_SEARCH_NONE : TXT_WORLD_EMPTY), findText);
    }
    Draw_Text(FONT_BODY, x + (w - Text_Width(FONT_BODY, line, -1)) * 0.5f, y, COL_W70, line, -1);
}

static void Draw_Seek(void) {
    float keep = slideFade, x = SDL_clamp(topLeft + (topFind - SEEK_W) * 0.5f, COL_LEFT, COL_LEFT + COL_WIDE - SEEK_W), y = OPTS_Y;
    int i;

    if (findHeat <= 0.0f || topFind <= 0.0f) {
        return;
    }
    slideFade *= findHeat * findHeat * (3.0f - 2.0f * findHeat);
    Seek_List();
    Button_Set(BTN_FIND_SHEET, x, y, SEEK_W, SEEK_H, findOpen);
    Menu_Sheet(x, y, SEEK_W, SEEK_H, 1.0f);
    Seek_Tabs(x + SEEK_PAD, y + SEEK_PAD + CHIP_H * 0.5f);
    if (!foundCount) {
        Seek_Empty(x, y + SEEK_H * 0.5f - 10.0f, SEEK_W);
    }
    for (i = 0; i < foundCount; i++) {
        Found_Row(i, x + SEEK_PAD, y + SEEK_TOP);
    }
    if (foundCount) {
        Found_Card(&seekHit[findPick], x + SEEK_PAD * 2.0f + SEEK_LIST, y + SEEK_TOP, SEEK_W - SEEK_LIST - SEEK_PAD * 3.0f, SEEK_ROOM);
    }
    slideFade = keep;
}

static void Seek_Pics(void) {
    int i;

    if (!findOpen) {
        return;
    }
    Pic_Want("c:", CLAN_DEFAULT_URL);
    for (i = 0; i < foundCount; i++) {
        const found_t* f = &seekHit[i];

        if (f->kind == FOUND_CLAN) {
            Pic_Want("c:", hubClans.clans[f->index].avatar);
        } else if (f->kind == FOUND_SERVER) {
            Hub_WantShot(srvList[f->index].s.map);
        } else {
            const char* avatar = f->kind == FOUND_ME ? meProfile.avatar : hubFind.players[f->index].avatar;

            Pic_Want("a:", avatar);
            if (i == findPick) {
                Pic_Want("A:", avatar);
            }
        }
    }
}

static void Found_Go(const found_t* f, int act) {
    char url[96];

    if (f->kind == FOUND_CLAN) {
        hubClanFrom = HUB_CLANS;
        Hub_Open(HUB_CLANS, NULL);
        SDL_strlcpy(hubClanSlug, hubClans.clans[f->index].slug, sizeof(hubClanSlug));
        hubGoal[HUB_CLAN] = hubView[HUB_CLAN] = 0.0f;
    } else if (f->kind == FOUND_SERVER) {
        if (act == GO_FIRST) {
            SDL_strlcpy(joinNow, srvList[f->index].s.addr, sizeof(joinNow));
        } else {
            Box_Show(&srvList[f->index].s, !srvList[f->index].club);
        }
    } else {
        const char* id = f->kind == FOUND_ME ? meProfile.steamId : hubFind.players[f->index].steamId;

        if (!Steam_IdValid(id)) {
            return;
        }
        if (act == GO_SECOND) {
            SDL_snprintf(url, sizeof(url), "https://steamcommunity.com/profiles/%s", id);
            SDL_OpenURL(url);
        } else {
            Hub_Open(HUB_PROFILE, id);
            hubGoal[HUB_PROFILE] = hubView[HUB_PROFILE] = 0.0f;
        }
    }
}

static void Seek_Open(void) {
    findOpen = true;
    findText[0] = findAsk[0] = '\0';
    findTab = SEEK_ALL;
    findPick = 0;
}

static void Seek_Tab(int tab) {
    findOpen = true;
    findTab = tab;
    findPick = 0;
}

static void Seek_Press(int index) {
    if (index >= BTN_FIND_TAB_0 && index < BTN_FIND_TAB_0 + SEEK_TABS) {
        Seek_Tab(index - BTN_FIND_TAB_0);
    } else if (index >= BTN_FIND_PEEK_0 && index < BTN_FIND_ROW_0) {
        findOpen = true;
        findPick = index - BTN_FIND_PEEK_0;
    } else if (index >= BTN_FIND_ROW_0 && index < BTN_FIND_ACT_0) {
        if (index - BTN_FIND_ROW_0 < foundCount) {
            Found_Go(&seekHit[index - BTN_FIND_ROW_0], GO_OPEN);
        }
    } else if (index >= BTN_FIND_ACT_0 && index < BTN_FIND_SHEET) {
        if (findPick < foundCount) {
            Found_Go(&seekHit[findPick], index == BTN_FIND_ACT_0 ? GO_FIRST : GO_SECOND);
        }
    } else {
        findOpen = true;
    }
}

static void Seek_Key(SDL_Keycode key) {
    if (key == SDLK_ESCAPE && !findText[0]) {
        Menus_Close();
    } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
        if (findPick < foundCount) {
            Menus_Close();
            Found_Go(&seekHit[findPick], GO_OPEN);
        }
    } else if (key == SDLK_DOWN || key == SDLK_UP) {
        findPick = SDL_clamp(findPick + (key == SDLK_DOWN ? 1 : -1), 0, SDL_max(foundCount - 1, 0));
    } else if (key == SDLK_TAB) {
        Seek_Tab((findTab + ((SDL_GetModState() & SDL_KMOD_SHIFT) ? SEEK_TABS - 1 : 1)) % SEEK_TABS);
    } else {
        Find_Key(key);
    }
}
