static void Draw_Report(void) {
    float e = reportHeat * reportHeat * (3.0f - 2.0f * reportHeat);
    float x, y, lx, lw, rx, rw, ty, th = 140.0f, fy, iy, cx, cy, ry, fx, by, pad;
    bool sending = SDL_GetAtomicInt(&reportState) == REPORT_SENDING, full = reportImageCount >= REPORT_IMAGES;
    char line[REPORT_TEXT + 16];
    int i;

    if (e <= 0.0f) {
        return;
    }
    x = (UI_W - REPORT_W) * 0.5f;
    y = (UI_H - REPORT_H) * 0.5f + (1.0f - e) * 16.0f;
    lx = x + REPORT_PAD;
    lw = REPORT_LEFT;
    rx = lx + lw + 40.0f;
    rw = x + REPORT_W - REPORT_PAD - rx;
    slideFade = e;
    Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(COL_BLACK, 0.6f * e));
    Draw_Dialog(x, y, REPORT_W, REPORT_H);
    Draw_Strip(x, y, REPORT_W, COL_P2);
    Draw_Caps(FONT_PANEL, lx, y + HEAD_H * 0.5f, COL_WHITE, T(TXT_REPORT_TITLE), TRACK_HEAD);
    if (!reportOpen) {
        Buttons_Hide(BTN_REPORT_TEXT, BTN_REPORT_CANCEL);
    }

    Draw_Text(FONT_SMALLB, lx, Text_Mid(FONT_SMALLB, y + 82.0f), COL_W85, T(TXT_REPORT_WHAT), -1);
    ty = y + 96.0f;
    Report_Field(BTN_REPORT_TEXT, lx, ty, lw, th, reportFocus == 0);
    Report_Clip(lx + 2.0f, ty + 2.0f, lw - 4.0f, th - 4.0f);
    if (reportText[0]) {
        float top = ty + 10.0f - SDL_max(0.0f, reportTextH - (th - 20.0f));

        SDL_snprintf(line, sizeof(line), "%s%s", reportText, reportFocus == 0 && reportOpen ? "|" : "");
        reportTextH = Report_Lines(FONT_BODY, lx + 14.0f, top, lw - 28.0f, REPORT_LINE, COL_WHITE, line) - top;
    } else {
        reportTextH = 0.0f;
        if (reportFocus == 0 && reportOpen) {
            Draw_Text(FONT_BODY, lx + 12.0f, ty + 10.0f + (REPORT_LINE - Font_Height(FONT_BODY)) * 0.5f, COL_WHITE, "|", -1);
        }
        Report_Lines(FONT_BODY, lx + 18.0f, ty + 10.0f, lw - 32.0f, REPORT_LINE, COL_W40, T(TXT_REPORT_HINT));
    }
    SDL_SetRenderClipRect(renderer, NULL);

    Draw_Text(FONT_SMALLB, lx, Text_Mid(FONT_SMALLB, ty + th + 22.0f), COL_W85, T(TXT_REPORT_NAME), -1);
    fy = ty + th + 36.0f;
    Report_Field(BTN_REPORT_NAME, lx, fy, lw, 40.0f, reportFocus == 1);
    SDL_snprintf(line, sizeof(line), "%s%s", reportName, reportFocus == 1 && reportOpen ? "|" : "");
    Draw_Text(FONT_BODY, lx + 14.0f, Text_Mid(FONT_BODY, fy + 20.0f), COL_WHITE, line, -1);

    iy = fy + 56.0f;
    pad = SDL_clamp(20.0f - (Button_Width(T(TXT_REPORT_ATTACH)) + Button_Width(T(TXT_REPORT_RECENT)) + 10.0f - lw) * 0.25f, 8.0f, 20.0f);
    fx = lx + Draw_ButtonPad(BTN_REPORT_ATTACH, lx, iy, T(TXT_REPORT_ATTACH), false, !full && !sending, pad) + 10.0f;
    Draw_ButtonPad(BTN_REPORT_RECENT, fx, iy, T(TXT_REPORT_RECENT), false, !full && !sending, pad);
    Draw_Text(FONT_BODY, lx, Text_Mid(FONT_BODY, iy + BOX_BTN_H + 18.0f), COL_W70, T(TXT_REPORT_LIMIT), -1);
    cx = lx;
    cy = iy + BOX_BTN_H + 34.0f;
    for (i = 0; i < REPORT_IMAGES; i++) {
        const char* base;
        const char* p;
        char shown[40];
        float w;

        if (i >= reportImageCount) {
            Button_Set(BTN_REPORT_IMG_0 + i, 0.0f, 0.0f, 0.0f, 0.0f, false);
            continue;
        }
        base = reportImages[i];
        for (p = reportImages[i]; *p; p++) {
            if (*p == '/' || *p == '\\') {
                base = p + 1;
            }
        }
        if (SDL_strlen(base) > 24) {
            size_t cut = 20;

            while (cut > 0 && ((unsigned char)base[cut] & 0xC0) == 0x80) {
                cut--;
            }
            SDL_snprintf(shown, sizeof(shown), "%.*s...", (int)cut, base);
        } else {
            SDL_strlcpy(shown, base, sizeof(shown));
        }
        w = Text_Width(FONT_BODY, shown, -1) + 46.0f;
        if (cx > lx && cx + w > lx + lw) {
            cx = lx;
            cy += 38.0f;
        }
        Button_Set(BTN_REPORT_IMG_0 + i, cx, cy, w, 32.0f, !sending);
        Draw_Round(cx, cy, w, 32.0f, PILL, Col_Mix(COL_P3, COL_P4, heat[BTN_REPORT_IMG_0 + i]));
        Draw_Text(FONT_BODY, cx + 12.0f, Text_Mid(FONT_BODY, cy + 16.0f), COL_W85, shown, -1);
        Draw_Text(FONT_BODY, cx + w - 22.0f, Text_Mid(FONT_BODY, cy + 16.0f), COL_WHITE, "\xc3\x97", -1);
        cx += w + 8.0f;
    }

    ry = y + 76.0f;
    if (reportPreview) {
        float viewH = 300.0f, top;

        for (i = 0; i < REPORT_CHECKS; i++) {
            Button_Set(BTN_REPORT_CHK_0 + i, 0.0f, 0.0f, 0.0f, 0.0f, false);
        }
        Draw_Round(rx, ry, rw, viewH, ITEM_R, COL_PAGE);
        Report_Clip(rx + 2.0f, ry + 2.0f, rw - 4.0f, viewH - 4.0f);
        top = ry + 12.0f - reportScroll;
        reportViewH = Report_Lines(FONT_BODY, rx + 14.0f, top, rw - 28.0f, 22.0f, COL_W85, reportView.data ? reportView.data : "") - top + 12.0f;
        reportViewMost = SDL_max(0.0f, reportViewH - viewH);
        reportScroll = SDL_clamp(reportScroll, 0.0f, reportViewMost);
        SDL_SetRenderClipRect(renderer, NULL);
        ry += viewH + 14.0f;
    } else {
        for (i = 0; i < REPORT_CHECKS; i++) {
            int index = BTN_REPORT_CHK_0 + i;
            float h = SDL_max(44.0f, reportRowH[i]), end;

            if (i == REPORT_CRASH && !reportHasCrash) {
                Button_Set(index, 0.0f, 0.0f, 0.0f, 0.0f, false);
                continue;
            }
            Button_Set(index, rx - 8.0f, ry, rw + 16.0f, h, !sending);
            if (heat[index] > 0.0f) {
                Draw_Round(rx - 8.0f, ry, rw + 16.0f, h, ROW_R, Col_Alpha(COL_P3, heat[index]));
            }
            if (reportChecks[i]) {
                Draw_Round(rx, ry + 11.0f, 22.0f, 22.0f, 6.0f, COL_WHITE);
                Draw_Spin(&iconCheck, rx + 3.0f, ry + 14.0f, 0.0f, COL_INK);
            } else {
                Draw_Round(rx, ry + 11.0f, 22.0f, 22.0f, 6.0f, COL_PAGE);
                Draw_RoundLine(rx, ry + 11.0f, 22.0f, 22.0f, 6.0f, COL_W40);
            }
            end = Draw_Wrapped(FONT_BODY, rx + 36.0f, ry + 10.0f, rw - 36.0f, REPORT_LINE, reportChecks[i] ? COL_WHITE : COL_W70, T(reportLabels[i]));
            reportRowH[i] = end - ry + 10.0f;
            ry += h + 4.0f;
        }
        ry += 6.0f;
    }
    by = ry;
    {
        float w = Text_Width(FONT_SMALLB, T(TXT_REPORT_PREVIEW), -1);
        float hot = heat[BTN_REPORT_PREVIEW];

        Button_Set(BTN_REPORT_PREVIEW, rx, by, w + 4.0f, 28.0f, !sending);
        Draw_Text(FONT_SMALLB, rx, Text_Mid(FONT_SMALLB, by + 14.0f), Col_Mix(COL_W85, COL_WHITE, hot), T(TXT_REPORT_PREVIEW), -1);
        Draw_Rect(rx, by + 25.0f, w, 1.0f, Col_Mix(COL_W40, COL_WHITE, hot));
    }
    Draw_Wrapped(FONT_BODY, rx, by + 40.0f, rw, REPORT_LINE, COL_W70, T(TXT_REPORT_PRIVACY));

    Draw_Hair(lx, y + REPORT_H - 74.0f, REPORT_W - REPORT_PAD * 2.0f, COL_RING);
    {
        const char* send = T(TXT_REPORT_SEND);
        const char* cancel = T(TXT_REPORT_CANCEL);
        float bx = x + REPORT_W - REPORT_PAD - Button_Width(send), btnY = y + REPORT_H - 56.0f, mid = btnY + BOX_BTN_H * 0.5f;
        const char* status = sending ? T(TXT_REPORT_SENDING)
                             : reportShown == REPORT_NET ? T(TXT_REPORT_NET)
                             : reportShown == REPORT_LIMIT ? T(TXT_REPORT_LIMITED)
                             : reportShown == REPORT_EMPTY ? T(TXT_REPORT_EMPTY)
                             : NULL;

        Draw_Button(BTN_REPORT_SEND, bx, btnY, send, true, !sending && reportOpen);
        Draw_Button(BTN_REPORT_CANCEL, bx - 10.0f - Button_Width(cancel), btnY, cancel, false, !sending && reportOpen);
        if (status) {
            Draw_Text(FONT_BODY, lx, Text_Mid(FONT_BODY, mid), sending ? COL_W70 : COL_WHITE, status, -1);
        }
    }
    if (!reportOpen) {
        Buttons_Hide(BTN_REPORT_TEXT, BTN_REPORT_CANCEL);
    }
    slideFade = 1.0f;
}

static void Draw_Frame(void) {
    float veil = (1.0f - introHeat) * (1.0f - introHeat), fade = SDL_clamp(1.0f - hubHeat / 0.4f, 0.0f, 1.0f);

    Draw_Page();
    Draw_Back();
    if (Snow_Wanted()) {
        Snow_Draw();
    } else {
        snowLast = 0;
    }
    Buttons_Hide(BTN_SIDE_0, BTN_COUNT - 1);
    Buttons_Hide(BTN_SERVERS, BTN_NEWS);
    if (hubHeat <= 0.4f || !hubFonts) {
        if (install.active || setup.step != STEP_NONE) {
            Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(0x000000FF, 0.68f));
            if (install.active) {
                Draw_Install();
            } else {
                Draw_Setup();
            }
        } else {
            slideFade = fade * Menu_Clear();
            Draw_Content();
            slideFade = 1.0f;
        }
    }
    if (hubHeat > 0.0f) {
        Buttons_Hide(BTN_PLAY, BTN_OPT_D);
        Buttons_Hide(BTN_SIDE_0, BTN_MAN_MORE);
    }
    Hub_Draw();
    Friends_Draw();
    Draw_MenuBack();
    Draw_Top();
    Draw_Me();
    Draw_Options();
    Draw_Languages();
    Draw_More();
    Draw_Seek();
    if (boxOpen) {
        Buttons_Hide(BTN_PLAY, BTN_OPTS);
        Buttons_Hide(BTN_MENU_0, BTN_MAN_MORE);
        Buttons_Hide(BTN_FR_ACT_0, BTN_FIND_SHEET);
    }
    Draw_Box();
    if (reportOpen || reportHeat > 0.0f) {
        Buttons_Hide(0, BTN_REPORT_TEXT - 1);
    }
    Draw_Report();
    if (betaOpen || betaHeat > 0.0f) {
        Buttons_Hide(0, BTN_BETA_FIELD - 1);
    }
    Draw_Beta();
    Draw_Toasts();
    if (veil > 0.0f) {
        Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(COL_BLACK, veil));
    }
}

static bool Ease(float* value, float goal, float step) {
    float d = goal - *value;

    if (SDL_fabsf(d) <= step) {
        *value = goal;
        return false;
    }
    *value += d > 0.0f ? step : -step;
    return true;
}

static bool Hub_Update(float dt) {
    bool moving = Ease(&hubHeat, hubOpen ? 1.0f : 0.0f, dt * 2.4f);
    int i, v = Hub_View();

    if (hubHeat < 1.0f || hubShown < 0) {
        hubShown = v;
        hubSwap = 1.0f;
    } else if (v != hubShown) {
        hubSwap -= dt * 9.0f;
        if (hubSwap <= 0.0f) {
            hubSwap = 0.0f;
            hubShown = v;
        }
        moving = true;
    } else if (hubSwap < 1.0f) {
        hubSwap = SDL_min(1.0f, hubSwap + dt * 5.0f);
        moving = true;
    }
    Hub_Dress(hubShown);
    moving |= Ease(&hubHue, 1.0f, dt * 4.0f);

    for (i = 0; i < HUB_VIEWS; i++) {
        float d;

        hubGoal[i] = SDL_clamp(hubGoal[i], 0.0f, SDL_max(hubMost[i], 0.0f));
        moving |= Pull_Decay(&hubPull[i], dt);
        d = hubGoal[i] + hubPull[i] - hubView[i];
        if (SDL_fabsf(d) < 0.5f) {
            hubView[i] = hubGoal[i] + hubPull[i];
        } else {
            hubView[i] += d * SDL_min(1.0f, dt * 16.0f);
            moving = true;
        }
    }
    return moving;
}

static bool Friends_Update(float dt) {
    bool moving = false;
    float d;
    int i;

    frListGoal = SDL_clamp(frListGoal, 0.0f, SDL_max(frListMost, 0.0f));
    moving |= Pull_Decay(&frListPull, dt);
    d = frListGoal + frListPull - frListView;
    if (SDL_fabsf(d) < 0.5f) {
        frListView = frListGoal + frListPull;
    } else {
        frListView += d * SDL_min(1.0f, dt * 16.0f);
        moving = true;
    }
    for (i = 0; i < frAvatarCount; i++) {
        if (frAvatars[i].img.tex) {
            moving |= Ease(&frAvatars[i].heat, 1.0f, dt * 5.0f);
        }
    }
    for (i = 0; i < STEAMF_FACES; i++) {
        if (steamFaces[i].img.tex) {
            moving |= Ease(&steamFaces[i].heat, 1.0f, dt * 5.0f);
        }
    }
    return moving;
}

static bool Heat_Update(float dt, bool notes) {
    bool moving = false;
    float d;
    int active, i;

    if (dt > 0.05f) {
        dt = 0.05f;
    }
    moving |= Friends_Update(dt);
    for (i = 0; i < BTN_COUNT; i++) {
        moving |= Ease(&heat[i], hotButton == i ? 1.0f : 0.0f, dt * 9.0f);
    }
    active = Nav_Active();
    for (i = 0; i < NAV_ITEMS; i++) {
        moving |= Ease(&navLit[i], i == active ? 1.0f : 0.0f, dt * 9.0f);
    }
    if (hotButton >= BTN_NAV_0 && hotButton <= BTN_NAV_LAST && buttons[hotButton].visible) {
        active = hotButton - BTN_NAV_0;
    } else if ((hotButton == BTN_NAV_MORE || moreOpen) && Club_On()) {
        active = NAV_ITEMS - 1;
    }
    moving |= Ease(&pillA, active >= 0 ? 1.0f : 0.0f, dt * 9.0f);
    if (active >= 0 && navW[active] > 0.0f) {
        if (pillX < 0.0f) {
            pillX = navX[active];
            pillW = navW[active];
        }
        moving |= Glide(&pillX, navX[active], dt * 14.0f, 0.05f);
        moving |= Glide(&pillW, navW[active], dt * 14.0f, 0.05f);
    }
    moving |= Ease(&optsHeat, optsOpen ? 1.0f : 0.0f, dt * 7.0f);
    moving |= Ease(&langHeat, langOpen ? 1.0f : 0.0f, dt * 7.0f);
    moving |= Ease(&moreHeat, moreOpen ? 1.0f : 0.0f, dt * 7.0f);
    moving |= Ease(&findHeat, findOpen ? 1.0f : 0.0f, dt * 9.0f);
    moving |= Ease(&frPickHeat, frPick ? 1.0f : 0.0f, dt * 7.0f);
    moving |= Hub_Update(dt);
    moving |= SDL_GetTicks() < rollUntil;
    moving |= Toast_Update(dt);
    for (i = 0; i < shotCount; i++) {
        moving |= Ease(&shots[i].heat, 1.0f, dt * 4.0f);
    }
    for (i = 0; i < picCount; i++) {
        if (pics[i].img.tex) {
            moving |= Ease(&pics[i].heat, 1.0f, dt * 5.0f);
        }
    }
    moving |= Ease(&boxHeat, boxOpen ? 1.0f : 0.0f, dt * 6.0f);
    moving |= Anim_Since(boxAgainAt) < AGAIN_TIME;
    moving |= Ease(&reportHeat, reportOpen ? 1.0f : 0.0f, dt * 6.0f);
    moving |= Ease(&betaHeat, betaOpen ? 1.0f : 0.0f, dt * 6.0f);
    moving |= Pull_Decay(&boxPull, dt);
    d = boxGoal + boxPull - boxView;
    if (SDL_fabsf(d) < 0.5f) {
        boxView = boxGoal + boxPull;
    } else {
        boxView += d * SDL_min(1.0f, dt * 16.0f);
        moving = true;
    }
    moving |= Ease(&introHeat, 1.0f, dt * 3.0f);
    moving |= Ease(&notesHeat, notes ? 1.0f : 0.0f, dt * 4.0f);
    moving |= Ease(&backHeat, 1.0f, dt * 2.4f);
    moving |= Ease(&frontHeat, 1.0f, dt * 5.0f);
    moving |= Ease(&frontDim, Front_HasMen() ? 1.0f : 0.0f, dt * 4.0f);
    if (stepHeat < 1.0f) {
        stepHeat = SDL_min(1.0f, (float)(SDL_GetTicksNS() - stepStart) / 500000000.0f);
        moving = true;
    }
    return moving;
}

static void Hot_Set(int index) {
    if (index == hotButton) {
        return;
    }
    hotButton = index;
    if (cursorArrow && cursorHand) {
        SDL_SetCursor(index >= 0 && index != BTN_HUB && index != BTN_FR_PANEL && index != BTN_FR_CARD && index != BTN_FIND_SHEET ? cursorHand : cursorArrow);
    }
}

static bool Hover_Poll(void) {
    float gx, gy;
    int wx, wy, ww, wh;

    SDL_GetGlobalMouseState(&gx, &gy);
    SDL_GetWindowPosition(window, &wx, &wy);
    SDL_GetWindowSize(window, &ww, &wh);
    if (gx < wx || gy < wy || gx >= wx + ww || gy >= wy + wh ||
        !(SDL_GetWindowFlags(window) & (SDL_WINDOW_INPUT_FOCUS | SDL_WINDOW_MOUSE_FOCUS)) ||
        (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)) {
        hubMouseX = hubMouseY = -1.0f;
        Hot_Set(-1);
        return false;
    }
    hubMouseX = (gx - wx) / uiScale;
    hubMouseY = (gy - wy) / uiScale;
    Hot_Set(Button_At((gx - wx) / uiScale, (gy - wy) / uiScale));
    return true;
}

#ifdef _WIN32
static void Window_Round(void) {
    HWND hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    int corner = 2;

    if (hwnd) {
        DwmSetWindowAttribute(hwnd, 33, &corner, sizeof(corner));
    }
}
#endif

static SDL_HitTestResult SDLCALL Window_HitTest(SDL_Window* win, const SDL_Point* point, void* data) {
    float x = point->x / uiScale, y = point->y / uiScale;

    (void)win;
    (void)data;
    if (Menus_Open() || Button_At(x, y) >= 0) {
        return SDL_HITTEST_NORMAL;
    }
    return SDL_HITTEST_DRAGGABLE;
}

static void Option_Pick(int i) {
    switch (i) {
        case 0:
            Folder_Game();
            break;
        case 1:
            if (!setupArmed || SDL_GetTicks() - setupArmed > 4000) {
                setupArmed = SDL_GetTicks();
                optsOpen = true;
                break;
            }
            setupArmed = 0;
            hubOpen = false;
            hubHeat = 0.0f;
            Setup_Rerun();
            break;
        case 2:
            Repair_Start();
            break;
        case 3:
            checkAsked = SDL_GetAtomicInt(&checkState) != CHECK_RUNNING;
            if (!Check_Again() && checkAsked) {
                checkPending = true;
            }
            break;
        case 4:
            Hub_Open(HUB_COMMANDS, NULL);
            break;
        case 5:
            Report_Open();
            break;
        case 6:
            Beta_Set(!betaChannel);
            optsOpen = true;
            break;
        case 7:
            Auto_Set(!autoUpdateOn);
            optsOpen = true;
            break;
        case 8:
            Autostart_Set(!startupOn);
            startupOn = Autostart_On();
            optsOpen = true;
            break;
        case 9:
            trayOnGame = !trayOnGame;
            Settings_Save();
            optsOpen = true;
            break;
        case 10:
            optsOpen = Beta_Toggle();
            break;
        case 11:
            frontTurn = !frontTurn;
            frontTurnAt = 0;
            Settings_Save();
            optsOpen = true;
            break;
        case 12:
            rateHome = !rateHome;
            Settings_Save();
            optsOpen = true;
            break;
        case 13:
            watchOn = !watchOn;
            watchAt = 0;
            Settings_Save();
            optsOpen = true;
            break;
        case 14:
            Demos_Set(!demosOn);
            demosOn = Demos_On();
            optsOpen = true;
            break;
        default:
#ifdef _WIN32
            qlNameOn = !qlNameOn;
            if (!qlNameOn && !Game_Open()) {
                QL_NameRemove();
            }
            Settings_Save();
            optsOpen = true;
#endif
            break;
    }
}

static void Box_Show(const server_t* s, bool foreign) {
    boxServer = *s;
    boxOpen = true;
    boxForeign = foreign;
    boxInvite = false;
    boxInvitedCount = 0;
    boxGoal = boxView = 0.0f;
    liveFailed = false;
    liveCount = 0;
    liveLoaded = Live_FromFront();
    liveAgain = true;
    Live_Poll();
}

static void Box_Open(const server_t* s) {
    Box_Show(s, false);
}

static bool Box_Connect(void) {
    bool ok;

    if (gameProcess) {
        Join_Send(boxServer.addr);
        return false;
    }
    if (!Play_Ready()) {
        return false;
    }
    SDL_strlcpy(connectTo, boxServer.addr, sizeof(connectTo));
    ok = Game_Start();
    connectTo[0] = '\0';
    return ok;
}

static void Box_See(void) {
    char url[128];
    size_t i;

    SDL_snprintf(url, sizeof(url), SITE_SERVER "%s", boxServer.addr);
    for (i = SDL_strlen(SITE_SERVER); url[i]; i++) {
        if (url[i] == '.' || url[i] == ':') {
            url[i] = '-';
        }
    }
    SDL_OpenURL(url);
}

static void Lang_Pick(int id) {
    Lang_Use(id);
    langChosen = true;
    Settings_Save();
    Tray_Labels();
}

static bool Button_Press(int index) {
    bool wasOpts = optsOpen, wasLang = langOpen, wasMore = moreOpen, wasFind = findOpen;

    Menus_Close();
    if (index >= BTN_BETA_FIELD && index <= BTN_BETA_CANCEL) {
        Beta_Press(index);
        return false;
    }
    if (index >= BTN_REPORT_TEXT && index <= BTN_REPORT_CANCEL) {
        Report_Press(index);
        return false;
    }
    if (index >= BTN_MENU_0 && index <= BTN_MENU_LAST) {
        if (wasOpts) {
            Option_Pick(index - BTN_MENU_0);
        }
        return false;
    }
    if (index >= BTN_LANG_0 && index <= BTN_LANG_LAST) {
        if (wasLang) {
            Lang_Pick(index - BTN_LANG_0);
        }
        return false;
    }
    if (index == BTN_REND_0 || index == BTN_REND_1) {
        rendererPref = index == BTN_REND_0 ? 1 : 0;
        rendererHint = -1;
        Settings_Save();
        return false;
    }
    if (index >= BTN_HUB_CLOSE && index <= BTN_HUB) {
        Hub_Press(index);
        return false;
    }
    if (index >= BTN_FIND_TAB_0 && index <= BTN_FIND_SHEET) {
        Seek_Press(index);
        return false;
    }
    if (index >= BTN_FR_ACT_0 && index <= BTN_FR_PANEL) {
        Friends_Press(index);
        return false;
    }
    if (index >= BTN_NAV_0 && index <= BTN_NAV_LAST) {
        int tab = navTabs[index - BTN_NAV_0];

        if (tab < 0) {
            Hub_Close();
        } else if (tab == HUB_CLANS) {
            hubClanSlug[0] = '\0';
            Hub_Open(tab, NULL);
        } else if (tab == HUB_DEMOS) {
            if (Club_On() ? SDL_strcmp(hubDemoWho, meProfile.steamId) != 0 : hubDemoWho[0] != '\0') {
                Hub_Demos(Club_On() ? meProfile.steamId : "");
            }
            Hub_Open(tab, NULL);
        } else if (tab == HUB_PROFILE || tab == HUB_MATCHES) {
            if (tab == HUB_MATCHES && hubTab == HUB_MATCHES) {
                hubMatchId[0] = '\0';
            }
            Hub_Open(tab, meProfile.steamId);
        } else {
            Hub_Open(tab, NULL);
        }
        return false;
    }
    if (index >= BTN_SIDE_0 && index <= BTN_SIDE_LAST) {
        if (index - BTN_SIDE_0 < sideCount && sidePick[index - BTN_SIDE_0] < srvCount) {
            const listed_t* l = &srvList[sidePick[index - BTN_SIDE_0]];

            if (!SDL_strcmp(l->s.addr, frontAddr)) {
                Box_Show(&l->s, !l->club);
            } else {
                SDL_strlcpy(frontAddr, l->s.addr, sizeof(frontAddr));
            }
        }
        return false;
    }
    if (index >= BTN_MAN_0 && index <= BTN_MAN_MORE) {
        const player_t* pl = index < BTN_MAN_MORE ? &frontLive.men[index - BTN_MAN_0] : NULL;

        if (pl && pl->steamId[0]) {
            Hub_Open(HUB_PROFILE, pl->steamId);
        } else if (Front_Server()) {
            Box_Show(&Front_Server()->s, !Front_Server()->club);
        }
        return false;
    }
    if (index >= BTN_INV_0 && index <= BTN_INV_LAST) {
        Fr_InviteSend(boxInviteId[index - BTN_INV_0]);
        return false;
    }
    if (index >= BTN_RATE_0 && index <= BTN_RATE_LAST) {
        Rates_Choose(index - BTN_RATE_0);
        return false;
    }
    if (index >= BTN_PLR_0 && index <= BTN_PLR_LAST) {
        if (index - BTN_PLR_0 < liveCount) {
            Hub_Open(HUB_PROFILE, livePlayers[index - BTN_PLR_0].steamId);
        }
        return false;
    }
    switch (index) {
        case BTN_ME:
        case BTN_RATE: {
            char id[24];

            if (Me_SteamId(id, sizeof(id))) {
                Hub_Open(HUB_PROFILE, id);
            }
            break;
        }
        case BTN_SEARCH:
            if (wasFind) {
                findOpen = true;
            } else {
                Seek_Open();
            }
            break;
        case BTN_CONNECT:
            return Box_Connect();
        case BTN_SEE_SERVER:
            Box_See();
            break;
        case BTN_INVITE:
            boxInvite = !boxInvite;
            boxGoal = boxView = 0.0f;
            break;
        case BTN_LOGO:
            Hub_Close();
            break;
        case BTN_BOX_ADDR:
            Addr_Copy(boxServer.addr);
            break;
        case BTN_BOX_STAR:
            Fav_Toggle(boxServer.addr);
            break;
        case BTN_BOX_AGAIN:
            boxAgainAt = Anim_Now();
            liveAgain = true;
            Live_Poll();
            break;
        case BTN_BOX_CLOSE:
        case BTN_VEIL:
            boxOpen = false;
            break;
        case BTN_LANG:
            langOpen = !wasLang;
            break;
        case BTN_NAV_MORE:
            moreOpen = !wasMore;
            break;
        case BTN_OPTS:
            optsOpen = !wasOpts;
            if (optsOpen) {
                startupOn = Autostart_On();
                demosOn = Demos_On();
            }
            break;
        case BTN_FRONT_JOIN:
            if (Front_Server() && Join_Ready()) {
                SDL_strlcpy(joinNow, Front_Server()->s.addr, sizeof(joinNow));
            }
            break;
        case BTN_FRONT_STEAM:
            SDL_OpenURL("steam://open/main");
            steamChecked = 0;
            break;
        case BTN_FRONT_INFO:
            if (Front_Server()) {
                Box_Show(&Front_Server()->s, !Front_Server()->club);
            }
            break;
        case BTN_NEWS:
            hubGoal[HUB_NEWS] = hubView[HUB_NEWS] = 0.0f;
            Hub_Open(HUB_NEWS, NULL);
            break;
        case BTN_SERVERS:
            hubGoal[HUB_SERVERS] = hubView[HUB_SERVERS] = 0.0f;
            Hub_Open(HUB_SERVERS, NULL);
            break;
        case BTN_PLAY:
            if (Play_Ready() && License_No()) {
                SDL_OpenURL(STORE_URL);
            } else if (Play_Ready() && steamMissing) {
                SDL_OpenURL("steam://open/main");
                steamLaunch = SDL_GetTicks();
                steamReady = 0;
                steamChecked = 0;
            } else if (Play_Ready()) {
                if (Game_Start()) {
                    return true;
                }
                Toast(T(TXT_TOAST_START));
            }
            break;
        case BTN_UPDATE:
            Update_Start();
            break;
        case BTN_AUTO:
            Auto_Set(!autoUpdateOn);
            break;
        case BTN_CRASH:
            Report_Open();
            break;
        case BTN_DISCORD:
            SDL_OpenURL(SITE "/discord");
            break;
        case BTN_NEXT:
            if (install.active) {
                Install_Start();
            } else {
                Setup_Primary();
            }
            break;
        case BTN_ALT:
            if (install.active) {
                Folder_Open();
            } else {
                Setup_Alt();
            }
            break;
        case BTN_BACK:
            Setup_Back();
            break;
        case BTN_OPT_A:
        case BTN_OPT_B:
        case BTN_OPT_C:
        case BTN_OPT_D:
            if (install.active) {
                break;
            }
            if (setup.step == STEP_PREFS) {
                if (index == BTN_OPT_A) {
                    prefShortcut = !prefShortcut;
                } else if (index == BTN_OPT_B) {
                    prefStartup = !prefStartup;
                } else if (index == BTN_OPT_C) {
                    prefBeta = !prefBeta;
                } else {
                    prefDemos = !prefDemos;
                }
            } else if (setup.step == STEP_DEMOS) {
                if (index == BTN_OPT_A) {
                    setup.share = !setup.share;
                }
            } else if (index < BTN_OPT_C) {
                setup.want[index - BTN_OPT_A] = !setup.want[index - BTN_OPT_A];
            }
            break;
        case BTN_MIN:
            Window_ToTray();
            break;
        case BTN_CLOSE:
            return true;
        default:
            break;
    }
    return false;
}

static bool Key_Press(SDL_Keycode key) {
    if (betaOpen) {
        Beta_Key(key);
        return false;
    }
    if (reportOpen) {
        Report_Key(key);
        return false;
    }
    if (findOpen) {
        Seek_Key(key);
        return false;
    }
    if (Friends_Key(key)) {
        return false;
    }
    if (boxOpen) {
        if (key == SDLK_ESCAPE) {
            boxOpen = false;
        } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
            return Box_Connect();
        } else if (key == SDLK_DOWN || key == SDLK_UP) {
            boxGoal = SDL_max(0.0f, boxGoal + (key == SDLK_DOWN ? BOX_ROW : -BOX_ROW));
        }
        return false;
    }
    if (Menus_Open()) {
        Menus_Close();
        return false;
    }
    if (hubOpen) {
        Hub_Key(key);
        return false;
    }
    if (install.active) {
        if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
            Install_Start();
        }
        return key == SDLK_ESCAPE;
    }
    if (setup.step != STEP_NONE) {
        if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
            Setup_Primary();
        }
        if (key == SDLK_ESCAPE && setup.step > STEP_FILES) {
            Setup_Back();
            return false;
        }
        return key == SDLK_ESCAPE;
    }
    switch (key) {
        case SDLK_ESCAPE:
            return true;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            return Button_Press(BTN_PLAY);
        default:
            break;
    }
    return false;
}
