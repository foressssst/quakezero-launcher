static void Server_Name(const char* full, char* out, size_t size) {
    size_t n = 0;

    while (*full == ' ') {
        full++;
    }
    while (*full && n + 1 < size) {
        if (full[0] == '^' && full[1] && full[1] != '^') {
            full += 2;
            continue;
        }
        out[n++] = *full++;
    }
    while (n > 0 && out[n - 1] == ' ') {
        n--;
    }
    out[n] = '\0';
}

static int SDLCALL Servers_Thread(void* unused) {
    char seg[2048], raw[160];
    const char* p;
    const char* next;
    int n = 0, total = 0, i, j;
    bool local = false;

    (void)unused;
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_SERVERS") && !SDL_strcmp(SDL_getenv("LAUNCHER_SERVERS"), "falla")) {
        SDL_SetAtomicInt(&serversState, 3);
        Wake();
        return 0;
    }
    if (SDL_getenv("LAUNCHER_SERVERS")) {
        size_t size = 0;
        char* file = SDL_LoadFile(SDL_getenv("LAUNCHER_SERVERS"), &size);

        if (file) {
            SDL_strlcpy(serversText, file, sizeof(serversText));
            SDL_free(file);
            local = true;
        }
    }
#endif
    if (!local && !Http_Get(SERVERS_API, serversText, sizeof(serversText))) {
        SDL_SetAtomicInt(&serversState, 3);
        Wake();
        return 0;
    }
    for (p = strstr(serversText, "\"ip\""); p && n < SRV_MAX; p = next) {
        server_t* s = &serversNext[n];
        size_t len;

        next = strstr(p + 4, "\"ip\"");
        len = next ? (size_t)(next - p) : strlen(p);
        if (len >= sizeof(seg)) {
            len = sizeof(seg) - 1;
        }
        SDL_memcpy(seg, p, len);
        seg[len] = '\0';
        Json_Text(Json_Value(seg, "\"status\""), raw, sizeof(raw));
        if (SDL_strcmp(raw, "online")) {
            continue;
        }
        Json_Text(Json_Value(seg, "\"ip\""), raw, sizeof(raw));
        p = Json_Value(seg, "\"port\"");
        if (!raw[0] || !p) {
            continue;
        }
        SDL_snprintf(s->addr, sizeof(s->addr), "%s:%d", raw, SDL_atoi(p));
        Json_Text(Json_Value(seg, "\"name\""), raw, sizeof(raw));
        Server_Name(raw, s->name, sizeof(s->name));
        Json_Text(Json_Value(seg, "\"map\""), s->map, sizeof(s->map));
        Json_Text(Json_Value(seg, "\"gameType\""), s->mode, sizeof(s->mode));
        p = Json_Value(seg, "\"players\"");
        s->players = p ? SDL_atoi(p) : 0;
        p = Json_Value(seg, "\"maxplayers\"");
        s->max = p ? SDL_atoi(p) : 0;
        total += s->players;
        n++;
    }
    for (i = 1; i < n; i++) {
        server_t key = serversNext[i];

        for (j = i - 1; j >= 0 && serversNext[j].players < key.players; j--) {
            serversNext[j + 1] = serversNext[j];
        }
        serversNext[j + 1] = key;
    }
    serversNextCount = n;
    serversTotal = total;
    SDL_SetAtomicInt(&serversState, n > 0 ? 2 : 3);
    Wake();
    return 0;
}

static void Servers_Fetch(void) {
    int state = SDL_GetAtomicInt(&serversState);

    if (state == 1) {
        return;
    }
    if (serversThread) {
        SDL_WaitThread(serversThread, NULL);
        serversThread = NULL;
    }
    SDL_SetAtomicInt(&serversState, 1);
    serversWhen = SDL_GetTicks();
    serversThread = SDL_CreateThread(Servers_Thread, "servers", NULL);
    if (!serversThread) {
        SDL_SetAtomicInt(&serversState, 3);
    }
}

static const char* Json_End(const char* p) {
    int depth = 0;
    bool text = false;

    for (; *p; p++) {
        if (text) {
            if (*p == '\\' && p[1]) {
                p++;
            } else if (*p == '"') {
                text = false;
            }
        } else if (*p == '"') {
            text = true;
        } else if (*p == '{' || *p == '[') {
            depth++;
        } else if ((*p == '}' || *p == ']') && --depth == 0) {
            return p;
        }
    }
    return NULL;
}

static void Live_Extras(player_t* pl, char* seg) {
    char clan[512], raw[96];
    char* v = (char*)Json_Value(seg, "\"clan\"");
    const char* end;
    char* full;
    int i;

    pl->clan = false;
    pl->clanTag[0] = pl->clanPic[0] = '\0';
    if (v && *v == '{' && (end = Json_End(v)) != NULL) {
        size_t len = SDL_min((size_t)(end - v + 1), sizeof(clan) - 1);

        SDL_memcpy(clan, v, len);
        clan[len] = '\0';
        Json_Text(Json_Value(clan, "\"tag\""), raw, sizeof(raw));
        Server_Name(raw, pl->clanTag, sizeof(pl->clanTag));
        Json_Text(Json_Value(clan, "\"avatarUrl\""), pl->clanPic, sizeof(pl->clanPic));
        pl->clan = true;
        SDL_memset(v, ' ', (size_t)(end - v + 1));
    }
    Json_Text(Json_Value(seg, "\"avatar\""), pl->avatar, sizeof(pl->avatar));
    full = strstr(pl->avatar, "_full.");
    if (full && strlen(pl->avatar) + 3 < sizeof(pl->avatar)) {
        SDL_memmove(full + 8, full + 6, strlen(full + 6) + 1);
        SDL_memcpy(full, "_medium.", 8);
    }
    Json_Text(Json_Value(seg, "\"country\""), raw, sizeof(raw));
    pl->country[0] = '\0';
    if (SDL_strlen(raw) == 2) {
        for (i = 0; i < 2; i++) {
            pl->country[i] = (char)SDL_toupper((unsigned char)raw[i]);
        }
        pl->country[2] = '\0';
        if (pl->country[0] < 'A' || pl->country[0] > 'Z' || pl->country[1] < 'A' || pl->country[1] > 'Z') {
            pl->country[0] = '\0';
        }
    }
}

enum { PRO_LOADING, PRO_READY, PRO_MISSING, PRO_FAILED };

static bool Club_On(void) {
    return meProfile.status == PRO_READY && meProfile.linked;
}
enum { PRO_NONE, PRO_RANKED, PRO_PLACEMENT, PRO_INACTIVE };

static void Json_Cut(char* text, const char* key, char* out, size_t size) {
    char* v = (char*)Json_Value(text, key);
    const char* end;
    size_t len;

    out[0] = '\0';
    if (!v || *v != '{' || (end = Json_End(v)) == NULL) {
        return;
    }
    len = SDL_min((size_t)(end - v + 1), size - 1);
    SDL_memcpy(out, v, len);
    out[len] = '\0';
    SDL_memset(v, ' ', (size_t)(end - v + 1));
}

static float Json_Number(const char* text, const char* key, bool* have) {
    const char* p = Json_Value(text, key);

    if (p && *p == '"') {
        p++;
    }
    *have = p && ((*p >= '0' && *p <= '9') || *p == '-' || *p == '.');
    return *have ? (float)SDL_atof(p) : 0.0f;
}

static Uint32 Color_Hex(const char* text, Uint32 fallback) {
    Uint32 v = 0;
    int i;

    if (text[0] != '#' || SDL_strlen(text) < 7) {
        return fallback;
    }
    for (i = 1; i < 7; i++) {
        char c = (char)SDL_tolower((unsigned char)text[i]);

        if (c >= '0' && c <= '9') {
            v = v * 16 + (Uint32)(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            v = v * 16 + (Uint32)(c - 'a' + 10);
        } else {
            return fallback;
        }
    }
    return (v << 8) | 0xFF;
}

static void Site_Url(char* out, size_t size, const char* path) {
    if (path[0] == '/') {
        SDL_snprintf(out, size, SITE "%s", path);
    } else if (!SDL_strncmp(path, "https://", 8)) {
        SDL_strlcpy(out, path, size);
    } else {
        out[0] = '\0';
    }
}

static bool Steam_IdValid(const char* id) {
    int i;

    for (i = 0; id[i]; i++) {
        if (id[i] < '0' || id[i] > '9') {
            return false;
        }
    }
    return i == 17;
}

static void Identity_Line(const char* text, const char* steamId, char* avatar, size_t avatarSize, char* flag, size_t flagSize) {
    size_t n = SDL_strlen(steamId);
    const char* p = text;

    while (p && *p) {
        if (!SDL_strncmp(p, steamId, n) && p[n] == '\t') {
            char a[200], f[200];
            const char* q = p + n + 1;
            int i = 0;

            while (*q && *q != '\t' && i < (int)sizeof(a) - 1) {
                a[i++] = *q++;
            }
            a[i] = '\0';
            if (*q == '\t') {
                q++;
            }
            i = 0;
            while (*q && *q != '\t' && *q != '\r' && *q != '\n' && i < (int)sizeof(f) - 1) {
                f[i++] = *q++;
            }
            f[i] = '\0';
            if (a[0] == '/') {
                Site_Url(avatar, avatarSize, a);
            }
            if (flag && f[0] == '/') {
                Site_Url(flag, flagSize, f);
            }
            return;
        }
        p = SDL_strchr(p, '\n');
        if (p) {
            p++;
        }
    }
}

static void Live_Identity(player_t* list, int n) {
    char url[1600];
    char* text;
    size_t len;
    int i, ids = 0;

    len = SDL_strlcpy(url, SITE "/api/qz/identidad?steamIds=", sizeof(url));
    for (i = 0; i < n; i++) {
        if (list[i].steamId[0] && len + 20 < sizeof(url)) {
            len += (size_t)SDL_snprintf(url + len, sizeof(url) - len, "%s%s", ids ? "," : "", list[i].steamId);
            ids++;
        }
    }
    text = ids ? malloc(16384) : NULL;
    if (!text) {
        return;
    }
    if (Http_Get(url, text, 16384)) {
        for (i = 0; i < n; i++) {
            if (list[i].steamId[0]) {
                Identity_Line(text, list[i].steamId, list[i].avatar, sizeof(list[i].avatar), list[i].clanPic, sizeof(list[i].clanPic));
                list[i].clan |= list[i].clanPic[0] != '\0';
            }
        }
    }
    free(text);
}

enum { HUB_PROFILE, HUB_MATCHES, HUB_RANKING, HUB_SERVERS, HUB_MATCH, HUB_DEMOS, HUB_CLANS, HUB_CLAN, HUB_COMMANDS, HUB_NEWS, HUB_VIEWS };
enum { WHY_NONE, WHY_PLACEMENT, WHY_INACTIVE, WHY_BANNED };
enum { HIT_NONE, HIT_MATCH, HIT_PLAYER, HIT_SERVER, HIT_SERVER_JOIN, HIT_DEMO_PLAY, HIT_DEMO_GET, HIT_LOCAL_PLAY, HIT_CLAN, HIT_SERVER_FAV, HIT_SERVER_UP, HIT_SERVER_DOWN, HIT_DAY, HIT_COMMAND, HIT_SORT, HIT_LINK };
enum { ROLE_FOUNDER = 1, ROLE_DEV = 2, ROLE_ADMIN = 4, ROLE_MOD = 8 };
enum { SUB_SUMMARY, SUB_WEAPONS, SUB_MEDALS, SUB_FLAGS };

typedef struct {
    float acc;
    int hits, shots, damage;
    bool used;
} hubWeapon_t;

typedef struct {
    char id[48], map[32], mode[8], server[128], rival[96];
    int kills, deaths, elo, day, month;
    bool win, draw, counts;
} hubGame_t;

typedef struct {
    int status;
    char steamId[24], raw[128], avatar[200], banner[200], flag[200], clanName[96], title[128], country[4];
    char bio[600];
    char badge[HUB_BADGES][160], link[2][128];
    Uint32 titleColor;
    int hue, sinceMonth, sinceYear, roles, badges, coverX, coverY;
    bool clan, registered;
    rates_t rates;
} hubPlayer_t;

typedef struct {
    int status;
    rates_t rates;
} qlRates_t;

typedef struct {
    char raw[96];
    int year, month;
} qlName_t;

typedef struct {
    int status, count;
    qlName_t names[QL_NAMES];
} qlNames_t;

typedef struct {
    int status;
    char addr[64];
} qlWhere_t;

typedef struct {
    int count;
    short value[HUB_ELO_MAX], change[HUB_ELO_MAX];
    char date[HUB_ELO_MAX][16];
} eloLine_t;

static void Line_Add(eloLine_t* e, int value, int change, const char* date) {
    if (e->count == HUB_ELO_MAX) {
        SDL_memmove(e->value, e->value + 1, sizeof(e->value) - sizeof(e->value[0]));
        SDL_memmove(e->change, e->change + 1, sizeof(e->change) - sizeof(e->change[0]));
        SDL_memmove(e->date, e->date + 1, sizeof(e->date) - sizeof(e->date[0]));
        e->count--;
    }
    e->value[e->count] = (short)value;
    e->change[e->count] = (short)change;
    SDL_strlcpy(e->date[e->count], date, sizeof(e->date[0]));
    e->count++;
}

typedef struct {
    int status;
    int elo, wins, losses, draws, rank, total, left, minGames, played, why;
    bool haveRating, closed, haveRank;
    int kills, deaths, lastAlive, clutches;
    bool haveClutch;
    char favMap[32];
    int weaponCount, weaponOrder[9];
    hubWeapon_t weapons[9];
    int medalCount, medalOrder[16], medal[16];
    eloLine_t line;
    int gameCount;
    hubGame_t games[HUB_RECENT];
} hubStats_t;

typedef struct {
    int status;
    int page, pages, total, count;
    hubGame_t games[HUB_PAGE];
} hubGames_t;

typedef struct {
    char steamId[24], raw[96], avatar[200], clanPic[200], country[4], clanTag[24];
    int team, kills, deaths, score, damage, elo, eloChange, aim;
    int medal[16], flags[5];
    float perf;
    bool havePerf, clan, switched;
    hubWeapon_t weapons[9];
} hubMan_t;

typedef struct {
    int status;
    char map[32], mode[8], title[200], why[8];
    int red, blue, winner, count;
    bool teams, counts, aborted;
    hubMan_t men[HUB_MEN];
} hubMatch_t;

typedef struct {
    char steamId[24], raw[96], avatar[200], clanPic[200], country[4], clanTag[24], banner[200];
    int rating, games, winRate, rank, lastAlive, clutches, counted;
    float kd;
    bool inactive, clan, haveWin, haveLast, haveClutch;
} hubRank_t;

typedef struct {
    int status;
    int total, count;
    hubRank_t rows[HUB_RANK_PAGE];
} hubRanking_t;

typedef struct {
    char carpeta[24], archivo[128], local[128], match[48], map[32], mode[8], server[128], day[12], hour[8];
    char steamId[24], raw[96], avatar[200], clanPic[200], country[4], clanTag[24];
    int bytes, result, hi, lo;
    bool spec, score, clan, have;
} hubDemo_t;

typedef struct {
    int status;
    int page, pages, total, count;
    char raw[96];
    hubDemo_t demos[HUB_DEMO_PAGE];
} hubDemos_t;

typedef struct {
    char slug[64], name[96], tag[24], avatar[200], country[4];
    int elo, members, rank;
    float kd;
    bool ranked;
} hubClan_t;

typedef struct {
    int status, count;
    hubClan_t clans[HUB_CLAN_MAX];
} hubClans_t;

typedef struct {
    char steamId[24], raw[96], avatar[200], clanPic[200], banner[200], country[4];
    int role, rating, rank, left, why;
    bool clan;
} hubMember_t;

typedef struct {
    char id[48], map[32], mode[8], server[128], first[96], second[96];
    char steamIds[4][24];
    int faces, people, ours, theirs, day, month;
    bool win, draw;
} hubClanGame_t;

typedef struct {
    int status, count, elo, played, wins, members, rank, total, founder, star, gameCount, sinceMonth, sinceYear;
    char slug[64], name[96], tag[24], avatar[200], banner[200], about[600], country[4], title[128];
    char founderId[24], founderRaw[96], founderAvatar[200];
    Uint32 titleColor;
    hubMember_t men[HUB_CLAN_MEN];
    hubClanGame_t games[HUB_CLAN_GAMES];
} hubClanPage_t;

typedef struct {
    char steamId[24], raw[96], avatar[200], clanPic[200];
    bool clan;
} hubFound_t;

typedef struct {
    int status, count;
    hubFound_t players[HUB_FOUND_MAX];
} hubFind_t;

typedef struct {
    int kind, index, head;
    float y, h;
} found_t;

typedef struct {
    SDL_Thread* thread;
    SDL_AtomicInt state;
    char want[128], busy[128], have[128];
    void (*load)(const char* key, void* out);
    void* next;
    void* shown;
    size_t size;
    const char* name;
    Uint64 at;
    bool again;
} slot_t;

typedef struct {
    int kind, index;
    char id[48];
} hubHit_t;

typedef struct {
    Uint32 p1, p2, p3, p4, ink, ink2, gold;
} tone_t;

static const char* const hubModeName[HUB_MODES] = {"CA", "Duel", "CTF", "FFA", "TDM", "AD", "FT", "DOM"};
static const int hubRankModes[HUB_RANK_MODES] = {0, 2, 1, 4, 3};
static const int hubClanModes[5] = {0, 1, 4, 2, 3};
static const int hubDemoModes[HUB_DEMO_MODES] = {0, 1, 2, 4, 3, 7};
static const char* const hubSeasonId[HUB_SEASONS] = {"s1", "s2", "s3"};
static const char* const hubWeaponKey[9] = {"RG", "RL", "PG", "SG", "LG", "GL", "MG", "HMG", "GT"};
static const char* const hubWeaponName[9] = {"Railgun",          "Rocket Launcher", "Plasma Gun",        "Shotgun", "Lightning Gun",
                                             "Grenade Launcher", "Machine Gun",     "Heavy Machine Gun", "Gauntlet"};
static const char* const hubWeaponIcon[9] = {"/weapons/railgun.png", "/weapons/rocket.png",     "/weapons/plasma.png",
                                             "/weapons/shotgun.png", "/weapons/lightning.png",  "/weapons/grenade.png",
                                             "/weapons/machinegun.png", "/weapons/hmg.png",     "/gauntlet.png"};
static const int hubMatchWeapons[5] = {1, 4, 0, 3, 6};
static const char* const hubMedalKey[16] = {"accuracy",  "assists", "captures", "combokill", "defends", "excellent",  "firstfrag", "headshot",
                                            "humiliation", "impressive", "midair", "perfect", "perforated", "quadgod", "rampage", "revenge"};
static const char* const hubMedalName[16] = {"Accuracy", "Assist", "Capture", "Combo Kill", "Defense", "Excellent", "First Frag", "Headshot",
                                             "Humiliation", "Impressive", "Midair", "Perfect", "Perforated", "Quad God", "Rampage", "Revenge"};
static const char* const hubMedalIcon[16] = {
    "/medals/medal_accuracy.png",  "/medals/medal_assist.png",     "/medals/medal_capture.png", "/medals/medal_combokill.png",
    "/medals/medal_defense.png",   "/medals/medal_excellent.png",  "/medals/medal_firstfrag.png", "/medals/medal_headshot.png",
    "/medals/medal_gauntlet.png",  "/medals/medal_impressive.png", "/medals/medal_midair.png",  "/medals/medal_perfect.png",
    "/medals/medal_perforated.png", "/medals/medal_quadgod.png",   "/medals/medal_rampage.png", "/medals/medal_revenge.png"};
static const int hubMatchMedals[16] = {9, 5, 0, 3, 7, 10, 15, 6, 11, 12, 8, 1, 2, 4, 13, 14};
static const char* const hubTierImage[8] = {"/tiers/tier_gran_maestro@128.png", "/tiers/tier_elite@128.png", "/tiers/tier_1@128.png",
                                            "/tiers/tier_2@128.png", "/tiers/tier_3@128.png", "/tiers/tier_4@128.png",
                                            "/tiers/tier_5@128.png", "/tiers/tier_6@128.png"};
static const int hubTierMin[8] = {2500, 2250, 2000, 1800, 1600, 1400, 1200, 0};
static const struct {
    const char* code;
    int text;
} hubCountries[] = {
    {"CL", TXT_COUNTRY_CL}, {"AR", TXT_COUNTRY_AR}, {"BR", TXT_COUNTRY_BR}, {"PE", TXT_COUNTRY_PE}, {"CO", TXT_COUNTRY_CO}, {"MX", TXT_COUNTRY_MX},
    {"VE", TXT_COUNTRY_VE}, {"EC", TXT_COUNTRY_EC}, {"UY", TXT_COUNTRY_UY}, {"PY", TXT_COUNTRY_PY}, {"BO", TXT_COUNTRY_BO}, {"CR", TXT_COUNTRY_CR},
    {"PA", TXT_COUNTRY_PA}, {"GT", TXT_COUNTRY_GT}, {"HN", TXT_COUNTRY_HN}, {"SV", TXT_COUNTRY_SV}, {"NI", TXT_COUNTRY_NI}, {"DO", TXT_COUNTRY_DO},
    {"CU", TXT_COUNTRY_CU}, {"PR", TXT_COUNTRY_PR}, {"ES", TXT_COUNTRY_ES}, {"US", TXT_COUNTRY_US}, {"CA", TXT_COUNTRY_CA}, {"GB", TXT_COUNTRY_GB},
    {"DE", TXT_COUNTRY_DE}, {"FR", TXT_COUNTRY_FR}, {"IT", TXT_COUNTRY_IT}, {"PT", TXT_COUNTRY_PT}, {"RU", TXT_COUNTRY_RU}, {"CN", TXT_COUNTRY_CN},
    {"JP", TXT_COUNTRY_JP}, {"KR", TXT_COUNTRY_KR}, {"AU", TXT_COUNTRY_AU}, {"NZ", TXT_COUNTRY_NZ}, {"SE", TXT_COUNTRY_SE}, {"NO", TXT_COUNTRY_NO},
    {"FI", TXT_COUNTRY_FI}, {"DK", TXT_COUNTRY_DK}, {"NL", TXT_COUNTRY_NL}, {"BE", TXT_COUNTRY_BE}, {"PL", TXT_COUNTRY_PL}, {"UA", TXT_COUNTRY_UA},
    {"CZ", TXT_COUNTRY_CZ}, {"AT", TXT_COUNTRY_AT}, {"CH", TXT_COUNTRY_CH}, {"IE", TXT_COUNTRY_IE}, {"ZA", TXT_COUNTRY_ZA}, {"IN", TXT_COUNTRY_IN},
    {"PH", TXT_COUNTRY_PH}, {"TH", TXT_COUNTRY_TH}, {"MY", TXT_COUNTRY_MY}, {"SG", TXT_COUNTRY_SG}, {"ID", TXT_COUNTRY_ID}, {"VN", TXT_COUNTRY_VN},
    {"TR", TXT_COUNTRY_TR}, {"IL", TXT_COUNTRY_IL}, {"SA", TXT_COUNTRY_SA}, {"AE", TXT_COUNTRY_AE}, {"EG", TXT_COUNTRY_EG}};
static const char* const hubMaps[][2] = {
    {"theedge", "The Edge"},           {"hellsgateredux", "Hellsgate Redux"}, {"hellsgate", "Hellsgate"},
    {"hiddenfortress", "Hidden Fortress"}, {"campgrounds", "Campgrounds"},  {"wintercampgrounds", "Winter Campgrounds"},
    {"almostlost", "Almost Lost"},     {"furiousheights", "Furious Heights"}, {"houseofdecay", "House of Decay"},
    {"deepinside", "Deep Inside"},     {"wintersedge", "Winter's Edge"},   {"bloodrun", "Blood Run"},
    {"longestyard", "Longest Yard"},   {"arenagate", "Arena Gate"},        {"blackcathedral", "Black Cathedral"},
    {"brimstoneabbey", "Brimstone Abbey"}, {"cannedheat", "Canned Heat"},  {"coldwar", "Cold War"},
    {"deadandgone", "Dead and Gone"},  {"devilish", "Devilish"},           {"dreadfulplace", "Dreadful Place"},
    {"electrichead", "Electric Head"}, {"evilplayground", "Evil Playground"}, {"falloutbunker", "Fallout Bunker"},
    {"focalpoint", "Focal Point"},     {"grimdungeons", "Grim Dungeons"},  {"industrialrevolution", "Industrial Revolution"},
    {"innersanctums", "Inner Sanctums"}, {"japanesecastles", "Japanese Castles"}, {"lostworld", "Lost World"},
    {"midlifecrisis", "Midlife Crisis"}, {"namelessplace", "Nameless Place"}, {"powerstation", "Power Station"},
    {"provinggrounds", "Proving Grounds"}, {"seamsandbolts", "Seams and Bolts"}, {"shiningforces", "Shining Forces"},
    {"silentnight", "Silent Night"},   {"spacechamber", "Space Chamber"},  {"spillway", "Spillway"},
    {"terminalheights", "Terminal Heights"}, {"theatreofpain", "Theatre of Pain"}, {"thedukesgarden", "The Duke's Garden"},
    {"theepicenter", "The Epicenter"}, {"threestory", "Three Story"},      {"troubledwaters", "Troubled Waters"},
    {"useandabuse", "Use and Abuse"},  {"verticalvengeance", "Vertical Vengeance"}, {"windowpain", "Window Pain"}};

static void Hub_LoadPlayer(const char* key, void* out);
static void Hub_LoadStats(const char* key, void* out);
static void Hub_LoadGames(const char* key, void* out);
static void Hub_LoadMatch(const char* key, void* out);
static void Hub_LoadRanking(const char* key, void* out);
static void Hub_LoadDemos(const char* key, void* out);

static hubPlayer_t hubPlayer, hubPlayerNext;
static hubStats_t hubStats, hubStatsNext;
static hubGames_t hubGames, hubGamesNext;
static hubMatch_t hubMatch, hubMatchNext;
static hubRanking_t hubRank, hubRankNext;
static slot_t slotPlayer = {NULL, {0}, "", "", "", Hub_LoadPlayer, &hubPlayerNext, &hubPlayer, sizeof(hubPlayer), "hubplayer"};
static slot_t slotStats = {NULL, {0}, "", "", "", Hub_LoadStats, &hubStatsNext, &hubStats, sizeof(hubStats), "hubstats"};
static slot_t slotGames = {NULL, {0}, "", "", "", Hub_LoadGames, &hubGamesNext, &hubGames, sizeof(hubGames), "hubgames"};
static slot_t slotMatch = {NULL, {0}, "", "", "", Hub_LoadMatch, &hubMatchNext, &hubMatch, sizeof(hubMatch), "hubmatch"};
static slot_t slotRank = {NULL, {0}, "", "", "", Hub_LoadRanking, &hubRankNext, &hubRank, sizeof(hubRank), "hubrank"};
static hubDemos_t hubDemos, hubDemosNext, hubProDemos, hubProDemosNext;
static slot_t slotDemos = {NULL, {0}, "", "", "", Hub_LoadDemos, &hubDemosNext, &hubDemos, sizeof(hubDemos), "hubdemos"};
static slot_t slotProDemos = {NULL, {0}, "", "", "", Hub_LoadDemos, &hubProDemosNext, &hubProDemos, sizeof(hubProDemos), "hubprodemos"};
static void Hub_LoadClans(const char* key, void* out);
static void Hub_LoadClan(const char* key, void* out);
static void Hub_LoadFind(const char* key, void* out);
static void Hub_LoadRates(const char* key, void* out);
static void Hub_LoadNames(const char* key, void* out);
static void Hub_LoadWhere(const char* key, void* out);
static void Url_Escape(const char* in, char* out, size_t size);
static hubClans_t hubClans, hubClansNext;
static hubClanPage_t hubClan, hubClanNext;
static hubFind_t hubFind, hubFindNext;
static slot_t slotClans = {NULL, {0}, "", "", "", Hub_LoadClans, &hubClansNext, &hubClans, sizeof(hubClans), "hubclans"};
static slot_t slotClan = {NULL, {0}, "", "", "", Hub_LoadClan, &hubClanNext, &hubClan, sizeof(hubClan), "hubclan"};
static slot_t slotFind = {NULL, {0}, "", "", "", Hub_LoadFind, &hubFindNext, &hubFind, sizeof(hubFind), "hubfind"};
static qlRates_t qlMine, qlMineNext, qlSeen, qlSeenNext;
static slot_t slotMine = {NULL, {0}, "", "", "", Hub_LoadRates, &qlMineNext, &qlMine, sizeof(qlMine), "qlmine"};
static slot_t slotSeen = {NULL, {0}, "", "", "", Hub_LoadRates, &qlSeenNext, &qlSeen, sizeof(qlSeen), "qlseen"};
static qlNames_t qlNames, qlNamesNext;
static qlWhere_t qlWhere, qlWhereNext;
static slot_t slotNames = {NULL, {0}, "", "", "", Hub_LoadNames, &qlNamesNext, &qlNames, sizeof(qlNames), "qlnames"};
static slot_t slotWhere = {NULL, {0}, "", "", "", Hub_LoadWhere, &qlWhereNext, &qlWhere, sizeof(qlWhere), "qlwhere"};
static slot_t* const hubSlots[14] = {&slotPlayer, &slotStats, &slotGames, &slotMatch, &slotRank, &slotDemos, &slotProDemos, &slotClans, &slotClan, &slotFind, &slotMine, &slotSeen, &slotNames, &slotWhere};
static char hubClanSlug[64], findText[64], findAsk[64];
static int hubClanFrom = HUB_CLANS;
static int hubClansMode, hubClanMode;
static void Find_Poll(void);
static Uint64 findAt;
static bool findTyping;
static found_t seekHit[SEEK_ROWS + 1];
static int foundCount;
static void Seek_Pics(void);
static bool hubOpen, hubFonts;
static int hubTab, hubMode, hubSeason = HUB_SEASONS - 1, hubGamesMode, hubPage = 1, hubRankMode, hubRankPage = 1, hubSub, hubHitCount;
static int hubDemoMode, hubDemoPage = 1;
static char hubDemoWho[24];
static Uint64 localAt;
static bool hubDemoLocal = true;
static bool hubClub;
static float hubHeat, hubGoal[HUB_VIEWS], hubView[HUB_VIEWS], hubMost[HUB_VIEWS], hubPull[HUB_VIEWS], hubSwap = 1.0f, hubHue = 1.0f;
static float hubBarTop, hubBarTrack, hubBarThumb, hubBarGrab;
static int hubBarView = -1;
static int hubShown = -1;
static Uint32 hubHueBody = COL_P1, hubWasBody = COL_P1;
static Uint32 hubHueStrip = COL_P2, hubWasStrip = COL_P2;
static char hubWho[24], hubMatchId[48];
static hubHit_t hubHits[HUB_ROWS];
static tone_t tone;

static void Hub_Pics(void);
static void Hub_Shots(void);
static void Back_Poll(void);
static float Hub_ProDemos(float y);
static const char* Map_Title(const char* map);
static void Box_Open(const server_t* s);
static void Box_Show(const server_t* s, bool foreign);
static void Srv_Build(void);
static void World_Want(Uint64 every);
static void Ping_Want(Uint64 every);
static int Srv_Club(const char* addr);

static SDL_Thread* hubFontThread;
static SDL_AtomicInt hubFontState;
static bool hubFontsTried;
static SDL_Surface* hubSheets[FONT_COUNT - FONT_HUB_FIRST];
static int hubFontNext;

static int SDLCALL Hub_FontThread(void* unused) {
    int i;

    (void)unused;
    for (i = FONT_HUB_FIRST; i < FONT_COUNT; i++) {
        fonts[i].face = fontFaces[i];
        hubSheets[i - FONT_HUB_FIRST] = Font_Sheet(&fonts[i], &faceInfo[fontFaces[i]], fontSizes[i] * uiScale, true, i >= FONT_HUB_SCORE ? 127 : 255);
    }
    SDL_SetAtomicInt(&hubFontState, 2);
    Wake();
    return 0;
}

static void Hub_FontsStart(void) {
    if (!fontsReady || hubFontThread || hubFontsTried || SDL_GetAtomicInt(&hubFontState)) {
        return;
    }
    SDL_SetAtomicInt(&hubFontState, 1);
    hubFontThread = SDL_CreateThread(Hub_FontThread, "hubfonts", NULL);
    if (!hubFontThread) {
        Hub_FontThread(NULL);
    }
}

static bool Hub_FontPut(void) {
    static bool bad;

    if (hubFontsTried || SDL_GetAtomicInt(&hubFontState) != 2) {
        return false;
    }
    if (hubFontNext < FONT_COUNT - FONT_HUB_FIRST) {
        bad |= !Font_Upload(&fonts[FONT_HUB_FIRST + hubFontNext], hubSheets[hubFontNext]);
        hubSheets[hubFontNext++] = NULL;
        return true;
    }
    hubFontsTried = true;
    hubFonts = !bad;
    return false;
}

static bool Hub_FontsReady(void) {
    if (!hubFontsTried) {
        Hub_FontsStart();
        if (hubFontThread) {
            SDL_WaitThread(hubFontThread, NULL);
            hubFontThread = NULL;
        }
        while (Hub_FontPut()) {
        }
    }
    return hubFonts;
}

static const char* Json_Array(const char* text, const char* key, const char** end) {
    const char* v = Json_Value(text, key);

    if (!v || *v != '[') {
        return NULL;
    }
    *end = Json_End(v);
    return *end ? v + 1 : NULL;
}

static const char* Json_Item(const char* p, const char* end, char* out, size_t size) {
    const char* e;
    size_t len;

    while (p && p < end && *p != '{') {
        p++;
    }
    if (!p || p >= end || (e = Json_End(p)) == NULL || e > end) {
        return NULL;
    }
    len = SDL_min((size_t)(e - p + 1), size - 1);
    SDL_memcpy(out, p, len);
    out[len] = '\0';
    return e + 1;
}

static int Json_Int(const char* text, const char* key, bool* have) {
    bool dummy;
    float v = Json_Number(text, key, have ? have : &dummy);

    return (int)SDL_floorf(v + 0.5f);
}

static bool Json_True(const char* text, const char* key) {
    const char* v = Json_Value(text, key);

    return v && !SDL_strncmp(v, "true", 4);
}

static void Country_Code(const char* text, char* out) {
    char value[16];
    int i;

    Json_Text(Json_Value(text, "\"countryCode\""), value, sizeof(value));
    out[0] = '\0';
    if (SDL_strlen(value) == 2 && SDL_isalpha((unsigned char)value[0]) && SDL_isalpha((unsigned char)value[1])) {
        for (i = 0; i < 2; i++) {
            out[i] = (char)SDL_toupper((unsigned char)value[i]);
        }
        out[2] = '\0';
    }
}

static bool Iso_Local(const char* iso, SDL_DateTime* out) {
    SDL_DateTime dt;
    SDL_Time t;

    SDL_zero(dt);
    if (SDL_sscanf(iso, "%d-%d-%dT%d:%d:%d", &dt.year, &dt.month, &dt.day, &dt.hour, &dt.minute, &dt.second) != 6) {
        return false;
    }
    return SDL_DateTimeToTime(&dt, &t) && SDL_TimeToDateTime(t, out, true);
}

static void Hub_Game(const char* item, hubGame_t* g) {
    char value[64];
    SDL_DateTime dt;

    Json_Text(Json_Value(item, "\"matchId\""), g->id, sizeof(g->id));
    Json_Text(Json_Value(item, "\"map\""), g->map, sizeof(g->map));
    Json_Text(Json_Value(item, "\"gameType\""), g->mode, sizeof(g->mode));
    Json_Text(Json_Value(item, "\"serverName\""), g->server, sizeof(g->server));
    if (!g->server[0]) {
        SDL_strlcpy(g->server, "Quake Club", sizeof(g->server));
    }
    Json_Text(Json_Value(item, "\"opponent\""), g->rival, sizeof(g->rival));
    g->kills = Json_Int(item, "\"kills\"", NULL);
    g->deaths = Json_Int(item, "\"deaths\"", NULL);
    g->elo = Json_Int(item, "\"eloChange\"", NULL);
    Json_Text(Json_Value(item, "\"result\""), value, sizeof(value));
    g->win = !SDL_strcasecmp(value, "win");
    g->draw = !SDL_strcasecmp(value, "draw");
    Json_Text(Json_Value(item, "\"gameStatus\""), value, sizeof(value));
    g->counts = !Json_Value(item, "\"isRated\":false") && !Json_True(item, "\"isAborted\"") && (!value[0] || !SDL_strcmp(value, "SUCCESS"));
    Json_Text(Json_Value(item, "\"playedAt\""), value, sizeof(value));
    g->month = 0;
    if (Iso_Local(value, &dt) && dt.month >= 1 && dt.month <= 12) {
        g->day = dt.day;
        g->month = dt.month;
    }
}

static int Mode_Index(const char* id) {
    int i;

    for (i = 0; i < HUB_MODES; i++) {
        if (!SDL_strcasecmp(id, hubModeId[i])) {
            return i;
        }
    }
    return -1;
}

static bool Lang_Comma(void) {
    return lang == LANG_EN || lang == LANG_ZH || lang == LANG_JA;
}

static void Point_Text(char* out) {
    char* point = Lang_Comma() ? NULL : SDL_strchr(out, '.');

    if (point) {
        *point = ',';
    }
}

static void Num_Text(int n, char* out, size_t size) {
    char digits[24];
    char mark = lang == LANG_RU || lang == LANG_UK ? ' ' : Lang_Comma() ? ',' : '.';
    int len, i, k = 0;

    SDL_snprintf(digits, sizeof(digits), "%d", n < 0 ? -n : n);
    len = (int)SDL_strlen(digits);
    if (n < 0 && size > 1) {
        out[k++] = '-';
    }
    for (i = 0; i < len && k < (int)size - 2; i++) {
        if (i && (len - i) % 3 == 0) {
            out[k++] = mark;
        }
        out[k++] = digits[i];
    }
    out[k] = '\0';
}

static int Tier_Of(int elo) {
    int i;

    for (i = 0; i < 7; i++) {
        if (elo >= hubTierMin[i]) {
            return i;
        }
    }
    return 7;
}

static void Rates_Read(const char* text, rates_t* r) {
    char item[1024], value[32];
    const char *end, *p = Json_Array(text, "\"ratings\"", &end);
    int m;

    while ((p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        Json_Text(Json_Value(item, "\"gameType\""), value, sizeof(value));
        m = Mode_Index(value);
        if (m >= 0) {
            r->rating[m] = Json_Int(item, "\"rating\"", &r->rated[m]);
            r->games[m] = Json_Int(item, "\"games\"", NULL);
            r->wins[m] = Json_Int(item, "\"wins\"", NULL);
            r->losses[m] = Json_Int(item, "\"losses\"", NULL);
            r->draws[m] = Json_Int(item, "\"draws\"", NULL);
        }
    }
}

#ifdef LAUNCHER_SHOT
static bool Shot_Text(const char* option, char* text, size_t size) {
    const char* path = SDL_getenv(option);
    size_t n = 0;
    char* data = path && path[0] ? SDL_LoadFile(path, &n) : NULL;

    text[0] = '\0';
    if (data) {
        SDL_strlcpy(text, data, size);
        SDL_free(data);
    }
    return n > 0;
}

#endif

static bool Stats_Fetch(const char* option, const char* path, const char* id, char* text, int size) {
    char url[96];

#ifdef LAUNCHER_SHOT
    const char* from = SDL_getenv(option);

    if (!from || SDL_strcmp(from, "red")) {
        return Shot_Text(option, text, (size_t)size);
    }
#else
    (void)option;
#endif
    SDL_strlcpy(url, QLSTATS, sizeof(url));
    SDL_snprintf(url + SDL_strlen(url), sizeof(url) - SDL_strlen(url), path, id);
    return Http_Get(url, text, size);
}

static void Name_Key(const char* raw, char* out, size_t size) {
    size_t n = 0;

    for (; *raw && n + 1 < size; raw++) {
        if (raw[0] == '^' && raw[1] >= '0' && raw[1] <= '9') {
            raw++;
        } else if ((unsigned char)*raw >= 0x80 || SDL_isalnum((unsigned char)*raw)) {
            out[n++] = (char)SDL_tolower((unsigned char)*raw);
        }
    }
    out[n] = '\0';
}

static bool Name_Older(const qlName_t* a, const qlName_t* b) {
    return a->year != b->year ? a->year < b->year : a->month < b->month;
}

static void Names_Add(qlNames_t* q, const char* raw, int year, int month) {
    qlName_t add;
    char key[96], other[96];
    int i, at;

    Name_Key(raw, key, sizeof(key));
    if (!raw[0] || !SDL_strcmp(key, "anonymous")) {
        return;
    }
    SDL_strlcpy(add.raw, raw, sizeof(add.raw));
    add.year = year;
    add.month = month;
    for (i = 0; i < q->count; i++) {
        Name_Key(q->names[i].raw, other, sizeof(other));
        if (key[0] ? !SDL_strcmp(key, other) : !SDL_strcmp(raw, q->names[i].raw)) {
            if (!Name_Older(&q->names[i], &add)) {
                return;
            }
            q->count--;
            SDL_memmove(&q->names[i], &q->names[i + 1], (size_t)(q->count - i) * sizeof(q->names[0]));
            break;
        }
    }
    for (at = 0; at < q->count && !Name_Older(&q->names[at], &add); at++) {
    }
    if (at >= QL_NAMES) {
        return;
    }
    q->count = SDL_min(q->count + 1, QL_NAMES);
    SDL_memmove(&q->names[at + 1], &q->names[at], (size_t)(q->count - at - 1) * sizeof(q->names[0]));
    q->names[at] = add;
}

static void Hub_LoadNames(const char* key, void* out) {
    qlNames_t* q = out;
    char* text = malloc(HUB_TEXT);
    const char* p;

    q->status = PRO_FAILED;
    if (!text || !Stats_Fetch("LAUNCHER_QLNOMBRES", "/aliases/%s.json", key, text, HUB_TEXT)) {
        free(text);
        return;
    }
    q->status = PRO_MISSING;
    for (p = text; (p = strstr(p, "\"nick\"")) != NULL; p += 6) {
        const char *v = Json_Value(p, "\"nick\""), *next = strstr(p + 6, "\"nick\""), *made = strstr(p, "\"created\"");
        char raw[96], day[16];
        int year = 0, month = 0;

        if (!v || *v != '"') {
            continue;
        }
        Json_Text(v, raw, sizeof(raw));
        if (made && (!next || made < next)) {
            Json_Text(Json_Value(made, "\"created\""), day, sizeof(day));
            if (SDL_sscanf(day, "%d-%d", &year, &month) != 2) {
                year = month = 0;
            }
        }
        Names_Add(q, raw, year, month);
    }
    q->status = q->count ? PRO_READY : PRO_MISSING;
    free(text);
}

static void Hub_LoadWhere(const char* key, void* out) {
    qlWhere_t* q = out;
    char text[512];

    q->status = PRO_FAILED;
    if (!Stats_Fetch("LAUNCHER_QLDONDE", "/api/player/%s/locate", key, text, sizeof(text))) {
        return;
    }
    q->status = PRO_MISSING;
    if (Json_True(text, "\"ok\"")) {
        Json_Text(Json_Value(text, "\"server\""), q->addr, sizeof(q->addr));
        if (Fr_Addr(q->addr)) {
            q->status = PRO_READY;
        } else {
            q->addr[0] = '\0';
        }
    }
}

static void Hub_LoadRates(const char* key, void* out) {
    qlRates_t* q = out;
    char text[4096], item[256], name[16];
    int m;

    q->status = PRO_FAILED;
    if (!Stats_Fetch("LAUNCHER_QLSTATS", "/glicko/%s", key, text, sizeof(text)) || !Json_Value(text, "\"players\"")) {
        return;
    }
    q->status = PRO_MISSING;
    for (m = 0; m < HUB_MODES; m++) {
        SDL_snprintf(name, sizeof(name), "\"%s\"", hubModeId[m]);
        Json_Cut(text, name, item, sizeof(item));
        q->rates.games[m] = Json_Int(item, "\"games\"", NULL);
        q->rates.rating[m] = Json_Int(item, "\"r\"", &q->rates.rated[m]);
        q->rates.spread[m] = Json_Int(item, "\"rd\"", NULL);
        q->rates.rated[m] &= q->rates.games[m] > 0;
        if (q->rates.rated[m]) {
            q->status = PRO_READY;
        }
    }
}

static void Player_Honors(const char* text, hubPlayer_t* pl) {
    static const char* const roles[4] = {"\"founder\"", "\"dev\"", "\"admin\"", "\"mod\""};
    char item[1024], value[200];
    const char *p, *end;
    int i;

    p = Json_Array(text, "\"roles\"", &end);
    for (i = 0; p && i < 4; i++) {
        const char* found = SDL_strstr(p, roles[i]);

        pl->roles |= found && found < end ? 1 << i : 0;
    }
    p = Json_Array(text, "\"badges\"", &end);
    while (pl->badges < HUB_BADGES && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        Json_Text(Json_Value(item, "\"imageUrl\""), value, sizeof(value));
        if (value[0] == '/' && SDL_strlen(value) < sizeof(pl->badge[0])) {
            SDL_strlcpy(pl->badge[pl->badges++], value, sizeof(pl->badge[0]));
        }
    }
    pl->coverX = SDL_clamp(Json_Int(text, "\"bannerOffsetX\"", NULL), -2000, 2000);
    pl->coverY = SDL_clamp(Json_Int(text, "\"bannerOffsetY\"", NULL), -2000, 2000);
}

static void Hub_LoadPlayer(const char* key, void* out) {
    hubPlayer_t* pl = out;
    char url[256], sub[2048], value[256];
    char* text = malloc(HUB_TEXT);
    SDL_DateTime dt;
    bool have;
    long code;
    int hue;

    pl->status = PRO_FAILED;
    pl->hue = -1;
    SDL_strlcpy(pl->steamId, key, sizeof(pl->steamId));
    if (!text) {
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/player/%s", key);
    if (!Http_Ask(url, NULL, text, HUB_TEXT, &code) || !Json_Value(text, "\"steamId\"")) {
        pl->status = code == 404 ? PRO_MISSING : PRO_FAILED;
        free(text);
        return;
    }
    Player_Honors(text, pl);
    Json_Cut(text, "\"clan\"", sub, sizeof(sub));
    pl->clan = sub[0] != '\0';
    if (pl->clan) {
        Json_Text(Json_Value(sub, "\"name\""), pl->clanName, sizeof(pl->clanName));
        Json_Text(Json_Value(sub, "\"avatarUrl\""), value, sizeof(value));
        Site_Url(pl->flag, sizeof(pl->flag), value);
    }
    Json_Cut(text, "\"title\"", sub, sizeof(sub));
    pl->titleColor = COL_WHITE;
    if (sub[0]) {
        Json_Text(Json_Value(sub, "\"title\""), pl->title, sizeof(pl->title));
        Json_Text(Json_Value(sub, "\"titleColor\""), value, sizeof(value));
        pl->titleColor = Color_Hex(value, COL_WHITE);
    }
    Json_Cut(text, "\"profileExtras\"", sub, sizeof(sub));
    if (sub[0]) {
        Json_Text(Json_Value(sub, "\"bio\""), pl->bio, sizeof(pl->bio));
        Json_Text(Json_Value(sub, "\"youtube\""), pl->link[0], sizeof(pl->link[0]));
        Json_Text(Json_Value(sub, "\"twitch\""), pl->link[1], sizeof(pl->link[1]));
    }
    Rates_Read(text, &pl->rates);
    Json_Text(Json_Value(text, "\"coloredName\""), pl->raw, sizeof(pl->raw));
    if (!pl->raw[0]) {
        Json_Text(Json_Value(text, "\"username\""), pl->raw, sizeof(pl->raw));
    }
    Json_Text(Json_Value(text, "\"avatar\""), value, sizeof(value));
    Site_Url(pl->avatar, sizeof(pl->avatar), value);
    Json_Text(Json_Value(text, "\"banner\""), value, sizeof(value));
    Site_Url(pl->banner, sizeof(pl->banner), value);
    Country_Code(text, pl->country);
    if (!pl->country[0]) {
        SDL_strlcpy(pl->country, "CL", sizeof(pl->country));
    }
    Json_Text(Json_Value(text, "\"createdAt\""), value, sizeof(value));
    pl->sinceMonth = 0;
    if (Iso_Local(value, &dt) && dt.month >= 1 && dt.month <= 12) {
        pl->sinceMonth = dt.month;
        pl->sinceYear = dt.year;
    }
    pl->registered = !Json_Value(text, "\"isRegistered\":false");
    hue = Json_Int(text, "\"profileHueEfectivo\"", &have);
    if (!have) {
        hue = Json_Int(text, "\"profileHue\"", &have);
    }
    pl->hue = have ? hue : -1;
    SDL_snprintf(url, sizeof(url), SITE "/api/qz/identidad?steamIds=%s", key);
    if (Http_Get(url, text, HUB_TEXT)) {
        Identity_Line(text, key, pl->avatar, sizeof(pl->avatar), pl->clan ? pl->flag : NULL, sizeof(pl->flag));
    }
    pl->status = PRO_READY;
    free(text);
}

static void Hub_LoadStats(const char* key, void* out) {
    hubStats_t* st = out;
    char id[24], mode[8], season[8], url[256], sub[8192], item[4096], value[64];
    char* text = malloc(HUB_TEXT);
    const char *p, *end;
    bool have;
    int i;

    st->status = PRO_FAILED;
    if (!text || SDL_sscanf(key, "%23[^|]|%7[^|]|%7s", id, mode, season) != 3) {
        free(text);
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/rankings/player/%s?gameType=%s&season=%s", id, mode, season);
    if (Http_Get(url, text, HUB_TEXT)) {
        st->rank = Json_Int(text, "\"rank\"", &st->haveRank);
        st->total = Json_Int(text, "\"totalPlayers\"", NULL);
        st->minGames = Json_Int(text, "\"minGames\"", &have);
        if (!have) {
            st->minGames = 5;
        }
        st->left = Json_Int(text, "\"gamesRemaining\"", NULL);
        st->played = Json_Int(text, "\"totalGames\"", NULL);
        st->closed = Json_True(text, "\"seasonCerrada\"");
        st->elo = Json_Int(text, "\"elo\"", &st->haveRating);
        st->haveRating = st->haveRating && st->closed;
        st->wins = Json_Int(text, "\"wins\"", NULL);
        st->losses = Json_Int(text, "\"losses\"", NULL);
        st->draws = Json_Int(text, "\"draws\"", NULL);
        Json_Text(Json_Value(text, "\"motivo\""), value, sizeof(value));
        st->why = !SDL_strcmp(value, "posicionamiento") ? WHY_PLACEMENT
                  : !SDL_strcmp(value, "inactivo")      ? WHY_INACTIVE
                  : !SDL_strcmp(value, "baneado")       ? WHY_BANNED
                                                        : WHY_NONE;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/stats/%s?gameType=%s&season=%s", id, mode, season);
    if (!Http_Get(url, text, HUB_TEXT)) {
        free(text);
        return;
    }
    if (Json_True(text, "\"success\"")) {
        Json_Cut(text, "\"player\"", sub, sizeof(sub));
        Json_Text(Json_Value(sub, "\"favoriteMap\""), st->favMap, sizeof(st->favMap));
        if (!SDL_strcmp(st->favMap, "N/A")) {
            st->favMap[0] = '\0';
        }
        Json_Cut(text, "\"overallStats\"", sub, sizeof(sub));
        st->kills = Json_Int(sub, "\"totalKills\"", NULL);
        st->deaths = Json_Int(sub, "\"totalDeaths\"", NULL);
        st->lastAlive = Json_Int(sub, "\"ultimoEnPie\"", &st->haveClutch);
        st->clutches = Json_Int(sub, "\"clutches\"", NULL);
        Json_Cut(text, "\"weaponStats\"", sub, sizeof(sub));
        p = sub[0] ? sub + 1 : NULL;
        while (p && *p) {
            const char* q = SDL_strchr(p, '"');
            const char* e;
            char name[8];
            int k = 0;

            if (!q) {
                break;
            }
            q++;
            while (*q && *q != '"' && k < (int)sizeof(name) - 1) {
                name[k++] = *q++;
            }
            name[k] = '\0';
            q = SDL_strchr(q, '{');
            if (!q || (e = Json_End(q)) == NULL) {
                break;
            }
            for (i = 0; i < 9; i++) {
                if (!SDL_strcmp(name, hubWeaponKey[i]) && st->weaponCount < 9) {
                    size_t len = SDL_min((size_t)(e - q + 1), sizeof(item) - 1);

                    SDL_memcpy(item, q, len);
                    item[len] = '\0';
                    st->weapons[i].acc = Json_Number(item, "\"accuracy\"", &have);
                    st->weapons[i].shots = Json_Int(item, "\"totalShots\"", NULL);
                    st->weapons[i].used = true;
                    st->weaponOrder[st->weaponCount++] = i;
                }
            }
            p = e + 1;
        }
        Json_Cut(text, "\"medals\"", sub, sizeof(sub));
        for (i = 0; sub[0] && i < 16; i++) {
            char k[24];

            SDL_snprintf(k, sizeof(k), "\"%s\"", hubMedalKey[i]);
            st->medal[i] = Json_Int(sub, k, NULL);
            if (st->medal[i] > 0) {
                int j = st->medalCount++;

                while (j > 0 && st->medal[st->medalOrder[j - 1]] < st->medal[i]) {
                    st->medalOrder[j] = st->medalOrder[j - 1];
                    j--;
                }
                st->medalOrder[j] = i;
            }
        }
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/players/%s/matches?gameType=%s&season=%s", id, mode, season);
    if (Http_Get(url, text, HUB_TEXT) && Json_True(text, "\"success\"")) {
        p = Json_Array(text, "\"matches\"", &end);
        while (st->gameCount < HUB_RECENT && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
            Hub_Game(item, &st->games[st->gameCount++]);
        }
    }
    if (SDL_strcmp(season, "s1")) {
        SDL_snprintf(url, sizeof(url), SITE "/api/players/%s/elo-history?gameType=%s&all=true&season=%s", id, mode, season);
        if (Http_Get(url, text, HUB_TEXT)) {
            p = Json_Array(text, "\"history\"", &end);
            while ((p = Json_Item(p, end, item, sizeof(item))) != NULL) {
                char date[16];

                Json_Text(Json_Value(item, "\"date\""), date, sizeof(date));
                Line_Add(&st->line, Json_Int(item, "\"eloAfter\"", NULL), Json_Int(item, "\"change\"", NULL), date);
            }
        }
    }
    st->status = PRO_READY;
    free(text);
}

static void Hub_LoadGames(const char* key, void* out) {
    hubGames_t* gs = out;
    char id[24], mode[8], url[256], item[4096];
    char* text = malloc(HUB_TEXT);
    const char *p, *end;
    int page;

    gs->status = PRO_FAILED;
    if (!text || SDL_sscanf(key, "%23[^|]|%7[^|]|%d", id, mode, &page) != 3) {
        free(text);
        return;
    }
    if (SDL_strcmp(mode, "todo")) {
        SDL_snprintf(url, sizeof(url), SITE "/api/players/%s/matches?page=%d&gameType=%s", id, page, mode);
    } else {
        SDL_snprintf(url, sizeof(url), SITE "/api/players/%s/matches?page=%d", id, page);
    }
    if (Http_Get(url, text, HUB_TEXT) && Json_Value(text, "\"success\"")) {
        p = Json_Array(text, "\"matches\"", &end);
        while (gs->count < HUB_PAGE && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
            Hub_Game(item, &gs->games[gs->count++]);
        }
        gs->total = Json_Int(text, "\"total\"", NULL);
        gs->pages = Json_Int(text, "\"totalPages\"", NULL);
        gs->page = page;
        gs->status = PRO_READY;
    }
    free(text);
}

static void Hub_Identities(char* text, int size, int count, char (*ids)[24], char (*avatars)[200], char (*flags)[200], const bool* clans,
                           size_t stride) {
    char url[2048];
    size_t len = SDL_strlcpy(url, SITE "/api/qz/identidad?steamIds=", sizeof(url));
    int i, n = 0;

    for (i = 0; i < count; i++) {
        const char* id = (const char*)ids + stride * (size_t)i;

        if (id[0] && len + 20 < sizeof(url)) {
            len += (size_t)SDL_snprintf(url + len, sizeof(url) - len, "%s%s", n ? "," : "", id);
            n++;
        }
    }
    if (!n || !Http_Get(url, text, size)) {
        return;
    }
    for (i = 0; i < count; i++) {
        const char* id = (const char*)ids + stride * (size_t)i;
        char* avatar = (char*)avatars + stride * (size_t)i;
        char* flag = (char*)flags + stride * (size_t)i;
        const bool* clan = (const bool*)((const char*)clans + stride * (size_t)i);

        if (id[0]) {
            Identity_Line(text, id, avatar, 200, *clan ? flag : NULL, 200);
        }
    }
}

static void Hub_Faces(char* text, int size, hubMatch_t* mt) {
    char body[2048], key[40], value[300];
    size_t len = SDL_strlcpy(body, "{\"steamIds\":[", sizeof(body));
    int i, n = 0;

    for (i = 0; i < mt->count; i++) {
        if (Steam_IdValid(mt->men[i].steamId) && len + 24 < sizeof(body)) {
            len += (size_t)SDL_snprintf(body + len, sizeof(body) - len, "%s\"%s\"", n ? "," : "", mt->men[i].steamId);
            n++;
        }
    }
    SDL_strlcat(body, "]}", sizeof(body));
    if (!n || !Http_Post(SITE "/api/players/batch", body, text, size)) {
        return;
    }
    for (i = 0; i < mt->count; i++) {
        const char* p;

        if (!Steam_IdValid(mt->men[i].steamId)) {
            continue;
        }
        SDL_snprintf(key, sizeof(key), "\"%s\":{", mt->men[i].steamId);
        p = SDL_strstr(text, key);
        if (!p) {
            continue;
        }
        Json_Text(Json_Value(p + SDL_strlen(key), "\"avatar\""), value, sizeof(value));
        if (value[0] == '/' || !SDL_strncmp(value, "https://", 8)) {
            Site_Url(mt->men[i].avatar, sizeof(mt->men[i].avatar), value);
        }
    }
}

static void Hub_LoadMatch(const char* key, void* out) {
    hubMatch_t* mt = out;
    char url[256], sub[16384], item[16384], part[4096], value[160], server[128], status[32];
    char* text = malloc(HUB_TEXT);
    const char *p, *end;
    SDL_DateTime dt;
    bool have;
    long code;
    int i;

    mt->status = PRO_FAILED;
    if (!text) {
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/matches/%s", key);
    if (!Http_Ask(url, NULL, text, HUB_TEXT, &code) || !Json_True(text, "\"success\"")) {
        mt->status = code == 404 ? PRO_MISSING : PRO_FAILED;
        free(text);
        return;
    }
    Json_Cut(text, "\"match\"", sub, sizeof(sub));
    Json_Text(Json_Value(sub, "\"map\""), mt->map, sizeof(mt->map));
    Json_Text(Json_Value(sub, "\"gameType\""), mt->mode, sizeof(mt->mode));
    Json_Text(Json_Value(sub, "\"serverName\""), server, sizeof(server));
    mt->red = Json_Int(sub, "\"team1Score\"", NULL);
    mt->blue = Json_Int(sub, "\"team2Score\"", NULL);
    mt->winner = Json_Int(sub, "\"winner\"", &have);
    if (!have) {
        mt->winner = -1;
    }
    mt->aborted = Json_True(sub, "\"isAborted\"");
    Json_Text(Json_Value(sub, "\"gameStatus\""), status, sizeof(status));
    mt->counts = !Json_Value(sub, "\"isRated\":false") && !mt->aborted && (!status[0] || !SDL_strcmp(status, "SUCCESS"));
    SDL_strlcpy(mt->why, mt->aborted ? "aborted" : !SDL_strcmp(status, "TOO_FEW_PLAYERS") ? "few" : !SDL_strcmp(status, "TOO_SHORT") ? "short" : "rated",
                sizeof(mt->why));
    Json_Text(Json_Value(sub, "\"playedAt\""), value, sizeof(value));
    {
        const char* name = mt->map;
        char clock[16] = "";

        for (i = 0; i < (int)SDL_arraysize(hubMaps); i++) {
            if (!SDL_strcasecmp(mt->map, hubMaps[i][0])) {
                name = hubMaps[i][1];
            }
        }
        if (Iso_Local(value, &dt)) {
            SDL_snprintf(clock, sizeof(clock), "%02d:%02d", dt.hour, dt.minute);
        }
        SDL_snprintf(mt->title, sizeof(mt->title), "%s%s%s%s%s", server, server[0] && name[0] ? " | " : "", name, clock[0] ? " | " : "", clock);
    }
    mt->teams = SDL_strstr(text, "\"team1\":[") && SDL_strstr(text, "\"team2\":[");
    p = Json_Array(text, "\"all\"", &end);
    while (mt->count < HUB_MEN && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        hubMan_t* man = &mt->men[mt->count++];
        const char *w, *wend;
        int hits = 0, fired = 0, sum = 0;

        Json_Cut(item, "\"clan\"", part, sizeof(part));
        man->clan = part[0] != '\0';
        if (man->clan) {
            Json_Text(Json_Value(part, "\"tag\""), man->clanTag, sizeof(man->clanTag));
            Json_Text(Json_Value(part, "\"avatarUrl\""), value, sizeof(value));
            Site_Url(man->clanPic, sizeof(man->clanPic), value);
        }
        Json_Cut(item, "\"medals\"", part, sizeof(part));
        for (i = 0; part[0] && i < 16; i++) {
            char k[24];

            SDL_snprintf(k, sizeof(k), "\"%s\"", hubMedalKey[i]);
            man->medal[i] = Json_Int(part, k, NULL);
        }
        w = Json_Array(item, "\"weapons\"", &wend);
        while ((w = Json_Item(w, wend, part, sizeof(part))) != NULL) {
            Json_Text(Json_Value(part, "\"weapon\""), value, sizeof(value));
            for (i = 0; i < 9; i++) {
                if (!SDL_strcmp(value, hubWeaponKey[i])) {
                    man->weapons[i].hits = Json_Int(part, "\"hits\"", NULL);
                    man->weapons[i].shots = Json_Int(part, "\"shots\"", NULL);
                    man->weapons[i].damage = Json_Int(part, "\"damage\"", NULL);
                    man->weapons[i].acc = Json_Number(part, "\"accuracy\"", &have);
                    man->weapons[i].used = man->weapons[i].shots > 0;
                    hits += man->weapons[i].hits;
                    fired += man->weapons[i].shots;
                    sum += man->weapons[i].damage;
                }
            }
        }
        Json_Text(Json_Value(item, "\"steamId\""), man->steamId, sizeof(man->steamId));
        Json_Text(Json_Value(item, "\"playerName\""), man->raw, sizeof(man->raw));
        man->team = Json_Int(item, "\"team\"", NULL);
        man->kills = Json_Int(item, "\"kills\"", NULL);
        man->deaths = Json_Int(item, "\"deaths\"", NULL);
        man->score = Json_Int(item, "\"score\"", NULL);
        man->damage = sum ? sum : Json_Int(item, "\"damageDealt\"", NULL);
        man->aim = fired ? (int)SDL_floorf((float)hits * 100.0f / (float)fired + 0.5f) : 0;
        man->perf = Json_Number(item, "\"performance\"", &man->havePerf);
        man->eloChange = Json_Int(item, "\"eloChange\"", NULL);
        man->elo = Json_Int(item, "\"eloAfter\"", &have);
        if (!have || !man->elo) {
            man->elo = Json_Int(item, "\"eloBefore\"", NULL);
        }
        man->flags[0] = Json_Int(item, "\"flagsCaptured\"", NULL);
        man->flags[1] = Json_Int(item, "\"flagsReturned\"", NULL);
        man->flags[2] = Json_Int(item, "\"flagPicks\"", NULL);
        man->flags[3] = Json_Int(item, "\"flagDrops\"", NULL);
        man->flags[4] = Json_Int(item, "\"carrierTakedowns\"", NULL);
        man->switched = SDL_strstr(item, "switchedTeam\\\":true") != NULL;
        Country_Code(item, man->country);
    }
    Hub_Faces(text, HUB_TEXT, mt);
    Hub_Identities(text, HUB_TEXT, mt->count, &mt->men[0].steamId, &mt->men[0].avatar, &mt->men[0].clanPic, &mt->men[0].clan, sizeof(hubMan_t));
    mt->status = PRO_READY;
    free(text);
}

static void Hub_LoadRanking(const char* key, void* out) {
    hubRanking_t* rk = out;
    char mode[8], url[256], item[4096], value[200], raw[96];
    char* text = malloc(HUB_TEXT);
    const char *p, *end;
    bool have;
    int page;

    rk->status = PRO_FAILED;
    if (!text || SDL_sscanf(key, "%7[^|]|%d", mode, &page) != 2) {
        free(text);
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/rankings?gameType=%s&perPage=%d&offset=%d", mode, HUB_RANK_PAGE, (page - 1) * HUB_RANK_PAGE);
    if (!Http_Get(url, text, HUB_TEXT) || !Json_True(text, "\"success\"")) {
        free(text);
        return;
    }
    p = Json_Array(text, "\"rankings\"", &end);
    while (rk->count < HUB_RANK_PAGE && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        hubRank_t* r = &rk->rows[rk->count++];

        Json_Text(Json_Value(item, "\"steamId\""), r->steamId, sizeof(r->steamId));
        Json_Text(Json_Value(item, "\"username\""), r->raw, sizeof(r->raw));
        Json_Text(Json_Value(item, "\"avatar\""), value, sizeof(value));
        Site_Url(r->avatar, sizeof(r->avatar), value);
        r->rating = Json_Int(item, "\"rating\"", NULL);
        r->games = Json_Int(item, "\"totalGames\"", NULL);
        r->winRate = Json_Int(item, "\"winRate\"", &r->haveWin);
        r->rank = Json_Int(item, "\"rank\"", NULL);
        r->inactive = Json_True(item, "\"isInactive\"");
        r->kd = Json_Number(item, "\"avgKD\"", &have);
        r->lastAlive = Json_Int(item, "\"ultimoEnPie\"", &r->haveLast);
        r->clutches = Json_Int(item, "\"clutches\"", &r->haveClutch);
        r->counted = Json_Int(item, "\"partidasMedidas\"", NULL);
        Country_Code(item, r->country);
        Json_Text(Json_Value(item, "\"clanTag\""), raw, sizeof(raw));
        Server_Name(raw, r->clanTag, sizeof(r->clanTag));
        r->clan = r->clanTag[0] != '\0';
        Json_Text(Json_Value(item, "\"clanAvatarUrl\""), value, sizeof(value));
        Site_Url(r->clanPic, sizeof(r->clanPic), value);
        Json_Text(Json_Value(item, "\"banner\""), r->banner, sizeof(r->banner));
        if (r->banner[0] != '/') {
            r->banner[0] = '\0';
        }
    }
    rk->total = Json_Int(text, "\"totalCount\"", NULL);
    Hub_Identities(text, HUB_TEXT, rk->count, &rk->rows[0].steamId, &rk->rows[0].avatar, &rk->rows[0].clanPic, &rk->rows[0].clan, sizeof(hubRank_t));
    rk->status = PRO_READY;
    free(text);
}

static void Clan_Pic(char* out, size_t size, const char* id, const char* value) {
    Uint32 hash = 2166136261u;
    const char* c;

    for (c = id; *c; c++) {
        if (!SDL_isalnum((unsigned char)*c) && *c != '_' && *c != '-') {
            out[0] = '\0';
            return;
        }
    }
    if (!id[0] || (value[0] != '/' && SDL_strncmp(value, "https://", 8))) {
        out[0] = '\0';
        return;
    }
    for (c = value; *c; c++) {
        hash = (hash ^ (unsigned char)*c) * 16777619u;
    }
    SDL_snprintf(out, size, SITE "/api/qz/imagen/bandera/%s-%08x.png", id, (unsigned)hash);
}

static void Hub_LoadClans(const char* key, void* out) {
    hubClans_t* cs = out;
    char url[256], mode[8], item[4096], value[200], slug[64], id[80];
    char* text = malloc(HUB_TEXT);
    const char *p, *end;
    bool have;
    int i;

    cs->status = PRO_FAILED;
    if (!text) {
        return;
    }
    SDL_strlcpy(mode, key, sizeof(mode));
    for (i = 0; mode[i]; i++) {
        mode[i] = (char)SDL_toupper((unsigned char)mode[i]);
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/rankings/clans?gameType=%s&limit=%d", mode, HUB_CLAN_MAX);
    if (!Http_Get(url, text, HUB_TEXT) || !Json_True(text, "\"success\"") || (p = Json_Array(text, "\"clans\"", &end)) == NULL) {
        free(text);
        return;
    }
    while (cs->count < HUB_CLAN_MAX && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        hubClan_t* c = &cs->clans[cs->count];

        Json_Text(Json_Value(item, "\"slug\""), c->slug, sizeof(c->slug));
        if (!c->slug[0]) {
            continue;
        }
        Json_Text(Json_Value(item, "\"name\""), c->name, sizeof(c->name));
        Json_Text(Json_Value(item, "\"tag\""), c->tag, sizeof(c->tag));
        Country_Code(item, c->country);
        c->elo = Json_Int(item, "\"avgElo\"", NULL);
        c->members = Json_Int(item, "\"members\"", NULL);
        c->kd = Json_Number(item, "\"avgKd\"", &have);
        c->ranked = !Json_Value(item, "\"isRanked\":false");
        c->rank = Json_Int(item, "\"rank\"", NULL);
        if (c->rank <= 0) {
            c->rank = cs->count + 1;
        }
        cs->count++;
    }
    if (Http_Get(SITE "/api/clans?sort=elo&limit=100", text, HUB_TEXT) && (p = Json_Array(text, "\"clans\"", &end)) != NULL) {
        while ((p = Json_Item(p, end, item, sizeof(item))) != NULL) {
            Json_Text(Json_Value(item, "\"slug\""), slug, sizeof(slug));
            Json_Text(Json_Value(item, "\"id\""), id, sizeof(id));
            Json_Text(Json_Value(item, "\"avatarUrl\""), value, sizeof(value));
            for (i = 0; i < cs->count; i++) {
                if (!SDL_strcmp(cs->clans[i].slug, slug)) {
                    Clan_Pic(cs->clans[i].avatar, sizeof(cs->clans[i].avatar), id, value);
                }
            }
        }
    }
    cs->status = PRO_READY;
    free(text);
}

static int Clan_Role(const char* role) {
    return !SDL_strcasecmp(role, "FOUNDER") ? 0 : !SDL_strcasecmp(role, "ADMIN") ? 1 : !SDL_strcasecmp(role, "MODERATOR") ? 3 : 2;
}

static void Clan_Rank(char* text, hubClanPage_t* cp, const char* mode) {
    char url[256], item[4096], slug[64];
    const char *p, *end;
    int n = 0;

    cp->rank = cp->total = 0;
    SDL_snprintf(url, sizeof(url), SITE "/api/rankings/clans?gameType=%s&limit=1000", mode);
    if (!Http_Get(url, text, HUB_TEXT) || (p = Json_Array(text, "\"clans\"", &end)) == NULL) {
        return;
    }
    while ((p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        n++;
        Json_Text(Json_Value(item, "\"slug\""), slug, sizeof(slug));
        if (!cp->rank && !SDL_strcmp(slug, cp->slug)) {
            cp->rank = n;
        }
    }
    if (cp->rank) {
        cp->total = n;
    }
}

static void Clan_Games(char* text, hubClanPage_t* cp, const char* slug, const char* mode) {
    char url[320], item[8192], who[2048], value[96], plain[96];
    const char *p, *end, *q, *qend;
    SDL_DateTime dt;
    int n;

    cp->gameCount = 0;
    SDL_snprintf(url, sizeof(url), SITE "/api/clans/slug/%s/partidas?gameType=%s", slug, mode);
    if (!Http_Get(url, text, HUB_TEXT) || (p = Json_Array(text, "\"partidas\"", &end)) == NULL) {
        return;
    }
    while (cp->gameCount < HUB_CLAN_GAMES && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        hubClanGame_t* g = &cp->games[cp->gameCount];
        const char* v;

        SDL_zero(*g);
        Json_Text(Json_Value(item, "\"matchId\""), g->id, sizeof(g->id));
        Json_Text(Json_Value(item, "\"mapa\""), g->map, sizeof(g->map));
        Json_Text(Json_Value(item, "\"modo\""), g->mode, sizeof(g->mode));
        Json_Text(Json_Value(item, "\"servidor\""), g->server, sizeof(g->server));
        v = Json_Value(item, "\"marcador\"");
        if (!v || SDL_sscanf(v, "[%d , %d", &g->ours, &g->theirs) != 2) {
            g->ours = g->theirs = 0;
        }
        v = Json_Value(item, "\"gano\"");
        g->win = v && !SDL_strncmp(v, "true", 4);
        g->draw = !v || !SDL_strncmp(v, "null", 4);
        Json_Text(Json_Value(item, "\"fecha\""), value, sizeof(value));
        if (Iso_Local(value, &dt) && dt.month >= 1 && dt.month <= 12) {
            g->day = dt.day;
            g->month = dt.month;
        }
        n = 0;
        q = Json_Array(item, "\"jugadores\"", &qend);
        while (q && (q = Json_Item(q, qend, who, sizeof(who))) != NULL) {
            if (n < 4) {
                Json_Text(Json_Value(who, "\"steamId\""), g->steamIds[n], sizeof(g->steamIds[n]));
            }
            if (n < 2) {
                Json_Text(Json_Value(who, "\"username\""), plain, sizeof(plain));
                Server_Name(plain, n ? g->second : g->first, sizeof(g->first));
            }
            n++;
        }
        g->faces = SDL_min(n, 4);
        g->people = n;
        cp->gameCount++;
    }
}

static void Hub_LoadClan(const char* key, void* out) {
    hubClanPage_t* cp = out;
    char url[320], name[64], slug[192], mode[8], item[16384], value[200], role[24], id[80], sub[4096];
    char* text = malloc(HUB_TEXT);
    const char *p, *end, *pl, *r;
    SDL_DateTime dt;
    bool have;
    int i;

    cp->status = PRO_FAILED;
    cp->founder = cp->star = -1;
    if (!text || SDL_sscanf(key, "%63[^|]|%7s", name, mode) != 2) {
        free(text);
        return;
    }
    Url_Escape(name, slug, sizeof(slug));
    SDL_snprintf(url, sizeof(url), SITE "/api/clans/slug/%s?gameType=%s", slug, mode);
    if (!Http_Get(url, text, HUB_TEXT) || !Json_True(text, "\"success\"")) {
        free(text);
        return;
    }
    SDL_strlcpy(cp->slug, name, sizeof(cp->slug));
    Json_Cut(text, "\"founder\"", sub, sizeof(sub));
    Json_Text(Json_Value(sub, "\"steamId\""), cp->founderId, sizeof(cp->founderId));
    Json_Text(Json_Value(sub, "\"username\""), cp->founderRaw, sizeof(cp->founderRaw));
    Json_Text(Json_Value(text, "\"name\""), cp->name, sizeof(cp->name));
    Json_Text(Json_Value(text, "\"tag\""), cp->tag, sizeof(cp->tag));
    Json_Text(Json_Value(text, "\"description\""), cp->about, sizeof(cp->about));
    Json_Text(Json_Value(text, "\"avatarUrl\""), value, sizeof(value));
    Json_Text(Json_Value(text, "\"id\""), id, sizeof(id));
    Clan_Pic(cp->avatar, sizeof(cp->avatar), id, value);
    Json_Text(Json_Value(text, "\"bannerUrl\""), value, sizeof(value));
    cp->banner[0] = '\0';
    if (value[0] == '/') {
        SDL_strlcpy(cp->banner, value, sizeof(cp->banner));
    }
    Country_Code(text, cp->country);
    cp->elo = Json_Int(text, "\"averageElo\"", NULL);
    cp->played = Json_Int(text, "\"totalGames\"", NULL);
    cp->wins = Json_Int(text, "\"totalWins\"", NULL);
    cp->members = Json_Int(text, "\"memberCount\"", NULL);
    Json_Text(Json_Value(text, "\"createdAt\""), value, sizeof(value));
    cp->sinceMonth = 0;
    if (Iso_Local(value, &dt) && dt.month >= 1 && dt.month <= 12) {
        cp->sinceMonth = dt.month;
        cp->sinceYear = dt.year;
    }
    p = Json_Array(text, "\"members\"", &end);
    while (p && cp->count < HUB_CLAN_MEN && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        hubMember_t* m = &cp->men[cp->count];

        Json_Text(Json_Value(item, "\"steamId\""), m->steamId, sizeof(m->steamId));
        pl = Json_Value(item, "\"Player\"");
        if (!Steam_IdValid(m->steamId) || !pl) {
            continue;
        }
        Json_Text(Json_Value(item, "\"role\""), role, sizeof(role));
        m->role = Clan_Role(role);
        Json_Text(Json_Value(pl, "\"coloredName\""), m->raw, sizeof(m->raw));
        if (!m->raw[0]) {
            Json_Text(Json_Value(pl, "\"username\""), m->raw, sizeof(m->raw));
        }
        Json_Text(Json_Value(pl, "\"avatar\""), value, sizeof(value));
        Site_Url(m->avatar, sizeof(m->avatar), value);
        Json_Text(Json_Value(pl, "\"banner\""), m->banner, sizeof(m->banner));
        if (m->banner[0] != '/') {
            m->banner[0] = '\0';
        }
        Country_Code(pl, m->country);
        m->rating = 900;
        r = Json_Value(pl, "\"PlayerRating\"");
        if (r && *r == '[' && r[1] == '{') {
            m->rating = Json_Int(r, "\"rating\"", &have);
            if (!have) {
                m->rating = 900;
            }
        }
        m->rank = 0;
        m->why = WHY_NONE;
        m->left = 0;
        r = Json_Value(item, "\"ranking\"");
        if (r && *r == '{') {
            m->rank = Json_Int(r, "\"rank\"", &have);
            if (!have) {
                m->rank = 0;
                Json_Text(Json_Value(r, "\"motivo\""), value, sizeof(value));
                m->why = !SDL_strcmp(value, "posicionamiento") ? WHY_PLACEMENT : !SDL_strcmp(value, "inactivo") ? WHY_INACTIVE : !SDL_strcmp(value, "baneado") ? WHY_BANNED : WHY_NONE;
                m->left = Json_Int(r, "\"partidasRestantes\"", NULL);
            }
        }
        m->clan = true;
        SDL_strlcpy(m->clanPic, cp->avatar, sizeof(m->clanPic));
        if (!SDL_strcmp(m->steamId, cp->founderId)) {
            cp->founder = cp->count;
        }
        cp->count++;
    }
    if (cp->founder > 0) {
        hubMember_t f = cp->men[cp->founder];

        for (i = cp->founder; i > 0; i--) {
            cp->men[i] = cp->men[i - 1];
        }
        cp->men[0] = f;
        cp->founder = 0;
    }
    for (i = 0; i < cp->count; i++) {
        if (cp->star < 0 || cp->men[i].rating > cp->men[cp->star].rating) {
            cp->star = i;
        }
    }
    Json_Cut(text, "\"title\"", sub, sizeof(sub));
    cp->titleColor = COL_WHITE;
    cp->title[0] = '\0';
    if (sub[0]) {
        Json_Text(Json_Value(sub, "\"title\""), cp->title, sizeof(cp->title));
        Json_Text(Json_Value(sub, "\"titleColor\""), value, sizeof(value));
        cp->titleColor = Color_Hex(value, COL_WHITE);
    }
    Hub_Identities(text, HUB_TEXT, cp->count, &cp->men[0].steamId, &cp->men[0].avatar, &cp->men[0].clanPic, &cp->men[0].clan, sizeof(hubMember_t));
    for (i = 0; i < cp->count; i++) {
        SDL_strlcpy(cp->men[i].clanPic, cp->avatar, sizeof(cp->men[i].clanPic));
    }
    cp->founderAvatar[0] = '\0';
    if (cp->founder >= 0) {
        SDL_strlcpy(cp->founderAvatar, cp->men[cp->founder].avatar, sizeof(cp->founderAvatar));
    }
    if (!cp->members) {
        cp->members = cp->count;
    }
    Clan_Rank(text, cp, mode);
    Clan_Games(text, cp, slug, mode);
    cp->status = PRO_READY;
    free(text);
}

static void Hub_LoadFind(const char* key, void* out) {
    hubFind_t* fd = out;
    char url[256], q[192], item[2048], value[200];
    char* text = malloc(HUB_TEXT);
    const char *p, *end;

    fd->status = PRO_FAILED;
    if (!text) {
        return;
    }
    Url_Escape(key, q, sizeof(q));
    SDL_snprintf(url, sizeof(url), SITE "/api/players/search?q=%s", q);
    if (!Http_Get(url, text, HUB_TEXT) || (p = Json_Array(text, "\"players\"", &end)) == NULL) {
        free(text);
        return;
    }
    while (fd->count < HUB_FOUND_MAX && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        hubFound_t* f = &fd->players[fd->count];

        Json_Text(Json_Value(item, "\"steamId\""), f->steamId, sizeof(f->steamId));
        if (!Steam_IdValid(f->steamId)) {
            continue;
        }
        Json_Text(Json_Value(item, "\"username\""), f->raw, sizeof(f->raw));
        Json_Text(Json_Value(item, "\"avatar\""), value, sizeof(value));
        Site_Url(f->avatar, sizeof(f->avatar), value);
        fd->count++;
    }
    Hub_Identities(text, HUB_TEXT, fd->count, &fd->players[0].steamId, &fd->players[0].avatar, &fd->players[0].clanPic, &fd->players[0].clan, sizeof(hubFound_t));
    fd->status = PRO_READY;
    free(text);
}

static void Demo_Local(const char* archivo, char* out, size_t size) {
    const char* ext = SDL_strrchr(archivo, '.');
    size_t i, n = SDL_strlen(archivo);

    out[0] = '\0';
    if (!ext || SDL_strncasecmp(ext, ".dm_", 4) || n >= size || n < 6) {
        return;
    }
    for (i = 0; i < n; i++) {
        char c = archivo[i];

        out[i] = SDL_isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_' || c == '~' ? c : '_';
    }
    out[n] = '\0';
}

static void Demo_Path(const char* local, char* out, size_t size) {
    SDL_snprintf(out, size, "%sbaseqz/demos/%s", basePath, local);
}

static bool Demo_Have(const char* local) {
    char path[1024];
    SDL_PathInfo info;

    if (!local[0]) {
        return false;
    }
    Demo_Path(local, path, sizeof(path));
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE && info.size > 0;
}

static void Demo_Score(const char* p, hubDemo_t* d) {
    long a, b;
    char* next;

    p = p ? Json_Value(p, "\"marcador\"") : NULL;
    if (!p || *p != '[') {
        return;
    }
    a = SDL_strtol(p + 1, &next, 10);
    if (next == p + 1 || *next != ',') {
        return;
    }
    b = SDL_strtol(next + 1, NULL, 10);
    d->hi = (int)SDL_max(a, b);
    d->lo = (int)SDL_min(a, b);
    d->score = true;
}

static void Hub_LoadDemos(const char* key, void* out) {
    hubDemos_t* ds = out;
    char who[24], mode[8], url[320], item[4096], value[200], raw[96];
    char* text = malloc(HUB_TEXT);
    const char *p, *end, *q;
    int page;

    ds->status = PRO_FAILED;
    if (!text || SDL_sscanf(key, "%23[^|]|%7[^|]|%d", who, mode, &page) != 3) {
        free(text);
        return;
    }
    if (who[0] == '+') {
        SDL_snprintf(url, sizeof(url), SITE "/api/demos?jugadas=%s&modo=%s&page=%d", who + 1, mode, page);
    } else if (SDL_strcmp(who, "todo")) {
        SDL_snprintf(url, sizeof(url), SITE "/api/demos?steamId=%s&modo=%s&page=%d", who, mode, page);
    } else {
        SDL_snprintf(url, sizeof(url), SITE "/api/demos?modo=%s&page=%d", mode, page);
    }
    if (!Http_Get(url, text, HUB_TEXT) || !(p = Json_Array(text, "\"demos\"", &end))) {
        free(text);
        return;
    }
    while (ds->count < HUB_DEMO_PAGE && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        hubDemo_t* d = &ds->demos[ds->count++];
        SDL_DateTime dt;
        Sint64 ts;

        Json_Text(Json_Value(item, "\"carpeta\""), d->carpeta, sizeof(d->carpeta));
        Json_Text(Json_Value(item, "\"archivo\""), d->archivo, sizeof(d->archivo));
        Json_Text(Json_Value(item, "\"servidor\""), d->server, sizeof(d->server));
        Json_Text(Json_Value(item, "\"mapa\""), d->map, sizeof(d->map));
        Json_Text(Json_Value(item, "\"modo\""), d->mode, sizeof(d->mode));
        Json_Text(Json_Value(item, "\"dia\""), d->day, sizeof(d->day));
        Json_Text(Json_Value(item, "\"steamId\""), d->steamId, sizeof(d->steamId));
        d->bytes = Json_Int(item, "\"bytes\"", NULL);
        d->spec = Json_True(item, "\"espectador\"");
        q = Json_Value(item, "\"ts\"");
        ts = q ? SDL_strtoll(q, NULL, 10) : 0;
        if (ts > 0 && SDL_TimeToDateTime((SDL_Time)ts * SDL_NS_PER_MS, &dt, true)) {
            SDL_snprintf(d->hour, sizeof(d->hour), "%02d:%02d", dt.hour, dt.minute);
            SDL_snprintf(d->day, sizeof(d->day), "%04d-%02d-%02d", dt.year, dt.month, dt.day);
        }
        q = Json_Value(item, "\"partida\"");
        if (q && *q == '{') {
            Json_Text(Json_Value(q, "\"matchId\""), d->match, sizeof(d->match));
            Json_Text(Json_Value(q, "\"resultado\""), value, sizeof(value));
            d->result = !SDL_strcmp(value, "win") ? 1 : !SDL_strcmp(value, "loss") ? 2 : 0;
            Demo_Score(q, d);
        }
        q = Json_Value(item, "\"jugador\"");
        if (q && *q == '{') {
            Json_Text(Json_Value(q, "\"steamId\""), d->steamId, sizeof(d->steamId));
            Json_Text(Json_Value(q, "\"username\""), d->raw, sizeof(d->raw));
            Json_Text(Json_Value(q, "\"avatar\""), value, sizeof(value));
            Site_Url(d->avatar, sizeof(d->avatar), value);
            Country_Code(q, d->country);
            Json_Text(Json_Value(q, "\"clanTag\""), raw, sizeof(raw));
            Server_Name(raw, d->clanTag, sizeof(d->clanTag));
            d->clan = d->clanTag[0] != '\0';
            Json_Text(Json_Value(q, "\"clanAvatarUrl\""), value, sizeof(value));
            Site_Url(d->clanPic, sizeof(d->clanPic), value);
        }
        if (!Steam_IdValid(d->steamId)) {
            d->steamId[0] = '\0';
        }
        Demo_Local(d->archivo, d->local, sizeof(d->local));
        d->have = Demo_Have(d->local);
    }
    ds->total = Json_Int(end, "\"total\"", NULL);
    ds->page = SDL_max(1, Json_Int(end, "\"pagina\"", NULL));
    ds->pages = SDL_max(1, Json_Int(end, "\"paginas\"", NULL));
    q = Json_Value(end, "\"jugador\"");
    if (q && *q == '{') {
        Json_Text(Json_Value(q, "\"username\""), ds->raw, sizeof(ds->raw));
    }
    Hub_Identities(text, HUB_TEXT, ds->count, &ds->demos[0].steamId, &ds->demos[0].avatar, &ds->demos[0].clanPic, &ds->demos[0].clan, sizeof(hubDemo_t));
    ds->status = PRO_READY;
    free(text);
}

static int SDLCALL Slot_Thread(void* data) {
    slot_t* s = data;

    SDL_memset(s->next, 0, s->size);
    s->load(s->busy, s->next);
    SDL_SetAtomicInt(&s->state, 2);
    Wake();
    return 0;
}

static void Slot_Poll(slot_t* s) {
    if (SDL_GetAtomicInt(&s->state) == 2) {
        bool stay = s->again && !SDL_strcmp(s->have, s->busy) && *(int*)s->shown == PRO_READY && *(int*)s->next != PRO_READY;

        SDL_WaitThread(s->thread, NULL);
        s->thread = NULL;
        if (!stay) {
            SDL_memcpy(s->shown, s->next, s->size);
            SDL_strlcpy(s->have, s->busy, sizeof(s->have));
        }
        s->again = false;
        s->at = SDL_GetTicks();
        SDL_SetAtomicInt(&s->state, 0);
    }
    if (SDL_GetAtomicInt(&s->state) == 0 && s->want[0] && (s->again || SDL_strcmp(s->want, s->have))) {
        SDL_strlcpy(s->busy, s->want, sizeof(s->busy));
        SDL_SetAtomicInt(&s->state, 1);
        s->thread = SDL_CreateThread(Slot_Thread, s->name, s);
        if (!s->thread) {
            SDL_SetAtomicInt(&s->state, 0);
            SDL_strlcpy(s->have, s->want, sizeof(s->have));
            *(int*)s->shown = PRO_FAILED;
            s->again = false;
        }
    }
}

static bool Slot_Ready(const slot_t* s) {
    return s->want[0] && !SDL_strcmp(s->want, s->have);
}

static bool Slot_Shows(const slot_t* s) {
    return s->have[0] && *(const int*)s->shown == PRO_READY;
}

static void Slot_Clear(slot_t* s) {
    s->want[0] = '\0';
    s->have[0] = '\0';
    SDL_memset(s->shown, 0, s->size);
}

static bool Hub_Busy(void) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubSlots); i++) {
        if (SDL_GetAtomicInt(&hubSlots[i]->state) != 0 || (hubSlots[i]->want[0] && !Slot_Ready(hubSlots[i]))) {
            return true;
        }
    }
    return false;
}

static void Rank_Want(void) {
    SDL_snprintf(slotRank.want, sizeof(slotRank.want), "%s|%d", hubModeId[hubRankModes[hubRankMode]], hubRankPage);
}

static bool Hub_Warming(void) {
#ifdef LAUNCHER_SHOT
    if (!SDL_getenv("LAUNCHER_RECORRIDO")) {
        return false;
    }
#endif
    return hubFonts && !slotRank.at && !gameProcess && Club_On();
}

static void Rates_Want(void);
static void Past_Keep(void);
static void Stats_Want(void);

static void Hub_Want(void) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubSlots); i++) {
        hubSlots[i]->want[0] = '\0';
    }
    Rates_Want();
    if (!hubOpen) {
        if (Hub_Warming()) {
            Rank_Want();
        }
        return;
    }
    if (hubWho[0] && Club_On()) {
        SDL_strlcpy(slotPlayer.want, hubWho, sizeof(slotPlayer.want));
        if (hubTab == HUB_PROFILE) {
            SDL_snprintf(slotStats.want, sizeof(slotStats.want), "%s|%s|%s", hubWho, hubModeId[hubMode], hubSeasonId[hubSeason]);
            SDL_snprintf(slotProDemos.want, sizeof(slotProDemos.want), "%s|todo|1", hubWho);
        }
        if (hubTab == HUB_MATCHES && !hubMatchId[0]) {
            SDL_snprintf(slotGames.want, sizeof(slotGames.want), "%s|%s|%d", hubWho, hubGamesMode ? hubModeId[hubGamesMode - 1] : "todo", hubPage);
        }
    }
    Stats_Want();
    if (hubTab == HUB_MATCHES && hubMatchId[0]) {
        SDL_strlcpy(slotMatch.want, hubMatchId, sizeof(slotMatch.want));
    }
    if (hubTab == HUB_RANKING) {
        Rank_Want();
    }
    if (hubTab == HUB_DEMOS) {
        SDL_snprintf(slotDemos.want, sizeof(slotDemos.want), "%s%s|%s|%d",
                     hubDemoWho[0] && Club_On() && !SDL_strcmp(hubDemoWho, meProfile.steamId) ? "+" : "",
                     hubDemoWho[0] ? hubDemoWho : "todo", hubDemoMode ? hubModeId[hubDemoModes[hubDemoMode - 1]] : "todo", hubDemoPage);
    }
    if (!Club_On()) {
        return;
    }
    if (hubTab == HUB_CLANS) {
        SDL_strlcpy(slotClans.want, hubModeId[hubRankModes[hubClansMode]], sizeof(slotClans.want));
    }
    if (hubTab == HUB_CLANS && hubClanSlug[0]) {
        SDL_snprintf(slotClan.want, sizeof(slotClan.want), "%s|%s", hubClanSlug, hubModeId[hubClanModes[hubClanMode]]);
    }
}

static void Find_Want(void) {
    if (!findOpen || !Club_On()) {
        return;
    }
    if (!slotClans.want[0]) {
        SDL_strlcpy(slotClans.want, "ca", sizeof(slotClans.want));
    }
    if (SDL_utf8strlen(findText) < FIND_MIN) {
        findAsk[0] = '\0';
    } else if (SDL_GetTicks() - findAt >= FIND_WAIT_MS) {
        SDL_strlcpy(findAsk, findText, sizeof(findAsk));
    }
    SDL_strlcpy(slotFind.want, findAsk, sizeof(slotFind.want));
}

static void Hub_Poll(void) {
    int i;

    if (introHeat >= 1.0f && Hub_FontPut()) {
        Wake();
    }
    Hub_Want();
    Find_Want();
    for (i = 0; i < (int)SDL_arraysize(hubSlots); i++) {
        Slot_Poll(hubSlots[i]);
    }
    Past_Keep();
}

static void Hub_Demos(const char* who) {
    SDL_strlcpy(hubDemoWho, who, sizeof(hubDemoWho));
    hubDemoPage = 1;
    hubGoal[HUB_DEMOS] = hubView[HUB_DEMOS] = 0.0f;
}

static void Hub_Open(int tab, const char* steamId) {
    int i;

    if (install.active || setup.step != STEP_NONE || !Hub_FontsReady()) {
        return;
    }
    if (steamId && Steam_IdValid(steamId) && SDL_strcmp(steamId, hubWho)) {
        SDL_strlcpy(hubWho, steamId, sizeof(hubWho));
        hubMode = 0;
        hubSeason = HUB_SEASONS - 1;
        hubGamesMode = 0;
        hubPage = 1;
        hubMatchId[0] = '\0';
        hubGoal[HUB_PROFILE] = hubView[HUB_PROFILE] = 0.0f;
        hubGoal[HUB_MATCHES] = hubView[HUB_MATCHES] = 0.0f;
        Slot_Clear(&slotPlayer);
        Slot_Clear(&slotStats);
        Slot_Clear(&slotGames);
    }
    if (!hubWho[0] && Club_On()) {
        SDL_strlcpy(hubWho, meProfile.steamId, sizeof(hubWho));
    }
    for (i = 0; i < (int)SDL_arraysize(hubSlots); i++) {
        if (Slot_Ready(hubSlots[i]) && *(int*)hubSlots[i]->shown == PRO_FAILED) {
            hubSlots[i]->have[0] = '\0';
        } else if (hubSlots[i]->at && SDL_GetTicks() - hubSlots[i]->at > SLOT_FRESH) {
            hubSlots[i]->again = true;
        }
    }
    if (tab == HUB_MATCHES && hubTab != HUB_MATCHES) {
        hubMatchId[0] = '\0';
    }
    hubTab = tab;
    hubOpen = true;
    if (tab == HUB_DEMOS && hubDemoLocal) {
        localAt = 0;
    }
    boxOpen = false;
    Menus_Close();
    if (tab == HUB_SERVERS && SDL_GetTicks() - serversWhen > 10000) {
        Servers_Fetch();
    }
}

static void Hub_Match(const char* id) {
    if (!id[0]) {
        return;
    }
    SDL_strlcpy(hubMatchId, id, sizeof(hubMatchId));
    hubSub = SUB_SUMMARY;
    hubGoal[HUB_MATCH] = hubView[HUB_MATCH] = 0.0f;
    hubTab = HUB_MATCHES;
}

static void Hub_Stop(void) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubSlots); i++) {
        if (hubSlots[i]->thread) {
            SDL_DetachThread(hubSlots[i]->thread);
            hubSlots[i]->thread = NULL;
        }
    }
    if (hubFontThread) {
        SDL_WaitThread(hubFontThread, NULL);
        hubFontThread = NULL;
    }
}

static void Live_Sort(player_t* list, int n) {
    int i, j;

    for (i = 1; i < n; i++) {
        player_t key = list[i];

        for (j = i - 1; j >= 0 && list[j].score < key.score; j--) {
            list[j + 1] = list[j];
        }
        list[j + 1] = key;
    }
}

static int SDLCALL Live_Thread(void* unused) {
    char url[192], seg[2048], raw[96];
    const char* colon = strrchr(liveNextAddr, ':');
    const char* p;
    const char* end;
    int n = 0;

    (void)unused;
    if (colon) {
        SDL_snprintf(url, sizeof(url), LIVE_API "%.*s%%3A%s", (int)(colon - liveNextAddr), liveNextAddr, colon + 1);
    }
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_LIVE")) {
        size_t size = 0;
        char* file = SDL_LoadFile(SDL_getenv("LAUNCHER_LIVE"), &size);

        if (file) {
            SDL_strlcpy(liveText, file, sizeof(liveText));
            SDL_free(file);
            colon = NULL;
        }
    }
    if (colon && !Http_Get(url, liveText, sizeof(liveText))) {
#else
    if (!colon || !Http_Get(url, liveText, sizeof(liveText))) {
#endif
        SDL_SetAtomicInt(&liveState, 3);
        Wake();
        return 0;
    }
    Json_Text(Json_Value(liveText, "\"gameState\""), liveNextGame, sizeof(liveNextGame));
    p = Json_Value(liveText, "\"team1Score\"");
    liveNextScore[0] = p ? SDL_atoi(p) : -1;
    p = Json_Value(liveText, "\"team2Score\"");
    liveNextScore[1] = p ? SDL_atoi(p) : -1;
    p = Json_Value(liveText, "\"players\"");
    if (p && *p == '[') {
        for (p++;;) {
            player_t* pl = &liveNext[n];
            const char* q;
            size_t len;

            while (*p == ' ' || *p == ',' || *p == '\r' || *p == '\n' || *p == '\t') {
                p++;
            }
            if (*p != '{' || n >= LIVE_MAX || !(end = Json_End(p))) {
                break;
            }
            len = SDL_min((size_t)(end - p + 1), sizeof(seg) - 1);
            SDL_memcpy(seg, p, len);
            seg[len] = '\0';
            Live_Extras(pl, seg);
            Json_Text(Json_Value(seg, "\"username\""), raw, sizeof(raw));
            if (!raw[0]) {
                Json_Text(Json_Value(seg, "\"name\""), raw, sizeof(raw));
            }
            SDL_strlcpy(pl->raw, raw, sizeof(pl->raw));
            Name_Plain(raw, pl->name, sizeof(pl->name));
            Json_Text(Json_Value(seg, "\"steamId\""), pl->steamId, sizeof(pl->steamId));
            if (!Steam_IdValid(pl->steamId)) {
                pl->steamId[0] = '\0';
            }
            q = Json_Value(seg, "\"team\"");
            pl->team = q ? SDL_atoi(q) : 0;
            q = Json_Value(seg, "\"score\"");
            pl->score = q ? SDL_atoi(q) : 0;
            q = Json_Value(seg, "\"qz\"");
            pl->qz = q && !SDL_strncmp(q, "true", 4);
            if (pl->name[0]) {
                n++;
            }
            p = end + 1;
        }
    }
    Live_Sort(liveNext, n);
    Live_Identity(liveNext, n);
    liveNextCount = n;
    SDL_SetAtomicInt(&liveState, 2);
    Wake();
    return 0;
}

static int Who_Match(const player_t* pl, const player_t* list, int n) {
    char key[96], other[96];
    int i, pass, hits = 0, found = -1;

    for (pass = 0; pass < 2 && !hits; pass++) {
        Name_Key(pl->raw, key, sizeof(key));
        for (i = 0; i < n; i++) {
            Name_Key(list[i].raw, other, sizeof(other));
            if (pass ? key[0] && !SDL_strcmp(key, other) : !SDL_strcmp(pl->raw, list[i].raw)) {
                found = i;
                hits++;
            }
        }
    }
    return hits == 1 ? found : -1;
}

static int Who_Fill(player_t* list, int n) {
    int i, left = 0;

    for (i = 0; i < n; i++) {
        int k = Who_Match(&list[i], liveWho, liveWhoCount);

        if (k < 0 || Who_Match(&liveWho[k], list, n) != i) {
            left++;
            continue;
        }
        SDL_strlcpy(list[i].steamId, liveWho[k].steamId, sizeof(list[i].steamId));
        SDL_strlcpy(list[i].avatar, liveWho[k].avatar, sizeof(list[i].avatar));
        SDL_strlcpy(list[i].clanPic, liveWho[k].clanPic, sizeof(list[i].clanPic));
        list[i].clan = liveWho[k].clan;
    }
    return left;
}

static void Who_Load(const char* addr) {
    char url[192], item[512];
    const char* colon = SDL_strrchr(addr, ':');
    const char *p, *end = NULL;
    char* text = colon ? malloc(WHO_TEXT) : NULL;

    liveWhoCount = 0;
    liveWhoAt = SDL_GetTicks();
    if (!text) {
        return;
    }
    SDL_snprintf(url, sizeof(url), QLSTATS "/api/server/%.*s%%3A%s/players", (int)(colon - addr), addr, colon + 1);
    p = Http_Get(url, text, WHO_TEXT) ? Json_Array(text, "\"players\"", &end) : NULL;
    while (p && liveWhoCount < LIVE_MAX && (p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        player_t* pl = &liveWho[liveWhoCount];

        SDL_zerop(pl);
        Json_Text(Json_Value(item, "\"steamid\""), pl->steamId, sizeof(pl->steamId));
        Json_Text(Json_Value(item, "\"name\""), pl->raw, sizeof(pl->raw));
        liveWhoCount += Steam_IdValid(pl->steamId) && pl->raw[0];
    }
    free(text);
    Live_Identity(liveWho, liveWhoCount);
}

static int SDLCALL Live_ForeignThread(void* unused) {
    int n = Live_Query(liveNextAddr, liveNext, LIVE_MAX), left;
    Uint64 age;

    (void)unused;
    if (n < 0) {
        SDL_SetAtomicInt(&liveState, 3);
        Wake();
        return 0;
    }
    if (SDL_strcmp(liveWhoAddr, liveNextAddr)) {
        SDL_strlcpy(liveWhoAddr, liveNextAddr, sizeof(liveWhoAddr));
        liveWhoCount = 0;
        liveWhoAt = 0;
        liveMore = n > 0;
    } else {
        left = Who_Fill(liveNext, n);
        age = SDL_GetTicks() - liveWhoAt;
        if (n > 0 && (!liveWhoAt || age > WHO_LATE || (left && age > WHO_SOON))) {
            Who_Load(liveNextAddr);
            Who_Fill(liveNext, n);
        }
    }
    liveNextGame[0] = '\0';
    liveNextScore[0] = liveNextScore[1] = -1;
    Live_Sort(liveNext, n);
    liveNextCount = n;
    SDL_SetAtomicInt(&liveState, 2);
    Wake();
    return 0;
}

static void Live_Fetch(const char* addr, bool foreign) {
    if (SDL_GetAtomicInt(&liveState) != 0) {
        return;
    }
    if (liveThread) {
        SDL_WaitThread(liveThread, NULL);
        liveThread = NULL;
    }
    SDL_strlcpy(liveNextAddr, addr, sizeof(liveNextAddr));
#ifdef _WIN32
    if (foreign) {
        Ping_Sockets();
    }
#endif
    SDL_SetAtomicInt(&liveState, 1);
    liveWhen = SDL_GetTicks();
    liveThread = SDL_CreateThread(foreign ? Live_ForeignThread : Live_Thread, "live", NULL);
    if (!liveThread) {
        SDL_SetAtomicInt(&liveState, 3);
    }
}

static void Live_Mates(player_t* list, int n, const char* addr) {
    player_t mate;
    int i, k;

    for (i = 0; i < frCount; i++) {
        if (SDL_strcmp(frList[i].connect, addr)) {
            continue;
        }
        SDL_zero(mate);
        SDL_strlcpy(mate.raw, frList[i].name, sizeof(mate.raw));
        k = Who_Match(&mate, list, n);
        if (k >= 0 && !list[k].steamId[0]) {
            SDL_snprintf(list[k].steamId, sizeof(list[k].steamId), "%llu", (unsigned long long)frList[i].id);
        }
    }
}

static void Front_Keep(void) {
    int i, pass;

    if (SDL_strcmp(liveNextAddr, frontAddr)) {
        return;
    }
    if (SDL_strcmp(frontLive.addr, liveNextAddr)) {
        frontHeat = 0.0f;
    }
    frontLive.count = 0;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < liveNextCount; i++) {
            if ((liveNext[i].team == 3) == (pass == 1)) {
                frontLive.men[frontLive.count++] = liveNext[i];
            }
        }
    }
    frontLive.score[0] = liveNextScore[0];
    frontLive.score[1] = liveNextScore[1];
    SDL_strlcpy(frontLive.game, liveNextGame, sizeof(frontLive.game));
    SDL_strlcpy(frontLive.addr, liveNextAddr, sizeof(frontLive.addr));
}

static bool Live_FromFront(void) {
    if (SDL_strcmp(frontLive.addr, boxServer.addr)) {
        return false;
    }
    SDL_memcpy(livePlayers, frontLive.men, sizeof(livePlayers));
    liveCount = frontLive.count;
    liveScore[0] = frontLive.score[0];
    liveScore[1] = frontLive.score[1];
    SDL_strlcpy(liveGame, frontLive.game, sizeof(liveGame));
    return true;
}

static void Live_Poll(void) {
    int state = SDL_GetAtomicInt(&liveState);
    bool same = !SDL_strcmp(liveNextAddr, boxServer.addr);

    if (state == 2 || state == 3) {
        if (state == 2) {
            Live_Mates(liveNext, liveNextCount, liveNextAddr);
            Front_Keep();
        }
        if (liveMore) {
            liveMore = false;
            liveAgain |= same;
            if (!SDL_strcmp(frontAsked, liveNextAddr)) {
                frontAsked[0] = '\0';
            }
        }
        if (same && state == 2) {
            SDL_memcpy(livePlayers, liveNext, sizeof(livePlayers));
            liveCount = liveNextCount;
            liveScore[0] = liveNextScore[0];
            liveScore[1] = liveNextScore[1];
            SDL_strlcpy(liveGame, liveNextGame, sizeof(liveGame));
            liveLoaded = true;
            liveFailed = false;
        } else if (same) {
            liveFailed = !liveLoaded;
        } else {
            liveAgain = true;
        }
        SDL_SetAtomicInt(&liveState, 0);
    }
    if (SDL_GetAtomicInt(&liveState) != 0) {
        return;
    }
    if (boxOpen && (liveAgain || SDL_GetTicks() - liveWhen > 5000)) {
        liveAgain = false;
        Live_Fetch(boxServer.addr, boxForeign);
    } else if (Front_Due()) {
        SDL_strlcpy(frontAsked, Front_Server()->s.addr, sizeof(frontAsked));
        frontAskedAt = SDL_GetTicks();
        frontClub = Front_Server()->club;
        Live_Fetch(frontAsked, !frontClub);
    }
}

static int Live_State(const char* game) {
    if (!SDL_strcasecmp(game, "in_progress")) {
        return TXT_STATE_PLAYING;
    }
    if (!SDL_strcasecmp(game, "warmup")) {
        return TXT_STATE_WARMUP;
    }
    if (!SDL_strcasecmp(game, "countdown") || !SDL_strcasecmp(game, "count_down")) {
        return TXT_STATE_COUNTDOWN;
    }
    if (!SDL_strcasecmp(game, "pre_game")) {
        return TXT_STATE_PREGAME;
    }
    return TXT_STATE_WAITING;
}

static bool Mode_Teams(const char* mode) {
    static const char* const teams[] = {"ca", "ctf", "tdm", "ft", "ad", "dom"};
    int i;

    for (i = 0; i < (int)SDL_arraysize(teams); i++) {
        if (!SDL_strcasecmp(mode, teams[i])) {
            return true;
        }
    }
    return false;
}

static bool Shot_Name(const char* map) {
    int i;

    if (!map[0] || SDL_strlen(map) > 30) {
        return false;
    }
    for (i = 0; map[i]; i++) {
        if (!SDL_isalnum((unsigned char)map[i]) && map[i] != '_' && map[i] != '-') {
            return false;
        }
    }
    return true;
}

static const shot_t* Shot_Find(const char* map) {
    int i;

    for (i = 0; i < shotCount; i++) {
        if (!SDL_strcasecmp(shots[i].map, map)) {
            return &shots[i];
        }
    }
    return NULL;
}

static bool Shot_Pending(const char* map) {
    int i;

    if (SDL_GetAtomicInt(&shotsState) == 0) {
        return false;
    }
    for (i = 0; i < shotsJobCount; i++) {
        if (!SDL_strcasecmp(shotsJob[i], map)) {
            return true;
        }
    }
    return false;
}

typedef struct {
    unsigned char* out;
    size_t size, total;
} bytes_t;

static bool Bytes_Sink(void* ctx, const void* data, size_t n) {
    bytes_t* bytes = ctx;

    if (n > bytes->size - bytes->total) {
        return false;
    }
    SDL_memcpy(bytes->out + bytes->total, data, n);
    bytes->total += n;
    return true;
}

static unsigned char* Jpeg_Rgba(const unsigned char* data, size_t size, int denom, int* w, int* h) {
    unsigned char* rgb = Launcher_DecodeJpeg(data, (unsigned long)size, w, h, denom);
    unsigned char* rgba = rgb && *w > 1 && *h > 1 ? malloc((size_t)*w * (size_t)*h * 4) : NULL;
    int i;

    for (i = 0; rgba && i < *w * *h; i++) {
        rgba[i * 4 + 0] = rgb[i * 3 + 0];
        rgba[i * 4 + 1] = rgb[i * 3 + 1];
        rgba[i * 4 + 2] = rgb[i * 3 + 2];
        rgba[i * 4 + 3] = 255;
    }
    free(rgb);
    return rgba;
}

static unsigned char* Shot_Pak(const char* pak, const char* file, int denom, int* w, int* h) {
    size_t size = 0;
    unsigned char* data = Pak_Read(pak, file, &size);
    unsigned char* rgba = data ? Jpeg_Rgba(data, size, denom, w, h) : NULL;

    free(data);
    return rgba;
}

static unsigned char* Shot_Web(const char* file, float wide, size_t room, int* w, int* h) {
    static const int widths[] = {640, 750, 828, 1080, 1200, 1920};
    char url[256], lower[64];
    unsigned char* rgba = NULL;
    bytes_t bytes;
    int i, k = 0;

    for (i = 0; file[i] && i < (int)sizeof(lower) - 1; i++) {
        lower[i] = (char)SDL_tolower((unsigned char)file[i]);
    }
    lower[i] = '\0';
    while (k < (int)SDL_arraysize(widths) - 1 && (float)widths[k] < wide) {
        k++;
    }
    SDL_snprintf(url, sizeof(url), CLAN_IMAGE "%%2Flevelshots%%2F%s.jpg&w=%d&q=75", lower, widths[k]);
    bytes.out = malloc(room);
    bytes.size = room;
    bytes.total = 0;
    if (bytes.out && Http_Fetch(url, 5000, Bytes_Sink, &bytes) && bytes.total > 8) {
        rgba = Jpeg_Rgba(bytes.out, bytes.total, 1, w, h);
    }
    free(bytes.out);
    return rgba;
}

static void Pixels_Copy(pixels_t* to, const unsigned char* rgba, int w, int h) {
    size_t bytes = (size_t)w * (size_t)h * 4;

    to->rgba = malloc(bytes);
    to->w = w;
    to->h = h;
    if (to->rgba) {
        SDL_memcpy(to->rgba, rgba, bytes);
    }
}

static void Shot_Keep(const char* map, unsigned char* rgba, int w, int h) {
    shotNew_t* n = &shotsNew[shotsNewCount];

    if (!rgba || shotsNewCount >= SHOT_MAX) {
        free(rgba);
        return;
    }
    Pixels_Copy(&n->mini, rgba, w, h);
    if (n->mini.rgba) {
        Pixels_Shrink(n->mini.rgba, &n->mini.w, &n->mini.h, THUMB_W);
    }
    Pixels_Copy(&n->soft, rgba, w, h);
    if (n->soft.rgba && !Pixels_Soft(n->soft.rgba, &n->soft.w, &n->soft.h)) {
        free(n->soft.rgba);
        n->soft.rgba = NULL;
    }
    Pixels_Shrink(rgba, &w, &h, BOX_W);
    n->img.rgba = rgba;
    n->img.w = w;
    n->img.h = h;
    SDL_strlcpy(n->map, map, sizeof(n->map));
    shotsNewCount++;
}

static unsigned char* Back_Decode(const char* pak, const char* file, const char* map, int* w, int* h) {
    unsigned char* rgba = Shot_Pak(pak, file, 1, w, h);

    return rgba ? rgba : Shot_Web(map, UI_W * uiScale, BACK_BYTES, w, h);
}

static int SDLCALL Shots_Thread(void* unused) {
    char pak[1100], file[64];
    float wide = BOX_W * uiScale;
    int i, w = 0, h = 0;

    (void)unused;
    SDL_snprintf(pak, sizeof(pak), "%s" PAK_GAME, basePath);
    for (i = 0; i < shotsJobCount; i++) {
        const char* map = shotsJob[i];
        unsigned char* rgba;

        if (map[0] == '*') {
            rgba = Shot_Web("default", wide, PIC_BYTES, &w, &h);
            if (!rgba) {
                rgba = Shot_Pak(pak, "levelshots/preview/default.jpg", 1, &w, &h);
            }
        } else {
            SDL_snprintf(file, sizeof(file), "levelshots/%s.jpg", map);
            rgba = Shot_Pak(pak, file, 4, &w, &h);
            if (!rgba) {
                rgba = Shot_Web(map, wide, PIC_BYTES, &w, &h);
            }
        }
        Shot_Keep(map, rgba, w, h);
    }
    SDL_SetAtomicInt(&shotsState, 2);
    Wake();
    return 0;
}

static void Shots_Want(const char* map) {
    int i;

    for (i = 0; i < shotsTriedCount; i++) {
        if (!SDL_strcasecmp(shotsTried[i], map)) {
            return;
        }
    }
    if (shotsJobCount < SHOT_MAX && shotsTriedCount < SHOT_MAX) {
        SDL_strlcpy(shotsJob[shotsJobCount++], map, sizeof(shotsJob[0]));
        SDL_strlcpy(shotsTried[shotsTriedCount++], map, sizeof(shotsTried[0]));
    }
}

static void Pixels_Take(image_t* image, pixels_t* from) {
    if (from->rgba) {
        Image_Upload(image, from->rgba, from->w, from->h);
    }
    free(from->rgba);
    from->rgba = NULL;
}

static void Shot_Take(shotNew_t* n) {
    static shot_t spare;
    shot_t* s = shotCount < SHOT_MAX ? &shots[shotCount] : &spare;

    SDL_zerop(s);
    Pixels_Take(&s->mini, &n->mini);
    Pixels_Take(&s->soft, &n->soft);
    Pixels_Take(&s->img, &n->img);
    if (s->img.tex && s != &spare) {
        SDL_strlcpy(s->map, n->map, sizeof(s->map));
        shotCount++;
    }
}

static void Shots_Poll(void) {
    int state = SDL_GetAtomicInt(&shotsState), i;

    if (state == 1) {
        return;
    }
    if (state == 2) {
        if (shotsNewNext < shotsNewCount) {
            Shot_Take(&shotsNew[shotsNewNext++]);
        }
        if (shotsNewNext < shotsNewCount) {
            Wake();
            return;
        }
        shotsNewCount = shotsNewNext = 0;
        SDL_SetAtomicInt(&shotsState, 0);
    }
    if (!gameFound) {
        return;
    }
    shotsJobCount = 0;
    Shots_Want("*default");
    for (i = 0; i < sideCount; i++) {
        if (sidePick[i] < srvCount && Shot_Name(srvList[sidePick[i]].s.map)) {
            Shots_Want(srvList[sidePick[i]].s.map);
        }
    }
    Hub_Shots();
    if (boxOpen && Shot_Name(boxServer.map)) {
        Shots_Want(boxServer.map);
    }
    if (Watch_Map() && Shot_Name(Watch_Map())) {
        Shots_Want(Watch_Map());
    }
    if (!shotsJobCount) {
        return;
    }
    if (shotsThread) {
        SDL_WaitThread(shotsThread, NULL);
        shotsThread = NULL;
    }
    SDL_SetAtomicInt(&shotsState, 1);
    shotsThread = SDL_CreateThread(Shots_Thread, "shots", NULL);
    if (!shotsThread) {
        SDL_SetAtomicInt(&shotsState, 0);
    }
}

static void Url_Escape(const char* in, char* out, size_t size) {
    static const char hex[] = "0123456789ABCDEF";
    size_t n = 0;

    for (; *in && n + 4 < size; in++) {
        unsigned char c = (unsigned char)*in;

        if (SDL_isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out[n++] = (char)c;
        } else {
            out[n++] = '%';
            out[n++] = hex[c >> 4];
            out[n++] = hex[c & 15];
        }
    }
    out[n] = '\0';
}


static void Profile_Load(profile_t* pr) {
    char url[256], sub[1024], value[200];
    char* text = malloc(PRO_TEXT);
    const char* p;
    float v;
    bool have, fired;
    long code;
    int i;

    pr->status = PRO_FAILED;
    pr->kind = PRO_NONE;
    if (!text) {
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/players/%s/hover-info", pr->steamId);
    if (!Http_Ask(url, NULL, text, PRO_TEXT, &code) || !Json_Value(text, "\"username\"")) {
        pr->status = code == 404 ? PRO_MISSING : PRO_FAILED;
        free(text);
        return;
    }
    Json_Cut(text, "\"clan\"", sub, sizeof(sub));
    pr->clan = sub[0] != '\0';
    if (pr->clan) {
        Json_Text(Json_Value(sub, "\"tag\""), pr->clanTag, sizeof(pr->clanTag));
        Json_Text(Json_Value(sub, "\"name\""), pr->clanName, sizeof(pr->clanName));
    }
    Json_Cut(text, "\"title\"", sub, sizeof(sub));
    pr->titleColor = COL_W70;
    if (sub[0]) {
        Json_Text(Json_Value(sub, "\"name\""), pr->title, sizeof(pr->title));
        Json_Text(Json_Value(sub, "\"color\""), value, sizeof(value));
        pr->titleColor = Color_Hex(value, COL_W70);
    }
    Json_Text(Json_Value(text, "\"coloredName\""), pr->raw, sizeof(pr->raw));
    if (!pr->raw[0]) {
        Json_Text(Json_Value(text, "\"username\""), pr->raw, sizeof(pr->raw));
    }
    Json_Text(Json_Value(text, "\"avatar\""), value, sizeof(value));
    Site_Url(pr->avatar, sizeof(pr->avatar), value);
    Json_Text(Json_Value(text, "\"banner\""), pr->banner, sizeof(pr->banner));
    if (pr->banner[0] != '/' && SDL_strncmp(pr->banner, "https://", 8)) {
        pr->banner[0] = '\0';
    }
    Json_Text(Json_Value(text, "\"countryCode\""), value, sizeof(value));
    pr->country[0] = '\0';
    if (SDL_strlen(value) == 2 && SDL_isalpha((unsigned char)value[0]) && SDL_isalpha((unsigned char)value[1])) {
        for (i = 0; i < 2; i++) {
            pr->country[i] = (char)SDL_toupper((unsigned char)value[i]);
        }
        pr->country[2] = '\0';
    }
    pr->kd = Json_Number(text, "\"kd\"", &pr->haveKd);

    SDL_snprintf(url, sizeof(url), SITE "/api/qz/identidad?steamIds=%s", pr->steamId);
    if (Http_Get(url, text, PRO_TEXT)) {
        Identity_Line(text, pr->steamId, pr->avatar, sizeof(pr->avatar), pr->flag, sizeof(pr->flag));
    }

    SDL_snprintf(url, sizeof(url), SITE "/api/rankings/player/%s?gameType=ca", pr->steamId);
    if (Http_Get(url, text, PRO_TEXT) && !SDL_strstr(text, "\"isBanned\":true")) {
        v = Json_Number(text, "\"elo\"", &have);
        pr->elo = (int)v;
        if (!have) {
            pr->kind = PRO_NONE;
        } else if (SDL_strstr(text, "\"isInactive\":true")) {
            pr->kind = PRO_INACTIVE;
        } else if (SDL_strstr(text, "\"isPlacement\":true")) {
            pr->kind = PRO_PLACEMENT;
            pr->left = (int)Json_Number(text, "\"gamesRemaining\"", &have);
        } else {
            v = Json_Number(text, "\"rank\"", &have);
            if (have) {
                pr->kind = PRO_RANKED;
                pr->rank = (int)v;
                pr->total = (int)Json_Number(text, "\"totalPlayers\"", &have);
            }
        }
    }

    SDL_snprintf(url, sizeof(url), SITE "/api/stats/%s?gameType=ca", pr->steamId);
    if (Http_Get(url, text, PRO_TEXT) && SDL_strstr(text, "\"success\":true")) {
        v = Json_Number(text, "\"averageKD\"", &have);
        if (have) {
            pr->kd = v;
            pr->haveKd = true;
        }
        p = SDL_strstr(text, "\"LG\":{");
        if (p) {
            fired = Json_Number(p, "\"totalShots\"", &have) > 0.0f && have;
            pr->lg = Json_Number(p, "\"accuracy\"", &have);
            pr->haveLg = fired && have;
        }
        p = SDL_strstr(text, "\"RG\":{");
        if (p) {
            fired = Json_Number(p, "\"totalShots\"", &have) > 0.0f && have;
            pr->rg = Json_Number(p, "\"accuracy\"", &have);
            pr->haveRg = fired && have;
        }
    }
    pr->status = PRO_READY;
    free(text);
}

static Uint64 Vdf_Number(const char* from, const char* limit, const char* key) {
    const char* k = SDL_strcasestr(from, key);

    if (!k || (limit && k > limit)) {
        return 0;
    }
    k += SDL_strlen(key);
    while (*k == ' ' || *k == '\t') {
        k++;
    }
    return *k == '"' ? SDL_strtoull(k + 1, NULL, 10) : 0;
}

static bool Me_Find(char* out, size_t size) {
    char root[1024], path[1100];
    char* text;
    const char* p;
    const char* best = NULL;
    Uint64 bestScore = 0;
    size_t n = 0;
#ifdef _WIN32
    DWORD account = 0, bytes = sizeof(account);

    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", L"ActiveUser", RRF_RT_REG_DWORD, NULL, &account, &bytes) ==
            ERROR_SUCCESS &&
        account) {
        SDL_snprintf(out, size, "%" SDL_PRIu64, (Uint64)76561197960265728ULL + account);
        if (Steam_IdValid(out)) {
            return true;
        }
        out[0] = '\0';
    }
#endif
    if (!Steam_Root(root, sizeof(root))) {
        return false;
    }
    SDL_snprintf(path, sizeof(path), "%s/config/loginusers.vdf", root);
    text = SDL_LoadFile(path, &n);
    if (!text) {
        return false;
    }
    for (p = text; (p = SDL_strstr(p, "\"7656")) != NULL;) {
        const char* end = SDL_strchr(p + 1, '"');
        const char* next;
        Uint64 score;

        if (!end || end - p - 1 != 17) {
            p++;
            continue;
        }
        next = SDL_strstr(end, "\"7656");
        score = 1 + Vdf_Number(end, next, "\"timestamp\"");
        if (Vdf_Number(end, next, "\"AutoLogin\"") == 1) {
            score += (Uint64)1 << 61;
        }
        if (Vdf_Number(end, next, "\"MostRecent\"") == 1) {
            score += (Uint64)1 << 62;
        }
        if (score > bestScore) {
            best = p + 1;
            bestScore = score;
        }
        p = end;
    }
    if (best) {
        SDL_strlcpy(out, best, SDL_min(size, (size_t)18));
    }
    SDL_free(text);
    return Steam_IdValid(out);
}

static bool Me_Linked(const char* id, rates_t* rates) {
    char url[128];
    char* text = malloc(HUB_TEXT);
    bool linked;

    if (!text) {
        return false;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/player/%s", id);
    linked = Http_Get(url, text, HUB_TEXT) && SDL_strstr(text, "\"isRegistered\":true");
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_ELO")) {
        Shot_Text("LAUNCHER_ELO", text, HUB_TEXT);
    }
#endif
    if (linked) {
        Rates_Read(text, rates);
    }
    free(text);
    return linked;
}

static int SDLCALL Me_Thread(void* unused) {
    (void)unused;
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_SINQC")) {
        Me_Find(meNext.steamId, sizeof(meNext.steamId));
        meNext.status = PRO_MISSING;
        SDL_SetAtomicInt(&meState, 2);
        Wake();
        return 0;
    }
#endif
    if (Me_Find(meNext.steamId, sizeof(meNext.steamId))) {
        Profile_Load(&meNext);
        if (meNext.status == PRO_READY) {
            meNext.linked = Me_Linked(meNext.steamId, &meNext.rates);
        }
    } else {
        meNext.status = PRO_MISSING;
    }
    SDL_SetAtomicInt(&meState, 2);
    Wake();
    return 0;
}

static void Me_Start(void) {
    SDL_zero(meNext);
    SDL_SetAtomicInt(&meState, 1);
    meThread = SDL_CreateThread(Me_Thread, "me", NULL);
    if (!meThread) {
        SDL_SetAtomicInt(&meState, 0);
    }
}

static void Profile_Poll(void) {
    if (SDL_GetAtomicInt(&meState) == 2) {
        SDL_WaitThread(meThread, NULL);
        meThread = NULL;
        if (meNext.status == PRO_READY || meProfile.status != PRO_READY) {
            meProfile = meNext;
        }
        SDL_SetAtomicInt(&meState, 0);
    }
}
static void Flag_Copy(const char* code, picNew_t* n) {
    int i, count = (int)SDL_strlen(launcherFlagCodes) / 2;

    for (i = 0; i < count; i++) {
        if (SDL_tolower((unsigned char)code[0]) == launcherFlagCodes[i * 2] && SDL_tolower((unsigned char)code[1]) == launcherFlagCodes[i * 2 + 1]) {
            unsigned int start = i ? launcherFlagEnds[i - 1] : 0;

            n->size = launcherFlagEnds[i] - start;
            n->data = malloc(n->size);
            if (n->data) {
                SDL_memcpy(n->data, launcherFlags + start, n->size);
            }
            return;
        }
    }
}

static void Lang_Flags(void) {
    static const char* const codes[LANG_COUNT] = {"cl", "us", "br", "ru", "de", "cn", "jp", "ua"};
    int i;

    for (i = 0; i < LANG_COUNT; i++) {
        picNew_t n;

        SDL_zero(n);
        Flag_Copy(codes[i], &n);
        if (n.data) {
            Image_FromPng(&langFlags[i], n.data, (unsigned int)n.size, TOP_FLAG);
            free(n.data);
        }
    }
}

static void Pic_Fetch(int i) {
    char url[640], escaped[512];
    picNew_t* n = &picsNew[i];
    const char* key = picsJob[i];
    bytes_t bytes;

    SDL_strlcpy(n->key, key, sizeof(n->key));
    n->data = n->rgba = NULL;
    n->size = 0;
    if (key[0] == 'f') {
        Flag_Copy(key + 2, n);
        return;
    }
    if (key[0] == 'm') {
        SDL_snprintf(url, sizeof(url), "%s" PAK_GAME, basePath);
        SDL_snprintf(escaped, sizeof(escaped), "models/players/%s/icon_default.png", key + 2);
        n->data = Pak_Read(url, escaped, &n->size);
        return;
    }
    if ((key[0] == 'c' || key[0] == 'B' || key[0] == 'R' || key[0] == 't') && SDL_strncmp(key + 2, "https://", 8)) {
        Url_Escape(key + 2, escaped, sizeof(escaped));
        SDL_snprintf(url, sizeof(url), CLAN_IMAGE "%s&w=%d&q=75", escaped, key[0] == 'c' ? 64 : key[0] == 't' ? 256 : key[0] == 'R' ? 640 : HUB_CW * uiScale > 1200.0f ? 1920 : 1200);
    } else if (key[2] == '/') {
        SDL_snprintf(url, sizeof(url), SITE "%s", key + 2);
    } else {
        SDL_strlcpy(url, key + 2, sizeof(url));
    }
    bytes.out = malloc(PIC_BYTES);
    bytes.size = PIC_BYTES;
    bytes.total = 0;
    if (bytes.out && (Http_Fetch(url, 5000, Bytes_Sink, &bytes) || (bytes.total > PIC_BYTES / 2 && Gif_Is(bytes.out, bytes.total))) && bytes.total > 8) {
        n->data = bytes.out;
        n->size = bytes.total;
    } else {
        free(bytes.out);
    }
}

static float Pic_Target(char kind) {
    switch (kind) {
        case 'f':
            return FLAG_SIDE;
        case 'A':
            return 104.0f;
        case 'B':
            return HUB_CW;
        case 'R':
            return 560.0f;
        case 'i':
            return 56.0f;
        case 't':
            return BADGE_W;
        case 'c':
            return 44.0f;
        case 'z':
            return 16.0f;
        default:
            return TOP_FACE;
    }
}

static bool Line_Dark(const unsigned char* p, int count, int step) {
    int i;

    for (i = 0; i < count; i++, p += step) {
        if (p[0] > 10 || p[1] > 10 || p[2] > 10) {
            return false;
        }
    }
    return true;
}

static void Pic_Trim(picNew_t* n) {
    unsigned char* px = n->rgba;
    int x0 = 0, y0 = 0, x1 = n->w, y1 = n->h, y;

    while (x0 < n->w / 3 && Line_Dark(px + x0 * 4, n->h, n->w * 4)) {
        x0++;
    }
    while (x1 > n->w * 2 / 3 && Line_Dark(px + (x1 - 1) * 4, n->h, n->w * 4)) {
        x1--;
    }
    while (y0 < n->h / 3 && Line_Dark(px + y0 * n->w * 4, n->w, 4)) {
        y0++;
    }
    while (y1 > n->h * 2 / 3 && Line_Dark(px + (y1 - 1) * n->w * 4, n->w, 4)) {
        y1--;
    }
    if (x0 || y0 || x1 < n->w || y1 < n->h) {
        for (y = y0; y < y1; y++) {
            SDL_memmove(px + (y - y0) * (x1 - x0) * 4, px + (y * n->w + x0) * 4, (size_t)(x1 - x0) * 4);
        }
        n->w = x1 - x0;
        n->h = y1 - y0;
    }
}

static void Pic_Decode(picNew_t* n) {
    const unsigned char* d = n->data;

    if (n->size > 8 && d[0] == 0x89 && d[1] == 'P' && d[2] == 'N' && d[3] == 'G') {
        n->rgba = Png_Rgba(d, n->size, &n->w, &n->h);
    } else if (n->size > 3 && d[0] == 0xFF && d[1] == 0xD8) {
        n->rgba = Jpeg_Rgba(d, n->size, 1, &n->w, &n->h);
    } else if (Gif_Is(d, n->size)) {
        n->rgba = Gif_Rgba(d, n->size, &n->w, &n->h);
    }
    if (n->rgba && n->key[0] == 't') {
        Pic_Trim(n);
    }
    if (n->rgba) {
        Pixels_Shrink(n->rgba, &n->w, &n->h, Pic_Target(n->key[0]));
    }
    n->got = n->size > 0;
    free(n->data);
    n->data = NULL;
}

static int SDLCALL Pic_Worker(void* data) {
    int i;

    for (i = (int)(intptr_t)data; i < picsJobCount; i += PIC_WORKERS) {
        Pic_Fetch(i);
        Pic_Decode(&picsNew[i]);
    }
    return 0;
}

static int SDLCALL Pics_Thread(void* unused) {
    SDL_Thread* workers[PIC_WORKERS];
    int i;

    (void)unused;
    for (i = 0; i < PIC_WORKERS; i++) {
        workers[i] = i < picsJobCount ? SDL_CreateThread(Pic_Worker, "pic", (void*)(intptr_t)i) : NULL;
    }
    for (i = 0; i < PIC_WORKERS; i++) {
        if (workers[i]) {
            SDL_WaitThread(workers[i], NULL);
        } else if (i < picsJobCount) {
            Pic_Worker((void*)(intptr_t)i);
        }
    }
    SDL_SetAtomicInt(&picsState, 2);
    Wake();
    return 0;
}

static pic_t* Pic_Find(const char* key) {
    int i;

    for (i = 0; i < picCount; i++) {
        if (!SDL_strcmp(pics[i].key, key)) {
            return &pics[i];
        }
    }
    return NULL;
}

static void Pic_Want(const char* kind, const char* value) {
    char key[sizeof(pics[0].key)];
    pic_t* pic;

    if (!value[0] || picsJobCount >= PIC_JOBS) {
        return;
    }
    SDL_snprintf(key, sizeof(key), "%s%s", kind, value);
    pic = Pic_Find(key);
    if (pic) {
        if (!pic->done && pic->again && SDL_GetTicks() >= pic->again) {
            pic->again = 0;
            SDL_strlcpy(picsJob[picsJobCount++], key, sizeof(picsJob[0]));
        }
        return;
    }
    if (picCount >= PIC_MAX) {
        return;
    }
    SDL_zero(pics[picCount]);
    SDL_strlcpy(pics[picCount].key, key, sizeof(pics[0].key));
    picCount++;
    SDL_strlcpy(picsJob[picsJobCount++], key, sizeof(picsJob[0]));
}

static void Pic_Take(picNew_t* n) {
    pic_t* pic = Pic_Find(n->key);

    if (pic && n->rgba) {
        Image_Upload(&pic->img, n->rgba, n->w, n->h);
    }
    if (pic && (pic->img.tex || n->got || ++pic->tries >= 3)) {
        pic->done = true;
    } else if (pic) {
        pic->again = SDL_GetTicks() + 3000;
    }
    free(n->rgba);
    n->rgba = NULL;
}

static void Face_Pics(void);
static void Club_Pics(void);

static void Pics_Poll(void) {
    static int next;
    int state = SDL_GetAtomicInt(&picsState), i;

    if (state == 1) {
        return;
    }
    if (state == 2) {
        Uint64 start = SDL_GetTicksNS();

        while (next < picsJobCount && SDL_GetTicksNS() - start < TAKE_NS) {
            Pic_Take(&picsNew[next++]);
        }
        if (next < picsJobCount) {
            Wake();
            return;
        }
        next = 0;
        SDL_SetAtomicInt(&picsState, 0);
    }
    picsJobCount = 0;
    for (i = 0; boxOpen && liveLoaded && i < liveCount; i++) {
        const player_t* pl = &livePlayers[i];

        Pic_Want("a:", pl->avatar);
        Pic_Want("f:", pl->country);
        Pic_Want("c:", pl->clan ? (pl->clanPic[0] ? pl->clanPic : CLAN_DEFAULT) : "");
    }
    for (i = 0; !hubOpen && i < SDL_min(frontLive.count, FRONT_MEN); i++) {
        const player_t* pl = &frontLive.men[i];

        Pic_Want("a:", pl->avatar);
        Pic_Want("c:", pl->clan ? (pl->clanPic[0] ? pl->clanPic : CLAN_DEFAULT) : "");
    }
    Face_Pics();
    Club_Pics();
    if (Club_On()) {
        Pic_Want("a:", meProfile.avatar);
        for (i = 0; rateHome && !hubOpen && i < HUB_MODES; i++) {
            if (meProfile.rates.rated[i] && meProfile.rates.games[i] > 0) {
                Pic_Want("i:", hubTierImage[Tier_Of(meProfile.rates.rating[i])]);
            }
        }
    }
    Hub_Pics();
    Seek_Pics();
    if (!picsJobCount) {
        return;
    }
    if (picsThread) {
        SDL_WaitThread(picsThread, NULL);
        picsThread = NULL;
    }
    SDL_SetAtomicInt(&picsState, 1);
    picsThread = SDL_CreateThread(Pics_Thread, "pics", NULL);
    if (!picsThread) {
        picsJobCount = 0;
        SDL_SetAtomicInt(&picsState, 0);
    }
}
