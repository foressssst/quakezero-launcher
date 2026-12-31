static void Check_Settle(void) {
    bool done = SDL_GetAtomicInt(&checkState) == CHECK_DONE;

    if (done && latestShown[0] && !SDL_strcmp(installedVersion, latestVersion) && SDL_strcmp(installedShown, latestShown)) {
        SDL_strlcpy(installedShown, latestShown, sizeof(installedShown));
        Settings_Save();
    }
}

static float Scale_Pick(void) {
    SDL_DisplayID display = SDL_GetPrimaryDisplay();
    float scale = SDL_GetDisplayContentScale(display);
    SDL_Rect bounds;

    if (scale < 1.0f) {
        scale = 1.0f;
    }
    if (SDL_GetDisplayUsableBounds(display, &bounds)) {
        float room = SDL_min((float)bounds.w / UI_W, (float)bounds.h / UI_H);
        float grow = SDL_min((float)bounds.w * UI_FILL_W / UI_W, (float)bounds.h * UI_FILL_H / UI_H);

        scale = SDL_clamp(grow, scale, scale * UI_GROW);
        if (scale > room) {
            scale = room;
        }
    }
    return SDL_floorf(scale * UI_W / UI_STEP) * UI_STEP / UI_W;
}

static int Launcher_Fail(const char* why) {
#ifdef LAUNCHER_SHOT
    SDL_Log("launcher: %s", why);
#else
    if (gameFound) {
        Settings_Load();
        if (Game_Start()) {
            SDL_Quit();
            return 0;
        }
    }
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Quake Zero", why, window);
#endif
    if (renderer) {
        SDL_DestroyRenderer(renderer);
    }
    if (window) {
        SDL_DestroyWindow(window);
    }
    SDL_Quit();
    return 1;
}

#ifdef LAUNCHER_SHOT
static Uint64 probeChange, probeFrame, probeIdle, probeDraw;
static int probeLeft = -1;
static Uint64 tourAt, tourPoll, tourWork;
static int tourStep = -1, tourFrames, tourSlow;
static double tourMost, tourMostPoll, tourMostDraw;

static bool Tour_Tick(void) {
    static const int stops[] = {BTN_NAV_0 + 1, BTN_NAV_0 + 2, BTN_NAV_0 + 4, BTN_NAV_0 + 3, BTN_NAV_0 + 6, BTN_ME, BTN_NAV_0 + 5, BTN_NAV_0, BTN_NAV_0 + 2, BTN_NAV_0 + 1};
    static const char* const names[] = {"arranque", "servidores", "ranking", "demos", "clanes", "comandos", "perfil", "partidas", "inicio", "ranking otra vez", "servidores otra vez"};
    Uint64 t = SDL_GetTicks();

    if (tourStep < 0) {
        return true;
    }
    if (!tourAt) {
        tourAt = t;
    }
    if (t - tourAt < (tourStep ? 1700u : 5000u)) {
        return true;
    }
    SDL_Log("recorrido: %-20s cuadros %3d, sobre 12 ms %2d, peor %6.1f ms (datos %6.1f, dibujo %6.1f)", names[tourStep], tourFrames, tourSlow, tourMost, tourMostPoll, tourMostDraw);
    tourFrames = tourSlow = 0;
    tourMost = tourMostPoll = tourMostDraw = 0.0;
    if (tourStep >= (int)SDL_arraysize(stops)) {
        return false;
    }
    tourWork = SDL_GetTicksNS();
    Button_Press(stops[tourStep++]);
    tourMostPoll = (double)(SDL_GetTicksNS() - tourWork) / 1e6;
    tourMost = tourMostPoll;
    tourAt = t;
    return true;
}

static void Tour_Frame(Uint64 polled, Uint64 drawn) {
    double poll = (double)polled / 1e6, draw = (double)drawn / 1e6;

    if (tourStep < 0) {
        return;
    }
    tourFrames++;
    tourSlow += poll + draw > 12.0;
    tourMost = SDL_max(tourMost, poll + draw);
    tourMostPoll = SDL_max(tourMostPoll, poll);
    tourMostDraw = SDL_max(tourMostDraw, draw);
}

static bool Probe_Tick(void) {
    Uint64 t = SDL_GetTicksNS();
    int to = setup.step == STEP_SETTINGS ? STEP_DEMOS : STEP_SETTINGS;

    if (probeLeft < 0 || setup.step == STEP_NONE || SDL_GetAtomicInt(&jobRun) == RUN_BUSY) {
        return true;
    }
    if (!probeIdle) {
        probeIdle = t;
    }
    if (t - probeIdle < 1500000000u) {
        return true;
    }
    if (!probeLeft) {
        return false;
    }
    probeLeft--;
    probeIdle = probeChange = t;
    SDL_Log("probe: paso %d -> %d (%s)", setup.step, to, SDL_GetRendererName(renderer));
    Setup_Enter(to);
    return true;
}

static void Probe_Frame(void) {
    Uint64 t = SDL_GetTicksNS();

    if (probeChange && t - probeChange < 650000000u) {
        SDL_Log("probe: %6.1f ms, cuadro %5.1f ms, dibujo %5.2f ms, avance %.3f, corrimiento %5.1f", (double)(t - probeChange) / 1e6,
                (double)(t - probeFrame) / 1e6, (double)probeDraw / 1e6, (double)stepHeat,
                (double)((float)stepDir * 100.0f * (1.0f - Step_Ease())));
    }
    probeFrame = t;
}
#endif

static int hubShotTab = -1;
static bool hubShotDone;
static float hubShotY = -1.0f;

#ifdef LAUNCHER_SHOT
static void Shot_Download(void) {
    const char* option = SDL_getenv("LAUNCHER_AVISO");

    if (option && !SDL_strcmp(option, "descarga")) {
        jobKind = JOB_UPDATE;
        SDL_SetAtomicInt(&jobTotal, 100);
        SDL_SetAtomicInt(&jobKb, 37);
        SDL_SetAtomicInt(&jobPhase, PHASE_DOWNLOAD);
        SDL_SetAtomicInt(&jobRun, RUN_BUSY);
    }
}

static void Shot_Install(void) {
    static const char* const steps[] = {"descarga", "red", "ocupado", "hallado", "perdido", "malo", "ajustes", "copia", "vacio", "demos", "compartir", "opciones"};
    static const int to[] = {STEP_NONE, STEP_NONE, STEP_NONE, STEP_FILES, STEP_FILES, STEP_FILES, STEP_SETTINGS, STEP_SETTINGS, STEP_SETTINGS, STEP_DEMOS, STEP_DEMOS, STEP_PREFS};
    const char* option = SDL_getenv("LAUNCHER_PASO");
    int i;

    for (i = 0; option && i < (int)SDL_arraysize(steps); i++) {
        if (SDL_strcmp(option, steps[i])) {
            continue;
        }
        install.active = to[i] == STEP_NONE;
        install.fail = i == 1 ? FAIL_NET : i == 2 ? FAIL_BUSY : FAIL_NONE;
        setup.step = stepFrom = to[i];
        setup.found = i == 3;
        setup.wrongFile = i == 5;
        setup.canLink = true;
        setup.share = i == 10;
        setup.want[KIND_CONFIG] = setup.want[KIND_HUD] = true;
        setup.count[KIND_CONFIG] = i == 8 ? 0 : 2;
        setup.count[KIND_HUD] = i == 8 ? 0 : 3;
        setup.count[KIND_DEMOS] = 128;
        setup.bytes[KIND_DEMOS] = 734003200;
        SDL_strlcpy(setup.user, "76561190000000000", sizeof(setup.user));
        SDL_strlcpy(setup.pak, PAK_EXAMPLE "/pak00.pk3", sizeof(setup.pak));
        if (i == 0 || i == 7) {
            jobKind = i ? JOB_SETTINGS : JOB_INSTALL;
            SDL_SetAtomicInt(&jobTotal, 100);
            SDL_SetAtomicInt(&jobKb, 42);
            SDL_SetAtomicInt(&jobPhase, PHASE_DOWNLOAD);
            SDL_SetAtomicInt(&jobRun, RUN_BUSY);
        }
    }
}

static server_t boxOut;

static void Shot_Clicks(void) {
    const char* list = SDL_getenv("LAUNCHER_CLIC");
    float x = 0.0f, y = 0.0f;

    while (list && *list) {
        int hit = -1;
        char word[64];

        hubHeat = hubOpen ? 1.0f : 0.0f;
        moreHeat = moreOpen ? 1.0f : 0.0f;
        optsHeat = optsOpen ? 1.0f : 0.0f;
        langHeat = langOpen ? 1.0f : 0.0f;
        findHeat = findOpen ? 1.0f : 0.0f;
        frPickHeat = frPick ? 1.0f : 0.0f;
        boxHeat = boxOpen ? 1.0f : 0.0f;
        Draw_Frame();
        if (SDL_sscanf(list, "t:%63[^;]", word) == 1) {
            findOpen ? Find_Type(word) : (void)0;
        } else if (SDL_sscanf(list, "k:%63[^;]", word) == 1) {
            Key_Press(SDL_GetKeyFromName(word));
        } else if (SDL_sscanf(list, "%f,%f", &x, &y) == 2) {
            hit = Button_At(x, y);
            Button_Press(hit);
        }
        Friends_Poll();
        SDL_Log("clic %.0f,%.0f: boton %d, hub %d, vista %d, mas %d, cuadro %d, ficha %d, amigos %d, ajustes %d, idiomas %d, buscar %d, elegido %d, lengueta %d", x, y, hit, (int)hubOpen, (int)Hub_View(), (int)moreOpen,
                (int)boxOpen, frPick ? (int)(frPick % 100) + 1 : 0, (int)frWide, (int)optsOpen, (int)langOpen, (int)findOpen, findPick, findTab);
        list = SDL_strchr(list, ';');
        list = list ? list + 1 : NULL;
    }
}
#endif

static bool Shot_Late(void) {
    const char* wait = SDL_getenv("LAUNCHER_ESPERA");

    return !wait || SDL_GetTicks() > (Uint64)SDL_atoi(wait) * 1000;
}

static void Hub_Shot_Open(void) {
    const char* id = SDL_getenv("LAUNCHER_HUB_ID");
    const char* option;
    const char* who = id && id[0] && SDL_strcmp(id, "yo") && Steam_IdValid(id) ? id : meProfile.steamId;

    hubShotDone = true;
    Hub_Open(hubShotTab, Steam_IdValid(who) ? who : NULL);
    option = SDL_getenv("LAUNCHER_HUB");
    if (option && !SDL_strcmp(option, "partida") && id && id[0]) {
        hubFrom = HUB_MATCHES;
        Hub_Match(id);
    }
    if (option && !SDL_strncmp(option, "demos_", 6)) {
        hubDemoLocal = false;
        Hub_Demos(!SDL_strcmp(option, "demos_mias") && Steam_IdValid(who) ? who : "");
    }
    if (option && !SDL_strcmp(option, "clan") && id && id[0]) {
        SDL_strlcpy(hubClanSlug, id, sizeof(hubClanSlug));
    }
    if (option && !SDL_strcmp(option, "servidores") && id) {
        SDL_strlcpy(srvText, id, sizeof(srvText));
    }
    if (option && !SDL_strcmp(option, "comandos") && id) {
        SDL_strlcpy(cmdText, id, sizeof(cmdText));
    }
    option = SDL_getenv("LAUNCHER_HUB_MODE");
    if (option && option[0]) {
        cmdGroup = SDL_clamp(SDL_atoi(option), 0, CMD_GROUPS - 1);
        hubMode = SDL_clamp(SDL_atoi(option), 0, HUB_MODES - 1);
        hubRankMode = SDL_clamp(SDL_atoi(option), 0, HUB_RANK_MODES - 1);
        hubGamesMode = SDL_clamp(SDL_atoi(option), 0, HUB_MODES);
        hubClansMode = SDL_clamp(SDL_atoi(option), 0, HUB_RANK_MODES - 1);
        hubClanMode = SDL_clamp(SDL_atoi(option), 0, 4);
    }
    option = SDL_getenv("LAUNCHER_HUB_SEASON");
    if (option && option[0]) {
        hubSeason = SDL_clamp(SDL_atoi(option), 0, HUB_SEASONS - 1);
    }
    option = SDL_getenv("LAUNCHER_HUB_SUB");
    if (option && option[0]) {
        hubSub = SDL_clamp(SDL_atoi(option), 0, 3);
    }
    option = SDL_getenv("LAUNCHER_HUB_SRV");
    if (option && option[0]) {
        hubSrvTab = SDL_clamp(SDL_atoi(option), 0, SRV_TABS - 1);
    }
    option = SDL_getenv("LAUNCHER_HUB_PAGE");
    if (option && option[0]) {
        hubPage = hubRankPage = SDL_max(1, SDL_atoi(option));
    }
    option = SDL_getenv("LAUNCHER_HUB_Y");
    if (option && option[0]) {
        hubShotY = (float)SDL_atof(option);
    }
}

int main(int argc, char** argv) {
    const char* shot = NULL;
    bool running = true, moving = false, inside = false, shown = false, failed = false, idle = false;
    int lastState = CHECK_RUNNING, forced = -1, press = -1, autoSteps = 0;
    Uint64 last, now;
    char stale[1100], failure[256];

    if (argc == 2 && !SDL_strcmp(argv[1], VULKAN_CHECK)) {
#ifdef _WIN32
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
        return Vulkan_Check();
    }
    if (argc == 4 && !SDL_strcmp(argv[1], STEAMF_INVITE)) {
        return SteamF_InviteOnce(argv[2], argv[3]);
    }
#ifdef _WIN32
    if (argc >= 5 && !SDL_strcmp(argv[1], "--move")) {
        return Folder_Helper(argv);
    }
#endif
    Texts_Load();

#ifdef LAUNCHER_SHOT
    const char* option;
    bool autoUpdate = false, autoRepair = false;

    if (argc > 1) {
        shot = argv[1];
    }
    gameArgs = argv + 2;
    gameArgCount = argc > 2 ? argc - 2 : 0;
    option = SDL_getenv("LAUNCHER_HOT");
    if (option && option[0]) {
        forced = atoi(option);
    }
    option = SDL_getenv("LAUNCHER_TAB");
    optsOpen = option && option[0] == '4';
    langOpen = option && option[0] == '9';
    moreOpen = option && option[0] == 'm';
    option = SDL_getenv("LAUNCHER_BUSCAR");
    if (option) {
        const char* tab = SDL_getenv("LAUNCHER_BUSCAR_TAB");

        findOpen = true;
        findTab = tab ? SDL_clamp(SDL_atoi(tab), 0, SEEK_TABS - 1) : SEEK_ALL;
        SDL_strlcpy(findText, option, sizeof(findText));
    }
    hubShotTab = option && (option[0] == '5' || option[0] == '6' || option[0] == '8') ? HUB_SERVERS : -1;
    hubShotY = option && option[0] == '6' ? 10000.0f : -1.0f;
    boxWant = option && (option[0] == '7' || option[0] == '8') ? 1 : 0;
    option = SDL_getenv("LAUNCHER_HUB");
    if (option && option[0]) {
        hubShotTab = !SDL_strcmp(option, "partidas") || !SDL_strcmp(option, "partida") ? HUB_MATCHES
                     : !SDL_strcmp(option, "ranking")                                    ? HUB_RANKING
                     : !SDL_strcmp(option, "servidores")                                 ? HUB_SERVERS
                     : !SDL_strncmp(option, "demos", 5)                                  ? HUB_DEMOS
                     : !SDL_strncmp(option, "clan", 4)                                   ? HUB_CLANS
                     : !SDL_strcmp(option, "comandos")                                   ? HUB_COMMANDS
                     : !SDL_strcmp(option, "novedades")                                  ? HUB_NEWS
                                                                                         : HUB_PROFILE;
    }
    option = SDL_getenv("LAUNCHER_BETA");
    if (option && option[0]) {
        Beta_Open();
        Beta_Type(option);
        if (SDL_getenv("LAUNCHER_CANJE") || SDL_getenv("LAUNCHER_ENVIAR")) {
            Beta_Send();
        }
    }
    option = SDL_getenv("LAUNCHER_REPORTE");
    if (option && option[0]) {
        const char* sample = SDL_getenv("LAUNCHER_REPORTE_TEXTO");
        const char* image = SDL_getenv("LAUNCHER_REPORTE_IMG");

        Report_Open();
        if (sample) {
            Report_Type(sample);
        }
        if (image) {
            Report_AddImage(image);
        }
        reportHasCrash = reportChecks[REPORT_CRASH] = option[0] == 'c' || option[0] == 'v';
        reportFocus = option[0] == 'n';
        reportShown = option[0] == 'e' ? REPORT_NET : REPORT_IDLE;
        if (option[0] == 'v') {
            reportPreview = true;
            Report_ViewMake();
        }
        if (SDL_getenv("LAUNCHER_REPORTE_DUMP")) {
            char kind[1200];

            Report_Free(&reportBody);
            if (Report_Build(&reportBody, NULL)) {
                SDL_SaveFile(SDL_getenv("LAUNCHER_REPORTE_DUMP"), reportBody.data, reportBody.len);
                SDL_snprintf(kind, sizeof(kind), "%s.tipo", SDL_getenv("LAUNCHER_REPORTE_DUMP"));
                SDL_SaveFile(kind, reportType, SDL_strlen(reportType));
            }
            Report_Free(&reportBody);
        }
    }
    option = SDL_getenv("LAUNCHER_TOAST");
    if (option && option[0]) {
        Toast(option);
        Toast(T(TXT_TOAST_DEMO_OK));
    }
    option = SDL_getenv("LAUNCHER_STEPS");
    autoSteps = option ? atoi(option) : 0;
    option = SDL_getenv("LAUNCHER_PRESS");
    if (option && option[0]) {
        press = atoi(option);
    }
    option = SDL_getenv("LAUNCHER_BOX");
    if (boxWant && option && option[0]) {
        boxWant = 1 + atoi(option);
    }
    option = SDL_getenv("LAUNCHER_PROBE");
    if (option && option[0]) {
        probeLeft = atoi(option);
    }
    option = SDL_getenv("LAUNCHER_RECORRIDO");
    if (option && option[0]) {
        tourStep = 0;
    }
#else
    gameArgs = argv + 1;
    gameArgCount = argc > 1 ? argc - 1 : 0;
#endif
    if (gameArgCount >= 1 && !SDL_strcmp(gameArgs[0], "--wait")) {
        waitLock = true;
        gameArgs++;
        gameArgCount--;
    }
    if (gameArgCount >= 1 && !SDL_strcmp(gameArgs[0], "--moved")) {
        movedNow = true;
        gameArgs++;
        gameArgCount--;
    }
    if (gameArgCount >= 1 && !SDL_strcmp(gameArgs[0], "--startup")) {
        startMinimized = true;
        gameArgs++;
        gameArgCount--;
    }
    if (gameArgCount >= 2 && !SDL_strcmp(gameArgs[0], "--renderer")) {
        rendererHint = !SDL_strcmp(gameArgs[1], "vulkan") ? 1 : 0;
        gameArgs += 2;
        gameArgCount -= 2;
    }
#ifndef _WIN32
    SDL_SetAppMetadata("Quake Zero Launcher", PRODUCT_VERSION, "quakezero");
#endif
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_strlcpy(failure, SDL_GetError(), sizeof(failure));
        failed = true;
    }
    basePath = SDL_GetBasePath();
    if (!basePath) {
        basePath = "";
    }
    SDL_snprintf(selfPath, sizeof(selfPath), "%s" SELF_NAME, basePath);
#ifdef _WIN32
    {
        wchar_t wide[1024];

        if (GetModuleFileNameW(NULL, wide, 1024)) {
            WideCharToMultiByte(CP_UTF8, 0, wide, -1, selfPath, sizeof(selfPath), NULL, NULL);
        }
    }
#elif defined(__APPLE__)
    {
        char raw[1024], real[PATH_MAX];
        uint32_t size = sizeof(raw);
        const char* app;
        char* slash;

        if (_NSGetExecutablePath(raw, &size) == 0 && realpath(raw, real)) {
            SDL_strlcpy(selfPath, real, sizeof(selfPath));
        }
        app = strstr(selfPath, ".app/Contents/MacOS/");
        if (app) {
            SDL_strlcpy(selfApp, selfPath, (size_t)(app - selfPath) + 5);
            SDL_strlcpy(appRoot, selfApp, sizeof(appRoot));
            slash = strrchr(appRoot, '/');
            if (slash) {
                slash[1] = '\0';
                basePath = appRoot;
            }
        }
    }
    Curl_Load();
#else
    {
        char real[1024];
        ssize_t n = readlink("/proc/self/exe", real, sizeof(real) - 1);

        if (n > 0) {
            real[n] = '\0';
            SDL_strlcpy(selfPath, real, sizeof(selfPath));
        }
    }
    Curl_Load();
#endif
    SDL_snprintf(stale, sizeof(stale), "%s" SELF_NAME ".old", basePath);
    SDL_RemovePath(stale);
    Play_FromArgs();
    Open_FromArgs();
#ifndef LAUNCHER_SHOT
    if (!Instance_Take()) {
        if (openDemo[0] || playAsked) {
            Open_Forward();
        }
        SDL_Quit();
        return 0;
    }
    SDL_snprintf(stale, sizeof(stale), "%s" OPEN_FILE, basePath);
    SDL_RemovePath(stale);
#endif
    {
        char target[1100];

        if (!movedNow && gameArgCount == 0 && !openDemo[0] && !playAsked && Folder_Want(target, sizeof(target)) && !Game_Running() && Folder_Move(target)) {
            SDL_Quit();
            return 0;
        }
        if (Self_Handoff()) {
            SDL_Quit();
            return 0;
        }
    }
#ifdef _WIN32
    {
        wchar_t helper[MAX_PATH + 32];

        if (GetTempPathW(MAX_PATH, helper)) {
            wcscat(helper, L"quakezero-move.exe");
            DeleteFileW(helper);
        }
    }
#endif
    Layout_Tidy(basePath);
    SDL_snprintf(stale, sizeof(stale), "%s" BASE_LEGACY, basePath);
    if (SDL_GetPathInfo(stale, NULL) && !Game_Running()) {
        Base_Move(basePath);
    }
    gameFound = Game_Has(basePath, GAME_NAME);
    vulkanFound = Game_Has(basePath, VULKAN_NAME);
    if (failed) {
        return Launcher_Fail(failure);
    }
    if (!gameFound) {
        Install_Init();
    }
    uiScale = Scale_Pick();
#ifdef LAUNCHER_SHOT
    option = SDL_getenv("LAUNCHER_SCALE");
    if (option && option[0]) {
        uiScale = (float)atof(option);
    }
#endif
    window = SDL_CreateWindow("Quake Zero Launcher", (int)(UI_W * uiScale + 0.5f), (int)(UI_H * uiScale + 0.5f),
                              SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN | (startMinimized ? SDL_WINDOW_MINIMIZED : 0));
    renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
    if (!renderer) {
        SDL_strlcpy(failure, SDL_GetError(), sizeof(failure));
        return Launcher_Fail(failure);
    }
    SDL_SetRenderVSync(renderer, 1);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetWindowHitTest(window, Window_HitTest, NULL);
#ifdef _WIN32
    Window_Round();
#endif
    cursorArrow = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
    cursorHand = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
    SteamF_Init(selfPath);

    Fonts_Load();
    Hub_FontsStart();
    Image_FromPng(&logo, launcherLogo, launcherLogoSize, LOGO);
    Image_FromPng(&iconSteam, launcherSteam, launcherSteamSize, STEAM_ICON);
    Image_FromPng(&iconDiscord, launcherDiscord, launcherDiscordSize, DISCORD_ICON);
    Image_FromPng(&iconSeal, launcherSeal, launcherSealSize, SEAL_ICON);
    Icons_Load();
    Lang_Flags();
    Image_LoadHero();
    Image_FromPng(&hat, launcherHat, sizeof(launcherHat), LOGO * HAT_SIZE);
    Settings_Load();
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_SORT")) {
        Sort_Load(SDL_getenv("LAUNCHER_SORT"));
    }
#endif
    Crash_Check();
    if (gameFound && !install.active) {
        Links_Rename(movedNow);
    }
    startupOn = Autostart_On();
    demosOn = Demos_On();
#ifdef LAUNCHER_SHOT
    option = SDL_getenv("LAUNCHER_UPDATE");
    autoUpdate = option && option[0] == '1';
    autoRepair = option && option[0] == '2';
    option = SDL_getenv("LAUNCHER_VULKAN");
    if (option && option[0]) {
        SDL_SetAtomicInt(&vulkanState, option[0] == '1' ? VULKAN_USABLE : VULKAN_MISSING);
    }
    option = SDL_getenv("LAUNCHER_AMIGOS");
    if (option && option[0]) {
        Friends_Sample(option);
    }
    option = SDL_getenv("LAUNCHER_AMIGOS_ABIERTO");
    if (option && option[0]) {
        frWide = option[0] == '1';
    }
    option = SDL_getenv("LAUNCHER_AVISO");
    if (option && !SDL_strcmp(option, "cierre")) {
        crashAt = 1;
    } else if (option && !SDL_strcmp(option, "carpeta")) {
        install.fail = FAIL_NONE + 1;
    }
    option = SDL_getenv("LAUNCHER_STEAMF");
    if (option && option[0]) {
        frForce = true;
        frProbeUntil = SDL_GetTicks() + (Uint64)SDL_atoi(option) * 1000;
    }
    option = SDL_getenv("LAUNCHER_MUNDO");
    if (option && !SDL_strcmp(option, "real")) {
        frForce = true;
    }
    option = SDL_getenv("LAUNCHER_FUERA");
    if (option && option[0]) {
        frForce = true;
        SDL_zero(boxOut);
        SDL_strlcpy(boxOut.addr, option, sizeof(boxOut.addr));
        SDL_strlcpy(boxOut.name, "Servidor de prueba", sizeof(boxOut.name));
        SDL_strlcpy(boxOut.map, "campgrounds", sizeof(boxOut.map));
        SDL_strlcpy(boxOut.mode, "ca", sizeof(boxOut.mode));
        boxOut.players = boxOut.max = 16;
        boxWant = 1;
    }
#endif
    if (vulkanFound && SDL_GetAtomicInt(&vulkanState) == VULKAN_PROBING) {
        SDL_DetachThread(SDL_CreateThread(Vulkan_Thread, "vulkan", NULL));
    }
    setup.want[KIND_CONFIG] = setup.want[KIND_HUD] = true;
    if (gameFound) {
        char pak[1024];

        SDL_snprintf(pak, sizeof(pak), "%s" PAK_GAME, basePath);
        setup.step = Pak_Valid(pak) ? setupSaved : STEP_FILES;
        prefShortcut = true;
        prefDemos = false;
        prefStartup = startupOn;
        prefBeta = betaChannel;
        if (setup.step != STEP_NONE) {
            Job_Start(JOB_SCAN, 0);
        }
    }
#ifndef LAUNCHER_SHOT
    if (gameFound && firstRun && setup.step == STEP_NONE) {
        Shortcut_Make(selfPath, basePath, SDL_GetUserFolder(SDL_FOLDER_DESKTOP));
        Settings_Save();
    }
#endif

    SDL_SetAtomicInt(&checkState, install.active ? CHECK_FAILED : CHECK_RUNNING);
    checkAt = SDL_GetTicks();
    SDL_strlcpy(checkCode, betaOff ? "" : betaCode, sizeof(checkCode));
    SDL_SetAtomicInt(&checkAlive, 1);
    checkThread = install.active ? NULL : SDL_CreateThread(Check_Thread, "check", NULL);
    if (!checkThread) {
        SDL_SetAtomicInt(&checkState, CHECK_FAILED);
        SDL_SetAtomicInt(&checkAlive, 0);
    }
    if (gameFound && !install.active) {
        Servers_Fetch();
        Me_Start();
    }

#ifndef LAUNCHER_SHOT
    Tray_Create();
#endif

    last = SDL_GetTicks();
    while (running) {
        SDL_Event event;
        bool busy = SDL_GetAtomicInt(&jobRun) == RUN_BUSY;
        bool have = SDL_WaitEventTimeout(&event, Watch_Moving()  ? 1
                                                 : idle          ? (busy || watchLineCount ? 100 : 500)
                                                 : !shown || moving ? 1
                                                 : lastState == CHECK_RUNNING || busy || Snow_Wanted() ? 33
                                                 : inside || findTyping ? 40
                                                                        : 500);

        while (have) {
            if (Watch_Event(&event)) {
                have = SDL_PollEvent(&event);
                continue;
            }
            switch (event.type) {
                case SDL_EVENT_QUIT:
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                    if (Quit_Ok()) {
                        running = false;
                    }
                    break;
                case SDL_EVENT_WINDOW_MINIMIZED:
                    if (tray && (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) && (!gameProcess || trayOnGame)) {
                        SDL_HideWindow(window);
                        SDL_RestoreWindow(window);
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        float mx = event.button.x / uiScale, my = event.button.y / uiScale;
                        int hit = Button_At(mx, my);

                        if (Hub_BarGrab(mx, my)) {
                            break;
                        }
                        if (Button_Press(hit) && !Game_Stay() && Quit_Ok()) {
                            running = false;
                        }
                    } else if (event.button.button == SDL_BUTTON_RIGHT) {
                        Addr_Hit(Button_At(event.button.x / uiScale, event.button.y / uiScale));
                    } else if (event.button.button == SDL_BUTTON_X1) {
                        Setup_Back();
                    }
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (hubDrag) {
                        Hub_BarDrag(event.motion.y / uiScale);
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (event.button.button == SDL_BUTTON_LEFT && hubDrag) {
                        hubDrag = false;
                        SDL_CaptureMouse(false);
                    }
                    break;
                case SDL_EVENT_MOUSE_WHEEL:
                    if (reportOpen) {
                        Report_Wheel(event.wheel.y);
                        break;
                    }
                    if (Friends_Wheel(event.wheel.mouse_x / uiScale, event.wheel.mouse_y / uiScale, event.wheel.y)) {
                        break;
                    }
                    if (boxOpen) {
                        boxGoal = Scroll_Edge(boxGoal - event.wheel.y * 48.0f, boxMost, &boxPull);
                    } else if (hubOpen) {
                        Hub_Wheel(event.wheel.y);
                    }
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (Key_Press(event.key.key) && !Game_Stay() && Quit_Ok()) {
                        running = false;
                    }
                    break;
                case SDL_EVENT_TEXT_INPUT:
                    if (betaOpen && event.text.text) {
                        Beta_Type(event.text.text);
                    } else if (reportOpen && event.text.text) {
                        Report_Type(event.text.text);
                    } else if (findTyping && event.text.text) {
                        Find_Type(event.text.text);
                    }
                    break;
                case SDL_EVENT_DROP_FILE:
                    if (setup.step == STEP_FILES && !install.active && event.drop.data && !SDL_GetAtomicInt(&pickState)) {
                        SDL_strlcpy(pickPath, event.drop.data, sizeof(pickPath));
                        SDL_SetAtomicInt(&pickState, 1);
                    }
                    break;
                default:
                    break;
            }
            have = SDL_PollEvent(&event);
        }
#ifdef LAUNCHER_SHOT
        tourPoll = SDL_GetTicksNS();
#endif
        if (trayAction == 1) {
            Window_FromTray();
        } else if (trayAction == 2 && Quit_Ok()) {
            running = false;
        }
        trayAction = 0;
        if (checkAsked && lastState == CHECK_RUNNING && SDL_GetAtomicInt(&checkState) != CHECK_RUNNING) {
            checkAsked = false;
            if (SDL_GetAtomicInt(&checkState) == CHECK_FAILED) {
                Toast(T(TXT_CHECK_FAILED));
            } else if (!updateAvailable) {
                Toast(T(TXT_UPTODATE));
            }
        }
        if (lastState == CHECK_RUNNING && SDL_GetAtomicInt(&checkState) != CHECK_RUNNING) {
            Check_Settle();
        }
        if (lastState == CHECK_RUNNING && SDL_GetAtomicInt(&checkState) == CHECK_DONE && updateAvailable &&
            SDL_strcmp(toldVersion, latestVersion) && Game_Open()) {
            char told[160];

            SDL_strlcpy(toldVersion, latestVersion, sizeof(toldVersion));
            SDL_snprintf(told, sizeof(told), T(!autoUpdateOn ? TXT_NEW_VERSION_OFF : SDL_strstr(latestVersion, "-preview-") ? TXT_NEW_VERSION_BETA : TXT_NEW_VERSION),
                         Version_Shown(latestVersion));
            Toast(told);
        }
        lastState = SDL_GetAtomicInt(&checkState);
        Notes_Publish();
        if (!shot && checkAt && SDL_GetTicks() - checkAt >= CHECK_EVERY_MS && lastState != CHECK_RUNNING && !install.active &&
            SDL_GetAtomicInt(&jobRun) != RUN_BUSY) {
            Check_Again();
        }
        Pick_Poll();
        Report_Poll();
        Beta_Poll();
        Open_Poll();
        if (Job_Poll() || (Launch_Poll() && !Game_Stay())) {
            running = false;
        }
        Game_Poll();
        Taskbar_Update();
        Servers_Poll();
        Watch_Poll();
#ifdef LAUNCHER_SHOT
        if (!shot && tourStep < 0) {
#else
        if (!shot) {
#endif
            Update_Auto();
        }
        if (checkPending && Check_Again()) {
            checkPending = false;
        }
        Steam_Poll(SDL_GetTicks());
        if (Play_Poll() && !Game_Stay()) {
            running = false;
        }
        Friends_Poll();
        busy = SDL_GetAtomicInt(&jobRun) == RUN_BUSY;
        if (!shot) {
            inside = Hover_Poll();
        }
#ifdef LAUNCHER_SHOT
        if (!Probe_Tick() || !Tour_Tick()) {
            running = false;
        }
        if (frProbeUntil && SDL_GetTicks() >= frProbeUntil) {
            Friends_Report();
            running = false;
        }
#endif
        now = SDL_GetTicks();
        moving = Heat_Update((float)(now - last) / 1000.0f, lastState == CHECK_DONE && latestNotes[0]);
        last = now;
        idle = !shot && shown && (SDL_GetWindowFlags(window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED)) != 0;
#ifdef LAUNCHER_SHOT
        probeDraw = SDL_GetTicksNS();
        tourPoll = probeDraw - tourPoll;
#endif
        if (!idle) {
            Draw_Frame();
        }
#ifdef LAUNCHER_SHOT
        probeDraw = SDL_GetTicksNS() - probeDraw;
        Tour_Frame(tourPoll, probeDraw);
        if (shot && lastState != CHECK_RUNNING && !busy && autoSteps > 0 && install.active && !install.done && install.fail == FAIL_NONE) {
            autoSteps--;
            Install_Start();
            busy = true;
        } else if (shot && lastState == CHECK_DONE && !busy && autoUpdate && updateAvailable) {
            autoUpdate = false;
            Update_Start();
            busy = true;
        } else if (shot && lastState == CHECK_DONE && !busy && autoRepair) {
            autoRepair = false;
            Repair_Start();
            busy = true;
        }
#endif
        if (shot && lastState != CHECK_RUNNING && !busy && autoSteps > 0 && setup.step != STEP_NONE && !install.active) {
            autoSteps--;
            Setup_Primary();
        } else if (shot && hubShotTab >= 0 && !hubShotDone && SDL_GetAtomicInt(&meState) != 1 && (meProfile.status != PRO_LOADING || SDL_GetTicks() > 10000)) {
            Hub_Shot_Open();
        } else if (shot && boxWant && serversLoaded && serverCount > 0 && !boxOpen) {
#ifdef LAUNCHER_SHOT
            if (boxOut.addr[0]) {
                Box_Show(&boxOut, true);
            } else
#endif
                Box_Open(&servers[SDL_min(boxWant - 1, serverCount - 1)]);
        } else if (shot && frCardWant && (serversLoaded || serversFailed) && !boxOpen) {
            Fr_Card(frCardWant);
            boxInvite = frCardInvite;
            frCardWant = 0;
        } else if (shot && Shot_Late() && !frProbeUntil && !moving && lastState != CHECK_RUNNING && !busy && SDL_GetAtomicInt(&serversState) == 0 && SDL_GetAtomicInt(&shotsState) == 0 && SDL_GetAtomicInt(&backState) == 0 && !Back_Want() && !Front_Due() &&
                   SDL_GetAtomicInt(&liveState) == 0 && SDL_GetAtomicInt(&picsState) == 0 && (!(boxWant || boxOpen) || liveLoaded || liveFailed) && !frCardWant &&
                   SDL_GetAtomicInt(&meState) != 1 && (!gameFound || meProfile.status != PRO_LOADING || SDL_GetTicks() > 10000) && !Hub_Busy() &&
                   (hubShotTab < 0 || hubShotDone) && Shot_World()) {
            SDL_Surface* surface;
            int k;

            if (forced >= 0 && forced < BTN_COUNT) {
                hotButton = forced;
                heat[forced] = 1.0f;
            }
            if (press >= 0 && press < BTN_COUNT) {
                Button_Press(press);
            }
#ifdef LAUNCHER_SHOT
            Shot_Download();
            Shot_Install();
            Shot_Clicks();
            option = SDL_getenv("LAUNCHER_SLIDE");
            if (option && option[0]) {
                stepHeat = (float)SDL_atof(option);
            }
#endif
            optsHeat = optsOpen ? 1.0f : 0.0f;
            frPickHeat = frPick ? 1.0f : 0.0f;
            langHeat = langOpen ? 1.0f : 0.0f;
            moreHeat = moreOpen ? 1.0f : 0.0f;
            findHeat = findOpen ? 1.0f : 0.0f;
            frontDim = Front_HasMen() ? 1.0f : 0.0f;
            for (k = 0; k < shotCount; k++) {
                shots[k].heat = 1.0f;
            }
            boxHeat = boxOpen ? 1.0f : 0.0f;
            reportHeat = reportOpen ? 1.0f : 0.0f;
            betaHeat = betaOpen ? 1.0f : 0.0f;
            boxView = boxGoal;
            frListView = frListGoal;
#ifdef LAUNCHER_SHOT
            option = SDL_getenv("LAUNCHER_AMIGOS_Y");
            if (option && option[0]) {
                frListGoal = frListView = SDL_min((float)SDL_atof(option), frListMost);
            }
#endif
            hubHeat = hubOpen ? 1.0f : 0.0f;
            if (hubShotY >= 0.0f) {
                hubGoal[Hub_View()] = SDL_min(hubShotY, hubMost[Hub_View()]);
            }
            for (k = 0; k < HUB_VIEWS; k++) {
                hubView[k] = hubGoal[k];
            }
#ifdef LAUNCHER_SHOT
            option = SDL_getenv("LAUNCHER_PANEL");
            if (option && option[0]) {
                hubHeat = (float)SDL_atof(option);
            }
            option = SDL_getenv("LAUNCHER_HUB_MOUSE");
            if (option && option[0]) {
                SDL_sscanf(option, "%f,%f", &hubMouseX, &hubMouseY);
            }
#endif
            introHeat = 1.0f;
            notesHeat = lastState == CHECK_DONE && latestNotes[0] ? 1.0f : 0.0f;
            Draw_Frame();
            Draw_Frame();
            surface = SDL_RenderReadPixels(renderer, NULL);
            if (surface) {
                SDL_SavePNG(surface, shot);
                SDL_DestroySurface(surface);
            }
            if (gameArgCount && setup.step == STEP_NONE) {
                SDL_Log("play: %d", (int)Button_Press(BTN_PLAY));
            }
            running = false;
        }
        if (!idle) {
            SDL_RenderPresent(renderer);
        }
#ifdef LAUNCHER_SHOT
        Probe_Frame();
#endif
        if (!shown && !shot) {
            if (!startMinimized || !tray) {
                SDL_ShowWindow(window);
                if (startMinimized) {
                    SDL_MinimizeWindow(window);
                }
            }
            shown = true;
        }
    }

    Beta_Finish();
    SDL_SetAtomicInt(&jobStop, 1);
    if (jobThread) {
        SDL_WaitThread(jobThread, NULL);
    }
    if (serversThread) {
        SDL_DetachThread(serversThread);
    }
    if (liveThread) {
        SDL_DetachThread(liveThread);
    }
    if (picsThread) {
        SDL_DetachThread(picsThread);
    }
    Hub_Stop();
    if (backThread) {
        SDL_WaitThread(backThread, NULL);
    }
    if (shotsThread) {
        SDL_WaitThread(shotsThread, NULL);
    }
    SDL_SetAtomicInt(&checkStop, 1);
    if (checkThread) {
        SDL_WaitThread(checkThread, NULL);
    }
    Friends_Shutdown();
    Watch_Close();
    if (tray) {
        SDL_DestroyTray(tray);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
