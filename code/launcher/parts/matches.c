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
        Draw_Round(HUB_IN + HUB_PAD + Caps_Width(FONT_HUB_SECTION, title, 0.8f) + 10.0f, y + HUB_PAD + 7.0f, 10.0f, 10.0f, 2.0f, team == 1 ? COL_RED : COL_BLUE);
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
                            Point_Text(line);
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
        Draw_Round(HUB_IN + HUB_PAD + Caps_Width(FONT_HUB_SECTION, title, 0.8f) + 10.0f, y + HUB_PAD + 7.0f, 10.0f, 10.0f, 2.0f, team == 1 ? COL_RED : COL_BLUE);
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

#define CMD_TIPS ((int)SDL_arraysize(cmdTips))

static command_t cmdTip[SDL_arraysize(cmdTips)];

static bool Cmd_Load(void) {
    static const int order[LANG_COUNT] = {LANG_EN, LANG_ES, LANG_PT, LANG_RU, LANG_DE, LANG_ZH, LANG_JA, LANG_UK};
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
        if (n < 5) {
            continue;
        }
        c->name = field[0];
        c->def = field[1];
        c->range = field[2];
        c->group = SDL_atoi(field[3]);
        for (i = 0; i < n - 4; i++) {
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
    return true;
}

static float Cmd_High(command_t* c, float w) {
    if (c->high <= 0.0f) {
        c->high = 52.0f + Para_Height(FONT_HUB_BIO, w - 32.0f, CMD_LINE, Cmd_Text(c));
    }
    return c->high;
}

static void Cmd_Range(const char* text, char* out, size_t size) {
    size_t n = 0;

    out[0] = '\0';
    while (*text && n + 8 < size) {
        if (*text == '|') {
            n = SDL_strlcat(out, " | ", size);
            text++;
        } else if (!SDL_strncmp(text, " to ", 4)) {
            n = SDL_strlcat(out, " \xe2\x80\x93 ", size);
            text += 4;
        } else {
            out[n++] = *text++;
            out[n] = '\0';
        }
    }
}

static void Cmd_Row(int index, const command_t* c, const char* copy, float x, float ry, float w, float h, bool last) {
    float hot = Hub_Hit(HIT_COMMAND, index, copy, x, ry, w, h), right = x + w - 16.0f, mid = ry + 24.0f, name;
    Uint32 pill = Col_Mix(tone.p3, tone.p4, hot);

    Hub_RowBack(x, ry + 3.0f, w, h - 6.0f, hot * 0.6f);
    if (c->def && c->def[0]) {
        const char* text = Text_Fit(FONT_HUB_BIO, c->def, w * 0.36f);
        float pw = SDL_max(Text_Width(FONT_HUB_BIO, text, -1) + 22.0f, 34.0f);

        right -= pw;
        Draw_Round(right, mid - 12.0f, pw, 24.0f, PILL, pill);
        Draw_Text(FONT_HUB_BIO, right + (pw - Text_Width(FONT_HUB_BIO, text, -1)) * 0.5f, Text_Mid(FONT_HUB_BIO, mid), tone.ink, text, -1);
        right -= 12.0f;
    }
    if (c->range && c->range[0]) {
        char range[96];

        Cmd_Range(c->range, range, sizeof(range));
        right -= Text_Width(FONT_HUB_BIO, range, -1);
        Draw_Text(FONT_HUB_BIO, right, Text_Mid(FONT_HUB_BIO, mid), tone.ink2, range, -1);
        right -= 12.0f;
    }
    name = Text_Width(FONT_SV_LIST, c->name, -1);
    Draw_Text(FONT_SV_LIST, x + 16.0f, Text_Mid(FONT_SV_LIST, mid), COL_WHITE, Text_Fit(FONT_SV_LIST, c->name, right - x - 16.0f), -1);
    if (hot > 0.0f && x + 16.0f + name + 30.0f < right) {
        Draw_CopyIcon(x + 16.0f + name + 14.0f, mid, Col_Alpha(tone.ink2, hot), Col_Mix(tone.p2, tone.p3, hot * 0.6f));
    }
    Draw_Para(FONT_HUB_BIO, x + 16.0f, ry + 38.0f, w - 32.0f, CMD_LINE, tone.ink2, Cmd_Text(c));
    if (!last) {
        Draw_Hair(x + 16.0f, ry + h - 1.0f, w - 32.0f, COL_RING);
    }
}

static void Cmd_Tips(void) {
    int i, k;

    for (i = 0; i < CMD_TIPS; i++) {
        cmdTip[i].name = cmdTips[i].name;
        cmdTip[i].def = cmdTips[i].value;
        for (k = 0; k < LANG_COUNT; k++) {
            cmdTip[i].text[k] = textsLang[k][cmdTips[i].tip];
        }
    }
}

static void Cmd_Count(int* counts, float w) {
    static int wasLang = -1;
    static float wasScale, wasWide;
    int i;

    if (wasLang != lang || wasScale != uiScale || wasWide != w) {
        wasLang = lang;
        wasScale = uiScale;
        wasWide = w;
        Cmd_Tips();
        for (i = 0; i < CMD_TIPS; i++) {
            cmdTip[i].high = 0.0f;
        }
        for (i = 0; i < cmdCount; i++) {
            cmdList[i].high = 0.0f;
        }
    }
    SDL_memset(counts, 0, sizeof(*counts) * CMD_GROUPS);
    counts[0] = cmdText[0] ? 0 : CMD_TIPS;
    for (i = 0; i < cmdCount; i++) {
        int group = cmdList[i].group;

        if (group > 0 && group < CMD_GROUPS && Cmd_Match(&cmdList[i])) {
            counts[group]++;
        }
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

static float Cmd_Rows(float y, float x, float w, bool draw) {
    bool tips = !cmdText[0] && cmdGroup == 0;
    command_t* list = tips ? cmdTip : cmdList;
    float h;
    int i, last = -1, count = tips ? CMD_TIPS : cmdCount;
    char copy[64];

    for (i = count - 1; draw && last < 0 && i >= 0; i--) {
        last = tips || (Cmd_Match(&list[i]) && (cmdText[0] || list[i].group == cmdGroup)) ? i : -1;
    }
    for (i = 0; i < count; i++) {
        command_t* c = &list[i];

        if (!tips && !(cmdText[0] ? Cmd_Match(c) : c->group == cmdGroup)) {
            continue;
        }
        h = Cmd_High(c, w);
        if (draw && Hub_Visible(y, h)) {
            if (tips) {
                SDL_snprintf(copy, sizeof(copy), "%s %s", c->name, c->def);
            } else {
                SDL_strlcpy(copy, c->name, sizeof(copy));
            }
            Cmd_Row(i, c, copy, x, y, w, h, i == last);
        }
        y += h;
    }
    return y;
}

static void Cmd_Groups(const int* names, const int* counts, float y) {
    char num[16];
    int i;

    for (i = 0; i < CMD_GROUPS; i++) {
        bool on = !cmdText[0] && cmdGroup == i;
        float top = y + (CMD_CAT + 6.0f) * (float)i, mid = top + CMD_CAT * 0.5f, hot = hubLive ? heat[BTN_HUB_MODE_0 + i] : 0.0f, nw;
        Uint32 ink = on ? COL_INK : Col_Mix(tone.ink2, tone.ink, hot);

        Draw_Round(HUB_IN, top, CMD_SIDE, CMD_CAT, BUTTON_R, on ? tone.ink : Col_Mix(tone.p2, tone.p3, hot));
        SDL_snprintf(num, sizeof(num), "%d", counts[i]);
        nw = counts[i] ? SDL_max(Text_Width(FONT_HUB_RANKSTAT, num, -1) + 16.0f, 32.0f) : 0.0f;
        Draw_Text(FONT_HUB_BIO, HUB_IN + 16.0f, Text_Mid(FONT_HUB_BIO, mid), ink, Text_Fit(FONT_HUB_BIO, T(names[i]), CMD_SIDE - 40.0f - nw), -1);
        if (counts[i]) {
            Draw_Round(HUB_IN + CMD_SIDE - 12.0f - nw, mid - 10.0f, nw, 20.0f, PILL, on ? Col_Alpha(COL_INK, 0.12f) : tone.p1);
            Hub_Center(FONT_HUB_RANKSTAT, HUB_IN + CMD_SIDE - 12.0f - nw * 0.5f, mid, ink, num);
        }
        Hub_Set(BTN_HUB_MODE_0 + i, HUB_IN, top, CMD_SIDE, CMD_CAT);
    }
}

static float Hub_CommandsView(float y) {
    static const int names[CMD_GROUPS] = {TXT_CMD_G0, TXT_CMD_G1, TXT_CMD_G2, TXT_CMD_G3, TXT_CMD_G4,
                                          TXT_CMD_G5, TXT_CMD_G6, TXT_CMD_G7, TXT_CMD_G8};
    float keep = hubClipTop, top = SDL_max(y - 4.0f, keep + 8.0f), from = top + FIND_H + 16.0f, card = y - 4.0f + FIND_H + 16.0f;
    float x = HUB_IN + CMD_SIDE + 16.0f, w = HUB_CW - CMD_SIDE - 16.0f, h, strip = SDL_max(card, from);
    int counts[CMD_GROUPS], shown = 0, i;
    char num[16];

    Cmd_Load();
    Cmd_Count(counts, w - 16.0f);
    for (i = 0; i < CMD_GROUPS; i++) {
        shown += cmdText[0] || i == cmdGroup ? counts[i] : 0;
    }
    h = HEAD_H + 16.0f + (shown ? Cmd_Rows(0.0f, x + 8.0f, w - 16.0f, false) : Hub_Empty(0.0f, 0.0f, w - HUB_PAD * 2.0f, T(TXT_CMD_EMPTY), false) + 32.0f);
    Hub_ClipFrom(from);
    Draw_Shadow(x, card, w, h, HUB_R, 0.3f);
    Draw_Round(x, card, w, h, HUB_R, tone.p2);
    Hub_ClipFrom(strip + HEAD_H);
    if (shown) {
        Cmd_Rows(card + HEAD_H + 8.0f, x + 8.0f, w - 16.0f, true);
    } else {
        Hub_Empty(x + HUB_PAD, card + HEAD_H + 24.0f, w - HUB_PAD * 2.0f, T(TXT_CMD_EMPTY), true);
    }
    Hub_ClipFrom(from);
    if (card < from) {
        Draw_Rect(x - 1.0f, from - 2.0f, w + 2.0f, HUB_R + 2.0f, tone.p1);
    }
    Draw_Strip(x, strip, w, tone.p3);
    SDL_snprintf(num, sizeof(num), "%d", shown);
    Draw_CapsFit(FONT_HUB_SECTION, x + HUB_PAD, strip + HEAD_H * 0.5f, tone.ink, cmdText[0] ? cmdText : T(names[cmdGroup]), 0.8f, w - HUB_PAD * 2.0f - 60.0f);
    Hub_Plain(FONT_HUB_ASIDE, x + w - HUB_PAD - Plain_Width(FONT_HUB_ASIDE, num, 1.2f), strip + HEAD_H * 0.5f, tone.ink2, num, 1.2f);
    Hub_ClipFrom(keep);
    Cmd_Groups(names, counts, from);
    Find_Box(top, HUB_CW, cmdText, T(TXT_CMD_FIND));
    return card + h + 24.0f;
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

    bw = Caps_Width(FONT_HUB_SEASON, T(TXT_HUB_BACK), 0.6f);
    Draw_Caps(FONT_HUB_SEASON, HUB_IN, y + 8.0f, Col_Mix(tone.ink2, tone.ink, hubLive ? heat[BTN_HUB_BACK] : 0.0f), T(TXT_HUB_BACK), 0.6f);
    Hub_Set(BTN_HUB_BACK, HUB_IN - 6.0f, y - 6.0f, bw + 12.0f, 28.0f);
    y += 32.0f;
    if (!Slot_Ready(&slotMatch) || mt->status != PRO_READY) {
        return Hub_Status(y, &slotMatch, TXT_HUB_FAILED);
    }
    y += 8.0f;
    if (!mt->counts) {
        int why = !SDL_strcmp(mt->why, "aborted") ? TXT_HUB_WHY_ABORTED : !SDL_strcmp(mt->why, "few") ? TXT_HUB_WHY_FEW : !SDL_strcmp(mt->why, "short") ? TXT_HUB_WHY_SHORT : TXT_HUB_WHY_RATED;
        float tw = Text_Width(FONT_HUB_GLOBEB, T(TXT_HUB_NOT_RATED), -1);

        Draw_Round(HUB_IN, y, HUB_CW, 40.0f, CELL_R, tone.p2);
        Hub_Plain(FONT_HUB_GLOBEB, HUB_IN + 16.0f, y + 20.0f, tone.ink, T(TXT_HUB_NOT_RATED), 0.0f);
        Hub_Plain(FONT_HUB_GLOBE, HUB_IN + 16.0f + tw, y + 20.0f, tone.ink2, T(why), 0.0f);
        y += 40.0f + 16.0f;
    }
    Hub_Shot(mt->map, HUB_IN, y, HUB_CW, cover, CARD_R, 1.0f);
    Draw_Round(HUB_IN, y, HUB_CW, cover, CARD_R, 0x00000094);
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
    Club_Tabs(BTN_HUB_SUB_0, nsubs, subs, hubSub, y);
    y += TABS_H;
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
