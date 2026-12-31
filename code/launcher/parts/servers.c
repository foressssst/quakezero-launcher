static steamWorld_t worldRaw[STEAMW_MAX];
static int hubSrvTab;
static Uint64 worldAskAt;

static void Srv_Where(const server_t* s, char* out, size_t size) {
    SDL_snprintf(out, size, "%s%s%s", s->mode, s->mode[0] ? " - " : "", Map_Title(s->map));
}

static const char* World_Mode(const char* tags) {
    static const char* const keys[] = {"ffa", "duel", "race", "tdm", "clanarena", "ctf", "oneflag", "overload", "harvester", "freezetag", "domination", "a&d", "redrover"};
    static const char* const names[] = {"FFA", "DUEL", "RACE", "TDM", "CA", "CTF", "1FCTF", "OB", "HAR", "FT", "DOM", "A&D", "RR"};
    static char first[32];
    const char* comma = SDL_strchr(tags, ',');
    size_t i, n = comma ? (size_t)(comma - tags) : SDL_strlen(tags);

    SDL_strlcpy(first, tags, SDL_min(n + 1, sizeof(first)));
    for (i = 0; i < SDL_arraysize(keys); i++) {
        if (!SDL_strcasecmp(first, keys[i])) {
            return names[i];
        }
    }
    return Text_Upper(first);
}

#ifdef LAUNCHER_SHOT
static bool World_Alone(void) {
    const char* v = SDL_getenv("LAUNCHER_MUNDO");

    return v && !SDL_strcmp(v, "solo");
}
#endif

static void World_Want(Uint64 every) {
    Uint64 now = SDL_GetTicks();
    int state = SteamW_State();

#ifdef LAUNCHER_SHOT
    if (World_Alone()) {
        return;
    }
#endif
    if (gameProcess || state == STEAMW_LOADING || (worldAskAt && now - worldAskAt < every && state != STEAMW_IDLE)) {
        return;
    }
    worldAskAt = now;
    SteamW_Ask();
}

#ifdef LAUNCHER_SHOT
static bool World_Fake(void) {
    const char* v = SDL_getenv("LAUNCHER_MUNDO");

    return v && SDL_strcmp(v, "vacio") && SDL_strcmp(v, "real") && !World_Alone();
}

static int World_Sample(void) {
    static const char* const rows[][4] = {{"Frag Cave | Clan Arena | Frankfurt", "campgrounds", "clanarena,pql", "10.0.0.1:27960"},
                                          {"North Duel #2", "bloodrun", "duel", "10.0.0.2:27961"},
                                          {"Instagib Party", "almostlost", "ffa,instagib", "10.0.0.3:27962"},
                                          {"Old School CTF", "shiningforces", "ctf", "10.0.0.4:27963"},
                                          {"Freeze Tag Pub", "furiousheights", "freezetag", "10.0.0.5:27964"},
                                          {"TDM 4v4", "hiddenfortress", "tdm", "10.0.0.6:27965"},
                                          {"CTF Pickup", "siberia", "ctf", "10.0.0.7:27966"}};
    static const int nums[][5] = {{14, 16, 0, 38, 0}, {2, 2, 0, 52, 0}, {9, 24, 3, 131, 0}, {6, 16, 0, 160, 0}, {0, 16, 0, 74, 0}, {0, 8, 0, 210, 0}, {7, 10, 0, 61, 1}};
    int i, n = (int)SDL_arraysize(rows);

    for (i = 0; i < n; i++) {
        steamWorld_t* w = &worldRaw[i];

        SDL_zerop(w);
        SDL_strlcpy(w->name, rows[i][0], sizeof(w->name));
        SDL_strlcpy(w->map, rows[i][1], sizeof(w->map));
        SDL_strlcpy(w->tags, rows[i][2], sizeof(w->tags));
        SDL_strlcpy(w->addr, rows[i][3], sizeof(w->addr));
        w->players = nums[i][0];
        w->max = nums[i][1];
        w->bots = nums[i][2];
        w->ping = nums[i][3];
        w->password = nums[i][4] != 0;
        w->vac = true;
    }
    return n;
}
#endif

#define PING_MAX 1400
#define PING_BURST 5
#define PING_PASSES 2
#define PING_CLUB_EVERY 20000
#define PING_STATUS 1399
#define CARD_MAX (FAV_MAX + REC_MAX + 1)

typedef struct {
    Uint64 key, sent;
    int ping, humans, arena, passes, card;
    bool status;
    char need[24];
} pingJob_t;

typedef struct {
    Uint64 key;
    char name[96], map[32], tags[128];
    int max;
    bool locked;
} srvCard_t;

#ifdef _WIN32
typedef SOCKET pingSocket_t;
typedef int pingLen_t;
#define PING_BAD INVALID_SOCKET
#else
typedef int pingSocket_t;
typedef socklen_t pingLen_t;
#define PING_BAD (-1)
#endif

static pingJob_t pingJobs[PING_MAX], pingKnown[PING_MAX];
static int pingJobCount, pingKnownCount;
static srvCard_t srvCards[CARD_MAX], pingCards[CARD_MAX];
static int srvCardCount, srvCardNext, pingCardCount;
static char srvTyped[48];
static SDL_AtomicInt pingState;
static Uint64 pingAt, pingClubAt;
static bool pingIdle;

static Uint64 Ping_Key(const char* addr) {
    unsigned a, b, c, d, port;

    if (SDL_sscanf(addr, "%u.%u.%u.%u:%u", &a, &b, &c, &d, &port) != 5 || a > 255 || b > 255 || c > 255 || d > 255 || !port || port > 65535) {
        return 0;
    }
    return ((Uint64)((a << 24) | (b << 16) | (c << 8) | d) << 16) | port;
}

static int SDLCALL Ping_Order(const void* a, const void* b) {
    Uint64 x = ((const pingJob_t*)a)->key, y = ((const pingJob_t*)b)->key;

    return x < y ? -1 : x > y;
}

static pingJob_t* Ping_Find(Uint64 key, int count) {
    pingJob_t probe;

    probe.key = key;
    return key ? (pingJob_t*)SDL_bsearch(&probe, pingKnown, (size_t)count, sizeof(pingKnown[0]), Ping_Order) : NULL;
}

static void Srv_Live(listed_t* l) {
    const pingJob_t* known = Ping_Find(Ping_Key(l->s.addr), pingKnownCount);

    l->ping = known ? known->ping : -1;
    l->arena = known ? known->arena : -1;
    SDL_strlcpy(l->need, known ? known->need : "", sizeof(l->need));
    if (known && known->humans >= 0) {
        l->s.players = known->humans;
    }
}

static int Ping_Humans(const unsigned char* p, int size) {
    const unsigned char* end = p + size;
    int strings = 0;

    if (size < 1) {
        return -1;
    }
    for (p++; p < end && strings < 4; p++) {
        if (!*p) {
            strings++;
        }
    }
    if (strings < 4 || end - p < 5) {
        return -1;
    }
    return SDL_max(0, (int)p[2] - (int)p[4]);
}

static const unsigned char* Info_Text(const unsigned char* p, const unsigned char* end, char* out, size_t size) {
    size_t n = 0;

    for (; p < end && *p; p++) {
        if (n + 1 < size) {
            out[n++] = (char)*p;
        }
    }
    if (size) {
        out[n] = '\0';
    }
    return p < end ? p + 1 : end;
}

static void Info_Read(const unsigned char* p, int size, srvCard_t* card) {
    const unsigned char* end = p + size;
    int extra;

    p = Info_Text(p + 1, end, card->name, sizeof(card->name));
    p = Info_Text(p, end, card->map, sizeof(card->map));
    p = Info_Text(p, end, NULL, 0);
    p = Info_Text(p, end, NULL, 0);
    if (end - p < 10) {
        return;
    }
    card->max = p[3];
    card->locked = p[7] != 0;
    p = Info_Text(p + 9, end, NULL, 0);
    extra = p < end ? *p++ : 0;
    p += (extra & 0x80 ? 2 : 0) + (extra & 0x10 ? 8 : 0);
    if (extra & 0x40) {
        p = Info_Text(p + 2, end, NULL, 0);
    }
    if (extra & 0x20) {
        Info_Text(p, end, card->tags, sizeof(card->tags));
    }
}

static void Ping_Send(pingSocket_t s, Uint64 key, const unsigned char* data, int size) {
    struct sockaddr_in to;

    SDL_zero(to);
    to.sin_family = AF_INET;
    to.sin_addr.s_addr = htonl((Uint32)(key >> 16));
    to.sin_port = htons((Uint16)(key & 0xFFFF));
    sendto(s, (const char*)data, size, 0, (const struct sockaddr*)&to, sizeof(to));
}

static const char* Status_Value(const char* info, const char* key, char* out, size_t size) {
    size_t n = SDL_strlen(key), k;
    const char* p = info;

    out[0] = '\0';
    while (p && *p == '\\') {
        const char* v = SDL_strchr(p + 1, '\\');

        if (!v) {
            break;
        }
        if ((size_t)(v - p - 1) == n && !SDL_strncasecmp(p + 1, key, n)) {
            for (k = 0, v++; *v && *v != '\\' && *v != '\n' && k + 1 < size; v++) {
                out[k++] = *v;
            }
            out[k] = '\0';
            return out;
        }
        p = SDL_strchr(v + 1, '\\');
    }
    return NULL;
}

static int Status_Arena(const unsigned char* reply, int size) {
    char text[PING_STATUS + 1], value[16];
    const char* info;
    const char* line;
    int teamsize, gametype, playing, clients = 0, limit;

    if (size <= 0) {
        return -1;
    }
    SDL_memcpy(text, reply, (size_t)SDL_min(size, PING_STATUS));
    text[SDL_min(size, PING_STATUS)] = '\0';
    info = SDL_strchr(text, '\n');
    if (!info || !Status_Value(info + 1, "teamsize", value, sizeof(value))) {
        return -1;
    }
    teamsize = SDL_atoi(value);
    gametype = Status_Value(info + 1, "g_gametype", value, sizeof(value)) ? SDL_atoi(value) : -1;
    if (gametype == 1) {
        limit = 2;
    } else if (teamsize <= 0) {
        return 0;
    } else {
        limit = gametype == 0 || gametype == 2 ? teamsize : teamsize * 2;
    }
    if (Status_Value(info + 1, "qz_ingame", value, sizeof(value))) {
        playing = SDL_atoi(value);
        return playing >= limit;
    }
    for (line = SDL_strchr(info + 1, '\n'); line && line[1]; line = SDL_strchr(line + 1, '\n')) {
        clients++;
    }
    return clients < limit ? 0 : -1;
}

static void Status_Need(const unsigned char* reply, int size, char* out, size_t room) {
    char text[PING_STATUS + 1];
    const char* info;
    const char* c;

    out[0] = '\0';
    if (size <= 0) {
        return;
    }
    SDL_memcpy(text, reply, (size_t)SDL_min(size, PING_STATUS));
    text[SDL_min(size, PING_STATUS)] = '\0';
    info = SDL_strchr(text, '\n');
    if (!info || !Status_Value(info + 1, "sv_minClientVersion", out, room)) {
        out[0] = '\0';
        return;
    }
    for (c = out; *c; c++) {
        if (!SDL_isalnum((unsigned char)*c) && *c != '.' && *c != '-') {
            out[0] = '\0';
            return;
        }
    }
}

static void Ping_Read(pingSocket_t s, const unsigned char* ask, int size) {
    unsigned char reply[1400], again[64];
    struct sockaddr_in from;
    pingLen_t len;
    Uint64 key;
    int n, i;

    for (;;) {
        len = sizeof(from);
        n = (int)recvfrom(s, (char*)reply, sizeof(reply), 0, (struct sockaddr*)&from, &len);
        if (n < 0) {
            return;
        }
        if (n < 5 || reply[0] != 0xFF || reply[1] != 0xFF || reply[2] != 0xFF || reply[3] != 0xFF) {
            continue;
        }
        key = ((Uint64)ntohl(from.sin_addr.s_addr) << 16) | ntohs(from.sin_port);
        for (i = 0; i < pingJobCount && pingJobs[i].key != key; i++) {
        }
        if (i < pingJobCount && n > 18 && !SDL_memcmp(reply + 4, "statusResponse", 14)) {
            pingJobs[i].arena = Status_Arena(reply + 18, n - 18);
            Status_Need(reply + 18, n - 18, pingJobs[i].need, sizeof(pingJobs[i].need));
            continue;
        }
        if (i == pingJobCount || pingJobs[i].ping >= 0) {
            continue;
        }
        if (reply[4] == 'A' && n >= 9 && size + 4 <= (int)sizeof(again)) {
            SDL_memcpy(again, ask, (size_t)size);
            SDL_memcpy(again + size, reply + 5, 4);
            Ping_Send(s, key, again, size + 4);
            pingJobs[i].sent = SDL_GetTicks();
        } else if (reply[4] == 'I') {
            pingJobs[i].ping = (int)SDL_min(SDL_GetTicks() - pingJobs[i].sent, 999);
            pingJobs[i].humans = Ping_Humans(reply + 5, n - 5);
            if (pingJobs[i].card >= 0) {
                Info_Read(reply + 5, n - 5, &pingCards[pingJobs[i].card]);
            }
        }
    }
}

static int Live_Players(const unsigned char* p, int size, player_t* out, int max) {
    const unsigned char* end = p + size;
    int count, i, n = 0;

    if (size < 1) {
        return -1;
    }
    count = *p++;
    for (i = 0; i < count && p < end; i++) {
        const unsigned char* name;
        size_t len;

        p++;
        name = p;
        while (p < end && *p) {
            p++;
        }
        if (p + 9 > end) {
            break;
        }
        len = (size_t)(p - name);
        p++;
        if (n < max && len) {
            player_t* pl = &out[n];

            SDL_zerop(pl);
            SDL_memcpy(pl->raw, name, SDL_min(len, sizeof(pl->raw) - 1));
            Name_Plain(pl->raw, pl->name, sizeof(pl->name));
            pl->score = (int)(Sint32)Rd32(p);
            if (pl->name[0]) {
                n++;
            }
        }
        p += 8;
    }
    return n;
}

static int Live_Query(const char* addr, player_t* out, int max) {
    unsigned char ask[9] = {0xFF, 0xFF, 0xFF, 0xFF, 'U', 0xFF, 0xFF, 0xFF, 0xFF};
    unsigned char reply[1400];
    Uint64 key = Ping_Key(addr);
    pingSocket_t s;
    int tries, n = -1;

    if (!key) {
        return -1;
    }
    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == PING_BAD) {
        return -1;
    }
    for (tries = 0; tries < 4 && n < 0; tries++) {
        Uint64 until = SDL_GetTicks() + 1000;
        bool again = false;

        Ping_Send(s, key, ask, (int)sizeof(ask));
        while (!again && n < 0 && SDL_GetTicks() < until) {
            struct timeval wait = {0, 100000};
            struct sockaddr_in from;
            pingLen_t len = sizeof(from);
            fd_set ready;
            int got;

            FD_ZERO(&ready);
            FD_SET(s, &ready);
            if (select((int)s + 1, &ready, NULL, NULL, &wait) <= 0) {
                continue;
            }
            got = (int)recvfrom(s, (char*)reply, sizeof(reply), 0, (struct sockaddr*)&from, &len);
            if (got < 5 || (((Uint64)ntohl(from.sin_addr.s_addr) << 16) | ntohs(from.sin_port)) != key ||
                reply[0] != 0xFF || reply[1] != 0xFF || reply[2] != 0xFF || reply[3] != 0xFF) {
                continue;
            }
            if (reply[4] == 'A' && got >= 9) {
                SDL_memcpy(ask + 5, reply + 5, 4);
                again = true;
            } else if (reply[4] == 'D') {
                n = Live_Players(reply + 5, got - 5, out, max);
            }
        }
    }
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
    return n;
}

static int SDLCALL Ping_Thread(void* unused) {
    static const unsigned char ask[] = "\xFF\xFF\xFF\xFFTSource Engine Query";
    static const unsigned char status[] = "\xFF\xFF\xFF\xFFgetstatus";
    pingSocket_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    Uint64 last = 0;
    int next = 0, i;

    (void)unused;
    if (s != PING_BAD) {
#ifdef _WIN32
        u_long on = 1;

        ioctlsocket(s, FIONBIO, &on);
#else
        fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
        for (;;) {
            struct timeval tick = {0, 2000};
            fd_set ready;
            Uint64 now = SDL_GetTicks();

            if (next < pingJobCount && now - last >= 10) {
                for (i = 0; i < PING_BURST && next < pingJobCount; i++, next++) {
                    pingJobs[next].sent = now;
                    Ping_Send(s, pingJobs[next].key, ask, (int)sizeof(ask));
                    if (pingJobs[next].status) {
                        Ping_Send(s, pingJobs[next].key, status, (int)sizeof(status) - 1);
                    }
                }
                last = now;
            }
            FD_ZERO(&ready);
            FD_SET(s, &ready);
            select((int)s + 1, &ready, NULL, NULL, &tick);
            Ping_Read(s, ask, (int)sizeof(ask));
            if (next >= pingJobCount && SDL_GetTicks() - last > 1500) {
                break;
            }
        }
#ifdef _WIN32
        closesocket(s);
#else
        close(s);
#endif
    }
    SDL_SetAtomicInt(&pingState, 2);
    Wake();
    return 0;
}

static srvCard_t* Card_Find(Uint64 key) {
    int i;

    for (i = 0; i < srvCardCount; i++) {
        if (srvCards[i].key == key) {
            return &srvCards[i];
        }
    }
    return NULL;
}

static void Card_Keep(Uint64 key, const srvCard_t* card) {
    srvCard_t* kept = Card_Find(key);

    if (!kept) {
        kept = &srvCards[srvCardNext++ % CARD_MAX];
        srvCardCount = SDL_min(srvCardCount + 1, CARD_MAX);
    }
    *kept = *card;
    kept->key = key;
}

static void Ping_Merge(void) {
    int i, old = pingKnownCount;
    bool more = false;

    for (i = 0; i < pingJobCount; i++) {
        pingJob_t* known = Ping_Find(pingJobs[i].key, old);

        pingJobs[i].passes++;
        more = more || pingJobs[i].passes < PING_PASSES;
        if (pingJobs[i].card >= 0 && pingJobs[i].ping >= 0) {
            Card_Keep(pingJobs[i].key, &pingCards[pingJobs[i].card]);
        }
        if (known) {
            if (pingJobs[i].ping >= 0) {
                known->ping = known->passes && known->ping >= 0 ? SDL_min(known->ping, pingJobs[i].ping) : pingJobs[i].ping;
                known->humans = pingJobs[i].humans;
            } else if (!known->passes) {
                known->ping = known->humans = -1;
            }
            known->passes = pingJobs[i].passes;
            if (pingJobs[i].arena >= 0) {
                known->arena = pingJobs[i].arena;
            }
            if (pingJobs[i].need[0]) {
                SDL_strlcpy(known->need, pingJobs[i].need, sizeof(known->need));
            }
        } else if (pingKnownCount < PING_MAX) {
            pingKnown[pingKnownCount++] = pingJobs[i];
        }
    }
    SDL_qsort(pingKnown, (size_t)pingKnownCount, sizeof(pingKnown[0]), Ping_Order);
    if (more) {
        Wake();
    }
}

#ifdef _WIN32
static void Ping_Sockets(void) {
    static bool ready;
    WSADATA wsa;

    if (!ready) {
        ready = WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
    }
}
#endif

static void Ping_Want(Uint64 every) {
    Uint64 now = SDL_GetTicks(), key;
    int i, state = SDL_GetAtomicInt(&pingState);
    SDL_Thread* thread;
    bool busy, all, club;

    if (state == 1 || gameProcess) {
        return;
    }
    if (state == 2) {
        Ping_Merge();
        SDL_SetAtomicInt(&pingState, 0);
        srvAt = 0;
        return;
    }
    busy = SteamW_State() == STEAMW_LOADING;
    all = !pingAt || now - pingAt >= every;
    club = !pingClubAt || now - pingClubAt >= PING_CLUB_EVERY;
    for (i = 0; all && i < pingKnownCount; i++) {
        pingKnown[i].passes = 0;
    }
    pingJobCount = pingCardCount = 0;
    for (i = 0; i < srvCount && pingJobCount < PING_MAX; i++) {
        const pingJob_t* known;
        bool ours, loose = srvList[i].loose;

        key = Ping_Key(srvList[i].s.addr);
        known = Ping_Find(key, pingKnownCount);
        ours = Srv_Club(srvList[i].s.addr) >= 0;
        if (key && (busy ? (ours || loose) && !known : !known || known->passes < PING_PASSES || (club && ours))) {
            pingJobs[pingJobCount].key = key;
            pingJobs[pingJobCount].passes = known ? known->passes : 0;
            pingJobs[pingJobCount].status = ours || pingJobs[pingJobCount].passes == 1;
            pingJobs[pingJobCount].sent = 0;
            pingJobs[pingJobCount].ping = -1;
            pingJobs[pingJobCount].humans = -1;
            pingJobs[pingJobCount].arena = -1;
            pingJobs[pingJobCount].need[0] = '\0';
            pingJobs[pingJobCount].card = -1;
            if (loose && pingCardCount < CARD_MAX) {
                SDL_zero(pingCards[pingCardCount]);
                pingJobs[pingJobCount].card = pingCardCount++;
            }
            pingJobCount++;
        }
    }
    pingIdle = !pingJobCount;
    if (!pingJobCount) {
        return;
    }
#ifdef _WIN32
    Ping_Sockets();
#endif
    if (all) {
        pingAt = now;
    }
    if (all || club) {
        pingClubAt = now;
    }
    SDL_SetAtomicInt(&pingState, 1);
    thread = SDL_CreateThread(Ping_Thread, "ping", NULL);
    if (thread) {
        SDL_DetachThread(thread);
    } else {
        SDL_SetAtomicInt(&pingState, 0);
    }
}

static int Srv_Club(const char* addr) {
    int k;

    for (k = 0; k < serverCount; k++) {
        if (!SDL_strcmp(servers[k].addr, addr)) {
            return k;
        }
    }
    return -1;
}

static int Srv_Compare(const listed_t* x, const listed_t* y, bool flip) {
    int px = x->ping < 0 ? SDL_MAX_SINT32 : x->ping, py = y->ping < 0 ? SDL_MAX_SINT32 : y->ping, d = 0, by = sortBy[SORT_SERVERS].col;

    if (by == 0 && (x->ping < 0) != (y->ping < 0)) {
        return x->ping < 0 ? 1 : -1;
    }
    if (by == 2 && (!x->s.mode[0] || !y->s.mode[0]) && x->s.mode[0] != y->s.mode[0]) {
        return x->s.mode[0] ? -1 : 1;
    }
    if (by == 0) {
        d = px < py ? -1 : px > py ? 1 : 0;
    } else if (by == 1) {
        d = y->s.players - x->s.players;
    } else if (by == 2) {
        d = SDL_strcasecmp(x->s.mode, y->s.mode);
    } else if (by == 3) {
        d = SDL_strcasecmp(x->s.name, y->s.name);
    }
    if (d) {
        return flip ? -d : d;
    }
    if (px != py) {
        return px < py ? -1 : 1;
    }
    if (x->s.players != y->s.players) {
        return y->s.players - x->s.players;
    }
    return SDL_strcmp(x->s.name, y->s.name);
}

static int SDLCALL Srv_Order(const void* a, const void* b) {
    return Srv_Compare((const listed_t*)a, (const listed_t*)b, false);
}

static int SDLCALL Srv_Flipped(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b, d = Srv_Compare(&srvList[x], &srvList[y], true);

    return d ? d : x - y;
}

static int Srv_Find(const char* addr) {
    int i;

    for (i = 0; i < srvCount; i++) {
        if (!SDL_strcmp(srvList[i].s.addr, addr)) {
            return i;
        }
    }
    return -1;
}

static void Srv_Typed(char* out, size_t size) {
    const char* p = SDL_strcasestr(srvText, "connect");
    unsigned long part[4], port = 27960;
    char* next = NULL;
    int i;

    out[0] = '\0';
    if (!srvText[0] || SDL_GetTicks() - srvTextAt < 500) {
        return;
    }
    for (p = p ? p + 7 : srvText; *p == ' ' || *p == '/'; p++) {
    }
    for (i = 0; i < 4; i++) {
        if (!SDL_isdigit((unsigned char)*p)) {
            return;
        }
        part[i] = SDL_strtoul(p, &next, 10);
        if (part[i] > 255 || (i < 3 && *next != '.')) {
            return;
        }
        p = i < 3 ? next + 1 : next;
    }
    if (*p == ':' && SDL_isdigit((unsigned char)p[1])) {
        port = SDL_strtoul(p + 1, NULL, 10);
    }
    SDL_snprintf(out, size, "%lu.%lu.%lu.%lu:%lu", part[0], part[1], part[2], part[3], port);
    if (!Ping_Key(out)) {
        out[0] = '\0';
    }
}

static bool Srv_IsTyped(const char* addr) {
    return srvTyped[0] && !SDL_strcmp(addr, srvTyped);
}

static void Srv_Loose(const char* addr) {
    const srvCard_t* card = Card_Find(Ping_Key(addr));
    listed_t* l = &srvList[srvCount];

    if (srvCount >= SRV_LIST || Srv_Find(addr) >= 0) {
        return;
    }
    SDL_zerop(l);
    l->loose = true;
    SDL_strlcpy(l->s.addr, addr, sizeof(l->s.addr));
    if (card) {
        Server_Name(card->name, l->s.name, sizeof(l->s.name));
        SDL_strlcpy(l->s.map, card->map, sizeof(l->s.map));
        SDL_strlcpy(l->s.mode, World_Mode(card->tags), sizeof(l->s.mode));
        SDL_strlcpy(l->tags, card->tags, sizeof(l->tags));
        l->s.max = card->max;
        l->locked = card->locked;
    }
    if (!l->s.name[0]) {
        SDL_strlcpy(l->s.name, addr, sizeof(l->s.name));
    }
    Srv_Live(l);
    srvCount++;
}

static void Srv_Build(void) {
    Uint64 now = SDL_GetTicks();
    bool seen[SRV_MAX];
    char typed[sizeof(srvTyped)];
    int n, i, k;

    Srv_Typed(typed, sizeof(typed));
    if (srvAt && now - srvAt < 500 && srvClub == Club_On() && !SDL_strcmp(typed, srvTyped)) {
        return;
    }
    SDL_strlcpy(srvTyped, typed, sizeof(srvTyped));
    srvAt = now;
    srvClub = Club_On();
    SDL_zeroa(seen);
    n = SteamF_State() == STEAMF_UP ? SteamW_Copy(worldRaw, STEAMW_MAX) : 0;
#ifdef LAUNCHER_SHOT
    if (World_Fake()) {
        n = World_Sample();
    }
#endif
    srvCount = 0;
    for (i = 0; i < n && srvCount < STEAMW_MAX; i++) {
        const steamWorld_t* w = &worldRaw[i];
        listed_t* l = &srvList[srvCount];

        k = Srv_Club(w->addr);
        if (k >= 0) {
            seen[k] = true;
        }
        if (!w->vac && k < 0 && Fav_Find(w->addr) < 0 && Rec_Find(w->addr) < 0 && !Srv_IsTyped(w->addr)) {
            continue;
        }
        l->locked = w->password;
        l->loose = false;
        l->bots = w->bots;
        SDL_strlcpy(l->tags, w->tags, sizeof(l->tags));
        if (k >= 0) {
            l->s = servers[k];
        } else {
            SDL_zero(l->s);
            Server_Name(w->name, l->s.name, sizeof(l->s.name));
            SDL_strlcpy(l->s.map, w->map, sizeof(l->s.map));
            SDL_strlcpy(l->s.mode, World_Mode(w->tags), sizeof(l->s.mode));
            SDL_strlcpy(l->s.addr, w->addr, sizeof(l->s.addr));
            l->s.players = SDL_max(0, w->players - w->bots);
            l->s.max = w->max;
        }
        Srv_Live(l);
        if (w->ping > 0 && (l->ping < 0 || w->ping < l->ping)) {
            l->ping = w->ping;
        }
#ifdef LAUNCHER_SHOT
        if (World_Fake()) {
            l->ping = w->ping;
        }
#endif
        l->club = k >= 0 && Club_On();
        srvCount++;
    }
    for (k = 0; k < serverCount && srvCount < SRV_LIST; k++) {
        if (!seen[k]) {
            srvList[srvCount].s = servers[k];
            srvList[srvCount].tags[0] = '\0';
            srvList[srvCount].locked = srvList[srvCount].loose = false;
            srvList[srvCount].bots = 0;
            Srv_Live(&srvList[srvCount]);
            srvList[srvCount].club = Club_On();
#ifdef LAUNCHER_SHOT
            if (World_Fake()) {
                srvList[srvCount].ping = 9 + k;
            }
#endif
            srvCount++;
        }
    }
    for (k = 0; k < favCount; k++) {
        Srv_Loose(favAddr[k]);
    }
    for (k = 0; k < recCount; k++) {
        Srv_Loose(recAddr[k]);
    }
    if (srvTyped[0]) {
        Srv_Loose(srvTyped);
    }
    SDL_qsort(srvList, (size_t)srvCount, sizeof(srvList[0]), Srv_Order);
    for (i = 0; i < srvCount; i++) {
        srvView[i] = i;
    }
    if (sortBy[SORT_SERVERS].flip) {
        SDL_qsort(srvView, (size_t)srvCount, sizeof(srvView[0]), Srv_Flipped);
    }
}

static bool Shot_World(void) {
#ifdef LAUNCHER_SHOT
    const char* v = SDL_getenv("LAUNCHER_MUNDO");
    int state = SteamW_State();

    if (World_Alone()) {
        return SDL_GetTicks() > 7000 && SDL_GetAtomicInt(&pingState) == 0 && pingIdle;
    }
    return !v || SDL_strcmp(v, "real") || ((state == STEAMW_DONE || state == STEAMW_FAILED) && SDL_GetAtomicInt(&pingState) == 0 && pingIdle) || SDL_GetTicks() > 60000;
#else
    return true;
#endif
}

static const char* const srvModes[SRV_MODES] = {"CA", "CTF", "DUEL", "TDM", "FFA", "FT", "RACE"};

static int Fav_Find(const char* addr) {
    int i;

    for (i = 0; i < favCount; i++) {
        if (!SDL_strcmp(favAddr[i], addr)) {
            return i;
        }
    }
    return -1;
}

static void Fav_Add(const char* addr) {
    if (Ping_Key(addr) && Fav_Find(addr) < 0 && favCount < FAV_MAX) {
        SDL_strlcpy(favAddr[favCount++], addr, sizeof(favAddr[0]));
    }
}

static int Rec_Find(const char* addr) {
    int i;

    for (i = recCount - 1; i >= 0 && SDL_strcmp(recAddr[i], addr); i--) {
    }
    return i;
}

static void Rec_Add(const char* addr) {
    int k = Rec_Find(addr);

    if (!Ping_Key(addr) || (k >= 0 && k == recCount - 1)) {
        return;
    }
    if (k < 0 && recCount == REC_MAX) {
        k = 0;
    }
    if (k >= 0) {
        SDL_memmove(recAddr[k], recAddr[k + 1], (size_t)(recCount - k - 1) * sizeof(recAddr[0]));
        recCount--;
    }
    SDL_strlcpy(recAddr[recCount++], addr, sizeof(recAddr[0]));
}

static void Addr_Parse(const char* list, void (*add)(const char*)) {
    char one[48];
    size_t n;

    while (list && *list) {
        for (n = 0; list[n] && list[n] != ',' && list[n] != ' '; n++) {
        }
        if (n && n < sizeof(one)) {
            SDL_memcpy(one, list, n);
            one[n] = '\0';
            add(one);
        }
        list += n;
        while (*list == ',' || *list == ' ') {
            list++;
        }
    }
}

static void Fav_Toggle(const char* addr) {
    int k = Fav_Find(addr);

    if (k >= 0) {
        SDL_memmove(favAddr[k], favAddr[k + 1], (size_t)(favCount - k - 1) * sizeof(favAddr[0]));
        favCount--;
    } else {
        Fav_Add(addr);
    }
    Settings_Save();
}

static const char* Vdf_Token(const char* p, char* out, size_t size) {
    size_t n = 0;

    while (*p && *p != '"' && *p != '{' && *p != '}') {
        p++;
    }
    if (*p == '{' || *p == '}') {
        out[0] = *p;
        out[1] = '\0';
        return p + 1;
    }
    if (*p != '"') {
        return NULL;
    }
    for (p++; *p && *p != '"'; p++) {
        if (*p == '\\' && p[1]) {
            p++;
        }
        if (n + 1 < size) {
            out[n++] = *p;
        }
    }
    out[n] = '\0';
    return *p ? p + 1 : NULL;
}

static void Fav_SteamFile(const char* path) {
    char* text = SDL_LoadFile(path, NULL);
    char tok[128], key[32] = "", addr[48] = "", app[16] = "";
    const char* p = text;
    int depth = 0, favDepth = -1;

    while (p && (p = Vdf_Token(p, tok, sizeof(tok))) != NULL) {
        if (tok[0] == '{' && !tok[1]) {
            depth++;
            if (favDepth < 0 && !SDL_strcasecmp(key, "Favorites")) {
                favDepth = depth;
            }
            key[0] = addr[0] = app[0] = '\0';
        } else if (tok[0] == '}' && !tok[1]) {
            if (favDepth >= 0 && depth == favDepth + 1 && !SDL_strcmp(app, "282440")) {
                Fav_Add(addr);
            }
            if (depth == favDepth) {
                favDepth = -1;
            }
            depth--;
            key[0] = '\0';
        } else if (!key[0]) {
            SDL_strlcpy(key, tok, sizeof(key));
        } else {
            if (favDepth >= 0 && depth == favDepth + 1) {
                if (!SDL_strcasecmp(key, "address")) {
                    SDL_strlcpy(addr, tok, sizeof(addr));
                } else if (!SDL_strcasecmp(key, "appid")) {
                    SDL_strlcpy(app, tok, sizeof(app));
                }
            }
            key[0] = '\0';
        }
    }
    SDL_free(text);
}

static SDL_EnumerationResult SDLCALL Fav_SteamUser(void* userdata, const char* dir, const char* name) {
    char path[1400];

    (void)userdata;
    SDL_snprintf(path, sizeof(path), "%s%s/7/remote/serverbrowser_hist.vdf", dir, name);
    Fav_SteamFile(path);
    return SDL_ENUM_CONTINUE;
}

static void Fav_Steam(void) {
    char root[1024], dir[1100];

    if (favSteamDone) {
        return;
    }
    favSteamDone = true;
    if (Steam_Root(root, sizeof(root))) {
        SDL_snprintf(dir, sizeof(dir), "%s/userdata", root);
        SDL_EnumerateDirectory(dir, Fav_SteamUser, NULL);
    }
    Settings_Save();
}

static void Draw_Star(float cx, float cy, float r, Uint32 rgba) {
    shape_t s;
    mesh_t m;
    int i, j, k;

    rgba = Col_Fade(rgba);
    if (!(rgba & 255)) {
        return;
    }
    for (i = 0; i < 10; i++) {
        float a = (-90.0f + 36.0f * (float)i) * SDL_PI_F / 180.0f, d = i & 1 ? r * 0.42f : r;

        s.x[i] = Px_X(cx + d * SDL_cosf(a));
        s.y[i] = Px_Y(cy + d * SDL_sinf(a));
    }
    s.n = 10;
    for (i = 0; i < s.n; i++) {
        float nx, ny, px, py, len;

        j = (i + 1) % s.n;
        k = (i + s.n - 1) % s.n;
        px = s.x[j] - s.x[i];
        py = s.y[j] - s.y[i];
        len = SDL_sqrtf(px * px + py * py);
        nx = len > 0.0f ? py / len : 0.0f;
        ny = len > 0.0f ? -px / len : 0.0f;
        px = s.x[i] - s.x[k];
        py = s.y[i] - s.y[k];
        len = SDL_sqrtf(px * px + py * py);
        s.mx[i] = (nx + (len > 0.0f ? py / len : 0.0f)) * 0.5f;
        s.my[i] = (ny + (len > 0.0f ? -px / len : 0.0f)) * 0.5f;
    }
    Mesh_Fill(&m, &s, rgba);
    SDL_RenderGeometry(renderer, NULL, m.v, m.nv, m.idx, m.ni);
}

static bool Srv_Base(const listed_t* l) {
    const server_t* s = &l->s;

    if (l->locked && !srvText[0] && Fav_Find(s->addr) < 0 && hubSrvTab != SRV_REC_TAB) {
        return false;
    }
    if (hubSrvTab == SRV_FAV_TAB || hubSrvTab == SRV_REC_TAB) {
        if ((hubSrvTab == SRV_FAV_TAB ? Fav_Find(s->addr) : Rec_Find(s->addr)) < 0) {
            return false;
        }
    } else if (hubSrvTab && (hubSrvTab == 1 ? !l->club : SDL_strcasecmp(s->mode, srvModes[hubSrvTab - 2]))) {
        return false;
    }
    return !srvText[0] || SDL_strcasestr(s->name, srvText) || SDL_strcasestr(s->map, srvText) || SDL_strcasestr(Map_Title(s->map), srvText) ||
           SDL_strcasestr(s->mode, srvText) || SDL_strcasestr(l->tags, srvText) || SDL_strstr(s->addr, srvText);
}

static bool Srv_Pass(const listed_t* l) {
    const server_t* s = &l->s;

    if ((srvNoBots && l->bots > 0) || (srvNoEmpty && s->players <= 0) || (srvNoFull && ((s->max > 0 && s->players >= s->max) || l->arena == 1))) {
        return false;
    }
    return !srvPing || l->ping < 0 || l->ping <= srvPings[srvPing];
}

static bool Srv_Match(const listed_t* l) {
    return Srv_IsTyped(l->s.addr) || (Srv_Pass(l) && Srv_Base(l));
}

static bool Srv_Own(void) {
    return favOwn && hubSrvTab == SRV_FAV_TAB;
}

static int SDLCALL Srv_ByHand(const void* a, const void* b) {
    int x = Fav_Find(srvList[*(const int*)a].s.addr), y = Fav_Find(srvList[*(const int*)b].s.addr);

    return (x < 0 ? FAV_MAX : x) - (y < 0 ? FAV_MAX : y);
}

static void Srv_Rows(void) {
    int i;

    srvRowCount = 0;
    for (i = 0; i < srvCount; i++) {
        if (Srv_Match(&srvList[srvView[i]])) {
            srvRows[srvRowCount++] = srvView[i];
        }
    }
    if (Srv_Own()) {
        SDL_qsort(srvRows, (size_t)srvRowCount, sizeof(srvRows[0]), Srv_ByHand);
    }
}

static void Fav_Move(const char* addr, int step) {
    char moved[sizeof(favAddr[0])];
    int row, from = Fav_Find(addr), to;

    for (row = 0; row < srvRowCount && SDL_strcmp(srvList[srvRows[row]].s.addr, addr); row++) {
    }
    if (from < 0 || row + step < 0 || row + step >= srvRowCount) {
        return;
    }
    to = Fav_Find(srvList[srvRows[row + step]].s.addr);
    if (to < 0) {
        return;
    }
    SDL_strlcpy(moved, favAddr[from], sizeof(moved));
    if (to < from) {
        SDL_memmove(favAddr[to + 1], favAddr[to], (size_t)(from - to) * sizeof(favAddr[0]));
    } else {
        SDL_memmove(favAddr[from], favAddr[from + 1], (size_t)(to - from) * sizeof(favAddr[0]));
    }
    SDL_strlcpy(favAddr[to], moved, sizeof(favAddr[0]));
    Settings_Save();
}

static float Srv_Filters(float y) {
    const char* chips[5] = {T(TXT_SRV_NO_EMPTY), T(TXT_SRV_NO_FULL), T(TXT_SRV_NO_BOTS), NULL, T(TXT_SRV_REFRESH)};
    bool on[5] = {srvNoEmpty, srvNoFull, srvNoBots, srvPing != 0, SDL_GetAtomicInt(&serversState) == 1 || SteamW_State() == STEAMW_LOADING};
    float x, w = HUB_CW;
    char line[64];
    int i;

    if (srvPing) {
        SDL_snprintf(line, sizeof(line), T(TXT_SRV_PING_MAX), srvPings[srvPing]);
    } else {
        SDL_strlcpy(line, T(TXT_SRV_PING_ANY), sizeof(line));
    }
    chips[3] = line;
    for (i = 0; i < 5; i++) {
        w -= Caps_Width(FONT_HUB_SEASON, chips[i], 0.78f) + FIND_H * 0.9f + 8.0f;
    }
    Find_Box(y, w, srvText, T(TXT_SRV_FIND));
    x = HUB_IN + w + 8.0f;
    for (i = 0; i < 5; i++) {
        x += Hub_Chip(BTN_HUB_SUB_0 + i, x, y + FIND_H * 0.5f, FIND_H, chips[i], on[i]) + 8.0f;
    }
    return y + FIND_H + 16.0f;
}

static void Srv_Ping(float x, float mid, int ms) {
    Uint32 c = ms < 0 ? tone.ink2 : ms <= 60 ? COL_OK : ms <= 100 ? tone.gold : COL_MAL;
    int lit = ms < 0 ? 0 : ms <= 60 ? 4 : ms <= 100 ? 3 : ms <= 150 ? 2 : 1, i;
    char line[16];

    for (i = 0; i < 4; i++) {
        float h = 5.0f + 3.0f * (float)i;

        Draw_Round(x + 5.0f * (float)i, mid + 8.0f - h, 3.0f, h, 1.0f, i < lit ? c : Col_Alpha(tone.ink2, 0.3f));
    }
    x += 5.0f * 4.0f + 6.0f;
    if (ms < 0) {
        Hub_Plain(FONT_HUB_RANKNUM, x, mid, tone.ink2, "-", 0.0f);
        return;
    }
    SDL_snprintf(line, sizeof(line), "%d", ms);
    Hub_Plain(FONT_HUB_RANKNUM, x, mid, c, line, 0.0f);
    x += Plain_Width(FONT_HUB_RANKNUM, line, 0.0f) + 4.0f;
    Hub_Plain(FONT_HUB_RANKSTAT, x, mid + 1.0f, tone.ink2, "ms", 0.0f);
}

static void Srv_People(float right, float mid, const server_t* s) {
    int now = Roll_Int(s->addr, s->players, false);
    Uint32 c = now > 0 ? COL_WHITE : tone.ink2;
    char num[16], rest[16];
    float nw, rw, x;

    SDL_snprintf(num, sizeof(num), "%d", now);
    SDL_snprintf(rest, sizeof(rest), "/%d", s->max);
    nw = Plain_Width(FONT_HUB_RANKNUM, num, 0.0f);
    rw = Plain_Width(FONT_HUB_RANKSTAT, rest, 0.0f) + 2.0f;
    x = right - rw - nw;
    if (!s->max) {
        Hub_Plain(FONT_HUB_RANKNUM, right - Plain_Width(FONT_HUB_RANKNUM, "-", 0.0f), mid, tone.ink2, "-", 0.0f);
        return;
    }
    Hub_Plain(FONT_HUB_RANKNUM, x, mid - 3.0f, c, num, 0.0f);
    Hub_Plain(FONT_HUB_RANKSTAT, right - rw + 2.0f, mid - 2.0f, tone.ink2, rest, 0.0f);
    x -= 18.0f;
    Draw_Round(x + 3.0f, mid - 10.0f, 6.0f, 6.0f, 3.0f, c);
    Draw_Round(x, mid - 2.5f, 12.0f, 7.0f, 3.5f, c);
    Draw_Fill(right - 64.0f, mid + 10.0f, 64.0f, s);
}

static void Draw_Lock(float x, float mid, Uint32 ink) {
    Draw_RoundLine(x + 1.5f, mid - 6.0f, 6.0f, 9.0f, 3.0f, ink);
    Draw_Round(x, mid - 1.0f, 9.0f, 7.0f, 1.5f, ink);
}

static void Srv_OwnHead(float x, float ty, float width) {
    Uint32 ink = favOwn ? COL_WHITE : Col_Mix(tone.ink2, tone.ink, heat[BTN_SRV_OWN] * 0.7f);
    float w = Draw_CapsFit(FONT_HUB_MONO, x, ty + 10.0f, ink, T(TXT_SRV_OWN), 1.6f, width);

    Hub_Set(BTN_SRV_OWN, x - 6.0f, ty + 2.0f, w + 12.0f, 26.0f);
}

static void Srv_Head(int sort, float x, float ty, const char* text) {
    int index = BTN_SRV_SORT_0 + sort;
    bool on = sortBy[SORT_SERVERS].col == sort && !Srv_Own(), right = sort == 1;
    float w = Caps_Width(FONT_HUB_MONO, text, 1.6f), ax = right ? x - SORT_ICON - 6.0f : x + w + 6.0f, hot = heat[index];
    Uint32 ink = on ? COL_WHITE : Col_Mix(tone.ink2, tone.ink, hot * 0.7f);

    Draw_Caps(FONT_HUB_MONO, x, ty + 10.0f, ink, text, 1.6f);
    if (on) {
        Sort_Mark(ax, ty + 10.0f, Sort_Rises(SORT_SERVERS, sort) != sortBy[SORT_SERVERS].flip, ink);
    } else if (hot > 0.0f) {
        Sort_Mark(ax, ty + 10.0f, Sort_Rises(SORT_SERVERS, sort), Col_Alpha(tone.ink2, hot * 0.8f));
    }
    Hub_Set(index, SDL_min(x, ax) - 6.0f, ty + 2.0f, w + SORT_ICON + 18.0f, 26.0f);
}

static bool Srv_NeedVersion(char* out, size_t size) {
    int i;

    out[0] = '\0';
    if (!SDL_strcmp(installedVersion, "0")) {
        return false;
    }
    for (i = 0; i < srvCount; i++) {
        const listed_t* l = &srvList[i];

        if (l->need[0] && Srv_Club(l->s.addr) >= 0 && Version_Compare(installedVersion, l->need) < 0 &&
            (!out[0] || Version_Compare(l->need, out) > 0)) {
            SDL_strlcpy(out, l->need, size);
        }
    }
    return out[0] != '\0';
}

static float Srv_Arrow(int row, int way, float x, float ry, float high) {
    int next = row + way;

    if (next < 0 || next >= srvRowCount || Fav_Find(srvList[srvRows[next]].s.addr) < 0) {
        return -1.0f;
    }
    return Hub_Hit(way < 0 ? HIT_SERVER_UP : HIT_SERVER_DOWN, row, srvList[srvRows[row]].s.addr, x, ry, 26.0f, high);
}

static void Draw_Arrow(float x, float mid, bool down, float lit) {
    Uint32 ink = lit < 0.0f ? Col_Alpha(tone.ink2, 0.3f) : Col_Mix(tone.ink2, tone.ink, lit);

    Draw_Spin(&iconMore, x + 13.0f - MORE_ICON * 0.5f, mid - MORE_ICON * 0.5f, down ? 180.0f : 0.0f, ink);
}

static float Hub_ServersView(float y) {
    static const char* tabs[SRV_TABS];
    char line[96], need[24], outdated[256];
    float x = HUB_IN, w = HUB_CW, bw = Caps_Width(FONT_BOXBTN, T(TXT_JOIN), TRACK_BUTTON) + 32.0f, high = Row_Size();
    float tw = rowsTight ? 48.0f : 64.0f, th = rowsTight ? 28.0f : 38.0f, name = x + 10.0f + tw + 14.0f;
    float end = x + w - 38.0f - (Srv_Own() ? 52.0f : 0.0f), ping = end - 84.0f - 24.0f - 70.0f, bx = ping - 16.0f - bw;
    float meta = name + (ping - 16.0f - name) * 0.56f;
    float ty, body;
    int i, hidden = 0, state = SteamW_State();
    bool steam = SteamF_State() == STEAMF_UP, club = Club_On();

    if (!club && hubSrvTab == 1) {
        hubSrvTab = 0;
    }
    tabs[0] = T(TXT_HUB_ALL);
    tabs[1] = club ? T(TXT_WORLD_QC) : tabs[0];
    for (i = 0; i < SRV_MODES; i++) {
        tabs[i + 2] = srvModes[i];
    }
    tabs[SRV_FAV_TAB] = T(TXT_SRV_FAVS);
    tabs[SRV_REC_TAB] = T(TXT_SRV_RECENT);
    Fav_Steam();
    Hub_Chips(BTN_HUB_MODE_0, SRV_MODES + 3 + club, club ? tabs : tabs + 1, club || !hubSrvTab ? hubSrvTab : hubSrvTab - 1, HUB_IN, y + 10.0f);
    y = Srv_Filters(y + 20.0f + 24.0f);
    World_Want(60000);
    Srv_Build();
    Ping_Want(60000);
    Srv_Rows();
    srvShownCount = 0;
    for (i = 0; i < srvCount; i++) {
        hidden += !Srv_Match(&srvList[i]) && Srv_Base(&srvList[i]);
    }
    if (hidden) {
        SDL_snprintf(line, sizeof(line), T(TXT_SRV_HIDDEN), hidden);
    }
    if (Srv_NeedVersion(need, sizeof(need))) {
        SDL_snprintf(outdated, sizeof(outdated), T(TXT_SRV_OUTDATED), Version_Shown(installedVersion), Version_Shown(need));
        body = Hub_Empty(0.0f, 0.0f, w, outdated, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(HUB_IN, y + 8.0f, HUB_CW, outdated, true);
        y += HUB_PAD * 2.0f + body + 16.0f;
    }
    if (!srvRowCount) {
        bool busy = (steam && state != STEAMW_DONE && state != STEAMW_FAILED) || (!serversLoaded && !serversFailed);
        bool bare = hubSrvTab == SRV_FAV_TAB && !favCount && !srvText[0];
        const char* note = hidden ? line : T(bare ? TXT_SRV_ADD : srvCount ? TXT_SRV_NO_MATCH : busy ? TXT_WORLD_LOADING : TXT_WORLD_EMPTY);

        body = Hub_Empty(0.0f, 0.0f, w, note, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(HUB_IN, y + 8.0f, HUB_CW, note, true);
        y += HUB_PAD * 2.0f + body;
    } else {
        ty = Hub_Card(y, HUB_PAD * 2.0f + 28.0f + (float)srvRowCount * high, NULL, NULL);
        if (hubSrvTab == SRV_FAV_TAB) {
            Srv_OwnHead(x + 10.0f, ty, name - x - 18.0f);
        }
        Srv_Head(3, name, ty, T(TXT_COL_SERVER));
        Srv_Head(2, meta, ty, T(TXT_COL_MODE));
        Srv_Head(0, ping, ty, T(TXT_COL_PING));
        Srv_Head(1, end - Caps_Width(FONT_HUB_MONO, T(TXT_COL_PLAYERS), 1.6f), ty, T(TXT_COL_PLAYERS));
        for (i = 0; i < srvRowCount; i++) {
            const listed_t* l = &srvList[srvRows[i]];
            const server_t* s = &l->s;
            char head[sizeof(s->name)];
            const char *fit, *big;
            float ry = ty + 28.0f + high * (float)i, mid = ry + high * 0.5f, hot, join, room, at, star, past, up = -1.0f, down = -1.0f;
            bool fav = Fav_Find(s->addr) >= 0;

            if (!Hub_Visible(ry, high)) {
                continue;
            }
            if (srvShownCount < (int)SDL_arraysize(srvShown)) {
                srvShown[srvShownCount++] = srvRows[i];
            }
            hot = Hub_Hit(HIT_SERVER, i, s->addr, x, ry, bx - 7.0f - x, high);
            hot = SDL_max(hot, Hub_Hit(HIT_SERVER, i, s->addr, bx + bw + 7.0f, ry, end + 6.0f - bx - bw - 7.0f, high));
            star = Hub_Hit(HIT_SERVER_FAV, i, s->addr, x + w - 32.0f, ry, 32.0f, high);
            hot = SDL_max(hot, star);
            join = Hub_Hit(HIT_SERVER_JOIN, i, s->addr, bx, mid - 15.0f, bw, 30.0f);
            hot = SDL_max(hot, join);
            if (Srv_Own() && fav) {
                up = Srv_Arrow(i, -1, end + 6.0f, ry, high);
                down = Srv_Arrow(i, 1, end + 32.0f, ry, high);
                hot = SDL_max(hot, SDL_max(up, down));
            }
            Map_Row(s->map, x, ry, w, high, hot);
            if (Srv_Own() && fav) {
                Draw_Arrow(end + 6.0f, mid, false, up);
                Draw_Arrow(end + 32.0f, mid, true, down);
            }
            if (hot > 0.0f) {
                Draw_Round(bx, mid - 15.0f, bw, 30.0f, PILL, Col_Alpha(Col_Mix(tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f), join), hot));
                Hub_CapsCenter(FONT_BOXBTN, bx + bw * 0.5f, mid, Col_Alpha(Col_Mix(tone.ink2, tone.ink, join), hot), T(TXT_JOIN), TRACK_BUTTON);
            }
            Draw_Thumb(s->map, x + 10.0f, mid - th * 0.5f, tw, th);
            room = meta - name - 14.0f - (l->club ? SEAL_ICON + 6.0f : 0.0f) - (l->locked ? 16.0f : 0.0f);
            big = Front_Name(s->name, head, sizeof(head));
            if (rowsTight) {
                head[0] = '\0';
            }
            at = head[0] ? mid - 8.5f : mid;
            fit = Text_Fit(FONT_SV_LIST, big, room);
            Draw_Text(FONT_SV_LIST, name, Text_Mid(FONT_SV_LIST, at), tone.ink, fit, -1);
            past = name + Text_Width(FONT_SV_LIST, fit, -1) + 6.0f;
            if (l->club) {
                Draw_Seal(past, at, SEAL_ICON);
                past += SEAL_ICON + 6.0f;
            }
            if (l->locked) {
                Draw_Lock(past, at, tone.ink2);
            }
            if (head[0]) {
                Hub_Fit(FONT_HUB_RANKSTAT, name, mid + 10.0f, Col_Mix(tone.ink2, tone.ink, 0.6f), head, meta - name - 14.0f);
            }
            if (l->loose && !s->max) {
                SDL_strlcpy(line, T(Ping_Find(Ping_Key(s->addr), pingKnownCount) ? TXT_SRV_SILENT : TXT_HUB_LOADING), sizeof(line));
            } else {
                Srv_Where(s, line, sizeof(line));
                if (l->arena == 1) {
                    SDL_strlcat(line, " - ", sizeof(line));
                    SDL_strlcat(line, T(TXT_SRV_ARENA_FULL), sizeof(line));
                }
            }
            Draw_CapsFit(FONT_HUB_MONO, meta, mid, tone.ink2, line, 1.6f, (hot > 0.0f ? bx - 10.0f : ping - 16.0f) - meta);
            Srv_Ping(ping, mid, l->ping);
            Srv_People(end, mid, s);
            Draw_Star(x + w - 18.0f, mid, 7.0f, fav ? tone.ink : Col_Alpha(tone.ink2, 0.35f + 0.5f * star));
        }
        y = ty + 28.0f + (float)srvRowCount * high + HUB_PAD;
        if (hidden) {
            SDL_snprintf(line, sizeof(line), T(TXT_SRV_HIDDEN), hidden);
            y = Hub_Note(y + 16.0f, line);
        }
    }
    if (hubSrvTab == SRV_FAV_TAB && (favCount || srvText[0])) {
        y = Hub_Note(y + 16.0f, T(TXT_SRV_ADD));
    }
    if (!steam) {
        y = Hub_Note(y + 16.0f, T(TXT_WORLD_STEAM));
    }
    return y;
}

static void Hub_ManName(const hubMan_t* man, float x, float mid, float width) {
    float nx = Hub_Badges(man->steamId, man->raw, man->avatar, man->country, man->clan, man->clanPic, man->clanTag, x, mid);

    Draw_NameFit(FONT_HUB_MANNAME, nx, mid, tone.ink, man->raw, 0.65f, x + width - nx);
}
