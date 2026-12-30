static Sint64 Fr_Now(void) {
    SDL_Time t;

    return SDL_GetCurrentTime(&t) ? (Sint64)(t / SDL_NS_PER_SECOND) : 0;
}

static bool Fr_Addr(const char* s) {
    size_t n = SDL_strlen(s), i;

    if (n < 3 || n >= sizeof(joinNow) || s[0] == '-') {
        return false;
    }
    for (i = 0; i < n; i++) {
        if (!SDL_isalnum((unsigned char)s[i]) && !SDL_strchr(".:-[]", s[i])) {
            return false;
        }
    }
    return true;
}

static int Fr_Group(const steamFriend_t* f) {
    if (f->persona == STEAMF_OFF) {
        return FRG_OFFLINE;
    }
    return f->game == STEAMF_GAME_QL ? FRG_QL : FRG_ONLINE;
}

static int Fr_Rank(const steamFriend_t* f) {
    static const char* const states[] = {"match", "connecting", "demo", "menu", "launcher"};
    int i;

    if (f->game == STEAMF_GAME_QL) {
        for (i = 0; i < (int)SDL_arraysize(states); i++) {
            if (!SDL_strcmp(f->state, states[i])) {
                return i;
            }
        }
        return (int)SDL_arraysize(states);
    }
    if (f->game == STEAMF_GAME_OTHER) {
        return 0;
    }
    return f->persona == STEAMF_BUSY ? 2 : f->persona == STEAMF_AWAY || f->persona == STEAMF_SNOOZE ? 3 : 1;
}

static int SDLCALL Fr_Compare(const void* a, const void* b) {
    int ia = *(const int*)a, ib = *(const int*)b;
    int d = Fr_Group(&frList[ia]) - Fr_Group(&frList[ib]);

    if (!d) {
        d = Fr_Rank(&frList[ia]) - Fr_Rank(&frList[ib]);
    }
    if (!d) {
        d = SDL_strcasecmp(frPlain[ia], frPlain[ib]);
    }
    return d ? d : ia - ib;
}

static int Fr_Find(Uint64 id) {
    int i;

    for (i = 0; i < frCount; i++) {
        if (frList[i].id == id) {
            return i;
        }
    }
    return -1;
}

static frAvatar_t* Fr_Avatar(Uint64 id) {
    int i;

    for (i = 0; i < frAvatarCount; i++) {
        if (frAvatars[i].id == id) {
            return &frAvatars[i];
        }
    }
    return NULL;
}

static void Fr_Sort(void) {
    int i;

    frOnline = 0;
    SDL_zeroa(frGroupSize);
    for (i = 0; i < frCount; i++) {
        Name_Plain(frList[i].name, frPlain[i], sizeof(frPlain[i]));
        if (!frPlain[i][0]) {
            SDL_strlcpy(frPlain[i], "?", sizeof(frPlain[i]));
        }
        frOrder[i] = i;
        frGroupSize[Fr_Group(&frList[i])]++;
        if (frList[i].persona != STEAMF_OFF) {
            frOnline++;
        }
    }
    SDL_qsort(frOrder, (size_t)frCount, sizeof(int), Fr_Compare);
}

static void Fr_Refresh(void) {
    frCount = SteamF_Copy(frList, STEAMF_MAX, frMeName, sizeof(frMeName), NULL);
    SDL_zeroa(frSpotted);
    SDL_zeroa(frGuessed);
    Fr_Sort();
    Fr_Enrich();
}

static Uint32 Fr_Color(const steamFriend_t* f) {
    if (f->persona == STEAMF_OFF) {
        return COL_DOT;
    }
    if (f->game == STEAMF_GAME_QL) {
        return COL_GOLD;
    }
    if (f->game == STEAMF_GAME_OTHER) {
        return 0x8FB93BFF;
    }
    if (f->persona == STEAMF_AWAY || f->persona == STEAMF_SNOOZE || f->persona == STEAMF_BUSY) {
        return 0x53A4C48C;
    }
    return 0x53A4C4FF;
}

static void Fr_StateText(const steamFriend_t* f, char* out, size_t size) {
    int id = TXT_FR_AVAILABLE;

    if (f->persona == STEAMF_OFF) {
        id = TXT_FR_OFFLINE;
    } else if (f->game == STEAMF_GAME_QL) {
        if (!SDL_strcmp(f->state, "match")) {
            if (f->mode[0] && f->map[0]) {
                SDL_snprintf(out, size, T(TXT_FR_MATCH), f->mode, Map_Title(f->map));
                return;
            }
            if (f->map[0]) {
                SDL_snprintf(out, size, T(TXT_FR_MATCH_MAP), Map_Title(f->map));
                return;
            }
            id = TXT_FR_IN_MATCH;
        } else if (!SDL_strcmp(f->state, "connecting")) {
            id = TXT_FR_JOINING;
        } else if (!SDL_strcmp(f->state, "demo")) {
            id = TXT_FR_DEMO;
        } else if (!SDL_strcmp(f->state, "menu")) {
            id = TXT_FR_MENU;
        } else if (!SDL_strcmp(f->state, "launcher")) {
            id = TXT_FR_LAUNCHER;
        } else {
            id = TXT_FR_QL;
        }
    } else if (f->game == STEAMF_GAME_OTHER) {
        id = TXT_FR_OTHER;
    } else if (f->persona == STEAMF_AWAY || f->persona == STEAMF_SNOOZE) {
        id = TXT_FR_AWAY;
    } else if (f->persona == STEAMF_BUSY) {
        id = TXT_FR_BUSY;
    }
    SDL_strlcpy(out, T(id), size);
}

static bool Fr_HasTail(const steamFriend_t* f) {
    return f->game == STEAMF_GAME_QL && !SDL_strcmp(f->state, "match") && (f->host[0] || f->players[0] || f->since > 0);
}

static void Fr_Tail(const steamFriend_t* f, char* out, size_t size) {
    char ago[32] = "";
    Sint64 now = Fr_Now();

    if (f->since > 0 && now >= f->since) {
        int minutes = (int)((now - f->since) / 60);

        if (minutes < 60) {
            SDL_snprintf(ago, sizeof(ago), T(TXT_FR_MINUTES), SDL_max(minutes, 1));
        } else {
            SDL_snprintf(ago, sizeof(ago), T(TXT_FR_HOURS), minutes / 60);
        }
    }
    SDL_snprintf(out, size, "%s%s%s", f->players, f->players[0] && ago[0] ? " · " : "", ago);
}

static void Fr_Line(const steamFriend_t* f, char* out, size_t size, float width) {
    char tail[64];

    Fr_Tail(f, tail, sizeof(tail));
    if (f->host[0]) {
        float room = width - (tail[0] ? Text_Width(FONT_SV_OF, tail, -1) + Text_Width(FONT_SV_OF, " · ", -1) : 0.0f);

        SDL_snprintf(out, size, "%s%s%s", Text_Fit(FONT_SV_OF, f->host, room), tail[0] ? " · " : "", tail);
    } else {
        SDL_strlcpy(out, tail, size);
    }
}

static bool Friends_Over(float x, float y) {
    return frOpen && !boxOpen && x >= FR_X && x < FR_X + FR_W && y >= FR_Y && y < FR_Y + FR_H;
}

static void Fr_Join(Uint64 id) {
    int fi = Fr_Find(id);

    if (fi < 0 || !Fr_Addr(frList[fi].connect) || !Join_Ready()) {
        return;
    }
    SDL_strlcpy(joinNow, frList[fi].connect, sizeof(joinNow));
}

static const server_t* Fr_Server(const char* addr) {
    int i;

    for (i = 0; addr[0] && i < serverCount; i++) {
        if (!SDL_strcmp(servers[i].addr, addr)) {
            return &servers[i];
        }
    }
    return NULL;
}

static bool Fr_Playing(const steamFriend_t* f) {
    return f->game == STEAMF_GAME_QL && (!f->state[0] || !SDL_strcmp(f->state, "match"));
}

static void Fr_Listed(steamFriend_t* f) {
    int k = Srv_Find(f->connect);
    const server_t* s;

    if (k < 0) {
        return;
    }
    s = &srvList[k].s;
    if (!f->host[0] && SDL_strcmp(s->name, s->addr)) {
        SDL_strlcpy(f->host, s->name, sizeof(f->host));
    }
    if (!f->map[0]) {
        SDL_strlcpy(f->mode, s->mode, sizeof(f->mode));
        SDL_strlcpy(f->map, s->map, sizeof(f->map));
    }
    if (!f->players[0] && s->max > 0) {
        SDL_snprintf(f->players, sizeof(f->players), "%d/%d", s->players, s->max);
    }
}

static void Fr_Enrich(void) {
    int i, k;

    for (i = 0; i < frCount; i++) {
        steamFriend_t* f = &frList[i];
        const server_t* s;

        if (!Fr_Playing(f)) {
            continue;
        }
        if (!f->connect[0] || frSpotted[i]) {
            f->connect[0] = '\0';
            if (frGuessed[i]) {
                f->state[0] = f->host[0] = f->mode[0] = f->map[0] = f->players[0] = '\0';
                frGuessed[i] = false;
            }
            frSpotted[i] = false;
            for (k = 0; k < frSpotCount; k++) {
                if (frSpots[k].id == f->id) {
                    SDL_strlcpy(f->connect, frSpots[k].addr, sizeof(f->connect));
                    frSpotted[i] = true;
                    if (!f->state[0]) {
                        SDL_strlcpy(f->state, "match", sizeof(f->state));
                        frGuessed[i] = true;
                    }
                    break;
                }
            }
        }
        s = Fr_Server(f->connect);
        if (s) {
            SDL_strlcpy(f->host, s->name, sizeof(f->host));
            SDL_strlcpy(f->mode, s->mode, sizeof(f->mode));
            SDL_strlcpy(f->map, s->map, sizeof(f->map));
            if (s->max > 0) {
                SDL_snprintf(f->players, sizeof(f->players), "%d/%d", s->players, s->max);
            }
        } else if (f->connect[0]) {
            Fr_Listed(f);
        }
    }
}

static int SDLCALL Fr_SpotThread(void* unused) {
    char url[192], id[32];
    const char* p;
    int i, n = 0;

    (void)unused;
    for (i = 0; i < frSpotAddrCount && n < FR_SPOTS; i++) {
        const char* colon = SDL_strrchr(frSpotAddrs[i], ':');

        if (!colon) {
            continue;
        }
        SDL_snprintf(url, sizeof(url), LIVE_API "%.*s%%3A%s", (int)(colon - frSpotAddrs[i]), frSpotAddrs[i], colon + 1);
        if (!Http_Get(url, frSpotText, sizeof(frSpotText))) {
            continue;
        }
        for (p = SDL_strstr(frSpotText, "\"steamId\""); p && n < FR_SPOTS; p = SDL_strstr(p + 9, "\"steamId\"")) {
            Json_Text(Json_Value(p, "\"steamId\""), id, sizeof(id));
            if (Steam_IdValid(id)) {
                frSpotsNext[n].id = (Uint64)SDL_strtoull(id, NULL, 10);
                SDL_strlcpy(frSpotsNext[n].addr, frSpotAddrs[i], sizeof(frSpotsNext[n].addr));
                n++;
            }
        }
    }
    frSpotsNextCount = n;
    SDL_SetAtomicInt(&frSpotState, 2);
    Wake();
    return 0;
}

static void Fr_SpotPoll(void) {
    int state = SDL_GetAtomicInt(&frSpotState), i;
    Uint64 now = SDL_GetTicks();
    bool want = false;

    if (state == 1) {
        return;
    }
    if (state == 2) {
        SDL_WaitThread(frSpotThread, NULL);
        frSpotThread = NULL;
        SDL_memcpy(frSpots, frSpotsNext, sizeof(frSpot_t) * (size_t)frSpotsNextCount);
        frSpotCount = frSpotsNextCount;
        frSpotWhen = now;
        SDL_SetAtomicInt(&frSpotState, 0);
        Fr_Enrich();
        return;
    }
    if (frSample || !(frOpen || frRail) || frState != STEAMF_UP || !serversLoaded || (frSpotWhen && now - frSpotWhen < FR_SPOT_EVERY)) {
        return;
    }
    for (i = 0; i < frCount && !want; i++) {
        const steamFriend_t* f = &frList[i];

        want = Fr_Playing(f) && (!f->connect[0] || frSpotted[i]);
    }
    if (!want) {
        return;
    }
    frSpotAddrCount = 0;
    for (i = 0; i < serverCount && frSpotAddrCount < SRV_MAX; i++) {
        if (servers[i].players > 0) {
            SDL_strlcpy(frSpotAddrs[frSpotAddrCount++], servers[i].addr, sizeof(frSpotAddrs[0]));
        }
    }
    frSpotWhen = now;
    if (!frSpotAddrCount) {
        frSpotCount = 0;
        Fr_Enrich();
        return;
    }
    SDL_SetAtomicInt(&frSpotState, 1);
    frSpotThread = SDL_CreateThread(Fr_SpotThread, "amigos", NULL);
    if (!frSpotThread) {
        SDL_SetAtomicInt(&frSpotState, 0);
    }
}

static void Fr_Card(Uint64 id) {
    int fi = Fr_Find(id);
    const steamFriend_t* f;
    const server_t* s;
    const char* slash;
    server_t made;

    if (fi < 0 || !Fr_Addr(frList[fi].connect)) {
        return;
    }
    f = &frList[fi];
    s = Fr_Server(f->connect);
    if (s) {
        Box_Show(s, false);
        return;
    }
    SDL_zero(made);
    SDL_strlcpy(made.name, f->host[0] ? f->host : f->connect, sizeof(made.name));
    SDL_strlcpy(made.map, f->map, sizeof(made.map));
    SDL_strlcpy(made.mode, f->mode, sizeof(made.mode));
    SDL_strlcpy(made.addr, f->connect, sizeof(made.addr));
    made.players = SDL_atoi(f->players);
    slash = SDL_strchr(f->players, '/');
    made.max = slash ? SDL_atoi(slash + 1) : 0;
    Box_Show(&made, true);
}

static bool Fr_CanInvite(void) {
    return (frSample || frState == STEAMF_UP) && frGroupSize[FRG_QL] + frGroupSize[FRG_ONLINE] > 0 && Fr_Addr(boxServer.addr);
}

static bool Box_Invited(Uint64 id) {
    int i;

    for (i = 0; i < boxInvitedCount; i++) {
        if (boxInvited[i] == id) {
            return true;
        }
    }
    return false;
}

static char myMatch[64];
static Uint64 myMatchAt;
static Uint64 frInvited[64];
static int frInvitedCount;

static bool Fr_MatchInvited(Uint64 id) {
    for (int i = 0; i < frInvitedCount; i++) {
        if (frInvited[i] == id) {
            return true;
        }
    }
    return false;
}

static void Match_Poll(void) {
    char path[1200], text[64] = "";
    Uint64 now = SDL_GetTicks();
    size_t got = 0;
    void* data;

    if (myMatchAt && now - myMatchAt < 2000) {
        return;
    }
    myMatchAt = now ? now : 1;
    if (Game_Open()) {
        SDL_snprintf(path, sizeof(path), "%sbaseqz/launcher_match.txt", basePath);
        data = SDL_LoadFile(path, &got);
        if (data) {
            SDL_strlcpy(text, (const char*)data, SDL_min(sizeof(text), got + 1));
            SDL_free(data);
        }
        if (!Fr_Addr(text)) {
            text[0] = '\0';
        }
    }
    if (SDL_strcmp(text, myMatch)) {
        SDL_strlcpy(myMatch, text, sizeof(myMatch));
        frInvitedCount = 0;
        if (text[0]) {
            Rec_Add(text);
            Settings_Save();
        }
    }
}

static void Fr_MatchInvite(Uint64 id) {
    if (!id || !myMatch[0] || Fr_MatchInvited(id) || frInvitedCount >= (int)SDL_arraysize(frInvited)) {
        return;
    }
    if (!frSample) {
        SteamF_Invite(id, myMatch);
    }
    frInvited[frInvitedCount++] = id;
}

static void Fr_InviteSend(Uint64 id) {
    if (!id || Box_Invited(id) || boxInvitedCount >= (int)SDL_arraysize(boxInvited) || !Fr_Addr(boxServer.addr)) {
        return;
    }
    if (!frSample) {
        SteamF_Invite(id, boxServer.addr);
    }
    boxInvited[boxInvitedCount++] = id;
}

static void Fr_InviteFailed(Uint64 id) {
    int i;

    for (i = 0; i < boxInvitedCount; i++) {
        if (boxInvited[i] == id) {
            boxInvited[i] = boxInvited[--boxInvitedCount];
            break;
        }
    }
    for (i = 0; i < frInvitedCount; i++) {
        if (frInvited[i] == id) {
            frInvited[i] = frInvited[--frInvitedCount];
            break;
        }
    }
    Toast(T(TXT_INVITE_FAILED));
}

static const club_t* Club_Of(const steamFriend_t* f) {
    int i;

    if (f->game != STEAMF_GAME_QL) {
        return NULL;
    }
    for (i = 0; i < clubCount; i++) {
        if (clubs[i].id == f->id) {
            return clubs[i].when ? &clubs[i] : NULL;
        }
    }
    return NULL;
}

static int SDLCALL Club_Thread(void* unused) {
    char url[CLUB_ASK * 20 + 64];
    size_t len = SDL_strlcpy(url, SITE "/api/qz/identidad?steamIds=", sizeof(url));
    int i;

    (void)unused;
    for (i = 0; i < clubJobCount; i++) {
        len += (size_t)SDL_snprintf(url + len, sizeof(url) - len, "%s%llu", i ? "," : "", (unsigned long long)clubJob[i]);
    }
    if (!Http_Get(url, clubText, sizeof(clubText))) {
        clubText[0] = '\0';
    }
    SDL_SetAtomicInt(&clubState, 2);
    Wake();
    return 0;
}

static void Club_Poll(void) {
    int state = SDL_GetAtomicInt(&clubState), i, k;
    Uint64 now = SDL_GetTicks();
    char id[24];

    if (state == 1) {
        return;
    }
    if (state == 2) {
        SDL_WaitThread(clubThread, NULL);
        clubThread = NULL;
        for (i = 0; i < clubJobCount; i++) {
            for (k = 0; k < clubCount && clubs[k].id != clubJob[i]; k++) {
            }
            if (k < clubCount) {
                SDL_snprintf(id, sizeof(id), "%llu", (unsigned long long)clubJob[i]);
                Identity_Line(clubText, id, clubs[k].avatar, sizeof(clubs[k].avatar), clubs[k].flag, sizeof(clubs[k].flag));
                clubs[k].when = now;
            }
        }
        SDL_SetAtomicInt(&clubState, 0);
    }
    clubJobCount = 0;
    if (frSample || !(frOpen || frRail || boxOpen)) {
        return;
    }
    for (i = 0; i < frCount && clubJobCount < CLUB_ASK; i++) {
        if (frList[i].game != STEAMF_GAME_QL) {
            continue;
        }
        for (k = 0; k < clubCount && clubs[k].id != frList[i].id; k++) {
        }
        if (k == clubCount && clubCount < CLUB_MAX) {
            SDL_zero(clubs[clubCount]);
            clubs[clubCount++].id = frList[i].id;
        }
        if (k < clubCount && (!clubs[k].when || now - clubs[k].when > CLUB_FRESH)) {
            clubJob[clubJobCount++] = clubs[k].id;
        }
    }
    if (!clubJobCount) {
        return;
    }
    SDL_SetAtomicInt(&clubState, 1);
    clubThread = SDL_CreateThread(Club_Thread, "club", NULL);
    if (!clubThread) {
        SDL_SetAtomicInt(&clubState, 0);
    }
}

static void Club_Pics(void) {
    int i;

    for (i = 0; i < clubCount; i++) {
        Pic_Want("a:", clubs[i].avatar);
        Pic_Want("c:", clubs[i].flag);
    }
}

static void Fr_Face(int index, float x, float y, float size, float radius) {
    const steamFriend_t* f = &frList[index];
    const club_t* club = Club_Of(f);
    char id[24];

    SDL_snprintf(id, sizeof(id), "%llu", (unsigned long long)f->id);
    Face_Draw(f->name, club ? club->avatar : "", id, x, y, size, radius, f->persona == STEAMF_OFF ? 0.55f : 1.0f);
}

static float Fr_Flag(const steamFriend_t* f, float x, float mid) {
    const club_t* club = Club_Of(f);

    return club && club->flag[0] ? Clan_Badge(club->flag, "", x, mid) : 0.0f;
}

static float Fr_PillWidth(int text) {
    return Caps_Width(FONT_SV_HEAD, T(text), 1.0f) + 24.0f;
}

static void Fr_Pill(int index, float x, float y, float top, float bottom, int text, bool live, bool muted) {
    float w = Fr_PillWidth(text);

    Button_Set(index, x, y, w, 20.0f, live && !muted && y >= top && y + 20.0f <= bottom);
    if (muted) {
        Draw_Round(x, y, w, 20.0f, 10.0f, COL_P3);
        Draw_Caps(FONT_SV_HEAD, x + 12.0f, y + 10.0f, COL_W70, T(text), 1.0f);
    } else {
        Draw_Round(x, y, w, 20.0f, 10.0f, Col_Mix(COL_P4, COL_LINE, heat[index]));
        Draw_Caps(FONT_SV_HEAD, x + 12.0f, y + 10.0f, COL_WHITE, T(text), 1.0f);
    }
}

static void Fr_Name(const steamFriend_t* f, float x, float mid, Uint32 rgba, float width) {
    char nick[104];
    float used = Draw_NameFit(FONT_SV_NAME, x, mid, rgba, f->name, 0.5f, width) + 6.0f;

    if (f->nick[0] && width - used > Text_Width(FONT_SV_NAME, "(...)", -1)) {
        SDL_snprintf(nick, sizeof(nick), "(%s)", f->nick);
        Draw_NameFit(FONT_SV_NAME, x + used, mid, COL_W70, nick, 0.5f, width - used);
    }
}

static void Fr_State(const steamFriend_t* f, float x, float mid, Uint32 rgba, float width) {
    char state[200], nick[120];
    float used = 0.0f;

    Fr_StateText(f, state, sizeof(state));
    if (f->nick[0]) {
        float room = width * 0.6f - Text_Width(FONT_SV_OF, "() · ", -1);

        SDL_snprintf(nick, sizeof(nick), "(%s) · ", Text_Fit(FONT_SV_OF, f->nick, room));
        Draw_Text(FONT_SV_OF, x, Text_Mid(FONT_SV_OF, mid), COL_W70, nick, -1);
        used = Text_Width(FONT_SV_OF, nick, -1);
    }
    Draw_Text(FONT_SV_OF, x + used, Text_Mid(FONT_SV_OF, mid), rgba, Text_Fit(FONT_SV_OF, state, width - used), -1);
}

static void Fr_Row(int k, int index, float x, float y, float w, float h, float top, float bottom) {
    const steamFriend_t* f = &frList[index];
    char line[200];
    float clipTop = SDL_max(y, top), clipBottom = SDL_min(y + h, bottom), right = x + w - 10.0f, ax = x + 8.0f;
    float ay = y + (FR_ROW - FR_AVATAR) * 0.5f, hot = SDL_max(heat[BTN_FR_ROW_0 + k], heat[BTN_FR_JOIN_0 + k]), tx, nx, limit;
    bool card = Fr_Addr(f->connect), picked = frPick == f->id;
    bool invite = myMatch[0] && f->persona != STEAMF_OFF && SDL_strcmp(f->connect, myMatch);
    Uint32 color = Fr_Color(f);

    frRowId[k] = f->id;
    Button_Set(BTN_FR_ROW_0 + k, x, clipTop, w, clipBottom - clipTop, frOpen && clipBottom > clipTop + 1.0f);
    if (picked) {
        frPickMid = y + FR_ROW * 0.5f;
        hot = 1.0f;
    }
    if (hot > 0.0f) {
        Draw_Round(x, y, w, h, ROW_R, Col_Alpha(COL_P3, hot));
    }
    Fr_Face(index, ax, ay, FR_AVATAR, 6.0f);
    if (f->persona != STEAMF_OFF) {
        Draw_Round(ax + FR_AVATAR - 8.0f, ay + FR_AVATAR - 8.0f, 12.0f, 12.0f, 6.0f, Col_Mix(COL_P1, COL_P3, hot));
        Draw_Round(ax + FR_AVATAR - 5.5f, ay + FR_AVATAR - 5.5f, 7.0f, 7.0f, 3.5f, Col_Mix(COL_P1, color | 0xFFu, (float)(color & 255) / 255.0f));
    }
    limit = right;
    Button_Set(BTN_FR_INV_0 + k, 0.0f, 0.0f, 0.0f, 0.0f, false);
    if (invite) {
        bool sent = Fr_MatchInvited(f->id);
        int text = sent ? TXT_INVITED : TXT_INVITE;

        hot = SDL_max(hot, heat[BTN_FR_INV_0 + k]);
        limit -= Fr_PillWidth(text);
        Fr_Pill(BTN_FR_INV_0 + k, limit, y + 7.0f, top, bottom, text, frOpen, sent);
        limit -= 8.0f;
    } else if (card && (!myMatch[0] || SDL_strcmp(f->connect, myMatch))) {
        limit -= Fr_PillWidth(TXT_FR_JOIN);
        Fr_Pill(BTN_FR_JOIN_0 + k, limit, y + 7.0f, top, bottom, TXT_FR_JOIN, frOpen, false);
        limit -= 8.0f;
    }
    tx = ax + FR_AVATAR + 12.0f;
    nx = tx + Fr_Flag(f, tx, y + 17.0f);
    Draw_NameFit(FONT_SV_NAME, nx, y + 17.0f, f->persona == STEAMF_OFF ? COL_W70 : COL_WHITE, f->name, 0.5f, limit - nx);
    Fr_State(f, tx, y + 33.0f, color, right - tx);
    if (h > FR_ROW) {
        Fr_Line(f, line, sizeof(line), right - tx);
        Draw_Text(FONT_SV_OF, tx, Text_Mid(FONT_SV_OF, y + 50.0f), COL_W70, line, -1);
    }
}

static void Box_InviteRow(int k, int index, float x, float y, float w) {
    const steamFriend_t* f = &frList[index];
    bool sent = Box_Invited(f->id);
    int text = sent ? TXT_INVITED : TXT_INVITE;
    float ax = x + 6.0f, ay = y + (FR_ROW - FR_AVATAR) * 0.5f, pw = Fr_PillWidth(text), px = x + w - 6.0f - pw;
    float tx = ax + FR_AVATAR + 12.0f, nx;
    Uint32 color = Fr_Color(f);

    Fr_Face(index, ax, ay, FR_AVATAR, 6.0f);
    Draw_Round(ax + FR_AVATAR - 8.0f, ay + FR_AVATAR - 8.0f, 12.0f, 12.0f, 6.0f, COL_P2);
    Draw_Round(ax + FR_AVATAR - 5.5f, ay + FR_AVATAR - 5.5f, 7.0f, 7.0f, 3.5f, Col_Mix(COL_P2, color | 0xFFu, (float)(color & 255) / 255.0f));
    boxInviteId[k] = f->id;
    Fr_Pill(BTN_INV_0 + k, px, y + (FR_ROW - 20.0f) * 0.5f, boxClipTop, boxClipBottom, text, boxOpen, sent);
    nx = tx + Fr_Flag(f, tx, y + 17.0f);
    Draw_NameFit(FONT_SV_NAME, nx, y + 17.0f, COL_WHITE, f->name, 0.5f, px - 8.0f - nx);
    Fr_State(f, tx, y + 33.0f, color, px - 8.0f - tx);
}

static float Box_Invite(float x, float y, float w, bool draw) {
    static const int labels[2] = {TXT_FR_SEC_QL, TXT_FR_SEC_ONLINE};
    float top = y;
    int g, i, k = 0, slot = 0, start = 0;

    for (g = 0; g < 2; g++) {
        int count = 0;

        for (i = start; i < start + frGroupSize[g]; i++) {
            count += SDL_strcmp(frList[frOrder[i]].connect, boxServer.addr) != 0;
        }
        if (count) {
            if (draw) {
                char n[16];

                Draw_Caps(FONT_SV_HEAD, x + 6.0f, y + 12.0f, COL_W70, T(labels[g]), 1.1f);
                SDL_snprintf(n, sizeof(n), "%d", count);
                Draw_Text(FONT_SV_HEAD, x + w - 6.0f - Text_Width(FONT_SV_HEAD, n, -1), Text_Mid(FONT_SV_HEAD, y + 12.0f), COL_W70, n, -1);
            }
            y += 30.0f;
            for (i = start; i < start + frGroupSize[g]; i++) {
                int index = frOrder[i];

                if (!SDL_strcmp(frList[index].connect, boxServer.addr)) {
                    continue;
                }
                if (draw && y + FR_ROW > boxClipTop && y < boxClipBottom && slot < BOX_INVITES) {
                    Box_InviteRow(slot++, index, x, y, w);
                }
                k++;
                y += FR_ROW;
            }
            y += 18.0f;
        }
        start += frGroupSize[g];
    }
    if (!k) {
        if (draw) {
            const char* none = T(TXT_INVITE_NONE);

            Draw_Text(FONT_SMALL, x + (w - Text_Width(FONT_SMALL, none, -1)) * 0.5f, Text_Mid(FONT_SMALL, y + 30.0f), COL_W70, none, -1);
        }
        return 56.0f;
    }
    return y - 18.0f - top;
}

static float Box_Friends(float x, float y, float w, bool draw) {
    char num[16];
    float row = y + 30.0f;
    int i, n = 0;

    for (i = 0; i < frCount && boxServer.addr[0]; i++) {
        int index = frOrder[i];
        float mid = row + BOX_ROW * 0.5f;

        if (SDL_strcmp(frList[index].connect, boxServer.addr)) {
            continue;
        }
        if (draw) {
            float flag = Fr_Flag(&frList[index], x + 38.0f, mid);

            Fr_Face(index, x + 6.0f, mid - 12.0f, 24.0f, 6.0f);
            Fr_Name(&frList[index], x + 38.0f + flag, mid, COL_WHITE, w - 44.0f - flag);
        }
        row += BOX_ROW;
        n++;
    }
    if (!n) {
        return 8.0f;
    }
    if (draw) {
        Draw_Caps(FONT_SV_HEAD, x + 6.0f, y + 12.0f, COL_W70, T(TXT_FR_TITLE), 1.1f);
        SDL_snprintf(num, sizeof(num), "%d", n);
        Draw_Text(FONT_SV_HEAD, x + w - 6.0f - Text_Width(FONT_SV_HEAD, num, -1), Text_Mid(FONT_SV_HEAD, y + 12.0f), COL_W70, num, -1);
    }
    return row - y;
}

static int Fr_Notice(void) {
    if (frSample) {
        return frCount ? -1 : steamMissing ? TXT_FR_STEAM_CLOSED : TXT_FR_NONE;
    }
    if (steamMissing || !steamSignedIn) {
        return TXT_FR_STEAM_CLOSED;
    }
    if (frState == STEAMF_MISSING) {
        return TXT_FR_NO_STEAM;
    }
    if (frState == STEAMF_DOWN) {
        return TXT_FR_STEAM_FAILED;
    }
    if (frState != STEAMF_UP) {
        return TXT_FR_CONNECTING;
    }
    return frCount ? -1 : TXT_FR_NONE;
}

static void Fr_Clip(float x, float y, float w, float h) {
    SDL_Rect clip;

    clip.x = (int)SDL_floorf(x * uiScale);
    clip.y = (int)SDL_floorf(y * uiScale);
    clip.w = (int)SDL_ceilf((x + w) * uiScale) - clip.x;
    clip.h = (int)SDL_ceilf((y + h) * uiScale) - clip.y;
    SDL_SetRenderClipRect(renderer, &clip);
}

static void Friends_Head(float px, float py) {
    char line[48];
    float right = px + FR_W - 50.0f, mid = py + FR_HEAD * 0.5f, bx = px + FR_W - 44.0f, hot = heat[BTN_FR_RAIL];
    Uint32 ink = Col_Mix(COL_W70, COL_WHITE, hot);

    Button_Set(BTN_FR_RAIL, bx, mid - 18.0f, 36.0f, 36.0f, true);
    if (hot > 0.0f) {
        Draw_Round(bx, mid - 18.0f, 36.0f, 36.0f, ITEM_R, Col_Alpha(COL_P3, hot));
    }
    Draw_Spin(&iconSlash, bx + 12.0f, mid - CLOSE_ICON * 0.5f, 0.0f, ink);
    Draw_Spin(&iconSlash, bx + 12.0f, mid - CLOSE_ICON * 0.5f, 90.0f, ink);

    Draw_Caps(FONT_PANEL, px + 20.0f, mid, COL_WHITE, T(TXT_FR_TITLE), TRACK_HEAD);
    if (Fr_Notice() < 0) {
        SDL_snprintf(line, sizeof(line), T(TXT_FR_ONLINE), frOnline);
        Draw_Text(FONT_SV_OF, right - Text_Width(FONT_SV_OF, line, -1), Text_Mid(FONT_SV_OF, mid), COL_W70, line, -1);
    }
}

static void Friends_List(float px, float py) {
    static const int labels[FRG_COUNT] = {TXT_FR_SEC_QL, TXT_FR_SEC_ONLINE, TXT_FR_SEC_OFFLINE};
    float top = py + FR_HEAD, bottom = py + FR_H - 8.0f, x = px + 8.0f, w = FR_W - 16.0f, y;
    int notice = Fr_Notice(), g, i, k = 0, start = 0;

    if (notice >= 0) {
        const char* text = Text_Fit(FONT_SMALL, T(notice), FR_W - 40.0f);
        float mid = py + FR_H * 0.4f;

        Draw_Text(FONT_SMALL, px + (FR_W - Text_Width(FONT_SMALL, text, -1)) * 0.5f, Text_Mid(FONT_SMALL, mid), COL_W70, text, -1);
        if (notice == TXT_FR_STEAM_CLOSED) {
            float bw = Button_Width(T(TXT_FR_OPEN_STEAM));

            Draw_Button(BTN_FR_STEAM, px + (FR_W - bw) * 0.5f, mid + 26.0f, T(TXT_FR_OPEN_STEAM), true, frOpen);
        }
        frListMost = 0.0f;
        return;
    }
    Fr_Clip(px, top, FR_W, bottom - top);
    y = top + 6.0f - frListView;
    for (g = 0; g < FRG_COUNT; g++) {
        int count = frGroupSize[g];
        float sy = y;
        char n[16];

        if (!count) {
            continue;
        }
        if (g == FRG_OFFLINE) {
            float cTop = SDL_max(sy, top), cBottom = SDL_min(sy + FR_SECTION, bottom);

            Button_Set(BTN_FR_FOLD, x, cTop, w, cBottom - cTop, frOpen && cBottom > cTop + 1.0f);
            if (heat[BTN_FR_FOLD] > 0.0f) {
                Draw_Round(x, sy, w, FR_SECTION, ROW_R, Col_Alpha(COL_P3, heat[BTN_FR_FOLD]));
            }
            Draw_Spin(&iconMore, x + w - 8.0f - MORE_ICON, sy + (FR_SECTION - MORE_ICON) * 0.5f, frFold ? 180.0f : 0.0f, COL_DOT);
        }
        Draw_Caps(FONT_SV_HEAD, x + 8.0f, sy + FR_SECTION * 0.5f, COL_W70, T(labels[g]), 1.1f);
        SDL_snprintf(n, sizeof(n), "%d", count);
        Draw_Text(FONT_SV_HEAD, x + 8.0f + Caps_Width(FONT_SV_HEAD, T(labels[g]), 1.1f) + 8.0f, Text_Mid(FONT_SV_HEAD, sy + FR_SECTION * 0.5f), COL_DOT, n,
                  -1);
        y += FR_SECTION;
        if (g != FRG_OFFLINE || !frFold) {
            for (i = start; i < start + count; i++) {
                float h = Fr_HasTail(&frList[frOrder[i]]) ? FR_ROW_GAME : FR_ROW;

                if (y + h > top && y < bottom && k < FR_ROWS) {
                    Fr_Row(k++, frOrder[i], x, y, w, h, top, bottom);
                }
                y += h;
            }
        }
        start += count;
        y += FR_GAP;
    }
    SDL_SetRenderClipRect(renderer, NULL);
    frListMost = SDL_max(0.0f, y + frListView - bottom);
    if (frListMost > 0.0f) {
        float view = bottom - top, thumb = view * view / (view + frListMost);
        float ty = top + (view - thumb) * SDL_clamp(frListView / frListMost, 0.0f, 1.0f);

        Draw_Round(px + FR_W - 6.0f, ty, 3.0f, thumb, 1.5f, COL_P4);
    }
}

static void Fr_Icon(float x, float mid, Uint32 rgba) {
    Draw_Round(x + 5.0f, mid - 9.0f, 8.0f, 8.0f, 4.0f, rgba);
    Draw_Round(x + 1.0f, mid + 1.0f, 16.0f, 8.0f, 4.0f, rgba);
}

static void Rail_Tip(int index, float y, const char* name, const char* line) {
    float hot = heat[index], w = SDL_min(SDL_max(Name_Width(FONT_SV_NAME, name, 0.5f, 220.0f), Text_Width(FONT_SV_OF, line, -1)), 220.0f) + 28.0f;
    float x = COL_LEFT + COL_WIDE - FR_RAIL - 10.0f - w, keep = slideFade;

    if (hot <= 0.0f || frPick) {
        return;
    }
    slideFade *= hot;
    Draw_Round(x, y - 4.0f, w, FR_RAIL + 8.0f, ROW_R, Col_Alpha(COL_P1, 0.95f));
    Draw_NameFit(FONT_SV_NAME, x + 14.0f, y + FR_RAIL * 0.5f - 8.0f, COL_WHITE, name, 0.5f, w - 28.0f);
    Draw_Text(FONT_SV_OF, x + 14.0f, Text_Mid(FONT_SV_OF, y + FR_RAIL * 0.5f + 9.0f), COL_W70, Text_Fit(FONT_SV_OF, line, w - 28.0f), -1);
    slideFade = keep;
}

static void Rail_Friend(int k, int index, float x, float y) {
    const steamFriend_t* f = &frList[index];
    char line[200];
    float hot = heat[BTN_FR_ROW_0 + k];

    frRowId[k] = f->id;
    Button_Set(BTN_FR_ROW_0 + k, x - 6.0f, y - 4.0f, FR_RAIL + 12.0f, FR_RAIL + 8.0f, true);
    if (f->id == frPick) {
        frPickMid = y + FR_RAIL * 0.5f;
        hot = 1.0f;
    }
    Fr_Face(index, x, y, FR_RAIL, 10.0f);
    if (hot > 0.0f) {
        Draw_RoundLine(x, y, FR_RAIL, FR_RAIL, 10.0f, Col_Alpha(COL_WHITE, hot));
    }
    Draw_Round(x + FR_RAIL - 9.0f, y + FR_RAIL - 9.0f, 13.0f, 13.0f, 6.5f, COL_PAGE);
    Draw_Round(x + FR_RAIL - 6.5f, y + FR_RAIL - 6.5f, 8.0f, 8.0f, 4.0f, Fr_Color(f) | 0xFFu);
    Fr_StateText(f, line, sizeof(line));
    Rail_Tip(BTN_FR_ROW_0 + k, y, f->name, line);
}

static void Friends_Rail(void) {
    float x = COL_LEFT + COL_WIDE - FR_RAIL, y = FR_Y;
    int i, most = SDL_min(frOnline, (int)((FR_H - FR_RAIL) / (FR_RAIL + 8.0f))), shown = frOnline > most ? most - 1 : most;
    char line[48];

    Button_Set(BTN_FR_RAIL, x - 6.0f, y - 6.0f, FR_RAIL + 12.0f, FR_RAIL + 10.0f, true);
    Draw_Round(x, y, FR_RAIL, FR_RAIL, 10.0f, Col_Alpha(COL_WHITE, 0.13f + 0.12f * heat[BTN_FR_RAIL]));
    Fr_Icon(x + 9.0f, y + FR_RAIL * 0.5f, COL_WHITE);
    if (Fr_Notice() >= 0) {
        Rail_Tip(BTN_FR_RAIL, y, T(TXT_FR_TITLE), T(Fr_Notice()));
        return;
    }
    SDL_snprintf(line, sizeof(line), T(TXT_FR_ONLINE), frOnline);
    Rail_Tip(BTN_FR_RAIL, y, T(TXT_FR_TITLE), line);
    for (i = 0; i < shown; i++) {
        y += FR_RAIL + 8.0f;
        Rail_Friend(i, frOrder[i], x, y);
    }
    if (shown < frOnline) {
        y += FR_RAIL + 8.0f;
        SDL_snprintf(line, sizeof(line), "+%d", frOnline - shown);
        Button_Set(BTN_FR_FOLD, x - 6.0f, y - 4.0f, FR_RAIL + 12.0f, FR_RAIL + 8.0f, true);
        Draw_Round(x, y, FR_RAIL, FR_RAIL, 10.0f, Col_Mix(Col_Alpha(COL_PAGE, 0.80f), COL_P4, heat[BTN_FR_FOLD]));
        Draw_Text(FONT_SV_COUNT, x + (FR_RAIL - Text_Width(FONT_SV_COUNT, line, -1)) * 0.5f, Text_Mid(FONT_SV_COUNT, y + FR_RAIL * 0.5f), COL_WHITE, line, -1);
    }
}

static bool Friends_Card(float x, float y) {
    return frPick && !boxOpen && x >= frCardX && x < frCardX + FR_CARD_W && y >= frCardY && y < frCardY + frCardH;
}

static bool Fr_Can(const steamFriend_t* f, int act) {
    bool away = SDL_strcmp(f->connect, myMatch) != 0;

    switch (act) {
        case FRA_JOIN:
        case FRA_SEE:
            return away && Fr_Addr(f->connect);
        case FRA_INVITE:
            return away && myMatch[0] && f->persona != STEAMF_OFF;
        default:
            return true;
    }
}

static void Card_Row(const steamFriend_t* f, int act, float y) {
    static const int labels[FRA_COUNT] = {TXT_FR_JOIN, TXT_SEE_SERVER, TXT_INVITE, TXT_FR_PROFILE, TXT_FR_STEAM_PAGE, TXT_FR_CHAT};
    int index = BTN_FR_ACT_0 + act;
    bool sent = act == FRA_INVITE && Fr_MatchInvited(f->id), main = act == FRA_JOIN;
    const char* text = T(sent ? TXT_INVITED : labels[act]);
    float x = frCardX + MENU_PAD, w = FR_CARD_W - MENU_PAD * 2.0f, mid = y + FR_CARD_ROW * 0.5f, hot = heat[index];

    Button_Set(index, x, y, w, FR_CARD_ROW, frPick != 0 && !sent);
    if (main) {
        Draw_Round(x + 4.0f, y + 1.0f, w - 8.0f, FR_CARD_ROW - 4.0f, PILL, Col_Mix(COL_W85, COL_WHITE, hot));
        Draw_Caps(FONT_BOXBTN, x + (w - Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON)) * 0.5f, mid - 1.0f, COL_INK, text, TRACK_BUTTON);
        return;
    }
    if (hot > 0.0f) {
        Draw_Round(x, y, w, FR_CARD_ROW, ITEM_R, Col_Alpha(COL_P3, hot));
    }
    Draw_Text(FONT_TEXT, x + 12.0f, Text_Mid(FONT_TEXT, mid), sent ? COL_W70 : Col_Mix(COL_W85, COL_WHITE, hot), text, -1);
}

static void Friends_CardDraw(void) {
    static Uint64 shown;
    const steamFriend_t* f;
    char line[200];
    float keep = slideFade, y, head = FR_CARD_HEAD, tx, room;
    int index, act;

    shown = frPick ? frPick : shown;
    index = frPickHeat > 0.0f ? Fr_Find(shown) : -1;
    if (index < 0) {
        return;
    }
    f = &frList[index];
    head += Fr_HasTail(f) ? 18.0f : 0.0f;
    frCardH = head + MENU_PAD * 2.0f;
    for (act = 0; act < FRA_COUNT; act++) {
        frCardH += Fr_Can(f, act) ? FR_CARD_ROW : 0.0f;
    }
    frCardX = (frOpen ? FR_X : COL_LEFT + COL_WIDE - FR_RAIL) - 12.0f - FR_CARD_W;
    frCardY = SDL_clamp(frPickMid - FR_CARD_HEAD * 0.5f, FR_Y, SDL_max(FR_Y, FR_Y + FR_H - frCardH));
    slideFade *= frPickHeat;
    Button_Set(BTN_FR_CARD, frCardX, frCardY, FR_CARD_W, frCardH, frPick != 0);
    Menu_Sheet(frCardX, frCardY, FR_CARD_W, frCardH, 1.0f);
    Fr_Face(index, frCardX + 16.0f, frCardY + 14.0f, 40.0f, 10.0f);
    tx = frCardX + 68.0f;
    room = FR_CARD_W - 84.0f;
    Draw_NameFit(FONT_SV_COUNT, tx, frCardY + 25.0f, COL_WHITE, f->name, 0.5f, room);
    Fr_State(f, tx, frCardY + 44.0f, Fr_Color(f) | 0xFFu, room);
    if (Fr_HasTail(f)) {
        Fr_Line(f, line, sizeof(line), room);
        Draw_Text(FONT_SV_OF, tx, Text_Mid(FONT_SV_OF, frCardY + 62.0f), COL_W70, line, -1);
    }
    y = frCardY + head + MENU_PAD;
    for (act = 0; act < FRA_COUNT; act++) {
        if (Fr_Can(f, act)) {
            Card_Row(f, act, y);
            y += FR_CARD_ROW;
        }
    }
    slideFade = keep;
}

static void Fr_Act(int act) {
    char text[96];

    switch (act) {
        case FRA_JOIN:
            Fr_Join(frLast);
            break;
        case FRA_SEE:
            Fr_Card(frLast);
            break;
        case FRA_INVITE:
            Fr_MatchInvite(frLast);
            frPick = frLast;
            break;
        case FRA_CLUB:
            SDL_snprintf(text, sizeof(text), "%" SDL_PRIu64, frLast);
            Hub_Open(HUB_PROFILE, text);
            break;
        default:
            SDL_snprintf(text, sizeof(text), act == FRA_CHAT ? "steam://friends/message/%" SDL_PRIu64 : "steam://url/SteamIDPage/%" SDL_PRIu64, frLast);
            SDL_OpenURL(text);
            break;
    }
}

static void Friends_Draw(void) {
    float px = FR_X, py = FR_Y, keep = slideFade;

    if (!frOpen && !frRail) {
        return;
    }
    slideFade = (hubFonts ? SDL_clamp(1.0f - hubHeat / 0.4f, 0.0f, 1.0f) : 1.0f) * Menu_Clear();
    if (frRail) {
        Friends_Rail();
        Friends_CardDraw();
        slideFade = keep;
        return;
    }
    Button_Set(BTN_FR_PANEL, FR_X, FR_Y, FR_W, FR_H, true);
    Draw_Round(px, py, FR_W, FR_H, PANEL_R, Col_Alpha(COL_P1, 0.93f));
    Draw_RoundLine(px, py, FR_W, FR_H, PANEL_R, COL_RING);
    Draw_Snow(1, px, py, FR_W, 4.1f);
    Friends_Head(px, py);
    Friends_List(px, py);
    Friends_CardDraw();
    slideFade = keep;
}

static void Fr_TakeAvatar(steamAvatar_t* a) {
    frAvatar_t* av = a->slot < 0 ? Fr_Avatar(a->id) : &steamFaces[a->slot];
    bool big = a->w > 100;

    if (a->slot >= 0 && (av->id != a->id || av->big != big)) {
        av->heat = 0.0f;
        av->id = a->id;
        av->big = big;
    }

    if (!av && frAvatarCount < STEAMF_MAX) {
        av = &frAvatars[frAvatarCount++];
        SDL_zerop(av);
        av->id = a->id;
    }
    if (av) {
        if (av->img.tex) {
            SDL_DestroyTexture(av->img.tex);
            av->img.tex = NULL;
        }
        Image_Make(&av->img, a->rgba, a->w, a->h, big ? 104.0f : FR_AVATAR);
    }
    SDL_free(a->rgba);
}

static void Friends_Poll(void) {
    steamAvatar_t a;
    bool can = gameFound && !install.active && setup.step == STEP_NONE, ok, side;
    char addr[64];
    Uint64 to;
    int version;

    side = can && (hubHeat <= 0.4f || !hubFonts);
    frOpen = side && frWide;
    frRail = side && !frWide;
    Match_Poll();
    if (frSample) {
        return;
    }
    SteamF_Want(can && !steamMissing && steamSignedIn && (frForce || !(SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN)));
    frState = SteamF_State();
    version = SteamF_Version();
    if (version != frVersion) {
        frVersion = version;
        Fr_Refresh();
    }
    while (SteamF_PopAvatar(&a)) {
        Fr_TakeAvatar(&a);
    }
    while (SteamF_PopJoin(addr, sizeof(addr))) {
        if (can && Fr_Addr(addr) && Join_Ready()) {
            SDL_strlcpy(joinNow, addr, sizeof(joinNow));
        }
    }
    while (SteamF_PopInvite(&to, &ok)) {
        if (!ok) {
            Fr_InviteFailed(to);
        }
    }
    Fr_SpotPoll();
    Club_Poll();
}

static void Friends_Press(int index) {
    if (index >= BTN_FR_ACT_0 && index < BTN_FR_CARD) {
        Fr_Act(index - BTN_FR_ACT_0);
    } else if (index == BTN_FR_CARD) {
        frPick = frLast;
    } else if (index == BTN_FR_RAIL || (index == BTN_FR_FOLD && frRail)) {
        frWide = !frWide;
        Settings_Save();
    } else if (index == BTN_FR_FOLD) {
        frFold = !frFold;
    } else if (index == BTN_FR_STEAM) {
        SDL_OpenURL("steam://open/main");
        steamChecked = 0;
    } else if (index >= BTN_FR_JOIN_0 && index < BTN_FR_ROW_0) {
        Fr_Join(frRowId[index - BTN_FR_JOIN_0]);
    } else if (index >= BTN_FR_ROW_0 && index < BTN_FR_INV_0) {
        frPick = frLast == frRowId[index - BTN_FR_ROW_0] ? 0 : frRowId[index - BTN_FR_ROW_0];
    } else if (index >= BTN_FR_INV_0 && index < BTN_FR_PANEL) {
        Fr_MatchInvite(frRowId[index - BTN_FR_INV_0]);
    }
}

static bool Friends_Wheel(float x, float y, float amount) {
    if (!Friends_Over(x, y)) {
        return false;
    }
    frPick = 0;
    frListGoal = Scroll_Edge(frListGoal - amount * 60.0f, frListMost, &frListPull);
    return true;
}

static bool Friends_Key(SDL_Keycode key) {
    float page = FR_H - 160.0f, mx = 0.0f, my = 0.0f;

    SDL_GetMouseState(&mx, &my);
    if (!frOpen || boxOpen || !Friends_Over(mx / uiScale, my / uiScale)) {
        return false;
    }
    if (key == SDLK_UP || key == SDLK_DOWN) {
        frListGoal = Scroll_Edge(frListGoal + (key == SDLK_DOWN ? FR_ROW : -FR_ROW), frListMost, &frListPull);
    } else if (key == SDLK_PAGEUP || key == SDLK_PAGEDOWN) {
        frListGoal = Scroll_Edge(frListGoal + (key == SDLK_PAGEDOWN ? page : -page), frListMost, &frListPull);
    } else if (key == SDLK_HOME || key == SDLK_END) {
        frListGoal = key == SDLK_HOME ? 0.0f : frListMost;
    } else {
        return false;
    }
    return true;
}

static void Friends_Shutdown(void) {
    if (frSpotThread) {
        SDL_DetachThread(frSpotThread);
        frSpotThread = NULL;
    }
    if (clubThread) {
        SDL_DetachThread(clubThread);
        clubThread = NULL;
    }
    SteamF_Shutdown();
}

#ifdef LAUNCHER_SHOT
static void Friends_Report(void) {
    int i, ql = 0, qz = 0, joinable = 0, spotted = 0, faces = 0;

    for (i = 0; i < frCount; i++) {
        ql += frList[i].game == STEAMF_GAME_QL;
        qz += frList[i].state[0] != '\0';
        joinable += Fr_Addr(frList[i].connect);
        spotted += frSpotted[i];
    }
    for (i = 0; i < frAvatarCount; i++) {
        faces += frAvatars[i].img.tex != NULL;
    }
    SDL_Log("amigos: estado %d, steam abierto %d, sesion %d, total %d, en linea %d, en QL %d, con estado %d, para unirse %d, hallados en servidores %d, "
            "avatares %d",
            frState, !steamMissing, steamSignedIn, frCount, frOnline, ql, qz, joinable, spotted, faces);
}

static void Friends_Sample(const char* mode) {
    static const struct {
        const char* name;
        int persona, game;
        const char* state;
        const char* factory;
        const char* map;
        const char* host;
        const char* players;
        const char* connect;
        int minutes;
    } sample[] = {
        {"Kestrel", STEAMF_ONLINE, STEAMF_GAME_QL, "match", "Clan Arena", "campgrounds", "Quake Club CA #1", "8/16", "203.0.113.10:27960", 12},
        {"nyx", STEAMF_ONLINE, STEAMF_GAME_QL, "match", "Duel", "bloodrun", "Quake Club Duel", "2/2", "203.0.113.11:27961", 3},
        {"Sable", STEAMF_ONLINE, STEAMF_GAME_QL, "match", "", "", "", "", "", 0},
        {"Marrow", STEAMF_ONLINE, STEAMF_GAME_QL, "connecting", "", "", "", "", "", 0},
        {"tundra", STEAMF_ONLINE, STEAMF_GAME_QL, "demo", "Clan Arena", "toxicity", "", "", "", 0},
        {"Halcyon", STEAMF_ONLINE, STEAMF_GAME_QL, "menu", "", "", "", "", "", 0},
        {"Ondina", STEAMF_ONLINE, STEAMF_GAME_QL, "launcher", "", "", "", "", "", 0},
        {"pixelwolf", STEAMF_ONLINE, STEAMF_GAME_OTHER, "", "", "", "", "", "", 0},
        {"Rook", STEAMF_ONLINE, STEAMF_GAME_NONE, "", "", "", "", "", "", 0},
        {"zeta", STEAMF_ONLINE, STEAMF_GAME_NONE, "", "", "", "", "", "", 0},
        {"Brisa", STEAMF_AWAY, STEAMF_GAME_NONE, "", "", "", "", "", "", 0},
        {"Copper", STEAMF_BUSY, STEAMF_GAME_NONE, "", "", "", "", "", "", 0},
        {"Lumen", STEAMF_OFF, STEAMF_GAME_NONE, "", "", "", "", "", "", 0},
        {"Vesper", STEAMF_OFF, STEAMF_GAME_NONE, "", "", "", "", "", "", 0},
        {"Orca", STEAMF_OFF, STEAMF_GAME_NONE, "", "", "", "", "", "", 0},
    };
    Sint64 now = Fr_Now();
    int i, n = SDL_strcmp(mode, "vacio") ? (int)SDL_arraysize(sample) : 0;

    frSample = true;
    frState = STEAMF_UP;
    frOpen = true;
    frFold = SDL_strcmp(mode, "todos") != 0;
    for (i = 0; i < n; i++) {
        steamFriend_t* f = &frList[i];

        SDL_zerop(f);
        f->id = FR_SAMPLE_ID + (Uint64)i;
        f->persona = sample[i].persona;
        f->game = sample[i].game;
        f->since = sample[i].minutes ? now - (Sint64)sample[i].minutes * 60 : 0;
        SDL_strlcpy(f->name, sample[i].name, sizeof(f->name));
        SDL_strlcpy(f->state, sample[i].state, sizeof(f->state));
        SDL_strlcpy(f->mode, sample[i].factory, sizeof(f->mode));
        SDL_strlcpy(f->map, sample[i].map, sizeof(f->map));
        SDL_strlcpy(f->host, sample[i].host, sizeof(f->host));
        SDL_strlcpy(f->players, sample[i].players, sizeof(f->players));
        SDL_strlcpy(f->connect, sample[i].connect, sizeof(f->connect));
    }
    frCount = n;
    for (i = 0; i < n; i++) {
        steamAvatar_t a;
        Uint32 c = 0x4A5A6AFFu + (Uint32)i * 0x0B130700u;
        int p;

        if (i % 4 == 3 || SDL_getenv("LAUNCHER_CARA") || !(a.rgba = SDL_malloc(64 * 64 * 4))) {
            continue;
        }
        a.id = frList[i].id;
        a.slot = -1;
        a.w = a.h = 64;
        for (p = 0; p < 64 * 64; p++) {
            int px = p % 64 - 32, py = p / 64;
            bool body = px * px + (py - 26) * (py - 26) < 15 * 15 || (py > 44 && px * px < (py - 30) * (py - 30));

            a.rgba[p * 4 + 0] = body ? (unsigned char)(c >> 24) : 28;
            a.rgba[p * 4 + 1] = body ? (unsigned char)(c >> 16) : 28;
            a.rgba[p * 4 + 2] = body ? (unsigned char)(c >> 8) : 28;
            a.rgba[p * 4 + 3] = 255;
        }
        Fr_TakeAvatar(&a);
    }
    if (n) {
        frSpots[0].id = FR_SAMPLE_ID + 2;
        SDL_strlcpy(frSpots[0].addr, "203.0.113.10:27960", sizeof(frSpots[0].addr));
        frSpotCount = 1;
    }
    Fr_Sort();
    Fr_Enrich();
    if (!SDL_strncmp(mode, "ficha", 5)) {
        frPick = FR_SAMPLE_ID + (Uint64)SDL_atoi(mode + 5);
    }
    if (!SDL_strcmp(mode, "tarjeta") || !SDL_strcmp(mode, "invitar") || !SDL_strcmp(mode, "afuera")) {
        frCardWant = FR_SAMPLE_ID + (mode[0] == 'a' ? 1 : 0);
        frCardInvite = mode[0] == 'i';
    }
}

#endif
