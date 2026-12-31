static bool Hub_HasRows(int v) {
    return v == HUB_SERVERS || v == HUB_DEMOS;
}

static void Hub_Tight(float x, float mid, float w) {
    float hot = hubLive ? heat[BTN_HUB_TIGHT] : 0.0f, step = rowsTight ? 4.0f : 6.0f;
    Uint32 ink = Col_Mix(COL_W70, COL_WHITE, rowsTight ? 1.0f : hot);
    int i, lines = rowsTight ? 4 : 3;

    Button_Set(BTN_HUB_TIGHT, x, mid - w * 0.5f, w, w, hubLive);
    if (hot > 0.0f) {
        Draw_Round(x, mid - w * 0.5f, w, w, ITEM_R, Col_Alpha(COL_HUSH, hot));
    }
    for (i = 0; i < lines; i++) {
        Draw_Rect(x + (w - 14.0f) * 0.5f, mid - 7.0f + step * (float)i, 14.0f, 2.0f, ink);
    }
}

static void Draw_Tip(const char* text, float right, float y, float open) {
    float w = Text_Width(FONT_BODY, text, -1) + 28.0f, keep = slideFade;

    if (open <= 0.0f) {
        return;
    }
    slideFade *= open;
    Draw_Round(right - w, y, w, 34.0f, ITEM_R, COL_P1);
    Draw_RoundLine(right - w, y, w, 34.0f, ITEM_R, COL_LINE);
    Draw_Text(FONT_BODY, right - w + 14.0f, Text_Mid(FONT_BODY, y + 17.0f), COL_W85, text, -1);
    slideFade = keep;
}

static void Hub_Head(int v, float shown) {
    static const int names[HUB_VIEWS] = {TXT_HUB_PROFILE, TXT_HUB_GAMES_OF, TXT_HUB_RANKING, TXT_HUB_SERVERS, TXT_HUB_MATCHES, TXT_DEMOS, TXT_NAV_CLANS, TXT_NAV_CLANS, TXT_CMD_TITLE, TXT_WHATS_NEW};
    float x = HUB_IN, mid = HUB_Y + HEAD_H * 0.5f, w = 36.0f, room = HUB_CW - w * (Hub_HasRows(v) ? 2.0f : 1.0f) - 24.0f, tw, base = slideFade, bx = HUB_X + HUB_W - 14.0f - w, hot;
    bool who = Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY;
    const char* owner = v == HUB_DEMOS ? Demo_Owner() : NULL;
    const char* title = v == HUB_MATCHES && !who ? T(TXT_HUB_MATCHES)
                        : owner                  ? T(TXT_DEMOS_OF)
                        : v == HUB_CLAN && Slot_Ready(&slotClan) && hubClan.status == PRO_READY ? hubClan.name
                        : v != HUB_MATCH         ? T(names[v])
                        : Slot_Ready(&slotMatch) && hubMatch.status == PRO_READY ? hubMatch.title
                                                                                  : T(TXT_HUB_MATCHES);
    const char* fit;
    char news[96];

    if (v == HUB_NEWS) {
        SDL_snprintf(news, sizeof(news), T(TXT_WHATS_NEW), Version_Shown(latestVersion));
        title = news;
    }
    slideFade = base * shown;
    textTrack = TRACK_HEAD;
    fit = Text_Fit(FONT_PANEL, Text_Upper(title), room);
    tw = Text_Width(FONT_PANEL, fit, -1);
    Draw_Text(FONT_PANEL, x, Text_Mid(FONT_PANEL, mid), COL_WHITE, fit, -1);
    textTrack = 0.0f;
    if ((v == HUB_MATCHES && who) || owner) {
        Draw_NameFit(FONT_PANEL, x + tw + 6.0f, mid, COL_WHITE, owner ? owner : hubPlayer.raw, TRACK_HEAD, room - tw - 6.0f);
    }
    if (Hub_HasRows(v)) {
        Hub_Tight(bx - w, mid, w);
    }
    slideFade = base;
    Button_Set(BTN_HUB_CLOSE, bx, mid - w * 0.5f, w, w, hubLive);
    hot = hubLive ? heat[BTN_HUB_CLOSE] : 0.0f;
    if (hot > 0.0f) {
        Draw_Round(bx, mid - w * 0.5f, w, w, ITEM_R, Col_Alpha(COL_HUSH, hot));
    }
    Draw_Spin(&iconSlash, bx + (w - CLOSE_ICON) * 0.5f, mid - CLOSE_ICON * 0.5f, 0.0f, Col_Mix(COL_W70, COL_WHITE, hot));
    Draw_Spin(&iconSlash, bx + (w - CLOSE_ICON) * 0.5f, mid - CLOSE_ICON * 0.5f, 90.0f, Col_Mix(COL_W70, COL_WHITE, hot));
}

static bool Hub_IsClub(int v) {
    switch (v) {
        case HUB_PROFILE:
            return Club_On() && !(Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_MISSING);
        case HUB_MATCHES:
        case HUB_MATCH:
        case HUB_RANKING:
        case HUB_CLANS:
        case HUB_CLAN:
            return true;
        case HUB_DEMOS:
            return Club_On();
        default:
            return false;
    }
}

static void Hub_Dress(int v) {
    hubClub = Hub_IsClub(v);
    Hub_Tone(v == HUB_PROFILE && hubClub && Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY ? hubPlayer.hue : -1);
    if (tone.p1 != hubHueBody) {
        hubWasBody = Col_Mix(hubWasBody, hubHueBody, hubHue);
        hubWasStrip = Col_Mix(hubWasStrip, hubHueStrip, hubHue);
        hubHueBody = tone.p1;
        hubHueStrip = tone.p2;
        hubHue = hubHeat < 0.5f ? 1.0f : 0.0f;
    }
}

static void Hub_Draw(void) {
    float k = hubHeat, e, rise, top, bottom, end, y, content = 0.0f, shown;
    int v = hubShown >= 0 ? hubShown : Hub_View();
    bool leaving = v != Hub_View();
    SDL_Rect clip;

    hubHitCount = 0;
    hubLive = false;
    if (k <= 0.4f || !hubFonts) {
        return;
    }
    e = (k - 0.4f) / 0.6f;
    e = 1.0f - (1.0f - e) * (1.0f - e) * (1.0f - e) * (1.0f - e);
    rise = (1.0f - e) * (PANEL_Y - HUB_Y);
    end = PANEL_END - rise;
    hubLive = k >= 1.0f && hubOpen && !boxOpen && !Menus_Open() && !leaving;
    shown = 1.0f - (1.0f - hubSwap) * (1.0f - hubSwap);
    View_Shift(rise);
    Hub_Dress(v);
    Draw_Sheet(HUB_X, HUB_Y, HUB_W, end - HUB_Y, Col_Mix(COL_P1, Col_Mix(hubWasBody, hubHueBody, hubHue), e));
    Draw_Strip(HUB_X, HUB_Y, HUB_W, Col_Mix(COL_P2, Col_Mix(hubWasStrip, hubHueStrip, hubHue), e));
    Draw_Snow(0, HUB_X, HUB_Y, HUB_W, 1.3f);
    Button_Set(BTN_HUB, HUB_X, HUB_Y, HUB_W, end - HUB_Y, hubLive);
    hubClipTop = 0.0f;
    hubClipBottom = UI_H;
    slideFade = e;
    Hub_Head(v, shown);
    slideFade = e * shown;
    top = HUB_BODY + 2.0f;
    bottom = end - 2.0f;
    clip.x = (int)(HUB_X * uiScale);
    clip.y = (int)(top * uiScale);
    clip.w = (int)(HUB_W * uiScale);
    clip.h = (int)((bottom - top) * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    hubClipTop = top;
    hubClipBottom = bottom;
    y = top + 24.0f - hubView[v];
    switch (v) {
        case HUB_PROFILE:
            content = Hub_ProfileView(y) - y;
            break;
        case HUB_MATCHES:
            content = Hub_GamesView(y) - y;
            break;
        case HUB_RANKING:
            content = Hub_RankView(y) - y;
            break;
        case HUB_SERVERS:
            content = Hub_ServersView(y) - y;
            break;
        case HUB_DEMOS:
            content = Hub_DemosView(y) - y;
            break;
        case HUB_CLANS:
            content = Hub_ClansView(y) - y;
            break;
        case HUB_CLAN:
            content = Hub_ClanView(y) - y;
            break;
        case HUB_COMMANDS:
            content = Hub_CommandsView(y) - y;
            break;
        case HUB_NEWS:
            content = Draw_Notes(HUB_IN, y, HUB_CW) - y;
            break;
        default:
            content = Hub_MatchView(y) - y;
            break;
    }
    SDL_SetRenderClipRect(renderer, NULL);
    hubClipTop = 0.0f;
    hubClipBottom = UI_H;
    hubMost[v] = SDL_max(0.0f, content + 48.0f - (PANEL_END - 2.0f - top));
    hubBarView = -1;
    if (hubMost[v] > 0.0f) {
        float track = bottom - top - 16.0f, thumb = SDL_max(40.0f, track * track / (track + hubMost[v]));

        hubBarView = v;
        hubBarTop = top + 8.0f;
        hubBarTrack = track;
        hubBarThumb = thumb;
        Draw_Round(HUB_X + HUB_W - 10.0f, hubBarTop + (track - thumb) * SDL_clamp(hubView[v] / hubMost[v], 0.0f, 1.0f), 3.0f, thumb, 1.5f,
                   hubDrag ? COL_W70 : COL_DOT);
    }
    if (hubLive && Hub_HasRows(v)) {
        Draw_Tip(T(TXT_ROWS_TIGHT), HUB_X + HUB_W - 14.0f, HUB_BODY + 6.0f, SDL_clamp((heat[BTN_HUB_TIGHT] - 0.5f) * 2.0f, 0.0f, 1.0f));
    }
    slideFade = 1.0f;
    View_Shift(0.0f);
}

static void Rank_Pics(int start) {
    int i;

    for (i = 0; hubRank.status == PRO_READY && i < 8; i++) {
        Pic_Want("i:", hubTierImage[i]);
    }
    for (i = start; hubRank.status == PRO_READY && i < SDL_min(hubRank.count, start + 20); i++) {
        const hubRank_t* r = &hubRank.rows[i];

        Pic_Want("a:", r->avatar);
        Pic_Want("f:", r->country);
        Pic_Want("c:", r->clan ? (r->clanPic[0] ? r->clanPic : CLAN_DEFAULT) : "");
        Pic_Want("R:", r->banner);
    }
}

static void Hub_Pics(void) {
    int i;

    if (!hubOpen) {
        Rank_Pics(0);
        return;
    }
    if (Hub_View() == HUB_PROFILE && Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY) {
        const hubPlayer_t* pl = &hubPlayer;

        Pic_Want("A:", pl->avatar);
        Pic_Want("f:", pl->country);
        Pic_Want("c:", pl->clan ? (pl->flag[0] ? pl->flag : CLAN_DEFAULT) : "");
        Pic_Want("B:", pl->banner);
        for (i = 0; i < pl->badges; i++) {
            Pic_Want("t:", pl->badge[i]);
        }
        if (Slot_Ready(&slotStats) && hubStats.status == PRO_READY) {
            const hubStats_t* st = &hubStats;
            int elo = hubSeason < HUB_SEASONS - 1 ? st->elo : pl->rates.rating[hubMode];

            Pic_Want("i:", hubTierImage[Tier_Of(elo)]);
            for (i = 0; i < st->weaponCount; i++) {
                Pic_Want("i:", hubWeaponIcon[st->weaponOrder[i]]);
            }
            for (i = 0; i < st->medalCount; i++) {
                Pic_Want("i:", hubMedalIcon[st->medalOrder[i]]);
            }
        }
    }
    if (Hub_View() == HUB_RANKING && Slot_Ready(&slotRank)) {
        Rank_Pics(SDL_max(0, (int)((hubView[HUB_RANKING] - 200.0f) / RANK_ROW)));
    }
    if (Hub_View() == HUB_DEMOS || Hub_View() == HUB_PROFILE) {
        const slot_t* s = Hub_View() == HUB_DEMOS ? &slotDemos : &slotProDemos;
        const hubDemos_t* ds = Hub_View() == HUB_DEMOS ? &hubDemos : &hubProDemos;
        int start = Hub_View() == HUB_DEMOS ? demoFirst : 0;
        int stop = SDL_min(ds->count, Hub_View() == HUB_DEMOS ? demoLast + 1 : HUB_DEMO_MINI);

        for (i = start; Slot_Ready(s) && ds->status == PRO_READY && i < stop; i++) {
            const hubDemo_t* d = &ds->demos[i];

            Pic_Want("a:", d->avatar);
            Pic_Want("f:", d->country);
            Pic_Want("c:", d->clan ? (d->clanPic[0] ? d->clanPic : CLAN_DEFAULT) : "");
        }
    }
    if (Hub_View() == HUB_MATCH && Slot_Ready(&slotMatch) && hubMatch.status == PRO_READY) {
        for (i = 0; i < hubMatch.count; i++) {
            const hubMan_t* man = &hubMatch.men[i];

            Pic_Want("a:", man->avatar);
            Pic_Want("f:", man->country);
            Pic_Want("c:", man->clan ? (man->clanPic[0] ? man->clanPic : CLAN_DEFAULT) : "");
        }
        for (i = 0; i < 16; i++) {
            Pic_Want("i:", hubMedalIcon[i]);
        }
    }
    if (Hub_View() == HUB_CLANS && Slot_Ready(&slotClans) && hubClans.status == PRO_READY) {
        int start = SDL_max(0, (int)((hubView[HUB_CLANS] - 200.0f) / CLAN_ROW));

        Pic_Want("c:", CLAN_DEFAULT_URL);
        for (i = 0; i < 8; i++) {
            Pic_Want("i:", hubTierImage[i]);
        }
        for (i = start; i < SDL_min(hubClans.count, start + 30); i++) {
            Pic_Want("c:", hubClans.clans[i].avatar);
            Pic_Want("f:", hubClans.clans[i].country);
        }
    }
    if (Hub_View() == HUB_CLAN && Slot_Ready(&slotClan) && hubClan.status == PRO_READY) {
        const char* shield = hubClan.avatar[0] ? hubClan.avatar : CLAN_DEFAULT_URL;
        int j;

        Pic_Want("R:", shield);
        Pic_Want("c:", shield);
        Pic_Want(hubClan.banner[0] ? "B:" : "z:", hubClan.banner[0] ? hubClan.banner : shield);
        Pic_Want("f:", hubClan.country);
        for (i = 0; i < 8; i++) {
            Pic_Want("i:", hubTierImage[i]);
        }
        for (i = 0; i < hubClan.count; i++) {
            Pic_Want("a:", hubClan.men[i].avatar);
            Pic_Want("f:", hubClan.men[i].country);
            Pic_Want("R:", hubClan.men[i].banner);
        }
        if (hubClan.founder >= 0) {
            Pic_Want("A:", hubClan.men[hubClan.founder].avatar);
        }
        if (hubClan.star >= 0) {
            Pic_Want("A:", hubClan.men[hubClan.star].avatar);
        }
        for (i = 0; i < hubClan.gameCount; i++) {
            for (j = 0; j < hubClan.games[i].faces; j++) {
                Pic_Want("a:", Clan_Avatar(hubClan.games[i].steamIds[j]));
            }
        }
    }
}

static void Hub_WantShot(const char* map) {
    if (map[0] && Shot_Name(map)) {
        Shots_Want(map);
    }
}

static void Hub_Shots(void) {
    int i;

    if (!hubOpen) {
#ifndef LAUNCHER_SHOT
        for (i = 0; i < SDL_min(serverCount, 12); i++) {
            Hub_WantShot(servers[i].map);
        }
#endif
        return;
    }
    if (Hub_View() == HUB_PROFILE && Slot_Ready(&slotStats) && hubStats.status == PRO_READY) {
        if (hubStats.favMap[0]) {
            Hub_WantShot(hubStats.favMap);
        }
        for (i = 0; i < hubStats.gameCount; i++) {
            Hub_WantShot(hubStats.games[i].map);
        }
    }
    if (Hub_View() == HUB_MATCHES && Slot_Ready(&slotGames) && hubGames.status == PRO_READY) {
        for (i = 0; i < hubGames.count; i++) {
            Hub_WantShot(hubGames.games[i].map);
        }
    }
    if (Hub_View() == HUB_DEMOS || Hub_View() == HUB_PROFILE) {
        const slot_t* s = Hub_View() == HUB_DEMOS ? &slotDemos : &slotProDemos;
        const hubDemos_t* ds = Hub_View() == HUB_DEMOS ? &hubDemos : &hubProDemos;

        for (i = 0; Slot_Ready(s) && ds->status == PRO_READY && i < SDL_min(ds->count, Hub_View() == HUB_DEMOS ? HUB_DEMO_PAGE : HUB_DEMO_MINI); i++) {
            Hub_WantShot(ds->demos[i].map);
        }
    }
    if (Hub_View() == HUB_MATCH && Slot_Ready(&slotMatch) && hubMatch.status == PRO_READY) {
        Hub_WantShot(hubMatch.map);
    }
    if (Hub_View() == HUB_CLAN && Slot_Ready(&slotClan) && hubClan.status == PRO_READY) {
        for (i = 0; i < hubClan.gameCount; i++) {
            Hub_WantShot(hubClan.games[i].map);
        }
    }
    if (Hub_View() == HUB_DEMOS && hubDemoLocal) {
        for (i = 0; i < SDL_min(localCount, 40); i++) {
            Hub_WantShot(localDemos[i].map);
        }
    }
    if (Hub_View() == HUB_SERVERS) {
        for (i = 0; i < srvShownCount; i++) {
            if (srvShown[i] < srvCount) {
                Hub_WantShot(srvList[srvShown[i]].s.map);
            }
        }
    }
}

static void Hub_Close(void) {
    hubOpen = false;
}

static void Sort_Click(int list, int col) {
    sortBy_t* s = &sortBy[list];

    if (list < 0 || list >= SORT_LISTS) {
        return;
    }
    if (s->col == col) {
        s->flip = !s->flip;
    } else {
        s->col = col;
        s->flip = false;
    }
    if (list == SORT_SERVERS) {
        srvAt = 0;
    } else if (list == SORT_LOCAL) {
        localAt = 0;
    }
    Settings_Save();
}

static bool Hub_Press(int index) {
    int v = Hub_View(), k;

    if (index >= BTN_HUB_MODE_0 && index < BTN_HUB_SEASON_0) {
        int i = index - BTN_HUB_MODE_0;

        if (v == HUB_PROFILE && i < HUB_MODES && Hub_Seen()) {
            rateMode = i;
            Settings_Save();
        } else if (v == HUB_PROFILE && i < HUB_MODES) {
            hubMode = i;
        } else if (v == HUB_DEMOS && i <= HUB_DEMO_MODES) {
            hubDemoMode = i;
            hubDemoPage = 1;
            hubGoal[HUB_DEMOS] = 0.0f;
        } else if (v == HUB_MATCHES) {
            hubGamesMode = i;
            hubPage = 1;
            hubGoal[HUB_MATCHES] = 0.0f;
        } else if (v == HUB_RANKING && i < HUB_RANK_MODES) {
            hubRankMode = i;
            hubRankPage = 1;
            hubGoal[HUB_RANKING] = 0.0f;
        } else if (v == HUB_CLANS && i < HUB_RANK_MODES) {
            hubClansMode = i;
            hubGoal[HUB_CLANS] = 0.0f;
        } else if (v == HUB_CLAN && i < 5) {
            hubClanMode = i;
        } else if (v == HUB_SERVERS && i <= SRV_MODES + 2 + (int)Club_On()) {
            hubSrvTab = Club_On() || !i ? i : i + 1;
            hubGoal[HUB_SERVERS] = 0.0f;
        } else if (v == HUB_COMMANDS && i < CMD_GROUPS) {
            cmdGroup = i;
            cmdText[0] = '\0';
            hubGoal[HUB_COMMANDS] = 0.0f;
        }
        return true;
    }
    if (index >= BTN_HUB_SEASON_0 && index < BTN_HUB_SEASON_0 + HUB_SEASONS) {
        hubSeason = index - BTN_HUB_SEASON_0;
        return true;
    }
    if (index >= BTN_SRV_SORT_0 && index <= BTN_SRV_SORT_LAST && v == HUB_SERVERS) {
        bool own = Srv_Own();

        favOwn = favOwn && !own;
        if (own && sortBy[SORT_SERVERS].col == index - BTN_SRV_SORT_0) {
            Settings_Save();
        } else {
            Sort_Click(SORT_SERVERS, index - BTN_SRV_SORT_0);
        }
        return true;
    }
    if (index == BTN_SRV_OWN && v == HUB_SERVERS) {
        favOwn = !favOwn;
        Settings_Save();
        return true;
    }
    if (index == BTN_HUB_TIGHT) {
        rowsTight = !rowsTight;
        Settings_Save();
        return true;
    }
    if (index == BTN_HUB_SUB_0 + 4 && v == HUB_SERVERS) {
        Servers_Fetch();
        World_Want(0);
        Ping_Want(0);
        srvAt = 0;
        return true;
    }
    if (index >= BTN_HUB_SUB_0 && index < BTN_HUB_SUB_0 + 4 && v == HUB_SERVERS) {
        if (index == BTN_HUB_SUB_0) {
            srvNoEmpty = !srvNoEmpty;
        } else if (index == BTN_HUB_SUB_0 + 1) {
            srvNoFull = !srvNoFull;
        } else if (index == BTN_HUB_SUB_0 + 2) {
            srvNoBots = !srvNoBots;
        } else {
            srvPing = (srvPing + 1) % (int)SDL_arraysize(srvPings);
        }
        hubGoal[HUB_SERVERS] = 0.0f;
        Settings_Save();
        return true;
    }
    if (index >= BTN_HUB_SUB_0 && index < BTN_HUB_SUB_0 + 4 && v == HUB_DEMOS) {
        if (index == BTN_HUB_SUB_0 + 1) {
            SDL_OpenURL(SITE "/demos");
            return true;
        }
        hubDemoLocal = index == BTN_HUB_SUB_0;
        if (hubDemoLocal) {
            localAt = 0;
            hubGoal[HUB_DEMOS] = hubView[HUB_DEMOS] = 0.0f;
        } else {
            Hub_Demos(index == BTN_HUB_SUB_0 + 2 && Club_On() ? meProfile.steamId : "");
        }
        return true;
    }
    if (index >= BTN_HUB_SUB_0 && index < BTN_HUB_SUB_0 + 4) {
        hubSub = index - BTN_HUB_SUB_0;
        return true;
    }
    if (index >= BTN_HUB_ROW_0 && index < BTN_HUB_ROW_0 + HUB_ROWS) {
        const hubHit_t* hit = &hubHits[index - BTN_HUB_ROW_0];

        if (index - BTN_HUB_ROW_0 >= hubHitCount) {
            return true;
        }
        if (hit->kind == HIT_MATCH) {
            hubFrom = v == HUB_PROFILE ? HUB_PROFILE : v == HUB_CLAN ? HUB_CLANS : HUB_MATCHES;
            Hub_Match(hit->id);
        } else if (hit->kind == HIT_PLAYER && Steam_IdValid(hit->id)) {
            Hub_Open(HUB_PROFILE, hit->id);
            hubGoal[HUB_PROFILE] = hubView[HUB_PROFILE] = 0.0f;
        } else if (hit->kind == HIT_CLAN && Club_On() && Slot_Shows(&slotClans) && hit->index < hubClans.count) {
            hubClanFrom = hubTab;
            SDL_strlcpy(hubClanSlug, hubClans.clans[hit->index].slug, sizeof(hubClanSlug));
            hubGoal[HUB_CLAN] = hubView[HUB_CLAN] = 0.0f;
            hubTab = HUB_CLANS;
        } else if (hit->kind == HIT_SORT) {
            Sort_Click(hit->index / 16, hit->index % 16);
        } else if (hit->kind == HIT_SERVER_FAV) {
            Fav_Toggle(hit->id);
        } else if (hit->kind == HIT_SERVER_UP || hit->kind == HIT_SERVER_DOWN) {
            Fav_Move(hit->id, hit->kind == HIT_SERVER_UP ? -1 : 1);
        } else if (hit->kind == HIT_LINK) {
            SDL_OpenURL(hubPlayer.link[hit->index & 1]);
        } else if (hit->kind == HIT_DAY) {
            Day_Toggle(hit->id);
        } else if (hit->kind == HIT_COMMAND) {
            char line[96];

            if (SDL_SetClipboardText(hit->id)) {
                SDL_snprintf(line, sizeof(line), T(TXT_CMD_COPIED), hit->id);
                Toast(line);
            }
        } else if ((hit->kind == HIT_SERVER || hit->kind == HIT_SERVER_JOIN) && (k = Srv_Find(hit->id)) >= 0) {
            if (hit->kind == HIT_SERVER) {
                Box_Show(&srvList[k].s, !srvList[k].club);
            } else if (Join_Ready()) {
                SDL_strlcpy(joinNow, srvList[k].s.addr, sizeof(joinNow));
            }
        } else if (hit->kind == HIT_LOCAL_PLAY && hit->index < localCount) {
            SDL_strlcpy(demoNow, localDemos[hit->index].file, sizeof(demoNow));
        } else if (hit->kind == HIT_DEMO_PLAY || hit->kind == HIT_DEMO_GET) {
            const slot_t* s = hit->id[0] == 'p' ? &slotProDemos : &slotDemos;
            const hubDemos_t* ds = hit->id[0] == 'p' ? &hubProDemos : &hubDemos;

            if (Slot_Ready(s) && ds->status == PRO_READY && hit->index < ds->count) {
                Demo_Begin(&ds->demos[hit->index], hit->kind == HIT_DEMO_PLAY);
            }
        }
        return true;
    }
    switch (index) {
        case BTN_HUB_CLOSE:
            Hub_Close();
            return true;
        case BTN_HUB_SITE: {
            char url[256], slug[192];

            if (v == HUB_CLAN) {
                Url_Escape(hubClanSlug, slug, sizeof(slug));
                SDL_snprintf(url, sizeof(url), SITE "/clanes/%s", slug);
            } else {
                SDL_snprintf(url, sizeof(url), Club_On() ? SITE "/perfil/%s" : SITE, hubWho);
            }
            SDL_OpenURL(url);
            return true;
        }
        case BTN_HUB_JOIN:
            if (Join_Ready() && Seen_Where()[0]) {
                SDL_strlcpy(joinNow, Seen_Where(), sizeof(joinNow));
            }
            return true;
        case BTN_HUB_STEAM:
        case BTN_HUB_QLSTATS: {
            char url[96];

            SDL_snprintf(url, sizeof(url), index == BTN_HUB_STEAM ? "https://steamcommunity.com/profiles/%s" : QLSTATS "/player/%s", hubWho);
            SDL_OpenURL(url);
            return true;
        }
        case BTN_HUB_ALL:
            hubGamesMode = hubMode + 1;
            hubPage = 1;
            hubGoal[HUB_MATCHES] = hubView[HUB_MATCHES] = 0.0f;
            hubMatchId[0] = '\0';
            hubTab = HUB_MATCHES;
            return true;
        case BTN_HUB_RANKLINK: {
            int i;

            if (v == HUB_CLAN) {
                for (i = 0; i < HUB_RANK_MODES; i++) {
                    if (hubRankModes[i] == hubClanModes[hubClanMode]) {
                        hubClansMode = i;
                    }
                }
                hubClanSlug[0] = '\0';
                hubGoal[HUB_CLANS] = hubView[HUB_CLANS] = 0.0f;
                hubTab = HUB_CLANS;
                return true;
            }
            for (i = 0; i < HUB_RANK_MODES; i++) {
                if (hubRankModes[i] == hubMode) {
                    hubRankMode = i;
                    hubRankPage = 1;
                    hubGoal[HUB_RANKING] = hubView[HUB_RANKING] = 0.0f;
                }
            }
            hubTab = HUB_RANKING;
            return true;
        }
        case BTN_HUB_FOLDER:
            Local_Folder();
            return true;
        case BTN_HUB_DEMOS_ALL:
            hubDemoLocal = false;
            hubDemoMode = 0;
            Hub_Demos(hubWho);
            hubTab = HUB_DEMOS;
            return true;
        case BTN_HUB_PREV:
        case BTN_HUB_NEXT:
            if (v == HUB_DEMOS) {
                hubDemoPage = SDL_max(1, hubDemoPage + (index == BTN_HUB_NEXT ? 1 : -1));
                hubGoal[HUB_DEMOS] = hubView[HUB_DEMOS] = 0.0f;
            } else if (v == HUB_MATCHES) {
                hubPage = SDL_max(1, hubPage + (index == BTN_HUB_NEXT ? 1 : -1));
                hubGoal[HUB_MATCHES] = hubView[HUB_MATCHES] = 0.0f;
            } else if (v == HUB_RANKING) {
                hubRankPage = SDL_max(1, hubRankPage + (index == BTN_HUB_NEXT ? 1 : -1));
                hubGoal[HUB_RANKING] = hubView[HUB_RANKING] = 0.0f;
            }
            return true;
        case BTN_HUB_BACK:
            hubMatchId[0] = '\0';
            hubTab = hubFrom;
            return true;
        case BTN_HUB:
            return true;
        default:
            return false;
    }
}

static char* Find_Buffer(void) {
    return findOpen ? findText : Hub_View() == HUB_SERVERS ? srvText : cmdText;
}

static void Find_Changed(void) {
    if (findOpen) {
        findAt = SDL_GetTicks();
        findPick = 0;
    } else {
        srvTextAt = SDL_GetTicks();
        hubGoal[Hub_View()] = 0.0f;
    }
}

static void Find_Type(const char* text) {
    char* buf = Find_Buffer();
    size_t n = SDL_strlen(buf);

    for (; *text && n + 1 < sizeof(findText); text++) {
        unsigned char c = (unsigned char)*text;
        size_t len = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;

        if (!len || n + len >= sizeof(findText) || SDL_strnlen(text, len) < len) {
            break;
        }
        if (c >= 0x20) {
            SDL_memcpy(buf + n, text, len);
            n += len;
        }
        text += len - 1;
    }
    buf[n] = '\0';
    Find_Changed();
}

static bool Find_Key(SDL_Keycode key) {
    char* buf = Find_Buffer();
    size_t n = SDL_strlen(buf);

    if (key == SDLK_BACKSPACE) {
        if (SDL_GetModState() & SDL_KMOD_CTRL) {
            n = 0;
        }
        while (n > 0 && ((unsigned char)buf[n - 1] & 0xC0) == 0x80) {
            n--;
        }
        if (n > 0) {
            n--;
        }
        buf[n] = '\0';
        Find_Changed();
        return true;
    }
    if (key == SDLK_V && (SDL_GetModState() & SDL_KMOD_CTRL)) {
        char* clip = SDL_GetClipboardText();

        if (clip) {
            Find_Type(clip);
            SDL_free(clip);
        }
        return true;
    }
    if (key == SDLK_ESCAPE && buf[0]) {
        buf[0] = '\0';
        if (buf == findText) {
            findAsk[0] = '\0';
        }
        Find_Changed();
        return true;
    }
    return false;
}

static void Find_Poll(void) {
    bool view = hubOpen && (Hub_View() == HUB_SERVERS || Hub_View() == HUB_COMMANDS) && !Menus_Open();
    bool want = (findOpen || view) && !boxOpen && !reportOpen && !betaOpen;

    if (want != findTyping) {
        findTyping = want;
        if (want) {
            SDL_StartTextInput(window);
        } else {
            SDL_StopTextInput(window);
        }
    }
}

static void Hub_Key(SDL_Keycode key) {
    int v = Hub_View();

    if ((v == HUB_SERVERS || v == HUB_COMMANDS) && findTyping && Find_Key(key)) {
        return;
    }
    if (key == SDLK_ESCAPE) {
        if (v == HUB_MATCH) {
            hubMatchId[0] = '\0';
            hubTab = hubFrom;
        } else if (v == HUB_CLAN) {
            hubClanSlug[0] = '\0';
            hubTab = hubClanFrom;
        } else {
            Hub_Close();
        }
    } else if (key == SDLK_DOWN || key == SDLK_UP) {
        hubGoal[v] = SDL_max(0.0f, hubGoal[v] + (key == SDLK_DOWN ? 72.0f : -72.0f));
    } else if (key == SDLK_PAGEDOWN || key == SDLK_PAGEUP) {
        hubGoal[v] = SDL_max(0.0f, hubGoal[v] + (key == SDLK_PAGEDOWN ? 400.0f : -400.0f));
    } else if (key == SDLK_HOME) {
        hubGoal[v] = 0.0f;
    } else if (key == SDLK_END) {
        hubGoal[v] = hubMost[v];
    }
}

static float Scroll_Edge(float want, float most, float* pull) {
    float got = SDL_clamp(want, 0.0f, SDL_max(most, 0.0f));

    if (most > 0.0f && want != got) {
        *pull = SDL_clamp(*pull + (want - got) * 0.5f, -PULL_MAX, PULL_MAX);
    }
    return got;
}

static bool Pull_Decay(float* pull, float dt) {
    if (SDL_fabsf(*pull) < 0.3f) {
        *pull = 0.0f;
        return false;
    }
    *pull *= SDL_expf(-dt * 8.0f);
    return true;
}

static void Hub_Wheel(float amount) {
    int v = Hub_View();

    hubGoal[v] = Scroll_Edge(hubGoal[v] - amount * 72.0f, hubMost[v], &hubPull[v]);
}

static void Hub_BarDrag(float y) {
    int v = hubBarView;
    float room = hubBarTrack - hubBarThumb;

    if (v < 0 || room <= 0.0f) {
        return;
    }
    hubGoal[v] = hubView[v] = SDL_clamp((y - hubBarTop - hubBarGrab) / room, 0.0f, 1.0f) * hubMost[v];
    hubPull[v] = 0.0f;
}

static bool Hub_BarGrab(float x, float y) {
    int v = hubBarView;
    float at;

    if (!hubLive || v < 0 || v != Hub_View() || hubMost[v] <= 0.0f || x < HUB_X + HUB_W - 20.0f || x >= HUB_X + HUB_W ||
        y < hubBarTop - 8.0f || y >= hubBarTop + hubBarTrack + 8.0f) {
        return false;
    }
    at = hubBarTop + (hubBarTrack - hubBarThumb) * SDL_clamp(hubView[v] / hubMost[v], 0.0f, 1.0f);
    hubBarGrab = y >= at && y < at + hubBarThumb ? y - at : hubBarThumb * 0.5f;
    hubDrag = true;
    SDL_CaptureMouse(true);
    Hub_BarDrag(y);
    return true;
}

static void Draw_Content(void) {
    Buttons_Hide(BTN_NEXT, BTN_OPT_D);
    Draw_Front();
}

static void Draw_Toasts(void) {
    float keep = slideFade;
    int i;

    for (i = 0; i < TOAST_MAX; i++) {
        float t, v, e, w, x, y;

        if (!toasts[i].at || toasts[i].y < 0.0f) {
            continue;
        }
        t = Anim_Since(toasts[i].at);
        v = SDL_clamp(SDL_min(t / 0.3f, (TOAST_LIFE - t) / 0.35f), 0.0f, 1.0f);
        e = 1.0f - (1.0f - v) * (1.0f - v) * (1.0f - v);
        w = Text_Width(FONT_BODY, toasts[i].text, -1) + 44.0f;
        x = COL_X + (COL_W - w) * 0.5f;
        y = toasts[i].y - (1.0f - e) * 24.0f;
        slideFade = e;
        Draw_Round(x, y + 4.0f, w, TOAST_H, TOAST_H * 0.5f, Col_Alpha(COL_BLACK, 0.35f));
        Draw_Round(x, y, w, TOAST_H, TOAST_H * 0.5f, COL_P4);
        Draw_RoundLine(x, y, w, TOAST_H, TOAST_H * 0.5f, Col_Alpha(COL_WHITE, 0.08f));
        Draw_Text(FONT_BODY, x + 22.0f, Text_Mid(FONT_BODY, y + TOAST_H * 0.5f), COL_WHITE, toasts[i].text, -1);
    }
    slideFade = keep;
}
