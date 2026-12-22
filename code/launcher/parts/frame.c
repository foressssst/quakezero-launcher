static void Draw_Report(void) {
    float e = reportHeat * reportHeat * (3.0f - 2.0f * reportHeat);
    float x, y, lx, lw, rx, rw, ty, th = 140.0f, fy, iy, cx, cy, ry, fx, by;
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
    Draw_Round(x, y, REPORT_W, REPORT_H, BOX_R, COL_P2);
    Draw_Caps(FONT_PANEL, lx, y + 40.0f, COL_WHITE, T(TXT_REPORT_TITLE), 1.2f);
    Draw_Rect(lx, y + 70.0f, REPORT_W - REPORT_PAD * 2.0f, 1.0f, COL_LINE);
    if (!reportOpen) {
        Buttons_Hide(BTN_REPORT_TEXT, BTN_REPORT_CANCEL);
    }

    Draw_Text(FONT_SMALLB, lx, Text_Mid(FONT_SMALLB, y + 96.0f), COL_W85, T(TXT_REPORT_WHAT), -1);
    ty = y + 110.0f;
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
    fx = lx + Draw_Button(BTN_REPORT_ATTACH, lx, iy, T(TXT_REPORT_ATTACH), false, !full && !sending) + 10.0f;
    Draw_Button(BTN_REPORT_RECENT, fx, iy, T(TXT_REPORT_RECENT), false, !full && !sending);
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
        Draw_Round(cx, cy, w, 32.0f, ITEM_R, Col_Mix(COL_P3, COL_P4, heat[BTN_REPORT_IMG_0 + i]));
        Draw_Text(FONT_BODY, cx + 12.0f, Text_Mid(FONT_BODY, cy + 16.0f), COL_W85, shown, -1);
        Draw_Text(FONT_BODY, cx + w - 22.0f, Text_Mid(FONT_BODY, cy + 16.0f), COL_WHITE, "\xc3\x97", -1);
        cx += w + 8.0f;
    }

    ry = y + 90.0f;
    if (reportPreview) {
        float viewH = 300.0f, top;

        for (i = 0; i < REPORT_CHECKS; i++) {
            Button_Set(BTN_REPORT_CHK_0 + i, 0.0f, 0.0f, 0.0f, 0.0f, false);
        }
        Draw_Round(rx, ry, rw, viewH, ITEM_R, COL_P1);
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
                Draw_Round(rx, ry + 11.0f, 22.0f, 22.0f, 6.0f, COL_P1);
                Draw_RoundLine(rx, ry + 11.0f, 22.0f, 22.0f, 6.0f, COL_W40);
            }
            wrapPlain = true;
            end = Draw_Wrapped(FONT_BODY, rx + 36.0f, ry + 10.0f, rw - 36.0f, REPORT_LINE, reportChecks[i] ? COL_WHITE : COL_W70, T(reportLabels[i]));
            wrapPlain = false;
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
    wrapPlain = true;
    Draw_Wrapped(FONT_BODY, rx, by + 40.0f, rw, REPORT_LINE, COL_W70, T(TXT_REPORT_PRIVACY));
    wrapPlain = false;

    Draw_Rect(lx, y + REPORT_H - 74.0f, REPORT_W - REPORT_PAD * 2.0f, 1.0f, COL_LINE);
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
    Draw_Art();
    if (Snow_Wanted()) {
        Snow_Draw();
    } else {
        snowLast = 0;
    }
    if (heroSoft.tex && SDL_max(hubHeat, boxHeat) > 0.0f) {
        float soft = SDL_max(hubHeat, boxHeat);

        Draw_Hero(&heroSoft, soft * (2.0f - soft));
        Draw_Image(&shade, 0.0f, 0.0f, UI_W, UI_H, soft * (2.0f - soft));
    }
    if (hubHeat > 0.0f) {
        Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(COL_BLACK, 0.68f * hubHeat * (2.0f - hubHeat)));
    }
    Buttons_Hide(BTN_SIDE_0, BTN_COUNT - 1);
    buttons[BTN_SERVERS].visible = false;
    if (hubHeat <= 0.4f || !hubFonts) {
        Draw_Panel();
        if (install.active || setup.step != STEP_NONE) {
            notesHeight = notesView = 0.0f;
            if (install.active) {
                Draw_Install();
            } else {
                Draw_Setup();
            }
        } else {
            slideFade = fade;
            Draw_Content();
            slideFade = 1.0f;
        }
    }
    if (hubHeat > 0.0f) {
        Buttons_Hide(BTN_PLAY, BTN_OPT_D);
        Buttons_Hide(BTN_SIDE_0, BTN_SIDE_LAST);
    }
    Hub_Draw();
    Draw_Top();
    Draw_Me();
    Friends_Draw();
    Draw_Options();
    Draw_Languages();
    if (boxOpen) {
        Buttons_Hide(BTN_PLAY, BTN_OPTS);
        Buttons_Hide(BTN_MENU_0, BTN_SIDE_LAST);
        Buttons_Hide(BTN_FR_STEAM, BTN_FR_PANEL);
    }
    Draw_Box();
    if (reportOpen || reportHeat > 0.0f) {
        Buttons_Hide(0, BTN_REPORT_TEXT - 1);
    }
    Draw_Report();
    Draw_Flashes();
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

static bool Art_Follow(float dt) {
    float mx = 0.0f, my = 0.0f, k = 1.0f - SDL_expf(-dt * 7.0f);

    if (SDL_GetMouseFocus() == window) {
        SDL_GetMouseState(&mx, &my);
        artGoalX = SDL_clamp(mx / uiScale / UI_W - 0.5f, -0.5f, 0.5f) * -16.0f;
        artGoalY = SDL_clamp(my / uiScale / UI_H - 0.5f, -0.5f, 0.5f) * -12.0f;
    }
    artMidX += (artGoalX - artMidX) * k;
    artMidY += (artGoalY - artMidY) * k;
    artX += (artMidX - artX) * k;
    artY += (artMidY - artY) * k;
    if (SDL_fabsf(artGoalX - artMidX) + SDL_fabsf(artGoalY - artMidY) + SDL_fabsf(artGoalX - artX) + SDL_fabsf(artGoalY - artY) < 0.01f) {
        artX = artMidX = artGoalX;
        artY = artMidY = artGoalY;
        return false;
    }
    return true;
}

static bool Hub_Update(float dt) {
    bool moving = Ease(&hubHeat, hubOpen ? 1.0f : 0.0f, dt * 1.7f), hued;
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
    hued = hubShown == HUB_PROFILE && Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY && hubPlayer.hue >= 0;
    moving |= Ease(&hubHue, hued ? 1.0f : 0.0f, dt * 4.0f);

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
    moving |= Hub_Update(dt);
    moving |= Anim_Update();
    moving |= Art_Follow(dt);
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
    moving |= Ease(&reportHeat, reportOpen ? 1.0f : 0.0f, dt * 6.0f);
    moving |= Pull_Decay(&boxPull, dt);
    moving |= Pull_Decay(&notesPull, dt);
    d = boxGoal + boxPull - boxView;
    if (SDL_fabsf(d) < 0.5f) {
        boxView = boxGoal + boxPull;
    } else {
        boxView += d * SDL_min(1.0f, dt * 16.0f);
        moving = true;
    }
    moving |= Ease(&introHeat, 1.0f, dt * 3.0f);
    moving |= Ease(&notesHeat, notes ? 1.0f : 0.0f, dt * 4.0f);
    if (stepHeat < 1.0f) {
        stepHeat = SDL_min(1.0f, (float)(SDL_GetTicksNS() - stepStart) / 500000000.0f);
        moving = true;
    }
    d = notesGoal + notesPull - notesScroll;
    if (SDL_fabsf(d) < 0.5f) {
        notesScroll = notesGoal + notesPull;
    } else {
        notesScroll += d * SDL_min(1.0f, dt * 16.0f);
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
        SDL_SetCursor(index >= 0 && index != BTN_HUB && index != BTN_FR_PANEL ? cursorHand : cursorArrow);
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
    if (optsOpen || langOpen || Button_At(x, y) >= 0) {
        return SDL_HITTEST_NORMAL;
    }
    if (notesHeight > notesView + 0.5f && x >= COL_X && x < SIDE_X - 24.0f && y >= BODY_TOP) {
        return SDL_HITTEST_NORMAL;
    }
    return SDL_HITTEST_DRAGGABLE;
}

static void Notes_Scroll(float amount) {
    notesGoal = Scroll_Edge(notesGoal + amount, notesHeight - notesView, &notesPull);
}

static bool Feed_Grab(float x, float y) {
    if (setup.step != STEP_NONE || install.active || notesHeight <= notesView + 0.5f || x < COL_X ||
        x >= SIDE_X - 24.0f || y < notesTop || y >= notesLow) {
        return false;
    }
    dragMode = x >= IN_X + TEXT_W - 20.0f && y >= thumbY && y < thumbY + thumbH ? 2 : 1;
    dragStart = y;
    dragFrom = notesGoal;
    SDL_CaptureMouse(true);
    return true;
}

static void Feed_Drag(float y) {
    float d = y - dragStart;

    if (dragMode == 2) {
        d *= (notesHeight - notesView) / SDL_max(1.0f, notesView - thumbH);
    } else {
        d = -d;
    }
    notesGoal = dragFrom;
    Notes_Scroll(d);
    notesScroll = notesGoal;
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
            autoUpdateOn = !autoUpdateOn;
            Settings_Save();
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
    liveLoaded = false;
    liveFailed = false;
    liveCount = 0;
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

static bool Play_Refused(float x, float y) {
    const button_t* b = &buttons[BTN_PLAY];

    return !b->visible && hubHeat <= 0.0f && !boxOpen && gameFound && !install.active && setup.step == STEP_NONE && !Update_Busy() &&
           !steamLaunch && x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h;
}

static void Lang_Pick(int id) {
    Lang_Use(id);
    langChosen = true;
    Settings_Save();
    Tray_Labels();
}

static bool Button_Press(int index) {
    bool wasOpts = optsOpen, wasLang = langOpen;

    optsOpen = false;
    langOpen = false;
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
    if (index >= BTN_FR_STEAM && index <= BTN_FR_PANEL) {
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

            Box_Show(&l->s, !l->club);
        }
        return false;
    }
    if (index >= BTN_INV_0 && index <= BTN_INV_LAST) {
        Fr_InviteSend(boxInviteId[index - BTN_INV_0]);
        return false;
    }
    if (index >= BTN_PLR_0 && index <= BTN_PLR_LAST) {
        if (index - BTN_PLR_0 < liveCount && Club_On()) {
            Hub_Open(HUB_PROFILE, livePlayers[index - BTN_PLR_0].steamId);
        }
        return false;
    }
    switch (index) {
        case BTN_ME: {
            char id[24], url[96];

            if (!Me_SteamId(id, sizeof(id))) {
                break;
            }
            if (Club_On()) {
                Hub_Open(HUB_PROFILE, id);
            } else {
                SDL_snprintf(url, sizeof(url), "https://steamcommunity.com/profiles/%s", id);
                SDL_OpenURL(url);
            }
            break;
        }
        case BTN_SEARCH:
            if (hubOpen && hubTab == HUB_SEARCH) {
                Hub_Close();
            } else {
                Hub_Open(HUB_SEARCH, NULL);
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
        case BTN_BOX_ADDR:
            Addr_Copy(boxServer.addr);
            break;
        case BTN_BOX_CLOSE:
        case BTN_VEIL:
            boxOpen = false;
            break;
        case BTN_LANG:
            langOpen = !wasLang;
            break;
        case BTN_OPTS:
            optsOpen = !wasOpts;
            if (optsOpen) {
                startupOn = Autostart_On();
                demosOn = Demos_On();
            }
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
                shakeAt[BTN_PLAY] = Anim_Now();
                Toast(T(TXT_TOAST_START));
            }
            break;
        case BTN_UPDATE:
            Update_Start();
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
    if (reportOpen) {
        Report_Key(key);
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
    if (optsOpen || langOpen) {
        optsOpen = false;
        langOpen = false;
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
        case SDLK_UP:
        case SDLK_DOWN:
            Notes_Scroll(key == SDLK_DOWN ? 72.0f : -72.0f);
            break;
        case SDLK_PAGEUP:
        case SDLK_PAGEDOWN:
            Notes_Scroll((key == SDLK_PAGEDOWN ? 1.0f : -1.0f) * (notesView - 48.0f));
            break;
        default:
            break;
    }
    return false;
}
