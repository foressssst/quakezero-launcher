static int Match_List(int kind) {
    return kind == SUB_SUMMARY ? SORT_SUMMARY : kind == SUB_WEAPONS ? SORT_WEAPONS : kind == SUB_FLAGS ? SORT_FLAGS : -1;
}

static float Match_Key(const hubMatch_t* mt, const hubMan_t* man, int kind, int col) {
    if (kind == SUB_WEAPONS) {
        const hubWeapon_t* wp = col < 5 ? &man->weapons[hubMatchWeapons[col]] : NULL;

        return wp ? (wp->used ? wp->acc : -1.0f) : (float)man->damage;
    }
    if (kind == SUB_FLAGS) {
        return (float)man->flags[SDL_clamp(col, 0, 4)];
    }
    switch (col) {
        case 1:
            return man->havePerf ? man->perf : -1.0e9f;
        case 2:
            return (float)man->kills;
        case 3:
            return (float)man->deaths;
        case 4:
            return (float)man->damage;
        case 5:
            return (float)man->aim;
        case 6:
            return (float)man->elo;
        case 7:
            return mt->counts ? (float)man->eloChange : -1.0e9f;
        default:
            return (float)man->score;
    }
}

static bool Match_Before(const hubMatch_t* mt, const hubMan_t* a, const hubMan_t* b, int kind) {
    int list = Match_List(kind), col = list >= 0 ? sortBy[list].col : -1, d;

    if (col == SORT_NAME) {
        d = Name_Order(a->raw, b->raw);
    } else if (col >= 0) {
        d = Sort_Floats(Match_Key(mt, b, kind, col), Match_Key(mt, a, kind, col));
    } else {
        d = 0;
    }
    if (d && list >= 0) {
        return d * Sort_Sign(list) < 0;
    }
    return a->score > b->score;
}

static int Match_Team(const hubMatch_t* mt, int team, int* list, int kind) {
    int i, n = 0;

    for (i = 0; i < mt->count; i++) {
        if (!mt->teams || mt->men[i].team == team) {
            int k = n++;

            while (k > 0 && Match_Before(mt, &mt->men[i], &mt->men[list[k - 1]], kind)) {
                list[k] = list[k - 1];
                k--;
            }
            list[k] = i;
        }
    }
    return n;
}

static float Match_Table(float y, int team, const int* labels, int columns, const float* widths, int kind) {
    const hubMatch_t* mt = &hubMatch;
    int list[HUB_MEN], n = Match_Team(mt, team, list, kind), i, k, by = Match_List(kind);
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, col[12], fixed = 0.0f, nameW, ty, rowH = kind == SUB_WEAPONS ? 52.0f : 44.0f;
    char line[64];
    const char* title = NULL;
    const char* mark = NULL;

    if (!n) {
        return y - HUB_SECTION;
    }
    for (i = 0; i < columns; i++) {
        fixed += widths[i] + 10.0f;
    }
    nameW = w - fixed;
    col[0] = x;
    for (i = 0; i < columns; i++) {
        col[i + 1] = (i ? col[i] + widths[i - 1] + 10.0f : x + nameW + 10.0f);
    }
    if (mt->teams) {
        title = T(team == 1 ? TXT_HUB_RED : TXT_HUB_BLUE);
        mark = mt->winner == 0 ? T(TXT_HUB_TIE) : mt->winner == team ? T(TXT_HUB_WON) : mt->winner > 0 ? T(TXT_HUB_LOST) : NULL;
    }
    ty = Hub_Card(y, HUB_PAD * 2.0f + (title ? 24.0f + 16.0f : 0.0f) + 28.0f + (float)n * rowH, title, mark);
    if (title) {
        ty += 16.0f;
        Draw_Rect(HUB_IN + HUB_PAD + Caps_Width(FONT_HUB_SECTION, title, 0.8f) + 10.0f, y + HUB_PAD + 7.0f, 10.0f, 10.0f, team == 1 ? COL_RED : COL_BLUE);
    }
    Sort_Head(by, SORT_NAME, x + 8.0f, 0.0f, ty, 0, T(TXT_HUB_COL_PLAYER));
    for (i = 0; i < columns; i++) {
        Sort_Head(by, i, col[i + 1], widths[i], ty, 1, T(labels[i]));
    }
    for (k = 0; k < n; k++) {
        const hubMan_t* man = &mt->men[list[k]];
        float ry = ty + 28.0f + rowH * (float)k, mid = ry + rowH * 0.5f, hot;

        if (!Hub_Visible(ry, rowH)) {
            continue;
        }
        hot = Hub_Hit(HIT_PLAYER, list[k], man->steamId, x, ry, w, rowH);
        Hub_RowBack(x, ry, w, rowH, hot);
        Hub_ManName(man, x + 8.0f, mid, nameW - 8.0f);
        for (i = 0; i < columns; i++) {
            float cx = col[i + 1] + widths[i] * 0.5f;
            Uint32 c = tone.ink;

            line[0] = '\0';
            if (kind == SUB_SUMMARY) {
                switch (i) {
                    case 0:
                        SDL_snprintf(line, sizeof(line), "%d", man->score);
                        break;
                    case 1:
                        if (man->havePerf) {
                            SDL_snprintf(line, sizeof(line), "%.2f", man->perf);
                        } else {
                            SDL_strlcpy(line, "-", sizeof(line));
                        }
                        break;
                    case 2:
                        SDL_snprintf(line, sizeof(line), "%d", man->kills);
                        break;
                    case 3:
                        SDL_snprintf(line, sizeof(line), "%d", man->deaths);
                        break;
                    case 4:
                        Num_Text(man->damage, line, sizeof(line));
                        break;
                    case 5:
                        SDL_snprintf(line, sizeof(line), "%d%%", man->aim);
                        break;
                    case 6:
                        SDL_snprintf(line, sizeof(line), "%d", man->elo);
                        break;
                    default:
                        if (mt->counts && man->eloChange) {
                            SDL_snprintf(line, sizeof(line), "%+d", man->eloChange);
                            c = man->eloChange > 0 ? COL_OK : COL_MAL;
                        } else {
                            SDL_strlcpy(line, "-", sizeof(line));
                            c = tone.ink2;
                        }
                        break;
                }
                Hub_Center(FONT_HUB_NUM, cx, mid, c, line);
            } else if (kind == SUB_WEAPONS) {
                if (i == columns - 1) {
                    Num_Text(man->damage, line, sizeof(line));
                    Hub_Center(FONT_HUB_NUM, cx, mid, tone.ink, line);
                } else {
                    const hubWeapon_t* wp = &man->weapons[hubMatchWeapons[i]];

                    if (!wp->used) {
                        Hub_Center(FONT_HUB_GLOBE, cx, mid, tone.ink2, T(TXT_HUB_UNUSED));
                    } else {
                        SDL_snprintf(line, sizeof(line), "%d%%", (int)SDL_floorf(wp->acc + 0.5f));
                        Hub_Center(FONT_HUB_NUMB, cx, mid - 8.0f, tone.ink, line);
                        SDL_snprintf(line, sizeof(line), T(TXT_HUB_HITS), wp->hits, wp->shots);
                        Hub_Center(FONT_HUB_GLOBE, cx, mid + 9.0f, tone.ink2, line);
                    }
                }
            } else {
                SDL_snprintf(line, sizeof(line), "%d", man->flags[i]);
                Hub_Center(FONT_HUB_NUM, cx, mid, man->flags[i] ? tone.ink : tone.ink2, line);
            }
        }
    }
    return ty + 28.0f + rowH * (float)n + HUB_PAD;
}

static float Match_Medals(float y, int team) {
    const hubMatch_t* mt = &hubMatch;
    int list[HUB_MEN], n = Match_Team(mt, team, list, SUB_MEDALS), i, k;
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, nameW = 280.0f, h = 0.0f, ty;
    float rows[HUB_MEN];
    const char* title = mt->teams ? T(team == 1 ? TXT_HUB_RED : TXT_HUB_BLUE) : NULL;
    char line[48];

    if (!n) {
        return y - HUB_SECTION;
    }
    for (k = 0; k < n; k++) {
        const hubMan_t* man = &mt->men[list[k]];
        float px = 0.0f, lines = 1.0f;
        bool any = false;

        for (i = 0; i < 16; i++) {
            int m = hubMatchMedals[i];
            float pw;

            if (man->medal[m] <= 0) {
                continue;
            }
            SDL_snprintf(line, sizeof(line), "%s %d", hubMedalName[m], man->medal[m]);
            pw = 10.0f + 22.0f + 6.0f + Text_Width(FONT_HUB_GLOBE, line, -1) + 12.0f;
            if (px + pw > w - nameW && px > 0.0f) {
                px = 0.0f;
                lines += 1.0f;
            }
            px += pw + 6.0f;
            any = true;
        }
        rows[k] = SDL_max(44.0f, lines * 36.0f + 8.0f);
        (void)any;
        h += rows[k];
    }
    ty = Hub_Card(y, HUB_PAD * 2.0f + (title ? 24.0f + 16.0f : 0.0f) + h, title, NULL) + (title ? 16.0f : 0.0f);
    if (title) {
        Draw_Rect(HUB_IN + HUB_PAD + Caps_Width(FONT_HUB_SECTION, title, 0.8f) + 10.0f, y + HUB_PAD + 7.0f, 10.0f, 10.0f, team == 1 ? COL_RED : COL_BLUE);
    }
    for (k = 0; k < n; k++) {
        const hubMan_t* man = &mt->men[list[k]];
        float px = x + nameW, py = ty + 4.0f, hot;
        bool any = false;

        if (!Hub_Visible(ty, rows[k])) {
            ty += rows[k];
            continue;
        }
        hot = Hub_Hit(HIT_PLAYER, list[k], man->steamId, x, ty, w, rows[k]);
        Hub_RowBack(x, ty, w, rows[k], hot);
        Hub_ManName(man, x + 8.0f, ty + 22.0f, nameW - 20.0f);
        for (i = 0; i < 16; i++) {
            int m = hubMatchMedals[i];
            float pw;

            if (man->medal[m] <= 0) {
                continue;
            }
            SDL_snprintf(line, sizeof(line), "%s %d", hubMedalName[m], man->medal[m]);
            pw = 10.0f + 22.0f + 6.0f + Text_Width(FONT_HUB_GLOBE, line, -1) + 12.0f;
            if (px + pw > x + w && px > x + nameW) {
                px = x + nameW;
                py += 36.0f;
            }
            Draw_Round(px, py + 4.0f, pw, 28.0f, 14.0f, tone.p3);
            Hub_Icon(hubMedalIcon[m], px + 10.0f + 11.0f, py + 18.0f, 22.0f);
            Hub_Plain(FONT_HUB_GLOBE, px + 38.0f, py + 18.0f, tone.ink, line, 0.0f);
            px += pw + 6.0f;
            any = true;
        }
        if (!any) {
            Hub_Plain(FONT_HUB_GLOBE, x + nameW, ty + 22.0f, tone.ink2, T(TXT_HUB_NO_MATCH_MEDALS), 0.0f);
        }
        ty += rows[k];
    }
    return ty + HUB_PAD;
}

static const commandTip_t cmdTips[] = {
    {"search", "crosshair", TXT_TIP_SEARCH},
    {"r_lowLatency", "1", TXT_TIP_LOWLATENCY},
    {"com_priority", "1", TXT_TIP_PRIORITY},
    {"com_maxfps", "250", TXT_TIP_MAXFPS},
    {"r_swapInterval", "0", TXT_TIP_VSYNC},
    {"cl_cmdPerFrame", "1", TXT_TIP_CMDFRAME},
    {"r_fullscreen", "1", TXT_TIP_FULLSCREEN},
    {"com_maxfpsUnfocused", "60", TXT_TIP_UNFOCUSED},
    {"cg_drawFPS", "1", TXT_TIP_DRAWFPS},
    {"r_latencyStats", "1", TXT_TIP_LATENCY},
};

static bool Cmd_Load(void) {
    static const int order[LANG_COUNT] = {LANG_EN, LANG_ES, LANG_PT, LANG_RU, LANG_DE, LANG_ZH, LANG_JA};
    uLongf size;
    z_stream stream;
    char *at, *end;
    int i, count = 0;
    bool done;

    if (cmdList || cmdFailed) {
        return cmdList != NULL;
    }
    cmdFailed = true;
    if (sizeof(launcherCommands) < 8) {
        return false;
    }
    size = (uLongf)launcherCommands[0] | ((uLongf)launcherCommands[1] << 8) | ((uLongf)launcherCommands[2] << 16) |
           ((uLongf)launcherCommands[3] << 24);
    if (size > 8u * 1024u * 1024u || !(cmdData = SDL_malloc(size + 1))) {
        return false;
    }
    SDL_zero(stream);
    stream.next_in = (Bytef*)(launcherCommands + 4);
    stream.avail_in = (uInt)(sizeof(launcherCommands) - 4);
    stream.next_out = (Bytef*)cmdData;
    stream.avail_out = (uInt)size;
    if (inflateInit(&stream) != Z_OK) {
        SDL_free(cmdData);
        cmdData = NULL;
        return false;
    }
    done = inflate(&stream, Z_FINISH) == Z_STREAM_END && stream.total_out == size;
    inflateEnd(&stream);
    if (!done) {
        SDL_free(cmdData);
        cmdData = NULL;
        return false;
    }
    cmdData[size] = '\0';
    for (at = cmdData; *at; at++) {
        count += *at == '\n';
    }
    if (!count || !(cmdList = SDL_calloc((size_t)count, sizeof(*cmdList)))) {
        SDL_free(cmdData);
        cmdData = NULL;
        return false;
    }
    for (at = cmdData; *at && cmdCount < count; at = end + 1) {
        char* field[4 + LANG_COUNT];
        command_t* c = &cmdList[cmdCount];
        int n = 0;

        end = SDL_strchr(at, '\n');
        if (!end) {
            break;
        }
        *end = '\0';
        field[n++] = at;
        for (; *at && n < (int)SDL_arraysize(field); at++) {
            if (*at == '\t') {
                *at = '\0';
                field[n++] = at + 1;
            }
        }
        if (n < (int)SDL_arraysize(field)) {
            continue;
        }
        c->name = field[0];
        c->def = field[1];
        c->range = field[2];
        c->group = SDL_atoi(field[3]);
        for (i = 0; i < LANG_COUNT; i++) {
            c->text[order[i]] = field[4 + i];
        }
        cmdCount++;
    }
    cmdFailed = false;
    return true;
}

static const char* Cmd_Text(const command_t* c) {
    return c->text[lang] && c->text[lang][0] ? c->text[lang] : c->text[LANG_EN];
}

static bool Cmd_Match(const command_t* c) {
    if (cmdText[0]) {
        return SDL_strcasestr(c->name, cmdText) || SDL_strcasestr(Cmd_Text(c), cmdText) || SDL_strcasestr(c->text[LANG_EN], cmdText);
    }
    return c->group == cmdGroup;
}

static float Cmd_Search(float y) {
    float h = 44.0f, mid = y + h * 0.5f, tx = HUB_IN + 18.0f + SEARCH_ICON + 12.0f, room = HUB_CW - (tx - HUB_IN) - 14.0f;
    const char* shown = cmdText;

    Draw_Shadow(HUB_IN, y, HUB_CW, h, HUB_R, 0.3f);
    Draw_Round(HUB_IN, y, HUB_CW, h, HUB_R, tone.p2);
    Draw_Icon(&iconSearch, HUB_IN + 18.0f, mid - SEARCH_ICON * 0.5f, SEARCH_ICON, tone.ink2);
    if (!cmdText[0]) {
        Draw_Text(FONT_HUB_BIO, tx, Text_Mid(FONT_HUB_BIO, mid), Col_Alpha(tone.ink2, 0.8f), Text_Fit(FONT_HUB_BIO, T(TXT_CMD_FIND), room), -1);
    } else {
        while (*shown && Text_Width(FONT_HUB_BIO, shown, -1) > room - 8.0f) {
            shown++;
            while ((*shown & 0xC0) == 0x80) {
                shown++;
            }
        }
        Draw_Text(FONT_HUB_BIO, tx, Text_Mid(FONT_HUB_BIO, mid), tone.ink, shown, -1);
    }
    if (findTyping && (SDL_GetTicks() / 530) % 2 == 0) {
        Draw_Rect(tx + (shown[0] ? Text_Width(FONT_HUB_BIO, shown, -1) + 2.0f : 0.0f), mid - 10.0f, 2.0f, 20.0f, tone.ink);
    }
    return y + h + 20.0f;
}

static float Cmd_TipHeight(const char* text, float w) {
    return SDL_max(CMD_ROW, 36.0f + Para_Height(FONT_HUB_BIO, w - 32.0f, 24.0f, text));
}

static void Cmd_Row(int index, const char* copy, const char* head, const char* aside, const char* text, float x, float ry, float w, float h) {
    float hot = Hub_Hit(HIT_COMMAND, index, copy, x, ry, w, h), side = 0.0f;

    Hub_RowBack(x, ry, w, h, hot);
    if (aside && aside[0]) {
        side = Text_Width(FONT_HUB_BIO, aside, -1);
        Draw_Text(FONT_HUB_BIO, x + w - 16.0f - side, Text_Mid(FONT_HUB_BIO, ry + 20.0f), tone.ink2, aside, -1);
    }
    Draw_Text(FONT_SV_LIST, x + 16.0f, Text_Mid(FONT_SV_LIST, ry + 20.0f), hot > 0.0f ? COL_WHITE : tone.ink,
              Text_Fit(FONT_SV_LIST, head, w - 48.0f - side), -1);
    if (h > CMD_ROW) {
        Draw_Para(FONT_HUB_BIO, x + 16.0f, ry + 30.0f, w - 32.0f, 24.0f, tone.ink2, text);
    } else {
        Draw_Text(FONT_HUB_BIO, x + 16.0f, Text_Mid(FONT_HUB_BIO, ry + 42.0f), tone.ink2, Text_Fit(FONT_HUB_BIO, text, w - 32.0f), -1);
    }
}

static void Hub_ClipFrom(float from) {
    SDL_Rect clip;

    clip.x = (int)(HUB_X * uiScale);
    clip.y = (int)(from * uiScale);
    clip.w = (int)(HUB_W * uiScale);
    clip.h = (int)((hubClipBottom - from) * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    hubClipTop = from;
}

static float Cmd_List(float y) {
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body;
    char copy[48], aside[96];
    int i, k = 0, shown = 0;

    if (!cmdText[0] && cmdGroup == 0) {
        int count = (int)SDL_arraysize(cmdTips);
        float total = 0.0f, ry;

        for (i = 0; i < count; i++) {
            total += Cmd_TipHeight(T(cmdTips[i].tip), w);
        }
        ty = Hub_Card(y, HUB_PAD * 2.0f + total, NULL, NULL);
        ry = ty;
        for (i = 0; i < count; i++) {
            float h = Cmd_TipHeight(T(cmdTips[i].tip), w);

            if (Hub_Visible(ry, h)) {
                SDL_snprintf(copy, sizeof(copy), "%s %s", cmdTips[i].name, cmdTips[i].value);
                Cmd_Row(i, copy, copy, NULL, T(cmdTips[i].tip), x, ry, w, h);
            }
            ry += h;
        }
        return ty + total + HUB_PAD + 24.0f;
    }
    if (Cmd_Load()) {
        for (i = 0; i < cmdCount; i++) {
            shown += Cmd_Match(&cmdList[i]);
        }
    }
    if (!shown) {
        const char* note = T(TXT_CMD_EMPTY);

        body = Hub_Empty(0.0f, 0.0f, w, note, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, note, true);
        return y + HUB_PAD * 2.0f + body;
    }
    ty = Hub_Card(y, HUB_PAD * 2.0f + (float)shown * CMD_ROW, NULL, NULL);
    for (i = 0; i < cmdCount; i++) {
        const command_t* c = &cmdList[i];
        float ry;

        if (!Cmd_Match(c)) {
            continue;
        }
        ry = ty + CMD_ROW * (float)k++;
        if (!Hub_Visible(ry, CMD_ROW)) {
            continue;
        }
        aside[0] = '\0';
        if (c->def[0] && c->range[0]) {
            SDL_snprintf(aside, sizeof(aside), "%s  ·  %s", c->def, c->range);
        } else if (c->def[0]) {
            SDL_strlcpy(aside, c->def, sizeof(aside));
        }
        SDL_strlcpy(copy, c->name, sizeof(copy));
        Cmd_Row(i, copy, c->name, aside, Cmd_Text(c), x, ry, w, CMD_ROW);
    }
    return ty + (float)shown * CMD_ROW + HUB_PAD + 24.0f;
}

static float Hub_CommandsView(float y) {
    static const int names[CMD_GROUPS] = {TXT_CMD_G0, TXT_CMD_G1, TXT_CMD_G2, TXT_CMD_G3, TXT_CMD_G4,
                                          TXT_CMD_G5, TXT_CMD_G6, TXT_CMD_G7, TXT_CMD_G8};
    const char* tabs[CMD_GROUPS];
    float keep = hubClipTop, pin = SDL_max(y, keep + 8.0f), end;
    int i;

    Hub_ClipFrom(pin + 96.0f);
    end = Cmd_List(y + 108.0f);
    Hub_ClipFrom(keep);
    for (i = 0; i < CMD_GROUPS; i++) {
        tabs[i] = T(names[i]);
    }
    Hub_Tabs(BTN_HUB_MODE_0, CMD_GROUPS, tabs, cmdText[0] ? -1 : cmdGroup, HUB_IN, pin + 10.0f, FONT_HUB_SEASON, 0.78f, 20.0f);
    Cmd_Search(pin + 44.0f);
    return end;
}

static float Hub_MatchView(float y) {
    static const int sumLabels[8] = {TXT_HUB_COL_SCORE, TXT_HUB_COL_PERF, TXT_HUB_COL_FRAGS, TXT_HUB_COL_DEATHS, TXT_HUB_COL_DAMAGE, TXT_HUB_COL_ACC, TXT_HUB_COL_ELO, TXT_HUB_COL_DIFF};
    static const float sumWidths[8] = {72.0f, 104.0f, 64.0f, 72.0f, 72.0f, 64.0f, 72.0f, 64.0f};
    static const int gunLabels[6] = {TXT_HUB_W_RL, TXT_HUB_W_LG, TXT_HUB_W_RG, TXT_HUB_W_SG, TXT_HUB_W_MG, TXT_HUB_COL_DAMAGE};
    static const float gunWidths[6] = {96.0f, 96.0f, 96.0f, 96.0f, 96.0f, 80.0f};
    static const int flagLabels[5] = {TXT_HUB_CAPTURED, TXT_HUB_RETURNED, TXT_HUB_TOOK, TXT_HUB_DROPPED, TXT_HUB_CARRIER};
    static const float flagWidths[5] = {96.0f, 96.0f, 96.0f, 96.0f, 144.0f};
    static const char* subs[4];
    const hubMatch_t* mt = &hubMatch;
    char line[200];
    float cover = SDL_floorf(HUB_CW * 250.0f / 1000.0f), cx = HUB_IN + HUB_CW * 0.5f, cy, bw;
    int nsubs, team, list[HUB_MEN];

    bw = Caps_Width(FONT_HUB_LINK, T(TXT_HUB_BACK), 0.6f);
    Draw_Caps(FONT_HUB_LINK, HUB_IN, y + 8.0f, Col_Mix(tone.ink2, tone.ink, hubLive ? heat[BTN_HUB_BACK] : 0.0f), T(TXT_HUB_BACK), 0.6f);
    Hub_Set(BTN_HUB_BACK, HUB_IN - 6.0f, y - 6.0f, bw + 12.0f, 28.0f);
    y += 32.0f;
    if (!Slot_Ready(&slotMatch) || mt->status != PRO_READY) {
        return Hub_Status(y, &slotMatch, TXT_HUB_FAILED);
    }
    y += 8.0f;
    if (!mt->counts) {
        int why = !SDL_strcmp(mt->why, "aborted") ? TXT_HUB_WHY_ABORTED : !SDL_strcmp(mt->why, "few") ? TXT_HUB_WHY_FEW : !SDL_strcmp(mt->why, "short") ? TXT_HUB_WHY_SHORT : TXT_HUB_WHY_RATED;
        float tw = Text_Width(FONT_HUB_GLOBEB, T(TXT_HUB_NOT_RATED), -1);

        Draw_Round(HUB_IN, y, HUB_CW, 40.0f, 8.0f, tone.p2);
        Hub_Plain(FONT_HUB_GLOBEB, HUB_IN + 16.0f, y + 20.0f, tone.ink, T(TXT_HUB_NOT_RATED), 0.0f);
        Hub_Plain(FONT_HUB_GLOBE, HUB_IN + 16.0f + tw, y + 20.0f, tone.ink2, T(why), 0.0f);
        y += 40.0f + 16.0f;
    }
    Hub_Shot(mt->map, HUB_IN, y, HUB_CW, cover, HUB_R, 1.0f);
    Draw_Round(HUB_IN, y, HUB_CW, cover, HUB_R, 0x00000094);
    cy = y + cover * 0.5f;
    if (mt->teams) {
        SDL_snprintf(line, sizeof(line), "%d", mt->red);
        Draw_Text(FONT_HUB_SCORE, cx - 40.0f - Text_Width(FONT_HUB_SCORE, line, -1), Text_Mid(FONT_HUB_SCORE, cy + 12.0f),
                  Col_Alpha(COL_WHITE, mt->winner == 1 ? 1.0f : 0.5f), line, -1);
        SDL_snprintf(line, sizeof(line), "%d", mt->blue);
        Draw_Text(FONT_HUB_SCORE, cx + 40.0f, Text_Mid(FONT_HUB_SCORE, cy + 12.0f), Col_Alpha(COL_WHITE, mt->winner == 2 ? 1.0f : 0.5f), line, -1);
        bw = Caps_Width(FONT_HUB_SEASON, T(TXT_HUB_RED), 0.78f);
        Draw_Rect(cx - 40.0f - bw - 16.0f, cy - 42.0f - 5.0f, 10.0f, 10.0f, COL_RED);
        Draw_Caps(FONT_HUB_SEASON, cx - 40.0f - bw, cy - 42.0f, COL_WHITE, T(TXT_HUB_RED), 0.78f);
        Draw_Rect(cx + 40.0f, cy - 42.0f - 5.0f, 10.0f, 10.0f, COL_BLUE);
        Draw_Caps(FONT_HUB_SEASON, cx + 56.0f, cy - 42.0f, COL_WHITE, T(TXT_HUB_BLUE), 0.78f);
    } else if (mt->count == 2) {
        int a = mt->men[0].score >= mt->men[1].score ? 0 : 1;
        char clean[96];

        Server_Name(mt->men[0].raw, clean, sizeof(clean));

        SDL_snprintf(line, sizeof(line), "%d", mt->men[0].score);
        Draw_Text(FONT_HUB_SCORE, cx - 40.0f - Text_Width(FONT_HUB_SCORE, line, -1), Text_Mid(FONT_HUB_SCORE, cy + 12.0f),
                  Col_Alpha(COL_WHITE, a == 0 ? 1.0f : 0.5f), line, -1);
        SDL_snprintf(line, sizeof(line), "%d", mt->men[1].score);
        Draw_Text(FONT_HUB_SCORE, cx + 40.0f, Text_Mid(FONT_HUB_SCORE, cy + 12.0f), Col_Alpha(COL_WHITE, a == 1 ? 1.0f : 0.5f), line, -1);
        bw = SDL_min(HUB_CW * 0.5f - 80.0f, 320.0f);
        Draw_NameFit(FONT_HUB_SEASON, cx - 40.0f - SDL_min(bw, Text_Width(FONT_HUB_SEASON, clean, -1)), cy - 42.0f, COL_WHITE, mt->men[0].raw, 1.04f, bw);
        Draw_NameFit(FONT_HUB_SEASON, cx + 40.0f, cy - 42.0f, COL_WHITE, mt->men[1].raw, 1.04f, bw);
    } else if (Match_Team(mt, 0, list, SUB_MEDALS) > 0) {
        char clean[96];

        Server_Name(mt->men[list[0]].raw, clean, sizeof(clean));
        SDL_snprintf(line, sizeof(line), T(TXT_HUB_WINNER), clean);
        Hub_Center(FONT_HUB_PAGE, cx, cy, COL_WHITE, line);
    }
    y += cover + 24.0f;
    nsubs = 0;
    subs[nsubs++] = T(TXT_HUB_SUMMARY);
    subs[nsubs++] = T(TXT_HUB_WEAPONS);
    subs[nsubs++] = T(TXT_HUB_MEDALS);
    if (!SDL_strcasecmp(mt->mode, "ctf")) {
        subs[nsubs++] = T(TXT_HUB_FLAGS);
    }
    if (hubSub >= nsubs) {
        hubSub = SUB_SUMMARY;
    }
    Hub_Tabs(BTN_HUB_SUB_0, nsubs, subs, hubSub, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
    y += 20.0f + 24.0f;
    for (team = mt->teams ? 1 : 0; team <= (mt->teams ? 2 : 0); team++) {
        if (hubSub == SUB_SUMMARY) {
            y = Match_Table(y, team, sumLabels, 8, sumWidths, SUB_SUMMARY) + HUB_SECTION;
        } else if (hubSub == SUB_WEAPONS) {
            y = Match_Table(y, team, gunLabels, 6, gunWidths, SUB_WEAPONS) + HUB_SECTION;
        } else if (hubSub == SUB_MEDALS) {
            y = Match_Medals(y, team) + HUB_SECTION;
        } else {
            y = Match_Table(y, team, flagLabels, 5, flagWidths, SUB_FLAGS) + HUB_SECTION;
        }
    }
    return y - HUB_SECTION;
}

static int Hub_View(void) {
    return hubTab == HUB_MATCHES && hubMatchId[0] ? HUB_MATCH : hubTab == HUB_CLANS && hubClanSlug[0] ? HUB_CLAN : hubTab;
}

static const char* Demo_Owner(void) {
    if (!hubDemoWho[0] || (Club_On() && !SDL_strcmp(hubDemoWho, meProfile.steamId))) {
        return NULL;
    }
    if (Slot_Ready(&slotDemos) && hubDemos.status == PRO_READY && hubDemos.raw[0]) {
        return hubDemos.raw;
    }
    if (!SDL_strcmp(hubDemoWho, hubWho) && Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY) {
        return hubPlayer.raw;
    }
    return NULL;
}
