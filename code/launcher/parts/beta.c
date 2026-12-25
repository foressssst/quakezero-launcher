#define BETA_URL SITE "/api/qz/beta"
#define BETA_W 540.0f
#define BETA_H 278.0f
#define BETA_PAD 30.0f

enum { BETA_IDLE, BETA_SENDING, BETA_OK, BETA_BAD, BETA_NET };

static char betaText[24], betaSent[24], betaKey[24];
static int betaShown;
static bool betaTyping;
static SDL_AtomicInt betaState;
static SDL_Thread* betaThread;

static bool Beta_Ask(char* out, int size) {
    char body[64];
#ifdef LAUNCHER_SHOT
    const char* local = SDL_getenv("LAUNCHER_CANJE");

    if (local && local[0]) {
        SDL_strlcpy(out, local, (size_t)size);
        return local[0] == '{';
    }
#endif
    SDL_snprintf(body, sizeof(body), "{\"codigo\":\"%s\"}", betaSent);
    return Http_Post(BETA_URL, body, out, size);
}

static int SDLCALL Beta_Thread(void* unused) {
    char out[256], raw[64] = "";
    const char* key = Beta_Ask(out, sizeof(out)) ? Json_Value(out, "\"clave\"") : NULL;

    (void)unused;
    if (key) {
        Json_Text(key, raw, sizeof(raw));
    }
    SDL_SetAtomicInt(&betaState, !key ? BETA_NET : Beta_Code(raw, betaKey, sizeof(betaKey)) ? BETA_OK : BETA_BAD);
    Wake();
    return 0;
}

static bool Beta_Busy(void) {
    return SDL_GetAtomicInt(&betaState) != BETA_IDLE;
}

static void Beta_Send(void) {
    if (Beta_Busy()) {
        return;
    }
    if (!Beta_Code(betaText, betaSent, sizeof(betaSent))) {
        betaShown = BETA_BAD;
        return;
    }
    betaShown = BETA_IDLE;
    SDL_SetAtomicInt(&betaState, BETA_SENDING);
    betaThread = SDL_CreateThread(Beta_Thread, "beta", NULL);
    if (!betaThread) {
        SDL_SetAtomicInt(&betaState, BETA_IDLE);
        betaShown = BETA_NET;
    }
}

static void Beta_Open(void) {
    betaText[0] = '\0';
    betaShown = BETA_IDLE;
    betaOpen = true;
    boxOpen = false;
    Menus_Close();
}

static void Beta_Close(void) {
    if (!Beta_Busy()) {
        betaOpen = false;
    }
}

static bool Beta_Toggle(void) {
    if (!betaCode[0]) {
        Beta_Open();
        return false;
    }
    betaOff = !betaOff;
    if (betaOff && betaOver) {
        betaCode[0] = '\0';
        betaOff = false;
    }
    Settings_Save();
    checkPending = !Check_Again();
    return true;
}

static void Beta_Type(const char* text) {
    size_t n = SDL_strlen(betaText);

    if (Beta_Busy()) {
        return;
    }
    for (; *text && n < sizeof("QZ-XXXX-XXXX-XXXX") - 1; text++) {
        unsigned char c = (unsigned char)*text;

        if (c < 0x80 && (SDL_isalnum(c) || c == '-')) {
            betaText[n++] = (char)SDL_toupper(c);
        }
    }
    betaText[n] = '\0';
    betaShown = BETA_IDLE;
}

static void Beta_Paste(void) {
    char* clip = SDL_GetClipboardText();
    const char* start = clip ? SDL_strcasestr(clip, "QZ-") : NULL;

    if (clip && clip[0] && !Beta_Busy()) {
        betaText[0] = '\0';
        Beta_Type(start ? start : clip);
    }
    SDL_free(clip);
}

static void Beta_Key(SDL_Keycode key) {
    size_t n = SDL_strlen(betaText);
    bool ctrl = (SDL_GetModState() & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0;

    if (key == SDLK_ESCAPE) {
        Beta_Close();
    } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
        Beta_Send();
    } else if (key == SDLK_V && ctrl) {
        Beta_Paste();
    } else if (key == SDLK_BACKSPACE && n > 0 && !Beta_Busy()) {
        betaText[ctrl ? 0 : n - 1] = '\0';
        betaShown = BETA_IDLE;
    }
}

static void Beta_Press(int index) {
    if (index == BTN_BETA_CANCEL) {
        Beta_Close();
    } else if (index == BTN_BETA_PASTE) {
        Beta_Paste();
    } else if (index == BTN_BETA_GO) {
        Beta_Send();
    }
}

static void Beta_Poll(void) {
    int state = SDL_GetAtomicInt(&betaState);

    if (state != BETA_IDLE && state != BETA_SENDING) {
        SDL_WaitThread(betaThread, NULL);
        betaThread = NULL;
        SDL_SetAtomicInt(&betaState, BETA_IDLE);
        betaShown = state;
        if (state == BETA_OK) {
            SDL_strlcpy(betaCode, betaKey, sizeof(betaCode));
            betaOff = false;
            betaOpen = false;
            Settings_Save();
            checkPending = !Check_Again();
            Toast(T(TXT_CLOSED_BETA_ON));
        }
    }
    if (betaOpen && !SDL_TextInputActive(window)) {
        SDL_StartTextInput(window);
    } else if (!betaOpen && betaTyping && !findTyping && !reportOpen) {
        SDL_StopTextInput(window);
    }
    betaTyping = betaOpen;
}

static void Beta_Finish(void) {
    if (betaThread) {
        SDL_WaitThread(betaThread, NULL);
        betaThread = NULL;
        if (SDL_GetAtomicInt(&betaState) == BETA_OK) {
            SDL_strlcpy(betaCode, betaKey, sizeof(betaCode));
            betaOff = false;
            Settings_Save();
        }
    }
}

static void Draw_Beta(void) {
    float e = betaHeat * betaHeat * (3.0f - 2.0f * betaHeat);
    float x = (UI_W - BETA_W) * 0.5f, y = (UI_H - BETA_H) * 0.5f + (1.0f - e) * 16.0f;
    float left = x + BETA_PAD, width = BETA_W - BETA_PAD * 2.0f, fieldY = y + 124.0f, footY = y + BETA_H - 56.0f;
    const char* paste = T(TXT_CLOSED_BETA_PASTE);
    const char* go = T(TXT_CLOSED_BETA_GO);
    const char* cancel = T(TXT_REPORT_CANCEL);
    float field = width - Button_Width(paste) - 10.0f, goX = x + BETA_W - BETA_PAD - Button_Width(go);
    bool busy = Beta_Busy(), ready = betaOpen && !busy;
    const char* status = busy                      ? T(TXT_CLOSED_BETA_WAIT)
                         : betaShown == BETA_BAD   ? T(TXT_CLOSED_BETA_BAD)
                         : betaShown == BETA_NET   ? T(TXT_CLOSED_BETA_NET)
                                                   : NULL;
    char line[32];

    if (e <= 0.0f) {
        return;
    }
    slideFade = e;
    Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(COL_BLACK, 0.6f * e));
    Draw_Dialog(x, y, BETA_W, BETA_H);
    Draw_Strip(x, y, BETA_W, COL_P2);
    Draw_Caps(FONT_PANEL, left, y + HEAD_H * 0.5f, COL_WHITE, T(TXT_CLOSED_BETA), TRACK_HEAD);
    Draw_Wrapped(FONT_BODY, left, y + 66.0f, width, 24.0f, COL_W85, T(TXT_CLOSED_BETA_ASK));
    Report_Field(BTN_BETA_FIELD, left, fieldY, field, BOX_BTN_H, betaOpen);
    SDL_snprintf(line, sizeof(line), "%s%s", betaText, ready ? "|" : "");
    if (!betaText[0]) {
        Draw_Text(FONT_BODY, left + 18.0f, Text_Mid(FONT_BODY, fieldY + BOX_BTN_H * 0.5f), COL_W40, "QZ-XXXX-XXXX-XXXX", -1);
    }
    Draw_Text(FONT_BODY, left + 14.0f, Text_Mid(FONT_BODY, fieldY + BOX_BTN_H * 0.5f), COL_WHITE, line, -1);
    Draw_Button(BTN_BETA_PASTE, left + field + 10.0f, fieldY, paste, false, ready);
    if (status) {
        Draw_Text(FONT_BODY, left, Text_Mid(FONT_BODY, fieldY + BOX_BTN_H + 18.0f), busy ? COL_W70 : COL_WHITE, status, -1);
    }
    Draw_Hair(left, y + BETA_H - 74.0f, width, COL_RING);
    Draw_Button(BTN_BETA_GO, goX, footY, go, true, ready);
    Draw_Button(BTN_BETA_CANCEL, goX - 10.0f - Button_Width(cancel), footY, cancel, false, ready);
    if (!betaOpen) {
        Buttons_Hide(BTN_BETA_FIELD, BTN_BETA_CANCEL);
    }
    slideFade = 1.0f;
}
