#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../zlib/zlib.h"
#include "../libs/stb/stb_truetype.h"
#define VK_NO_PROTOTYPES
#include "../renderercommon/vulkan/vulkan_core.h"
#include "launcher_steam.h"
#include "launcher_security.h"
#include "launcher_art.h"
#include "launcher_locales.h"
#include "launcher_commands.h"
#include "launcher_season.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#define COBJMACROS
#include <windows.h>
#include <winioctl.h>
#include <winhttp.h>
#include <dwmapi.h>
#include <objbase.h>
#include <shobjidl.h>
#include <shlguid.h>
#include <shlobj.h>
#include <tlhelp32.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/file.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <limits.h>
#include <mach-o/dyld.h>
#endif

#ifndef PRODUCT_VERSION
#define PRODUCT_VERSION "dev"
#endif

#if defined(_M_ARM64) || defined(__aarch64__)
#define GAME_ARCH "arm64"
#define PACKAGE_ARCH "arm64"
#elif defined(_M_X64) || defined(__x86_64__)
#define GAME_ARCH "x86_64"
#ifdef _WIN32
#define PACKAGE_ARCH "x64"
#else
#define PACKAGE_ARCH "x86_64"
#endif
#else
#define GAME_ARCH "x86"
#define PACKAGE_ARCH "x86"
#endif

#ifdef _WIN32
#define GAME_EXT ".exe"
#define LIB_EXT ".dll"
#define PACKAGE_OS "windows"
#define LINK_NAME "Quake Zero.lnk"
#define OLD_LINK_NAMES "ioquakezero.lnk", "ioquakelive.lnk"
#elif defined(__APPLE__)
#define GAME_EXT ""
#define LIB_EXT ".dylib"
#define PACKAGE_OS "macos"
#define LINK_NAME "Quake Zero"
#define OLD_LINK_NAMES "ioquakezero", "ioquakelive"
#else
#define GAME_EXT ""
#define LIB_EXT ".so"
#define PACKAGE_OS "linux"
#define LINK_NAME "quakezero.desktop"
#define OLD_LINK_NAMES "ioquakezero.desktop", "ioquakelive.desktop"
#endif

#define UI_W 1280
#define UI_H 720
#define UI_STEP 16.0f
#define UI_FILL_W 0.76f
#define UI_FILL_H 0.80f
#define UI_GROW 1.35f
#define ART_SNAP 1.04f
#define FONT_SHIFTS 4
#define EXTRA_MAX 2048
#define EXTRA_SLOTS 4096
#define EXTRA_PAGES 4
#define EXTRA_SIDE 1024
#define NAME_RUNES 96
#define TEXT_INK 0.7f
#define TEXT_INK_OUTFIT 0.42f
#define COL_WIDE 1160.0f
#define COL_LEFT ((UI_W - COL_WIDE) * 0.5f)
#define COL_W colW
#define COL_X colX
#define IN_X (COL_X + 24.0f)
#define LOGO_X (COL_LEFT + 20.0f)
#define TOP_MID 31.0f
#define BAR_H 62.0f
#define BAR_R 14.0f
#define CTRL_R (COL_LEFT + COL_WIDE - 9.0f)
#define VIG_W 160
#define VIG_H 90
#define VIG_BASE 0.30f
#define VIG_EDGE 0.45f
#define FALL_H 150.0f
#define FALL_A 0.7f
#define FALL_STEPS 8
#define SINK_TOP 430.0f
#define SINK_BOTTOM 516.0f
#define CTRL_W 44.0f
#define CTRL_H 36.0f
#define CTRL_Y (TOP_MID - CTRL_H * 0.5f)
#define PANEL_LOW 300.0f
#define PANEL_HIGH 80.0f
#define PANEL_Y panelTop
#define HEAD_H 48.0f
#define BODY_TOP (PANEL_Y + HEAD_H)
#define SIDE_W 360.0f
#define SIDE_X (COL_X + COL_W - 24.0f - SIDE_W)
#define TEXT_W (SIDE_X - 48.0f - IN_X)
#define PANEL_END UI_H

#define PLAY_H 52.0f
#define PLAY_Y (PANEL_END - 24.0f - PLAY_H)
#define BUTTON_R 8.0f
#define PANEL_R 16.0f
#define ROW_R 8.0f
#define SHAPE_MAX 72
#define LOGO 28.0f
#define MORE_ICON 18.0f
#define ITEM_R 6.0f
#define MENU_PAD 6.0f
#define NOTES_LINE 24.0f
#define CHECK_ICON 16.0f
#define CLOSE_ICON 12.0f
#ifdef _WIN32
#define OPTS_ROWS 12
#else
#define OPTS_ROWS 10
#endif
#define OPTS_ACTIONS 6
#define CMD_GROUPS 9
#define CMD_ROW 60.0f
#define OPTS_W 320.0f
#define OPTS_ROW 40.0f
#define OPTS_GAP 9.0f
#define OPTS_X (COL_LEFT + COL_WIDE - OPTS_W)
#define OPTS_Y (BAR_H + 8.0f)
#define OPTS_H (OPTS_ROW * OPTS_ROWS + MENU_PAD * 2.0f + OPTS_GAP)
#define LANG_W 196.0f
#define LANG_X (COL_LEFT + COL_WIDE - LANG_W)
#define LANG_H (OPTS_ROW * LANG_COUNT + MENU_PAD * 2.0f)
#define GEAR_ICON 16.0f
#define SEARCH_ICON 17.0f
#define SRV_MAX 40
#define SRV_SLOTS 12
#define SHOT_MAX 48
#define LIST_W (COL_W - 64.0f)
#define MODE_X (IN_X + 560.0f)
#define THUMB_W 64.0f
#define SIDE_ROWS 3
#define SIDE_ROW_H 66.0f
#define SIDE_GAP 6.0f
#define STEAM_ICON 17.0f
#define DISCORD_ICON 17.0f
#define SEAL_ICON 15.0f
#define BOX_SEAL 18.0f
#define ANIM_MAX 4
#define ART_PAD 10.0f
#define SIDE_LINE 17.0f
#define SIDE_THUMB_W 52.0f
#define SIDE_THUMB_H 38.0f
#define LOCAL_MAX 512
#define LOCAL_ROW 56.0f
#define BOX_W 600.0f
#define BOX_R 14.0f
#define COVER_H 184.0f
#define BOX_BTN_H 40.0f
#define BOX_FOOT 84.0f
#define BOX_ROW 34.0f
#define REPORT_IMAGES 4
#define REPORT_CHECKS 5
#define LIVE_MAX 64
#define PIC_MAX 512
#define PIC_JOBS 32
#define PIC_WORKERS 8
#define PIC_BYTES 0x80000
#define FLAG_SIDE 22.0f
#define CLAN_IMAGE "https://www.quakeclub.com/_next/image?url="
#define CLAN_DEFAULT "/clans-avatars/clan-default.png"
#define CLAN_DEFAULT_URL "https://www.quakeclub.com/clans-avatars/clan-default.png"
#define LIVE_API "https://www.quakeclub.com/api/server-live/"
#define SITE_SERVER "https://www.quakeclub.com/browser/"
#define SITE "https://www.quakeclub.com"
#define PRO_W 560.0f
#define PRO_COVER 132.0f
#define PRO_AVATAR 92.0f
#define PRO_TILE_H 70.0f
#define PRO_TEXT 0x40000
#define HUB_X COL_X
#define HUB_W COL_W
#define HUB_Y PANEL_HIGH
#define HUB_BODY (HUB_Y + HEAD_H)
#define HUB_IN (HUB_X + 24.0f)
#define HUB_CW (HUB_W - 48.0f)
#define HUB_PAD 24.0f
#define HUB_SECTION 40.0f
#define HUB_R 16.0f
#define HUB_MODES 8
#define HUB_SEASONS 3
#define HUB_RANK_MODES 5
#define HUB_ELO_MAX 400
#define HUB_RECENT 5
#define HUB_PAGE 30
#define HUB_MEN 32
#define HUB_RANK_PAGE 50
#define RANK_ROW 32.0f
#define HUB_DEMO_PAGE 40
#define HUB_DEMO_MINI 5
#define HUB_DEMO_MODES 6
#define DEMO_ROW 56.0f
#define SRV_ROW 44.0f
#define SRV_MODES 7
#define DEMO_DAY 40.0f
#define HUB_ROWS 128
#define HUB_TEXT 0x40000
#define HUB_CLAN_MAX 100
#define HUB_CLAN_MEN 64
#define HUB_CLAN_GAMES 12
#define HUB_FOUND_MAX 20
#define CLAN_ROW 32.0f
#define ROSTER_ROW 40.0f
#define FIND_MIN 2
#define FIND_WAIT_MS 300
#define HUB_CHART_PTS 1100
#define TRACK_HEAD 1.6f
#define TRACK_CAPS 1.5f
#define TRACK_BUTTON 1.2f
#define TRACK_NAV 1.4f
#define NAV_ITEMS 7
#define NAV_GAP 24.0f
#define NAV_X (LOGO_X + 212.0f)
#define NAV_PILL 12.0f
#define FARO_DY 13.0f
#define PULL_MAX 40.0f
#define ROLL_MAX 64
#define TOAST_MAX 4
#define TOAST_H 42.0f
#define TOAST_LIFE 4.0f
#define FR_W 300.0f
#define FR_X (COL_LEFT + COL_WIDE - FR_W)
#define FR_Y cardTop
#define FR_H (UI_H - FR_Y)
#define FR_HEAD HEAD_H
#define FR_ROW 50.0f
#define FR_ROW_GAME 68.0f
#define FR_SECTION 30.0f
#define FR_GAP 6.0f
#define FR_AVATAR 32.0f
#define FR_ROWS 48
#define FR_SPOTS 512
#define FR_SPOT_EVERY 45000
#define FR_SAMPLE_ID 76561199990000000ull
#define BOX_INVITES 16

#define STABLE_API "https://api.github.com/repos/foressssst/quakezero/releases/latest"
#define BETA_API "https://api.github.com/repos/foressssst/quakezero/releases?per_page=1"
#define TAG_API "https://api.github.com/repos/foressssst/quakezero/releases/tags/v"
#define NOTES_URL "https://github.com/foressssst/quakezero/releases/download/"
#define SERVERS_API "https://www.quakeclub.com/api/servers-status"
#define STORE_URL "steam://store/282440"
#define RELEASE_PAGE "https://github.com/foressssst/quakezero/releases/tag/"
#define PACKAGE "quakezero-" PACKAGE_OS "-" PACKAGE_ARCH ".zip"
#define PACKAGE_NOTE "quakezero "
#define PART_NAME "quakezero-download.part"
#define BASE_DIR "baseqz"
#define BASE_LEGACY "baseq3"
#ifdef __APPLE__
#define SELF_APP "quakezero-launcher.app"
#define SELF_APP_LEGACY "ioquakelive-launcher.app"
#define SELF_NAME SELF_APP "/Contents/MacOS/quakezero-launcher"
#define SELF_LEGACY SELF_APP_LEGACY "/Contents/MacOS/ioquakelive-launcher"
#define GAME_NAME "quakezero.app/Contents/MacOS/quakezero"
#define GAME_LEGACY "ioquakelive.app/Contents/MacOS/ioquakelive"
#define PAK_OURS "quakezero.app/Contents/Resources/" BASE_DIR "/pak01.pk3"
#define PAK_CODE "quakezero.app/Contents/Resources/" BASE_DIR "/qzbin.pk3"
#else
#define SELF_NAME "quakezero-launcher" GAME_EXT
#define SELF_LEGACY "ioquakelive-launcher" GAME_EXT
#define SELF_WIDE L"quakezero-launcher.exe"
#define SELF_WIDE_LEGACY L"ioquakelive-launcher.exe"
#define GAME_NAME "quakezero." GAME_ARCH GAME_EXT
#define GAME_LEGACY "ioquakelive." GAME_ARCH GAME_EXT
#define PAK_OURS BASE_DIR "/pak01.pk3"
#define PAK_CODE BASE_DIR "/qzbin.pk3"
#endif
#define VULKAN_NAME "quakezero-vulkan." GAME_ARCH GAME_EXT
#define VULKAN_LEGACY "ioquakelive-vulkan." GAME_ARCH GAME_EXT
#define BIN_DIR "bin/"
#define GUIDE_ROW 56.0f
#define GUIDE_STEPS 4
#define MARK_HEAD 24.0f
#define FIELD_H 44.0f
#define PAK_BOX_H 168.0f
#ifdef _WIN32
#define PAK_EXAMPLE "C:/Program Files (x86)/Steam/steamapps/common/Quake Live/baseq3"
#elif defined(__APPLE__)
#define PAK_EXAMPLE "Steam/steamapps/common/Quake Live/baseq3"
#else
#define PAK_EXAMPLE "~/.local/share/Steam/steamapps/common/Quake Live/baseq3"
#endif
#define FILES_ROOT "https://pub-ad23407a3c15497799842a38688c8ab4.r2.dev/"
#define STABLE_MIRROR FILES_ROOT "launcher/release-latest.json"
#define BETA_MIRROR FILES_ROOT "launcher/release-beta.json"

#define FOLDER_NAME "quakezero"
#define ZIP_TAIL (65536 + 22)
#define ZIP_BLOCK 0x10000
#define PAK_GAME "baseqz/pak00.pk3"
#define ART_CUSTOM "baseqz/launcher.jpg"
#define OPEN_FILE "quakezero-abrir.txt"
#define OPEN_NAME 112
#define PAK_MAX_FILE 0x4000000
#define HTTP_MAX 0x40000
#define NOTES_MAX 65536
#define PAK_GAME_SIZE 962052238
#define COPY_BLOCK 0x100000

#define COL_BLACK 0x000000FF
#define COL_PURE 0xFFFFFFFF
#define COL_PAGE 0x1A1815FF
#define COL_P1 0x2F2B27FF
#define COL_P2 0x393531FF
#define COL_P3 0x44403BFF
#define COL_P4 0x4F4A42FF
#define COL_WHITE 0xF2F0E9FF
#define COL_W85 0xF2F0E9E6
#define COL_W70 0xA5A199FF
#define COL_W40 0xA5A19999
#define COL_DOT 0x7A766FFF
#define COL_INK 0x141310FF
#define COL_OK 0x5DB872FF
#define COL_MAL 0xDC5C54FF
#define COL_LINE 0x58534CFF
#define COL_GOLD 0xC8A95FFF
#define COL_RED 0xD65A52FF
#define COL_BLUE 0x4D86D9FF
#define COL_HUSH 0x00000066
#define COL_RING 0xFFFFFF14
#define COL_SHADE 0x00000008

enum { CHECK_RUNNING, CHECK_DONE, CHECK_FAILED };
enum {
    FONT_PLAY,
    FONT_BRAND,
    FONT_PANEL,
    FONT_HEAD,
    FONT_TEXT,
    FONT_BODY,
    FONT_SCORE,
    FONT_SMALL,
    FONT_SMALLB,
    FONT_BOXNAME,
    FONT_BOXBTN,
    FONT_TINY,
    FONT_SV_NAME,
    FONT_SV_SCORE,
    FONT_SV_HEAD,
    FONT_SV_LIST,
    FONT_SV_META,
    FONT_SV_COUNT,
    FONT_SV_OF,
    FONT_SV_SIDE,
    FONT_SV_MAP,
    FONT_NAV,
    FONT_HUB_NAME,
    FONT_HUB_TITLE,
    FONT_HUB_DATA,
    FONT_HUB_TAB,
    FONT_HUB_SEASON,
    FONT_HUB_SECTION,
    FONT_HUB_ASIDE,
    FONT_HUB_LABEL,
    FONT_HUB_FIGURE,
    FONT_HUB_BIO,
    FONT_HUB_AXIS,
    FONT_HUB_WEAPON,
    FONT_HUB_DATO,
    FONT_HUB_RESULT,
    FONT_HUB_MAPLINE,
    FONT_HUB_MONO,
    FONT_HUB_PAGE,
    FONT_HUB_NUM,
    FONT_HUB_NUMB,
    FONT_HUB_RIVAL,
    FONT_HUB_MARK,
    FONT_HUB_GLOBE,
    FONT_HUB_GLOBEB,
    FONT_HUB_LINK,
    FONT_HUB_RANKNAME,
    FONT_HUB_RANKNUM,
    FONT_HUB_RANKSTAT,
    FONT_HUB_MANNAME,
    FONT_HUB_SCORE,
    FONT_HUB_INITIAL,
    FONT_COUNT
};
#define FONT_HUB_FIRST FONT_HUB_NAME
enum { FACE_TEXT, FACE_BOLD, FACE_DISPLAY, FACE_REGULAR, FACE_MEDIUM, FACE_STRONG, FACE_COUNT };
enum { LINE_BLANK, LINE_HEAD, LINE_BULLET, LINE_TEXT };
enum { VULKAN_PROBING, VULKAN_USABLE, VULKAN_MISSING };
#define VULKAN_CHECK "--vulkan-check"
enum { LANG_ES, LANG_EN, LANG_PT, LANG_RU, LANG_DE, LANG_ZH, LANG_JA, LANG_COUNT };
enum {
    BTN_PLAY,
    BTN_UPDATE,
    BTN_CRASH,
    BTN_SERVERS,
    BTN_REND_0,
    BTN_REND_1,
    BTN_NEXT,
    BTN_ALT,
    BTN_BACK,
    BTN_OPT_A,
    BTN_OPT_B,
    BTN_OPT_C,
    BTN_OPT_D,
    BTN_ME,
    BTN_SEARCH,
    BTN_DISCORD,
    BTN_LANG,
    BTN_OPTS,
    BTN_MIN,
    BTN_CLOSE,
    BTN_NAV_0,
    BTN_NAV_LAST = BTN_NAV_0 + NAV_ITEMS - 1,
    BTN_MENU_0,
    BTN_MENU_LAST = BTN_MENU_0 + OPTS_ROWS - 1,
    BTN_LANG_0,
    BTN_LANG_LAST = BTN_LANG_0 + LANG_COUNT - 1,
    BTN_SIDE_0,
    BTN_SIDE_LAST = BTN_SIDE_0 + SIDE_ROWS - 1,
    BTN_PLR_0,
    BTN_PLR_LAST = BTN_PLR_0 + LIVE_MAX - 1,
    BTN_INV_0,
    BTN_INV_LAST = BTN_INV_0 + BOX_INVITES - 1,
    BTN_CONNECT,
    BTN_SEE_SERVER,
    BTN_INVITE,
    BTN_BOX_CLOSE,
    BTN_BOX_ADDR,
    BTN_BOX,
    BTN_VEIL,
    BTN_HUB_CLOSE,
    BTN_HUB_SITE,
    BTN_HUB_MODE_0,
    BTN_HUB_SEASON_0 = BTN_HUB_MODE_0 + HUB_MODES + 2,
    BTN_HUB_SUB_0 = BTN_HUB_SEASON_0 + HUB_SEASONS,
    BTN_HUB_ALL = BTN_HUB_SUB_0 + 4,
    BTN_HUB_RANKLINK,
    BTN_HUB_PREV,
    BTN_HUB_NEXT,
    BTN_HUB_BACK,
    BTN_HUB_DEMOS_ALL,
    BTN_HUB_FOLDER,
    BTN_SRV_SORT_0,
    BTN_SRV_SORT_LAST = BTN_SRV_SORT_0 + 3,
    BTN_HUB_ROW_0,
    BTN_HUB = BTN_HUB_ROW_0 + HUB_ROWS,
    BTN_FR_STEAM,
    BTN_FR_FOLD,
    BTN_FR_JOIN_0,
    BTN_FR_ROW_0 = BTN_FR_JOIN_0 + FR_ROWS,
    BTN_FR_INV_0 = BTN_FR_ROW_0 + FR_ROWS,
    BTN_FR_PANEL = BTN_FR_INV_0 + FR_ROWS,
    BTN_REPORT_TEXT,
    BTN_REPORT_NAME,
    BTN_REPORT_ATTACH,
    BTN_REPORT_RECENT,
    BTN_REPORT_IMG_0,
    BTN_REPORT_CHK_0 = BTN_REPORT_IMG_0 + REPORT_IMAGES,
    BTN_REPORT_PREVIEW = BTN_REPORT_CHK_0 + REPORT_CHECKS,
    BTN_REPORT_SEND,
    BTN_REPORT_CANCEL,
    BTN_COUNT
};
enum { STEP_NONE, STEP_FILES, STEP_SETTINGS, STEP_DEMOS, STEP_PREFS };
enum { KIND_CONFIG, KIND_HUD, KIND_DEMOS, KIND_COUNT };
enum { JOB_SCAN, JOB_FILES, JOB_SETTINGS, JOB_DEMOS, JOB_INSTALL, JOB_UPDATE, JOB_REPAIR };
enum { RUN_IDLE, RUN_BUSY, RUN_OK, RUN_FAIL };
enum { FAIL_NONE, FAIL_FOLDER, FAIL_NET, FAIL_FILE, FAIL_BUSY };
enum { PHASE_DOWNLOAD, PHASE_INSTALL };
#define X(id) id,
enum {
#include "launcher_text_ids.h"
    TXT_COUNT
};
#undef X

typedef struct {
    int ax, ay, w, h, ox, oy;
} cell_t;

typedef struct {
    cell_t cells[FONT_SHIFTS];
    float advance;
    bool color;
} glyph_t;

typedef struct {
    SDL_Texture* tex;
    glyph_t glyphs[224];
    float ascent;
    float height;
    float cap;
    float scale;
    float em;
    int face;
} font_t;

typedef struct {
    Uint32 cp;
    int font;
    int page;
    glyph_t glyph;
} extra_t;

typedef struct {
    const char* file;
    bool bold;
    bool tried;
    unsigned char* data;
    stbtt_fontinfo info;
} fallback_t;

typedef struct {
    Uint32 cp;
    Uint32 col;
} nameRune_t;

typedef struct {
    float x, y, w, h;
    bool visible;
} button_t;

typedef struct {
    SDL_Texture* tex;
    int w, h;
} image_t;

typedef struct {
    float x[SHAPE_MAX], y[SHAPE_MAX], mx[SHAPE_MAX], my[SHAPE_MAX];
    int n;
} shape_t;

typedef struct {
    SDL_Vertex v[SHAPE_MAX * 4 + 8];
    int idx[SHAPE_MAX * 12 + 24];
    int nv, ni;
} mesh_t;

typedef struct {
    int step;
    bool found, picked, canLink, failed, wrongFile, share;
    bool want[2];
    char ql[1024];
    char pak[1024];
    char user[1024];
    int count[KIND_COUNT];
    Sint64 bytes[KIND_COUNT];
} setup_t;

typedef struct {
    const char* to;
    int kind;
    int depth;
    bool link;
    bool ok;
} walk_t;

typedef struct {
    bool active, local, adopt, done;
    int fail;
    char dir[1024];
    char zip[1024];
    char have[32];
} install_t;

typedef struct {
    char version[32];
    char url[512];
    char hash[65];
    Sint64 size;
    bool unsignedYet;
} pack_t;

unsigned char* Launcher_DecodeJpeg(const unsigned char* data, unsigned long size, int* width, int* height, int denom);
extern const unsigned char launcherFontText[];
extern const unsigned char launcherFontBold[];
extern const unsigned char launcherFontDisplay[];
extern const unsigned char launcherFontRegular[];
extern const unsigned char launcherFontMedium[];
extern const unsigned char launcherFontStrong[];
extern const unsigned char launcherLogo[];
extern const unsigned int launcherLogoSize;
extern const unsigned char launcherSteam[];
extern const unsigned int launcherSteamSize;
extern const unsigned char launcherDiscord[];
extern const unsigned int launcherDiscordSize;
extern const unsigned char launcherSeal[];
extern const unsigned int launcherSealSize;
extern const char launcherFlagCodes[];
extern const unsigned int launcherFlagEnds[];
extern const unsigned char launcherFlags[];

static SDL_Window* window;
static SDL_Renderer* renderer;
static image_t hero, heroSoft, shade, logo, iconMore, iconCheck, iconSlash, iconGear, iconSteam, iconDiscord, iconPlay, iconSeal, iconSearch;
static float artX, artY, artMidX, artMidY, artGoalX, artGoalY;
static float uiScale = 1.0f;
static const float artBox[4] = {-12.0f, -26.0f, UI_W + 24.0f, UI_H + 24.0f};
static const char* basePath = "";
static font_t fonts[FONT_COUNT];
static bool fontsReady;
static stbtt_fontinfo faceInfo[FACE_COUNT];
static extra_t extras[EXTRA_MAX];
static Uint16 extraSlots[EXTRA_SLOTS];
static SDL_Texture* extraPages[EXTRA_PAGES];
static int extraCount, extraPageCount, extraX, extraY, extraRow;
static fallback_t fallbacks[] = {
#if defined(_WIN32)
    {"segoeui.ttf", false}, {"segoeuib.ttf", true}, {"seguisym.ttf", false}, {"YuGothM.ttc", false}, {"YuGothB.ttc", true},
    {"malgun.ttf", false},  {"malgunbd.ttf", true}, {"msyh.ttc", false},     {"msyhbd.ttc", true},  {"Nirmala.ttc", false},
    {"LeelawUI.ttf", false}, {"ebrima.ttf", false}, {"gadugi.ttf", false},   {"seguihis.ttf", false}, {"cambria.ttc", false},
    {"seguiemj.ttf", false},
#elif defined(__APPLE__)
    {"/System/Library/Fonts/Supplemental/Arial.ttf", false},
    {"/System/Library/Fonts/Supplemental/Arial Bold.ttf", true},
    {"/System/Library/Fonts/Supplemental/Arial Unicode.ttf", false},
    {"/System/Library/Fonts/Apple Symbols.ttf", false},
    {"/Library/Fonts/Arial Unicode.ttf", false},
    {"/System/Library/Fonts/PingFang.ttc", false},
    {"/System/Library/Fonts/Hiragino Sans GB.ttc", false},
    {"/System/Library/Fonts/ヒラギノ角ゴシック W3.ttc", false},
    {"/System/Library/Fonts/ヒラギノ角ゴシック W6.ttc", true},
#else
    {"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", false},
    {"/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", true},
    {"/usr/share/fonts/TTF/DejaVuSans.ttf", false},
    {"/usr/share/fonts/TTF/DejaVuSans-Bold.ttf", true},
    {"/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf", false},
    {"/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf", true},
    {"/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf", false},
    {"/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf", true},
    {"/usr/share/fonts/noto/NotoSans-Regular.ttf", false},
    {"/usr/share/fonts/noto/NotoSans-Bold.ttf", true},
    {"/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", false},
    {"/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc", true},
    {"/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc", false},
    {"/usr/share/fonts/noto-cjk/NotoSansCJK-Bold.ttc", true},
    {"/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc", false},
    {"/usr/share/fonts/google-noto-cjk/NotoSansCJK-Bold.ttc", true},
    {"/usr/share/fonts/truetype/noto/NotoSansSymbols2-Regular.ttf", false},
    {"/usr/share/fonts/noto/NotoSansSymbols2-Regular.ttf", false},
    {"/usr/share/fonts/truetype/noto/NotoSansSymbols-Regular.ttf", false},
    {"/usr/share/fonts/noto/NotoSansSymbols-Regular.ttf", false},
    {"/usr/share/fonts/truetype/noto/NotoSansMath-Regular.ttf", false},
    {"/usr/share/fonts/noto/NotoSansMath-Regular.ttf", false},
    {"/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf", false},
    {"/usr/share/fonts/google-droid-sans-fonts/DroidSansFallbackFull.ttf", false},
    {"/usr/share/fonts/truetype/wqy/wqy-microhei.ttc", false},
    {"/usr/share/fonts/wenquanyi/wqy-microhei/wqy-microhei.ttc", false},
#endif
};
static button_t buttons[BTN_COUNT];
static float heat[BTN_COUNT];
static SDL_Cursor* cursorArrow;
static SDL_Cursor* cursorHand;
static int hotButton = -1;
static float navLit[NAV_ITEMS], navX[NAV_ITEMS], navW[NAV_ITEMS], pillX = -1.0f, pillW;
static bool gameFound, vulkanFound, firstRun;
static int rendererHint = -1;
static int rendererPref = -1;
static SDL_AtomicInt vulkanState;
static char** gameArgs;
static int gameArgCount;
static float introHeat, notesLow, thumbY, thumbH, dragStart, dragFrom, textTrack;
static int dragMode;
static float notesHeat, notesScroll, notesGoal, notesHeight, notesView, notesTop, notesPull;
static float stepHeat = 1.0f, slideX, slideFade = 1.0f;
static float xfX, xfY, xfS = 1.0f, xfA = 1.0f, xfCX, xfCY;
typedef struct {
    Uint64 at;
    float top;
} wave_t;
static wave_t waveHub, waveSide;
static const wave_t* waveNow;
static int waveView = -1;
static bool waveReady, waveServers;
typedef struct {
    char key[48];
    float from, goal;
    Uint64 at;
} roll_t;
static roll_t rolls[ROLL_MAX];
static int rollCount;
static Uint64 rollUntil;
typedef struct {
    char text[128];
    Uint64 at;
    float y;
} toast_t;
static toast_t toasts[TOAST_MAX];
static bool checkAsked;
static Uint64 pressAt[BTN_COUNT], shakeAt[BTN_COUNT];
static int animIndex[ANIM_MAX], animCount;
static bool runePlain;
static int stepDir, stepFrom;
static float setupBodyEnd;
static Uint64 stepStart;
static float panelTop = PANEL_LOW;
static float colW = COL_WIDE, colX = COL_LEFT, cardTop = PANEL_LOW;
static bool slideClip;
static bool qlNameOn;
static bool optsOpen, betaChannel, startMinimized, startupOn, autoTried, prefStartup, prefBeta, prefShortcut, prefDemos, demosOn, checkPending, trayOnGame;
static bool autoUpdateOn = true;
static float optsHeat;
static char connectTo[64], demoTo[128], joinNow[64];
static char srvText[64];

typedef struct {
    const char* name;
    const char* def;
    const char* range;
    const char* text[LANG_COUNT];
    int group;
} command_t;

typedef struct {
    const char* name;
    const char* value;
    int tip;
} commandTip_t;

static char* cmdData;
static command_t* cmdList;
static int cmdCount, cmdGroup;
static bool cmdFailed;
static char cmdText[64];
static bool srvNoEmpty, srvNoFull, favSteamDone;
#define FAV_MAX 64
#define SRV_FAV_TAB (SRV_MODES + 2)
static char favAddr[FAV_MAX][48];
static int favCount;
static int srvPing, srvSort;
static Sint64 crashSeen, crashAt;
static bool reportOpen;
static Uint64 setupArmed;
static void Crash_Clear(void);
static const int srvPings[] = {0, 25, 50, 75, 100, 150, 200};
static SDL_Thread* checkThread;
typedef struct {
    char name[96], map[32], mode[64], addr[48];
    int players, max;
} server_t;
typedef struct {
    char map[32];
    image_t img, mini;
    float heat;
} shot_t;
typedef struct {
    char name[64], raw[96], avatar[160], country[4], clanTag[24], clanPic[160], steamId[24];
    int team, score;
    bool clan, qz;
} player_t;
typedef struct {
    char key[200];
    image_t img;
    float heat;
    Uint64 again;
    int tries;
    bool done;
} pic_t;
typedef struct {
    char steamId[24], raw[128], title[96], country[4], clanTag[24], clanName[96], avatar[200], banner[200], flag[200], thumb[200];
    Uint32 titleColor;
    int status, elo, rank, total, left, kind;
    float kd, lg, rg;
    bool clan, haveKd, haveLg, haveRg, linked;
} profile_t;
typedef struct {
    char key[200];
    unsigned char* data;
    size_t size;
} picNew_t;
typedef struct {
    char map[32];
    unsigned char* rgba;
    int w, h;
} shotNew_t;
static shot_t shots[SHOT_MAX];
static shotNew_t shotsNew[SHOT_MAX];
static char shotsTried[SHOT_MAX][32], shotsJob[SHOT_MAX][32];
static int shotCount, shotsNewCount, shotsNewNext, shotsTriedCount, shotsJobCount;
static SDL_AtomicInt shotsState;
static SDL_Thread* shotsThread;
static server_t servers[SRV_MAX], serversNext[SRV_MAX];
typedef struct {
    server_t s;
    char tags[128];
    char need[24];
    int ping, arena;
    bool club;
} listed_t;
static listed_t srvList[STEAMW_MAX];
static int srvCount, sidePick[SIDE_ROWS], sideCount, srvShown[48], srvShownCount;
static Uint64 srvAt;
static int serverCount, serversNextCount, serversTotal;
static SDL_AtomicInt serversState;
static SDL_Thread* serversThread;
static Uint64 serversWhen;
static bool serversLoaded, serversFailed;
static char serversText[65536];
static server_t boxServer;
static bool boxOpen, boxForeign, boxInvite, liveLoaded, liveFailed, liveAgain, liveNextForeign;
static Uint64 boxInviteId[BOX_INVITES], boxInvited[64];
static int boxInvitedCount;
static float boxHeat, boxGoal, boxView, boxMost, boxPull;
static player_t livePlayers[LIVE_MAX], liveNext[LIVE_MAX];
static int liveCount, liveNextCount, liveScore[2], liveNextScore[2], boxWant;
static char liveGame[24], liveNextGame[24], liveNextAddr[48];
static char liveText[65536];
static SDL_AtomicInt liveState;
static SDL_Thread* liveThread;
static pic_t pics[PIC_MAX];
static picNew_t picsNew[PIC_JOBS];
static char picsJob[PIC_JOBS][200];
static int picCount, picsJobCount;
static SDL_AtomicInt picsState;
static SDL_Thread* picsThread;
static Uint64 liveWhen;
static profile_t meProfile, meNext;
static SDL_AtomicInt meState;
static SDL_Thread* meThread;
static float boxClipTop, boxClipBottom;
static bool waitLock;
static bool movedNow;
#ifdef _WIN32
static HANDLE instanceLock;
#else
static int instanceLock = -1;
#endif
static bool notesDry;

static SDL_AtomicInt checkState;
static SDL_AtomicInt seasonRemote;
enum { SEASON_AUTO, SEASON_ON, SEASON_OFF };
static char httpText[HTTP_MAX];
static char latestTag[32];
static char latestVersion[32];
static bool updateAvailable;
static char latestNotes[NOTES_MAX];
static char langNotes[LANG_COUNT][NOTES_MAX];
static char notesFetched[NOTES_MAX];
static char notesNew[LANG_COUNT][NOTES_MAX];
static SDL_AtomicInt notesReady, checkAlive, checkStop;

static setup_t setup;
static int setupSaved;
static bool wrapPlain;
static SDL_AtomicInt jobRun, jobKb, jobStop, pickState, jobTotal, jobPhase, jobFail;
static SDL_Thread* jobThread;
static int jobKind;
static Sint64 jobBytes;
static install_t install;
static pack_t packLatest, packJob;
static char jobText[HTTP_MAX];
static char jobVersion[32];
static char installedVersion[32] = PRODUCT_VERSION;
static char selfPath[1024];
#ifdef __APPLE__
static char selfApp[1024];
static char appRoot[1024];
#endif
static char pickPath[1024];
static Sint64 userWhen;
static bool steamMissing, steamSignedIn;
static Uint64 steamChecked, steamLaunch, steamReady;

enum { FRG_QL, FRG_ONLINE, FRG_OFFLINE, FRG_COUNT };

typedef struct {
    Uint64 id;
    image_t img;
    float heat;
} frAvatar_t;

typedef struct {
    Uint64 id;
    char addr[48];
} frSpot_t;

static steamFriend_t frList[STEAMF_MAX];
static char frMeName[64];
static char frPlain[STEAMF_MAX][96];
static int frCount, frOrder[STEAMF_MAX], frVersion = -1, frOnline, frState, frAvatarCount, frGroupSize[FRG_COUNT];
static frAvatar_t frAvatars[STEAMF_MAX];
static frSpot_t frSpots[FR_SPOTS], frSpotsNext[FR_SPOTS];
static char frSpotAddrs[SRV_MAX][48];
static char frSpotText[65536];
static int frSpotCount, frSpotsNextCount, frSpotAddrCount;
static bool frSpotted[STEAMF_MAX];
static SDL_AtomicInt frSpotState;
static SDL_Thread* frSpotThread;
static Uint64 frSpotWhen, frCardWant, frRowId[FR_ROWS];
static bool frOpen, frFold = true, frSample, frForce, frCardInvite;
static Uint64 frProbeUntil;
static float frListGoal, frListView, frListPull, frListMost;
static bool Friends_Over(float x, float y);
static bool Fr_CanInvite(void);
static bool Fr_Addr(const char* s);
static float Box_Invite(float x, float y, float w, bool draw);
static float Box_Friends(float x, float y, float w, bool draw);
static void Fr_Enrich(void);
static int Live_Query(const char* addr, player_t* out, int max);
#ifdef _WIN32
static void Ping_Sockets(void);
#endif

static const char* textsLang[LANG_COUNT][TXT_COUNT];
static const char** texts = textsLang[LANG_ES];
static const char* const langCodes[LANG_COUNT] = {"es", "en", "pt", "ru", "de", "zh", "ja"};
static int lang = LANG_ES;
static bool langChosen, langOpen;
static float langHeat;
static image_t langFlags[LANG_COUNT];
static void Date_Text(char* out, size_t size, const char* pattern, int weekday, int day, int month, int year);

#define X(id) #id,
static const char* const textIds[TXT_COUNT] = {
#include "launcher_text_ids.h"
};
#undef X

#define T(id) texts[id]

static unsigned Rd16(const unsigned char* p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static unsigned Rd32(const unsigned char* p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}

static bool Pak_ReadAt(SDL_IOStream* io, Sint64 offset, void* out, size_t size) {
    return SDL_SeekIO(io, offset, SDL_IO_SEEK_SET) == offset && SDL_ReadIO(io, out, size) == size;
}

static unsigned char* Zip_Dir(SDL_IOStream* io, unsigned* count, unsigned* dirSize, char* note, size_t noteSize) {
    Sint64 total = SDL_GetIOSize(io);
    size_t tailSize = total < ZIP_TAIL ? (size_t)(total < 0 ? 0 : total) : ZIP_TAIL;
    unsigned char* tail = tailSize >= 22 ? malloc(tailSize) : NULL;
    unsigned char* dir = NULL;
    int i;

    if (note && noteSize) {
        note[0] = '\0';
    }
    if (!tail || !Pak_ReadAt(io, total - (Sint64)tailSize, tail, tailSize)) {
        free(tail);
        return NULL;
    }
    for (i = (int)tailSize - 22; i >= 0; i--) {
        if (Rd32(tail + i) == 0x06054b50) {
            break;
        }
    }
    if (i >= 0) {
        size_t n = Rd16(tail + i + 20);

        *count = Rd16(tail + i + 10);
        *dirSize = Rd32(tail + i + 12);
        if (note && noteSize) {
            n = SDL_min(n, tailSize - (size_t)i - 22);
            n = SDL_min(n, noteSize - 1);
            memcpy(note, tail + i + 22, n);
            note[n] = '\0';
        }
        if (*dirSize && *dirSize < PAK_MAX_FILE) {
            dir = malloc(*dirSize);
        }
        if (dir && !Pak_ReadAt(io, Rd32(tail + i + 16), dir, *dirSize)) {
            free(dir);
            dir = NULL;
        }
    }
    free(tail);
    return dir;
}

static unsigned char* Pak_Read(const char* pak, const char* name, size_t* outSize) {
    char path[1024];
    unsigned char local[30];
    unsigned char* dir;
    unsigned char* packed = NULL;
    unsigned char* out = NULL;
    unsigned char* p;
    SDL_IOStream* io;
    size_t nameLen = strlen(name);
    unsigned count = 0, dirSize = 0, method = 0, packedSize = 0, size = 0, header = 0, k;
    bool found = false;

    SDL_snprintf(path, sizeof(path), "%s%s", pak[0] == '/' || (pak[0] && pak[1] == ':') ? "" : basePath, pak);
    io = SDL_IOFromFile(path, "rb");
    if (!io && pak[0] != '/' && !(pak[0] && pak[1] == ':')) {
        SDL_snprintf(path, sizeof(path), "%s" BIN_DIR "%s", basePath, pak);
        io = SDL_IOFromFile(path, "rb");
    }
    if (!io) {
        return NULL;
    }
    dir = Zip_Dir(io, &count, &dirSize, NULL, 0);
    if (!dir) {
        SDL_CloseIO(io);
        return NULL;
    }
    p = dir;
    for (k = 0; k < count && p + 46 <= dir + dirSize && Rd32(p) == 0x02014b50; k++) {
        unsigned n = Rd16(p + 28);

        if (p + 46 + n > dir + dirSize) {
            break;
        }
        if (n == nameLen && !SDL_strncasecmp((const char*)p + 46, name, n)) {
            method = Rd16(p + 10);
            packedSize = Rd32(p + 20);
            size = Rd32(p + 24);
            header = Rd32(p + 42);
            found = true;
            break;
        }
        p += 46 + n + Rd16(p + 30) + Rd16(p + 32);
    }
    free(dir);
    if (found && size && size < PAK_MAX_FILE && packedSize < PAK_MAX_FILE && Pak_ReadAt(io, header, local, sizeof(local)) &&
        Rd32(local) == 0x04034b50) {
        packed = malloc(packedSize ? packedSize : 1);
        if (packed && Pak_ReadAt(io, (Sint64)header + 30 + Rd16(local + 26) + Rd16(local + 28), packed, packedSize)) {
            if (method == 0 && packedSize == size) {
                out = packed;
                packed = NULL;
            } else if (method == 8) {
                z_stream zs;

                memset(&zs, 0, sizeof(zs));
                out = malloc(size);
                if (out && inflateInit2(&zs, -MAX_WBITS) == Z_OK) {
                    int result;

                    zs.next_in = packed;
                    zs.avail_in = packedSize;
                    zs.next_out = out;
                    zs.avail_out = size;
                    result = inflate(&zs, Z_FINISH);
                    inflateEnd(&zs);
                    if (result != Z_STREAM_END) {
                        free(out);
                        out = NULL;
                    }
                } else {
                    free(out);
                    out = NULL;
                }
            }
        }
    }
    free(packed);
    SDL_CloseIO(io);
    if (out && outSize) {
        *outSize = size;
    }
    return out;
}

static unsigned char* Font_Raster(font_t* font, const stbtt_fontinfo* info, float pixels, bool em, int last, int* outH) {
    const int atlasW = 1024;
    float scale = em ? stbtt_ScaleForMappingEmToPixels(info, pixels) : stbtt_ScaleForPixelHeight(info, pixels);
    int ascent, descent, gap, c, s, x = 1, y = 1, rowH = 0, atlasH;
    unsigned char* alpha;

    stbtt_GetFontVMetrics(info, &ascent, &descent, &gap);
    font->scale = scale;
    font->em = scale * (float)(info->data[info->head + 18] << 8 | info->data[info->head + 19]);
    font->ascent = ascent * scale;
    font->height = (ascent - descent + gap) * scale;
    for (c = 32; c <= last; c++) {
        glyph_t* g = &font->glyphs[c - 32];
        int index = stbtt_FindGlyphIndex(info, c);
        int advance, bearing;

        stbtt_GetGlyphHMetrics(info, index, &advance, &bearing);
        g->advance = advance * scale;
        for (s = 0; s < FONT_SHIFTS; s++) {
            cell_t* cell = &g->cells[s];
            int x0, y0, x1, y1;

            stbtt_GetGlyphBitmapBoxSubpixel(info, index, scale, scale, (float)s / FONT_SHIFTS, 0.0f, &x0, &y0, &x1, &y1);
            cell->w = x1 - x0;
            cell->h = y1 - y0;
            cell->ox = x0;
            cell->oy = y0;
            if (x + cell->w + 1 > atlasW) {
                x = 1;
                y += rowH + 1;
                rowH = 0;
            }
            cell->ax = x;
            cell->ay = y;
            x += cell->w + 1;
            if (cell->h > rowH) {
                rowH = cell->h;
            }
        }
    }
    font->cap = (float)-font->glyphs['H' - 32].cells[0].oy;
    atlasH = y + rowH + 1;
    alpha = calloc((size_t)atlasW, (size_t)atlasH);
    if (!alpha) {
        return NULL;
    }
    for (c = 32; c <= last; c++) {
        glyph_t* g = &font->glyphs[c - 32];
        int index = stbtt_FindGlyphIndex(info, c);

        for (s = 0; s < FONT_SHIFTS; s++) {
            const cell_t* cell = &g->cells[s];

            if (cell->w > 0 && cell->h > 0) {
                stbtt_MakeGlyphBitmapSubpixel(info, alpha + (size_t)cell->ay * atlasW + cell->ax, cell->w, cell->h, atlasW, scale, scale,
                                          (float)s / FONT_SHIFTS, 0.0f, index);
            }
        }
    }
    *outH = atlasH;
    return alpha;
}

static unsigned char Glyph_Ink(int face, unsigned char a) {
    static unsigned char ink[2][256];
    static bool ready;

    if (!ready) {
        int i;

        for (i = 0; i < 256; i++) {
            ink[0][i] = (unsigned char)(SDL_powf((float)i / 255.0f, TEXT_INK) * 255.0f + 0.5f);
            ink[1][i] = (unsigned char)(SDL_powf((float)i / 255.0f, TEXT_INK_OUTFIT) * 255.0f + 0.5f);
        }
        ready = true;
    }
    return ink[face >= FACE_DISPLAY][a];
}

static bool Font_Upload(font_t* font, unsigned char* alpha, int atlasH) {
    const int atlasW = 1024;
    SDL_Surface* surface;
    int i;

    surface = SDL_CreateSurface(atlasW, atlasH, SDL_PIXELFORMAT_RGBA32);
    if (!surface) {
        free(alpha);
        return false;
    }
    for (i = 0; i < atlasH; i++) {
        Uint8* row = (Uint8*)surface->pixels + (size_t)i * surface->pitch;
        int j;

        for (j = 0; j < atlasW; j++) {
            row[j * 4 + 0] = 255;
            row[j * 4 + 1] = 255;
            row[j * 4 + 2] = 255;
            row[j * 4 + 3] = Glyph_Ink(font->face, alpha[(size_t)i * atlasW + j]);
        }
    }
    free(alpha);
    font->tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (!font->tex) {
        return false;
    }
    SDL_SetTextureBlendMode(font->tex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(font->tex, SDL_SCALEMODE_NEAREST);
    return true;
}

static bool Font_Bake(font_t* font, const stbtt_fontinfo* info, float pixels, bool em) {
    int h = 0;
    unsigned char* alpha = Font_Raster(font, info, pixels, em, 255, &h);

    return alpha && Font_Upload(font, alpha, h);
}

static const float fontSizes[FONT_COUNT] = {19.0f, 19.0f, 20.0f, 18.0f, 18.0f, 17.0f, 38.0f, 15.0f, 16.0f, 18.0f,
                                            17.0f, 11.0f, 12.5f, 13.0f, 11.0f, 14.0f, 10.0f, 14.0f, 12.0f, 11.0f, 12.0f,
                                         14.0f, 30.0f, 14.0f, 12.0f, 16.0f, 13.0f, 20.0f, 12.0f, 10.5f, 28.0f, 15.0f, 10.0f, 11.0f, 13.0f, 15.0f, 11.5f, 10.0f, 26.0f, 14.0f, 14.0f, 12.0f, 10.0f, 12.0f, 13.0f, 13.0f, 14.875f, 14.875f, 11.0f, 13.0f, 68.0f, 40.0f};
static const int fontFaces[FONT_COUNT] = {FACE_DISPLAY, FACE_DISPLAY, FACE_DISPLAY, FACE_BOLD,    FACE_TEXT,    FACE_TEXT,    FACE_DISPLAY,
                                         FACE_TEXT,    FACE_BOLD,    FACE_DISPLAY, FACE_DISPLAY, FACE_DISPLAY, FACE_STRONG,  FACE_STRONG,
                                         FACE_STRONG,  FACE_REGULAR, FACE_MEDIUM,  FACE_DISPLAY, FACE_REGULAR, FACE_DISPLAY, FACE_DISPLAY,
                                        FACE_DISPLAY, FACE_STRONG, FACE_STRONG, FACE_DISPLAY, FACE_STRONG, FACE_STRONG, FACE_DISPLAY, FACE_STRONG, FACE_STRONG, FACE_STRONG, FACE_TEXT, FACE_TEXT, FACE_STRONG, FACE_TEXT, FACE_STRONG, FACE_DISPLAY, FACE_MEDIUM, FACE_DISPLAY, FACE_TEXT, FACE_BOLD, FACE_DISPLAY, FACE_DISPLAY, FACE_TEXT, FACE_BOLD, FACE_DISPLAY, FACE_REGULAR, FACE_DISPLAY, FACE_REGULAR, FACE_DISPLAY, FACE_STRONG, FACE_STRONG};

static void Fonts_Load(void) {
    static const unsigned char* const data[FACE_COUNT] = {launcherFontText,    launcherFontBold,   launcherFontDisplay,
                                                          launcherFontRegular, launcherFontMedium, launcherFontStrong};
    int i;

    fontsReady = true;
    for (i = 0; fontsReady && i < FACE_COUNT; i++) {
        fontsReady = stbtt_InitFont(&faceInfo[i], data[i], 0) != 0;
    }
    for (i = 0; fontsReady && i < FONT_HUB_FIRST; i++) {
        fonts[i].face = fontFaces[i];
        fontsReady = Font_Bake(&fonts[i], &faceInfo[fontFaces[i]], fontSizes[i] * uiScale, i >= FONT_SV_NAME);
    }
}

static bool Fallback_Load(fallback_t* fb) {
    char path[1100];
    size_t size = 0;
    int offset = 0;

    if (fb->tried) {
        return fb->data != NULL;
    }
    fb->tried = true;
#ifdef _WIN32
    SDL_snprintf(path, sizeof(path), "%s\\Fonts\\%s", SDL_getenv("WINDIR") ? SDL_getenv("WINDIR") : "C:\\Windows", fb->file);
#else
    SDL_strlcpy(path, fb->file, sizeof(path));
#endif
    fb->data = SDL_LoadFile(path, &size);
    if (!fb->data) {
        return false;
    }
    if (size > 16 && !SDL_memcmp(fb->data, "ttcf", 4)) {
        offset = (int)(((Uint32)fb->data[12] << 24) | ((Uint32)fb->data[13] << 16) | ((Uint32)fb->data[14] << 8) | fb->data[15]);
        if ((size_t)offset >= size) {
            offset = -1;
        }
    }
    if (size < 64 || offset < 0 || !stbtt_InitFont(&fb->info, fb->data, offset)) {
        SDL_free(fb->data);
        fb->data = NULL;
        return false;
    }
    return true;
}

static bool Glyph_Ignored(Uint32 c) {
    return (c >= 0x200b && c <= 0x200f) || (c >= 0x202a && c <= 0x202e) || (c >= 0x2060 && c <= 0x2064) ||
           (c >= 0xfe00 && c <= 0xfe0f) || c == 0xfeff || (c >= 0xe0000 && c <= 0xe007f) || (c >= 0xe0100 && c <= 0xe01ef);
}

static bool Extra_Page(void) {
    unsigned char* zero;
    SDL_Texture* tex;

    if (extraPageCount >= EXTRA_PAGES) {
        return false;
    }
    tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, EXTRA_SIDE, EXTRA_SIDE);
    if (!tex) {
        return false;
    }
    zero = calloc((size_t)EXTRA_SIDE * EXTRA_SIDE, 4);
    if (!zero) {
        SDL_DestroyTexture(tex);
        return false;
    }
    SDL_UpdateTexture(tex, NULL, zero, EXTRA_SIDE * 4);
    free(zero);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
    extraPages[extraPageCount++] = tex;
    extraX = extraY = 1;
    extraRow = 0;
    return true;
}

static bool Extra_Place(const stbtt_fontinfo* info, int index, float scale, glyph_t* g) {
    int s;

    for (s = 0; s < FONT_SHIFTS; s++) {
        cell_t* cell = &g->cells[s];
        int x0, y0, x1, y1;

        stbtt_GetGlyphBitmapBoxSubpixel(info, index, scale, scale, (float)s / FONT_SHIFTS, 0.0f, &x0, &y0, &x1, &y1);
        cell->w = SDL_clamp(x1 - x0, 0, 255);
        cell->h = SDL_clamp(y1 - y0, 0, 255);
        cell->ox = x0;
        cell->oy = y0;
        if (extraX + cell->w + 1 > EXTRA_SIDE) {
            extraX = 1;
            extraY += extraRow + 1;
            extraRow = 0;
        }
        if (extraY + cell->h + 1 > EXTRA_SIDE) {
            return false;
        }
        cell->ax = extraX;
        cell->ay = extraY;
        extraX += cell->w + 1;
        if (cell->h > extraRow) {
            extraRow = cell->h;
        }
    }
    return true;
}

static bool Fallback_Preferred(const fallback_t* fb) {
    static const char* const zh[] = {"msyh", "PingFang", "Hiragino Sans GB"};
    static const char* const ja[] = {"YuGoth", "ヒラギノ", "NotoSansCJK"};
    const char* const* names = lang == LANG_ZH ? zh : lang == LANG_JA ? ja : NULL;
    int i;

    for (i = 0; names && i < 3; i++) {
        if (SDL_strstr(fb->file, names[i])) {
            return true;
        }
    }
    return false;
}

static int Glyph_Bake(const font_t* font, Uint32 cp, glyph_t* g) {
    const stbtt_fontinfo* info = &faceInfo[font->face];
    float scale = font->scale;
    int index = stbtt_FindGlyphIndex(info, (int)cp), pass, i, s, advance, bearing, page;
    bool bold = font->face == FACE_BOLD || font->face == FACE_DISPLAY || font->face == FACE_STRONG;
    unsigned char* alpha;
    unsigned char* rgba;

    for (pass = 0; !index && pass < 3; pass++) {
        for (i = 0; !index && i < (int)SDL_arraysize(fallbacks); i++) {
            fallback_t* fb = &fallbacks[i];

            if ((pass == 0 ? !Fallback_Preferred(fb) || fb->bold != bold : (pass == 1) != (fb->bold == bold)) || !Fallback_Load(fb)) {
                continue;
            }
            index = stbtt_FindGlyphIndex(&fb->info, (int)cp);
            if (index) {
                info = &fb->info;
                scale = stbtt_ScaleForMappingEmToPixels(info, font->em);
            }
        }
    }
    if (!index || (!extraPageCount && !Extra_Page())) {
        return -1;
    }
    stbtt_GetGlyphHMetrics(info, index, &advance, &bearing);
    g->advance = advance * scale;
    if (!Extra_Place(info, index, scale, g) && (!Extra_Page() || !Extra_Place(info, index, scale, g))) {
        return -1;
    }
    page = extraPageCount - 1;
    alpha = malloc(255 * 255);
    rgba = malloc(255 * 255 * 4);
    for (s = 0; alpha && rgba && s < FONT_SHIFTS; s++) {
        const cell_t* cell = &g->cells[s];
        SDL_Rect r;

        if (cell->w <= 0 || cell->h <= 0) {
            continue;
        }
        SDL_memset(alpha, 0, (size_t)cell->w * cell->h);
        stbtt_MakeGlyphBitmapSubpixel(info, alpha, cell->w, cell->h, cell->w, scale, scale, (float)s / FONT_SHIFTS, 0.0f, index);
        for (i = 0; i < cell->w * cell->h; i++) {
            rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255;
            rgba[i * 4 + 3] = Glyph_Ink(font->face, alpha[i]);
        }
        r.x = cell->ax;
        r.y = cell->ay;
        r.w = cell->w;
        r.h = cell->h;
        SDL_UpdateTexture(extraPages[page], &r, rgba, cell->w * 4);
    }
    free(alpha);
    free(rgba);
    return page;
}

static void Pixels_Halve(unsigned char* p, int* w, int* h);
static unsigned char* Pixels_Fit(const unsigned char* rgba, int w, int h, int outW, int outH);

static bool Emoji_Default(Uint32 cp) {
    static const Uint32 ranges[][2] = {
        {0x231a, 0x231b}, {0x23e9, 0x23ec}, {0x23f0, 0x23f0}, {0x23f3, 0x23f3}, {0x25fd, 0x25fe}, {0x2614, 0x2615},
        {0x2648, 0x2653}, {0x267f, 0x267f}, {0x2693, 0x2693}, {0x26a1, 0x26a1}, {0x26aa, 0x26ab}, {0x26bd, 0x26be},
        {0x26c4, 0x26c5}, {0x26ce, 0x26ce}, {0x26d4, 0x26d4}, {0x26ea, 0x26ea}, {0x26f2, 0x26f3}, {0x26f5, 0x26f5},
        {0x26fa, 0x26fa}, {0x26fd, 0x26fd}, {0x2705, 0x2705}, {0x270a, 0x270b}, {0x2728, 0x2728}, {0x274c, 0x274c},
        {0x274e, 0x274e}, {0x2753, 0x2755}, {0x2757, 0x2757}, {0x2795, 0x2797}, {0x27b0, 0x27b0}, {0x27bf, 0x27bf},
        {0x2b1b, 0x2b1c}, {0x2b50, 0x2b50}, {0x2b55, 0x2b55},
    };
    int i;

    if (cp >= 0x1f000 && cp < 0x1fb00) {
        return true;
    }
    for (i = 0; i < (int)SDL_arraysize(ranges); i++) {
        if (cp >= ranges[i][0] && cp <= ranges[i][1]) {
            return true;
        }
    }
    return false;
}

static int Glyph_Emoji(const font_t* font, Uint32 cp, glyph_t* g) {
    char name[32];
    size_t size = 0;
    unsigned char* file;
    unsigned char* rgba = NULL;
    unsigned char* fit = NULL;
    SDL_IOStream* io;
    SDL_Surface* png;
    SDL_Surface* surface;
    int n, w, h, y, s, page = -1;
    SDL_Rect r;

    if (!Emoji_Default(cp)) {
        return -1;
    }
    SDL_snprintf(name, sizeof(name), "emoji/%04x.png", (unsigned)cp);
    file = Pak_Read(PAK_OURS, name, &size);
    if (!file) {
        return -1;
    }
    io = SDL_IOFromConstMem(file, size);
    png = io ? SDL_LoadPNG_IO(io, true) : NULL;
    surface = png ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_RGBA32) : NULL;
    free(file);
    if (png) {
        SDL_DestroySurface(png);
    }
    if (!surface) {
        return -1;
    }
    n = SDL_clamp((int)SDL_roundf(font->em), 1, 254);
    w = surface->w;
    h = surface->h;
    rgba = malloc((size_t)w * h * 4);
    if (rgba) {
        for (y = 0; y < h; y++) {
            memcpy(rgba + (size_t)y * w * 4, (Uint8*)surface->pixels + (size_t)y * surface->pitch, (size_t)w * 4);
        }
        while (w / 2 >= n && h / 2 >= n) {
            Pixels_Halve(rgba, &w, &h);
        }
        fit = Pixels_Fit(rgba, w, h, n, n);
    }
    SDL_DestroySurface(surface);
    free(rgba);
    if (!fit || (!extraPageCount && !Extra_Page())) {
        free(fit);
        return -1;
    }
    if (extraX + n + 1 > EXTRA_SIDE) {
        extraX = 1;
        extraY += extraRow + 1;
        extraRow = 0;
    }
    if (extraY + n + 1 > EXTRA_SIDE && !Extra_Page()) {
        free(fit);
        return -1;
    }
    page = extraPageCount - 1;
    for (s = 0; s < FONT_SHIFTS; s++) {
        g->cells[s].ax = extraX;
        g->cells[s].ay = extraY;
        g->cells[s].w = n;
        g->cells[s].h = n;
        g->cells[s].ox = 0;
        g->cells[s].oy = -(int)SDL_roundf((font->cap + (float)n) * 0.5f);
    }
    r.x = extraX;
    r.y = extraY;
    r.w = n;
    r.h = n;
    SDL_UpdateTexture(extraPages[page], &r, fit, n * 4);
    free(fit);
    extraX += n + 1;
    if (n > extraRow) {
        extraRow = n;
    }
    g->advance = (float)n * 1.1f;
    g->color = true;
    return page;
}

static const glyph_t* Glyph_Get(int fontIndex, Uint32 cp, SDL_Texture** tex) {
    static const glyph_t none;
    font_t* font = &fonts[fontIndex];
    unsigned slot;
    extra_t* e;

    *tex = font->tex;
    if (cp >= 32 && cp < 256) {
        return &font->glyphs[cp - 32];
    }
    if (Glyph_Ignored(cp)) {
        return &none;
    }
    slot = (cp * 2654435761u + (unsigned)fontIndex * 40503u) & (EXTRA_SLOTS - 1);
    while (extraSlots[slot]) {
        e = &extras[extraSlots[slot] - 1];
        if (e->cp == cp && e->font == fontIndex) {
            if (e->page < 0) {
                return &font->glyphs['?' - 32];
            }
            *tex = extraPages[e->page];
            return &e->glyph;
        }
        slot = (slot + 1) & (EXTRA_SLOTS - 1);
    }
    if (extraCount >= EXTRA_MAX) {
        return &font->glyphs['?' - 32];
    }
    e = &extras[extraCount];
    e->cp = cp;
    e->font = fontIndex;
    e->page = Glyph_Emoji(font, cp, &e->glyph);
    if (e->page < 0) {
        e->page = Glyph_Bake(font, cp, &e->glyph);
    }
    extraSlots[slot] = (Uint16)++extraCount;
    if (e->page < 0) {
        return &font->glyphs['?' - 32];
    }
    *tex = extraPages[e->page];
    return &e->glyph;
}

static void Pixels_Halve(unsigned char* p, int* w, int* h) {
    int sw = *w, nw = *w / 2, nh = *h / 2, x, y, c;

    for (y = 0; y < nh; y++) {
        for (x = 0; x < nw; x++) {
            const unsigned char* s0 = p + ((size_t)(y * 2) * sw + x * 2) * 4;
            const unsigned char* s1 = s0 + 4;
            const unsigned char* s2 = s0 + (size_t)sw * 4;
            const unsigned char* s3 = s2 + 4;
            unsigned a = (unsigned)s0[3] + s1[3] + s2[3] + s3[3];
            unsigned char px[4];

            for (c = 0; c < 3; c++) {
                px[c] = a ? (unsigned char)(((unsigned)s0[c] * s0[3] + (unsigned)s1[c] * s1[3] + (unsigned)s2[c] * s2[3] +
                                             (unsigned)s3[c] * s3[3] + a / 2) /
                                            a)
                          : 0;
            }
            px[3] = (unsigned char)((a + 2) / 4);
            memcpy(p + ((size_t)y * nw + x) * 4, px, 4);
        }
    }
    *w = nw;
    *h = nh;
}

static float Kernel(float x) {
    if (x < 0.0f) {
        x = -x;
    }
    if (x < 0.0001f) {
        return 1.0f;
    }
    if (x >= 3.0f) {
        return 0.0f;
    }
    x *= SDL_PI_F;
    return 3.0f * SDL_sinf(x) * SDL_sinf(x / 3.0f) / (x * x);
}

static bool Pixels_Stretch(const unsigned char* from, int fromN, size_t fromStep, size_t fromLine, unsigned char* to, int toN, size_t toStep,
                           size_t toLine, int lines, float start, float span) {
    float scale = span / (float)toN, wide = scale > 1.0f ? scale : 1.0f;
    int taps = (int)(wide * 6.0f) + 2, i, j, k, c;
    float* weights = malloc((size_t)toN * taps * sizeof(float));
    int* first = malloc((size_t)toN * sizeof(int));

    if (!weights || !first) {
        free(weights);
        free(first);
        return false;
    }
    for (j = 0; j < toN; j++) {
        float center = start + ((float)j + 0.5f) * scale - 0.5f, sum = 0.0f;

        first[j] = (int)SDL_floorf(center - wide * 3.0f) + 1;
        for (k = 0; k < taps; k++) {
            float w = Kernel(((float)(first[j] + k) - center) / wide);

            weights[(size_t)j * taps + k] = w;
            sum += w;
        }
        for (k = 0; k < taps; k++) {
            weights[(size_t)j * taps + k] /= sum;
        }
    }
    for (i = 0; i < lines; i++) {
        const unsigned char* src = from + (size_t)i * fromLine;
        unsigned char* dst = to + (size_t)i * toLine;

        for (j = 0; j < toN; j++) {
            float acc[4] = {0.0f, 0.0f, 0.0f, 0.0f};

            for (k = 0; k < taps; k++) {
                const unsigned char* px = src + (size_t)SDL_clamp(first[j] + k, 0, fromN - 1) * fromStep;
                float w = weights[(size_t)j * taps + k];

                for (c = 0; c < 4; c++) {
                    acc[c] += (float)px[c] * w;
                }
            }
            for (c = 0; c < 4; c++) {
                dst[(size_t)j * toStep + c] = (unsigned char)SDL_clamp(acc[c] + 0.5f, 0.0f, 255.0f);
            }
        }
    }
    free(weights);
    free(first);
    return true;
}

static unsigned char* Pixels_Fit(const unsigned char* rgba, int w, int h, int outW, int outH) {
    float want, cw = (float)w, ch = (float)h, x0, y0;
    unsigned char* mid;
    unsigned char* out;

    if (outW < 1 || outH < 1) {
        return NULL;
    }
    want = (float)outW / (float)outH;
    if (cw / ch > want) {
        cw = ch * want;
    } else {
        ch = cw / want;
    }
    x0 = ((float)w - cw) * 0.5f;
    y0 = ((float)h - ch) * 0.5f;
    if (w >= outW && h >= outH && cw <= (float)outW * ART_SNAP) {
        cw = (float)outW;
        ch = (float)outH;
        x0 = (float)((w - outW) / 2);
        y0 = (float)((h - outH) / 2);
    }
    mid = malloc((size_t)outW * h * 4);
    out = malloc((size_t)outW * outH * 4);
    if (!mid || !out || !Pixels_Stretch(rgba, w, 4, (size_t)w * 4, mid, outW, 4, (size_t)outW * 4, h, x0, cw) ||
        !Pixels_Stretch(mid, h, (size_t)outW * 4, 4, out, outH, (size_t)outW * 4, 4, outW, y0, ch)) {
        free(out);
        out = NULL;
    }
    free(mid);
    return out;
}

static void Image_Make(image_t* image, unsigned char* rgba, int w, int h, float target) {
    int want = (int)(target * uiScale + 0.5f);
    SDL_Surface* surface;

    while (w / 2 >= want && h / 2 >= 1) {
        Pixels_Halve(rgba, &w, &h);
    }
    surface = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, rgba, w * 4);
    if (!surface) {
        return;
    }
    image->tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (image->tex) {
        SDL_SetTextureBlendMode(image->tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(image->tex, SDL_SCALEMODE_LINEAR);
        image->w = w;
        image->h = h;
    }
}

static void Image_FromJpeg(image_t* image, const unsigned char* file, size_t size, const float* box) {
    int outW = (int)(SDL_roundf((box[0] + box[2]) * uiScale) - SDL_roundf(box[0] * uiScale));
    int outH = (int)(SDL_roundf((box[1] + box[3]) * uiScale) - SDL_roundf(box[1] * uiScale));
    unsigned char* rgb;
    unsigned char* rgba;
    unsigned char* fit;
    int w = 0, h = 0, i, n;

    rgb = Launcher_DecodeJpeg(file, (unsigned long)size, &w, &h, 1);
    if (!rgb) {
        return;
    }
    n = w * h;
    rgba = malloc((size_t)n * 4);
    if (rgba) {
        for (i = 0; i < n; i++) {
            rgba[i * 4 + 0] = rgb[i * 3 + 0];
            rgba[i * 4 + 1] = rgb[i * 3 + 1];
            rgba[i * 4 + 2] = rgb[i * 3 + 2];
            rgba[i * 4 + 3] = 255;
        }
        while (w / 2 >= outW && h / 2 >= outH) {
            Pixels_Halve(rgba, &w, &h);
        }
        fit = Pixels_Fit(rgba, w, h, outW, outH);
        if (fit) {
            Image_Make(image, fit, outW, outH, (float)outW);
            free(fit);
        } else {
            Image_Make(image, rgba, w, h, box[2]);
        }
        free(rgba);
    }
    free(rgb);
}

static void Image_LoadHero(void) {
    char path[1024];
    size_t size = 0;
    unsigned char* file;

    SDL_snprintf(path, sizeof(path), "%s%s", basePath, ART_CUSTOM);
    file = SDL_LoadFile(path, &size);
    if (file) {
        Image_FromJpeg(&hero, file, size, artBox);
        SDL_free(file);
    }
    if (!hero.tex && install.local) {
        unsigned char* art = Pak_Read(install.zip, ART_CUSTOM, &size);

        if (art) {
            Image_FromJpeg(&hero, art, size, artBox);
            free(art);
        }
    }
    if (!hero.tex) {
        Image_FromJpeg(&hero, launcherArt, sizeof(launcherArt), artBox);
    }
}

static void Image_Vignette(void) {
    unsigned char* rgba = malloc(VIG_W * VIG_H * 4);
    int x, y;

    if (!rgba) {
        return;
    }
    for (y = 0; y < VIG_H; y++) {
        for (x = 0; x < VIG_W; x++) {
            float u = ((float)x + 0.5f) / (float)VIG_W * 2.0f - 1.0f, v = ((float)y + 0.5f) / (float)VIG_H * 2.0f - 1.0f;
            float t = SDL_clamp((SDL_sqrtf((u * u + v * v) * 0.5f) - 0.25f) / 0.75f, 0.0f, 1.0f);
            unsigned char* p = rgba + (y * VIG_W + x) * 4;

            p[0] = p[1] = p[2] = 0;
            p[3] = (unsigned char)(255.0f * (VIG_BASE + VIG_EDGE * t * t * (3.0f - 2.0f * t)) + 0.5f);
        }
    }
    Image_Make(&shade, rgba, VIG_W, VIG_H, UI_W);
    free(rgba);
}

static void Image_FromPng(image_t* image, const unsigned char* data, unsigned int size, float target) {
    SDL_IOStream* io = SDL_IOFromConstMem(data, size);
    SDL_Surface* file = io ? SDL_LoadPNG_IO(io, true) : NULL;
    SDL_Surface* surface = file ? SDL_ConvertSurface(file, SDL_PIXELFORMAT_RGBA32) : NULL;
    unsigned char* rgba;
    int y;

    if (file) {
        SDL_DestroySurface(file);
    }
    if (!surface) {
        return;
    }
    rgba = malloc((size_t)surface->w * surface->h * 4);
    if (rgba) {
        for (y = 0; y < surface->h; y++) {
            memcpy(rgba + (size_t)y * surface->w * 4, (Uint8*)surface->pixels + (size_t)y * surface->pitch, (size_t)surface->w * 4);
        }
        Image_Make(image, rgba, surface->w, surface->h, target);
        free(rgba);
    }
    SDL_DestroySurface(surface);
}

static float Seg_Dist(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    float s = ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy);

    s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
    dx = ax + dx * s - px;
    dy = ay + dy * s - py;
    return SDL_sqrtf(dx * dx + dy * dy);
}

static void Icon_Lines(image_t* image, float size, const float* pts, int count, float weight) {
    int n = (int)(size * uiScale + 0.5f), x, y, sx, sy, i;
    float half = n * weight;
    unsigned char* rgba = n > 0 ? malloc((size_t)n * n * 4) : NULL;

    if (!rgba) {
        return;
    }
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            int hits = 0;

            for (sy = 0; sy < 4; sy++) {
                for (sx = 0; sx < 4; sx++) {
                    float px = x + (sx + 0.5f) * 0.25f, py = y + (sy + 0.5f) * 0.25f;

                    for (i = 0; i + 1 < count; i++) {
                        if (Seg_Dist(px, py, pts[i * 2] * n, pts[i * 2 + 1] * n, pts[i * 2 + 2] * n, pts[i * 2 + 3] * n) <= half) {
                            hits++;
                            break;
                        }
                    }
                }
            }
            rgba[(y * n + x) * 4 + 0] = 255;
            rgba[(y * n + x) * 4 + 1] = 255;
            rgba[(y * n + x) * 4 + 2] = 255;
            rgba[(y * n + x) * 4 + 3] = (unsigned char)(hits * 255 / 16);
        }
    }
    Image_Make(image, rgba, n, n, size);
    free(rgba);
}

static void Icon_Gear(image_t* image, float size) {
    int n = (int)(size * uiScale + 0.5f), x, y, sx, sy;
    unsigned char* rgba = n > 0 ? malloc((size_t)n * n * 4) : NULL;

    if (!rgba) {
        return;
    }
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            int hits = 0;

            for (sy = 0; sy < 4; sy++) {
                for (sx = 0; sx < 4; sx++) {
                    float dx = x + (sx + 0.5f) * 0.25f - n * 0.5f, dy = y + (sy + 0.5f) * 0.25f - n * 0.5f;
                    float d = SDL_sqrtf(dx * dx + dy * dy) / (float)n;
                    float f = (SDL_atan2f(dy, dx) / (2.0f * SDL_PI_F) + 1.0f) * 8.0f;
                    float edge;

                    f -= SDL_floorf(f);
                    edge = (f > 0.25f && f < 0.75f) ? 0.49f : 0.37f;
                    if (d <= edge && d >= 0.15f) {
                        hits++;
                    }
                }
            }
            rgba[(y * n + x) * 4 + 0] = 255;
            rgba[(y * n + x) * 4 + 1] = 255;
            rgba[(y * n + x) * 4 + 2] = 255;
            rgba[(y * n + x) * 4 + 3] = (unsigned char)(hits * 255 / 16);
        }
    }
    Image_Make(image, rgba, n, n, size);
    free(rgba);
}

static void Icon_Search(image_t* image, float size) {
    int n = (int)(size * uiScale + 0.5f), x, y, sx, sy;
    float c = n * 0.42f, r = n * 0.29f, half = n * 0.07f, tip = c + r * 0.72f;
    unsigned char* rgba = n > 0 ? malloc((size_t)n * n * 4) : NULL;

    if (!rgba) {
        return;
    }
    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            int hits = 0;

            for (sy = 0; sy < 4; sy++) {
                for (sx = 0; sx < 4; sx++) {
                    float px = x + (sx + 0.5f) * 0.25f, py = y + (sy + 0.5f) * 0.25f;
                    float d = SDL_sqrtf((px - c) * (px - c) + (py - c) * (py - c));

                    if (SDL_fabsf(d - r) <= half || Seg_Dist(px, py, tip, tip, n * 0.9f, n * 0.9f) <= half * 1.2f) {
                        hits++;
                    }
                }
            }
            rgba[(y * n + x) * 4 + 0] = 255;
            rgba[(y * n + x) * 4 + 1] = 255;
            rgba[(y * n + x) * 4 + 2] = 255;
            rgba[(y * n + x) * 4 + 3] = (unsigned char)(hits * 255 / 16);
        }
    }
    Image_Make(image, rgba, n, n, size);
    free(rgba);
}

static void Icons_Load(void) {
    static const float more[6] = {0.2f, 0.64f, 0.5f, 0.36f, 0.8f, 0.64f};
    static const float check[6] = {0.2f, 0.52f, 0.42f, 0.74f, 0.8f, 0.3f};
    static const float slash[4] = {0.1f, 0.1f, 0.9f, 0.9f};
    static const float play[8] = {0.3f, 0.2f, 0.8f, 0.5f, 0.3f, 0.8f, 0.3f, 0.2f};

    Icon_Lines(&iconMore, MORE_ICON, more, 3, 0.065f);
    Icon_Lines(&iconCheck, CHECK_ICON, check, 3, 0.09f);
    Icon_Lines(&iconSlash, CLOSE_ICON, slash, 2, 0.05f);
    Icon_Lines(&iconPlay, CHECK_ICON, play, 4, 0.065f);
    Icon_Gear(&iconGear, GEAR_ICON);
    Icon_Search(&iconSearch, SEARCH_ICON);
}

static void Draw_Color(Uint32 rgba) {
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8), (Uint8)rgba);
}

static Uint32 Col_Fade(Uint32 rgba) {
    float a = slideFade * xfA;

    return a >= 1.0f ? rgba : (rgba & 0xFFFFFF00u) | (Uint32)((float)(rgba & 255) * a + 0.5f);
}

static float Px_X(float x) {
    return (x + slideX + xfX + (x - xfCX) * (xfS - 1.0f)) * uiScale;
}

static float Px_Y(float y) {
    return (y + xfY + (y - xfCY) * (xfS - 1.0f)) * uiScale;
}

static float Anim_Since(Uint64 at) {
    return at ? (float)(SDL_GetTicks() - at) / 1000.0f : 99.0f;
}

static Uint64 Anim_Now(void) {
    return SDL_max(SDL_GetTicks(), 1);
}

static float Press_Scale(int index) {
    float depth = SDL_clamp(10.0f / SDL_max(buttons[index].w, 1.0f), 0.015f, 0.06f), t = Anim_Since(pressAt[index]);

    if (t < 0.07f) {
        return 1.0f - depth * t / 0.07f;
    }
    t = (t - 0.07f) / 0.5f;
    if (t >= 1.0f) {
        return 1.0f;
    }
    return 1.0f - depth * SDL_powf(2.0f, -10.0f * t) * SDL_cosf(t * 3.0f * SDL_PI_F);
}

static float Shake_Offset(int index) {
    float t = Anim_Since(shakeAt[index]);

    return t < 0.4f ? 7.0f * (1.0f - t / 0.4f) * SDL_sinf(t * 70.0f) : 0.0f;
}

static float Wave_Progress(const wave_t* w, float y) {
    float delay = SDL_clamp((y - w->top) / 44.0f, 0.0f, 12.0f) * 0.03f;

    return SDL_clamp((Anim_Since(w->at) - delay) / 0.28f, 0.0f, 1.0f);
}

static void Xf_Pick(float x, float y, float w, float h) {
    int i;

    xfS = 1.0f;
    xfX = 0.0f;
    xfY = 0.0f;
    xfA = 1.0f;
    if (waveNow) {
        float p = 1.0f - Wave_Progress(waveNow, y);

        xfA = 1.0f - p * p * p;
        xfY = p * p * p * 14.0f;
    }
    for (i = 0; i < animCount; i++) {
        const button_t* b = &buttons[animIndex[i]];

        if (x >= b->x - 1.0f && y >= b->y - 1.0f && x + w <= b->x + b->w + 1.0f && y + h <= b->y + b->h + 1.0f) {
            xfS = Press_Scale(animIndex[i]);
            xfX = Shake_Offset(animIndex[i]);
            xfCX = b->x + b->w * 0.5f;
            xfCY = b->y + b->h * 0.5f;
            return;
        }
    }
}

static bool Anim_Update(void) {
    Uint64 now = SDL_GetTicks();
    int i;

    animCount = 0;
    for (i = 0; i < BTN_COUNT; i++) {
        if (pressAt[i] && now - pressAt[i] >= 600) {
            pressAt[i] = 0;
        }
        if (shakeAt[i] && now - shakeAt[i] >= 400) {
            shakeAt[i] = 0;
        }
        if ((pressAt[i] || shakeAt[i]) && animCount < ANIM_MAX) {
            animIndex[animCount++] = i;
        }
    }
    return animCount > 0 || Anim_Since(waveHub.at) < 0.7f || Anim_Since(waveSide.at) < 0.7f || now < rollUntil;
}

static float Roll_Get(const char* key, float goal, bool fromZero) {
    roll_t* r = NULL;
    float t, e, shown;
    int i;

    for (i = 0; i < rollCount && !r; i++) {
        if (!SDL_strcmp(rolls[i].key, key)) {
            r = &rolls[i];
        }
    }
    if (!r) {
        r = &rolls[rollCount < ROLL_MAX ? rollCount++ : (int)(SDL_GetTicks() % ROLL_MAX)];
        SDL_strlcpy(r->key, key, sizeof(r->key));
        r->from = r->goal = fromZero ? 0.0f : goal;
        r->at = 0;
    }
    t = SDL_min(Anim_Since(r->at) / 0.7f, 1.0f);
    e = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
    shown = r->from + (r->goal - r->from) * e;
    if (goal != r->goal) {
        r->from = shown;
        r->goal = goal;
        r->at = Anim_Now();
        rollUntil = r->at + 750;
    }
    return shown;
}

static int Roll_Int(const char* key, int goal, bool fromZero) {
    return (int)SDL_roundf(Roll_Get(key, (float)goal, fromZero));
}

static void Toast(const char* text) {
    int i;

    for (i = TOAST_MAX - 1; i > 0; i--) {
        toasts[i] = toasts[i - 1];
    }
    SDL_strlcpy(toasts[0].text, text, sizeof(toasts[0].text));
    toasts[0].at = Anim_Now();
    toasts[0].y = -1.0f;
}

static bool Glide(float* value, float goal, float rate, float snap) {
    float d = goal - *value;

    if (SDL_fabsf(d) <= snap) {
        *value = goal;
        return false;
    }
    *value += d * SDL_min(1.0f, rate);
    return true;
}

static bool Toast_Update(float dt) {
    bool moving = false;
    int i, slot = 0;

    for (i = 0; i < TOAST_MAX; i++) {
        float goal = TOP_MID * 2.0f + 12.0f + (float)slot * (TOAST_H + 8.0f);

        if (!toasts[i].at) {
            continue;
        }
        if (Anim_Since(toasts[i].at) >= TOAST_LIFE) {
            toasts[i].at = 0;
            continue;
        }
        if (toasts[i].y < 0.0f) {
            toasts[i].y = goal;
        }
        Glide(&toasts[i].y, goal, dt * 12.0f, 0.05f);
        moving = true;
        slot++;
#ifdef LAUNCHER_SHOT
        if (SDL_getenv("LAUNCHER_TOAST")) {
            toasts[i].at = SDL_GetTicks() - 1000;
            toasts[i].y = goal;
            moving = false;
        }
#endif
    }
    return moving;
}

static void Draw_Rect(float x, float y, float w, float h, Uint32 rgba) {
    SDL_FRect r;

    Xf_Pick(x, y, w, h);
    rgba = Col_Fade(rgba);
    r.x = SDL_roundf(Px_X(x));
    r.y = SDL_roundf(Px_Y(y));
    r.w = SDL_roundf(Px_X(x + w)) - r.x;
    r.h = SDL_roundf(Px_Y(y + h)) - r.y;
    Draw_Color(rgba);
    SDL_RenderFillRect(renderer, &r);
}

static Uint32 Col_Mix(Uint32 a, Uint32 b, float t) {
    Uint32 out = 0;
    int shift;

    for (shift = 24; shift >= 0; shift -= 8) {
        float ca = (float)((a >> shift) & 255), cb = (float)((b >> shift) & 255);

        out |= (Uint32)(ca + (cb - ca) * t + 0.5f) << shift;
    }
    return out;
}

static Uint32 Col_Alpha(Uint32 rgba, float alpha) {
    return (rgba & 0xFFFFFF00u) | (Uint32)((float)(rgba & 255) * alpha + 0.5f);
}

static void Shape_Make(shape_t* s, float x, float y, float w, float h, float radius) {
    static const float start[4] = {180.0f, 270.0f, 0.0f, 90.0f};
    float x0, y0, x1, y1, r;
    float nx[SHAPE_MAX], ny[SHAPE_MAX];
    int steps, corner, i;

    Xf_Pick(x, y, w, h);
    x0 = SDL_roundf(Px_X(x));
    y0 = SDL_roundf(Px_Y(y));
    x1 = SDL_roundf(Px_X(x + w));
    y1 = SDL_roundf(Px_Y(y + h));
    r = SDL_min(radius * xfS * uiScale, SDL_min(x1 - x0, y1 - y0) * 0.5f);

    if (r < 1.0f) {
        r = 0.0f;
    }
    steps = r > 0.0f ? SDL_clamp((int)SDL_ceilf(r * 0.6f), 2, (SHAPE_MAX / 4) - 1) : 0;
    s->n = 0;
    for (corner = 0; corner < 4; corner++) {
        float cx = corner == 0 || corner == 3 ? x0 + r : x1 - r;
        float cy = corner < 2 ? y0 + r : y1 - r;

        for (i = 0; i <= steps; i++) {
            float a = (start[corner] + (steps ? 90.0f * (float)i / (float)steps : 0.0f)) * SDL_PI_F / 180.0f;
            float px = cx + r * SDL_cosf(a), py = cy + r * SDL_sinf(a);

            if (s->n > 0 && SDL_fabsf(px - s->x[s->n - 1]) < 0.01f && SDL_fabsf(py - s->y[s->n - 1]) < 0.01f) {
                continue;
            }
            s->x[s->n] = px;
            s->y[s->n] = py;
            s->n++;
        }
    }
    if (s->n > 2 && SDL_fabsf(s->x[s->n - 1] - s->x[0]) < 0.01f && SDL_fabsf(s->y[s->n - 1] - s->y[0]) < 0.01f) {
        s->n--;
    }
    for (i = 0; i < s->n; i++) {
        int j = (i + 1) % s->n;
        float dx = s->x[j] - s->x[i], dy = s->y[j] - s->y[i], len = SDL_sqrtf(dx * dx + dy * dy);

        nx[i] = len > 0.0f ? dy / len : 0.0f;
        ny[i] = len > 0.0f ? -dx / len : 0.0f;
    }
    for (i = 0; i < s->n; i++) {
        int k = (i + s->n - 1) % s->n;
        float d = 1.0f + nx[k] * nx[i] + ny[k] * ny[i];

        s->mx[i] = d > 0.01f ? (nx[k] + nx[i]) / d : nx[i];
        s->my[i] = d > 0.01f ? (ny[k] + ny[i]) / d : ny[i];
    }
}

static void Mesh_Point(mesh_t* m, float x, float y, Uint32 rgba, float alpha) {
    SDL_Vertex* v = &m->v[m->nv++];

    v->position.x = x;
    v->position.y = y;
    v->color.r = (float)((rgba >> 24) & 255) / 255.0f;
    v->color.g = (float)((rgba >> 16) & 255) / 255.0f;
    v->color.b = (float)((rgba >> 8) & 255) / 255.0f;
    v->color.a = (float)(rgba & 255) / 255.0f * alpha;
    v->tex_coord.x = 0.0f;
    v->tex_coord.y = 0.0f;
}

static void Mesh_Tri(mesh_t* m, int a, int b, int c) {
    m->idx[m->ni++] = a;
    m->idx[m->ni++] = b;
    m->idx[m->ni++] = c;
}

static void Mesh_Ring(mesh_t* m, const shape_t* s, float da, float aa, float db, float ab, Uint32 rgba) {
    int base = m->nv, i;

    for (i = 0; i < s->n; i++) {
        Mesh_Point(m, s->x[i] + s->mx[i] * da, s->y[i] + s->my[i] * da, rgba, aa);
        Mesh_Point(m, s->x[i] + s->mx[i] * db, s->y[i] + s->my[i] * db, rgba, ab);
    }
    for (i = 0; i < s->n; i++) {
        int a = base + i * 2, b = base + (i + 1) % s->n * 2;

        Mesh_Tri(m, a, b, b + 1);
        Mesh_Tri(m, a, b + 1, a + 1);
    }
}

static void Mesh_Fill(mesh_t* m, const shape_t* s, Uint32 rgba) {
    float cx = 0.0f, cy = 0.0f;
    int i;

    m->nv = m->ni = 0;
    for (i = 0; i < s->n; i++) {
        cx += s->x[i];
        cy += s->y[i];
    }
    Mesh_Point(m, cx / (float)s->n, cy / (float)s->n, rgba, 1.0f);
    for (i = 0; i < s->n; i++) {
        Mesh_Point(m, s->x[i] - s->mx[i] * 0.5f, s->y[i] - s->my[i] * 0.5f, rgba, 1.0f);
    }
    for (i = 0; i < s->n; i++) {
        Mesh_Tri(m, 0, 1 + i, 1 + (i + 1) % s->n);
    }
    Mesh_Ring(m, s, -0.5f, 1.0f, 0.5f, 0.0f, rgba);
}

static void Draw_Round(float x, float y, float w, float h, float radius, Uint32 rgba) {
    shape_t s;
    mesh_t m;

    Xf_Pick(x, y, w, h);
    rgba = Col_Fade(rgba);
    if (w <= 0.0f || h <= 0.0f || !(rgba & 255)) {
        return;
    }
    Shape_Make(&s, x, y, w, h, radius);
    Mesh_Fill(&m, &s, rgba);
    SDL_RenderGeometry(renderer, NULL, m.v, m.nv, m.idx, m.ni);
}

static void Draw_RoundLine(float x, float y, float w, float h, float radius, Uint32 rgba) {
    shape_t s;
    mesh_t m;

    Xf_Pick(x, y, w, h);
    rgba = Col_Fade(rgba);
    if (w <= 0.0f || h <= 0.0f || !(rgba & 255)) {
        return;
    }
    Shape_Make(&s, x, y, w, h, radius);
    m.nv = m.ni = 0;
    Mesh_Ring(&m, &s, 0.5f, 0.0f, -0.5f, 1.0f, rgba);
    Mesh_Ring(&m, &s, -0.5f, 1.0f, -1.5f, 0.0f, rgba);
    SDL_RenderGeometry(renderer, NULL, m.v, m.nv, m.idx, m.ni);
}

static void Draw_ImageAt(const image_t* image, float x, float y, float w, float h, float alpha, bool snap) {
    SDL_FRect src, dst;
    float want, have;

    if (!image->tex || w <= 0.0f || h <= 0.0f) {
        return;
    }
    want = w / h;
    have = (float)image->w / (float)image->h;
    if (have > want) {
        src.h = (float)image->h;
        src.w = src.h * want;
        src.x = ((float)image->w - src.w) * 0.5f;
        src.y = 0.0f;
    } else {
        src.w = (float)image->w;
        src.h = src.w / want;
        src.x = 0.0f;
        src.y = ((float)image->h - src.h) * 0.5f;
    }
    Xf_Pick(x, y, w, h);
    alpha *= slideFade * xfA;
    if (snap) {
        dst.x = SDL_roundf(Px_X(x));
        dst.y = SDL_roundf(Px_Y(y));
        dst.w = SDL_roundf(Px_X(x + w)) - dst.x;
        dst.h = SDL_roundf(Px_Y(y + h)) - dst.y;
    } else {
        dst.x = Px_X(x);
        dst.y = Px_Y(y);
        dst.w = Px_X(x + w) - dst.x;
        dst.h = Px_Y(y + h) - dst.y;
    }
    SDL_SetTextureAlphaMod(image->tex, (Uint8)(alpha * 255.0f + 0.5f));
    SDL_RenderTexture(renderer, image->tex, image->w == (int)dst.w && image->h == (int)dst.h ? NULL : &src, &dst);
}

static void Draw_Image(const image_t* image, float x, float y, float w, float h, float alpha) {
    Draw_ImageAt(image, x, y, w, h, alpha, true);
}

static void Draw_RoundZoom(const image_t* image, float x, float y, float w, float h, float radius, Uint32 rgba, float zoom) {
    shape_t s;
    mesh_t m;
    float want, have, u0 = 0.0f, v0 = 0.0f, uw = 1.0f, vh = 1.0f, x0, y0, x1, y1;
    int i;

    Xf_Pick(x, y, w, h);
    rgba = Col_Fade(rgba);
    if (!image->tex || w <= 0.0f || h <= 0.0f || !(rgba & 255)) {
        return;
    }
    want = w / h;
    have = (float)image->w / (float)image->h;
    if (have > want) {
        uw = want / have;
        u0 = (1.0f - uw) * 0.5f;
    } else {
        vh = have / want;
        v0 = (1.0f - vh) * 0.5f;
    }
    u0 += uw * (1.0f - 1.0f / zoom) * 0.5f;
    v0 += vh * (1.0f - 1.0f / zoom) * 0.5f;
    uw /= zoom;
    vh /= zoom;
    Shape_Make(&s, x, y, w, h, radius);
    Mesh_Fill(&m, &s, rgba);
    x0 = SDL_roundf(Px_X(x));
    y0 = SDL_roundf(Px_Y(y));
    x1 = SDL_roundf(Px_X(x + w));
    y1 = SDL_roundf(Px_Y(y + h));
    for (i = 0; i < m.nv; i++) {
        float fx = SDL_clamp((m.v[i].position.x - x0) / (x1 - x0), 0.0f, 1.0f);
        float fy = SDL_clamp((m.v[i].position.y - y0) / (y1 - y0), 0.0f, 1.0f);

        m.v[i].tex_coord.x = u0 + fx * uw;
        m.v[i].tex_coord.y = v0 + fy * vh;
    }
    SDL_RenderGeometry(renderer, image->tex, m.v, m.nv, m.idx, m.ni);
}

static void Draw_RoundImage(const image_t* image, float x, float y, float w, float h, float radius, Uint32 rgba) {
    Draw_RoundZoom(image, x, y, w, h, radius, rgba, 1.0f);
}

static void Banner_Point(SDL_Vertex* v, float px, float py, const float* box, const float* uv, float alpha) {
    v->position.x = SDL_roundf(Px_X(px));
    v->position.y = SDL_roundf(Px_Y(py));
    v->color.r = v->color.g = v->color.b = 1.0f;
    v->color.a = alpha;
    v->tex_coord.x = uv[0] + (px - box[0]) / box[2] * uv[2];
    v->tex_coord.y = uv[1] + (py - box[1]) / box[3] * uv[3];
}

static void Draw_Banner(const image_t* image, float x, float y, float w, float h, float radius, float alpha) {
    const float box[4] = {x, y, w, h};
    const float solid = x + w * 0.22f, gone = x + w * 0.64f;
    float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f}, have;
    SDL_Vertex v[24];
    int idx[64], nv = 1, ni = 0, i, steps = 5;

    Xf_Pick(x, y, w, h);
    alpha *= slideFade * xfA;
    if (!image->tex || w <= 0.0f || h <= 0.0f || alpha <= 0.0f) {
        return;
    }
    have = (float)image->w / (float)image->h;
    if (have > w / h) {
        uv[2] = w / h / have;
        uv[0] = (1.0f - uv[2]) * 0.5f;
    } else {
        uv[3] = have / (w / h);
        uv[1] = (1.0f - uv[3]) * 0.3f;
    }
    radius = SDL_min(radius, h * 0.5f);
    Banner_Point(&v[0], x + radius, y + h * 0.5f, box, uv, alpha);
    for (i = 0; i <= steps; i++) {
        float a = SDL_PI_F * (1.5f - 0.5f * (float)i / (float)steps);

        Banner_Point(&v[nv++], x + radius + radius * SDL_cosf(a), y + radius + radius * SDL_sinf(a), box, uv, alpha);
    }
    for (i = 0; i <= steps; i++) {
        float a = SDL_PI_F * (1.0f - 0.5f * (float)i / (float)steps);

        Banner_Point(&v[nv++], x + radius + radius * SDL_cosf(a), y + h - radius + radius * SDL_sinf(a), box, uv, alpha);
    }
    for (i = 1; i < nv - 1; i++) {
        idx[ni++] = 0;
        idx[ni++] = i;
        idx[ni++] = i + 1;
    }
    Banner_Point(&v[nv], x + radius, y, box, uv, alpha);
    Banner_Point(&v[nv + 1], solid, y, box, uv, alpha);
    Banner_Point(&v[nv + 2], gone, y, box, uv, 0.0f);
    Banner_Point(&v[nv + 3], x + radius, y + h, box, uv, alpha);
    Banner_Point(&v[nv + 4], solid, y + h, box, uv, alpha);
    Banner_Point(&v[nv + 5], gone, y + h, box, uv, 0.0f);
    for (i = 0; i < 2; i++) {
        idx[ni++] = nv + i;
        idx[ni++] = nv + i + 1;
        idx[ni++] = nv + i + 4;
        idx[ni++] = nv + i;
        idx[ni++] = nv + i + 4;
        idx[ni++] = nv + i + 3;
    }
    nv += 6;
    SDL_RenderGeometry(renderer, image->tex, v, nv, idx, ni);
}

static void Draw_Spin(const image_t* image, float x, float y, float angle, Uint32 rgba) {
    SDL_FRect dst;

    if (!image->tex) {
        return;
    }
    Xf_Pick(x, y, (float)image->w / uiScale, (float)image->h / uiScale);
    rgba = Col_Fade(rgba);
    dst.x = SDL_roundf(Px_X(x));
    dst.y = SDL_roundf(Px_Y(y));
    dst.w = (float)image->w * xfS;
    dst.h = (float)image->h * xfS;
    SDL_SetTextureColorMod(image->tex, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
    SDL_SetTextureAlphaMod(image->tex, (Uint8)rgba);
    SDL_RenderTextureRotated(renderer, image->tex, NULL, &dst, angle, NULL, SDL_FLIP_NONE);
}

static void Draw_Icon(const image_t* image, float x, float y, float size, Uint32 rgba) {
    SDL_FRect dst;

    if (!image->tex) {
        return;
    }
    Xf_Pick(x, y, size, size);
    rgba = Col_Fade(rgba);
    dst.x = SDL_roundf(Px_X(x));
    dst.y = SDL_roundf(Px_Y(y));
    dst.w = SDL_roundf(Px_X(x + size)) - dst.x;
    dst.h = SDL_roundf(Px_Y(y + size)) - dst.y;
    SDL_SetTextureColorMod(image->tex, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
    SDL_SetTextureAlphaMod(image->tex, (Uint8)rgba);
    SDL_RenderTexture(renderer, image->tex, NULL, &dst);
}

static Uint32 Text_Code(const char** text) {
    const unsigned char* p = (const unsigned char*)*text;
    Uint32 c = *p++;

    if (c >= 0xf0 && p[0] && p[1] && p[2]) {
        c = ((c & 0x07) << 18) | ((Uint32)(p[0] & 0x3f) << 12) | ((Uint32)(p[1] & 0x3f) << 6) | (p[2] & 0x3f);
        p += 3;
    } else if (c >= 0xe0 && p[0] && p[1]) {
        c = ((c & 0x0f) << 12) | ((Uint32)(p[0] & 0x3f) << 6) | (p[1] & 0x3f);
        p += 2;
    } else if (c >= 0xc0 && p[0]) {
        c = ((c & 0x1f) << 6) | (p[0] & 0x3f);
        p += 1;
    }
    *text = (const char*)p;
    return c;
}

static int Utf8_Put(char* out, Uint32 c) {
    if (c < 0x80) {
        out[0] = (char)c;
        return 1;
    }
    if (c < 0x800) {
        out[0] = (char)(0xc0 | (c >> 6));
        out[1] = (char)(0x80 | (c & 0x3f));
        return 2;
    }
    if (c < 0x10000) {
        out[0] = (char)(0xe0 | (c >> 12));
        out[1] = (char)(0x80 | ((c >> 6) & 0x3f));
        out[2] = (char)(0x80 | (c & 0x3f));
        return 3;
    }
    out[0] = (char)(0xf0 | (c >> 18));
    out[1] = (char)(0x80 | ((c >> 12) & 0x3f));
    out[2] = (char)(0x80 | ((c >> 6) & 0x3f));
    out[3] = (char)(0x80 | (c & 0x3f));
    return 4;
}

static Uint32 Upper_Cp(Uint32 c) {
    if (c >= 'a' && c <= 'z') {
        return c - 32;
    }
    if (c < 0xe0) {
        return c;
    }
    if (c <= 0xfe) {
        return c == 0xf7 ? c : c - 32;
    }
    if (c == 0xff) {
        return 0x178;
    }
    if (c <= 0x17f) {
        if (c == 0x138 || c == 0x149 || c == 0x17f) {
            return c;
        }
        if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e)) {
            return (c & 1) ? c : c - 1;
        }
        return (c & 1) ? c - 1 : c;
    }
    if (c >= 0x3b1 && c <= 0x3cb) {
        return c == 0x3c2 ? 0x3a3 : c - 0x20;
    }
    if (c == 0x3ac) {
        return 0x386;
    }
    if (c >= 0x3ad && c <= 0x3af) {
        return c - 0x25;
    }
    if (c == 0x3cc) {
        return 0x38c;
    }
    if (c == 0x3cd || c == 0x3ce) {
        return c - 0x3f;
    }
    if (c >= 0x430 && c <= 0x44f) {
        return c - 0x20;
    }
    if (c >= 0x450 && c <= 0x45f) {
        return c - 0x50;
    }
    if ((c >= 0x460 && c <= 0x481) || (c >= 0x48a && c <= 0x4bf) || (c >= 0x4d0 && c <= 0x52f) || (c >= 0x1e00 && c <= 0x1e95) ||
        (c >= 0x1ea0 && c <= 0x1eff)) {
        return (c & 1) ? c - 1 : c;
    }
    if (c >= 0x4c1 && c <= 0x4ce) {
        return (c & 1) ? c : c - 1;
    }
    if (c >= 0x561 && c <= 0x586) {
        return c - 0x30;
    }
    if (c >= 0xff41 && c <= 0xff5a) {
        return c - 0x20;
    }
    return c;
}

static int Text_Next(const char** text) {
    Uint32 c = Text_Code(text);

    switch (c) {
        case 0x2018:
        case 0x2019:
            return '\'';
        case 0x201c:
        case 0x201d:
            return '"';
        case 0x2013:
        case 0x2014:
            return '-';
        case 0x2022:
            return 0xb7;
        case 0x2026:
            return '.';
        case 0x2192:
            return '>';
        default:
            break;
    }
    return c < 32 ? '?' : (int)c;
}

static float Text_Width(int fontIndex, const char* text, int bytes) {
    const char* end = bytes < 0 ? text + strlen(text) : text + bytes;
    float w = 0.0f;
    int count = 0;

    if (!fontsReady) {
        return (float)(end - text) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    }
    while (text < end && *text) {
        SDL_Texture* tex;

        w += Glyph_Get(fontIndex, (Uint32)Text_Next(&text), &tex)->advance;
        count++;
    }
    if (count > 1) {
        w += (float)(count - 1) * textTrack * uiScale;
    }
    return w / uiScale;
}

static const char* Text_Upper(const char* text) {
    static char out[4][192];
    static int slot;
    char* o = out[slot = (slot + 1) & 3];
    size_t n = 0;

    while (*text) {
        const char* start = text;
        Uint32 c = Text_Code(&text);
        Uint32 u = Upper_Cp(c);
        size_t len = (size_t)(text - start);
        char enc[4];

        if (n + len >= sizeof(out[0])) {
            break;
        }
        if (u != c && (size_t)Utf8_Put(enc, u) == len) {
            SDL_memcpy(o + n, enc, len);
        } else {
            SDL_memcpy(o + n, start, len);
        }
        n += len;
    }
    o[n] = 0;
    return o;
}

static const char* Text_Fit(int fontIndex, const char* text, float width) {
    static char out[512];
    int n = (int)strlen(text), cut;
    float dots;

    if (Text_Width(fontIndex, text, n) <= width) {
        return text;
    }
    dots = Text_Width(fontIndex, "...", -1);
    while (n > 0 && Text_Width(fontIndex, text, n) + dots > width) {
        n--;
        while (n > 0 && ((unsigned char)text[n] & 0xc0) == 0x80) {
            n--;
        }
    }
    cut = n;
    while (cut > n / 2 && text[cut] != ' ') {
        cut--;
    }
    if (cut > n / 2) {
        n = cut;
    }
    while (n > 0 && (text[n - 1] == ' ' || text[n - 1] == ',' || text[n - 1] == '(' || text[n - 1] == ':' || text[n - 1] == '.')) {
        n--;
    }
    if (n > (int)sizeof(out) - 4) {
        n = (int)sizeof(out) - 4;
    }
    memcpy(out, text, (size_t)n);
    memcpy(out + n, "...", 4);
    return out;
}

static void Draw_Glyph(int fontIndex, Uint32 cp, float* px, float py, Uint32 rgba, SDL_Texture** last, bool track);

static void Draw_Text(int fontIndex, float x, float y, Uint32 rgba, const char* text, int bytes) {
    const char* end = bytes < 0 ? text + strlen(text) : text + bytes;
    font_t* font = &fonts[fontIndex];
    SDL_Texture* last = NULL;
    float px, py;

    Xf_Pick(x, y, 0.0f, 0.0f);
    rgba = Col_Fade(rgba);
    px = SDL_roundf(Px_X(x));
    py = SDL_roundf(Px_Y(y) + font->ascent * xfS);

    if (!fontsReady) {
        char line[256];

        SDL_snprintf(line, sizeof(line), "%.*s", (int)(end - text), text);
        Draw_Color(rgba);
        SDL_RenderDebugText(renderer, Px_X(x), Px_Y(y), line);
        return;
    }
    while (text < end && *text) {
        Uint32 cp = (Uint32)Text_Next(&text);

        Draw_Glyph(fontIndex, cp, &px, py, rgba, &last, true);
    }
}

static void Draw_Glyph(int fontIndex, Uint32 cp, float* px, float py, Uint32 rgba, SDL_Texture** last, bool track) {
    SDL_Texture* tex;
    const glyph_t* g = Glyph_Get(fontIndex, cp, &tex);
    const cell_t* cell;
    float base = SDL_floorf(*px);
    int shift = (int)((*px - base) * FONT_SHIFTS + 0.5f);

    if (shift >= FONT_SHIFTS) {
        shift = 0;
        base += 1.0f;
    }
    cell = &g->cells[shift];
    if (cell->w > 0 && cell->h > 0) {
        SDL_FRect src, dst;

        if (g->color) {
            *last = NULL;
            SDL_SetTextureColorMod(tex, 255, 255, 255);
            SDL_SetTextureAlphaMod(tex, (Uint8)rgba);
        } else if (tex != *last) {
            *last = tex;
            SDL_SetTextureColorMod(tex, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
            SDL_SetTextureAlphaMod(tex, (Uint8)rgba);
        }
        src.x = (float)cell->ax;
        src.y = (float)cell->ay;
        src.w = (float)cell->w;
        src.h = (float)cell->h;
        dst.x = base + (float)cell->ox * xfS;
        dst.y = py + (float)cell->oy * xfS;
        dst.w = src.w * xfS;
        dst.h = src.h * xfS;
        SDL_RenderTexture(renderer, tex, &src, &dst);
    }
    if (track || g->advance > 0.0f) {
        *px += (g->advance + textTrack * uiScale) * xfS;
    }
}

static int Hex_Digit(char c) {
    return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10;
}

static Uint32 Name_Readable(int r, int g, int b) {
    float lum = (0.299f * (float)r + 0.587f * (float)g + 0.114f * (float)b) / 255.0f;

    if (lum > 0.85f) {
        return 0;
    }
    if (lum > 0.55f) {
        float f = 0.55f / lum;

        r = (int)SDL_roundf((float)r * f);
        g = (int)SDL_roundf((float)g * f);
        b = (int)SDL_roundf((float)b * f);
    }
    return ((Uint32)r << 24) | ((Uint32)g << 16) | ((Uint32)b << 8) | 0xFFu;
}

static int Name_Code(const char* p, Uint32* col) {
    static const Uint32 digits[10] = {0x5a6d7d, 0xcc0000, 0x008800, 0x998800, 0x2855cc, 0x2b8f83, 0x8a2be2, 0, 0x5a6d7d, 0x606060};
    static const Uint32 letters[26] = {0xcc0000, 0xcc3600, 0xcc6600, 0xcc9500, 0x998800, 0x7a9500, 0x559500, 0x2e9500, 0x008800,
                                       0x00954a, 0x00956b, 0x00958c, 0x2b8f83, 0x0077b8, 0x0066cc, 0x2855cc, 0x2233cc, 0x4422cc,
                                       0x6622cc, 0x8a2be2, 0x8a2be2, 0xb02299, 0xb02277, 0xcc2255, 0,        0x606060};
    unsigned char c;
    Uint32 rgb;

    if (p[0] != '^' || !p[1]) {
        return 0;
    }
    c = (unsigned char)p[1];
    if (c == 'x' || c == 'X') {
        if (c == 'x' && SDL_isxdigit((unsigned char)p[2]) && SDL_isxdigit((unsigned char)p[3]) && SDL_isxdigit((unsigned char)p[4])) {
            *col = Name_Readable(Hex_Digit(p[2]) * 17, Hex_Digit(p[3]) * 17, Hex_Digit(p[4]) * 17);
            return 5;
        }
        return 0;
    }
    if (SDL_isdigit(c)) {
        rgb = digits[c - '0'];
    } else if (SDL_isalpha(c)) {
        rgb = letters[SDL_tolower(c) - 'a'];
    } else {
        return 0;
    }
    *col = rgb ? (rgb << 8) | 0xFFu : 0;
    return 2;
}

static void Name_Plain(const char* raw, char* out, size_t size) {
    size_t n = 0;
    Uint32 col;
    int skip;

    while (*raw == ' ') {
        raw++;
    }
    while (*raw) {
        const char* start = raw;
        size_t len;

        if ((skip = Name_Code(raw, &col)) > 0) {
            raw += skip;
            continue;
        }
        Text_Code(&raw);
        len = (size_t)(raw - start);
        if (n + len >= size) {
            break;
        }
        SDL_memcpy(out + n, start, len);
        n += len;
    }
    while (n > 0 && out[n - 1] == ' ') {
        n--;
    }
    out[n] = '\0';
}

static int Arabic_Forms(Uint32 c, Uint32* base) {
    static const Uint16 starts[42] = {0xfe80, 0xfe81, 0xfe83, 0xfe85, 0xfe87, 0xfe89, 0xfe8d, 0xfe8f, 0xfe93, 0xfe95, 0xfe99,
                                      0xfe9d, 0xfea1, 0xfea5, 0xfea9, 0xfeab, 0xfead, 0xfeaf, 0xfeb1, 0xfeb5, 0xfeb9, 0xfebd,
                                      0xfec1, 0xfec5, 0xfec9, 0xfecd, 0,      0,      0,      0,      0,      0,      0xfed1,
                                      0xfed5, 0xfed9, 0xfedd, 0xfee1, 0xfee5, 0xfee9, 0xfeed, 0xfeef, 0xfef1};
    static const Uint8 forms[42] = {1, 2, 2, 2, 2, 4, 2, 4, 2, 4, 4, 4, 4, 4, 2, 2, 2, 2, 4, 4, 4,
                                    4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 4};

    if (c < 0x621 || c > 0x64a) {
        return 0;
    }
    *base = starts[c - 0x621];
    return forms[c - 0x621];
}

static bool Rune_Mark(Uint32 c) {
    return (c >= 0x300 && c <= 0x36f) || (c >= 0x483 && c <= 0x489) || (c >= 0x591 && c <= 0x5bd) || (c >= 0x610 && c <= 0x61a) ||
           (c >= 0x64b && c <= 0x65f) || c == 0x670 || (c >= 0x6d6 && c <= 0x6ed) || (c >= 0x20d0 && c <= 0x20ff);
}

static bool Rune_Rtl(Uint32 c) {
    return (c >= 0x590 && c <= 0x8ff && !Rune_Mark(c)) || (c >= 0xfb1d && c <= 0xfdff) || (c >= 0xfe70 && c <= 0xfefc);
}

static bool Rune_Neutral(Uint32 c) {
    return c == ' ' || (c < 0x80 && !SDL_isalnum((int)c)) || (c >= 0xa0 && c <= 0xbf) || (c >= 0x2000 && c <= 0x2bff);
}

static int Arabic_Shape(nameRune_t* r, int n) {
    nameRune_t src[NAME_RUNES];
    Uint32 base = 0, other;
    int i, j, k, m = 0, forms;
    bool joinPrev, joinNext;

    SDL_memcpy(src, r, (size_t)n * sizeof(*r));
    for (i = 0; i < n; i++) {
        if (!src[i].cp) {
            continue;
        }
        r[m] = src[i];
        forms = src[i].cp == 0x640 ? 4 : Arabic_Forms(src[i].cp, &base);
        if (forms) {
            for (j = i - 1; j >= 0 && Rune_Mark(src[j].cp); j--) {
            }
            for (k = i + 1; k < n && Rune_Mark(src[k].cp); k++) {
            }
            joinPrev = forms >= 2 && j >= 0 && (src[j].cp == 0x640 || Arabic_Forms(src[j].cp, &other) == 4);
            joinNext = forms == 4 && k < n && (src[k].cp == 0x640 || Arabic_Forms(src[k].cp, &other) >= 2);
            if (src[i].cp == 0x644 && k < n &&
                (src[k].cp == 0x622 || src[k].cp == 0x623 || src[k].cp == 0x625 || src[k].cp == 0x627)) {
                r[m].cp = (src[k].cp == 0x622 ? 0xfef5 : src[k].cp == 0x623 ? 0xfef7 : src[k].cp == 0x625 ? 0xfef9 : 0xfefb) +
                          (joinPrev ? 1 : 0);
                src[k].cp = 0;
            } else if (src[i].cp != 0x640 && base) {
                r[m].cp = base + (forms == 4 && joinPrev && joinNext ? 3 : forms == 4 && joinNext ? 2 : joinPrev ? 1 : 0);
            }
        }
        m++;
    }
    return m;
}

static void Runes_Reorder(nameRune_t* r, int n) {
    nameRune_t tmp[NAME_RUNES];
    int i, j, end, last, k, o;

    for (i = 0; i < n;) {
        if (!Rune_Rtl(r[i].cp)) {
            i++;
            continue;
        }
        end = i + 1;
        for (j = i + 1; j < n; j++) {
            if (Rune_Rtl(r[j].cp) || (Rune_Mark(r[j].cp) && end == j)) {
                end = j + 1;
            } else if (!Rune_Neutral(r[j].cp) && !Rune_Mark(r[j].cp)) {
                break;
            }
        }
        SDL_memcpy(tmp, r + i, (size_t)(end - i) * sizeof(*r));
        o = i;
        for (last = end - i - 1; last >= 0; last = k - 1) {
            for (k = last; k > 0 && Rune_Mark(tmp[k].cp); k--) {
            }
            SDL_memcpy(r + o, tmp + k, (size_t)(last - k + 1) * sizeof(*r));
            o += last - k + 1;
        }
        i = end;
    }
}


static int Name_Runes(const char* raw, nameRune_t* out, int max) {
    Uint32 col = 0, code;
    int n = 0, skip, i;

    while (*raw && n < max) {
        Uint32 c;

        if ((skip = Name_Code(raw, &code)) > 0) {
            col = code;
            raw += skip;
            continue;
        }
        c = (Uint32)Text_Next(&raw);
        c = Upper_Cp(c);
        if (Glyph_Ignored(c)) {
            continue;
        }
        out[n].cp = c;
        out[n].col = col;
        n++;
    }
    while (n > 0 && out[n - 1].cp == ' ') {
        n--;
    }
    for (i = 0; i < n && out[i].cp == ' '; i++) {
    }
    if (i > 0) {
        SDL_memmove(out, out + i, (size_t)(n - i) * sizeof(*out));
        n -= i;
    }
    n = Arabic_Shape(out, n);
    Runes_Reorder(out, n);
    return n;
}

static float Runes_Width(int fontIndex, const nameRune_t* r, int n) {
    float w = 0.0f;
    int i;

    for (i = 0; i < n; i++) {
        SDL_Texture* tex;
        const glyph_t* g = Glyph_Get(fontIndex, r[i].cp, &tex);

        if (g->advance > 0.0f) {
            w += g->advance + textTrack * uiScale;
        }
    }
    return w / uiScale;
}

static void Draw_Runes(int fontIndex, float x, float y, Uint32 rgba, const nameRune_t* r, int n) {
    SDL_Texture* last = NULL;
    Uint32 lastCol = 0;
    float px, py;
    int i;

    if (!fontsReady) {
        return;
    }
    Xf_Pick(x, y, 0.0f, 0.0f);
    rgba = Col_Fade(rgba);
    px = SDL_roundf(Px_X(x));
    py = SDL_roundf(Px_Y(y) + fonts[fontIndex].ascent * xfS);
    for (i = 0; i < n; i++) {
        Uint32 col = r[i].col && !runePlain ? ((r[i].col & 0xFFFFFF00u) | (rgba & 0xFFu)) : rgba;

        if (col != lastCol) {
            lastCol = col;
            last = NULL;
        }
        Draw_Glyph(fontIndex, r[i].cp, &px, py, col, &last, false);
    }
}

static float Text_Mid(int fontIndex, float mid) {
    if (!fontsReady) {
        return mid - (float)SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * 0.5f;
    }
    return mid + (fonts[fontIndex].cap * 0.5f - fonts[fontIndex].ascent) / uiScale;
}

static float Font_Height(int fontIndex) {
    return fontsReady ? fonts[fontIndex].height / uiScale : (float)SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 4.0f;
}

static float Notes_Fade(float y, float lineH) {
    float mid = y + lineH * 0.5f, a = 1.0f, d;

    if (notesScroll > 0.5f) {
        d = (mid - notesTop) / 30.0f;
        a = d < a ? d : a;
    }
    if (notesHeight - notesView - notesScroll > 0.5f) {
        d = (notesLow - mid) / 30.0f;
        a = d < a ? d : a;
    }
    return a < 0.0f ? 0.0f : a;
}

static Uint32 Wrap_Peek(const char* s, const char** next) {
    const char* q = s;
    Uint32 c = SDL_StepUTF8(&q, NULL);

    *next = q > s ? q : s + 1;
    return c;
}

static bool Wrap_Cjk(Uint32 c) {
    return (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF) ||
           (c >= 0xFF00 && c <= 0xFFEF) || c >= 0x20000;
}

static bool Wrap_Closing(Uint32 c) {
    return c == 0x3001 || c == 0x3002 || c == 0x300D || c == 0x300F || c == 0x3011 || c == 0x30FC || c == 0xFF01 ||
           c == 0xFF09 || c == 0xFF0C || c == 0xFF0E || c == 0xFF1A || c == 0xFF1B || c == 0xFF1F;
}

static bool Wrap_Opening(Uint32 c) {
    return c == 0x300C || c == 0x300E || c == 0x3010 || c == 0xFF08;
}

static const char* Wrap_Unit(const char* p) {
    const char* q = p;
    const char* n;
    Uint32 c = Wrap_Peek(q, &n);

    if (Wrap_Cjk(c)) {
        while (Wrap_Opening(c) && *n) {
            q = n;
            c = Wrap_Peek(q, &n);
        }
        q = n;
    } else {
        while (*q && *q != ' ' && !Wrap_Cjk(c)) {
            q = n;
            c = *q ? Wrap_Peek(q, &n) : 0;
        }
        if (q == p) {
            return n;
        }
    }
    while (*q && Wrap_Closing(Wrap_Peek(q, &n))) {
        q = n;
    }
    return q;
}

static const char* Wrap_Split(int fontIndex, const char* text, const char* end, float width) {
    const char* fit = NULL;
    const char* q = text;
    const char* n;

    while (q < end) {
        Wrap_Peek(q, &n);
        if (fit && Text_Width(fontIndex, text, (int)(n - text)) > width) {
            break;
        }
        fit = n;
        q = n;
    }
    return fit ? fit : end;
}

static float Draw_Wrapped(int fontIndex, float x, float y, float width, float lineH, Uint32 rgba, const char* text) {
    while (*text) {
        const char* p = text;
        const char* fit = NULL;
        float fade;

        while (*p) {
            const char* word = Wrap_Unit(p);

            if (Text_Width(fontIndex, text, (int)(word - text)) > width) {
                if (!fit) {
                    fit = Wrap_Split(fontIndex, text, word, width);
                }
                break;
            }
            fit = word;
            p = word;
            while (*p == ' ') {
                p++;
            }
        }
        if (!fit) {
            fit = text + strlen(text);
        }
        fade = wrapPlain ? 1.0f : notesDry ? 0.0f : Notes_Fade(y, lineH);
        if (fade > 0.0f && (wrapPlain || (y + lineH > notesTop && y < notesLow))) {
            Draw_Text(fontIndex, x, y + (lineH - Font_Height(fontIndex)) * 0.5f, Col_Alpha(rgba, fade), text, (int)(fit - text));
        }
        y += lineH;
        text = fit;
        while (*text == ' ') {
            text++;
        }
    }
    return y;
}

static float Draw_Para(int fontIndex, float x, float y, float width, float lineH, Uint32 rgba, const char* text) {
    char part[1024];
    const char *end, *start = text;

    wrapPlain = true;
    for (;;) {
        size_t n, i, o = 0;

        end = strchr(text, '\n');
        n = end ? (size_t)(end - text) : strlen(text);
        for (i = 0; i < n && o < sizeof(part) - 1; i++) {
            if (text[i] != '\r') {
                part[o++] = text[i];
            }
        }
        part[o] = '\0';
        y = o || (!end && text == start) ? Draw_Wrapped(fontIndex, x, y, width, lineH, rgba, part) : y + lineH * 0.5f;
        if (!end) {
            break;
        }
        text = end + 1;
    }
    wrapPlain = false;
    return y;
}

static int Notes_Line(const char** cursor, char* line, size_t size, const char** text) {
    const char* p = *cursor;
    const char* end = strchr(p, '\n');
    size_t n = end ? (size_t)(end - p) : strlen(p);
    size_t i = 0, o = 0;
    int kind = LINE_TEXT;

    *cursor = p + n + (end ? 1 : 0);
    *text = line;
    while (i < n && (p[i] == ' ' || p[i] == '\t')) {
        i++;
    }
    if (i < n && p[i] == '#') {
        kind = LINE_HEAD;
        while (i < n && (p[i] == '#' || p[i] == ' ')) {
            i++;
        }
    } else if (i + 1 < n && (p[i] == '-' || p[i] == '*') && p[i + 1] == ' ') {
        kind = LINE_BULLET;
        i += 2;
    }
    for (; i < n && o < size - 1; i++) {
        if (p[i] == '[') {
            const char* close = memchr(p + i, ']', n - i);
            const char* stop = close && close + 1 < p + n && close[1] == '(' ? memchr(close, ')', (size_t)(p + n - close)) : NULL;

            if (stop) {
                for (i++; p + i < close && o < size - 1; i++) {
                    if (p[i] != '*' && p[i] != '`') {
                        line[o++] = p[i];
                    }
                }
                i = (size_t)(stop - p);
                continue;
            }
        }
        if (p[i] != '\r' && p[i] != '*' && p[i] != '`') {
            line[o++] = p[i];
        }
    }
    while (o > 0 && line[o - 1] == ' ') {
        o--;
    }
    line[o] = '\0';
    if (!o || (o >= 3 && strspn(line, "-") == o)) {
        return LINE_BLANK;
    }
    return kind;
}

static float Draw_Notes(float x, float y, float width, float alpha) {
    char line[512];
    const char* p = langNotes[lang][0] ? langNotes[lang] : latestNotes;
    const char* q = langNotes[lang][0] ? "" : latestNotes;
    const char* end = NULL;
    const char* text;
    bool first = true;

    while (*q) {
        const char* at = q;

        if (Notes_Line(&q, line, sizeof(line), &text) == LINE_HEAD && !SDL_strcasecmp(text, "English")) {
            if (lang != LANG_ES) {
                p = q;
            } else {
                end = at;
            }
            break;
        }
    }
    while (*p && p != end) {
        switch (Notes_Line(&p, line, sizeof(line), &text)) {
            case LINE_BLANK:
                continue;
            case LINE_HEAD:
                if (!SDL_strcasecmp(text, "Changelog")) {
                    continue;
                }
                textTrack = TRACK_CAPS;
                y = Draw_Wrapped(FONT_BRAND, x, y + (first ? 0.0f : 22.0f), width, 28.0f, Col_Alpha(COL_WHITE, alpha), Text_Upper(text)) + 6.0f;
                textTrack = 0.0f;
                break;
            case LINE_BULLET:
                if (!notesDry) {
                    Draw_Round(x + 1.0f, y + NOTES_LINE * 0.5f - 3.0f, 6.0f, 6.0f, 3.0f, Col_Alpha(COL_W40, alpha * Notes_Fade(y, NOTES_LINE)));
                }
                y = Draw_Wrapped(FONT_BODY, x + 20.0f, y, width - 20.0f, NOTES_LINE, Col_Alpha(COL_W85, alpha), text) + 8.0f;
                break;
            default:
                y = Draw_Wrapped(FONT_BODY, x, y, width, NOTES_LINE, Col_Alpha(COL_W85, alpha), text) + 8.0f;
                break;
        }
        first = false;
    }
    return y;
}

static bool Version_Parts(const char* s, long parts[4]) {
    int i;

    parts[0] = parts[1] = parts[2] = 0;
    parts[3] = LONG_MAX;
    for (i = 0; i < 3 && *s >= '0' && *s <= '9'; i++) {
        parts[i] = strtol(s, (char**)&s, 10);
        if (*s == '.' && i < 2) {
            s++;
        }
    }
    if (i && !strncmp(s, "-preview-", 9) && s[9] >= '0' && s[9] <= '9') {
        parts[3] = strtol(s + 9, (char**)&s, 10);
    }
    return i && !*s;
}

static int Version_Compare(const char* a, const char* b) {
    long x[4], y[4];
    int i;

    Version_Parts(a, x);
    Version_Parts(b, y);
    for (i = 0; i < 4; i++) {
        if (x[i] != y[i]) {
            return x[i] < y[i] ? -1 : 1;
        }
    }
    return 0;
}

static const char* Json_Value(const char* text, const char* key) {
    const char* p = strstr(text, key);

    if (!p) {
        return NULL;
    }
    p += strlen(key);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ':') {
        p++;
    }
    return p;
}

static void Json_Text(const char* p, char* out, int size);

static void Lang_Use(int id) {
    lang = id;
    texts = textsLang[id];
}

static int Lang_Find(const char* code) {
    int i;

    for (i = 0; code && i < LANG_COUNT; i++) {
        if (!SDL_strcasecmp(code, langCodes[i])) {
            return i;
        }
    }
    return -1;
}

static int Lang_Detect(void) {
    SDL_Locale** locales;
    int count = 0, i, found = -1;

    locales = SDL_GetPreferredLocales(&count);
    for (i = 0; locales && i < count && found < 0; i++) {
        const char* c = locales[i]->country;

        if (!locales[i]->language) {
            continue;
        }
        if (!SDL_strcasecmp(locales[i]->language, "zh") && c && (!SDL_strcasecmp(c, "TW") || !SDL_strcasecmp(c, "HK") || !SDL_strcasecmp(c, "MO"))) {
            continue;
        }
        found = Lang_Find(locales[i]->language);
    }
    SDL_free(locales);
    return found >= 0 ? found : LANG_EN;
}

static void Texts_Load(void) {
    static const unsigned char* const files[LANG_COUNT] = {localeEs, localeEn, localePt, localeRu, localeDe, localeZh, localeJa};
    char key[64], value[1024];
    int i, l;

    for (l = 0; l < LANG_COUNT; l++) {
        for (i = 0; i < TXT_COUNT; i++) {
            const char* p;

            SDL_snprintf(key, sizeof(key), "\"%s\"", textIds[i]);
            p = Json_Value((const char*)files[l], key);
            if (!p) {
                p = Json_Value((const char*)(l == LANG_ES ? localeEs : localeEn), key);
            }
            Json_Text(p, value, sizeof(value));
            textsLang[l][i] = SDL_strdup(value[0] ? value : textIds[i]);
        }
    }
    Lang_Use(Lang_Detect());
#ifdef LAUNCHER_SHOT
    if (Lang_Find(SDL_getenv("LAUNCHER_LANG")) >= 0) {
        Lang_Use(Lang_Find(SDL_getenv("LAUNCHER_LANG")));
    }
#endif
}

static void Json_Text(const char* p, char* out, int size) {
    int n = 0;

    out[0] = '\0';
    if (!p || *p != '"') {
        return;
    }
    for (p++; *p && *p != '"' && n < size - 4; p++) {
        if (*p != '\\') {
            if ((unsigned char)*p >= 0x20) {
                out[n++] = *p;
            }
            continue;
        }
        if (!*++p) {
            break;
        }
        if (*p == 'n') {
            out[n++] = '\n';
        } else if (*p == 't') {
            out[n++] = ' ';
        } else if (*p == 'u') {
            unsigned cp = 0;
            int i;

            for (i = 1; i <= 4 && p[i]; i++) {
                cp = (cp << 4) | (unsigned)(p[i] <= '9' ? p[i] - '0' : (p[i] | 0x20) - 'a' + 10);
            }
            if (i <= 4) {
                break;
            }
            p += 4;
            if (cp >= 0xd800 && cp <= 0xdbff && p[1] == '\\' && p[2] == 'u' && SDL_isxdigit((unsigned char)p[3]) &&
                SDL_isxdigit((unsigned char)p[4]) && SDL_isxdigit((unsigned char)p[5]) && SDL_isxdigit((unsigned char)p[6])) {
                unsigned low = 0;

                for (i = 3; i <= 6; i++) {
                    low = (low << 4) | (unsigned)Hex_Digit(p[i]);
                }
                if (low >= 0xdc00 && low <= 0xdfff) {
                    cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
                    p += 6;
                }
            }
            if (cp >= 0x20 && (cp < 0xd800 || cp > 0xdfff)) {
                n += Utf8_Put(out + n, cp);
            }
        } else if (*p != 'r' && *p != 'b' && *p != 'f') {
            out[n++] = *p;
        }
    }
    out[n] = '\0';
}

static void Job_Add(size_t bytes) {
    jobBytes += (Sint64)bytes;
    SDL_SetAtomicInt(&jobKb, (int)(jobBytes >> 10));
}

typedef bool (*sink_t)(void* ctx, const void* data, size_t n);

typedef struct {
    Uint32 h[8];
    Uint64 bits;
    unsigned char block[64];
    size_t used;
} sha_t;

static const Uint32 shaK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
    0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
    0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
    0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
    0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

#define SHA_ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void Sha_Block(sha_t* sha, const unsigned char* p) {
    Uint32 w[64], a, b, c, d, e, f, g, h, t1, t2;
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = (Uint32)p[i * 4] << 24 | (Uint32)p[i * 4 + 1] << 16 | (Uint32)p[i * 4 + 2] << 8 | (Uint32)p[i * 4 + 3];
    }
    for (i = 16; i < 64; i++) {
        w[i] = (SHA_ROR(w[i - 2], 17) ^ SHA_ROR(w[i - 2], 19) ^ (w[i - 2] >> 10)) + w[i - 7] +
               (SHA_ROR(w[i - 15], 7) ^ SHA_ROR(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 16];
    }
    a = sha->h[0];
    b = sha->h[1];
    c = sha->h[2];
    d = sha->h[3];
    e = sha->h[4];
    f = sha->h[5];
    g = sha->h[6];
    h = sha->h[7];
    for (i = 0; i < 64; i++) {
        t1 = h + (SHA_ROR(e, 6) ^ SHA_ROR(e, 11) ^ SHA_ROR(e, 25)) + ((e & f) ^ (~e & g)) + shaK[i] + w[i];
        t2 = (SHA_ROR(a, 2) ^ SHA_ROR(a, 13) ^ SHA_ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    sha->h[0] += a;
    sha->h[1] += b;
    sha->h[2] += c;
    sha->h[3] += d;
    sha->h[4] += e;
    sha->h[5] += f;
    sha->h[6] += g;
    sha->h[7] += h;
}

static void Sha_Init(sha_t* sha) {
    static const Uint32 start[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

    memcpy(sha->h, start, sizeof(start));
    sha->bits = 0;
    sha->used = 0;
}

static void Sha_Update(sha_t* sha, const void* data, size_t n) {
    const unsigned char* p = data;

    sha->bits += (Uint64)n * 8;
    while (n > 0) {
        size_t take = 64 - sha->used;

        if (take > n) {
            take = n;
        }
        memcpy(sha->block + sha->used, p, take);
        sha->used += take;
        p += take;
        n -= take;
        if (sha->used == 64) {
            Sha_Block(sha, sha->block);
            sha->used = 0;
        }
    }
}

static void Sha_Final(sha_t* sha, unsigned char* digest) {
    int i;

    sha->block[sha->used++] = 0x80;
    if (sha->used > 56) {
        memset(sha->block + sha->used, 0, 64 - sha->used);
        Sha_Block(sha, sha->block);
        sha->used = 0;
    }
    memset(sha->block + sha->used, 0, 56 - sha->used);
    for (i = 0; i < 8; i++) {
        sha->block[56 + i] = (unsigned char)(sha->bits >> (56 - i * 8));
    }
    Sha_Block(sha, sha->block);
    for (i = 0; i < 32; i++) {
        digest[i] = (unsigned char)(sha->h[i / 4] >> (24 - (i % 4) * 8));
    }
}

static SDL_SpinLock httpNoteLock;

static void Http_Note(const char* address, const char* kind, long code) {
    char path[1200], line[640];
    SDL_Time now;
    SDL_DateTime dt;
    SDL_IOStream* io;
    int cut = 0, len;

    if (!basePath[0]) {
        return;
    }
    while (address[cut] && address[cut] != '?' && address[cut] != '#' && cut < 400) {
        cut++;
    }
    SDL_zero(dt);
    if (SDL_GetCurrentTime(&now)) {
        SDL_TimeToDateTime(now, &dt, true);
    }
    len = SDL_snprintf(line, sizeof(line), "%04d-%02d-%02d %02d:%02d:%02d %.*s %s %ld\n", dt.year, dt.month, dt.day, dt.hour, dt.minute,
                       dt.second, cut, address, kind, code);
    if (len <= 0) {
        return;
    }
    len = SDL_min(len, (int)sizeof(line) - 1);
    SDL_snprintf(path, sizeof(path), "%sbaseqz/launcher.log", basePath);
    SDL_LockSpinlock(&httpNoteLock);
    io = SDL_IOFromFile(path, "ab");
    if (io && SDL_GetIOSize(io) > 262144) {
        SDL_CloseIO(io);
        io = SDL_IOFromFile(path, "wb");
    }
    if (io) {
        SDL_WriteIO(io, line, (size_t)len);
        SDL_CloseIO(io);
    }
    SDL_UnlockSpinlock(&httpNoteLock);
}

#ifdef _WIN32
static HINTERNET Http_Open(const char* address, const char* body, HINTERNET* session, HINTERNET* connect, int wait) {
    URL_COMPONENTS uc;
    wchar_t url[1024], host[256], path[1024];
    HINTERNET request = NULL;
    DWORD status = 0, statusLen = sizeof(status);

    *session = NULL;
    *connect = NULL;
    if (!MultiByteToWideChar(CP_UTF8, 0, address, -1, url, 1024)) {
        return NULL;
    }
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(url, 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) {
        return NULL;
    }
    *session = WinHttpOpen(L"quakezero", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (*session) {
        WinHttpSetTimeouts(*session, 5000, 5000, 5000, wait);
        *connect = WinHttpConnect(*session, host, uc.nPort, 0);
    }
    if (*connect) {
        request = WinHttpOpenRequest(*connect, body ? L"POST" : L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    }
    if (request &&
        (body ? WinHttpSendRequest(request, L"Content-Type: application/json\r\n", (DWORD)-1L, (LPVOID)body, (DWORD)SDL_strlen(body),
                                   (DWORD)SDL_strlen(body), 0)
              : WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) &&
        WinHttpReceiveResponse(request, NULL) &&
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status,
                            &statusLen, WINHTTP_NO_HEADER_INDEX) &&
        status == 200) {
        return request;
    }
    if (status) {
        Http_Note(address, "http", (long)status);
    } else {
        Http_Note(address, "error", (long)GetLastError());
    }
    if (request) {
        WinHttpCloseHandle(request);
    }
    return NULL;
}

static void Http_Close(HINTERNET session, HINTERNET connect, HINTERNET request) {
    if (request) {
        WinHttpCloseHandle(request);
    }
    if (connect) {
        WinHttpCloseHandle(connect);
    }
    if (session) {
        WinHttpCloseHandle(session);
    }
}

static bool Http_Send(const char* address, const char* body, int wait, sink_t sink, void* ctx) {
    HINTERNET session, connect;
    HINTERNET request = Http_Open(address, body, &session, &connect, wait);
    unsigned char* block = request ? malloc(ZIP_BLOCK) : NULL;
    DWORD got = 0;
    bool ok = block != NULL;

    while (ok) {
        if (!WinHttpReadData(request, block, ZIP_BLOCK, &got)) {
            ok = false;
        } else if (!got) {
            break;
        } else {
            ok = sink(ctx, block, got);
        }
    }
    free(block);
    Http_Close(session, connect, request);
    return ok;
}

static bool Link_Save(const char* exe, const char* dir, const char* path, const wchar_t* args, int show) {
    wchar_t target[1024], work[1024], link[1024];
    IShellLinkW* shell = NULL;
    IPersistFile* file = NULL;
    HRESULT init;
    wchar_t* c;
    bool ok = false;

    if (!MultiByteToWideChar(CP_UTF8, 0, exe, -1, target, 1024) || !MultiByteToWideChar(CP_UTF8, 0, dir, -1, work, 1024) ||
        !MultiByteToWideChar(CP_UTF8, 0, path, -1, link, 1024)) {
        return false;
    }
    for (c = target; *c; c++) {
        if (*c == L'/') {
            *c = L'\\';
        }
    }
    for (c = work; *c; c++) {
        if (*c == L'/') {
            *c = L'\\';
        }
    }
    init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void**)&shell))) {
        IShellLinkW_SetPath(shell, target);
        IShellLinkW_SetWorkingDirectory(shell, work);
        if (args) {
            IShellLinkW_SetArguments(shell, args);
        }
        if (show) {
            IShellLinkW_SetShowCmd(shell, show);
        }
        if (SUCCEEDED(IShellLinkW_QueryInterface(shell, &IID_IPersistFile, (void**)&file))) {
            ok = SUCCEEDED(IPersistFile_Save(file, link, TRUE));
            IPersistFile_Release(file);
        }
        IShellLinkW_Release(shell);
    }
    if (SUCCEEDED(init)) {
        CoUninitialize();
    }
    return ok;
}

#ifdef LAUNCHER_SHOT
static bool Programs_Folder(char* out, size_t size) {
    const char* option = SDL_getenv("LAUNCHER_PROGRAMAS");

    if (!option || !option[0]) {
        return false;
    }
    SDL_strlcpy(out, option, size);
    return true;
}
#else
static bool Programs_Folder(char* out, size_t size) {
    wchar_t wide[MAX_PATH];

    return SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, wide)) &&
           WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, (int)size, NULL, NULL) != 0;
}
#endif

static bool Shortcut_Make(const char* exe, const char* dir, const char* desktop) {
    char path[1200];
    bool ok = false;

    if (Programs_Folder(path, sizeof(path))) {
        SDL_strlcat(path, "\\" LINK_NAME, sizeof(path));
        ok = Link_Save(exe, dir, path, NULL, 0);
    }
    if (desktop) {
        SDL_snprintf(path, sizeof(path), "%s" LINK_NAME, desktop);
        ok = Link_Save(exe, dir, path, NULL, 0) && ok;
    }
    return ok;
}

static bool Autostart_Path(char* out, size_t size) {
    wchar_t wide[MAX_PATH];
    char dir[1024];

    if (FAILED(SHGetFolderPathW(NULL, CSIDL_STARTUP, NULL, 0, wide)) ||
        !WideCharToMultiByte(CP_UTF8, 0, wide, -1, dir, sizeof(dir), NULL, NULL)) {
        return false;
    }
    SDL_snprintf(out, size, "%s\\" LINK_NAME, dir);
    return true;
}

static bool Autostart_Make(const char* path) {
    return Link_Save(selfPath, basePath, path, L"--startup", SW_SHOWMINNOACTIVE);
}

#ifdef LAUNCHER_SHOT
#define CLASSES L"Software\\quakezero-prueba\\Classes\\"
#else
#define CLASSES L"Software\\Classes\\"
#endif
#define DEMO_EXT CLASSES L".dm_91"
#define DEMO_PROGID L"quakezero.demo"
#define DEMO_CLASS CLASSES DEMO_PROGID
#define DEMO_LEGACY L"ioquakelive.demo"

static bool Reg_Read(const wchar_t* key, const wchar_t* name, wchar_t* out, DWORD size) {
    DWORD bytes = size * sizeof(wchar_t);

    if (RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_SZ, NULL, out, &bytes) != ERROR_SUCCESS) {
        out[0] = L'\0';
        return false;
    }
    return true;
}

static bool Reg_Write(const wchar_t* key, const wchar_t* name, const wchar_t* value) {
    return RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, value, (DWORD)((wcslen(value) + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}

static bool Demos_Command(wchar_t* out, size_t size) {
    wchar_t self[1024];

    return MultiByteToWideChar(CP_UTF8, 0, selfPath, -1, self, 1024) && _snwprintf(out, size, L"\"%ls\" \"%%1\"", self) > 0;
}

static bool Demos_On(void) {
    wchar_t want[1100], have[1100];

    return Demos_Command(want, 1100) && Reg_Read(DEMO_EXT, NULL, have, 1100) && !wcscmp(have, DEMO_PROGID) &&
           Reg_Read(DEMO_CLASS L"\\shell\\open\\command", NULL, have, 1100) && !wcscmp(have, want);
}

static bool Demos_Set(bool on) {
    wchar_t command[1100], icon[1100], have[64];
    bool ok;

    if (!on) {
        if (Reg_Read(DEMO_EXT, NULL, have, 64) && !wcscmp(have, DEMO_PROGID)) {
            RegDeleteKeyValueW(HKEY_CURRENT_USER, DEMO_EXT, NULL);
        }
        RegDeleteKeyValueW(HKEY_CURRENT_USER, DEMO_EXT L"\\OpenWithProgids", DEMO_PROGID);
        RegDeleteTreeW(HKEY_CURRENT_USER, DEMO_CLASS);
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
        return true;
    }
    if (!Demos_Command(command, 1100) || !MultiByteToWideChar(CP_UTF8, 0, selfPath, -1, icon, 1024)) {
        return false;
    }
    wcscat(icon, L",0");
    ok = Reg_Write(DEMO_CLASS L"\\shell\\open\\command", NULL, command) && Reg_Write(DEMO_CLASS L"\\DefaultIcon", NULL, icon) &&
         Reg_Write(DEMO_EXT L"\\OpenWithProgids", DEMO_PROGID, L"") && Reg_Write(DEMO_EXT, NULL, DEMO_PROGID);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    return ok;
}
#else
#define CURL_WRITEDATA 10001
#define CURL_URL 10002
#define CURL_USERAGENT 10018
#define CURL_POSTFIELDS 10015
#define CURL_WRITEFUNCTION 20011
#define CURL_LOW_SPEED_LIMIT 19
#define CURL_LOW_SPEED_TIME 20
#define CURL_FAILONERROR 45
#define CURL_FOLLOWLOCATION 52
#define CURL_CONNECTTIMEOUT 78
#define CURL_NOSIGNAL 99
#define CURL_PROTOCOLS 181
#define CURL_REDIR_PROTOCOLS 182
#define CURL_PROTO_HTTPS 2L
#define CURL_RESPONSE_CODE 0x200002
#define CURL_POSTFIELDSIZE 60
#define CURL_HTTPHEADER 10023

typedef struct {
    sink_t sink;
    void* ctx;
} relay_t;

static void* (*curlInit)(void);
static int (*curlSetopt)(void*, int, ...);
static int (*curlPerform)(void*);
static int (*curlGetinfo)(void*, int, ...);
static void (*curlCleanup)(void*);
static void* (*curlSlistAppend)(void*, const char*);
static void (*curlSlistFree)(void*);

static void Curl_Load(void) {
    static const char* const names[] = {"libcurl.so.4", "libcurl.so", "libcurl-gnutls.so.4", "libcurl.4.dylib", "/usr/lib/libcurl.4.dylib",
                                        "libcurl.dylib"};
    SDL_SharedObject* lib = NULL;
    int (*globalInit)(long);
    int i;

    for (i = 0; i < (int)SDL_arraysize(names) && !lib; i++) {
        lib = SDL_LoadObject(names[i]);
    }
    if (!lib) {
        return;
    }
    globalInit = (int (*)(long))SDL_LoadFunction(lib, "curl_global_init");
    curlInit = (void* (*)(void))SDL_LoadFunction(lib, "curl_easy_init");
    curlSetopt = (int (*)(void*, int, ...))SDL_LoadFunction(lib, "curl_easy_setopt");
    curlPerform = (int (*)(void*))SDL_LoadFunction(lib, "curl_easy_perform");
    curlGetinfo = (int (*)(void*, int, ...))SDL_LoadFunction(lib, "curl_easy_getinfo");
    curlCleanup = (void (*)(void*))SDL_LoadFunction(lib, "curl_easy_cleanup");
    curlSlistAppend = (void* (*)(void*, const char*))SDL_LoadFunction(lib, "curl_slist_append");
    curlSlistFree = (void (*)(void*))SDL_LoadFunction(lib, "curl_slist_free_all");
    if (!globalInit || globalInit(3) != 0 || !curlInit || !curlSetopt || !curlPerform || !curlGetinfo || !curlCleanup) {
        curlInit = NULL;
    }
}

static size_t Curl_Write(char* data, size_t size, size_t count, void* user) {
    relay_t* relay = user;

    return relay->sink(relay->ctx, data, size * count) ? size * count : 0;
}

static bool Http_Send(const char* address, const char* body, int wait, sink_t sink, void* ctx) {
    relay_t relay;
    void* curl;
    long code = 0;
    int result;
    bool ok;

    if (SDL_strncmp(address, "https://", 8)) {
        return false;
    }
    if (!curlInit || (curl = curlInit()) == NULL) {
        Http_Note(address, "nocurl", 0);
        return false;
    }
    relay.sink = sink;
    relay.ctx = ctx;
    curlSetopt(curl, CURL_URL, address);
    curlSetopt(curl, CURL_WRITEFUNCTION, Curl_Write);
    curlSetopt(curl, CURL_WRITEDATA, &relay);
    curlSetopt(curl, CURL_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_REDIR_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_FOLLOWLOCATION, 1L);
    curlSetopt(curl, CURL_FAILONERROR, 1L);
    curlSetopt(curl, CURL_NOSIGNAL, 1L);
    curlSetopt(curl, CURL_CONNECTTIMEOUT, 5L);
    curlSetopt(curl, CURL_LOW_SPEED_LIMIT, 1L);
    curlSetopt(curl, CURL_LOW_SPEED_TIME, (long)(wait / 1000));
    curlSetopt(curl, CURL_USERAGENT, "quakezero");
    if (body) {
        curlSetopt(curl, CURL_POSTFIELDS, body);
    }
    result = curlPerform(curl);
    if (curlGetinfo(curl, CURL_RESPONSE_CODE, &code) != 0) {
        code = 0;
    }
    ok = result == 0 && code == 200;
    if (!ok) {
        if (code && code != 200) {
            Http_Note(address, "http", code);
        } else {
            Http_Note(address, "curl", (long)result);
        }
    }
    curlCleanup(curl);
    return ok;
}

#ifdef __APPLE__
static bool Autostart_Path(char* out, size_t size) {
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);

    if (!home) {
        return false;
    }
    SDL_snprintf(out, size, "%sLibrary/LaunchAgents/com.quakezero.launcher.plist", home);
    return true;
}

static bool Autostart_Make(const char* path) {
    char text[2600], dir[1200];
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    int n;

    if (!home || strpbrk(selfPath, "<>&")) {
        return false;
    }
    SDL_snprintf(dir, sizeof(dir), "%sLibrary/LaunchAgents", home);
    SDL_CreateDirectory(dir);
    n = SDL_snprintf(text, sizeof(text),
                     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                     "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                     "<plist version=\"1.0\">\n<dict>\n<key>Label</key>\n<string>com.quakezero.launcher</string>\n"
                     "<key>ProgramArguments</key>\n<array>\n<string>%s</string>\n<string>--startup</string>\n</array>\n"
                     "<key>RunAtLoad</key>\n<true/>\n</dict>\n</plist>\n",
                     selfPath);
    return n > 0 && n < (int)sizeof(text) && SDL_SaveFile(path, text, (size_t)n);
}

static bool Shortcut_Make(const char* exe, const char* dir, const char* desktop) {
    char app[1200], link[1200];
    struct stat st;

    (void)exe;
    if (!desktop) {
        return false;
    }
    SDL_snprintf(app, sizeof(app), "%s/" SELF_APP, dir);
    SDL_snprintf(link, sizeof(link), "%s" LINK_NAME, desktop);
    if (lstat(link, &st) == 0) {
        if (!S_ISLNK(st.st_mode)) {
            return false;
        }
        unlink(link);
    }
    return symlink(app, link) == 0;
}
#else
static bool Desktop_Plain(const char* text) {
    return !strpbrk(text, "\n\r\"`$\\%");
}

static bool Desktop_Write(const char* path, const char* exe, const char* args, const char* dir, const char* icon) {
    char text[4200];
    int n = SDL_snprintf(text, sizeof(text),
                         "[Desktop Entry]\nType=Application\nName=Quake Zero\nExec=\"%s\"%s\nPath=%s\nIcon=%s\nTerminal=false\n"
                         "Categories=Game;\nStartupWMClass=quakezero\n",
                         exe, args, dir, icon);

    return n > 0 && n < (int)sizeof(text) && SDL_SaveFile(path, text, (size_t)n) && chmod(path, 0755) == 0;
}

static bool Shortcut_Make(const char* exe, const char* dir, const char* desktop) {
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    char icon[1200], path[1200];
    bool ok;

    if (!home || !Desktop_Plain(exe) || !Desktop_Plain(dir) || !Desktop_Plain(home)) {
        return false;
    }
    SDL_snprintf(path, sizeof(path), "%s.local/share/icons", home);
    SDL_CreateDirectory(path);
    SDL_snprintf(icon, sizeof(icon), "%s/quakezero.png", path);
    if (!SDL_SaveFile(icon, launcherLogo, launcherLogoSize)) {
        return false;
    }
    SDL_snprintf(path, sizeof(path), "%s.local/share/applications", home);
    SDL_CreateDirectory(path);
    SDL_strlcat(path, "/" LINK_NAME, sizeof(path));
    ok = Desktop_Write(path, exe, "", dir, icon);
    if (desktop) {
        SDL_snprintf(path, sizeof(path), "%s" LINK_NAME, desktop);
        ok = Desktop_Write(path, exe, "", dir, icon) && ok;
    }
    return ok;
}

static bool Autostart_Path(char* out, size_t size) {
    const char* config = SDL_getenv("XDG_CONFIG_HOME");
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);

    if (config && config[0] == '/') {
        SDL_snprintf(out, size, "%s/autostart/" LINK_NAME, config);
    } else if (home) {
        SDL_snprintf(out, size, "%s.config/autostart/" LINK_NAME, home);
    } else {
        return false;
    }
    return true;
}

static bool Autostart_Make(const char* path) {
    char dir[1200], icon[1200];
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    char* cut;

    if (!home || !Desktop_Plain(selfPath) || !Desktop_Plain(basePath)) {
        return false;
    }
    SDL_strlcpy(dir, path, sizeof(dir));
    cut = strrchr(dir, '/');
    if (cut) {
        *cut = '\0';
        SDL_CreateDirectory(dir);
    }
    SDL_snprintf(icon, sizeof(icon), "%s.local/share/icons/quakezero.png", home);
    if (!SDL_GetPathInfo(icon, NULL)) {
        SDL_SaveFile(icon, launcherLogo, launcherLogoSize);
    }
    return Desktop_Write(path, selfPath, " --startup", basePath, icon);
}
#endif

static bool Demos_On(void) {
    return false;
}

static bool Demos_Set(bool on) {
    return !on;
}
#endif

static bool Autostart_On(void) {
    char path[1200];
    SDL_PathInfo info;

    return Autostart_Path(path, sizeof(path)) && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool Autostart_Set(bool on) {
    char path[1200];

    if (!Autostart_Path(path, sizeof(path))) {
        return false;
    }
    if (!on) {
        SDL_RemovePath(path);
        return true;
    }
    return Autostart_Make(path);
}

typedef struct {
    char* out;
    int size;
    int total;
} text_t;

static bool Text_Sink(void* ctx, const void* data, size_t n) {
    text_t* text = ctx;
    size_t room = (size_t)(text->size - 1 - text->total);

    if (n > room) {
        n = room;
    }
    memcpy(text->out + text->total, data, n);
    text->total += (int)n;
    return text->total < text->size - 1;
}

static bool Http_Fetch(const char* address, int wait, sink_t sink, void* ctx) {
    return Http_Send(address, NULL, wait, sink, ctx);
}

static bool Http_Post(const char* address, const char* body, char* out, int size) {
    text_t text;

    text.out = out;
    text.size = size;
    text.total = 0;
    Http_Send(address, body, 5000, Text_Sink, &text);
    out[text.total] = '\0';
    return text.total > 0;
}

static bool Http_Get(const char* address, char* out, int size) {
    return Http_Post(address, NULL, out, size);
}

#ifdef _WIN32
static long Http_Upload(const char* address, const void* body, size_t len, const char* type, char* out, int size) {
    URL_COMPONENTS uc;
    wchar_t url[1024], host[256], path[1024], header[160];
    char head[160];
    HINTERNET session = NULL, connect = NULL, request = NULL;
    DWORD status = 0, statusLen = sizeof(status), got = 0;
    int total = 0;

    out[0] = '\0';
    SDL_snprintf(head, sizeof(head), "Content-Type: %s\r\n", type);
    if (!MultiByteToWideChar(CP_UTF8, 0, address, -1, url, 1024) || !MultiByteToWideChar(CP_UTF8, 0, head, -1, header, 160)) {
        return 0;
    }
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(url, 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) {
        return 0;
    }
    session = WinHttpOpen(L"quakezero", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session) {
        WinHttpSetTimeouts(session, 10000, 10000, 60000, 60000);
        connect = WinHttpConnect(session, host, uc.nPort, 0);
    }
    if (connect) {
        request = WinHttpOpenRequest(connect, L"POST", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    }
    if (request && WinHttpSendRequest(request, header, (DWORD)-1L, (LPVOID)body, (DWORD)len, (DWORD)len, 0) &&
        WinHttpReceiveResponse(request, NULL) &&
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status,
                            &statusLen, WINHTTP_NO_HEADER_INDEX)) {
        while (total < size - 1 && WinHttpReadData(request, out + total, (DWORD)(size - 1 - total), &got) && got) {
            total += (int)got;
        }
        out[total] = '\0';
    }
    if (!status) {
        Http_Note(address, "error", (long)GetLastError());
    } else if (status != 200) {
        Http_Note(address, "http", (long)status);
    }
    Http_Close(session, connect, request);
    return (long)status;
}
#else
static long Http_Upload(const char* address, const void* body, size_t len, const char* type, char* out, int size) {
    text_t text;
    relay_t relay;
    void* curl;
    void* headers;
    char head[160];
    long code = 0;
    int result;

    out[0] = '\0';
    if (SDL_strncmp(address, "https://", 8) || !curlInit || !curlSlistAppend || !curlSlistFree || (curl = curlInit()) == NULL) {
        return 0;
    }
    text.out = out;
    text.size = size;
    text.total = 0;
    relay.sink = Text_Sink;
    relay.ctx = &text;
    SDL_snprintf(head, sizeof(head), "Content-Type: %s", type);
    headers = curlSlistAppend(NULL, head);
    curlSetopt(curl, CURL_URL, address);
    curlSetopt(curl, CURL_WRITEFUNCTION, Curl_Write);
    curlSetopt(curl, CURL_WRITEDATA, &relay);
    curlSetopt(curl, CURL_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_REDIR_PROTOCOLS, CURL_PROTO_HTTPS);
    curlSetopt(curl, CURL_NOSIGNAL, 1L);
    curlSetopt(curl, CURL_CONNECTTIMEOUT, 10L);
    curlSetopt(curl, CURL_LOW_SPEED_LIMIT, 1L);
    curlSetopt(curl, CURL_LOW_SPEED_TIME, 60L);
    curlSetopt(curl, CURL_USERAGENT, "quakezero");
    curlSetopt(curl, CURL_HTTPHEADER, headers);
    curlSetopt(curl, CURL_POSTFIELDSIZE, (long)len);
    curlSetopt(curl, CURL_POSTFIELDS, body);
    result = curlPerform(curl);
    if (curlGetinfo(curl, CURL_RESPONSE_CODE, &code) != 0) {
        code = 0;
    }
    if (result != 0 && !code) {
        Http_Note(address, "curl", (long)result);
    } else if (code != 200) {
        Http_Note(address, "http", code);
    }
    curlCleanup(curl);
    curlSlistFree(headers);
    out[text.total < size ? text.total : size - 1] = '\0';
    return code;
}
#endif

typedef struct {
    SDL_IOStream* out;
    sha_t sha;
} save_t;

static bool Save_Sink(void* ctx, const void* data, size_t n) {
    save_t* save = ctx;

    Sha_Update(&save->sha, data, n);
    Job_Add(n);
    return SDL_WriteIO(save->out, data, n) == n && !SDL_GetAtomicInt(&jobStop);
}

static bool Http_File(const char* address, const char* path, char* hashHex) {
    save_t save;
    unsigned char digest[32];
    bool ok;
    int i;

    save.out = SDL_IOFromFile(path, "wb");
    if (!save.out) {
        return false;
    }
    Sha_Init(&save.sha);
    ok = Http_Fetch(address, 30000, Save_Sink, &save);
    if (!SDL_CloseIO(save.out)) {
        ok = false;
    }
    Sha_Final(&save.sha, digest);
    for (i = 0; ok && i < 32; i++) {
        SDL_snprintf(hashHex + i * 2, 3, "%02x", digest[i]);
    }
    return ok;
}

static bool Release_Tag(const char* json, char* tag, int size) {
    const char* p = Json_Value(json, "\"tag_name\"");
    long parts[4];
    int n;

    tag[0] = '\0';
    if (!p || *p++ != '"') {
        return false;
    }
    for (n = 0; n < size - 1 && p[n] && p[n] != '"'; n++) {
        if ((p[n] < '0' || p[n] > '9') && (p[n] < 'a' || p[n] > 'z') && p[n] != '.' && p[n] != '-') {
            return false;
        }
        tag[n] = p[n];
    }
    tag[n] = '\0';
    return n && p[n] == '"' && Version_Parts(tag[0] == 'v' ? tag + 1 : tag, parts);
}

static bool Files_Find(pack_t* pack) {
    char url[256], text[2048], sig[256];
    const char* p = text;
    char* end;
    size_t n = strlen(PACKAGE);
    int i;

    if (!FILES_ROOT[0]) {
        return false;
    }
    SDL_snprintf(url, sizeof(url), FILES_ROOT "v%s/files.txt", pack->version);
    if (!Http_Get(url, text, sizeof(text))) {
        return false;
    }
    SDL_snprintf(url, sizeof(url), FILES_ROOT "v%s/files.txt.sig", pack->version);
    if (!Http_Get(url, sig, sizeof(sig))) {
        pack->unsignedYet = true;
        return false;
    }
    if (!Files_Check(pack->version, text, sig)) {
        return false;
    }
    while (p && *p) {
        if (!strncmp(p, PACKAGE, n) && p[n] == ' ') {
            pack->size = (Sint64)SDL_strtoll(p + n + 1, &end, 10);
            while (*end == ' ') {
                end++;
            }
            for (i = 0; i < 64 && SDL_isxdigit((unsigned char)end[i]); i++) {
                pack->hash[i] = (char)SDL_tolower((unsigned char)end[i]);
            }
            pack->hash[i] = '\0';
            if (i != 64 || pack->size <= 0) {
                pack->hash[0] = '\0';
                return false;
            }
            SDL_snprintf(pack->url, sizeof(pack->url), FILES_ROOT "v%s/" PACKAGE, pack->version);
            return true;
        }
        p = strchr(p, '\n');
        if (p) {
            p++;
        }
    }
    return false;
}

static bool Package_Find(const char* json, pack_t* pack) {
    char tag[32];

    memset(pack, 0, sizeof(*pack));
    if (!Release_Tag(json, tag, sizeof(tag))) {
        return false;
    }
    SDL_strlcpy(pack->version, tag[0] == 'v' ? tag + 1 : tag, sizeof(pack->version));
    return Files_Find(pack);
}

static bool Package_Mirror(const char* version, pack_t* pack) {
    memset(pack, 0, sizeof(*pack));
    SDL_strlcpy(pack->version, version, sizeof(pack->version));
    return Files_Find(pack);
}

static void Notes_Fetch(const char* json) {
    char name[32], url[512];
    const char* p;
    int l;

    for (l = 0; l < LANG_COUNT && !SDL_GetAtomicInt(&checkStop); l++) {
        notesFetched[0] = '\0';
#ifdef LAUNCHER_SHOT
        {
            const char* dir = SDL_getenv("LAUNCHER_NOTAS");

            if (dir && dir[0]) {
                char path[1024];
                char* text;

                SDL_snprintf(path, sizeof(path), "%s/notas-%s.md", dir, langCodes[l]);
                text = SDL_LoadFile(path, NULL);
                if (text) {
                    SDL_strlcpy(notesFetched, text, sizeof(notesFetched));
                    SDL_free(text);
                }
                SDL_strlcpy(notesNew[l], notesFetched, sizeof(notesNew[l]));
                continue;
            }
        }
#endif
        SDL_snprintf(name, sizeof(name), "\"notas-%s.md\"", langCodes[l]);
        p = strstr(json, name);
        if (p) {
            Json_Text(Json_Value(p, "\"browser_download_url\""), url, sizeof(url));
            if (!SDL_strncmp(url, NOTES_URL, sizeof(NOTES_URL) - 1) && !Http_Get(url, notesFetched, sizeof(notesFetched))) {
                notesFetched[0] = '\0';
            }
        }
        SDL_strlcpy(notesNew[l], notesFetched, sizeof(notesNew[l]));
    }
}

static void Notes_Publish(void) {
    if (SDL_GetAtomicInt(&notesReady)) {
        SDL_memcpy(langNotes, notesNew, sizeof(langNotes));
        SDL_SetAtomicInt(&notesReady, 0);
    }
}

static bool Release_Fetch(char* out, int size) {
    char tag[32];
#ifdef LAUNCHER_SHOT
    const char* local = SDL_getenv("LAUNCHER_JSON");

    if (local && local[0]) {
        char* text = SDL_LoadFile(local, NULL);

        if (!text) {
            return false;
        }
        SDL_strlcpy(out, text, (size_t)size);
        SDL_free(text);
        return true;
    }
#endif
    if (Http_Get(betaChannel ? BETA_API : STABLE_API, out, size) && Release_Tag(out, tag, sizeof(tag))) {
        return true;
    }
    return Http_Get(betaChannel ? BETA_MIRROR : STABLE_MIRROR, out, size) && Release_Tag(out, tag, sizeof(tag));
}

static int SDLCALL Check_Thread(void* unused) {
    char season[64];
    int order;

    (void)unused;
    if (Http_Get(FILES_ROOT "launcher/temporada.txt", season, sizeof(season))) {
        SDL_SetAtomicInt(&seasonRemote, !SDL_strncmp(season, "navidad", 7) ? SEASON_ON : !SDL_strncmp(season, "ninguna", 7) ? SEASON_OFF : SEASON_AUTO);
    }
    if (!Release_Fetch(httpText, sizeof(httpText)) || !Release_Tag(httpText, latestTag, sizeof(latestTag))) {
        SDL_SetAtomicInt(&checkState, CHECK_FAILED);
        SDL_SetAtomicInt(&checkAlive, 0);
        return 0;
    }
    SDL_strlcpy(latestVersion, latestTag[0] == 'v' ? latestTag + 1 : latestTag, sizeof(latestVersion));
    Json_Text(Json_Value(httpText, "\"body\""), latestNotes, sizeof(latestNotes));
    Package_Find(httpText, &packLatest);
    order = Version_Compare(latestVersion, installedVersion);
    updateAvailable = !packLatest.unsignedYet &&
                      (order > 0 || (order < 0 && !betaChannel && packLatest.url[0] && strstr(installedVersion, "-preview-")));
#ifdef LAUNCHER_SHOT
    Notes_Fetch(httpText);
    SDL_SetAtomicInt(&notesReady, 1);
    SDL_SetAtomicInt(&checkState, CHECK_DONE);
#else
    SDL_SetAtomicInt(&checkState, CHECK_DONE);
    Notes_Fetch(httpText);
    SDL_SetAtomicInt(&notesReady, 1);
#endif
    SDL_SetAtomicInt(&checkAlive, 0);
    return 0;
}

static bool File_Exists(const char* name) {
    char path[1024];
    SDL_PathInfo info;

    SDL_snprintf(path, sizeof(path), "%s%s", basePath, name);
    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool Path_IsFile(const char* path) {
    SDL_PathInfo info;

    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool Path_Same(const char* a, const char* b) {
    for (; *a && *b; a++, b++) {
        int x = *a == '\\' ? '/' : SDL_tolower((unsigned char)*a);
        int y = *b == '\\' ? '/' : SDL_tolower((unsigned char)*b);

        if (x != y) {
            return false;
        }
    }
    return !*a && !*b;
}

#define SETTINGS_FILE "baseqz/launcher.toml"
#define SETTINGS_OLD "baseqz/launcher.cfg"

static void Settings_Path(char* path, size_t size) {
    SDL_snprintf(path, size, "%s" SETTINGS_FILE, basePath);
}

static void Cfg_Word(const char* text, const char* key, char* out, size_t size) {
    size_t n = strlen(key), i = 0;
    const char* p = text;

    out[0] = '\0';
    while (p && *p) {
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (!strncmp(p, key, n) && (p[n] == ' ' || p[n] == '\t' || p[n] == '=')) {
            const char* v = p + n;
            char quote = 0;

            while (*v == ' ' || *v == '\t') {
                v++;
            }
            if (*v == '=') {
                v++;
                while (*v == ' ' || *v == '\t') {
                    v++;
                }
                if (*v == '"' || *v == '\'') {
                    quote = *v++;
                }
            }
            for (; *v && *v != '\r' && *v != '\n' && i < size - 1; v++) {
                if (quote && *v == quote) {
                    break;
                }
                if (quote == '"' && *v == '\\' && v[1]) {
                    v++;
                } else if (!quote && (*v == '#' || *v == ' ' || *v == '\t')) {
                    break;
                }
                out[i++] = *v;
            }
            out[i] = '\0';
            return;
        }
        p = strchr(p, '\n');
        if (p) {
            p++;
        }
    }
}

static bool Game_Has(const char* root, const char* name) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%s" BIN_DIR "%s", root, name);
    if (Path_IsFile(path)) {
        return true;
    }
    SDL_snprintf(path, sizeof(path), "%s%s", root, name);
    return Path_IsFile(path);
}

static bool Code_Has(const char* root) {
#ifdef __APPLE__
    return Game_Has(root, PAK_CODE);
#else
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%s" PAK_CODE, root);
    return Path_IsFile(path);
#endif
}

static void Game_At(const char* root, const char* name, char* out, size_t size) {
    SDL_snprintf(out, size, "%s" BIN_DIR "%s", root, name);
    if (!Path_IsFile(out)) {
        SDL_snprintf(out, size, "%s%s", root, name);
    }
}

static bool Game_Version(const char* root, char* out, size_t size) {
    static const char* const marks[] = {"quakezero v", "ioquakezero ", "ioquakelive "};
    char path[1200];
    size_t length, i, n, m, k;
    char* data;

    Game_At(root, GAME_NAME, path, sizeof(path));
    data = SDL_LoadFile(path, &length);
    if (!data) {
        return false;
    }
    for (i = 0; i < length; i++) {
        if (data[i] != 'i' && data[i] != 'q') {
            continue;
        }
        for (k = 0; k < SDL_arraysize(marks); k++) {
            m = SDL_strlen(marks[k]);
            if (i + m < length && !SDL_memcmp(data + i, marks[k], m) && SDL_isdigit((unsigned char)data[i + m])) {
                break;
            }
        }
        if (k == SDL_arraysize(marks)) {
            continue;
        }
        i += m;
        for (n = 0; i < length && n + 1 < size && (SDL_isalnum((unsigned char)data[i]) || data[i] == '.' || data[i] == '-'); i++) {
            out[n++] = data[i];
        }
        out[n] = '\0';
        SDL_free(data);
        return true;
    }
    SDL_free(data);
    return false;
}

static void Settings_Write(const char* root);
static void Fav_Parse(const char* list);

static void Settings_Load(void) {
    char path[1024], version[32] = "", by[32] = "", found[32], word[16], number[32], favs[FAV_MAX * 48];
    char* text;
    bool old = false;

    Settings_Path(path, sizeof(path));
    text = SDL_LoadFile(path, NULL);
    if (!text) {
        SDL_snprintf(path, sizeof(path), "%s" SETTINGS_OLD, basePath);
        text = SDL_LoadFile(path, NULL);
        old = text != NULL;
    }
    firstRun = !text;
    if (text) {
        Cfg_Word(text, "version", version, sizeof(version));
        Cfg_Word(text, "by", by, sizeof(by));
    }
    if (gameFound && Game_Version(basePath, found, sizeof(found))) {
        SDL_strlcpy(installedVersion, found, sizeof(installedVersion));
    } else if (version[0] && (!SDL_strcmp(by, PRODUCT_VERSION) || Version_Compare(version, PRODUCT_VERSION) >= 0)) {
        SDL_strlcpy(installedVersion, version, sizeof(installedVersion));
    } else if (gameFound) {
        SDL_strlcpy(installedVersion, "0", sizeof(installedVersion));
    }
    Cfg_Word(text, "setup", word, sizeof(word));
    setupSaved = !SDL_strcmp(word, "1")   ? STEP_FILES
                 : !SDL_strcmp(word, "2") ? STEP_SETTINGS
                 : !SDL_strcmp(word, "3") ? STEP_DEMOS
                 : !SDL_strcmp(word, "4") ? STEP_PREFS
                                          : STEP_NONE;
    Cfg_Word(text, "channel", word, sizeof(word));
    betaChannel = !SDL_strcmp(word, "beta");
    Cfg_Word(text, "language", word, sizeof(word));
#ifdef LAUNCHER_SHOT
    if (Lang_Find(SDL_getenv("LAUNCHER_LANG")) >= 0) {
        word[0] = '\0';
    }
#endif
    if (Lang_Find(word) >= 0) {
        Lang_Use(Lang_Find(word));
        langChosen = true;
    }
    Cfg_Word(text, "renderer", word, sizeof(word));
    rendererPref = !SDL_strcmp(word, "vulkan") ? 1 : !SDL_strcmp(word, "opengl") ? 0 : -1;
    Cfg_Word(text, "hide_empty", word, sizeof(word));
    srvNoEmpty = !SDL_strcmp(word, "1");
    Cfg_Word(text, "hide_full", word, sizeof(word));
    srvNoFull = !SDL_strcmp(word, "1");
    Cfg_Word(text, "favorites", favs, sizeof(favs));
    Fav_Parse(favs);
    Cfg_Word(text, "favorites_steam", word, sizeof(word));
    favSteamDone = !SDL_strcmp(word, "1");
    Cfg_Word(text, "tray_game", word, sizeof(word));
    trayOnGame = !SDL_strcmp(word, "1");
    Cfg_Word(text, "quakelive_name", word, sizeof(word));
    qlNameOn = !SDL_strcmp(word, "1");
    Cfg_Word(text, "auto_update", word, sizeof(word));
    autoUpdateOn = SDL_strcmp(word, "0") != 0;
    Cfg_Word(text, "crash_seen", number, sizeof(number));
    crashSeen = SDL_strtoll(number, NULL, 10);
    Cfg_Word(text, "server_sort", word, sizeof(word));
    srvSort = !SDL_strcmp(word, "players") ? 1 : !SDL_strcmp(word, "mode") ? 2 : !SDL_strcmp(word, "name") ? 3 : 0;
    Cfg_Word(text, "max_ping", word, sizeof(word));
    for (srvPing = (int)SDL_arraysize(srvPings) - 1; srvPing > 0 && srvPings[srvPing] != SDL_atoi(word); srvPing--) {
    }
    SDL_free(text);
    if (old) {
        char fresh[1024];

        Settings_Write(basePath);
        Settings_Path(fresh, sizeof(fresh));
        if (Path_IsFile(fresh)) {
            SDL_RemovePath(path);
        }
    }
}

static void Settings_Write(const char* root) {
    char path[1200], text[384 + FAV_MAX * 48];
    int i;

    SDL_snprintf(text, sizeof(text), "version = \"%s\"\nby = \"" PRODUCT_VERSION "\"\nchannel = \"%s\"\n", installedVersion,
                 betaChannel ? "beta" : "stable");
    if (setupSaved != STEP_NONE) {
        SDL_snprintf(text + strlen(text), sizeof(text) - strlen(text), "setup = %d\n", setupSaved);
    }
    if (langChosen) {
        SDL_snprintf(text + strlen(text), sizeof(text) - strlen(text), "language = \"%s\"\n", langCodes[lang]);
    }
    if (rendererPref >= 0) {
        SDL_snprintf(text + strlen(text), sizeof(text) - strlen(text), "renderer = \"%s\"\n", rendererPref ? "vulkan" : "opengl");
    }
    if (srvNoEmpty) {
        SDL_strlcat(text, "hide_empty = 1\n", sizeof(text));
    }
    if (srvNoFull) {
        SDL_strlcat(text, "hide_full = 1\n", sizeof(text));
    }
    if (srvPing) {
        SDL_snprintf(text + strlen(text), sizeof(text) - strlen(text), "max_ping = %d\n", srvPings[srvPing]);
    }
    if (srvSort) {
        SDL_snprintf(text + strlen(text), sizeof(text) - strlen(text), "server_sort = \"%s\"\n", srvSort == 1 ? "players" : srvSort == 2 ? "mode" : "name");
    }
    if (favSteamDone) {
        SDL_strlcat(text, "favorites_steam = 1\n", sizeof(text));
    }
    if (trayOnGame) {
        SDL_strlcat(text, "tray_game = 1\n", sizeof(text));
    }
    if (qlNameOn) {
        SDL_strlcat(text, "quakelive_name = 1\n", sizeof(text));
    }
    if (!autoUpdateOn) {
        SDL_strlcat(text, "auto_update = 0\n", sizeof(text));
    }
    if (crashSeen > 0) {
        SDL_snprintf(text + strlen(text), sizeof(text) - strlen(text), "crash_seen = %" SDL_PRIs64 "\n", crashSeen);
    }
    if (favCount) {
        SDL_strlcat(text, "favorites = \"", sizeof(text));
        for (i = 0; i < favCount; i++) {
            SDL_strlcat(text, favAddr[i], sizeof(text));
            SDL_strlcat(text, i + 1 < favCount ? "," : "\"\n", sizeof(text));
        }
    }
    SDL_snprintf(path, sizeof(path), "%s" SETTINGS_FILE, root);
    SDL_SaveFile(path, text, strlen(text));
}

static void Settings_Save(void) {
    Settings_Write(basePath);
}

static bool Pak_Valid(const char* path) {
    SDL_PathInfo info;

    return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE && info.size == PAK_GAME_SIZE;
}

static void Wake(void) {
    SDL_Event event;

    SDL_zero(event);
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
}

static bool File_Link(const char* from, const char* to) {
#ifdef _WIN32
    wchar_t a[1024], b[1024];

    return MultiByteToWideChar(CP_UTF8, 0, from, -1, a, 1024) && MultiByteToWideChar(CP_UTF8, 0, to, -1, b, 1024) &&
           CreateHardLinkW(b, a, NULL);
#else
    return link(from, to) == 0;
#endif
}

static void File_Stamp(const char* from, const char* to) {
#ifdef _WIN32
    wchar_t a[1024], b[1024];
    WIN32_FILE_ATTRIBUTE_DATA data;
    HANDLE h;

    if (!MultiByteToWideChar(CP_UTF8, 0, from, -1, a, 1024) || !MultiByteToWideChar(CP_UTF8, 0, to, -1, b, 1024) ||
        !GetFileAttributesExW(a, GetFileExInfoStandard, &data)) {
        return;
    }
    h = CreateFileW(b, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        SetFileTime(h, NULL, NULL, &data.ftLastWriteTime);
        CloseHandle(h);
    }
#else
    struct stat st;
    struct timeval tv[2];

    if (stat(from, &st) == 0) {
        tv[0].tv_sec = st.st_atime;
        tv[0].tv_usec = 0;
        tv[1].tv_sec = st.st_mtime;
        tv[1].tv_usec = 0;
        utimes(to, tv);
    }
#endif
}

static bool File_Copy(const char* from, const char* to) {
    char part[1210];
    SDL_IOStream* in = SDL_IOFromFile(from, "rb");
    SDL_IOStream* out;
    char* block;
    size_t n;
    bool ok;

    SDL_snprintf(part, sizeof(part), "%s.part", to);
    out = in ? SDL_IOFromFile(part, "wb") : NULL;
    block = out ? malloc(COPY_BLOCK) : NULL;
    ok = block != NULL;
    while (ok && (n = SDL_ReadIO(in, block, COPY_BLOCK)) > 0) {
        ok = SDL_WriteIO(out, block, n) == n && !SDL_GetAtomicInt(&jobStop);
        SDL_AddAtomicInt(&jobKb, (int)(n >> 10));
    }
    ok = ok && SDL_GetIOStatus(in) == SDL_IO_STATUS_EOF;
    free(block);
    if (in) {
        SDL_CloseIO(in);
    }
    if (out && !SDL_CloseIO(out)) {
        ok = false;
    }
    if (ok) {
        ok = SDL_RenamePath(part, to);
    }
    if (!ok && out) {
        SDL_RemovePath(part);
    }
    return ok;
}

static bool File_Place(const char* from, const char* to, Sint64 size, bool link) {
    SDL_PathInfo info;

    if (SDL_GetPathInfo(to, &info) || (link && File_Link(from, to))) {
        SDL_AddAtomicInt(&jobKb, (int)(size >> 10));
        return true;
    }
    return File_Copy(from, to);
}

static SDL_EnumerationResult SDLCALL Tree_Each(void* userdata, const char* dir, const char* name) {
    walk_t* walk = userdata;
    char from[1200], to[1200];
    SDL_PathInfo info;
    const char* ext = strrchr(name, '.');

    if (SDL_GetAtomicInt(&jobStop)) {
        return SDL_ENUM_SUCCESS;
    }
    SDL_snprintf(from, sizeof(from), "%s%s", dir, name);
    if (!SDL_GetPathInfo(from, &info)) {
        return SDL_ENUM_CONTINUE;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        if (walk->kind != KIND_CONFIG && walk->depth < 6) {
            walk_t inner = *walk;

            inner.depth++;
            if (walk->to) {
                SDL_snprintf(to, sizeof(to), "%s/%s", walk->to, name);
                inner.to = to;
            }
            SDL_EnumerateDirectory(from, Tree_Each, &inner);
            walk->ok = walk->ok && inner.ok;
        }
        return SDL_ENUM_CONTINUE;
    }
    if (info.type != SDL_PATHTYPE_FILE || (walk->kind == KIND_CONFIG && (!ext || SDL_strcasecmp(ext, ".cfg"))) ||
        (walk->kind == KIND_DEMOS && (!ext || SDL_strncasecmp(ext, ".dm_", 4)))) {
        return SDL_ENUM_CONTINUE;
    }
    if (!walk->to) {
        setup.count[walk->kind]++;
        setup.bytes[walk->kind] += (Sint64)info.size;
        return SDL_ENUM_CONTINUE;
    }
    SDL_CreateDirectory(walk->to);
    SDL_snprintf(to, sizeof(to), "%s/%s", walk->to, name);
    if (!File_Place(from, to, (Sint64)info.size, walk->link)) {
        walk->ok = false;
    } else if (walk->kind == KIND_DEMOS) {
        File_Stamp(from, to);
    }
    return SDL_ENUM_CONTINUE;
}

static bool Tree_Walk(int kind, const char* to, bool link) {
    static const char* const folders[KIND_COUNT] = {"", "/ui", "/demos"};
    char from[1200], dest[1200];
    walk_t walk;

    memset(&walk, 0, sizeof(walk));
    walk.kind = kind;
    walk.link = link;
    walk.ok = true;
    if (to) {
        SDL_snprintf(dest, sizeof(dest), "%s%s", to, folders[kind]);
        walk.to = dest;
    }
    SDL_snprintf(from, sizeof(from), "%s%s", setup.user, folders[kind]);
    SDL_EnumerateDirectory(from, Tree_Each, &walk);
    return walk.ok;
}

static bool Steam_Root(char* out, int size) {
#ifdef _WIN32
    wchar_t wide[1024];
    DWORD bytes = sizeof(wide);

    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, NULL, wide, &bytes) != ERROR_SUCCESS) {
        return false;
    }
    return WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, size, NULL, NULL) > 0;
#elif defined(__linux__)
    static const char* const dirs[] = {".steam/steam", ".local/share/Steam", ".var/app/com.valvesoftware.Steam/.local/share/Steam"};
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    char path[1200];
    SDL_PathInfo info;
    int i;

    for (i = 0; home && i < (int)SDL_arraysize(dirs); i++) {
        SDL_snprintf(path, sizeof(path), "%s%s/steamapps", home, dirs[i]);
        if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY) {
            SDL_snprintf(out, size, "%s%s", home, dirs[i]);
            return true;
        }
    }
    return false;
#elif defined(__APPLE__)
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    char path[1200];
    SDL_PathInfo info;

    if (!home) {
        return false;
    }
    SDL_snprintf(path, sizeof(path), "%sLibrary/Application Support/Steam/steamapps", home);
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_DIRECTORY) {
        return false;
    }
    SDL_snprintf(out, size, "%sLibrary/Application Support/Steam", home);
    return true;
#else
    (void)out;
    (void)size;
    return false;
#endif
}

static bool Steam_Running(void) {
#ifdef _WIN32
    wchar_t image[1024];
    DWORD pid = 0, bytes = sizeof(pid), size = 1024;
    HANDLE process;
    bool running = false;

    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", L"pid", RRF_RT_REG_DWORD, NULL, &pid, &bytes) != ERROR_SUCCESS || !pid) {
        return false;
    }
    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) {
        return false;
    }
    if (QueryFullProcessImageNameW(process, 0, image, &size) && size >= 10) {
        running = !_wcsicmp(image + size - 10, L"\\steam.exe");
    }
    CloseHandle(process);
    return running;
#elif defined(__linux__)
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    char path[1200];
    char comm[64];
    char* text;
    long pid;
    SDL_IOStream* f;
    size_t got;

    SDL_snprintf(path, sizeof(path), "%s.steam/steam.pid", home ? home : "/");
    text = SDL_LoadFile(path, NULL);
    if (!text) {
        return true;
    }
    pid = atol(text);
    SDL_free(text);
    if (pid <= 0) {
        return true;
    }
    SDL_snprintf(path, sizeof(path), "/proc/%ld/comm", pid);
    f = SDL_IOFromFile(path, "rb");
    if (!f) {
        return false;
    }
    got = SDL_ReadIO(f, comm, sizeof(comm) - 1);
    SDL_CloseIO(f);
    comm[got] = '\0';
    return !strncmp(comm, "steam", 5);
#else
    return true;
#endif
}

static bool Steam_LoggedIn(void) {
#ifdef _WIN32
    DWORD user = 0, bytes = sizeof(user);

    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", L"ActiveUser", RRF_RT_REG_DWORD, NULL, &user, &bytes) == ERROR_SUCCESS && user;
#else
    return true;
#endif
}

static void Steam_Poll(Uint64 now) {
    char root[1024];

    if (steamChecked && now - steamChecked < 2000) {
        return;
    }
    steamChecked = now ? now : 1;
    steamMissing = Steam_Root(root, sizeof(root)) && !Steam_Running();
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_STEAMOFF")) {
        steamMissing = true;
    }
#endif
    steamSignedIn = !steamMissing && Steam_LoggedIn();
}

static bool QL_Try(const char* library) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%s/steamapps/common/Quake Live/baseq3/pak00.pk3", library);
    if (!Pak_Valid(path)) {
        return false;
    }
    SDL_strlcpy(setup.pak, path, sizeof(setup.pak));
    SDL_snprintf(setup.ql, sizeof(setup.ql), "%s/steamapps/common/Quake Live", library);
    return true;
}

static bool QL_Find(void) {
    char root[1024], path[1200], library[1024];
    char* text;
    char* p;

#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_NOSTEAM")) {
        return false;
    }
    if (SDL_getenv("LAUNCHER_QL") && SDL_getenv("LAUNCHER_QL")[0]) {
        return QL_Try(SDL_getenv("LAUNCHER_QL"));
    }
#endif
    if (!Steam_Root(root, sizeof(root))) {
        return false;
    }
    if (QL_Try(root)) {
        return true;
    }
    SDL_snprintf(path, sizeof(path), "%s/steamapps/libraryfolders.vdf", root);
    text = SDL_LoadFile(path, NULL);
    if (!text) {
        return false;
    }
    for (p = text; (p = strstr(p, "\"path\"")) != NULL;) {
        int n = 0;

        p = strchr(p + 6, '"');
        if (!p) {
            break;
        }
        for (p++; *p && *p != '"' && n < (int)sizeof(library) - 1; p++) {
            if (p[0] == '\\' && p[1] == '\\') {
                p++;
            }
            library[n++] = *p;
        }
        library[n] = '\0';
        if (QL_Try(library)) {
            SDL_free(text);
            return true;
        }
    }
    SDL_free(text);
    return false;
}

static SDL_EnumerationResult SDLCALL User_Each(void* userdata, const char* dir, const char* name) {
    char path[1200];
    SDL_PathInfo info;
    const char* c;

    (void)userdata;
    for (c = name; *c; c++) {
        if (*c < '0' || *c > '9') {
            return SDL_ENUM_CONTINUE;
        }
    }
    SDL_snprintf(path, sizeof(path), "%s%s/baseq3/qzconfig.cfg", dir, name);
    if (SDL_GetPathInfo(path, &info) && (Sint64)info.modify_time > userWhen) {
        userWhen = (Sint64)info.modify_time;
        SDL_snprintf(setup.user, sizeof(setup.user), "%s%s/baseq3", dir, name);
    }
    return SDL_ENUM_CONTINUE;
}

static bool Dir_IsLink(const char* path);

static void Setup_Scan(void) {
    char test[1200];
    int kind;

    if (!setup.picked) {
        setup.found = QL_Find();
    }
    memset(setup.count, 0, sizeof(setup.count));
    memset(setup.bytes, 0, sizeof(setup.bytes));
    setup.user[0] = '\0';
    setup.canLink = false;
    if (!setup.found) {
        return;
    }
    SDL_snprintf(test, sizeof(test), "%s" PAK_GAME ".link", basePath);
    SDL_RemovePath(test);
    setup.canLink = File_Link(setup.pak, test);
    SDL_RemovePath(test);
    if (!setup.ql[0]) {
        return;
    }
    userWhen = 0;
    SDL_EnumerateDirectory(setup.ql, User_Each, NULL);
    SDL_snprintf(test, sizeof(test), "%s" BASE_DIR "/demos", basePath);
    setup.share = Dir_IsLink(test);
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_COMPARTIR") && SDL_getenv("LAUNCHER_COMPARTIR")[0]) {
        setup.share = SDL_atoi(SDL_getenv("LAUNCHER_COMPARTIR")) != 0;
    }
#endif
    for (kind = 0; setup.user[0] && kind < KIND_COUNT; kind++) {
        Tree_Walk(kind, NULL, false);
    }
}

static bool Zip_Safe(const char* name) {
    const char* p;

    if (!name[0] || name[0] == '/') {
        return false;
    }
    for (p = name; *p; p++) {
        if (*p == '\\' || *p == ':' || (unsigned char)*p < 0x20) {
            return false;
        }
        if (p[0] == '.' && p[1] == '.' && (p == name || p[-1] == '/') && (p[2] == '/' || !p[2])) {
            return false;
        }
    }
    return true;
}

static bool Zip_Next(const unsigned char* dir, unsigned dirSize, const unsigned char** at, char* name, size_t size) {
    const unsigned char* p = *at;
    unsigned n;

    if (p + 46 > dir + dirSize || Rd32(p) != 0x02014b50) {
        return false;
    }
    n = Rd16(p + 28);
    if (p + 46 + n > dir + dirSize || n >= size) {
        return false;
    }
    memcpy(name, p + 46, n);
    name[n] = '\0';
    *at = p + 46 + n + Rd16(p + 30) + Rd16(p + 32);
    return true;
}

static void Zip_Folders(const char* root, const char* name) {
    char path[1400];
    const char* cut;

    for (cut = strchr(name, '/'); cut; cut = strchr(cut + 1, '/')) {
        SDL_snprintf(path, sizeof(path), "%s%.*s", root, (int)(cut - name), name);
        SDL_CreateDirectory(path);
    }
}

static bool Zip_Unpack(SDL_IOStream* io, const unsigned char* entry, const char* to) {
    unsigned method = Rd16(entry + 10), crc = Rd32(entry + 16), left = Rd32(entry + 20), size = Rd32(entry + 24), header = Rd32(entry + 42);
    unsigned char local[30];
    unsigned char* in = malloc(ZIP_BLOCK);
    unsigned char* out = malloc(ZIP_BLOCK);
    SDL_IOStream* file;
    z_stream zs;
    unsigned long sum = crc32(0L, Z_NULL, 0);
    unsigned done = 0;
    int result = Z_OK;
    bool packed = false;
    bool ok = in && out && (method == 0 || method == 8) && Pak_ReadAt(io, header, local, sizeof(local)) && Rd32(local) == 0x04034b50 &&
              SDL_SeekIO(io, (Sint64)header + 30 + Rd16(local + 26) + Rd16(local + 28), SDL_IO_SEEK_SET) >= 0;

    memset(&zs, 0, sizeof(zs));
    if (ok && method == 8) {
        packed = inflateInit2(&zs, -MAX_WBITS) == Z_OK;
        ok = packed;
    }
    file = ok ? SDL_IOFromFile(to, "wb") : NULL;
    ok = file != NULL;
    while (ok && result != Z_STREAM_END && (left > 0 || method == 8)) {
        size_t n = left < ZIP_BLOCK ? left : ZIP_BLOCK;

        if (!n || SDL_ReadIO(io, in, n) != n) {
            ok = false;
            break;
        }
        left -= (unsigned)n;
        if (method == 0) {
            ok = SDL_WriteIO(file, in, n) == n;
            sum = crc32(sum, in, (uInt)n);
            done += (unsigned)n;
            Job_Add(n);
        } else {
            zs.next_in = in;
            zs.avail_in = (uInt)n;
            do {
                size_t got;

                zs.next_out = out;
                zs.avail_out = ZIP_BLOCK;
                result = inflate(&zs, Z_NO_FLUSH);
                if (result != Z_OK && result != Z_STREAM_END && result != Z_BUF_ERROR) {
                    ok = false;
                    break;
                }
                got = ZIP_BLOCK - zs.avail_out;
                if (got) {
                    ok = SDL_WriteIO(file, out, got) == got;
                    sum = crc32(sum, out, (uInt)got);
                    done += (unsigned)got;
                    Job_Add(got);
                }
            } while (ok && result != Z_STREAM_END && zs.avail_out == 0);
        }
        ok = ok && !SDL_GetAtomicInt(&jobStop);
    }
    if (packed) {
        inflateEnd(&zs);
    }
    if (file && !SDL_CloseIO(file)) {
        ok = false;
    }
    free(in);
    free(out);
    ok = ok && done == size && (unsigned)sum == crc;
    if (!ok && file) {
        SDL_RemovePath(to);
    }
    return ok;
}

static bool File_Free(const char* path) {
    SDL_IOStream* io = SDL_IOFromFile(path, "r+b");

    if (!io) {
        return false;
    }
    SDL_CloseIO(io);
    return true;
}

static bool File_Wait(const char* path) {
    int i;

    for (i = 0; i < 50 && !SDL_GetAtomicInt(&jobStop); i++) {
        if (File_Free(path)) {
            return true;
        }
        SDL_Delay(100);
    }
    return false;
}

static void Zip_Mode(const unsigned char* entry, const char* path) {
#ifdef _WIN32
    (void)entry;
    (void)path;
#else
    unsigned mode = Rd32(entry + 38) >> 16 & 0777;

    if (entry[5] == 3 && mode) {
        chmod(path, (mode_t)mode);
    }
#endif
}

static void File_Exec(const char* path) {
#ifdef _WIN32
    (void)path;
#else
    chmod(path, 0755);
#endif
}

#ifdef __APPLE__
static bool Tree_Copy(const char* from, const char* to) {
    char a[1400], b[1400];
    char** names;
    char* cut;
    struct stat st;
    int count = 0, i;
    bool ok;

    names = SDL_GlobDirectory(from, NULL, 0, &count);
    ok = names != NULL && SDL_CreateDirectory(to);
    for (i = 0; ok && i < count; i++) {
        SDL_snprintf(a, sizeof(a), "%s/%s", from, names[i]);
        SDL_snprintf(b, sizeof(b), "%s/%s", to, names[i]);
        if (lstat(a, &st) != 0) {
            ok = false;
        } else if (S_ISDIR(st.st_mode)) {
            ok = SDL_CreateDirectory(b);
        } else if (S_ISREG(st.st_mode)) {
            cut = strrchr(b, '/');
            *cut = '\0';
            ok = SDL_CreateDirectory(b);
            *cut = '/';
            ok = ok && File_Copy(a, b) && chmod(b, st.st_mode & 0777) == 0;
        }
    }
    SDL_free(names);
    return ok;
}
#endif

static bool Self_Copy(const char* root, const char* exe) {
#ifdef __APPLE__
    char to[1200];

    if (selfApp[0]) {
        SDL_snprintf(to, sizeof(to), "%s" SELF_APP, root);
        return Tree_Copy(selfApp, to);
    }
#else
    (void)root;
#endif
    return File_Copy(selfPath, exe);
}

static bool Zip_Swap(const char* from, const char* to) {
    char old[1400];

    if (Path_Same(to, selfPath)) {
        SDL_snprintf(old, sizeof(old), "%s.old", to);
        SDL_RemovePath(old);
        if (!SDL_RenamePath(to, old)) {
            return false;
        }
    }
    return SDL_RenamePath(from, to);
}

static int Zip_Extract(const char* zip, const char* root, char* version, size_t versionSize) {
    char note[64], name[260], from[1400], to[1400];
    SDL_IOStream* io = SDL_IOFromFile(zip, "rb");
    unsigned char* dir = NULL;
    const unsigned char* p;
    const unsigned char* entry;
    unsigned count = 0, dirSize = 0, k;
    Sint64 total = 0;
    int fail = FAIL_NONE, pass;

    if (io) {
        dir = Zip_Dir(io, &count, &dirSize, note, sizeof(note));
    }
    if (!dir) {
        if (io) {
            SDL_CloseIO(io);
        }
        return FAIL_FILE;
    }
    for (pass = 0; pass < 5; pass++) {
        if (fail != FAIL_NONE && pass < 4) {
            pass = 3;
            continue;
        }
        if (pass == 4 && fail == FAIL_NONE) {
            break;
        }
        if (pass == 1) {
            jobBytes = 0;
            SDL_SetAtomicInt(&jobKb, 0);
            SDL_SetAtomicInt(&jobTotal, (int)(total >> 10));
        }
        p = dir;
        for (k = 0; k < count && (fail == FAIL_NONE || pass == 4); k++) {
            entry = p;
            if (!Zip_Next(dir, dirSize, &p, name, sizeof(name))) {
                fail = FAIL_FILE;
                break;
            }
            if (!name[0] || name[strlen(name) - 1] == '/') {
                continue;
            }
            SDL_snprintf(to, sizeof(to), "%s%s", root, name);
            SDL_snprintf(from, sizeof(from), "%s.new", to);
            switch (pass) {
                case 0:
                    if (!Zip_Safe(name)) {
                        fail = FAIL_FILE;
                    }
                    total += Rd32(entry + 24);
                    break;
                case 1:
                    Zip_Folders(root, name);
                    if (!Zip_Unpack(io, entry, from)) {
                        fail = FAIL_FILE;
                    }
                    Zip_Mode(entry, from);
                    break;
                case 2:
                    if (!Path_Same(to, selfPath) && Path_IsFile(to) && !File_Wait(to)) {
                        fail = FAIL_BUSY;
                    }
                    break;
                case 3:
                    if (!Zip_Swap(from, to)) {
                        fail = FAIL_FILE;
                    }
                    break;
                default:
                    SDL_RemovePath(from);
                    break;
            }
        }
    }
    free(dir);
    SDL_CloseIO(io);
    if (fail == FAIL_NONE && version && !strncmp(note, PACKAGE_NOTE, strlen(PACKAGE_NOTE))) {
        const char* v = note + strlen(PACKAGE_NOTE);
        size_t n = 0;

        while (n < versionSize - 1 && ((v[n] >= '0' && v[n] <= '9') || (v[n] >= 'a' && v[n] <= 'z') || v[n] == '.' || v[n] == '-')) {
            n++;
        }
        if (n) {
            memcpy(version, v, n);
            version[n] = '\0';
        }
    }
    return fail;
}

static SDL_EnumerationResult SDLCALL Tree_Drop(void* userdata, const char* dir, const char* name);
static bool Dir_IsLink(const char* path);
static bool Dir_Unlink(const char* path);

static void Tree_Remove(const char* path) {
    char bare[1400];
    size_t n;

    SDL_strlcpy(bare, path, sizeof(bare));
    n = SDL_strlen(bare);
    while (n > 1 && (bare[n - 1] == '/' || bare[n - 1] == '\\')) {
        bare[--n] = '\0';
    }
    if (Dir_IsLink(bare)) {
        if (!Dir_Unlink(bare)) {
            SDL_RemovePath(bare);
        }
        return;
    }
    SDL_EnumerateDirectory(path, Tree_Drop, NULL);
    SDL_RemovePath(path);
}

static SDL_EnumerationResult SDLCALL Tree_Drop(void* userdata, const char* dir, const char* name) {
    char path[1400];
    SDL_PathInfo info;

    (void)userdata;
    SDL_snprintf(path, sizeof(path), "%s%s", dir, name);
    if (Dir_IsLink(path)) {
        if (!Dir_Unlink(path)) {
            SDL_RemovePath(path);
        }
    } else if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY) {
        Tree_Remove(path);
    } else {
        SDL_RemovePath(path);
    }
    return SDL_ENUM_CONTINUE;
}

#ifndef __APPLE__
static void Legacy_Drop(const char* path) {
    int i;

    for (i = 0; i < 20 && Path_IsFile(path) && !SDL_RemovePath(path); i++) {
        SDL_Delay(100);
    }
}
#endif

static void Legacy_Tidy(const char* root) {
#ifdef __APPLE__
    static const char* const apps[][2] = {
        {SELF_APP, SELF_APP_LEGACY},
        {BIN_DIR "quakezero.app", BIN_DIR "ioquakelive.app"},
    };
#else
    static const char* const files[][2] = {
        {SELF_NAME, SELF_LEGACY},
        {BIN_DIR GAME_NAME, BIN_DIR GAME_LEGACY},
        {BIN_DIR VULKAN_NAME, BIN_DIR VULKAN_LEGACY},
    };
#endif
    static const char* const gone[] = {
        SELF_LEGACY ".old", "ioquakelive-download.part", "ioquakelive-abrir.txt", "ioquakelive-join.txt", BIN_DIR "ioquakelive-launcher-OFL.txt",
    };
    char from[1200], to[1200];
    size_t i;

#ifdef __APPLE__
    for (i = 0; i < SDL_arraysize(apps); i++) {
        SDL_PathInfo info;

        SDL_snprintf(from, sizeof(from), "%s%s", root, apps[i][1]);
        SDL_snprintf(to, sizeof(to), "%s%s", root, apps[i][0]);
        if (SDL_GetPathInfo(to, &info) && SDL_strncmp(selfPath, from, SDL_strlen(from))) {
            Tree_Remove(from);
        }
    }
#else
    for (i = 0; i < SDL_arraysize(files); i++) {
        SDL_snprintf(from, sizeof(from), "%s%s", root, files[i][1]);
        SDL_snprintf(to, sizeof(to), "%s%s", root, files[i][0]);
        if (Path_IsFile(from) && Path_IsFile(to) && !Path_Same(from, selfPath)) {
            Legacy_Drop(from);
        }
    }
#endif
    for (i = 0; i < SDL_arraysize(gone); i++) {
        SDL_snprintf(from, sizeof(from), "%s%s", root, gone[i]);
        SDL_RemovePath(from);
    }
}

static bool File_Same(const char* a, const char* b) {
    SDL_PathInfo x, y;
    void* p;
    void* q;
    size_t n = 0, m = 0;
    bool same;

    if (!SDL_GetPathInfo(a, &x) || !SDL_GetPathInfo(b, &y) || x.size != y.size) {
        return false;
    }
    if (x.size > PAK_MAX_FILE) {
        return true;
    }
    p = SDL_LoadFile(a, &n);
    q = SDL_LoadFile(b, &m);
    same = p && q && n == m && !SDL_memcmp(p, q, n);
    SDL_free(p);
    SDL_free(q);
    return same;
}

typedef struct {
    const char* to;
    bool top, link;
} base_t;

static SDL_EnumerationResult SDLCALL Base_Each(void* userdata, const char* dir, const char* name) {
    const base_t* base = userdata;
    char from[1400], to[1400], keep[1430];
    SDL_PathInfo info, there;
    const char* ext = SDL_strrchr(name, '.');
    bool ours = base->top && (!SDL_strcasecmp(name, "iobin.pk3") || !SDL_strcasecmp(name, "pak01.pk3"));
    bool taken;
    int i;

    SDL_snprintf(from, sizeof(from), "%s%s", dir, name);
    SDL_snprintf(to, sizeof(to), "%s/%s", base->to, name);
    if (!SDL_GetPathInfo(from, &info)) {
        return SDL_ENUM_CONTINUE;
    }
    taken = SDL_GetPathInfo(to, &there);
    if (base->top && !SDL_strcasecmp(name, "qzbin.pk3")) {
        if (!base->link) {
            SDL_RemovePath(from);
        }
        return SDL_ENUM_CONTINUE;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        if (!taken) {
            SDL_RenamePath(from, to);
        } else if (there.type == SDL_PATHTYPE_DIRECTORY) {
            base_t inner = {to, false, base->link};

            SDL_EnumerateDirectory(from, Base_Each, &inner);
            SDL_RemovePath(from);
        }
        return SDL_ENUM_CONTINUE;
    }
    if (ours && (taken || !SDL_strcasecmp(name, "iobin.pk3"))) {
        SDL_RemovePath(from);
    } else if (base->link && ext && !SDL_strcasecmp(ext, ".pk3")) {
        if (!taken) {
            File_Link(from, to);
        }
    } else if (!taken) {
        SDL_RenamePath(from, to);
    } else if (File_Same(from, to)) {
        SDL_RemovePath(from);
    } else {
        SDL_snprintf(keep, sizeof(keep), "%s." BASE_LEGACY, to);
        for (i = 2; i < 100 && SDL_GetPathInfo(keep, &there); i++) {
            SDL_snprintf(keep, sizeof(keep), "%s." BASE_LEGACY ".%d", to, i);
        }
        SDL_RenamePath(from, keep);
    }
    return SDL_ENUM_CONTINUE;
}

static void Base_Move(const char* root) {
    char from[1200], to[1200], path[1200];
    SDL_PathInfo info;
    base_t base = {to, true, false};
    int i;

    SDL_snprintf(from, sizeof(from), "%s" BASE_LEGACY, root);
    SDL_snprintf(to, sizeof(to), "%s" BASE_DIR, root);
    if (!SDL_GetPathInfo(from, &info) || info.type != SDL_PATHTYPE_DIRECTORY || !Code_Has(root)) {
        return;
    }
    SDL_snprintf(path, sizeof(path), "%squakelive_steam.exe", root);
    base.link = Path_IsFile(path);
    if (!base.link) {
        SDL_snprintf(path, sizeof(path), "%s/qzbin.pk3", from);
        SDL_RemovePath(path);
    }
    if (!base.link && !SDL_GetPathInfo(to, &info) && SDL_RenamePath(from, to)) {
        return;
    }
    SDL_CreateDirectory(to);
    for (i = 0; i < 25; i++) {
        SDL_EnumerateDirectory(from, Base_Each, &base);
        SDL_snprintf(path, sizeof(path), "%s/pak00.pk3", from);
        if (base.link || SDL_RemovePath(from) || !Path_IsFile(path)) {
            return;
        }
        SDL_Delay(200);
    }
}

static void Layout_Tidy(const char* root) {
    static const char* const old[] = {
#ifdef __APPLE__
        "ioquakelive.app",
        "quakezero.app",
#else
        GAME_NAME,
        VULKAN_NAME,
        GAME_LEGACY,
        VULKAN_LEGACY,
        "opengl1" GAME_ARCH LIB_EXT,
        "opengl2" GAME_ARCH LIB_EXT,
        "vulkan" GAME_ARCH LIB_EXT,
#ifdef _WIN32
        "SDL3.dll",
#else
        "libSDL3.so.0",
#endif
#endif
        "ioquakelive-launcher-OFL.txt",
    };
    char path[1200];
    size_t i;

    Legacy_Tidy(root);
    SDL_snprintf(path, sizeof(path), "%s" BIN_DIR GAME_NAME, root);
    if (!Path_IsFile(path)) {
        return;
    }
    for (i = 0; i < SDL_arraysize(old); i++) {
        SDL_snprintf(path, sizeof(path), "%s%s", root, old[i]);
        Tree_Remove(path);
    }
}

static void Zip_Note(const char* zip, char* out, size_t size) {
    char note[64];
    unsigned count = 0, dirSize = 0;
    SDL_IOStream* io = SDL_IOFromFile(zip, "rb");
    unsigned char* dir = io ? Zip_Dir(io, &count, &dirSize, note, sizeof(note)) : NULL;
    const char* v = note + strlen(PACKAGE_NOTE);
    size_t n = 0;

    out[0] = '\0';
    if (dir && !strncmp(note, PACKAGE_NOTE, strlen(PACKAGE_NOTE))) {
        while (n < size - 1 && ((v[n] >= '0' && v[n] <= '9') || (v[n] >= 'a' && v[n] <= 'z') || v[n] == '.' || v[n] == '-')) {
            out[n] = v[n];
            n++;
        }
        out[n] = '\0';
    }
    free(dir);
    if (io) {
        SDL_CloseIO(io);
    }
}

static bool Zip_HasBin(const char* zip) {
    char note[64], name[260];
    unsigned count = 0, dirSize = 0, k;
    const unsigned char* p;
    bool found = false;
    SDL_IOStream* io = SDL_IOFromFile(zip, "rb");
    unsigned char* dir = io ? Zip_Dir(io, &count, &dirSize, note, sizeof(note)) : NULL;

    for (p = dir, k = 0; dir && !found && k < count && Zip_Next(dir, dirSize, &p, name, sizeof(name)); k++) {
        found = !strncmp(name, BIN_DIR, strlen(BIN_DIR));
    }
    free(dir);
    if (io) {
        SDL_CloseIO(io);
    }
    return found;
}

static bool Local_Fresh(void) {
    return install.local && (SDL_GetAtomicInt(&checkState) != CHECK_DONE || (install.have[0] && Version_Compare(install.have, latestVersion) >= 0));
}

static void Install_Refresh(void) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%s/", install.dir);
    install.adopt = Game_Has(path, GAME_NAME) && Code_Has(path);
    install.fail = FAIL_NONE;
}

static int Install_Work(bool update) {
    char root[1100], path[1200], exe[1200], hash[65], found[32];
    const char* source = install.zip;
    pack_t* pack = update ? &packLatest : &packJob;
    bool fetched = false, listed = false, hasBin, local = !update && install.local;
    int fail;
#ifdef LAUNCHER_SHOT
    const char* option = SDL_getenv("LAUNCHER_ZIP");

    if (update && option && option[0]) {
        source = option;
        local = true;
    }
#endif

    SDL_strlcpy(jobVersion, PRODUCT_VERSION, sizeof(jobVersion));
    if (update) {
        SDL_strlcpy(root, basePath, sizeof(root));
    } else {
        SDL_snprintf(root, sizeof(root), "%s/", install.dir);
        SDL_snprintf(path, sizeof(path), "%sbaseqz", root);
        SDL_snprintf(exe, sizeof(exe), "%s" PART_NAME, root);
        if (!SDL_CreateDirectory(path) || !SDL_SaveFile(exe, "", 0)) {
            return FAIL_FOLDER;
        }
        SDL_RemovePath(exe);
    }
    if (!update && install.adopt && !Game_Version(root, jobVersion, sizeof(jobVersion))) {
        SDL_strlcpy(jobVersion, "0", sizeof(jobVersion));
    }
    if (update || !install.adopt) {
        if (local && !update) {
            char have[32];

            Zip_Note(source, have, sizeof(have));
            SDL_strlcpy(jobVersion, have[0] ? have : "0", sizeof(jobVersion));
            if (Release_Fetch(jobText, sizeof(jobText)) && Package_Find(jobText, pack) && (!have[0] || Version_Compare(pack->version, have) > 0)) {
                local = false;
                listed = true;
                SDL_SetAtomicInt(&jobPhase, PHASE_DOWNLOAD);
            }
        }
        if (!local) {
            if (!update && !listed && (!Release_Fetch(jobText, sizeof(jobText)) || !Package_Find(jobText, pack)) &&
                !Package_Mirror(PRODUCT_VERSION, pack)) {
                return FAIL_NET;
            }
            if (jobKind == JOB_REPAIR) {
                SDL_snprintf(path, sizeof(path), TAG_API "%s", installedVersion);
                if ((Http_Get(path, jobText, sizeof(jobText)) && Package_Find(jobText, &packJob)) || Package_Mirror(installedVersion, &packJob)) {
                    pack = &packJob;
                } else if (!pack->url[0]) {
                    return FAIL_NET;
                }
            }
            SDL_snprintf(path, sizeof(path), "%s" PART_NAME, root);
            SDL_SetAtomicInt(&jobTotal, (int)(pack->size >> 10));
            hash[0] = '\0';
            if (!Http_File(pack->url, path, hash) || SDL_strcasecmp(hash, pack->hash)) {
                SDL_RemovePath(path);
                return FAIL_NET;
            }
            SDL_strlcpy(jobVersion, pack->version, sizeof(jobVersion));
            source = path;
            fetched = true;
        }
        SDL_SetAtomicInt(&jobPhase, PHASE_INSTALL);
        hasBin = Zip_HasBin(source);
        fail = Zip_Extract(source, root, fetched ? NULL : jobVersion, sizeof(jobVersion));
        if (fetched) {
            SDL_RemovePath(path);
        }
        if (fail != FAIL_NONE) {
            return fail;
        }
        SDL_snprintf(path, sizeof(path), "%s" BIN_DIR GAME_NAME, root);
        if (!hasBin && Path_IsFile(path)) {
            SDL_snprintf(path, sizeof(path), "%s" BIN_DIR, root);
            Tree_Remove(path);
        }
        if (hasBin) {
            Layout_Tidy(root);
        }
        Base_Move(root);
        if (SDL_strcmp(jobVersion, "0") && Game_Version(root, found, sizeof(found)) && Version_Compare(found, jobVersion)) {
            return FAIL_FILE;
        }
    }
    if (!update) {
        SDL_snprintf(exe, sizeof(exe), "%s" SELF_NAME, root);
        if ((install.adopt || !Path_IsFile(exe) || Version_Compare(PRODUCT_VERSION, jobVersion) > 0) && !Path_Same(exe, selfPath) && !Self_Copy(root, exe)) {
            return FAIL_FILE;
        }
        File_Exec(exe);
    }
    return FAIL_NONE;
}

static bool Bin_Place(void) {
    char from[1200], to[1200];
    const char* cut = SDL_strrchr(setup.pak, '/');
    const char* back = SDL_strrchr(setup.pak, '\\');
    SDL_PathInfo info;
    size_t dir;

    if (back && (!cut || back > cut)) {
        cut = back;
    }
    if (!cut) {
        return true;
    }
    dir = (size_t)(cut - setup.pak) + 1;
    if (dir + 8 >= sizeof(from)) {
        return true;
    }
    SDL_memcpy(from, setup.pak, dir);
    SDL_strlcpy(from + dir, "bin.pk3", sizeof(from) - dir);
    if (!SDL_GetPathInfo(from, &info) || info.type != SDL_PATHTYPE_FILE) {
        return true;
    }
    SDL_snprintf(to, sizeof(to), "%s" BASE_DIR "/bin.pk3", basePath);
    return File_Place(from, to, info.size, setup.canLink);
}

#ifdef _WIN32
typedef struct {
    DWORD tag;
    WORD size;
    WORD reserved;
    WORD subOffset;
    WORD subLength;
    WORD printOffset;
    WORD printLength;
    WCHAR path[2048];
} junction_t;
#endif

typedef struct {
    const char* to;
    bool ok;
} merge_t;

static bool Dir_IsLink(const char* path) {
#ifdef _WIN32
    wchar_t wide[1024];
    WIN32_FIND_DATAW data;
    HANDLE h;

    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 1024)) {
        return false;
    }
    h = FindFirstFileW(wide, &data);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }
    FindClose(h);
    return (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
           (data.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT || data.dwReserved0 == IO_REPARSE_TAG_SYMLINK);
#else
    struct stat st;

    return lstat(path, &st) == 0 && S_ISLNK(st.st_mode);
#endif
}

static bool Dir_Unlink(const char* path) {
#ifdef _WIN32
    wchar_t wide[1024];

    return MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 1024) && RemoveDirectoryW(wide);
#else
    return unlink(path) == 0;
#endif
}

static bool Dir_Same(const char* a, const char* b) {
#ifdef _WIN32
    wchar_t wa[1024], wb[1024];
    BY_HANDLE_FILE_INFORMATION x, y;
    HANDLE ha, hb;
    bool same = false;

    if (!MultiByteToWideChar(CP_UTF8, 0, a, -1, wa, 1024) || !MultiByteToWideChar(CP_UTF8, 0, b, -1, wb, 1024)) {
        return false;
    }
    ha = CreateFileW(wa, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    hb = CreateFileW(wb, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (ha != INVALID_HANDLE_VALUE && hb != INVALID_HANDLE_VALUE && GetFileInformationByHandle(ha, &x) && GetFileInformationByHandle(hb, &y)) {
        same = x.dwVolumeSerialNumber == y.dwVolumeSerialNumber && x.nFileIndexHigh == y.nFileIndexHigh && x.nFileIndexLow == y.nFileIndexLow;
    }
    if (ha != INVALID_HANDLE_VALUE) {
        CloseHandle(ha);
    }
    if (hb != INVALID_HANDLE_VALUE) {
        CloseHandle(hb);
    }
    return same;
#else
    struct stat x, y;

    return stat(a, &x) == 0 && stat(b, &y) == 0 && x.st_dev == y.st_dev && x.st_ino == y.st_ino;
#endif
}

static bool Dir_MakeLink(const char* target, const char* link) {
#ifdef _WIN32
    wchar_t wide[1024], full[1024], at[1024];
    junction_t j;
    DWORD n, bytes;
    HANDLE h;
    bool ok;

    if (!MultiByteToWideChar(CP_UTF8, 0, target, -1, wide, 1024) || !MultiByteToWideChar(CP_UTF8, 0, link, -1, at, 1024)) {
        return false;
    }
    n = GetFullPathNameW(wide, 1024, full, NULL);
    if (!n || n >= 1000 || !CreateDirectoryW(at, NULL)) {
        return false;
    }
    SDL_zero(j);
    j.tag = IO_REPARSE_TAG_MOUNT_POINT;
    j.subLength = (WORD)((n + 4) * sizeof(WCHAR));
    j.printOffset = (WORD)(j.subLength + sizeof(WCHAR));
    j.printLength = (WORD)(n * sizeof(WCHAR));
    SDL_memcpy(j.path, L"\\??\\", 4 * sizeof(WCHAR));
    SDL_memcpy(j.path + 4, full, n * sizeof(WCHAR));
    SDL_memcpy(j.path + n + 5, full, n * sizeof(WCHAR));
    j.size = (WORD)(4 * sizeof(WORD) + j.subLength + j.printLength + 2 * sizeof(WCHAR));
    h = CreateFileW(at, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
    ok = h != INVALID_HANDLE_VALUE && DeviceIoControl(h, FSCTL_SET_REPARSE_POINT, &j, (DWORD)j.size + 8, NULL, 0, &bytes, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        CloseHandle(h);
    }
    if (!ok) {
        RemoveDirectoryW(at);
    }
    return ok;
#else
    return symlink(target, link) == 0;
#endif
}

static bool File_Move(const char* from, const char* to) {
    SDL_PathInfo a, b;

    if (SDL_RenamePath(from, to)) {
        return true;
    }
    return SDL_GetPathInfo(from, &a) && File_Copy(from, to) && SDL_GetPathInfo(to, &b) && a.size == b.size && SDL_RemovePath(from);
}

static SDL_EnumerationResult SDLCALL Dir_MergeEach(void* userdata, const char* dir, const char* name) {
    merge_t* merge = userdata;
    char from[1200], to[1200];
    SDL_PathInfo info;
    const char* ext = SDL_strrchr(name, '.');
    int stem = ext ? (int)(ext - name) : (int)SDL_strlen(name), i;

    SDL_snprintf(from, sizeof(from), "%s%s", dir, name);
    SDL_snprintf(to, sizeof(to), "%s/%s", merge->to, name);
    if (!SDL_GetPathInfo(from, &info)) {
        merge->ok = false;
        return SDL_ENUM_CONTINUE;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        merge_t inner;

        if (Dir_IsLink(from)) {
            merge->ok = false;
            return SDL_ENUM_CONTINUE;
        }
        inner.to = to;
        inner.ok = true;
        SDL_CreateDirectory(to);
        SDL_EnumerateDirectory(from, Dir_MergeEach, &inner);
        merge->ok = inner.ok && SDL_RemovePath(from) && merge->ok;
        return SDL_ENUM_CONTINUE;
    }
    if (SDL_GetPathInfo(to, NULL)) {
        if (File_Same(from, to)) {
            merge->ok = SDL_RemovePath(from) && merge->ok;
            return SDL_ENUM_CONTINUE;
        }
        for (i = 2; i < 100; i++) {
            SDL_snprintf(to, sizeof(to), "%s/%.*s (%d)%s", merge->to, stem, name, i, ext ? ext : "");
            if (!SDL_GetPathInfo(to, NULL)) {
                break;
            }
        }
        if (i == 100) {
            merge->ok = false;
            return SDL_ENUM_CONTINUE;
        }
    }
    merge->ok = File_Move(from, to) && merge->ok;
    return SDL_ENUM_CONTINUE;
}

static bool Dir_Share(const char* name) {
    char from[1200], to[1200];
    SDL_PathInfo info;
    merge_t merge;

    SDL_snprintf(from, sizeof(from), "%s/%s", setup.user, name);
    SDL_snprintf(to, sizeof(to), "%s" BASE_DIR "/%s", basePath, name);
    SDL_CreateDirectory(from);
    if (!SDL_GetPathInfo(from, &info) || info.type != SDL_PATHTYPE_DIRECTORY) {
        return false;
    }
    if (Dir_IsLink(to)) {
        if (Dir_Same(from, to)) {
            return true;
        }
        if (!Dir_Unlink(to)) {
            return false;
        }
    } else if (SDL_GetPathInfo(to, &info)) {
        if (info.type != SDL_PATHTYPE_DIRECTORY) {
            return false;
        }
        merge.to = from;
        merge.ok = true;
        SDL_EnumerateDirectory(to, Dir_MergeEach, &merge);
        if (!merge.ok || !SDL_RemovePath(to)) {
            return false;
        }
    }
    return Dir_MakeLink(from, to);
}

static bool Dir_Unshare(const char* name) {
    char to[1200];

    SDL_snprintf(to, sizeof(to), "%s" BASE_DIR "/%s", basePath, name);
    return !Dir_IsLink(to) || (Dir_Unlink(to) && SDL_CreateDirectory(to));
}

static int SDLCALL Job_Thread(void* unused) {
    char to[1200];
    bool ok = true;
    int fail;

    (void)unused;
    SDL_snprintf(to, sizeof(to), "%sbaseqz", basePath);
    switch (jobKind) {
        case JOB_INSTALL:
        case JOB_UPDATE:
        case JOB_REPAIR:
            fail = Install_Work(jobKind != JOB_INSTALL);
            SDL_SetAtomicInt(&jobFail, fail);
            ok = fail == FAIL_NONE;
            break;
        case JOB_SCAN:
            Setup_Scan();
            break;
        case JOB_FILES:
            SDL_CreateDirectory(to);
            SDL_snprintf(to, sizeof(to), "%s" PAK_GAME, basePath);
            if (!Pak_Valid(to)) {
                SDL_RemovePath(to);
            }
            ok = File_Place(setup.pak, to, PAK_GAME_SIZE, setup.canLink) && Pak_Valid(to) && Bin_Place();
            break;
        case JOB_SETTINGS:
            if (setup.want[KIND_CONFIG]) {
                ok = Tree_Walk(KIND_CONFIG, to, false);
            }
            if (setup.want[KIND_HUD]) {
                ok = Tree_Walk(KIND_HUD, to, false) && ok;
            }
            break;
        default:
            if (setup.share) {
                ok = Dir_Share("demos");
                ok = Dir_Share("screenshots") && ok;
            } else {
                ok = Dir_Unshare("demos") && Dir_Unshare("screenshots");
                ok = Tree_Walk(KIND_DEMOS, to, setup.canLink) && ok;
            }
            break;
    }
    SDL_SetAtomicInt(&jobRun, ok && !SDL_GetAtomicInt(&jobStop) ? RUN_OK : RUN_FAIL);
    Wake();
    return 0;
}

static void Job_Start(int kind, Sint64 bytes) {
    if (SDL_GetAtomicInt(&jobRun) == RUN_BUSY) {
        return;
    }
    if (jobThread) {
        SDL_WaitThread(jobThread, NULL);
    }
    jobKind = kind;
    jobBytes = 0;
    SDL_SetAtomicInt(&jobTotal, (int)(bytes >> 10));
    SDL_SetAtomicInt(&jobKb, 0);
    SDL_SetAtomicInt(&jobFail, FAIL_NONE);
    SDL_SetAtomicInt(&jobPhase, kind == JOB_INSTALL && (Local_Fresh() || install.adopt) ? PHASE_INSTALL : PHASE_DOWNLOAD);
    SDL_SetAtomicInt(&jobRun, RUN_BUSY);
    jobThread = SDL_CreateThread(Job_Thread, "job", NULL);
    if (!jobThread) {
        SDL_SetAtomicInt(&jobRun, RUN_FAIL);
    }
}

static const char* Desktop_Folder(void) {
#ifdef LAUNCHER_SHOT
    const char* option = SDL_getenv("LAUNCHER_DESKTOP");

    if (option && option[0]) {
        return option;
    }
#endif
    return SDL_GetUserFolder(SDL_FOLDER_DESKTOP);
}

static void Link_Refresh(const char* path, bool autostart) {
#ifdef _WIN32
    if (autostart) {
        Autostart_Make(path);
    } else {
        Link_Save(selfPath, basePath, path, NULL, 0);
    }
#elif defined(__APPLE__)
    (void)autostart;
    unlink(path);
    symlink(selfApp, path);
#else
    if (autostart) {
        Autostart_Make(path);
    } else if (Desktop_Plain(selfPath) && Desktop_Plain(basePath)) {
        const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
        char icon[1200];

        SDL_snprintf(icon, sizeof(icon), "%s.local/share/icons/quakezero.png", home ? home : "");
        if (!Path_IsFile(icon)) {
            SDL_SaveFile(icon, launcherLogo, launcherLogoSize);
        }
        Desktop_Write(path, selfPath, "", basePath, icon);
    }
#endif
}

static bool Link_Exists(const char* path) {
#ifdef _WIN32
    return SDL_GetPathInfo(path, NULL);
#else
    struct stat st;

    return lstat(path, &st) == 0;
#endif
}

static void Link_Rename(const char* path, bool autostart, bool force) {
    static const char* const old[] = {OLD_LINK_NAMES};
    char from[1200];
    size_t keep = SDL_strlen(path) - SDL_strlen(LINK_NAME), i;
    bool found = Link_Exists(path);

    for (i = 0; i < SDL_arraysize(old); i++) {
        if (keep + SDL_strlen(old[i]) + 1 > sizeof(from)) {
            continue;
        }
        SDL_memcpy(from, path, keep);
        SDL_strlcpy(from + keep, old[i], sizeof(from) - keep);
        if (!Link_Exists(from)) {
            continue;
        }
        if (found) {
            SDL_RemovePath(from);
        } else {
            found = SDL_RenamePath(from, path);
        }
        force = true;
    }
    if (found && force) {
        Link_Refresh(path, autostart);
    }
}

static void Links_Rename(bool force) {
    const char* desktop = Desktop_Folder();
    char path[1200];

#ifdef _WIN32
    if (Programs_Folder(path, sizeof(path))) {
        SDL_strlcat(path, "\\" LINK_NAME, sizeof(path));
        Link_Rename(path, false, force);
    }
#elif !defined(__APPLE__)
    if (SDL_GetUserFolder(SDL_FOLDER_HOME)) {
        SDL_snprintf(path, sizeof(path), "%s.local/share/applications/" LINK_NAME, SDL_GetUserFolder(SDL_FOLDER_HOME));
        Link_Rename(path, false, force);
    }
#endif
    if (desktop) {
        SDL_snprintf(path, sizeof(path), "%s" LINK_NAME, desktop);
        Link_Rename(path, false, force);
    }
#ifndef __APPLE__
    if (Autostart_Path(path, sizeof(path))) {
        Link_Rename(path, true, force);
    }
#endif
#ifdef _WIN32
    {
        wchar_t have[64];

        if (Reg_Read(DEMO_EXT, NULL, have, 64) && (!wcscmp(have, DEMO_LEGACY) || (force && !wcscmp(have, DEMO_PROGID) && !Demos_On()))) {
            Demos_Set(true);
        }
        RegDeleteKeyValueW(HKEY_CURRENT_USER, DEMO_EXT L"\\OpenWithProgids", DEMO_LEGACY);
        RegDeleteTreeW(HKEY_CURRENT_USER, CLASSES DEMO_LEGACY);
    }
#elif defined(__APPLE__)
    if (SDL_GetUserFolder(SDL_FOLDER_HOME)) {
        SDL_snprintf(path, sizeof(path), "%sLibrary/LaunchAgents/com.ioquakelive.launcher.plist", SDL_GetUserFolder(SDL_FOLDER_HOME));
        force = Link_Exists(path) && SDL_RemovePath(path);
        if ((force || Autostart_On()) && Autostart_Path(path, sizeof(path))) {
            Autostart_Make(path);
        }
    }
#else
    if (force && SDL_GetUserFolder(SDL_FOLDER_HOME)) {
        SDL_snprintf(path, sizeof(path), "%s.local/share/icons/ioquakelive.png", SDL_GetUserFolder(SDL_FOLDER_HOME));
        SDL_RemovePath(path);
    }
#endif
}

static void Setup_Enter(int step) {
    if (step != STEP_NONE && setup.step != STEP_NONE && step != setup.step) {
        stepDir = step > setup.step ? 1 : -1;
        stepFrom = setup.step;
        stepHeat = 0.0f;
        stepStart = SDL_GetTicksNS();
    }
    if (step == STEP_PREFS) {
        prefShortcut = true;
        prefDemos = false;
        prefStartup = Autostart_On();
        prefBeta = betaChannel;
    }
    setup.step = step;
    setup.failed = false;
    setup.wrongFile = false;
    setupSaved = step;
    Settings_Save();
    if (step == STEP_NONE) {
        notesHeat = 0.0f;
    }
}

static void Setup_Next(void) {
    Setup_Enter(setup.step >= STEP_PREFS ? STEP_NONE : setup.step + 1);
}

static void Setup_Back(void) {
    if (install.active || setup.step <= STEP_FILES || SDL_GetAtomicInt(&jobRun) == RUN_BUSY) {
        return;
    }
    Setup_Enter(setup.step - 1);
}

static float Job_Done(void) {
    int total = SDL_GetAtomicInt(&jobTotal);
    float done = (float)SDL_GetAtomicInt(&jobKb) / (float)(total > 0 ? total : 1);

    return done < 0.0f ? 0.0f : done > 1.0f ? 1.0f : done;
}

static bool Install_Finish(void) {
    char root[1100], path[1200];
    const char* args[36];
    SDL_Process* process;
    int i, n = 1;

    if (jobKind == JOB_UPDATE || jobKind == JOB_REPAIR) {
        SDL_strlcpy(root, basePath, sizeof(root));
    } else {
        SDL_snprintf(root, sizeof(root), "%s/", install.dir);
    }
    SDL_snprintf(path, sizeof(path), "%s" SETTINGS_FILE, root);
    if (!Path_IsFile(path)) {
        SDL_snprintf(path, sizeof(path), "%s" SETTINGS_OLD, root);
    }
    if (jobKind != JOB_INSTALL || !Path_IsFile(path)) {
        SDL_strlcpy(installedVersion, jobVersion, sizeof(installedVersion));
        Settings_Write(root);
    }
    SDL_snprintf(path, sizeof(path), "%s" SELF_NAME, root);
    install.done = true;
#ifdef LAUNCHER_SHOT
    SDL_Log("install: ok, version %s, launcher %d", installedVersion, (int)Path_IsFile(path));
    (void)args;
    (void)process;
    (void)i;
    (void)n;
    return false;
#else
    args[0] = Path_IsFile(path) ? path : selfPath;
    args[n++] = "--wait";
    if (startMinimized) {
        args[n++] = "--startup";
    }
    if (rendererHint >= 0) {
        args[n++] = "--renderer";
        args[n++] = rendererHint == 1 ? "vulkan" : "opengl";
    }
    for (i = 0; i < gameArgCount && i < 31; i++) {
        args[n++] = gameArgs[i];
    }
    args[n] = NULL;
    process = SDL_CreateProcess(args, false);
    if (!process) {
        install.fail = FAIL_FILE;
        return false;
    }
    SDL_DestroyProcess(process);
    return true;
#endif
}

static bool Job_Poll(void) {
    int run = SDL_GetAtomicInt(&jobRun);

    if (run != RUN_OK && run != RUN_FAIL) {
        return false;
    }
    SDL_SetAtomicInt(&jobRun, RUN_IDLE);
    if (jobKind == JOB_SCAN) {
        return false;
    }
    if (jobKind == JOB_INSTALL || jobKind == JOB_UPDATE || jobKind == JOB_REPAIR) {
        if (run == RUN_OK) {
            return Install_Finish();
        }
        install.fail = SDL_GetAtomicInt(&jobFail);
        if (install.fail == FAIL_NONE) {
            install.fail = FAIL_FILE;
        }
#ifdef LAUNCHER_SHOT
        SDL_Log("install: fail %d", install.fail);
#endif
        return false;
    }
    if (run == RUN_OK) {
        Setup_Next();
    } else {
        setup.failed = true;
    }
    return false;
}

static void Taskbar_Update(void) {
    static int shown = -1;
    static float last = -1.0f;
    int busy = SDL_GetAtomicInt(&jobRun) == RUN_BUSY && jobKind != JOB_SCAN;
    float done;

    if (busy != shown) {
        if (!busy && shown == 1 && !(SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS)) {
            SDL_FlashWindow(window, SDL_FLASH_UNTIL_FOCUSED);
        }
        SDL_SetWindowProgressState(window, busy ? SDL_PROGRESS_STATE_NORMAL : SDL_PROGRESS_STATE_NONE);
        shown = busy;
        last = -1.0f;
    }
    if (busy) {
        done = Job_Done();
        if (SDL_fabsf(done - last) >= 0.005f) {
            SDL_SetWindowProgressValue(window, done);
            last = done;
        }
    }
}

static void Install_Start(void) {
    if (SDL_GetAtomicInt(&jobRun) == RUN_BUSY || install.done) {
        return;
    }
    install.fail = FAIL_NONE;
    Job_Start(JOB_INSTALL, 0);
}

static bool Update_Busy(void) {
    return (jobKind == JOB_UPDATE || jobKind == JOB_REPAIR) && SDL_GetAtomicInt(&jobRun) == RUN_BUSY;
}

static SDL_Process* gameProcess;
static bool gameStarted;
static char joinPath[1100];
static Uint64 gameOpenAt;
static bool gameOpenSeen;
static Uint64 checkAt;
static char toldVersion[64];

#define CHECK_EVERY_MS 3600000

#ifndef _WIN32
static bool Game_LockHeld(const char* path) {
    struct stat st;
    int fd = open(path, O_RDWR | O_NOFOLLOW | O_CLOEXEC);
    bool held = false;

    if (fd < 0) {
        return false;
    }
    if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_uid == getuid()) {
        held = flock(fd, LOCK_EX | LOCK_NB) != 0;
        if (!held) {
            flock(fd, LOCK_UN);
        }
    }
    close(fd);
    return held;
}
#endif

static bool Game_Running(void) {
#ifdef _WIN32
    HANDLE lock = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\quakezero-game");
    HANDLE snap;
    PROCESSENTRY32W entry;
    DWORD mine = 0;
    bool found = false;

    if (!lock) {
        lock = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\ioquakelive-game");
    }
    if (lock) {
        CloseHandle(lock);
        return true;
    }
    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return false;
    }
    ProcessIdToSessionId(GetCurrentProcessId(), &mine);
    entry.dwSize = sizeof(entry);
    for (BOOL ok = Process32FirstW(snap, &entry); ok && !found; ok = Process32NextW(snap, &entry)) {
        DWORD theirs = 0;

        found = ((!_wcsnicmp(entry.szExeFile, L"ioquakelive", 11) && _wcsnicmp(entry.szExeFile, L"ioquakelive-launcher", 20) &&
                  _wcsnicmp(entry.szExeFile, L"ioquakelive-setup", 17)) ||
                 (!_wcsnicmp(entry.szExeFile, L"quakezero", 9) && _wcsnicmp(entry.szExeFile, L"quakezero-launcher", 18) &&
                  _wcsnicmp(entry.szExeFile, L"quakezero-setup", 15) && _wcsnicmp(entry.szExeFile, L"quakezero-move", 14))) &&
                ProcessIdToSessionId(entry.th32ProcessID, &theirs) && theirs == mine;
    }
    CloseHandle(snap);
    return found;
#else
    const char* dir = SDL_getenv("XDG_RUNTIME_DIR");
    const char* tmp = SDL_getenv("TMPDIR");
    char path[1024];
    bool held;

    if (dir && dir[0]) {
        SDL_snprintf(path, sizeof(path), "%s/quakezero-game.lock", dir);
        held = Game_LockHeld(path);
        SDL_snprintf(path, sizeof(path), "%s/ioquakelive-game.lock", dir);
        held = held || Game_LockHeld(path);
    } else {
        SDL_snprintf(path, sizeof(path), "%s/quakezero-game-%u.lock", tmp && tmp[0] ? tmp : "/tmp", (unsigned)getuid());
        held = Game_LockHeld(path) || Game_LockHeld("/tmp/quakezero-game.lock");
        SDL_snprintf(path, sizeof(path), "%s/ioquakelive-game-%u.lock", tmp && tmp[0] ? tmp : "/tmp", (unsigned)getuid());
        held = held || Game_LockHeld(path) || Game_LockHeld("/tmp/ioquakelive-game.lock");
    }
#ifdef __linux__
    if (!held) {
        char** list = SDL_GlobDirectory("/proc", "[0-9]*", 0, NULL);

        for (int i = 0; list && list[i] && !held; i++) {
            char comm[64];
            SDL_IOStream* f;
            size_t got;
            struct stat st;

            SDL_snprintf(path, sizeof(path), "/proc/%s", list[i]);
            if (stat(path, &st) != 0 || st.st_uid != getuid()) {
                continue;
            }
            SDL_snprintf(path, sizeof(path), "/proc/%s/comm", list[i]);
            f = SDL_IOFromFile(path, "rb");
            if (!f) {
                continue;
            }
            got = SDL_ReadIO(f, comm, sizeof(comm) - 1);
            SDL_CloseIO(f);
            comm[got] = '\0';
            held = (!strncmp(comm, "ioquakelive", 11) && strncmp(comm, "ioquakelive-lau", 15) && strncmp(comm, "ioquakelive-set", 15)) ||
                   (!strncmp(comm, "quakezero", 9) && strncmp(comm, "quakezero-launc", 15) && strncmp(comm, "quakezero-setup", 15));
        }
        SDL_free(list);
    }
#endif
    return held;
#endif
}

static bool Folder_Want(char* to, size_t size) {
    static const char* const old[] = {"ioquakelive", "ioquakezero"};
    char root[1100];
    char* leaf;
    size_t n, i;
    SDL_PathInfo info;

    SDL_strlcpy(root, basePath, sizeof(root));
    n = SDL_strlen(root);
    while (n > 0 && (root[n - 1] == '/' || root[n - 1] == '\\')) {
        root[--n] = '\0';
    }
    for (leaf = root + n; leaf > root && leaf[-1] != '/' && leaf[-1] != '\\'; leaf--) {
    }
    for (i = 0; i < SDL_arraysize(old) && SDL_strcasecmp(leaf, old[i]); i++) {
    }
    if (i == SDL_arraysize(old) || leaf == root || !Game_Has(basePath, GAME_NAME)) {
        return false;
    }
    SDL_snprintf(to, size, "%.*s" FOLDER_NAME, (int)(leaf - root), root);
    return !SDL_GetPathInfo(to, &info);
}

#ifdef _WIN32
static int Folder_Helper(char** argv) {
    wchar_t from[1100], to[1100], exe[1200], line[1400];
    const wchar_t* use;
    HANDLE parent = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)SDL_strtoul(argv[2], NULL, 10));
    STARTUPINFOW start;
    PROCESS_INFORMATION info;
    DWORD attributes;
    bool moved = false;
    int i;

    if (parent) {
        WaitForSingleObject(parent, 30000);
        CloseHandle(parent);
    }
    if (!MultiByteToWideChar(CP_UTF8, 0, argv[3], -1, from, 1100) || !MultiByteToWideChar(CP_UTF8, 0, argv[4], -1, to, 1100)) {
        return 1;
    }
    for (i = 0; i < 50 && !moved; i++) {
        moved = MoveFileExW(from, to, 0) != 0;
        if (!moved) {
            Sleep(200);
        }
    }
    use = moved ? to : from;
    _snwprintf(exe, 1199, L"%ls\\" SELF_WIDE, use);
    exe[1199] = L'\0';
    attributes = GetFileAttributesW(exe);
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        _snwprintf(exe, 1199, L"%ls\\" SELF_WIDE_LEGACY, use);
    }
    _snwprintf(line, 1399, L"\"%ls\" --moved%ls", exe, argv[5] && !SDL_strcmp(argv[5], "--startup") ? L" --startup" : L"");
    line[1399] = L'\0';
    SDL_zero(start);
    start.cb = sizeof(start);
    if (CreateProcessW(exe, line, NULL, NULL, FALSE, 0, NULL, use, &start, &info)) {
        CloseHandle(info.hThread);
        CloseHandle(info.hProcess);
    }
    return 0;
}
#endif

static bool Folder_Move(const char* to) {
    char from[1100];
    size_t n;

    SDL_strlcpy(from, basePath, sizeof(from));
    n = SDL_strlen(from);
    while (n > 0 && (from[n - 1] == '/' || from[n - 1] == '\\')) {
        from[--n] = '\0';
    }
#ifdef _WIN32
    {
        wchar_t temp[MAX_PATH], helper[MAX_PATH + 32], self[1024], wideFrom[1100], wideTo[1100], line[2600];
        STARTUPINFOW start;
        PROCESS_INFORMATION info;

        if (!GetTempPathW(MAX_PATH, temp) || !GetModuleFileNameW(NULL, self, 1024) ||
            !MultiByteToWideChar(CP_UTF8, 0, from, -1, wideFrom, 1100) || !MultiByteToWideChar(CP_UTF8, 0, to, -1, wideTo, 1100)) {
            return false;
        }
        _snwprintf(helper, MAX_PATH + 31, L"%lsquakezero-move.exe", temp);
        helper[MAX_PATH + 31] = L'\0';
        if (!CopyFileW(self, helper, FALSE)) {
            return false;
        }
        _snwprintf(line, 2599, L"\"%ls\" --move %lu \"%ls\" \"%ls\"%ls", helper, (unsigned long)GetCurrentProcessId(), wideFrom, wideTo,
                   startMinimized ? L" --startup" : L"");
        line[2599] = L'\0';
        SDL_zero(start);
        start.cb = sizeof(start);
        if (!CreateProcessW(helper, line, NULL, NULL, FALSE, 0, NULL, temp, &start, &info)) {
            return false;
        }
        CloseHandle(info.hThread);
        CloseHandle(info.hProcess);
        return true;
    }
#else
    {
        const char* args[4];
        char exe[1200];
        SDL_Process* process;
        int n2 = 0;

        if (!SDL_RenamePath(from, to)) {
            return false;
        }
        SDL_snprintf(exe, sizeof(exe), "%s/" SELF_NAME, to);
        if (!Path_IsFile(exe)) {
            SDL_snprintf(exe, sizeof(exe), "%s/" SELF_LEGACY, to);
        }
        args[n2++] = exe;
        args[n2++] = "--moved";
        if (startMinimized) {
            args[n2++] = "--startup";
        }
        args[n2] = NULL;
        process = SDL_CreateProcess(args, false);
        if (!process) {
            SDL_RenamePath(to, from);
            return false;
        }
        SDL_DestroyProcess(process);
        return true;
    }
#endif
}

static bool Self_Handoff(void) {
#ifdef __APPLE__
    return false;
#else
    const char* args[40];
    char exe[1200];
    const char* leaf = selfPath + SDL_strlen(selfPath);
    SDL_Process* process;
    int i, n = 0;

    while (leaf > selfPath && leaf[-1] != '/' && leaf[-1] != '\\') {
        leaf--;
    }
    SDL_snprintf(exe, sizeof(exe), "%s" SELF_NAME, basePath);
    if (SDL_strcasecmp(leaf, SELF_LEGACY) || !Path_IsFile(exe)) {
        return false;
    }
    args[n++] = exe;
    args[n++] = "--wait";
    args[n++] = "--moved";
    if (startMinimized) {
        args[n++] = "--startup";
    }
    if (rendererHint >= 0) {
        args[n++] = "--renderer";
        args[n++] = rendererHint == 1 ? "vulkan" : "opengl";
    }
    for (i = 0; i < gameArgCount && n < 39; i++) {
        args[n++] = gameArgs[i];
    }
    args[n] = NULL;
    process = SDL_CreateProcess(args, false);
    if (!process) {
        return false;
    }
    SDL_DestroyProcess(process);
    return true;
#endif
}

static bool Game_Open(void) {
    Uint64 now = SDL_GetTicks();

    if (gameProcess) {
        return true;
    }
    if (!gameOpenAt || now - gameOpenAt >= 1000) {
        gameOpenAt = now ? now : 1;
        gameOpenSeen = Game_Running();
    }
    return gameOpenSeen;
}

static bool Game_Open(void);

static bool Play_Ready(void) {
    return gameFound && !gameProcess && !Update_Busy() && SDL_GetAtomicInt(&checkState) != CHECK_RUNNING && !Game_Open();
}

static bool License_No(void) {
#ifdef LAUNCHER_SHOT
    const char* forced = SDL_getenv("LAUNCHER_LICENCIA");

    if (forced && forced[0]) {
        return forced[0] == 'n';
    }
#endif
    return gameFound && SteamF_Owns() == STEAMF_OWN_NO;
}

static bool Join_Ready(void) {
    return gameProcess ? joinPath[0] != '\0' : Game_Open() || Play_Ready();
}

static void Update_Auto(void) {
    if (!autoUpdateOn || autoTried || SDL_GetAtomicInt(&checkState) != CHECK_DONE || !updateAvailable || !packLatest.url[0] || !gameFound || install.active ||
        setup.step != STEP_NONE || install.done || SDL_GetAtomicInt(&jobRun) == RUN_BUSY || Game_Open()) {
        return;
    }
    autoTried = true;
    install.fail = FAIL_NONE;
    Job_Start(JOB_UPDATE, packLatest.size);
}

static void Update_Start(void) {
    char url[128];

    if (SDL_GetAtomicInt(&jobRun) == RUN_BUSY || install.done || Game_Open()) {
        return;
    }
    install.fail = FAIL_NONE;
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_ZIP") && SDL_getenv("LAUNCHER_ZIP")[0]) {
        Job_Start(JOB_UPDATE, 0);
        return;
    }
#endif
    if (packLatest.url[0]) {
        Job_Start(JOB_UPDATE, packLatest.size);
        return;
    }
    SDL_snprintf(url, sizeof(url), RELEASE_PAGE "%s", latestTag);
    SDL_OpenURL(url);
}

static bool Check_Again(void) {
    if (SDL_GetAtomicInt(&checkState) == CHECK_RUNNING || SDL_GetAtomicInt(&checkAlive) || SDL_GetAtomicInt(&jobRun) == RUN_BUSY ||
        install.active) {
        return false;
    }
    if (checkThread) {
        SDL_WaitThread(checkThread, NULL);
    }
    Notes_Publish();
    autoTried = false;
    updateAvailable = false;
    checkAt = SDL_GetTicks();
    SDL_SetAtomicInt(&checkState, CHECK_RUNNING);
    SDL_SetAtomicInt(&checkAlive, 1);
    checkThread = SDL_CreateThread(Check_Thread, "check", NULL);
    if (!checkThread) {
        SDL_SetAtomicInt(&checkState, CHECK_FAILED);
        SDL_SetAtomicInt(&checkAlive, 0);
    }
    return true;
}

static void Repair_Start(void) {
    if (SDL_GetAtomicInt(&jobRun) == RUN_BUSY || install.done || !gameFound || Game_Open()) {
        return;
    }
    install.fail = FAIL_NONE;
    Job_Start(JOB_REPAIR, 0);
}

static void Beta_Set(bool on) {
    if (on == betaChannel) {
        return;
    }
    betaChannel = on;
    Settings_Save();
    checkPending = !Check_Again();
}

static void Path_Reveal(const char* path) {
#ifdef __APPLE__
    static const char hex[] = "0123456789ABCDEF";
    char url[3700];
    size_t n = SDL_strlcpy(url, "file://", sizeof(url));

    for (; *path && n + 4 < sizeof(url); path++) {
        unsigned char c = (unsigned char)*path;

        if (SDL_isalnum(c) || c == '/' || c == '-' || c == '_' || c == '.' || c == '~') {
            url[n++] = (char)c;
        } else {
            url[n++] = '%';
            url[n++] = hex[c >> 4];
            url[n++] = hex[c & 15];
        }
    }
    url[n] = '\0';
    SDL_OpenURL(url);
#else
    SDL_OpenURL(path);
#endif
}

static void Folder_Game(void) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%sbaseqz", basePath);
    Path_Reveal(path);
}

static void Setup_Rerun(void) {
    if (SDL_GetAtomicInt(&jobRun) == RUN_BUSY || Update_Busy()) {
        return;
    }
    setup.picked = false;
    setup.want[KIND_CONFIG] = setup.want[KIND_HUD] = true;
    stepHeat = 1.0f;
    Setup_Enter(STEP_FILES);
    Job_Start(JOB_SCAN, 0);
}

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
                Identity_Line(text, list[i].steamId, list[i].avatar, sizeof(list[i].avatar), list[i].clan ? list[i].clanPic : NULL,
                              sizeof(list[i].clanPic));
            }
        }
    }
    free(text);
}

enum { HUB_PROFILE, HUB_MATCHES, HUB_RANKING, HUB_SERVERS, HUB_MATCH, HUB_DEMOS, HUB_CLANS, HUB_CLAN, HUB_SEARCH, HUB_COMMANDS, HUB_VIEWS };
enum { WHY_NONE, WHY_PLACEMENT, WHY_INACTIVE, WHY_BANNED };
enum { HIT_NONE, HIT_MATCH, HIT_PLAYER, HIT_SERVER, HIT_SERVER_JOIN, HIT_DEMO_PLAY, HIT_DEMO_GET, HIT_LOCAL_PLAY, HIT_CLAN, HIT_SERVER_FAV, HIT_COMMAND };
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
    Uint32 titleColor;
    int hue, sinceMonth, sinceYear;
    bool clan, registered;
    int rating[HUB_MODES], wins[HUB_MODES], losses[HUB_MODES], draws[HUB_MODES], games[HUB_MODES];
    bool rated[HUB_MODES];
} hubPlayer_t;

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
    int eloCount;
    short eloValue[HUB_ELO_MAX], eloChange[HUB_ELO_MAX];
    char eloDate[HUB_ELO_MAX][12];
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
    int rating, games, winRate, rank, lastAlive, clutches;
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
    SDL_Thread* thread;
    SDL_AtomicInt state;
    char want[128], busy[128], have[128];
    void (*load)(const char* key, void* out);
    void* next;
    void* shown;
    size_t size;
    const char* name;
} slot_t;

typedef struct {
    int kind, index;
    char id[48];
} hubHit_t;

typedef struct {
    Uint32 p1, p2, p3, p4, ink, ink2, gold;
} tone_t;

static const char* const hubModeId[HUB_MODES] = {"ca", "duel", "ctf", "ffa", "tdm", "ad", "ft", "dom"};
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
static void Url_Escape(const char* in, char* out, size_t size);
static hubClans_t hubClans, hubClansNext;
static hubClanPage_t hubClan, hubClanNext;
static hubFind_t hubFind, hubFindNext;
static slot_t slotClans = {NULL, {0}, "", "", "", Hub_LoadClans, &hubClansNext, &hubClans, sizeof(hubClans), "hubclans"};
static slot_t slotClan = {NULL, {0}, "", "", "", Hub_LoadClan, &hubClanNext, &hubClan, sizeof(hubClan), "hubclan"};
static slot_t slotFind = {NULL, {0}, "", "", "", Hub_LoadFind, &hubFindNext, &hubFind, sizeof(hubFind), "hubfind"};
static slot_t* const hubSlots[10] = {&slotPlayer, &slotStats, &slotGames, &slotMatch, &slotRank, &slotDemos, &slotProDemos, &slotClans, &slotClan, &slotFind};
static char hubClanSlug[64], findText[64], findAsk[64];
static int hubClanFrom = HUB_CLANS;
static int hubClansMode, hubClanMode;
static void Find_Poll(void);
static Uint64 findAt;
static bool findTyping;
static bool hubOpen, hubFonts;
static int hubTab, hubMode, hubSeason = HUB_SEASONS - 1, hubGamesMode, hubPage = 1, hubRankMode, hubRankPage = 1, hubSub, hubHitCount;
static int hubDemoMode, hubDemoPage = 1;
static char hubDemoWho[24];
static Uint64 localAt;
static bool hubDemoLocal = true;
static float hubHeat, hubGoal[HUB_VIEWS], hubView[HUB_VIEWS], hubMost[HUB_VIEWS], hubPull[HUB_VIEWS], hubSwap = 1.0f, hubHue;
static float hubBarTop, hubBarTrack, hubBarThumb, hubBarGrab;
static int hubBarView = -1;
static int hubShown = -1;
static Uint32 hubHueBody = COL_P1;
static Uint32 hubHueStrip = COL_P2;
static char hubWho[24], hubMatchId[48];
static hubHit_t hubHits[HUB_ROWS];
static tone_t tone;

static void Hub_Pics(void);
static void Hub_Shots(void);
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
static unsigned char* hubAlpha[FONT_COUNT - FONT_HUB_FIRST];
static int hubAlphaH[FONT_COUNT - FONT_HUB_FIRST];

static int SDLCALL Hub_FontThread(void* unused) {
    int i;

    (void)unused;
    for (i = FONT_HUB_FIRST; i < FONT_COUNT; i++) {
        fonts[i].face = fontFaces[i];
        hubAlpha[i - FONT_HUB_FIRST] =
            Font_Raster(&fonts[i], &faceInfo[fontFaces[i]], fontSizes[i] * uiScale, true, i >= FONT_HUB_SCORE ? 127 : 255, &hubAlphaH[i - FONT_HUB_FIRST]);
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

static bool Hub_FontsReady(void) {
    int i;

    if (hubFonts || hubFontsTried) {
        return hubFonts;
    }
    Hub_FontsStart();
    if (hubFontThread) {
        SDL_WaitThread(hubFontThread, NULL);
        hubFontThread = NULL;
    }
    if (SDL_GetAtomicInt(&hubFontState) != 2) {
        return false;
    }
    hubFontsTried = true;
    hubFonts = true;
    for (i = FONT_HUB_FIRST; i < FONT_COUNT; i++) {
        unsigned char* alpha = hubAlpha[i - FONT_HUB_FIRST];

        hubAlpha[i - FONT_HUB_FIRST] = NULL;
        if (!alpha || !Font_Upload(&fonts[i], alpha, hubAlphaH[i - FONT_HUB_FIRST])) {
            hubFonts = false;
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

static void Hub_LoadPlayer(const char* key, void* out) {
    hubPlayer_t* pl = out;
    char url[256], sub[2048], item[1024], value[256];
    char* text = malloc(HUB_TEXT);
    const char *p, *end;
    SDL_DateTime dt;
    bool have;
    int m;

    pl->status = PRO_FAILED;
    pl->hue = -1;
    SDL_strlcpy(pl->steamId, key, sizeof(pl->steamId));
    if (!text) {
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/player/%s", key);
    if (!Http_Get(url, text, HUB_TEXT) || !Json_Value(text, "\"steamId\"")) {
        pl->status = text[0] && SDL_strcasestr(text, "not found") ? PRO_MISSING : PRO_FAILED;
        free(text);
        return;
    }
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
    }
    p = Json_Array(text, "\"ratings\"", &end);
    while ((p = Json_Item(p, end, item, sizeof(item))) != NULL) {
        Json_Text(Json_Value(item, "\"gameType\""), value, sizeof(value));
        m = Mode_Index(value);
        if (m < 0) {
            continue;
        }
        pl->rating[m] = Json_Int(item, "\"rating\"", &have);
        pl->rated[m] = have;
        pl->games[m] = Json_Int(item, "\"games\"", NULL);
        pl->wins[m] = Json_Int(item, "\"wins\"", NULL);
        pl->losses[m] = Json_Int(item, "\"losses\"", NULL);
        pl->draws[m] = Json_Int(item, "\"draws\"", NULL);
    }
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
    m = Json_Int(text, "\"profileHueEfectivo\"", &have);
    if (!have) {
        m = Json_Int(text, "\"profileHue\"", &have);
    }
    pl->hue = have ? m : -1;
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
    int i, n = 0;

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
                if (n == HUB_ELO_MAX) {
                    SDL_memmove(st->eloValue, st->eloValue + 1, sizeof(st->eloValue) - sizeof(st->eloValue[0]));
                    SDL_memmove(st->eloChange, st->eloChange + 1, sizeof(st->eloChange) - sizeof(st->eloChange[0]));
                    SDL_memmove(st->eloDate, st->eloDate + 1, sizeof(st->eloDate) - sizeof(st->eloDate[0]));
                    n--;
                }
                st->eloValue[n] = (short)Json_Int(item, "\"eloAfter\"", NULL);
                st->eloChange[n] = (short)Json_Int(item, "\"change\"", NULL);
                Json_Text(Json_Value(item, "\"date\""), st->eloDate[n], sizeof(st->eloDate[n]));
                n++;
            }
            st->eloCount = n;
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
    int i;

    mt->status = PRO_FAILED;
    if (!text) {
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/matches/%s", key);
    if (!Http_Get(url, text, HUB_TEXT) || !Json_True(text, "\"success\"")) {
        mt->status = text[0] && SDL_strcasestr(text, "not found") ? PRO_MISSING : PRO_FAILED;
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
        int hits = 0, shots = 0, sum = 0;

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
                    shots += man->weapons[i].shots;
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
        man->aim = shots ? (int)SDL_floorf((float)hits * 100.0f / (float)shots + 0.5f) : 0;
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
        SDL_WaitThread(s->thread, NULL);
        s->thread = NULL;
        SDL_memcpy(s->shown, s->next, s->size);
        SDL_strlcpy(s->have, s->busy, sizeof(s->have));
        SDL_SetAtomicInt(&s->state, 0);
    }
    if (SDL_GetAtomicInt(&s->state) == 0 && s->want[0] && SDL_strcmp(s->want, s->have)) {
        SDL_strlcpy(s->busy, s->want, sizeof(s->busy));
        SDL_SetAtomicInt(&s->state, 1);
        s->thread = SDL_CreateThread(Slot_Thread, s->name, s);
        if (!s->thread) {
            SDL_SetAtomicInt(&s->state, 0);
            SDL_strlcpy(s->have, s->want, sizeof(s->have));
            *(int*)s->shown = PRO_FAILED;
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

static void Hub_Want(void) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubSlots); i++) {
        hubSlots[i]->want[0] = '\0';
    }
    if (!hubOpen) {
        return;
    }
    if (hubWho[0]) {
        SDL_strlcpy(slotPlayer.want, hubWho, sizeof(slotPlayer.want));
        if (hubTab == HUB_PROFILE) {
            SDL_snprintf(slotStats.want, sizeof(slotStats.want), "%s|%s|%s", hubWho, hubModeId[hubMode], hubSeasonId[hubSeason]);
            SDL_snprintf(slotProDemos.want, sizeof(slotProDemos.want), "%s|todo|1", hubWho);
        }
        if (hubTab == HUB_MATCHES && !hubMatchId[0]) {
            SDL_snprintf(slotGames.want, sizeof(slotGames.want), "%s|%s|%d", hubWho, hubGamesMode ? hubModeId[hubGamesMode - 1] : "todo", hubPage);
        }
    }
    if (hubTab == HUB_MATCHES && hubMatchId[0]) {
        SDL_strlcpy(slotMatch.want, hubMatchId, sizeof(slotMatch.want));
    }
    if (hubTab == HUB_RANKING) {
        SDL_snprintf(slotRank.want, sizeof(slotRank.want), "%s|%d", hubModeId[hubRankModes[hubRankMode]], hubRankPage);
    }
    if (hubTab == HUB_DEMOS) {
        SDL_snprintf(slotDemos.want, sizeof(slotDemos.want), "%s%s|%s|%d",
                     hubDemoWho[0] && Club_On() && !SDL_strcmp(hubDemoWho, meProfile.steamId) ? "+" : "",
                     hubDemoWho[0] ? hubDemoWho : "todo", hubDemoMode ? hubModeId[hubDemoModes[hubDemoMode - 1]] : "todo", hubDemoPage);
    }
    if (!Club_On()) {
        return;
    }
    if (hubTab == HUB_CLANS || hubTab == HUB_SEARCH) {
        SDL_strlcpy(slotClans.want, hubTab == HUB_CLANS ? hubModeId[hubRankModes[hubClansMode]] : "ca", sizeof(slotClans.want));
    }
    if (hubTab == HUB_CLANS && hubClanSlug[0]) {
        SDL_snprintf(slotClan.want, sizeof(slotClan.want), "%s|%s", hubClanSlug, hubModeId[hubClanModes[hubClanMode]]);
    }
    if (hubTab == HUB_SEARCH) {
        if (SDL_utf8strlen(findText) < FIND_MIN) {
            findAsk[0] = '\0';
        } else if (SDL_GetTicks() - findAt >= FIND_WAIT_MS) {
            SDL_strlcpy(findAsk, findText, sizeof(findAsk));
        }
        SDL_strlcpy(slotFind.want, findAsk, sizeof(slotFind.want));
    }
}

static void Hub_Poll(void) {
    int i;

    Hub_Want();
    for (i = 0; i < (int)SDL_arraysize(hubSlots); i++) {
        Slot_Poll(hubSlots[i]);
    }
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
    optsOpen = false;
    langOpen = false;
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

static int SDLCALL Live_ForeignThread(void* unused) {
    int n = Live_Query(liveNextAddr, liveNext, LIVE_MAX);

    (void)unused;
    if (n < 0) {
        SDL_SetAtomicInt(&liveState, 3);
        Wake();
        return 0;
    }
    liveNextGame[0] = '\0';
    liveNextScore[0] = liveNextScore[1] = -1;
    Live_Sort(liveNext, n);
    liveNextCount = n;
    SDL_SetAtomicInt(&liveState, 2);
    Wake();
    return 0;
}

static void Live_Fetch(void) {
    if (SDL_GetAtomicInt(&liveState) != 0) {
        return;
    }
    if (liveThread) {
        SDL_WaitThread(liveThread, NULL);
        liveThread = NULL;
    }
    SDL_strlcpy(liveNextAddr, boxServer.addr, sizeof(liveNextAddr));
    liveNextForeign = boxForeign;
#ifdef _WIN32
    if (liveNextForeign) {
        Ping_Sockets();
    }
#endif
    SDL_SetAtomicInt(&liveState, 1);
    liveWhen = SDL_GetTicks();
    liveThread = SDL_CreateThread(liveNextForeign ? Live_ForeignThread : Live_Thread, "live", NULL);
    if (!liveThread) {
        SDL_SetAtomicInt(&liveState, 3);
    }
}

static void Live_Poll(void) {
    int state = SDL_GetAtomicInt(&liveState);
    bool same = !SDL_strcmp(liveNextAddr, boxServer.addr);

    if (state == 2 || state == 3) {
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
    if (boxOpen && SDL_GetAtomicInt(&liveState) == 0 && (liveAgain || SDL_GetTicks() - liveWhen > 5000)) {
        liveAgain = false;
        Live_Fetch();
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

static bool Shot_Bytes(const char* map, const unsigned char* data, size_t size, int denom) {
    shotNew_t* n = &shotsNew[shotsNewCount];
    unsigned char* rgb;
    int w = 0, h = 0, i;

    if (shotsNewCount >= SHOT_MAX) {
        return false;
    }
    rgb = Launcher_DecodeJpeg(data, (unsigned long)size, &w, &h, denom);
    if (!rgb || w < 2 || h < 2) {
        free(rgb);
        return false;
    }
    n->w = w;
    n->h = h;
    n->rgba = malloc((size_t)w * (size_t)h * 4);
    for (i = 0; n->rgba && i < w * h; i++) {
        n->rgba[i * 4 + 0] = rgb[i * 3 + 0];
        n->rgba[i * 4 + 1] = rgb[i * 3 + 1];
        n->rgba[i * 4 + 2] = rgb[i * 3 + 2];
        n->rgba[i * 4 + 3] = 255;
    }
    if (n->rgba) {
        SDL_strlcpy(n->map, map, sizeof(n->map));
        shotsNewCount++;
    }
    free(rgb);
    return n->rgba != NULL;
}

static bool Shot_Decode(const char* pak, const char* map, const char* file, int denom) {
    unsigned char* data;
    size_t size = 0;
    bool ok;

    data = Pak_Read(pak, file, &size);
    if (!data) {
        return false;
    }
    ok = Shot_Bytes(map, data, size, denom);
    free(data);
    return ok;
}

static bool Shot_Web(const char* map, const char* file) {
    static const int widths[] = {640, 750, 828, 1080, 1200, 1920};
    char url[256], lower[64];
    bytes_t bytes;
    bool ok = false;
    int i, w = widths[0];

    for (i = 0; file[i] && i < (int)sizeof(lower) - 1; i++) {
        lower[i] = (char)SDL_tolower((unsigned char)file[i]);
    }
    lower[i] = '\0';
    for (i = 0; i < (int)SDL_arraysize(widths); i++) {
        w = widths[i];
        if ((float)w >= BOX_W * uiScale) {
            break;
        }
    }
    SDL_snprintf(url, sizeof(url), CLAN_IMAGE "%%2Flevelshots%%2F%s.jpg&w=%d&q=75", lower, w);
    bytes.out = malloc(PIC_BYTES);
    bytes.size = PIC_BYTES;
    bytes.total = 0;
    if (bytes.out && Http_Fetch(url, 5000, Bytes_Sink, &bytes) && bytes.total > 8) {
        ok = Shot_Bytes(map, bytes.out, bytes.total, 1);
    }
    free(bytes.out);
    return ok;
}

static int SDLCALL Shots_Thread(void* unused) {
    char pak[1100], file[64];
    int i;

    (void)unused;
    SDL_snprintf(pak, sizeof(pak), "%s" PAK_GAME, basePath);
    for (i = 0; i < shotsJobCount; i++) {
        if (shotsJob[i][0] == '*') {
            if (!Shot_Web(shotsJob[i], "default")) {
                Shot_Decode(pak, shotsJob[i], "levelshots/preview/default.jpg", 1);
            }
        } else {
            SDL_snprintf(file, sizeof(file), "levelshots/%s.jpg", shotsJob[i]);
            if (!Shot_Decode(pak, shotsJob[i], file, 4)) {
                Shot_Web(shotsJob[i], shotsJob[i]);
            }
        }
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

static void Shots_Poll(void) {
    int state = SDL_GetAtomicInt(&shotsState), i;

    if (state == 1) {
        return;
    }
    if (state == 2) {
        for (i = 0; i < 2 && shotsNewNext < shotsNewCount; i++) {
            shotNew_t* n = &shotsNew[shotsNewNext++];

            if (shotCount < SHOT_MAX) {
                shot_t* s = &shots[shotCount];
                size_t bytes = (size_t)n->w * (size_t)n->h * 4;
                unsigned char* copy = malloc(bytes);

                SDL_zerop(s);
                if (copy) {
                    SDL_memcpy(copy, n->rgba, bytes);
                    Image_Make(&s->mini, copy, n->w, n->h, THUMB_W);
                    free(copy);
                }
                Image_Make(&s->img, n->rgba, n->w, n->h, BOX_W);
                if (s->img.tex) {
                    SDL_strlcpy(s->map, n->map, sizeof(s->map));
                    shotCount++;
                }
            }
            free(n->rgba);
            n->rgba = NULL;
        }
        if (shotsNewNext < shotsNewCount) {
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
    bool have, shots;
    int i;

    pr->status = PRO_FAILED;
    pr->kind = PRO_NONE;
    if (!text) {
        return;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/players/%s/hover-info", pr->steamId);
    if (!Http_Get(url, text, PRO_TEXT)) {
        free(text);
        return;
    }
    if (!Json_Value(text, "\"username\"")) {
        pr->status = SDL_strcasestr(text, "not found") ? PRO_MISSING : PRO_FAILED;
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
            shots = Json_Number(p, "\"totalShots\"", &have) > 0.0f && have;
            pr->lg = Json_Number(p, "\"accuracy\"", &have);
            pr->haveLg = shots && have;
        }
        p = SDL_strstr(text, "\"RG\":{");
        if (p) {
            shots = Json_Number(p, "\"totalShots\"", &have) > 0.0f && have;
            pr->rg = Json_Number(p, "\"accuracy\"", &have);
            pr->haveRg = shots && have;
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

static bool Me_Linked(const char* id) {
    char url[128];
    char* text = malloc(HUB_TEXT);
    bool linked;

    if (!text) {
        return false;
    }
    SDL_snprintf(url, sizeof(url), SITE "/api/player/%s", id);
    linked = Http_Get(url, text, HUB_TEXT) && SDL_strstr(text, "\"isRegistered\":true");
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
            meNext.linked = Me_Linked(meNext.steamId);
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
        meProfile = meNext;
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
    static const char* const codes[LANG_COUNT] = {"cl", "us", "br", "ru", "de", "cn", "jp"};
    int i;

    for (i = 0; i < LANG_COUNT; i++) {
        picNew_t n;

        SDL_zero(n);
        Flag_Copy(codes[i], &n);
        if (n.data) {
            Image_FromPng(&langFlags[i], n.data, (unsigned int)n.size, FLAG_SIDE);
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
    n->data = NULL;
    n->size = 0;
    if (key[0] == 'f') {
        Flag_Copy(key + 2, n);
        return;
    }
    if ((key[0] == 'c' || key[0] == 'B' || key[0] == 'R') && SDL_strncmp(key + 2, "https://", 8)) {
        Url_Escape(key + 2, escaped, sizeof(escaped));
        SDL_snprintf(url, sizeof(url), CLAN_IMAGE "%s&w=%d&q=75", escaped, key[0] == 'c' ? 64 : key[0] == 'R' ? 640 : HUB_CW * uiScale > 1200.0f ? 1920 : 1200);
    } else if (key[2] == '/') {
        SDL_snprintf(url, sizeof(url), SITE "%s", key + 2);
    } else {
        SDL_strlcpy(url, key + 2, sizeof(url));
    }
    bytes.out = malloc(PIC_BYTES);
    bytes.size = PIC_BYTES;
    bytes.total = 0;
    if (bytes.out && Http_Fetch(url, 5000, Bytes_Sink, &bytes) && bytes.total > 8) {
        n->data = bytes.out;
        n->size = bytes.total;
    } else {
        free(bytes.out);
    }
}

static int SDLCALL Pic_Worker(void* data) {
    int i;

    for (i = (int)(intptr_t)data; i < picsJobCount; i += PIC_WORKERS) {
        Pic_Fetch(i);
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

static void Pic_Decode(pic_t* pic, const unsigned char* data, size_t size, float target) {
    if (size > 8 && data[0] == 0x89 && data[1] == 'P' && data[2] == 'N' && data[3] == 'G') {
        Image_FromPng(&pic->img, data, (unsigned int)size, target);
    } else if (size > 3 && data[0] == 0xFF && data[1] == 0xD8) {
        int w = 0, h = 0, i;
        unsigned char* rgb = Launcher_DecodeJpeg(data, (unsigned long)size, &w, &h, 1);
        unsigned char* rgba = rgb && w > 0 && h > 0 ? malloc((size_t)w * (size_t)h * 4) : NULL;

        for (i = 0; rgba && i < w * h; i++) {
            rgba[i * 4 + 0] = rgb[i * 3 + 0];
            rgba[i * 4 + 1] = rgb[i * 3 + 1];
            rgba[i * 4 + 2] = rgb[i * 3 + 2];
            rgba[i * 4 + 3] = 255;
        }
        if (rgba) {
            Image_Make(&pic->img, rgba, w, h, target);
            free(rgba);
        }
        free(rgb);
    }
}

static void Pics_Poll(void) {
    int state = SDL_GetAtomicInt(&picsState), i;

    if (state == 1) {
        return;
    }
    if (state == 2) {
        for (i = 0; i < picsJobCount; i++) {
            picNew_t* n = &picsNew[i];
            pic_t* pic = Pic_Find(n->key);

            if (pic) {
                if (n->data) {
                    Pic_Decode(pic, n->data, n->size,
                               n->key[0] == 'f'   ? FLAG_SIDE
                               : n->key[0] == 'A' ? 104.0f
                               : n->key[0] == 'B' ? HUB_CW
                               : n->key[0] == 'R' ? 560.0f
                               : n->key[0] == 'i' ? 56.0f
                               : n->key[0] == 'c' ? 44.0f
                               : n->key[0] == 'z' ? 16.0f
                                                  : 28.0f);
                }
                if (pic->img.tex || n->data || ++pic->tries >= 3) {
                    pic->done = true;
                } else {
                    pic->again = SDL_GetTicks() + 3000;
                }
            }
            free(n->data);
            n->data = NULL;
        }
        picsJobCount = 0;
        SDL_SetAtomicInt(&picsState, 0);
    }
    picsJobCount = 0;
    for (i = 0; boxOpen && liveLoaded && i < liveCount; i++) {
        const player_t* pl = &livePlayers[i];

        Pic_Want("a:", pl->avatar);
        Pic_Want("f:", pl->country);
        Pic_Want("c:", pl->clan ? (pl->clanPic[0] ? pl->clanPic : CLAN_DEFAULT) : "");
    }
    if (Club_On()) {
        Pic_Want("a:", meProfile.avatar);
    }
    Hub_Pics();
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

static void Servers_Poll(void) {
    int state = SDL_GetAtomicInt(&serversState), i;

    if (state == 2) {
        SDL_memcpy(servers, serversNext, sizeof(servers));
        serverCount = serversNextCount;
        serversLoaded = true;
        serversFailed = false;
        Fr_Enrich();
        for (i = 0; i < serverCount; i++) {
            if (boxOpen && !SDL_strcmp(servers[i].addr, boxServer.addr)) {
                boxServer = servers[i];
            }
        }
        SDL_SetAtomicInt(&serversState, 0);
    } else if (state == 3) {
        serversFailed = true;
        SDL_SetAtomicInt(&serversState, 0);
    }
    if (gameFound && !install.active && state != 1 && SDL_GetTicks() - serversWhen > (hubOpen && hubTab == HUB_SERVERS ? 20000u : 60000u)) {
        Servers_Fetch();
    }
    Profile_Poll();
    Hub_Poll();
    Find_Poll();
    Live_Poll();
    Shots_Poll();
    Pics_Poll();
}

static void Install_Pick(void) {
    char path[1200];
    const char* leaf;
    size_t n;

    SDL_strlcpy(install.dir, pickPath, sizeof(install.dir) - 16);
    for (n = 0; install.dir[n]; n++) {
        if (install.dir[n] == '\\') {
            install.dir[n] = '/';
        }
    }
    while (n > 0 && install.dir[n - 1] == '/') {
        install.dir[--n] = '\0';
    }
    leaf = strrchr(install.dir, '/');
    leaf = leaf ? leaf + 1 : install.dir;
    SDL_snprintf(path, sizeof(path), "%s/", install.dir);
    if (SDL_strcasecmp(leaf, FOLDER_NAME) && !Game_Has(path, GAME_NAME) && !Game_Has(path, GAME_LEGACY)) {
        SDL_strlcat(install.dir, "/" FOLDER_NAME, sizeof(install.dir));
    }
    Install_Refresh();
}

static void Install_Legacy(void) {
    static const char* const old[] = {"ioquakezero/", "ioquakelive/"};
    char path[1200];
    SDL_PathInfo info;
    size_t n = SDL_strlen(install.dir) - SDL_strlen(FOLDER_NAME), i;

    if (Game_Has(basePath, GAME_LEGACY)) {
        SDL_strlcpy(install.dir, basePath, sizeof(install.dir));
    } else {
        if (SDL_GetPathInfo(install.dir, &info)) {
            return;
        }
        for (i = 0; i < SDL_arraysize(old); i++) {
            SDL_snprintf(path, sizeof(path), "%.*s%s", (int)n, install.dir, old[i]);
            if (Game_Has(path, GAME_LEGACY)) {
                SDL_strlcpy(install.dir, path, sizeof(install.dir));
                break;
            }
        }
    }
    for (n = 0; install.dir[n]; n++) {
        if (install.dir[n] == '\\') {
            install.dir[n] = '/';
        }
    }
    while (n > 0 && install.dir[n - 1] == '/') {
        install.dir[--n] = '\0';
    }
}

static void Install_Init(void) {
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
#ifdef LAUNCHER_SHOT
    const char* option;
#endif
#ifdef _WIN32
    char drive = 'C';
#endif

    install.active = true;
    SDL_snprintf(install.zip, sizeof(install.zip), "%s" PACKAGE, basePath);
#ifdef _WIN32
    if (QL_Find() && setup.pak[1] == ':') {
        drive = setup.pak[0];
    } else if (home && home[1] == ':') {
        drive = home[0];
    }
    SDL_snprintf(install.dir, sizeof(install.dir), "%c:/Games/" FOLDER_NAME, drive);
#else
    SDL_snprintf(install.dir, sizeof(install.dir), "%sGames/" FOLDER_NAME, home ? home : "");
#endif
    Install_Legacy();
#ifdef LAUNCHER_SHOT
    option = SDL_getenv("LAUNCHER_ZIP");
    if (option && option[0]) {
        SDL_strlcpy(install.zip, option, sizeof(install.zip));
    }
    option = SDL_getenv("LAUNCHER_DIR");
    if (option && option[0]) {
        SDL_strlcpy(install.dir, option, sizeof(install.dir));
    }
#endif
    install.local = Path_IsFile(install.zip);
    Zip_Note(install.zip, install.have, sizeof(install.have));
    Install_Refresh();
}

static void SDLCALL Pick_Done(void* userdata, const char* const* files, int filter) {
    (void)userdata;
    (void)filter;
    if (files && files[0] && !SDL_GetAtomicInt(&pickState)) {
        SDL_strlcpy(pickPath, files[0], sizeof(pickPath));
        SDL_SetAtomicInt(&pickState, 1);
        Wake();
    }
}

static void Pick_Open(void) {
    static const SDL_DialogFileFilter filters[] = {{"Quake Live pak00.pk3", "pk3"}};

    SDL_ShowOpenFileDialog(Pick_Done, NULL, window, filters, 1, NULL, false);
}

static void Folder_Open(void) {
    SDL_ShowOpenFolderDialog(Pick_Done, NULL, window, NULL, false);
}

static void Pick_Poll(void) {
    char* cut;

    if (!SDL_GetAtomicInt(&pickState)) {
        return;
    }
    if (install.active) {
        if (SDL_GetAtomicInt(&jobRun) != RUN_BUSY && !install.done) {
            Install_Pick();
        }
    } else if (setup.step == STEP_FILES && SDL_GetAtomicInt(&jobRun) != RUN_BUSY) {
        setup.failed = false;
        setup.wrongFile = !Pak_Valid(pickPath);
        if (!setup.wrongFile) {
            setup.picked = true;
            setup.found = true;
            SDL_strlcpy(setup.pak, pickPath, sizeof(setup.pak));
            for (cut = setup.pak; *cut; cut++) {
                if (*cut == '\\') {
                    *cut = '/';
                }
            }
            SDL_strlcpy(setup.ql, setup.pak, sizeof(setup.ql));
            cut = strrchr(setup.ql, '/');
            if (cut) {
                *cut = '\0';
            }
            cut = strrchr(setup.ql, '/');
            if (cut && !SDL_strcasecmp(cut + 1, "baseq3")) {
                *cut = '\0';
            } else {
                setup.ql[0] = '\0';
            }
            Job_Start(JOB_SCAN, 0);
        }
    }
    SDL_SetAtomicInt(&pickState, 0);
}

static bool Setup_Wants(int kind) {
    return setup.want[kind] && setup.count[kind] > 0;
}

static void Setup_Primary(void) {
    if (SDL_GetAtomicInt(&jobRun) == RUN_BUSY) {
        return;
    }
    setup.failed = false;
    switch (setup.step) {
        case STEP_FILES:
            if (setup.found) {
                Job_Start(JOB_FILES, PAK_GAME_SIZE);
            } else {
                Pick_Open();
            }
            break;
        case STEP_SETTINGS:
            if (Setup_Wants(KIND_CONFIG) || Setup_Wants(KIND_HUD)) {
                Job_Start(JOB_SETTINGS, (Setup_Wants(KIND_CONFIG) ? setup.bytes[KIND_CONFIG] : 0) +
                                            (Setup_Wants(KIND_HUD) ? setup.bytes[KIND_HUD] : 0));
            } else {
                Setup_Next();
            }
            break;
        case STEP_DEMOS:
            if (setup.share) {
                Job_Start(JOB_DEMOS, 0);
            } else if (setup.count[KIND_DEMOS]) {
                Job_Start(JOB_DEMOS, setup.bytes[KIND_DEMOS]);
            } else {
                Setup_Next();
            }
            break;
        case STEP_PREFS:
            if (prefShortcut) {
                Shortcut_Make(selfPath, basePath, Desktop_Folder());
            }
            Autostart_Set(prefStartup);
            Demos_Set(prefDemos);
            Beta_Set(prefBeta);
            Setup_Next();
            break;
        default:
            break;
    }
}

static void Setup_Alt(void) {
    if (SDL_GetAtomicInt(&jobRun) == RUN_BUSY) {
        return;
    }
    setup.failed = false;
    setup.wrongFile = false;
    if (setup.step != STEP_FILES) {
        Setup_Next();
    } else if (setup.found) {
        Pick_Open();
    } else {
        setup.picked = false;
        Job_Start(JOB_SCAN, 0);
    }
}

static SDL_Tray* tray;
static SDL_TrayEntry* trayOpen;
static SDL_TrayEntry* trayQuit;
static int trayAction;

static void SDLCALL Tray_Clicked(void* userdata, SDL_TrayEntry* entry) {
    SDL_Event wake;

    (void)entry;
    trayAction = (int)(intptr_t)userdata;
    SDL_zero(wake);
    wake.type = SDL_EVENT_USER;
    SDL_PushEvent(&wake);
}

static void Tray_Create(void) {
    SDL_TrayMenu* menu;
    SDL_Surface* icon = NULL;

#ifdef _WIN32
    SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON_SMALL, "1");
#else
    SDL_IOStream* io = SDL_IOFromConstMem(launcherLogo, launcherLogoSize);

    icon = io ? SDL_LoadPNG_IO(io, true) : NULL;
#endif
    tray = SDL_CreateTray(icon, "Quake Zero");
    if (icon) {
        SDL_DestroySurface(icon);
    }
    if (!tray) {
        return;
    }
    menu = SDL_CreateTrayMenu(tray);
    if (!menu) {
        SDL_DestroyTray(tray);
        tray = NULL;
        return;
    }
    trayOpen = SDL_InsertTrayEntryAt(menu, -1, T(TXT_TRAY_OPEN), SDL_TRAYENTRY_BUTTON);
    trayQuit = SDL_InsertTrayEntryAt(menu, -1, T(TXT_TRAY_QUIT), SDL_TRAYENTRY_BUTTON);
    if (trayOpen) {
        SDL_SetTrayEntryCallback(trayOpen, Tray_Clicked, (void*)(intptr_t)1);
    }
    if (trayQuit) {
        SDL_SetTrayEntryCallback(trayQuit, Tray_Clicked, (void*)(intptr_t)2);
    }
}

static void Tray_Labels(void) {
    if (trayOpen) {
        SDL_SetTrayEntryLabel(trayOpen, T(TXT_TRAY_OPEN));
    }
    if (trayQuit) {
        SDL_SetTrayEntryLabel(trayQuit, T(TXT_TRAY_QUIT));
    }
}

static void Tray_Game(void) {
    if (trayQuit) {
        SDL_SetTrayEntryEnabled(trayQuit, !gameProcess);
    }
}

static void Window_ToTray(void) {
    if (tray && (!gameProcess || trayOnGame)) {
        SDL_HideWindow(window);
    } else {
        SDL_MinimizeWindow(window);
    }
}

static void Window_ForGame(void) {
    if (tray && trayOnGame) {
        SDL_HideWindow(window);
    } else {
        SDL_MinimizeWindow(window);
    }
}

static void Window_FromTray(void) {
    SDL_ShowWindow(window);
    SDL_RestoreWindow(window);
    SDL_RaiseWindow(window);
}

static bool Quit_Ok(void) {
    if (gameProcess) {
        Window_ToTray();
        return false;
    }
    return true;
}

static bool Vulkan_Swapchain(PFN_vkEnumerateDeviceExtensionProperties extensions, VkPhysicalDevice device) {
    VkExtensionProperties* list;
    uint32_t count = 0, i;
    bool found = false;

    if (extensions(device, NULL, &count, NULL) != VK_SUCCESS || !count) {
        return false;
    }
    list = SDL_malloc(count * sizeof(*list));
    if (list && extensions(device, NULL, &count, list) >= VK_SUCCESS) {
        for (i = 0; i < count && !found; i++) {
            found = !SDL_strcmp(list[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        }
    }
    SDL_free(list);
    return found;
}

static bool Vulkan_Device(PFN_vkGetInstanceProcAddr proc, VkInstance instance) {
    PFN_vkEnumeratePhysicalDevices devices = (PFN_vkEnumeratePhysicalDevices)proc(instance, "vkEnumeratePhysicalDevices");
    PFN_vkGetPhysicalDeviceProperties properties = (PFN_vkGetPhysicalDeviceProperties)proc(instance, "vkGetPhysicalDeviceProperties");
    PFN_vkGetPhysicalDeviceQueueFamilyProperties families =
        (PFN_vkGetPhysicalDeviceQueueFamilyProperties)proc(instance, "vkGetPhysicalDeviceQueueFamilyProperties");
    PFN_vkEnumerateDeviceExtensionProperties extensions =
        (PFN_vkEnumerateDeviceExtensionProperties)proc(instance, "vkEnumerateDeviceExtensionProperties");
    VkPhysicalDevice list[16];
    uint32_t count = SDL_arraysize(list), i, j;

    if (!devices || !properties || !families || !extensions || devices(instance, &count, list) < VK_SUCCESS) {
        return false;
    }
    for (i = 0; i < count; i++) {
        VkPhysicalDeviceProperties props;
        VkQueueFamilyProperties queues[32];
        uint32_t queueCount = SDL_arraysize(queues);

        properties(list[i], &props);
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
            continue;
        }
        families(list[i], &queueCount, queues);
        for (j = 0; j < queueCount; j++) {
            if ((queues[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) && Vulkan_Swapchain(extensions, list[i])) {
                return true;
            }
        }
    }
    return false;
}

static bool Vulkan_Usable(bool keep) {
    static const char* const names[] = {"vulkan-1.dll", "libvulkan.so.1", "libvulkan.so"};
    VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
    VkInstanceCreateInfo info = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    SDL_SharedObject* lib = NULL;
    PFN_vkGetInstanceProcAddr proc = NULL;
    PFN_vkCreateInstance create = NULL;
    VkInstance instance;
    bool usable = false;
    int i;

    for (i = 0; i < (int)SDL_arraysize(names) && !lib; i++) {
        lib = SDL_LoadObject(names[i]);
    }
    if (lib) {
        proc = (PFN_vkGetInstanceProcAddr)SDL_LoadFunction(lib, "vkGetInstanceProcAddr");
    }
    if (proc) {
        create = (PFN_vkCreateInstance)proc(VK_NULL_HANDLE, "vkCreateInstance");
    }
    app.apiVersion = VK_API_VERSION_1_0;
    info.pApplicationInfo = &app;
    if (create && create(&info, NULL, &instance) == VK_SUCCESS) {
        PFN_vkDestroyInstance destroy = (PFN_vkDestroyInstance)proc(instance, "vkDestroyInstance");

        usable = Vulkan_Device(proc, instance);
        if (keep) {
            return usable;
        }
        if (destroy) {
            destroy(instance, NULL);
        }
    }
    if (lib && !keep) {
        SDL_UnloadObject(lib);
    }
    return usable;
}

static int Vulkan_Check(void) {
    int code = Vulkan_Usable(true) ? 0 : 1;

#ifdef _WIN32
    TerminateProcess(GetCurrentProcess(), (UINT)code);
#endif
    _exit(code);
}

static int SDLCALL Vulkan_Thread(void* unused) {
    const char* args[] = {selfPath, VULKAN_CHECK, NULL};
    SDL_Process* process = SDL_CreateProcess(args, false);
    Uint64 until = SDL_GetTicks() + 15000;
    bool done = false;
    int code = 1;

    (void)unused;
    if (!process) {
        SDL_SetAtomicInt(&vulkanState, Vulkan_Usable(false) ? VULKAN_USABLE : VULKAN_MISSING);
        return 0;
    }
    while (!(done = SDL_WaitProcess(process, false, &code)) && SDL_GetTicks() < until) {
        SDL_Delay(50);
    }
    if (!done) {
        SDL_KillProcess(process, true);
        SDL_WaitProcess(process, true, NULL);
    }
    SDL_DestroyProcess(process);
    SDL_SetAtomicInt(&vulkanState, done && code == 0 ? VULKAN_USABLE : VULKAN_MISSING);
    return 0;
}

static void Game_ForgetTarget(void) {
    int i, n = 0;

    for (i = 0; i < gameArgCount; i++) {
        if ((!SDL_strcasecmp(gameArgs[i], "+connect") || !SDL_strcasecmp(gameArgs[i], "+demo") ||
             !SDL_strcasecmp(gameArgs[i], "+password")) &&
            i + 1 < gameArgCount) {
            i++;
            continue;
        }
        if (!SDL_strncasecmp(gameArgs[i], "quakelive:", 10)) {
            continue;
        }
        gameArgs[n++] = gameArgs[i];
    }
    gameArgCount = n;
}

static bool Renderer_Vulkan(void) {
    if (rendererHint >= 0) {
        return rendererHint == 1;
    }
    if (SDL_GetAtomicInt(&vulkanState) == VULKAN_MISSING) {
        return false;
    }
    return rendererPref != 0;
}

static bool Renderer_Shown(void) {
    return gameFound && vulkanFound && !install.active && setup.step == STEP_NONE;
}

#ifdef _WIN32
#define QL_NAME "quakelive_steam.exe"

static void QL_NameAt(const char* game, char* out, size_t size) {
    const char* cut = SDL_strrchr(game, '/');
    const char* back = SDL_strrchr(game, '\\');
    size_t dir;

    if (!cut || (back && back > cut)) {
        cut = back;
    }
    dir = cut ? (size_t)(cut - game) + 1 : 0;
    SDL_snprintf(out, size, "%.*s" QL_NAME, (int)dir, game);
}

static void QL_NameRemove(void) {
    char game[1024], path[1024];

    Game_At(basePath, GAME_NAME, game, sizeof(game));
    QL_NameAt(game, path, sizeof(path));
    SDL_RemovePath(path);
}

static bool QL_NamePrepare(char* path, size_t size) {
    char copy[1024];

    QL_NameAt(path, copy, sizeof(copy));
    if (!SDL_CopyFile(path, copy)) {
        SDL_Log("quakelive_name: no se pudo copiar: %s", SDL_GetError());
        return false;
    }
    SDL_strlcpy(path, copy, size);
    return true;
}
#endif

static bool Game_Start(void) {
    char path[1024];
    const char* args[36];
    SDL_Process* process;
    bool vulkan = Renderer_Vulkan();
    int i;

    if (License_No()) {
        Toast(T(TXT_TOAST_LICENSE));
        return false;
    }
    Game_At(basePath, (vulkan && vulkanFound) ? VULKAN_NAME : GAME_NAME, path, sizeof(path));
    SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), "QUAKEZERO_VULKAN");
#ifdef _WIN32
    if (qlNameOn && QL_NamePrepare(path, sizeof(path)) && vulkan && vulkanFound) {
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "QUAKEZERO_VULKAN", "1", true);
    }
#endif
    File_Exec(path);
    args[0] = path;
    for (i = 0; i < gameArgCount && i < 32; i++) {
        args[i + 1] = gameArgs[i];
    }
    if (connectTo[0] && Fr_Addr(connectTo)) {
        args[++i] = "+connect";
        args[++i] = connectTo;
    } else if (demoTo[0]) {
        args[++i] = "+demo";
        args[++i] = demoTo;
    }
    args[i + 1] = NULL;
    SDL_snprintf(joinPath, sizeof(joinPath), "%squakezero-join.txt", basePath);
    SDL_RemovePath(joinPath);
    SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "QUAKEZERO_JOIN", joinPath, true);
    SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "QUAKEZERO_LAUNCHER", "stay", true);
    process = SDL_CreateProcess(args, false);
    if (!process) {
        return false;
    }
    gameProcess = process;
    gameStarted = true;
    Crash_Clear();
    Game_ForgetTarget();
    Tray_Game();
    Window_ForGame();
    return true;
}

#ifdef _WIN32
static BOOL CALLBACK Game_FrontEach(HWND w, LPARAM pid) {
    DWORD owner = 0;

    GetWindowThreadProcessId(w, &owner);
    if (owner != (DWORD)pid || !IsWindowVisible(w) || GetWindow(w, GW_OWNER)) {
        return TRUE;
    }
    if (IsIconic(w)) {
        ShowWindow(w, SW_RESTORE);
    }
    SetForegroundWindow(w);
    return FALSE;
}
#endif

static void Join_Send(const char* addr) {
    char tmp[1110], path[1100];

    if (!addr[0] || (gameProcess ? !joinPath[0] : !Game_Open())) {
        return;
    }
    SDL_snprintf(path, sizeof(path), "%squakezero-join.txt", basePath);
    SDL_snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    if (!SDL_SaveFile(tmp, addr, SDL_strlen(addr)) || !SDL_RenamePath(tmp, path)) {
        SDL_RemovePath(tmp);
        return;
    }
#ifdef _WIN32
    if (gameProcess) {
        EnumWindows(Game_FrontEach, (LPARAM)SDL_GetNumberProperty(SDL_GetProcessProperties(gameProcess), SDL_PROP_PROCESS_PID_NUMBER, 0));
    }
#endif
    Window_ForGame();
}

static bool Game_Stay(void) {
    bool stay = gameStarted;

    gameStarted = false;
    return stay;
}

static void Crash_Check(void) {
    char path[1200];
    SDL_PathInfo info;
    Sint64 at;

    crashAt = 0;
    if (!gameFound) {
        return;
    }
    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/crash.txt", basePath);
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) {
        return;
    }
    at = (Sint64)SDL_NS_TO_SECONDS(info.modify_time);
    if (at > crashSeen) {
        crashAt = at;
    }
}

static void Crash_Clear(void) {
    if (crashAt) {
        crashSeen = crashAt;
        crashAt = 0;
        Settings_Save();
    }
}

static size_t Crash_Hide(const char* text, size_t size, char* out) {
    size_t from = 0, to = 0;

    while (from < size) {
        size_t end = from, i;
        bool secret = false;

        while (end < size && text[end] != '\n') {
            end++;
        }
        for (i = from; i + 8 <= end && !secret; i++) {
            secret = !SDL_strncasecmp(text + i, "password", 8);
        }
        if (secret) {
            static const char hidden[] = "(line hidden)";

            SDL_memcpy(out + to, hidden, sizeof(hidden) - 1);
            to += sizeof(hidden) - 1;
        } else {
            SDL_memcpy(out + to, text + from, end - from);
            to += end - from;
        }
        if (end < size) {
            out[to++] = '\n';
        }
        from = end + 1;
    }
    return to;
}

static void Game_Poll(void) {
    int code;

    if (gameProcess && SDL_WaitProcess(gameProcess, false, &code)) {
        SDL_DestroyProcess(gameProcess);
        gameProcess = NULL;
        gameOpenAt = 0;
        Tray_Game();
        Crash_Check();
        if (SDL_GetTicks() - checkAt >= 600000) {
            checkPending = true;
        }
        if (joinPath[0]) {
            SDL_RemovePath(joinPath);
        }
        Window_FromTray();
    }
}

typedef struct {
    SDL_IOStream* out;
    Uint64 tick;
} demoSave_t;

static SDL_Thread* demoThread;
static SDL_AtomicInt demoState, demoGot;
static char demoUrl[400], demoFile[1024], demoName[128], demoFail[128], demoNow[128], openDemo[1024];
static int demoBytes;
static bool demoWatch;

static bool Demo_Sink(void* ctx, const void* data, size_t n) {
    demoSave_t* save = ctx;

    if (SDL_WriteIO(save->out, data, n) != n) {
        return false;
    }
    SDL_AddAtomicInt(&demoGot, (int)n);
    if (SDL_GetTicks() - save->tick > 80) {
        save->tick = SDL_GetTicks();
        Wake();
    }
    return true;
}

static int SDLCALL Demo_Thread(void* data) {
    char part[1040];
    demoSave_t save;
    bool ok;

    (void)data;
    SDL_snprintf(part, sizeof(part), "%s.part", demoFile);
    save.out = SDL_IOFromFile(part, "wb");
    save.tick = 0;
    ok = save.out && Http_Fetch(demoUrl, 30000, Demo_Sink, &save);
    if (save.out && !SDL_CloseIO(save.out)) {
        ok = false;
    }
    ok = ok && SDL_GetAtomicInt(&demoGot) > 0 && (float)SDL_GetAtomicInt(&demoGot) >= (float)demoBytes * 0.98f;
    if (ok) {
        SDL_RemovePath(demoFile);
        ok = SDL_RenamePath(part, demoFile);
    }
    if (!ok) {
        SDL_RemovePath(part);
    }
    SDL_SetAtomicInt(&demoState, ok ? 2 : 3);
    Wake();
    return 0;
}

static bool Demo_Busy(void) {
    return SDL_GetAtomicInt(&demoState) != 0;
}

static float Demo_Progress(void) {
    return demoBytes > 0 ? SDL_clamp((float)SDL_GetAtomicInt(&demoGot) / (float)demoBytes, 0.0f, 1.0f) : 0.0f;
}

static void Demo_Mark(hubDemos_t* ds, const char* name) {
    int i;

    for (i = 0; i < ds->count; i++) {
        if (!SDL_strcmp(ds->demos[i].local, name)) {
            ds->demos[i].have = true;
        }
    }
}

static void Demo_Begin(const hubDemo_t* d, bool watch) {
    char dir[1024], file[400];

    if (!d->local[0] || Demo_Busy() || (watch && !Play_Ready())) {
        return;
    }
    demoFail[0] = '\0';
    if (Demo_Have(d->local)) {
        Demo_Mark(&hubDemos, d->local);
        Demo_Mark(&hubProDemos, d->local);
        if (watch) {
            SDL_strlcpy(demoNow, d->local, sizeof(demoNow));
        }
        return;
    }
    SDL_snprintf(dir, sizeof(dir), "%sbaseqz/demos", basePath);
    SDL_CreateDirectory(dir);
    Url_Escape(d->archivo, file, sizeof(file));
    SDL_snprintf(demoUrl, sizeof(demoUrl), SITE "/api/demos/download/%s/%s", d->carpeta, file);
    Demo_Path(d->local, demoFile, sizeof(demoFile));
    SDL_strlcpy(demoName, d->local, sizeof(demoName));
    demoBytes = d->bytes;
    demoWatch = watch;
    SDL_SetAtomicInt(&demoGot, 0);
    SDL_SetAtomicInt(&demoState, 1);
    demoThread = SDL_CreateThread(Demo_Thread, "demo", NULL);
    if (!demoThread) {
        SDL_SetAtomicInt(&demoState, 0);
        SDL_strlcpy(demoFail, d->local, sizeof(demoFail));
    }
}

static bool Demo_SafeName(const char* name) {
    if (!name[0]) {
        return false;
    }
    for (; *name; name++) {
        char c = *name;

        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && c != '.' && c != '-' &&
            c != '_' && c != '~' && c != '(' && c != ')') {
            return false;
        }
    }
    return true;
}

static bool Demo_IsFile(const char* path) {
    const char* ext = SDL_strrchr(path, '.');
    SDL_PathInfo info;

    return ext && !SDL_strncasecmp(ext, ".dm_", 4) && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE &&
           info.size > 0;
}

static void Open_FromArgs(void) {
    int i, n = 0;

    for (i = 0; i < gameArgCount; i++) {
        if (Demo_IsFile(gameArgs[i])) {
            if (!openDemo[0]) {
                SDL_strlcpy(openDemo, gameArgs[i], sizeof(openDemo));
            }
            continue;
        }
        gameArgs[n++] = gameArgs[i];
    }
    gameArgCount = n;
}

static void Open_Forward(void) {
    char path[1100], tmp[1110];

    SDL_snprintf(path, sizeof(path), "%s" OPEN_FILE, basePath);
    SDL_snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    if (!SDL_SaveFile(tmp, openDemo, SDL_strlen(openDemo)) || !SDL_RenamePath(tmp, path)) {
        SDL_RemovePath(tmp);
    }
}

static bool Open_Copy(char* local, size_t size) {
    char name[400], stem[400], dir[1024], dest[1100];
    const char *base = openDemo, *p, *ext;
    SDL_PathInfo from, to;
    int k;

    for (p = openDemo; *p; p++) {
        if (*p == '/' || *p == '\\') {
            base = p + 1;
        }
    }
    Demo_Local(base, name, sizeof(name));
    if (!name[0] || !SDL_GetPathInfo(openDemo, &from)) {
        return false;
    }
    ext = SDL_strrchr(name, '.');
    if (!ext || SDL_strlen(ext) > 16) {
        return false;
    }
    SDL_strlcpy(stem, name, SDL_min((size_t)(ext - name) + 1, (size_t)(OPEN_NAME - 8 - SDL_strlen(ext))));
    SDL_snprintf(dir, sizeof(dir), "%sbaseqz/demos", basePath);
    SDL_CreateDirectory(dir);
    for (k = 1; k < 100; k++) {
        if (k == 1) {
            SDL_snprintf(local, size, "%s%s", stem, ext);
        } else {
            SDL_snprintf(local, size, "%s-%d%s", stem, k, ext);
        }
        Demo_Path(local, dest, sizeof(dest));
        if (!SDL_GetPathInfo(dest, &to)) {
            if (!SDL_CopyFile(openDemo, dest)) {
                return false;
            }
            File_Stamp(openDemo, dest);
            return true;
        }
        if (to.type == SDL_PATHTYPE_FILE && to.size == from.size) {
            return true;
        }
    }
    return false;
}

static void Open_Poll(void) {
    static Uint64 next;
    char path[1100], local[OPEN_NAME];
    size_t size = 0;
    char* text;
    Uint64 now = SDL_GetTicks();

    if (!openDemo[0] && now >= next) {
        next = now + 250;
        SDL_snprintf(path, sizeof(path), "%s" OPEN_FILE, basePath);
        text = SDL_LoadFile(path, &size);
        if (text) {
            SDL_RemovePath(path);
            SDL_strlcpy(openDemo, text, SDL_min(size + 1, sizeof(openDemo)));
            SDL_free(text);
            if (!Demo_IsFile(openDemo)) {
                openDemo[0] = '\0';
            }
        }
    }
    if (!openDemo[0] || install.active || setup.step != STEP_NONE || demoNow[0] || (gameProcess ? !joinPath[0] : !Game_Open() && !Play_Ready())) {
        return;
    }
    if (Open_Copy(local, sizeof(local))) {
        SDL_strlcpy(demoNow, local, sizeof(demoNow));
    }
    openDemo[0] = '\0';
}

static bool Launch_Poll(void) {
    int state = SDL_GetAtomicInt(&demoState);
    Uint64 now = SDL_GetTicks();
    bool ok;

    if (steamLaunch && (now - steamLaunch > 120000 || !Play_Ready())) {
        steamLaunch = steamReady = 0;
    } else if (steamLaunch && !steamMissing && Steam_LoggedIn()) {
        if (!steamReady) {
            steamReady = now;
        } else if (now - steamReady > 2500) {
            steamLaunch = steamReady = 0;
            if (Game_Start()) {
                return true;
            }
            if (!License_No()) {
                shakeAt[BTN_PLAY] = Anim_Now();
                Toast(T(TXT_TOAST_START));
            }
        }
    }
    if (joinNow[0] && (gameProcess || Game_Open())) {
        Join_Send(joinNow);
        joinNow[0] = '\0';
    }
    if (joinNow[0]) {
        SDL_strlcpy(connectTo, joinNow, sizeof(connectTo));
        joinNow[0] = '\0';
        ok = Play_Ready() && Game_Start();
        connectTo[0] = '\0';
        return ok;
    }
    if (state == 2 || state == 3) {
        SDL_WaitThread(demoThread, NULL);
        demoThread = NULL;
        SDL_SetAtomicInt(&demoState, 0);
        if (state == 3) {
            SDL_strlcpy(demoFail, demoName, sizeof(demoFail));
            Toast(T(TXT_TOAST_DEMO_FAIL));
        } else {
            Demo_Mark(&hubDemos, demoName);
            Demo_Mark(&hubProDemos, demoName);
            if (demoWatch) {
                SDL_strlcpy(demoNow, demoName, sizeof(demoNow));
            } else {
                Toast(T(TXT_TOAST_DEMO_OK));
            }
        }
    }
    if (!demoNow[0]) {
        return false;
    }
    if (!Demo_SafeName(demoNow)) {
        demoNow[0] = '\0';
        Toast(T(TXT_TOAST_DEMO_FAIL));
        return false;
    }
    if (gameProcess || Game_Open()) {
        char line[OPEN_NAME + 8];

        SDL_snprintf(line, sizeof(line), "demo:%s", demoNow);
        Join_Send(line);
        demoNow[0] = '\0';
        return false;
    }
    SDL_strlcpy(demoTo, demoNow, sizeof(demoTo));
    demoNow[0] = '\0';
    ok = Play_Ready() && Game_Start();
    demoTo[0] = '\0';
    return ok;
}

static void Button_Set(int index, float x, float y, float w, float h, bool visible) {
    buttons[index].x = x;
    buttons[index].y = y;
    buttons[index].w = w;
    buttons[index].h = h;
    buttons[index].visible = visible;
}

static bool Button_Has(int i, float x, float y) {
    const button_t* b = &buttons[i];

    return b->visible && x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h;
}

static int Button_At(float x, float y) {
    int i;

    for (i = BTN_MENU_0; optsOpen && i <= BTN_MENU_LAST; i++) {
        if (Button_Has(i, x, y)) {
            return i;
        }
    }
    for (i = BTN_LANG_0; langOpen && i <= BTN_LANG_LAST; i++) {
        if (Button_Has(i, x, y)) {
            return i;
        }
    }
    for (i = Friends_Over(x, y) ? BTN_FR_STEAM : 0; i < BTN_COUNT; i++) {
        if (Button_Has(i, x, y)) {
            return i;
        }
    }
    return -1;
}

static void Buttons_Hide(int first, int last) {
    int i;

    for (i = first; i <= last; i++) {
        buttons[i].visible = false;
    }
}

static void Draw_Page(void) {
    Draw_Color(COL_PAGE);
    SDL_RenderClear(renderer);
}

static void Draw_Hero(const image_t* image, float alpha) {
    const float* box = artBox;

    Draw_ImageAt(image, box[0] - ART_PAD + artX, box[1] - ART_PAD + artY, box[2] + ART_PAD * 2.0f, box[3] + ART_PAD * 2.0f, alpha, false);
}

static void Draw_Fall(float top, float bottom, float from, float to) {
    SDL_Vertex v[(FALL_STEPS + 1) * 2];
    int idx[FALL_STEPS * 6], i;

    SDL_zeroa(v);
    for (i = 0; i <= FALL_STEPS; i++) {
        float t = (float)i / (float)FALL_STEPS, y = Px_Y(top + (bottom - top) * t);
        SDL_FColor c = { 0.0f, 0.0f, 0.0f, from + (to - from) * t * t * (3.0f - 2.0f * t) };

        v[i * 2].position.x = Px_X(0.0f);
        v[i * 2 + 1].position.x = Px_X(UI_W);
        v[i * 2].position.y = v[i * 2 + 1].position.y = y;
        v[i * 2].color = v[i * 2 + 1].color = c;
    }
    for (i = 0; i < FALL_STEPS; i++) {
        int* q = idx + i * 6;

        q[0] = i * 2;
        q[1] = i * 2 + 1;
        q[2] = i * 2 + 2;
        q[3] = i * 2 + 1;
        q[4] = i * 2 + 3;
        q[5] = i * 2 + 2;
    }
    SDL_RenderGeometry(renderer, NULL, v, (FALL_STEPS + 1) * 2, idx, FALL_STEPS * 6);
}

static void Draw_Art(void) {
    if (hero.tex) {
        Draw_Hero(&hero, 1.0f);
        Draw_Fall(0.0f, FALL_H, FALL_A, 0.0f);
        Draw_Fall(SINK_TOP, SINK_BOTTOM, 0.0f, 1.0f);
        Draw_Rect(0.0f, SINK_BOTTOM, UI_W, UI_H - SINK_BOTTOM, COL_BLACK);
    }
}

static SDL_Texture* Blur_Step(SDL_Texture* from, int w, int h) {
    SDL_Texture* to = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h);

    if (to && SDL_SetRenderTarget(renderer, to)) {
        SDL_SetTextureScaleMode(to, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(to, SDL_BLENDMODE_NONE);
        SDL_RenderTexture(renderer, from, NULL, NULL);
        return to;
    }
    if (to) {
        SDL_DestroyTexture(to);
    }
    return NULL;
}

static void Art_Blur(void) {
    SDL_BlendMode mode = SDL_BLENDMODE_BLEND;
    SDL_Texture* cur;
    int w, h, i;

    if (heroSoft.tex) {
        SDL_DestroyTexture(heroSoft.tex);
        heroSoft.tex = NULL;
    }
    if (!hero.tex) {
        return;
    }
    SDL_GetTextureBlendMode(hero.tex, &mode);
    SDL_SetTextureBlendMode(hero.tex, SDL_BLENDMODE_NONE);
    SDL_SetTextureAlphaMod(hero.tex, 255);
    cur = hero.tex;
    w = hero.w;
    h = hero.h;
    for (i = 0; i < 5 && cur; i++) {
        SDL_Texture* next;

        w = SDL_max(w / 2, 1);
        h = SDL_max(h / 2, 1);
        next = Blur_Step(cur, w, h);
        if (cur != hero.tex) {
            SDL_DestroyTexture(cur);
        }
        cur = next;
    }
    if (cur) {
        SDL_Texture* up = Blur_Step(cur, w * 4, h * 4);

        SDL_DestroyTexture(cur);
        cur = up;
    }
    SDL_SetRenderTarget(renderer, NULL);
    SDL_SetTextureBlendMode(hero.tex, mode);
    if (cur) {
        SDL_SetTextureBlendMode(cur, SDL_BLENDMODE_BLEND);
        heroSoft.tex = cur;
        heroSoft.w = w * 4;
        heroSoft.h = h * 4;
    }
}

static void Draw_Shadow(float x, float y, float w, float h, float radius, float alpha) {
    int i;

    for (i = 1; i <= 6; i++) {
        float g = (float)i * 2.5f;

        Draw_Round(x - g, y - g + 3.0f, w + g * 2.0f, h + g * 2.0f, radius + g, Col_Alpha(COL_SHADE, alpha));
    }
}

static bool Season_On(void) {
    int remote = SDL_GetAtomicInt(&seasonRemote);
    SDL_Time now;
    SDL_DateTime date;
    const char* force = SDL_getenv("LAUNCHER_TEMPORADA");

    if (force && force[0]) {
        return !SDL_strcmp(force, "navidad");
    }
    if (remote) {
        return remote == SEASON_ON;
    }
    if (!SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now - (SDL_Time)3 * 3600 * SDL_NS_PER_SECOND, &date, false)) {
        return false;
    }
    return date.month == 12 && date.day >= 13 && date.day <= 28;
}

static bool Snow_Wanted(void) {
#ifdef LAUNCHER_SHOT
    if (SDL_getenv("LAUNCHER_TEMPORADA") && SDL_getenv("LAUNCHER_TEMPORADA")[0]) {
        return Season_On();
    }
#endif
#ifdef _WIN32
    BOOL animate = TRUE;

    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0) && !animate) {
        return false;
    }
#endif
    return Season_On() && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED));
}

#define HAT_SIZE 0.86f
#define SNOWCAP_MAX 320

static SDL_Texture* lights;
static image_t hat;
static const Uint32 lightsHue[] = {0x00F7A5FFu, 0x00FFFFFFu, 0xF70094FFu};

static void Lights_Load(void) {
    SDL_IOStream* io = SDL_IOFromConstMem(launcherLights, sizeof(launcherLights));
    SDL_Surface* file = io ? SDL_LoadPNG_IO(io, true) : NULL;

    if (!file) {
        return;
    }
    lights = SDL_CreateTextureFromSurface(renderer, file);
    SDL_DestroySurface(file);
    if (lights) {
        SDL_SetTextureBlendMode(lights, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(lights, SDL_SCALEMODE_LINEAR);
    }
}

static void Lights_Sprite(float cx, float cy, float w, float h, float sx, float sy, float sw, float sh, Uint32 rgba) {
    SDL_FRect src, dst;

    rgba = Col_Fade(rgba);
    if (!(rgba & 255)) {
        return;
    }
    src.x = sx * 2.0f;
    src.y = sy * 2.0f;
    src.w = sw * 2.0f;
    src.h = sh * 2.0f;
    dst.x = Px_X(cx - w * 0.5f);
    dst.y = Px_Y(cy - h * 0.5f);
    dst.w = Px_X(cx + w * 0.5f) - dst.x;
    dst.h = Px_Y(cy + h * 0.5f) - dst.y;
    SDL_SetTextureColorMod(lights, (Uint8)(rgba >> 24), (Uint8)(rgba >> 16), (Uint8)(rgba >> 8));
    SDL_SetTextureAlphaMod(lights, (Uint8)rgba);
    SDL_RenderTexture(renderer, lights, &src, &dst);
}

static Uint64 lightsStart;
static float lightsSeg[24][5], lightsAt[64][2];
static int lightsSegs, lightsCount;
static bool lightsVaried;

static void Lights_Vary(void) {
    float x = COL_LEFT + BAR_R, end = COL_LEFT + COL_WIDE - BAR_R, y = 0.0f, at;
    int s;

    lightsSegs = lightsCount = 0;
    while (x < end && lightsSegs < (int)SDL_arraysize(lightsSeg)) {
        float x1 = x + 110.0f + SDL_randf() * 170.0f, y1, sag;

        if (x1 > end - 70.0f) {
            x1 = end;
        }
        y1 = x1 >= end ? 0.0f : SDL_randf() * 6.0f;
        sag = (5.0f + SDL_randf() * 9.0f) * SDL_min(1.0f, (x1 - x) / 200.0f);
        lightsSeg[lightsSegs][0] = x;
        lightsSeg[lightsSegs][1] = y;
        lightsSeg[lightsSegs][2] = x1;
        lightsSeg[lightsSegs][3] = y1;
        lightsSeg[lightsSegs][4] = (y + y1) * 0.5f + sag * 2.0f;
        lightsSegs++;
        x = x1;
        y = y1;
    }
    for (at = COL_LEFT + BAR_R + 8.0f + SDL_randf() * 10.0f; at < end - 6.0f && lightsCount < (int)SDL_arraysize(lightsAt); at += 30.0f + SDL_randf() * 8.0f) {
        for (s = 0; s < lightsSegs; s++) {
            const float* g = lightsSeg[s];
            float u, w;

            if (at < g[0] || at > g[2]) {
                continue;
            }
            u = (at - g[0]) / (g[2] - g[0]);
            w = 1.0f - u;
            lightsAt[lightsCount][0] = at;
            lightsAt[lightsCount][1] = w * w * g[1] + 2.0f * w * u * g[4] + u * u * g[3];
            lightsCount++;
            break;
        }
    }
    lightsVaried = true;
}

static void Lights_Bulb(float x, float y, int index) {
    int n = index + 1, hue = n & 1 ? 1 : n % 4 == 2 ? 2 : 0;
    float period = n % 3 == 1 ? 1.4f : n & 1 ? 1.8f : hue == 2 ? 1.1f : 2.0f, lit = 1.0f, on = 1.0f;
    Uint32 color = lightsHue[hue];

    if (Snow_Wanted()) {
        Uint64 now = SDL_GetTicks();

        if (!lightsStart) {
            lightsStart = now;
        }
        lit = 0.5f + 0.5f * SDL_cosf((float)(now % 3600000) / 1000.0f / period * 6.2832f);
        on = SDL_clamp(((float)(now - lightsStart) / 1000.0f - 0.35f - (float)index * 0.03f) / 0.12f, 0.0f, 1.0f);
    }
    Lights_Sprite(x, y + 16.0f, 58.0f, 58.0f, 0.0f, 0.0f, 64.0f, 64.0f, Col_Alpha(color, (0.2f + 0.8f * lit) * 0.85f * on));
    Draw_Round(x - 4.5f, y + 4.0f, 9.0f, 21.0f, 4.5f, Col_Mix(Col_Alpha(Col_Mix(color, COL_BLACK, 0.6f), 1.0f), Col_Alpha(color, 0.4f + 0.6f * lit), on));
    Draw_Round(x - 3.75f, y - 0.5f, 7.5f, 7.0f, 2.2f, 0x222222FFu);
}

static void Cap_Point(SDL_Vertex* v, float x, float y, Uint32 rgba, float alpha) {
    v->position.x = Px_X(x);
    v->position.y = Px_Y(y);
    v->color.r = (float)((rgba >> 24) & 255) / 255.0f;
    v->color.g = (float)((rgba >> 16) & 255) / 255.0f;
    v->color.b = (float)((rgba >> 8) & 255) / 255.0f;
    v->color.a = (float)(rgba & 255) / 255.0f * alpha;
    v->tex_coord.x = v->tex_coord.y = 0.0f;
}

#define SNOW_COUNT 110
#define SNOW_SURFACES 3

typedef struct {
    float x, y, z, r, vx, vy, phase, flutter, amp, rest, melt, sx;
    int on;
} flake_t;

typedef struct {
    float x, y, w, seed;
    bool live;
} snowSurface_t;

static flake_t flakes[SNOW_COUNT];
static snowSurface_t snowSurfaces[SNOW_SURFACES], snowSeen[SNOW_SURFACES];
static bool snowReady;
static Uint64 snowLast;
static float snowClock;

static float Snow_CapLow(float px, float x, float y, float w) {
    float d = SDL_min(px - x, x + w - px);

    return d < PANEL_R ? y + PANEL_R - SDL_sqrtf(SDL_max(PANEL_R * PANEL_R - (PANEL_R - d) * (PANEL_R - d), 0.0f)) : y;
}

static float Snow_CapTop(float px, float x, float y, float w, float seed) {
    float d = SDL_min(px - x, x + w - px), edge = SDL_clamp(d / 10.0f, 0.0f, 1.0f);
    float high = 6.2f + 2.0f * SDL_sinf(px * 0.043f + seed) + 1.3f * SDL_sinf(px * 0.113f + seed * 2.1f) + 0.8f * SDL_sinf(px * 0.29f + seed * 3.7f);

    return Snow_CapLow(px, x, y, w) - (2.5f + (high - 2.5f) * edge) - 3.0f * (1.0f - edge);
}

static float Snow_Wind(float t, float y) {
    float gust = SDL_sinf(t * 0.19f + 1.1f);

    gust = gust > 0.0f ? gust * gust * gust * 34.0f : 0.0f;
    return 9.0f * SDL_sinf(t * 0.11f) + 6.0f * SDL_sinf(t * 0.31f + y * 0.004f) + gust;
}

static void Snow_Seed(flake_t* f, int slot, bool anywhere) {
    f->z = ((float)slot + SDL_randf()) / (float)SNOW_COUNT;
    f->r = 0.7f + 2.6f * f->z * f->z + SDL_randf() * 0.5f;
    f->x = -40.0f + SDL_randf() * (UI_W + 80.0f);
    f->y = anywhere ? SDL_randf() * UI_H : -6.0f - SDL_randf() * 60.0f;
    f->vx = 0.0f;
    f->vy = 14.0f + 46.0f * f->z;
    f->phase = SDL_randf() * 6.2832f;
    f->flutter = 0.8f + SDL_randf() * 1.6f;
    f->amp = 2.0f + 7.0f * f->z;
    f->rest = f->sx = 0.0f;
    f->melt = 2.5f + SDL_randf() * 4.0f;
    f->on = -1;
}

static void Snow_Draw(void) {
    Uint64 now = SDL_GetTicks();
    float dt = snowLast ? SDL_min((float)(now - snowLast) / 1000.0f, 0.1f) : 0.0f, mx = -999.0f, my = -999.0f;
    int i, s;

    snowLast = now;
    snowClock += dt;
    if (!snowReady) {
        for (i = 0; i < SNOW_COUNT; i++) {
            Snow_Seed(&flakes[i], i, true);
        }
        snowReady = true;
    }
    if (SDL_GetMouseFocus() == window) {
        SDL_GetMouseState(&mx, &my);
        mx /= uiScale;
        my /= uiScale;
    }
    SDL_memcpy(snowSeen, snowSurfaces, sizeof(snowSeen));
    for (s = 0; s < SNOW_SURFACES; s++) {
        snowSurfaces[s].live = false;
    }
    for (i = 0; i < SNOW_COUNT; i++) {
        flake_t* f = &flakes[i];
        float alpha = 0.22f + 0.62f * f->z, wind, fall, dx, dy, d, oldy;

        if (f->on >= 0) {
            if (!snowSeen[f->on].live) {
                f->x = snowSeen[f->on].x + f->sx;
                f->on = -1;
                f->vy = 0.0f;
            } else {
                f->rest += dt;
                if (f->rest > f->melt + 1.2f) {
                    Snow_Seed(f, i, false);
                }
                continue;
            }
        }
        wind = Snow_Wind(snowClock, f->y) * (0.35f + 0.65f * f->z);
        fall = 14.0f + 46.0f * f->z + 5.0f * f->r;
        f->vx += (wind - f->vx) * (0.8f + 2.2f * (1.0f - f->z)) * dt;
        f->vy += (fall - f->vy) * 1.5f * dt;
        dx = f->x - mx;
        dy = f->y - my;
        d = SDL_sqrtf(dx * dx + dy * dy);
        if (d < 80.0f && d > 0.5f) {
            float push = (1.0f - d / 80.0f) * (1.0f - d / 80.0f) * 900.0f * dt;

            f->vx += dx / d * push;
            f->vy += dy / d * push;
        }
        f->phase += f->flutter * dt;
        oldy = f->y;
        f->x += (f->vx + f->amp * f->flutter * SDL_cosf(f->phase)) * dt;
        f->y += (f->vy + 0.35f * f->amp * f->flutter * SDL_sinf(f->phase * 1.7f)) * dt;
        if (f->z > 0.25f && f->z < 0.85f) {
            for (s = 0; s < SNOW_SURFACES; s++) {
                snowSurface_t* sf = &snowSeen[s];
                float top;

                if (!sf->live || f->x < sf->x + 6.0f || f->x > sf->x + sf->w - 6.0f) {
                    continue;
                }
                top = Snow_CapTop(f->x, sf->x, sf->y, sf->w, sf->seed) - f->r * 0.4f;
                if (oldy < top && f->y >= top) {
                    f->on = s;
                    f->sx = f->x - sf->x;
                    f->rest = 0.0f;
                    break;
                }
            }
            if (f->on >= 0) {
                continue;
            }
        }
        if (f->y > UI_H + 10.0f || f->x < -60.0f || f->x > UI_W + 60.0f) {
            Snow_Seed(f, i, false);
            continue;
        }
        if (f->z > 0.75f) {
            Draw_Round(f->x - f->r * 2.2f, f->y - f->r * 2.2f, f->r * 4.4f, f->r * 4.4f, f->r * 2.2f, Col_Alpha(COL_WHITE, alpha * 0.16f));
        }
        Draw_Round(f->x - f->r, f->y - f->r, f->r * 2.0f, f->r * 2.0f, f->r, Col_Alpha(COL_WHITE, alpha));
    }
}

static void Snow_Landed(int id, float x, float y, float w, float seed) {
    int i;

    for (i = 0; i < SNOW_COUNT; i++) {
        flake_t* f = &flakes[i];
        float alpha = 0.3f + 0.6f * f->z, px, top;

        if (f->on != id) {
            continue;
        }
        if (f->rest > f->melt) {
            alpha *= SDL_max(0.0f, 1.0f - (f->rest - f->melt) / 1.2f);
        }
        px = x + f->sx;
        top = Snow_CapTop(px, x, y, w, seed) - f->r * 0.4f;
        Draw_Round(px - f->r, top - f->r, f->r * 2.0f, f->r * 2.0f, f->r, Col_Alpha(COL_WHITE, alpha));
    }
}

static void Draw_Snow(int id, float x, float y, float w, float seed) {
    static SDL_Vertex v[SNOWCAP_MAX * 6];
    static int idx[SNOWCAP_MAX * 18];
    float alpha;
    int n, i, k, pass, nv = 0, ni = 0;

    if (!Season_On() || w < PANEL_R * 3.0f) {
        return;
    }
    Xf_Pick(x, y - 12.0f, w, 24.0f);
    alpha = slideFade * xfA;
    if (alpha <= 0.0f) {
        return;
    }
    if (alpha >= 1.0f) {
        snowSurfaces[id].x = x;
        snowSurfaces[id].y = y;
        snowSurfaces[id].w = w;
        snowSurfaces[id].seed = seed;
        snowSurfaces[id].live = true;
    }
    n = SDL_min((int)(w / 5.0f) + 1, SNOWCAP_MAX - 1);
    for (pass = 0; pass < 2; pass++) {
        int first = nv;

        for (i = 0; i <= n; i++) {
            float px = x + w * (float)i / (float)n, low = Snow_CapLow(px, x, y, w) + 1.5f, high = Snow_CapTop(px, x, y, w, seed);

            if (pass == 0) {
                Cap_Point(&v[nv++], px, high + 1.4f, COL_BLACK, 0.0f);
                Cap_Point(&v[nv++], px, high + 2.4f, 0x0000004Du, alpha);
                Cap_Point(&v[nv++], px, low + 1.6f, 0x0000004Du, alpha);
            } else {
                Cap_Point(&v[nv++], px, high - 0.8f, COL_PURE, 0.0f);
                Cap_Point(&v[nv++], px, high + 0.2f, COL_PURE, alpha);
                Cap_Point(&v[nv++], px, low, 0xC9D3DCFFu, alpha);
            }
        }
        for (i = 0; i < n; i++) {
            for (k = 0; k < 2; k++) {
                int a = first + i * 3 + k;

                idx[ni++] = a;
                idx[ni++] = a + 3;
                idx[ni++] = a + 4;
                idx[ni++] = a;
                idx[ni++] = a + 4;
                idx[ni++] = a + 1;
            }
        }
    }
    SDL_RenderGeometry(renderer, NULL, v, nv, idx, ni);
    if (Snow_Wanted()) {
        Snow_Landed(id, x, y, w, seed);
    }
}

static void Draw_Lights(void) {
    float keep = slideFade;
    int s, i, j;

    if (!lights || !Season_On() || hubHeat >= 1.0f) {
        return;
    }
    if (!lightsVaried) {
        Lights_Vary();
    }
    slideFade = keep * (1.0f - hubHeat);
    Xf_Pick(COL_LEFT, 0.0f, COL_WIDE, BAR_H);
    for (s = 0; s < lightsSegs; s++) {
        const float* g = lightsSeg[s];
        SDL_Vertex v[4 * 17];
        int idx[18 * 16], ni = 0;
        Uint32 wire = Col_Fade(0x222222FFu);

        for (j = 0; j <= 16; j++) {
            static const float off[4] = {1.6f, 0.8f, -0.8f, -1.6f};
            float u = (float)j / 16.0f, w = 1.0f - u;
            float px = g[0] + (g[2] - g[0]) * u, py = BAR_H + 1.0f + w * w * g[1] + 2.0f * w * u * g[4] + u * u * g[3];
            float slope = (2.0f * w * (g[4] - g[1]) + 2.0f * u * (g[3] - g[4])) / (g[2] - g[0]), len = SDL_sqrtf(1.0f + slope * slope);
            int k;

            for (k = 0; k < 4; k++) {
                SDL_Vertex* q = &v[j * 4 + k];

                q->position.x = Px_X(px + slope / len * off[k]);
                q->position.y = Px_Y(py - off[k] / len);
                q->color.r = (float)(wire >> 24) / 255.0f;
                q->color.g = (float)((wire >> 16) & 255) / 255.0f;
                q->color.b = (float)((wire >> 8) & 255) / 255.0f;
                q->color.a = k == 1 || k == 2 ? (float)(wire & 255) / 255.0f : 0.0f;
                q->tex_coord.x = q->tex_coord.y = 0.0f;
                if (j < 16 && k < 3) {
                    int a = j * 4 + k;

                    idx[ni++] = a;
                    idx[ni++] = a + 4;
                    idx[ni++] = a + 5;
                    idx[ni++] = a;
                    idx[ni++] = a + 5;
                    idx[ni++] = a + 1;
                }
            }
        }
        SDL_RenderGeometry(renderer, NULL, v, 68, idx, ni);
    }
    for (i = 0; i < lightsCount; i++) {
        Lights_Bulb(lightsAt[i][0], BAR_H + 1.0f + lightsAt[i][1], i);
    }
    slideFade = keep;
}

static void Draw_Sheet(float x, float y, float w, float h, Uint32 fill) {
    h += PANEL_R * 2.0f;
    Draw_Shadow(x, y, w, h, PANEL_R, 1.0f);
    Draw_Round(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, PANEL_R + 1.0f, COL_RING);
    Draw_Round(x, y, w, h, PANEL_R, fill);
}

static void Draw_Strip(float x, float y, float w, Uint32 fill) {
    Draw_Round(x, y, w, HEAD_H, PANEL_R, fill);
    Draw_Rect(x, y + HEAD_H - PANEL_R, w, PANEL_R, fill);
    Draw_Rect(x, y + HEAD_H - 1.0f, w, 2.0f, COL_P4);
}

static void Draw_Bar(void) {
    Draw_Shadow(COL_LEFT, -BAR_R, COL_WIDE, BAR_H + BAR_R, BAR_R, 1.0f);
    Draw_Round(COL_LEFT - 1.0f, -BAR_R, COL_WIDE + 2.0f, BAR_H + BAR_R + 1.0f, BAR_R + 1.0f, COL_RING);
    Draw_Round(COL_LEFT, -BAR_R, COL_WIDE, BAR_H + BAR_R, BAR_R, COL_P1);
}

static void Draw_Panel(void) {
    Draw_Sheet(COL_X, PANEL_Y, COL_W, PANEL_END - PANEL_Y, COL_P1);
    Draw_Strip(COL_X, PANEL_Y, COL_W, COL_P2);
    Draw_Snow(0, COL_X, PANEL_Y, COL_W, 1.3f);
}

static float Caps_Width(int fontIndex, const char* text, float track) {
    float w;

    textTrack = track;
    w = Text_Width(fontIndex, Text_Upper(text), -1) - track;
    textTrack = 0.0f;
    return w;
}

static void Draw_Caps(int fontIndex, float x, float mid, Uint32 rgba, const char* text, float track) {
    textTrack = track;
    Draw_Text(fontIndex, x, Text_Mid(fontIndex, mid), rgba, Text_Upper(text), -1);
    textTrack = 0.0f;
}

static void Draw_Label(float x, float width, Uint32 rgba, const char* text) {
    textTrack = TRACK_HEAD;
    Draw_Text(FONT_PANEL, x, Text_Mid(FONT_PANEL, PANEL_Y + HEAD_H * 0.5f), rgba, Text_Fit(FONT_PANEL, Text_Upper(text), width), -1);
    textTrack = 0.0f;
}

static void Draw_Cane(float x, float y, float w, float h) {
    SDL_Rect clip, keep;
    bool had = SDL_RenderClipEnabled(renderer);
    float shift = Snow_Wanted() ? (float)(SDL_GetTicks() % 1000) / 1000.0f * 12.0f : 0.0f, s;

    if (had) {
        SDL_GetRenderClipRect(renderer, &keep);
    }
    Xf_Pick(x, y, w, h);
    clip.x = (int)SDL_ceilf(Px_X(x + 1.0f));
    clip.y = (int)SDL_floorf(Px_Y(y));
    clip.w = (int)SDL_floorf(Px_X(x + w - 1.0f)) - clip.x;
    clip.h = (int)SDL_ceilf(Px_Y(y + h)) - clip.y;
    SDL_SetRenderClipRect(renderer, &clip);
    for (s = x - 12.0f + shift; s < x + w + 6.0f; s += 12.0f) {
        SDL_Vertex v[4];
        int i, order[6] = {0, 1, 2, 0, 2, 3};
        float px[4] = {s, s + 6.0f, s + 6.0f - h, s - h}, py[4] = {y, y, y + h, y + h};

        for (i = 0; i < 4; i++) {
            Cap_Point(&v[i], px[i], py[i], COL_RED, slideFade * xfA);
        }
        SDL_RenderGeometry(renderer, NULL, v, 4, order, 6);
    }
    SDL_SetRenderClipRect(renderer, had ? &keep : NULL);
}

static float Draw_Big(int index, const char* text, bool ready, float done, const char* work, const image_t* icon) {
    float x = SIDE_X, y = PLAY_Y, h = PLAY_H, mid = PLAY_Y + PLAY_H * 0.5f, w, tw, iw = icon && icon->tex ? STEAM_ICON + 12.0f : 0.0f;
    float hot = ready && !work ? heat[index] : 0.0f;

    tw = Caps_Width(FONT_PLAY, text, TRACK_BUTTON);
    w = SDL_max(SIDE_W, tw + iw + 64.0f);
    Button_Set(index, x, y, w, h, ready && !work);
    if (work) {
        done = SDL_clamp(done, 0.0f, 1.0f);
        Draw_Round(x, y, w, h, BUTTON_R, COL_P3);
        Draw_Round(x + 18.0f, y + h - 13.0f, w - 36.0f, 4.0f, 2.0f, COL_P4);
        if ((w - 36.0f) * done >= 4.0f) {
            Draw_Round(x + 18.0f, y + h - 13.0f, (w - 36.0f) * done, 4.0f, 2.0f, COL_WHITE);
            if (Season_On()) {
                Draw_Cane(x + 18.0f, y + h - 13.0f, (w - 36.0f) * done, 4.0f);
            }
        }
        Draw_Caps(FONT_PLAY, x + (w - Caps_Width(FONT_PLAY, work, TRACK_BUTTON)) * 0.5f, mid - 5.0f, COL_WHITE, work, TRACK_BUTTON);
        return w;
    }
    Draw_Round(x, y, w, h, BUTTON_R, ready ? Col_Mix(COL_WHITE, COL_PURE, hot) : COL_P3);
    if (iw > 0.0f) {
        Draw_Icon(icon, x + (w - tw - iw) * 0.5f, mid - STEAM_ICON * 0.5f, STEAM_ICON, ready ? COL_INK : COL_W70);
    }
    Draw_Caps(FONT_PLAY, x + (w - tw + iw) * 0.5f, mid, ready ? COL_INK : COL_W70, text, TRACK_BUTTON);
    return w;
}

static float Draw_Title(const char* over, const char* title) {
    Draw_Label(IN_X, TEXT_W, COL_WHITE, title);
    if (over) {
        Draw_Text(FONT_BODY, IN_X, Text_Mid(FONT_BODY, BODY_TOP + 34.0f), COL_W70, over, -1);
        return BODY_TOP + 60.0f;
    }
    return BODY_TOP + 26.0f;
}

static const int navNames[NAV_ITEMS] = {TXT_NAV_HOME, TXT_HUB_SERVERS, TXT_HUB_RANKING, TXT_NAV_CLANS, TXT_DEMOS, TXT_NAV_MATCHES, TXT_NAV_COMMANDS};
static const int navTabs[NAV_ITEMS] = {-1, HUB_SERVERS, HUB_RANKING, HUB_CLANS, HUB_DEMOS, HUB_MATCHES, HUB_COMMANDS};
static float pillA = 1.0f;

static bool Nav_Shown(void) {
    return gameFound && !install.active && setup.step == STEP_NONE;
}

static bool Nav_Has(int i) {
    return (navTabs[i] != HUB_MATCHES && navTabs[i] != HUB_RANKING && navTabs[i] != HUB_CLANS) || Club_On();
}

static int Nav_Active(void) {
    int i;

    if (!hubOpen) {
        return 0;
    }
    for (i = 1; i < NAV_ITEMS; i++) {
        if (navTabs[i] == hubTab) {
            return i;
        }
    }
    return -1;
}

static float Nav_Gap(void) {
    float total = 0.0f, room = CTRL_R - CTRL_W * 7.0f - 16.0f - NAV_X;
    int i, n = 0;

    for (i = 0; i < NAV_ITEMS; i++) {
        if (Nav_Has(i)) {
            total += Caps_Width(FONT_NAV, T(navNames[i]), TRACK_NAV);
            n++;
        }
    }
    if (n < 2) {
        return NAV_GAP;
    }
    return SDL_clamp((room - total) / (float)(n - 1), 10.0f, NAV_GAP);
}

static void Draw_Nav(void) {
    float x = NAV_X, gap = Nav_Gap();
    bool live = Nav_Shown() && !boxOpen;
    int i;

    Buttons_Hide(BTN_NAV_0, BTN_NAV_LAST);
    if (!Nav_Shown()) {
        pillX = -1.0f;
        return;
    }
    for (i = 0; i < NAV_ITEMS; i++) {
        float tw = Caps_Width(FONT_NAV, T(navNames[i]), TRACK_NAV);

        if (!Nav_Has(i)) {
            navW[i] = 0.0f;
            continue;
        }
        navX[i] = x - NAV_PILL;
        navW[i] = tw + NAV_PILL * 2.0f;
        x += tw + gap;
    }
    if (pillX >= 0.0f && pillA > 0.0f) {
        Draw_Rect(pillX + NAV_PILL, BAR_H - 3.0f, pillW - NAV_PILL * 2.0f, 3.0f, Col_Alpha(COL_WHITE, pillA));
    }
    x = NAV_X;
    for (i = 0; i < NAV_ITEMS; i++) {
        const char* text = T(navNames[i]);
        float tw = Caps_Width(FONT_NAV, text, TRACK_NAV);

        if (!Nav_Has(i)) {
            continue;
        }
        Draw_Caps(FONT_NAV, x, TOP_MID, Col_Mix(COL_W70, COL_WHITE, SDL_max(navLit[i], heat[BTN_NAV_0 + i])), text, TRACK_NAV);
        Button_Set(BTN_NAV_0 + i, x - gap * 0.5f, TOP_MID - 18.0f, tw + gap, 36.0f, live);
        x += tw + gap;
    }
}

static void Draw_Top(void) {
    const button_t* b;
    int i;

    Draw_Lights();
    Draw_Bar();
    Draw_Image(&logo, LOGO_X, TOP_MID - LOGO * 0.5f, LOGO, LOGO, 1.0f);
    if (Season_On()) {
        Draw_ImageAt(&hat, LOGO_X + LOGO * (0.04f - HAT_SIZE * 0.5f), TOP_MID - LOGO * (0.55f + HAT_SIZE * 0.5f), LOGO * HAT_SIZE, LOGO * HAT_SIZE, 1.0f, false);
    }
    Draw_Caps(FONT_BRAND, LOGO_X + LOGO + 14.0f, TOP_MID, COL_WHITE, install.active ? "Quake Zero installer" : "Quake Zero", TRACK_CAPS);
    Draw_Nav();

    Button_Set(BTN_DISCORD, CTRL_R - CTRL_W * 5.0f, CTRL_Y, CTRL_W, CTRL_H, true);
    Button_Set(BTN_OPTS, CTRL_R - CTRL_W * 4.0f, CTRL_Y, CTRL_W, CTRL_H, gameFound && !install.active && setup.step == STEP_NONE);
    Button_Set(BTN_LANG, CTRL_R - CTRL_W * 3.0f, CTRL_Y, CTRL_W, CTRL_H, langFlags[lang].tex != NULL);
    Button_Set(BTN_MIN, CTRL_R - CTRL_W * 2.0f, CTRL_Y, CTRL_W, CTRL_H, true);
    Button_Set(BTN_CLOSE, CTRL_R - CTRL_W, CTRL_Y, CTRL_W, CTRL_H, true);
    for (i = BTN_DISCORD; i <= BTN_CLOSE; i++) {
        float lit = (i == BTN_OPTS && optsOpen) || (i == BTN_LANG && langOpen) ? 1.0f : heat[i];

        if (lit <= 0.0f || !buttons[i].visible) {
            continue;
        }
        b = &buttons[i];
        Draw_Round(b->x, b->y, b->w, b->h, ITEM_R, Col_Alpha(COL_HUSH, lit));
    }
    b = &buttons[BTN_DISCORD];
    if (b->visible) {
        Draw_Icon(&iconDiscord, b->x + (b->w - DISCORD_ICON) * 0.5f, b->y + (b->h - DISCORD_ICON) * 0.5f, DISCORD_ICON, COL_WHITE);
    }
    b = &buttons[BTN_OPTS];
    if (b->visible) {
        Draw_Spin(&iconGear, b->x + (b->w - GEAR_ICON) * 0.5f, b->y + (b->h - GEAR_ICON) * 0.5f, 0.0f, COL_WHITE);
    }
    b = &buttons[BTN_LANG];
    if (b->visible) {
        Draw_Image(&langFlags[lang], b->x + (b->w - FLAG_SIDE) * 0.5f, b->y + (b->h - FLAG_SIDE) * 0.5f, FLAG_SIDE, FLAG_SIDE, 1.0f);
    }
    Draw_Rect(CTRL_R - CTRL_W * 2.0f, TOP_MID - 8.0f, 1.0f, 16.0f, COL_LINE);
    b = &buttons[BTN_MIN];
    Draw_Rect(b->x + 16.0f, b->y + 18.0f, 12.0f, 1.0f, COL_WHITE);
    b = &buttons[BTN_CLOSE];
    Draw_Spin(&iconSlash, b->x + (b->w - CLOSE_ICON) * 0.5f, b->y + (b->h - CLOSE_ICON) * 0.5f, 0.0f, COL_WHITE);
    Draw_Spin(&iconSlash, b->x + (b->w - CLOSE_ICON) * 0.5f, b->y + (b->h - CLOSE_ICON) * 0.5f, 90.0f, COL_WHITE);
}

static void Draw_Feed(float alpha) {
    char line[96];
    float width = TEXT_W - 20.0f;
    SDL_Rect clip;

    notesTop = BODY_TOP + 20.0f;
    notesLow = Renderer_Shown() ? PLAY_Y - 16.0f : PANEL_END - 16.0f;
    if (alpha <= 0.0f) {
        notesHeight = notesView = 0.0f;
        return;
    }
    SDL_snprintf(line, sizeof(line), T(TXT_WHATS_NEW), latestVersion);
    Draw_Label(IN_X, TEXT_W, Col_Alpha(COL_WHITE, alpha), line);
    notesDry = true;
    notesHeight = Draw_Notes(0.0f, 0.0f, width, 0.0f) - 8.0f;
    notesDry = false;
    notesView = SDL_min(notesHeight, notesLow - notesTop);
    clip.x = (int)(COL_X * uiScale);
    clip.y = (int)(notesTop * uiScale);
    clip.w = (int)((SIDE_X - 24.0f - COL_X) * uiScale);
    clip.h = (int)((notesLow - notesTop) * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    Draw_Notes(IN_X, notesTop - notesScroll, width, alpha);
    SDL_SetRenderClipRect(renderer, NULL);
    if (notesHeight > notesView + 0.5f) {
        thumbH = notesView * notesView / notesHeight;
        thumbY = notesTop + (notesView - thumbH) * SDL_clamp(notesScroll / (notesHeight - notesView), 0.0f, 1.0f);
        Draw_Round(IN_X + TEXT_W - 4.0f, thumbY, 4.0f, thumbH, 2.0f, Col_Alpha(dragMode == 2 ? COL_W70 : COL_DOT, alpha));
    }
}

static void Draw_Row(float x, float mid, Uint32 dot, Uint32 rgba, const char* text, float width) {
    Draw_Round(x, mid - 4.0f, 8.0f, 8.0f, 4.0f, dot);
    Draw_Text(FONT_TEXT, x + 18.0f, Text_Mid(FONT_TEXT, mid), rgba, Text_Fit(FONT_TEXT, text, width - 18.0f), -1);
}

static Uint32 Col_Gray(float level, float alpha) {
    Uint32 v = (Uint32)(SDL_clamp(level, 0.0f, 1.0f) * 255.0f + 0.5f);

    return (v << 24) | (v << 16) | (v << 8) | (Uint32)(SDL_clamp(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
}

static float Draw_CapsFit(int fontIndex, float x, float mid, Uint32 rgba, const char* text, float track, float width) {
    const char* fit;

    textTrack = track;
    fit = Text_Fit(fontIndex, Text_Upper(text), width);
    width = Text_Width(fontIndex, fit, -1);
    Draw_Text(fontIndex, x, Text_Mid(fontIndex, mid), rgba, fit, -1);
    textTrack = 0.0f;
    return width;
}

static float Draw_NameFit(int fontIndex, float x, float mid, Uint32 rgba, const char* raw, float track, float width) {
    nameRune_t r[NAME_RUNES + 3];
    int n, i;

    textTrack = track;
    n = Name_Runes(raw, r, NAME_RUNES);
    if (Runes_Width(fontIndex, r, n) > width) {
        float dots = Text_Width(fontIndex, "...", -1) + track;

        while (n > 0 && Runes_Width(fontIndex, r, n) + dots > width) {
            n--;
        }
        while (n > 0 && (r[n - 1].cp == ' ' || Rune_Mark(r[n - 1].cp))) {
            n--;
        }
        for (i = 0; i < 3; i++) {
            r[n].cp = '.';
            r[n].col = 0;
            n++;
        }
    }
    Draw_Runes(fontIndex, x, Text_Mid(fontIndex, mid), rgba, r, n);
    width = Runes_Width(fontIndex, r, n);
    textTrack = 0.0f;
    return width;
}

static void Draw_Thumb(const char* map, float x, float y, float w, float h) {
    const shot_t* shot = Shot_Find(map);
    const shot_t* fallback = Shot_Find("*default");

    Draw_Round(x, y, w, h, 4.0f, COL_P4);
    if (shot) {
        Draw_RoundImage(&shot->mini, x, y, w, h, 4.0f, Col_Gray(1.0f, shot->heat));
    } else if (fallback && !Shot_Pending(map)) {
        Draw_RoundImage(&fallback->mini, x, y, w, h, 4.0f, Col_Gray(1.0f, fallback->heat));
    }
}

static float Draw_Count(float right, float mid, const server_t* s, bool draw, bool compact) {
    char num[16], rest[32];
    int bold = FONT_SV_COUNT, thin = compact ? FONT_SV_COUNT : FONT_SV_OF;
    float nw, rw;

    SDL_snprintf(num, sizeof(num), "%d", Roll_Int(s->addr, s->players, false));
    SDL_snprintf(rest, sizeof(rest), " %s %d", T(TXT_OF), s->max);
    nw = Text_Width(bold, num, -1);
    rw = Text_Width(thin, rest, -1);
    if (draw) {
        Draw_Text(bold, right - rw - nw, Text_Mid(bold, mid), COL_WHITE, num, -1);
        Draw_Text(thin, right - rw, Text_Mid(thin, mid), COL_W70, rest, -1);
    }
    return nw + rw;
}

static void Draw_Fill(float x, float y, float w, const server_t* s) {
    float k = s->max > 0 ? SDL_clamp(Roll_Get(s->addr, (float)s->players, false) / (float)s->max, 0.0f, 1.0f) : 0.0f;

    Draw_Round(x, y, w, 4.0f, 2.0f, Col_Alpha(COL_BLACK, 0.28f));
    if (k > 0.0f) {
        Draw_Round(x, y, SDL_max(4.0f, w * k), 4.0f, 2.0f, COL_OK);
    }
}

static const char* Text_Split(int fontIndex, const char* text, float room, char* head, size_t size) {
    static const char* const seps[2] = {" | ", " "};
    const char *p, *cut = NULL;
    int i;

    if (Text_Width(fontIndex, text, -1) <= room) {
        return NULL;
    }
    for (i = 0; i < 2 && !cut; i++) {
        for (p = SDL_strstr(text, seps[i]); p; p = SDL_strstr(p + 1, seps[i])) {
            if (p > text && Text_Width(fontIndex, text, (int)(p - text)) <= room) {
                cut = p;
            }
        }
    }
    if (!cut) {
        return NULL;
    }
    SDL_strlcpy(head, text, SDL_min((size_t)(cut - text) + 1, size));
    cut += SDL_strlen(seps[i - 1]);
    while (*cut == ' ') {
        cut++;
    }
    return *cut ? cut : NULL;
}

static void Draw_Seal(float x, float mid, float size) {
    Draw_Image(&iconSeal, x, mid - size * 0.5f, size, size, 1.0f);
}

static void Side_Row(const listed_t* l, float x, float y, float w, float hot) {
    const server_t* s = &l->s;
    char line[64], head[sizeof(s->name)];
    float tx = x + 12.0f + SIDE_THUMB_W + 14.0f, bw = SDL_max(Draw_Count(0.0f, 0.0f, s, false, true), 52.0f);
    float room = x + w - 14.0f - bw - 16.0f - tx, seal = l->club ? SEAL_ICON + 6.0f : 0.0f, block, top, at;
    const char *rest, *last;

    textTrack = 0.88f;
    rest = Text_Split(FONT_SV_SIDE, s->name, room, head, sizeof(head));
    block = SIDE_LINE * (rest ? 2.0f : 1.0f) + 19.0f;
    top = y + (SIDE_ROW_H - block) * 0.5f;
    Draw_Round(x, y, w, SIDE_ROW_H, BUTTON_R, Col_Mix(COL_P3, COL_P4, hot));
    Draw_Thumb(s->map, x + 12.0f, y + (SIDE_ROW_H - SIDE_THUMB_H) * 0.5f, SIDE_THUMB_W, SIDE_THUMB_H);
    if (rest) {
        Draw_Text(FONT_SV_SIDE, tx, Text_Mid(FONT_SV_SIDE, top + SIDE_LINE * 0.5f), COL_WHITE, Text_Fit(FONT_SV_SIDE, head, room), -1);
    }
    at = top + SIDE_LINE * (rest ? 1.5f : 0.5f);
    last = Text_Fit(FONT_SV_SIDE, rest ? rest : s->name, room - seal);
    Draw_Text(FONT_SV_SIDE, tx, Text_Mid(FONT_SV_SIDE, at), COL_WHITE, last, -1);
    if (l->club) {
        Draw_Seal(tx + Text_Width(FONT_SV_SIDE, last, -1) + 6.0f, at, SEAL_ICON);
    }
    textTrack = 0.0f;
    SDL_snprintf(line, sizeof(line), "%s - %s", s->mode, Map_Title(s->map));
    Draw_CapsFit(FONT_SV_META, tx, top + block - 9.0f, COL_W70, line, 1.2f, room);
    Draw_Count(x + w - 14.0f, top + SIDE_LINE * 0.5f, s, true, true);
    Draw_Fill(x + w - 14.0f - bw, top + block - 11.0f, bw, s);
}

static void Draw_SideHead(void) {
    float mid = PANEL_Y + HEAD_H * 0.5f, x = SIDE_X, w = SIDE_W, sw = Text_Width(FONT_BODY, T(TXT_SEE_ALL), -1), hot = heat[BTN_SERVERS];
    Uint32 link = Col_Mix(COL_W70, COL_WHITE, hot);

    Draw_Label(x, w - sw - MORE_ICON - 24.0f, COL_WHITE, T(TXT_SERVERS_SIDE));
    if (!srvCount) {
        return;
    }
    Button_Set(BTN_SERVERS, x + w - sw - MORE_ICON - 12.0f, mid - 16.0f, sw + MORE_ICON + 12.0f, 32.0f, true);
    Draw_Text(FONT_BODY, x + w - sw - MORE_ICON - 4.0f, Text_Mid(FONT_BODY, mid), link, T(TXT_SEE_ALL), -1);
    Draw_Spin(&iconMore, x + w - MORE_ICON + 2.0f * hot, mid - MORE_ICON * 0.5f, 90.0f, link);
}

static int Fav_Find(const char* addr);
static bool Srv_Pass(const listed_t* l);

static void Side_Pick(void) {
    int i, pass;

    sideCount = 0;
    for (pass = 0; pass < 4; pass++) {
        for (i = 0; i < srvCount && sideCount < SIDE_ROWS; i++) {
            if (Srv_Pass(&srvList[i]) && (Fav_Find(srvList[i].s.addr) >= 0) == (pass < 2) && (srvList[i].s.players > 0) == (pass % 2 == 0)) {
                sidePick[sideCount++] = i;
            }
        }
    }
}

static void Draw_SideServers(float y) {
    float x = SIDE_X, w = SIDE_W;
    int i, n;

    World_Want(300000);
    Srv_Build();
    Ping_Want(300000);
    Side_Pick();
    n = (int)((PLAY_Y - 52.0f - y + SIDE_GAP) / (SIDE_ROW_H + SIDE_GAP));
    n = SDL_min(n, sideCount);
    if (n > 0 && !waveServers) {
        waveServers = true;
        waveSide.at = Anim_Now();
    }
    waveSide.top = y;
    waveNow = &waveSide;
    for (i = 0; i < n; i++) {
        float ry = y + (float)i * (SIDE_ROW_H + SIDE_GAP);

        Button_Set(BTN_SIDE_0 + i, x, ry, w, SIDE_ROW_H, true);
        Side_Row(&srvList[sidePick[i]], x, ry, w, heat[BTN_SIDE_0 + i]);
    }
    waveNow = NULL;
}

static void Draw_Status(void);

static void Draw_Renderer(void) {
    static const char* const names[2] = {"Vulkan", "OpenGL"};
    float seg[2], w, x, y = PLAY_Y + (PLAY_H - BOX_BTN_H) * 0.5f, h = BOX_BTN_H - 8.0f;
    bool missing = SDL_GetAtomicInt(&vulkanState) == VULKAN_MISSING, vulkan = Renderer_Vulkan();
    int i;

    Button_Set(BTN_REND_0, 0.0f, 0.0f, 0.0f, 0.0f, false);
    Button_Set(BTN_REND_1, 0.0f, 0.0f, 0.0f, 0.0f, false);
    if (!Renderer_Shown()) {
        return;
    }
    for (i = 0; i < 2; i++) {
        seg[i] = Caps_Width(FONT_BOXBTN, names[i], TRACK_BUTTON) + 36.0f;
    }
    w = seg[0] + seg[1] + 8.0f;
    x = SIDE_X - 16.0f - w;
    Draw_Round(x, y, w, BOX_BTN_H, BUTTON_R, COL_P3);
    x += 4.0f;
    for (i = 0; i < 2; i++) {
        bool on = (i == 0) == vulkan, ready = !on && (i == 1 || !missing);
        float hot = ready ? heat[BTN_REND_0 + i] : 0.0f;

        Button_Set(BTN_REND_0 + i, x, y + 4.0f, seg[i], h, ready);
        if (on) {
            Draw_Round(x, y + 4.0f, seg[i], h, ITEM_R, COL_WHITE);
        } else if (hot > 0.0f) {
            Draw_Round(x, y + 4.0f, seg[i], h, ITEM_R, Col_Alpha(COL_P4, hot));
        }
        Draw_Caps(FONT_BOXBTN, x + 18.0f, y + BOX_BTN_H * 0.5f, on ? COL_INK : i == 0 && missing ? COL_W40 : Col_Mix(COL_W70, COL_WHITE, hot),
                  names[i], TRACK_BUTTON);
        x += seg[i];
    }
}

static void Draw_Card(void) {
    char work[64];
    float x = SIDE_X, row = BODY_TOP + 32.0f;
    bool busy = Update_Busy(), ready = Play_Ready(), steam = steamMissing && !busy;

    if (gameFound) {
        Draw_SideHead();
    }

    if (busy) {
        if (SDL_GetAtomicInt(&jobPhase) == PHASE_DOWNLOAD) {
            SDL_snprintf(work, sizeof(work), T(TXT_DOWNLOADING), (int)(Job_Done() * 100.0f));
        } else {
            SDL_strlcpy(work, T(TXT_INSTALLING), sizeof(work));
        }
    }

    if (!busy) {
        if (install.fail != FAIL_NONE) {
            Draw_Row(x, row, COL_MAL, COL_WHITE, T(TXT_FAIL_FOLDER + install.fail - 1), SIDE_W);
            row += 36.0f;
        }
        if (gameFound && vulkanFound && SDL_GetAtomicInt(&vulkanState) == VULKAN_MISSING) {
            Draw_Round(x, row - 4.0f, 8.0f, 8.0f, 4.0f, COL_DOT);
            row = Draw_Para(FONT_TEXT, x + 18.0f, row - 12.0f, SIDE_W - 18.0f, 24.0f, COL_W70, T(TXT_NO_VULKAN)) + 24.0f;
        }
        if (License_No()) {
            Draw_Round(x, row - 4.0f, 8.0f, 8.0f, 4.0f, COL_MAL);
            row = Draw_Para(FONT_TEXT, x + 18.0f, row - 12.0f, SIDE_W - 18.0f, 24.0f, COL_WHITE, T(TXT_NO_LICENSE)) + 24.0f;
        }
    }
    if (serversLoaded && gameFound) {
        Draw_SideServers(row - 18.0f);
    } else if (gameFound) {
        Draw_Text(FONT_SMALL, x, Text_Mid(FONT_SMALL, row), COL_W70, Text_Fit(FONT_SMALL, T(serversFailed ? TXT_SERVERS_FAILED : TXT_SERVERS_LOADING), SIDE_W), -1);
    }

    Draw_Status();
    Draw_Renderer();
    if (steamLaunch && !busy) {
        Draw_Big(BTN_PLAY, T(TXT_PLAY_STEAM), ready, steamMissing ? 0.35f : 0.8f, T(TXT_STEAM_OPENING), NULL);
        return;
    }
    if (License_No() && !busy) {
        Draw_Big(BTN_PLAY, T(TXT_LICENSE_BUY), ready, 0.0f, NULL, &iconSteam);
        return;
    }
    Draw_Big(BTN_PLAY, T(steam ? TXT_PLAY_STEAM : TXT_PLAY), ready, busy ? Job_Done() : 0.0f, busy ? work : NULL, steam ? &iconSteam : NULL);
}

static void Draw_Status(void) {
    char line[96];
    int state = SDL_GetAtomicInt(&checkState);
    float x = SIDE_X, mid = PLAY_Y - 26.0f;

    Button_Set(BTN_UPDATE, 0.0f, 0.0f, 0.0f, 0.0f, false);
    Button_Set(BTN_CRASH, 0.0f, 0.0f, 0.0f, 0.0f, false);
    if (!gameFound || install.active || setup.step != STEP_NONE || Update_Busy() || steamLaunch) {
        return;
    }
    if (crashAt && !Game_Open()) {
        float tw = Text_Width(FONT_BODY, T(TXT_CRASH_NOTICE), -1), w = tw + Text_Width(FONT_SMALLB, T(TXT_CRASH_REPORT), -1) + 42.0f;

        Button_Set(BTN_CRASH, x, mid - 15.0f, w, 30.0f, true);
        Draw_Round(x, mid - 15.0f, w, 30.0f, ITEM_R, Col_Mix(COL_P3, COL_P4, heat[BTN_CRASH]));
        Draw_Text(FONT_BODY, x + 14.0f, Text_Mid(FONT_BODY, mid), COL_W85, T(TXT_CRASH_NOTICE), -1);
        Draw_Text(FONT_SMALLB, x + 28.0f + tw, Text_Mid(FONT_SMALLB, mid), COL_WHITE, T(TXT_CRASH_REPORT), -1);
        return;
    }
    if (state == CHECK_DONE && updateAvailable && Game_Open()) {
        SDL_snprintf(line, sizeof(line), T(SDL_strstr(latestVersion, "-preview-") ? TXT_UPDATE_ON_CLOSE_BETA : TXT_UPDATE_ON_CLOSE),
                     latestVersion);
        Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, mid), COL_W70, line, -1);
        return;
    }
    if (state == CHECK_DONE && updateAvailable) {
        float w;

        SDL_snprintf(line, sizeof(line), T(SDL_strstr(latestVersion, "-preview-") ? TXT_PATCH_OUT_BETA : TXT_PATCH_OUT), latestVersion);
        w = Text_Width(FONT_BODY, line, -1) + 28.0f;
        Button_Set(BTN_UPDATE, x, mid - 15.0f, w, 30.0f, true);
        Draw_Round(x, mid - 15.0f, w, 30.0f, ITEM_R, Col_Mix(COL_P3, COL_P4, heat[BTN_UPDATE]));
        Draw_Text(FONT_BODY, x + 14.0f, Text_Mid(FONT_BODY, mid), COL_WHITE, line, -1);
        return;
    }
    Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, mid), COL_W70, T(state == CHECK_RUNNING ? TXT_CHECKING : state == CHECK_FAILED ? TXT_CHECK_FAILED : TXT_UPTODATE), -1);
}

static void Draw_Path(float x, float y, float width, Uint32 rgba, const char* path) {
    char shown[1024];
    const char* p = shown;
    float dots = Text_Width(FONT_BODY, "...", -1);
#ifdef _WIN32
    char* c;
#endif

    SDL_strlcpy(shown, path, sizeof(shown));
#ifdef _WIN32
    for (c = shown; *c; c++) {
        if (*c == '/') {
            *c = '\\';
        }
    }
#endif
    if (Text_Width(FONT_BODY, shown, -1) <= width) {
        Draw_Text(FONT_BODY, x, y, rgba, shown, -1);
        return;
    }
    while (*p && (Text_Width(FONT_BODY, p, -1) > width - dots || (*p != '\\' && *p != '/'))) {
        Text_Next(&p);
    }
    Draw_Text(FONT_BODY, x, y, rgba, "...", -1);
    Draw_Text(FONT_BODY, x + dots, y, rgba, p, -1);
}

static void Size_Text(Sint64 bytes, char* out, size_t size) {
    double mb = (double)bytes / 1048576.0;

    if (mb >= 1024.0) {
        SDL_snprintf(out, size, "%.1f GB", mb / 1024.0);
    } else if (mb >= 10.0) {
        SDL_snprintf(out, size, "%.0f MB", mb);
    } else {
        SDL_snprintf(out, size, "%.1f MB", mb);
    }
}

static void Draw_Check(int index, float x, float y, float w, bool on, const char* label, const char* detail) {
    Button_Set(index, x, y, w, 44.0f, true);
    if (heat[index] > 0.0f) {
        Draw_Round(x, y, w, 44.0f, ROW_R, Col_Alpha(COL_P3, heat[index]));
    }
    if (on) {
        Draw_Round(x + 12.0f, y + 11.0f, 22.0f, 22.0f, 6.0f, COL_WHITE);
        Draw_Spin(&iconCheck, x + 15.0f, y + 14.0f, 0.0f, COL_INK);
    } else {
        Draw_Round(x + 12.0f, y + 11.0f, 22.0f, 22.0f, 6.0f, COL_P1);
        Draw_RoundLine(x + 12.0f, y + 11.0f, 22.0f, 22.0f, 6.0f, COL_W40);
    }
    Draw_Text(FONT_HEAD, x + 48.0f, Text_Mid(FONT_HEAD, y + 22.0f), COL_WHITE, label, -1);
    Draw_Text(FONT_TEXT, x + 62.0f + Text_Width(FONT_HEAD, label, -1), Text_Mid(FONT_TEXT, y + 22.0f), COL_W70, detail, -1);
}

static bool Instance_Take(void) {
    Uint32 hash = 2166136261u;
    const char* p;
    char name[128];

    for (p = basePath; *p; p++) {
        hash = (hash ^ (Uint32)SDL_tolower((unsigned char)*p)) * 16777619u;
    }
#ifdef _WIN32
    {
        wchar_t wide[128];
        DWORD got;

        SDL_snprintf(name, sizeof(name), "Local\\quakezero-launcher-%08x", hash);
        if (!MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 128)) {
            return true;
        }
        instanceLock = CreateMutexW(NULL, FALSE, wide);
        if (!instanceLock) {
            return true;
        }
        got = WaitForSingleObject(instanceLock, waitLock ? 15000 : 0);
        if (got == WAIT_OBJECT_0 || got == WAIT_ABANDONED) {
            return true;
        }
        {
            HWND other = FindWindowW(NULL, L"Quake Zero Launcher");

            if (other) {
                if (IsIconic(other)) {
                    ShowWindow(other, SW_RESTORE);
                } else if (!IsWindowVisible(other)) {
                    ShowWindow(other, SW_SHOW);
                }
                SetForegroundWindow(other);
            }
        }
        return false;
    }
#else
    {
        int i;

        SDL_snprintf(name, sizeof(name), "/tmp/quakezero-launcher-%u-%08x.lock", (unsigned)getuid(), hash);
        instanceLock = open(name, O_RDWR | O_CREAT, 0600);
        if (instanceLock < 0) {
            return true;
        }
        for (i = 0;; i++) {
            if (flock(instanceLock, LOCK_EX | LOCK_NB) == 0) {
                return true;
            }
            if (!waitLock || i >= 300) {
                return false;
            }
            SDL_Delay(50);
        }
    }
#endif
}

static float Step_Ease(void) {
    float t = 1.0f - stepHeat;

    return 1.0f - t * t * t * t * t;
}

static void Slide_Begin(float x, float fade) {
    SDL_Rect clip;

    if (stepHeat >= 1.0f || !stepDir) {
        return;
    }
    slideX = x;
    slideFade = fade;
    clip.x = (int)(COL_X * uiScale);
    clip.y = (int)(PANEL_Y * uiScale);
    clip.w = (int)(COL_W * uiScale);
    clip.h = (int)((UI_H - PANEL_Y) * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    slideClip = true;
}

static void Slide_End(void) {
    if (slideClip) {
        SDL_SetRenderClipRect(renderer, NULL);
        slideClip = false;
    }
    slideX = 0.0f;
    slideFade = 1.0f;
}

static int Step_Index(int step) {
    return step == STEP_NONE ? 0 : step == STEP_FILES ? 1 : step == STEP_PREFS ? 3 : 2;
}

static void Draw_StepMark(float x, float y, float size, int number, int at) {
    char num[4];
    float r = size * 0.5f;

    if (number == at) {
        Draw_Round(x, y, size, size, r, COL_WHITE);
    } else {
        Draw_Round(x, y, size, size, r, COL_P1);
        Draw_RoundLine(x, y, size, size, r, number < at ? COL_WHITE : COL_W40);
    }
    if (number < at) {
        Draw_Spin(&iconCheck, x + r - CHECK_ICON * 0.5f, y + r - CHECK_ICON * 0.5f, 0.0f, COL_WHITE);
        return;
    }
    SDL_snprintf(num, sizeof(num), "%d", number + 1);
    Draw_Text(FONT_HEAD, x + (size - Text_Width(FONT_HEAD, num, -1)) * 0.5f, Text_Mid(FONT_HEAD, y + r), number == at ? COL_INK : COL_W85, num, -1);
}

static void Draw_Guide(float x, float y, float w, int active) {
    int i;

    for (i = 0; i < GUIDE_STEPS; i++, y += GUIDE_ROW) {
        Draw_StepMark(x, y + 4.0f, 28.0f, i, active);
        Draw_Text(FONT_HEAD, x + 44.0f, Text_Mid(FONT_HEAD, y + 9.0f), COL_WHITE, T(TXT_GUIDE_GET + i * 2), -1);
        Draw_Text(FONT_BODY, x + 44.0f, Text_Mid(FONT_BODY, y + 32.0f), COL_W70, Text_Fit(FONT_BODY, T(TXT_GUIDE_GET_DETAIL + i * 2), w - 44.0f), -1);
    }
}

static void Draw_PakExample(float x, float bottom, float w) {
    float y = bottom - PAK_BOX_H;

    Draw_Text(FONT_BODY, x, Text_Mid(FONT_BODY, y + 10.0f), COL_W70, T(TXT_PAK_EXAMPLE), -1);
    y += 28.0f;
    Draw_Round(x, y, w, 76.0f, ROW_R, COL_P3);
    Draw_Path(x + 14.0f, y + 12.0f, w - 28.0f, COL_W70, PAK_EXAMPLE);
    Draw_Round(x + 16.0f, y + 44.0f, 14.0f, 18.0f, 3.0f, COL_W85);
    Draw_Text(FONT_HEAD, x + 40.0f, Text_Mid(FONT_HEAD, y + 53.0f), COL_WHITE, "pak00.pk3", -1);
    Draw_Para(FONT_BODY, x, y + 88.0f, w, 25.0f, COL_W70, T(TXT_PAK_STEAM));
}

static float Second_Width(const char* text) {
    return Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 48.0f;
}

static void Draw_Second(int index, float x, float y, float h, const char* text, bool ready) {
    float w = Second_Width(text), hot = ready ? heat[index] : 0.0f;

    Button_Set(index, x, y, w, h, ready);
    Draw_Round(x, y, w, h, BUTTON_R, Col_Mix(COL_P3, COL_P4, hot));
    Draw_Caps(FONT_BOXBTN, x + 24.0f, y + h * 0.5f, ready ? Col_Mix(COL_W85, COL_WHITE, hot) : COL_W40, text, TRACK_BUTTON);
}

static float Draw_PathRow(int index, float x, float y, float w, const char* path, const char* button, bool ready) {
    float bw = Second_Width(button), fw = w - bw - 10.0f;

    Draw_Round(x, y, fw, FIELD_H, ROW_R, COL_P2);
    Draw_Path(x + 14.0f, Text_Mid(FONT_BODY, y + FIELD_H * 0.5f), fw - 28.0f, COL_WHITE, path);
    Draw_Second(index, x + w - bw, y, FIELD_H, button, ready);
    return y + FIELD_H;
}

static bool Setup_Body(int step, bool scanning, const char** next, const char** alt, const char** note) {
    char line[256], size[32];
    float x = IN_X, w = TEXT_W, y;
    int i;

    *next = *alt = *note = NULL;
    y = Draw_Title(NULL, T(TXT_TITLE_FILES + step - 1));
    if (scanning) {
        Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_SCANNING));
        return false;
    }
    switch (step) {
        case STEP_FILES:
            if (setup.found) {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_FILES_FOUND));
                y = Draw_PathRow(BTN_ALT, x, y + 12.0f, w, setup.pak, T(TXT_CHOOSE_OTHER), SDL_GetAtomicInt(&jobRun) != RUN_BUSY);
                *note = T(setup.canLink ? TXT_FILES_SAFE : TXT_PAK_COPY);
                *next = T(TXT_NEXT);
            } else {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_FILES_MISSING));
                y = Draw_Para(FONT_TEXT, x, y + 12.0f, w, 28.0f, COL_W70, T(TXT_FILES_HOW));
                Draw_PakExample(SIDE_X, BODY_TOP + 30.0f + PAK_BOX_H, SIDE_W);
                *next = T(TXT_FIND_PAK);
                *alt = T(TXT_SEARCH_AGAIN);
            }
            if (setup.wrongFile) {
                *note = T(TXT_WRONG_FILE);
            }
            if (setup.failed) {
                *note = T(TXT_PAK_FAILED);
            }
            break;
        case STEP_SETTINGS:
            if (!setup.count[KIND_CONFIG] && !setup.count[KIND_HUD]) {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_NO_SETTINGS));
                *next = T(TXT_NEXT);
                break;
            }
            y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_SETTINGS_INTRO)) + 12.0f;
            for (i = KIND_CONFIG; i <= KIND_HUD; i++) {
                if (setup.count[i]) {
                    SDL_snprintf(line, sizeof(line), T(setup.count[i] == 1 ? TXT_FILE_ONE : TXT_FILE_MANY), setup.count[i]);
                    Draw_Check(BTN_OPT_A + i, x - 12.0f, y, w + 24.0f, setup.want[i], T(i == KIND_CONFIG ? TXT_CONFIG : TXT_HUD), line);
                    y += 48.0f;
                }
            }
            *note = T(setup.failed ? TXT_FILES_FAILED : TXT_UNCHANGED);
            if (Setup_Wants(KIND_CONFIG) || Setup_Wants(KIND_HUD)) {
                *next = T(TXT_IMPORT);
                *alt = T(TXT_SKIP);
            } else {
                *next = T(TXT_NEXT);
            }
            break;
        case STEP_PREFS:
            y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_PREFS_INTRO)) + 12.0f;
#ifdef _WIN32
            {
                float half = (w + 24.0f) * 0.5f;

                Draw_Check(BTN_OPT_A, x - 12.0f, y, half - 6.0f, prefShortcut, T(TXT_SHORTCUT), "");
                Draw_Check(BTN_OPT_D, x - 6.0f + half, y, half - 6.0f, prefDemos, T(TXT_DEMOS_OPEN), "");
                Draw_Check(BTN_OPT_B, x - 12.0f, y + 48.0f, half - 6.0f, prefStartup, T(TXT_STARTUP), "");
                Draw_Check(BTN_OPT_C, x - 6.0f + half, y + 48.0f, half - 6.0f, prefBeta, T(TXT_BETA), "");
                y += 96.0f;
            }
#else
            Draw_Check(BTN_OPT_A, x - 12.0f, y, w + 24.0f, prefShortcut, T(TXT_SHORTCUT), "");
            Draw_Check(BTN_OPT_B, x - 12.0f, y + 48.0f, w + 24.0f, prefStartup, T(TXT_STARTUP), "");
            Draw_Check(BTN_OPT_C, x - 12.0f, y + 96.0f, w + 24.0f, prefBeta, T(TXT_BETA), "");
            y += 144.0f;
#endif
            *next = T(TXT_FINISH);
            break;
        default:
            if (setup.count[KIND_DEMOS]) {
                Size_Text(setup.bytes[KIND_DEMOS], size, sizeof(size));
                SDL_snprintf(line, sizeof(line), T(setup.count[KIND_DEMOS] == 1 ? TXT_DEMO_ONE : TXT_DEMO_MANY), setup.count[KIND_DEMOS], size);
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, line);
            } else {
                y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_NO_DEMOS));
            }
            if (setup.user[0]) {
                Draw_Check(BTN_OPT_A, x - 12.0f, y + 12.0f, w + 24.0f, setup.share, T(TXT_SHARE), "");
                y += 60.0f;
            }
            if (!setup.share && !setup.count[KIND_DEMOS]) {
                *next = T(TXT_NEXT);
                break;
            }
            if (setup.share) {
                *note = T(setup.failed ? TXT_SHARE_FAILED : TXT_SHARE_NOTE);
            } else {
                *note = T(setup.failed ? TXT_DEMOS_FAILED : setup.canLink ? TXT_NO_SPACE : TXT_DEMOS_COPY);
            }
            *next = T(setup.share ? TXT_SHARE_GO : TXT_IMPORT);
            *alt = T(TXT_SKIP);
            break;
    }
    setupBodyEnd = y;
    return true;
}

static void Setup_Note(const char* note) {
    if (note) {
        Draw_Para(FONT_BODY, IN_X, setupBodyEnd + 18.0f, TEXT_W, 25.0f, setup.failed || setup.wrongFile ? COL_WHITE : COL_W70, note);
    }
}

static void Draw_Setup(void) {
    char work[64];
    int run = SDL_GetAtomicInt(&jobRun);
    bool scanning = run == RUN_BUSY && jobKind == JOB_SCAN;
    bool working = run == RUN_BUSY && !scanning;
    float gap = (SIDE_W - MARK_HEAD * GUIDE_STEPS) / (GUIDE_STEPS - 1), by = PANEL_Y + (HEAD_H - MARK_HEAD) * 0.5f;
    float ease = Step_Ease(), fade = SDL_min(1.0f, stepHeat * 5.0f);
    int at = Step_Index(setup.step), from = Step_Index(stepFrom);
    const char* next;
    const char* alt;
    const char* note;
    int i;

    Buttons_Hide(BTN_PLAY, BTN_OPT_D);
    for (i = 0; i < GUIDE_STEPS; i++) {
        float bx = SIDE_X + (MARK_HEAD + gap) * (float)i;

        if (i < GUIDE_STEPS - 1) {
            float lx = bx + MARK_HEAD + 8.0f, lw = gap - 16.0f, fill = i < at ? 1.0f : 0.0f;

            if (stepHeat < 1.0f && stepDir && from != at && i == (stepDir > 0 ? at - 1 : at)) {
                fill = stepDir > 0 ? ease : 1.0f - ease;
            }
            Draw_Rect(lx, by + MARK_HEAD * 0.5f - 1.0f, lw, 2.0f, COL_DOT);
            if (fill > 0.0f) {
                Draw_Rect(lx, by + MARK_HEAD * 0.5f - 1.0f, lw * fill, 2.0f, COL_WHITE);
            }
        }
        Draw_StepMark(bx, by, MARK_HEAD, i, at);
    }
    if (stepHeat < 1.0f && fade < 1.0f && stepDir && stepFrom != STEP_NONE && stepFrom != setup.step) {
        button_t keep[BTN_COUNT];

        SDL_memcpy(keep, buttons, sizeof(keep));
        Slide_Begin(-(float)stepDir * 100.0f * ease, 1.0f - fade);
        Setup_Body(stepFrom, false, &next, &alt, &note);
        Setup_Note(note);
        SDL_memcpy(buttons, keep, sizeof(keep));
    }
    Slide_Begin((float)stepDir * 100.0f * (1.0f - ease), fade);
    if (!Setup_Body(setup.step, scanning, &next, &alt, &note)) {
        Slide_End();
        return;
    }
    if (working) {
        Slide_End();
        SDL_snprintf(work, sizeof(work), T(TXT_WORKING), (int)(Job_Done() * 100.0f));
        Draw_Big(BTN_NEXT, next, false, Job_Done(), work, NULL);
        Buttons_Hide(BTN_NEXT, BTN_OPT_D);
        return;
    }
    Setup_Note(note);
    Slide_End();
    Draw_Big(BTN_NEXT, next, true, 0.0f, NULL, NULL);
    if (alt) {
        Draw_Second(BTN_ALT, SIDE_X - 12.0f - Second_Width(alt), PLAY_Y, PLAY_H, alt, true);
    }
    if (setup.step > STEP_FILES) {
        Draw_Second(BTN_BACK, IN_X, PLAY_Y, PLAY_H, T(TXT_BACK), true);
    }
}

static void Draw_Install(void) {
    char line[128];
    float x = IN_X, w = TEXT_W, y;
    bool busy = SDL_GetAtomicInt(&jobRun) == RUN_BUSY || install.done;
    const char* note;

    Buttons_Hide(BTN_PLAY, BTN_OPT_D);
    note = install.fail != FAIL_NONE ? T(TXT_FAIL_FOLDER + install.fail - 1) : install.adopt ? T(TXT_ADOPT) : Local_Fresh() ? T(TXT_FROM_FILE) : NULL;
    y = Draw_Title(NULL, T(TXT_INSTALL_TITLE));
    if (!install.adopt) {
        Draw_Guide(SIDE_X, BODY_TOP + 30.0f, SIDE_W, 0);
    }
    y = Draw_Para(FONT_TEXT, x, y, w, 28.0f, COL_W85, T(TXT_INSTALL_WHERE));
    y = Draw_PathRow(BTN_ALT, x, y + 12.0f, w, install.dir, T(TXT_CHANGE_FOLDER), !busy);
    if (busy) {
        float done = install.done ? 1.0f : Job_Done();

        if (!install.done && SDL_GetAtomicInt(&jobPhase) == PHASE_DOWNLOAD) {
            SDL_snprintf(line, sizeof(line), T(TXT_DOWNLOADING), (int)(done * 100.0f));
        } else {
            SDL_strlcpy(line, T(TXT_INSTALLING), sizeof(line));
        }
        Draw_Big(BTN_NEXT, T(TXT_INSTALL), false, done, line, NULL);
        return;
    }
    if (note) {
        Draw_Para(FONT_BODY, x, y + 18.0f, w, 25.0f, install.fail != FAIL_NONE ? COL_WHITE : COL_W70, note);
    }
    Draw_Big(BTN_NEXT, T(TXT_INSTALL), true, 0.0f, NULL, NULL);
}

static void Draw_Options(void) {
    static const int labels[OPTS_ROWS] = {TXT_OPEN_FOLDER, TXT_RUN_SETUP, TXT_REPAIR, TXT_CHECK_NOW, TXT_OPT_COMMANDS, TXT_REPORT_MENU, TXT_BETA, TXT_AUTO_UPDATE, TXT_STARTUP, TXT_TRAY_GAME,
#ifdef _WIN32
                                          TXT_DEMOS_OPEN, TXT_QL_NAME
#endif
    };
    float open = optsHeat * optsHeat * (3.0f - 2.0f * optsHeat);
    float drop = (open - 1.0f) * 6.0f;
    bool armed;
    int i;

    if (!optsOpen || (setupArmed && SDL_GetTicks() - setupArmed > 4000)) {
        setupArmed = 0;
    }
    armed = setupArmed != 0;
    for (i = 0; i < OPTS_ROWS; i++) {
        float y = OPTS_Y + MENU_PAD + OPTS_ROW * (float)i + (i >= OPTS_ACTIONS ? OPTS_GAP : 0.0f);

        Button_Set(BTN_MENU_0 + i, OPTS_X + MENU_PAD, y, OPTS_W - MENU_PAD * 2.0f, OPTS_ROW, optsOpen);
    }
    if (open <= 0.0f) {
        return;
    }
    Draw_Shadow(OPTS_X, OPTS_Y + drop, OPTS_W, OPTS_H, BUTTON_R, open);
    Draw_Round(OPTS_X - 1.0f, OPTS_Y + drop - 1.0f, OPTS_W + 2.0f, OPTS_H + 2.0f, BUTTON_R + 1.0f, Col_Alpha(COL_RING, open));
    Draw_Round(OPTS_X, OPTS_Y + drop, OPTS_W, OPTS_H, BUTTON_R, Col_Alpha(COL_P3, open));
    Draw_Rect(OPTS_X + MENU_PAD + 10.0f, OPTS_Y + drop + MENU_PAD + OPTS_ROW * (float)OPTS_ACTIONS + OPTS_GAP * 0.5f, OPTS_W - MENU_PAD * 2.0f - 20.0f, 1.0f,
              Col_Alpha(COL_LINE, open));
    for (i = 0; i < OPTS_ROWS; i++) {
        const button_t* b = &buttons[BTN_MENU_0 + i];
        float mid = b->y + drop + b->h * 0.5f, hot = heat[BTN_MENU_0 + i];
        bool on = i == 6 ? betaChannel : i == 7 ? autoUpdateOn : i == 8 ? startupOn : i == 9 ? trayOnGame : i == 10 ? demosOn : i == 11 ? qlNameOn : false;

        if (hot > 0.0f) {
            Draw_Round(b->x, b->y + drop, b->w, b->h, ITEM_R, Col_Alpha(COL_P4, open * hot));
        }
        Draw_Text(FONT_TEXT, b->x + 14.0f, Text_Mid(FONT_TEXT, mid), Col_Alpha(on || (armed && i == 1) ? COL_WHITE : Col_Mix(COL_W70, COL_WHITE, hot), open),
                  T(armed && i == 1 ? TXT_SETUP_CONFIRM : labels[i]), -1);
        if (i >= OPTS_ACTIONS) {
            float sw = 30.0f, sh = 18.0f, sx = b->x + b->w - 14.0f - sw, sy = mid - sh * 0.5f;

            Draw_Round(sx, sy, sw, sh, sh * 0.5f, Col_Alpha(on ? COL_WHITE : COL_P4, open));
            Draw_Round(on ? sx + sw - sh + 3.0f : sx + 3.0f, sy + 3.0f, sh - 6.0f, sh - 6.0f, (sh - 6.0f) * 0.5f, Col_Alpha(on ? COL_INK : COL_W70, open));
        }
    }
}

static void Draw_Languages(void) {
    float open = langHeat * langHeat * (3.0f - 2.0f * langHeat);
    float drop = (open - 1.0f) * 6.0f;
    int i;

    for (i = 0; i < LANG_COUNT; i++) {
        Button_Set(BTN_LANG_0 + i, LANG_X + MENU_PAD, OPTS_Y + MENU_PAD + OPTS_ROW * (float)i, LANG_W - MENU_PAD * 2.0f, OPTS_ROW, langOpen);
    }
    if (open <= 0.0f) {
        return;
    }
    Draw_Shadow(LANG_X, OPTS_Y + drop, LANG_W, LANG_H, BUTTON_R, open);
    Draw_Round(LANG_X - 1.0f, OPTS_Y + drop - 1.0f, LANG_W + 2.0f, LANG_H + 2.0f, BUTTON_R + 1.0f, Col_Alpha(COL_RING, open));
    Draw_Round(LANG_X, OPTS_Y + drop, LANG_W, LANG_H, BUTTON_R, Col_Alpha(COL_P3, open));
    for (i = 0; i < LANG_COUNT; i++) {
        const button_t* b = &buttons[BTN_LANG_0 + i];
        float mid = b->y + drop + b->h * 0.5f, hot = heat[BTN_LANG_0 + i];

        if (hot > 0.0f) {
            Draw_Round(b->x, b->y + drop, b->w, b->h, ITEM_R, Col_Alpha(COL_P4, open * hot));
        }
        Draw_Image(&langFlags[i], b->x + 12.0f, mid - FLAG_SIDE * 0.5f, FLAG_SIDE, FLAG_SIDE, open);
        Draw_Text(FONT_TEXT, b->x + 22.0f + FLAG_SIDE, Text_Mid(FONT_TEXT, mid), Col_Alpha(i == lang ? COL_WHITE : Col_Mix(COL_W70, COL_WHITE, hot), open),
                  textsLang[i][TXT_LANG_NAME], -1);
        if (i == lang) {
            Draw_Spin(&iconCheck, b->x + b->w - 14.0f - CHECK_ICON, mid - CHECK_ICON * 0.5f, 0.0f, Col_Alpha(COL_WHITE, open));
        }
    }
}

static float Button_Width(const char* text) {
    return Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 40.0f;
}

static float Draw_Button(int index, float x, float y, const char* text, bool primary, bool ready) {
    float w = Button_Width(text), hot = ready ? heat[index] : 0.0f;
    Uint32 fill = primary ? (ready ? Col_Mix(COL_WHITE, COL_PURE, hot) : COL_P3) : Col_Mix(COL_P3, COL_P4, hot);

    Button_Set(index, x, y, w, BOX_BTN_H, ready);
    Draw_Round(x, y, w, BOX_BTN_H, BUTTON_R, fill);
    Draw_Caps(FONT_BOXBTN, x + 20.0f, y + BOX_BTN_H * 0.5f, primary && ready ? COL_INK : COL_W85, text, TRACK_BUTTON);
    return w;
}

static Uint32 Col_Hue(const char* name) {
    float c = (1.0f - SDL_fabsf(2.0f * 0.22f - 1.0f)) * 0.32f, m = 0.22f - c * 0.5f, h, x, r, g, b;
    unsigned hue = 0;
    int k;

    for (; *name; name++) {
        hue = (hue * 31u + (unsigned char)*name) % 360u;
    }
    h = (float)hue / 60.0f;
    x = c * (1.0f - SDL_fabsf(SDL_fmodf(h, 2.0f) - 1.0f));
    k = (int)h;
    r = k == 0 || k == 5 ? c : k == 1 || k == 4 ? x : 0.0f;
    g = k == 1 || k == 2 ? c : k == 0 || k == 3 ? x : 0.0f;
    b = k == 3 || k == 4 ? c : k == 2 || k == 5 ? x : 0.0f;
    return ((Uint32)((r + m) * 255.0f + 0.5f) << 24) | ((Uint32)((g + m) * 255.0f + 0.5f) << 16) | ((Uint32)((b + m) * 255.0f + 0.5f) << 8) | 0xFFu;
}

static float Player_Badges(const player_t* pl, float x, float mid) {
    char key[sizeof(pics[0].key)], initial[2] = {'?', '\0'};
    const pic_t* pic;
    const char* c;

    SDL_snprintf(key, sizeof(key), "a:%s", pl->avatar);
    pic = pl->avatar[0] ? Pic_Find(key) : NULL;
    if (pic && pic->img.tex) {
        Draw_RoundImage(&pic->img, x, mid - 12.0f, 24.0f, 24.0f, 6.0f, Col_Gray(1.0f, pic->heat));
    } else {
        for (c = pl->name; *c; c++) {
            if (SDL_isalnum((unsigned char)*c)) {
                initial[0] = (char)SDL_toupper((unsigned char)*c);
                break;
            }
        }
        Draw_Round(x, mid - 12.0f, 24.0f, 24.0f, 6.0f, Col_Hue(pl->name));
        Draw_Text(FONT_TINY, x + (24.0f - Text_Width(FONT_TINY, initial, -1)) * 0.5f, Text_Mid(FONT_TINY, mid), Col_Alpha(COL_WHITE, 0.7f), initial, -1);
    }
    x += 32.0f;
    if (pl->country[0]) {
        SDL_snprintf(key, sizeof(key), "f:%s", pl->country);
        pic = Pic_Find(key);
        if (pic && pic->img.tex) {
            Draw_Image(&pic->img, x, mid - FLAG_SIDE * 0.5f, FLAG_SIDE, FLAG_SIDE, pic->heat);
            x += FLAG_SIDE + 8.0f;
        }
    }
    if (pl->clan) {
        SDL_snprintf(key, sizeof(key), "c:%s", pl->clanPic[0] ? pl->clanPic : CLAN_DEFAULT);
        pic = Pic_Find(key);
        Draw_Round(x, mid - 7.0f, 28.0f, 14.0f, 4.0f, COL_P3);
        if (pic && pic->img.tex) {
            Draw_RoundImage(&pic->img, x, mid - 7.0f, 28.0f, 14.0f, 4.0f, Col_Gray(1.0f, pic->heat));
        } else if (pic && pic->done) {
            const char* tag = Text_Fit(FONT_TINY, Text_Upper(pl->clanTag), 24.0f);

            Draw_Text(FONT_TINY, x + (28.0f - Text_Width(FONT_TINY, tag, -1)) * 0.5f, Text_Mid(FONT_TINY, mid), COL_W85, tag, -1);
        }
        x += 36.0f;
    }
    return x;
}

static float Box_List(float x, float y, float w, int which, bool draw) {
    static const int titles[4] = {TXT_COL_PLAYERS, TXT_RED_TEAM, TXT_BLUE_TEAM, TXT_SPECTATORS};
    char num[16];
    float row = y + 30.0f;
    int i, n = 0;

    for (i = 0; i < liveCount; i++) {
        const player_t* pl = &livePlayers[i];

        if (which ? pl->team != which : pl->team == 3) {
            continue;
        }
        if (draw) {
            float mid = row + BOX_ROW * 0.5f, sw = 0.0f, nx, room, top = SDL_max(row, boxClipTop), bottom = SDL_min(row + BOX_ROW, boxClipBottom);
            bool can = pl->steamId[0] && boxOpen && bottom > top && Club_On();

            Button_Set(BTN_PLR_0 + i, x, top, w, bottom - top, can);
            if (can && heat[BTN_PLR_0 + i] > 0.0f) {
                Draw_Round(x, row + 2.0f, w, BOX_ROW - 4.0f, 6.0f, Col_Alpha(COL_P3, heat[BTN_PLR_0 + i]));
            }
            if (which != 3) {
                SDL_snprintf(num, sizeof(num), "%d", pl->score);
                sw = Text_Width(FONT_SV_SCORE, num, -1) + 12.0f;
                Draw_Text(FONT_SV_SCORE, x + w - 6.0f - sw + 12.0f, Text_Mid(FONT_SV_SCORE, mid), COL_WHITE, num, -1);
            }
            nx = Player_Badges(pl, x + 6.0f, mid);
            room = x + w - 6.0f - sw - nx - (pl->qz ? SEAL_ICON + 6.0f : 0.0f);
            nx += Draw_NameFit(FONT_SV_NAME, nx, mid, which == 3 ? COL_W70 : COL_WHITE, pl->raw, 0.5f, room);
            if (pl->qz) {
                Draw_Seal(nx + 6.0f, mid, SEAL_ICON);
            }
        }
        row += BOX_ROW;
        n++;
    }
    if (draw) {
        float mid = y + 12.0f, hx = x + 6.0f;

        if (which == 1 || which == 2) {
            Draw_Round(hx, mid - 5.0f, 10.0f, 10.0f, 2.0f, which == 1 ? COL_RED : COL_BLUE);
            hx += 18.0f;
        }
        Draw_Caps(FONT_SV_HEAD, hx, mid, COL_W70, T(titles[which]), 1.1f);
        SDL_snprintf(num, sizeof(num), "%d", n);
        Draw_Text(FONT_SV_HEAD, x + w - 6.0f - Text_Width(FONT_SV_HEAD, num, -1), Text_Mid(FONT_SV_HEAD, mid), COL_W70, num, -1);
    }
    return row;
}

static float Box_Body(float x, float y, float w, bool draw) {
    float top = y, half = (w - 24.0f) * 0.5f;
    int i, red = 0, blue = 0, spec = 0, play = 0;

    if (boxInvite && Fr_CanInvite()) {
        return Box_Invite(x, y, w, draw);
    }
    if (boxForeign && liveFailed) {
        return Box_Friends(x, y, w, draw);
    }
    if (!liveLoaded && !liveFailed) {
        if (draw) {
            for (i = 0; i < 2; i++) {
                float cx = x + 6.0f + (float)i * (half + 24.0f);
                int k;

                Draw_Round(cx, y + 6.0f, 90.0f, 12.0f, 6.0f, COL_P3);
                for (k = 0; k < 4; k++) {
                    float ky = y + 30.0f + (float)k * BOX_ROW + BOX_ROW * 0.5f;

                    Draw_Round(cx, ky - 12.0f, 24.0f, 24.0f, 6.0f, COL_P3);
                    Draw_Round(cx + 32.0f, ky - 6.0f, 90.0f + (float)((k * 31) % 60), 12.0f, 6.0f, COL_P3);
                }
            }
        }
        return 30.0f + 4.0f * BOX_ROW;
    }
    if (liveFailed) {
        return 8.0f;
    }
    for (i = 0; i < liveCount; i++) {
        int team = livePlayers[i].team;

        red += team == 1;
        blue += team == 2;
        spec += team == 3;
        play += team != 3;
    }
    if (!play && !spec) {
        if (draw) {
            const char* none = T(TXT_NOBODY);

            Draw_Text(FONT_SMALL, x + (w - Text_Width(FONT_SMALL, none, -1)) * 0.5f, Text_Mid(FONT_SMALL, y + 30.0f), COL_W70, none, -1);
        }
        return 56.0f;
    }
    if (Mode_Teams(boxServer.mode) && (red || blue)) {
        y = SDL_max(Box_List(x, y, half, 1, draw), Box_List(x + half + 24.0f, y, half, 2, draw));
    } else if (play) {
        y = Box_List(x, y, w, 0, draw);
    }
    if (spec) {
        y = Box_List(x, y > top ? y + 18.0f : y, w, 3, draw);
    }
    return y - top;
}

static void Score_Side(float center, float mid, int team, int score) {
    char num[16];
    float lw = 16.0f + Caps_Width(FONT_SV_HEAD, T(team == 1 ? TXT_RED_TEAM : TXT_BLUE_TEAM), 0.92f), nw;

    SDL_snprintf(num, sizeof(num), "%d", score);
    nw = Text_Width(FONT_SCORE, num, -1);
    Draw_Round(center - lw * 0.5f, mid - 40.5f, 9.0f, 9.0f, 2.0f, team == 1 ? COL_RED : COL_BLUE);
    Draw_Caps(FONT_SV_HEAD, center - lw * 0.5f + 16.0f, mid - 36.0f, COL_W85, T(team == 1 ? TXT_RED_TEAM : TXT_BLUE_TEAM), 0.92f);
    Draw_Text(FONT_SCORE, center - nw * 0.5f, Text_Mid(FONT_SCORE, mid), COL_WHITE, num, -1);
}

static void Box_Score(float cx, float mid) {
    char num[16];
    float dw = Text_Width(FONT_SCORE, "-", -1), aw, bw;

    SDL_snprintf(num, sizeof(num), "%d", liveScore[0]);
    aw = SDL_max(Text_Width(FONT_SCORE, num, -1), 16.0f + Caps_Width(FONT_SV_HEAD, T(TXT_RED_TEAM), 0.92f));
    SDL_snprintf(num, sizeof(num), "%d", liveScore[1]);
    bw = SDL_max(Text_Width(FONT_SCORE, num, -1), 16.0f + Caps_Width(FONT_SV_HEAD, T(TXT_BLUE_TEAM), 0.92f));
    Score_Side(cx - dw * 0.5f - 22.0f - aw * 0.5f, mid, 1, liveScore[0]);
    Draw_Text(FONT_SCORE, cx - dw * 0.5f, Text_Mid(FONT_SCORE, mid), Col_Alpha(COL_WHITE, 0.5f), "-", -1);
    Score_Side(cx + dw * 0.5f + 22.0f + bw * 0.5f, mid, 2, liveScore[1]);
}

static bool Box_Title(float x, float mid, float room) {
    char upper[sizeof(boxServer.name)], head[sizeof(boxServer.name)];
    const char* rest;
    float seal = boxForeign ? 0.0f : BOX_SEAL + 8.0f, wide;

    SDL_strlcpy(upper, Text_Upper(boxServer.name), sizeof(upper));
    textTrack = TRACK_CAPS;
    rest = Text_Split(FONT_BOXNAME, upper, room - seal, head, sizeof(head));
    textTrack = 0.0f;
    if (rest) {
        Draw_CapsFit(FONT_BOXNAME, x, mid - 24.0f, COL_WHITE, head, TRACK_CAPS, room);
    }
    wide = Draw_CapsFit(FONT_BOXNAME, x, mid, COL_WHITE, rest ? rest : upper, TRACK_CAPS, room - seal);
    if (!boxForeign) {
        Draw_Seal(x + wide + 8.0f, mid, BOX_SEAL);
    }
    return rest != NULL;
}

static void Addr_Copy(const char* addr) {
    char line[128];

    if (!Fr_Addr(addr) || !SDL_SetClipboardText(addr)) {
        return;
    }
    SDL_snprintf(line, sizeof(line), T(TXT_ADDR_COPIED), addr);
    Toast(line);
}

static void Addr_Hit(int hit) {
    if (hit >= BTN_SIDE_0 && hit <= BTN_SIDE_LAST && hit - BTN_SIDE_0 < sideCount && sidePick[hit - BTN_SIDE_0] < srvCount) {
        Addr_Copy(srvList[sidePick[hit - BTN_SIDE_0]].s.addr);
    } else if (hit >= BTN_HUB_ROW_0 && hit < BTN_HUB_ROW_0 + hubHitCount) {
        const hubHit_t* h = &hubHits[hit - BTN_HUB_ROW_0];

        if (h->kind == HIT_SERVER || h->kind == HIT_SERVER_JOIN || h->kind == HIT_SERVER_FAV) {
            Addr_Copy(h->id);
        }
    } else if (hit == BTN_BOX_ADDR) {
        Addr_Copy(boxServer.addr);
    }
}

static void Draw_CopyIcon(float x, float mid, Uint32 ink, Uint32 back) {
    Draw_Round(x + 4.0f, mid - 7.0f, 9.0f, 10.0f, 2.0f, ink);
    Draw_Round(x + 5.5f, mid - 5.5f, 6.0f, 7.0f, 1.0f, back);
    Draw_Round(x - 1.5f, mid - 4.5f, 12.0f, 13.0f, 3.0f, back);
    Draw_Round(x, mid - 3.0f, 9.0f, 10.0f, 2.0f, ink);
    Draw_Round(x + 1.5f, mid - 1.5f, 6.0f, 7.0f, 1.0f, back);
}

static void Box_Addr(float right, float mid) {
    float h = 30.0f, w, x, hot;
    Uint32 ink, back;

    if (!Fr_Addr(boxServer.addr)) {
        Button_Set(BTN_BOX_ADDR, 0.0f, 0.0f, 0.0f, 0.0f, false);
        return;
    }
    w = Caps_Width(FONT_SV_HEAD, boxServer.addr, 1.1f) + 50.0f;
    x = right - w;
    hot = boxOpen ? heat[BTN_BOX_ADDR] : 0.0f;
    back = Col_Mix(COL_P2, COL_P4, hot);
    ink = Col_Mix(COL_W70, COL_WHITE, hot);
    Button_Set(BTN_BOX_ADDR, x, mid - h * 0.5f, w, h, boxOpen);
    Draw_Round(x, mid - h * 0.5f, w, h, 8.0f, back);
    Draw_Caps(FONT_SV_HEAD, x + 14.0f, mid, ink, boxServer.addr, 1.1f);
    Draw_CopyIcon(x + w - 26.0f, mid, ink, back);
}

static void Draw_Box(void) {
    char line[160];
    const shot_t* shot = Shot_Find(boxServer.map);
    const shot_t* fallback = Shot_Find("*default");
    float e = boxHeat * boxHeat * (3.0f - 2.0f * boxHeat), content, bodyH, h, x, y, top, fy, cw, bx, most;
    SDL_Rect clip;
    bool two;

    if (e <= 0.0f) {
        return;
    }
    Draw_Rect(0.0f, 0.0f, UI_W, UI_H, Col_Alpha(COL_BLACK, 0.6f * e));
    content = Box_Body(0.0f, 0.0f, BOX_W - 48.0f, false);
    bodyH = SDL_min(content, UI_H - 48.0f - COVER_H - 18.0f - BOX_FOOT);
    h = COVER_H + 18.0f + bodyH + BOX_FOOT;
    x = (UI_W - BOX_W) * 0.5f;
    y = (UI_H - h) * 0.5f + (1.0f - e) * 16.0f;
    slideFade = e;
    Draw_Round(x, y, BOX_W, h, BOX_R, COL_P2);
    Draw_Round(x, y, BOX_W, COVER_H + BOX_R, BOX_R, COL_P3);
    if (shot) {
        Draw_RoundImage(&shot->img, x, y, BOX_W, COVER_H + BOX_R, BOX_R, Col_Gray(0.45f, shot->heat));
    } else if (fallback && !Shot_Pending(boxServer.map)) {
        Draw_RoundImage(&fallback->img, x, y, BOX_W, COVER_H + BOX_R, BOX_R, Col_Gray(0.45f, fallback->heat));
    }
    Draw_Rect(x, y + COVER_H, BOX_W, BOX_R, COL_P2);
    if (liveLoaded && !boxForeign) {
        SDL_snprintf(line, sizeof(line), "%s \xc2\xb7 %d %s %d", T(Live_State(liveGame)), boxServer.players, T(TXT_OF), boxServer.max);
    } else if (boxServer.max > 0) {
        SDL_snprintf(line, sizeof(line), "%d %s %d", boxServer.players, T(TXT_OF), boxServer.max);
    } else {
        line[0] = '\0';
    }
    Draw_Caps(FONT_SV_HEAD, x + 24.0f, y + 28.0f, COL_W85, line, 1.1f);
    Box_Addr(x + BOX_W - 24.0f, y + 28.0f);
    two = Box_Title(x + 24.0f, y + COVER_H - 46.0f, BOX_W - 48.0f);
    if (liveLoaded && Mode_Teams(boxServer.mode) && Live_State(liveGame) == TXT_STATE_PLAYING && liveScore[0] >= 0 && liveScore[1] >= 0) {
        Box_Score(x + BOX_W * 0.5f, y + COVER_H * 0.5f - (two ? 12.0f : 0.0f));
    }
    if (boxServer.mode[0]) {
        SDL_snprintf(line, sizeof(line), "%s - %s", boxServer.mode, boxServer.map);
    } else {
        SDL_strlcpy(line, boxServer.map, sizeof(line));
    }
    Draw_CapsFit(FONT_SV_MAP, x + 24.0f, y + COVER_H - 22.0f, COL_W70, line, 0.72f, BOX_W - 48.0f);
    top = y + COVER_H + 18.0f;
    most = SDL_max(0.0f, content - bodyH);
    boxMost = most;
    boxGoal = SDL_clamp(boxGoal, 0.0f, most);
    boxView = SDL_clamp(boxView, -PULL_MAX, most + PULL_MAX);
    clip.x = (int)(x * uiScale);
    clip.y = (int)(top * uiScale);
    clip.w = (int)(BOX_W * uiScale);
    clip.h = (int)(bodyH * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
    boxClipTop = top;
    boxClipBottom = top + bodyH;
    Box_Body(x + 24.0f, top - boxView, BOX_W - 48.0f, true);
    SDL_SetRenderClipRect(renderer, NULL);
    if (most > 0.0f) {
        float thumb = SDL_max(30.0f, bodyH * bodyH / content);

        Draw_Round(x + BOX_W - 12.0f, top + (bodyH - thumb) * boxView / most, 3.0f, thumb, 1.5f, COL_DOT);
    }
    fy = y + h - 24.0f - BOX_BTN_H;
    cw = Draw_Button(BTN_CONNECT, x + 24.0f, fy, T(TXT_JOIN), true, boxOpen && Join_Ready());
    bx = x + 24.0f + cw + 10.0f;
    if (!boxForeign) {
        bx += Draw_Button(BTN_SEE_SERVER, bx, fy, T(TXT_SEE_SERVER), false, boxOpen) + 10.0f;
    }
    if (Fr_CanInvite()) {
        Draw_Button(BTN_INVITE, bx, fy, T(boxInvite ? TXT_COL_PLAYERS : TXT_INVITE), false, boxOpen);
    }
    Draw_Button(BTN_BOX_CLOSE, x + BOX_W - 24.0f - Button_Width(T(TXT_CLOSE)), fy, T(TXT_CLOSE), false, boxOpen);
    Button_Set(BTN_BOX, x, y, BOX_W, h, boxOpen);
    Button_Set(BTN_VEIL, 0.0f, 0.0f, UI_W, UI_H, boxOpen);
    slideFade = 1.0f;
}


static frAvatar_t* Fr_Avatar(Uint64 id);

static bool Me_SteamId(char* out, size_t size) {
    Uint64 id = SteamF_Me();

    if (Steam_IdValid(meProfile.steamId)) {
        SDL_strlcpy(out, meProfile.steamId, size);
        return true;
    }
    SDL_snprintf(out, size, "%llu", (unsigned long long)id);
    return id && Steam_IdValid(out);
}

static void Draw_Me(void) {
    bool shown = gameFound && !install.active && setup.step == STEP_NONE;
    char id[24];

    if (shown && Me_SteamId(id, sizeof(id))) {
        char key[sizeof(pics[0].key)];
        const frAvatar_t* av = Fr_Avatar(SDL_strtoull(id, NULL, 10));
        const pic_t* pic = NULL;
        float x = CTRL_R - CTRL_W * 6.0f, mid = TOP_MID;

        Button_Set(BTN_ME, x, CTRL_Y, CTRL_W, CTRL_H, true);
        if (heat[BTN_ME] > 0.0f) {
            Draw_Round(x, CTRL_Y, CTRL_W, CTRL_H, ITEM_R, Col_Alpha(COL_HUSH, heat[BTN_ME]));
        }
        if (!(av && av->img.tex) && meProfile.avatar[0]) {
            SDL_snprintf(key, sizeof(key), "a:%s", meProfile.avatar);
            pic = Pic_Find(key);
        }
        x += (CTRL_W - 24.0f) * 0.5f;
        if (av && av->img.tex) {
            Draw_RoundImage(&av->img, x, mid - 12.0f, 24.0f, 24.0f, 5.0f, COL_WHITE);
        } else if (pic && pic->img.tex) {
            Draw_RoundImage(&pic->img, x, mid - 12.0f, 24.0f, 24.0f, 5.0f, Col_Gray(1.0f, pic->heat));
        } else if (frMeName[0]) {
            const char* q = frMeName;
            const char* up;
            char first[8];

            Text_Code(&q);
            SDL_strlcpy(first, frMeName, SDL_min(sizeof(first), (size_t)(q - frMeName) + 1));
            up = Text_Upper(first);
            Draw_Round(x, mid - 12.0f, 24.0f, 24.0f, 5.0f, Col_Mix(COL_P2, Col_Hue(frMeName), 1.0f));
            Draw_Text(FONT_TINY, x + (24.0f - Text_Width(FONT_TINY, up, -1)) * 0.5f, Text_Mid(FONT_TINY, mid), Col_Gray(0.95f, 1.0f), up, -1);
        } else {
            Draw_Round(x, mid - 12.0f, 24.0f, 24.0f, 5.0f, COL_P3);
        }
    } else {
        Button_Set(BTN_ME, 0.0f, 0.0f, 0.0f, 0.0f, false);
    }
    if (shown && Club_On()) {
        float x = CTRL_R - CTRL_W * 7.0f;

        Button_Set(BTN_SEARCH, x, CTRL_Y, CTRL_W, CTRL_H, true);
        if (hubOpen && hubTab == HUB_SEARCH) {
            Draw_Round(x, CTRL_Y, CTRL_W, CTRL_H, ITEM_R, Col_Alpha(COL_WHITE, 0.09f));
        } else if (heat[BTN_SEARCH] > 0.0f) {
            Draw_Round(x, CTRL_Y, CTRL_W, CTRL_H, ITEM_R, Col_Alpha(COL_HUSH, heat[BTN_SEARCH]));
        }
        Draw_Icon(&iconSearch, x + (CTRL_W - SEARCH_ICON) * 0.5f, TOP_MID - SEARCH_ICON * 0.5f, SEARCH_ICON, COL_WHITE);
    } else {
        Button_Set(BTN_SEARCH, 0.0f, 0.0f, 0.0f, 0.0f, false);
    }
}

static float hubClipTop, hubClipBottom = UI_H, hubMouseX = -1.0f, hubMouseY = -1.0f;
static bool hubLive;
static int hubFrom = HUB_PROFILE;
static SDL_Vertex chartV[HUB_CHART_PTS * 4];
static int chartI[HUB_CHART_PTS * 18];

static Uint32 Hsl(float h, float s, float l) {
    float c = (1.0f - SDL_fabsf(2.0f * l - 1.0f)) * s, hp = SDL_fmodf(h, 360.0f) / 60.0f;
    float x = c * (1.0f - SDL_fabsf(SDL_fmodf(hp, 2.0f) - 1.0f)), m = l - c * 0.5f, r = 0.0f, g = 0.0f, b = 0.0f;

    if (hp < 1.0f) {
        r = c;
        g = x;
    } else if (hp < 2.0f) {
        r = x;
        g = c;
    } else if (hp < 3.0f) {
        g = c;
        b = x;
    } else if (hp < 4.0f) {
        g = x;
        b = c;
    } else if (hp < 5.0f) {
        r = x;
        b = c;
    } else {
        r = c;
        b = x;
    }
    return ((Uint32)SDL_lroundf((r + m) * 255.0f) << 24) | ((Uint32)SDL_lroundf((g + m) * 255.0f) << 16) |
           ((Uint32)SDL_lroundf((b + m) * 255.0f) << 8) | 0xFF;
}

static void Hub_Tone(int hue) {
    if (hue < 0) {
        tone.p1 = COL_P1;
        tone.p2 = COL_P2;
        tone.p3 = COL_P3;
        tone.p4 = COL_P4;
        tone.ink = COL_WHITE;
        tone.ink2 = COL_W70;
        tone.gold = Hsl(42.0f, 0.49f, 0.58f);
        return;
    }
    tone.p1 = Hsl((float)hue, 0.14f, 0.125f);
    tone.p2 = Hsl((float)hue, 0.12f, 0.165f);
    tone.p3 = Hsl((float)hue, 0.11f, 0.205f);
    tone.p4 = Hsl((float)hue, 0.10f, 0.245f);
    tone.ink = Hsl((float)hue, 0.24f, 0.93f);
    tone.ink2 = Hsl((float)hue, 0.12f, 0.64f);
    tone.gold = Hsl((float)hue, 0.62f, 0.62f);
}

static void View_Shift(float dy) {
    SDL_Rect r;
    int w, h;

    if (dy == 0.0f || !SDL_GetCurrentRenderOutputSize(renderer, &w, &h)) {
        SDL_SetRenderViewport(renderer, NULL);
        return;
    }
    r.x = 0;
    r.y = (int)SDL_roundf(dy * uiScale);
    r.w = w;
    r.h = h;
    SDL_SetRenderViewport(renderer, &r);
}

static void Hub_Plain(int font, float x, float mid, Uint32 rgba, const char* text, float track) {
    textTrack = track;
    Draw_Text(font, x, Text_Mid(font, mid), rgba, text, -1);
    textTrack = 0.0f;
}

static float Plain_Width(int font, const char* text, float track) {
    float w;

    textTrack = track;
    w = Text_Width(font, text, -1) - (text[0] ? track : 0.0f);
    textTrack = 0.0f;
    return w;
}

static void Hub_Fit(int font, float x, float mid, Uint32 rgba, const char* text, float width) {
    Draw_Text(font, x, Text_Mid(font, mid), rgba, Text_Fit(font, text, width), -1);
}

static void Hub_Center(int font, float cx, float mid, Uint32 rgba, const char* text) {
    Draw_Text(font, cx - Text_Width(font, text, -1) * 0.5f, Text_Mid(font, mid), rgba, text, -1);
}

static void Hub_CapsCenter(int font, float cx, float mid, Uint32 rgba, const char* text, float track) {
    Draw_Caps(font, cx - Caps_Width(font, text, track) * 0.5f, mid, rgba, text, track);
}

static void Hub_Set(int index, float x, float y, float w, float h) {
    float y0 = SDL_max(y, hubClipTop), y1 = SDL_min(y + h, hubClipBottom);

    Button_Set(index, x, y0, w, y1 - y0, hubLive && y1 > y0);
}

static float Hub_Hit(int kind, int index, const char* id, float x, float y, float w, float h) {
    int slot = hubHitCount;

    if (slot >= HUB_ROWS) {
        return 0.0f;
    }
    hubHits[slot].kind = kind;
    hubHits[slot].index = index;
    SDL_strlcpy(hubHits[slot].id, id ? id : "", sizeof(hubHits[slot].id));
    hubHitCount++;
    Hub_Set(BTN_HUB_ROW_0 + slot, x, y, w, h);
    return heat[BTN_HUB_ROW_0 + slot];
}

static bool Hub_Visible(float y, float h) {
    return y + h > hubClipTop && y < hubClipBottom;
}

static void Num_Text(int n, char* out, size_t size) {
    char digits[24];
    int len, i, k = 0;

    SDL_snprintf(digits, sizeof(digits), "%d", n < 0 ? -n : n);
    len = (int)SDL_strlen(digits);
    if (n < 0 && size > 1) {
        out[k++] = '-';
    }
    for (i = 0; i < len && k < (int)size - 2; i++) {
        if (i && (len - i) % 3 == 0) {
            out[k++] = '.';
        }
        out[k++] = digits[i];
    }
    out[k] = '\0';
}

static void Acc_Text(float acc, char* out, size_t size) {
    char* comma;

    SDL_snprintf(out, size, "%.1f", acc);
    comma = SDL_strchr(out, '.');
    if (comma) {
        *comma = ',';
        if (comma[1] == '0' && !comma[2]) {
            *comma = '\0';
        }
    }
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

static const char* Map_Title(const char* map) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubMaps); i++) {
        if (!SDL_strcasecmp(map, hubMaps[i][0])) {
            return hubMaps[i][1];
        }
    }
    return map;
}

static const char* Country_Name(const char* code) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(hubCountries); i++) {
        if (!SDL_strcmp(code, hubCountries[i].code)) {
            return T(hubCountries[i].text);
        }
    }
    return code;
}

static const pic_t* Pic_Get(const char* kind, const char* value) {
    char key[sizeof(pics[0].key)];
    const pic_t* pic;

    if (!value[0]) {
        return NULL;
    }
    SDL_snprintf(key, sizeof(key), "%s%s", kind, value);
    pic = Pic_Find(key);
    return pic && pic->img.tex ? pic : NULL;
}

static void Hub_Icon(const char* path, float cx, float cy, float side) {
    const pic_t* pic = Pic_Get("i:", path);
    float w = side, h = side;

    if (!pic) {
        return;
    }
    if (pic->img.w > pic->img.h) {
        h = side * (float)pic->img.h / (float)pic->img.w;
    } else if (pic->img.h > pic->img.w) {
        w = side * (float)pic->img.w / (float)pic->img.h;
    }
    Draw_Image(&pic->img, cx - w * 0.5f, cy - h * 0.5f, w, h, pic->heat);
}

static void Hub_Shot(const char* map, float x, float y, float w, float h, float radius, float gray) {
    const shot_t* shot = map[0] ? Shot_Find(map) : NULL;
    const shot_t* fallback = Shot_Find("*default");

    Draw_Round(x, y, w, h, radius, tone.p4);
    if (!shot && fallback && (!map[0] || !Shot_Pending(map))) {
        shot = fallback;
    }
    if (shot) {
        Draw_RoundImage(w > THUMB_W * 1.2f ? &shot->img : &shot->mini, x, y, w, h, radius, Col_Gray(gray, shot->heat));
    }
}

static float Hub_Initial(const char* raw, float x, float y, float side, float radius, int font) {
    char clean[96], initial[2] = {'?', '\0'};
    const char* c;

    Server_Name(raw, clean, sizeof(clean));
    for (c = clean; *c; c++) {
        if (SDL_isalnum((unsigned char)*c)) {
            initial[0] = (char)SDL_toupper((unsigned char)*c);
            break;
        }
    }
    Draw_Round(x, y, side, side, radius, Col_Hue(clean));
    Draw_Text(font, x + (side - Text_Width(font, initial, -1)) * 0.5f, Text_Mid(font, y + side * 0.5f), Col_Alpha(COL_WHITE, 0.7f), initial, -1);
    return side;
}

static float Hub_Badges(const char* raw, const char* avatar, const char* country, bool clan, const char* clanPic, const char* clanTag, float x,
                        float mid) {
    player_t pl;

    SDL_zero(pl);
    Server_Name(raw, pl.name, sizeof(pl.name));
    SDL_strlcpy(pl.avatar, avatar, sizeof(pl.avatar));
    SDL_strlcpy(pl.country, country, sizeof(pl.country));
    SDL_strlcpy(pl.clanPic, clanPic, sizeof(pl.clanPic));
    SDL_strlcpy(pl.clanTag, clanTag, sizeof(pl.clanTag));
    pl.clan = clan;
    return Player_Badges(&pl, x, mid);
}

static float Hub_Button(int index, float x, float y, const char* text, Uint32 fill, Uint32 hotFill) {
    float w = Caps_Width(FONT_BOXBTN, text, TRACK_BUTTON) + 36.0f;

    Hub_Set(index, x, y, w, 40.0f);
    Draw_Round(x, y, w, 40.0f, 6.0f, Col_Mix(fill, hotFill, hubLive ? heat[index] : 0.0f));
    Draw_Caps(FONT_BOXBTN, x + 18.0f, y + 20.0f, Col_Mix(tone.ink2, tone.ink, hubLive ? heat[index] : 0.0f), text, TRACK_BUTTON);
    return w;
}

static float Hub_Tabs(int first, int count, const char* const* names, int selected, float x, float mid, int font, float track, float gap) {
    int i;

    for (i = 0; i < count; i++) {
        float w = Caps_Width(font, names[i], track);
        Uint32 c = i == selected ? tone.ink : Col_Mix(tone.ink2, tone.ink, heat[first + i] * 0.7f);

        Draw_Caps(font, x, mid, c, names[i], track);
        Hub_Set(first + i, x - 6.0f, mid - 14.0f, w + 12.0f, 28.0f);
        x += w + gap;
    }
    return x;
}

static void Hub_RowBack(float x, float y, float w, float h, float hot) {
    if (hot > 0.0f) {
        Draw_Round(x, y, w, h, 8.0f, Col_Alpha(tone.p3, hot));
    }
}


static float Hub_Card(float y, float h, const char* title, const char* aside) {
    Draw_Shadow(HUB_IN, y, HUB_CW, h, HUB_R, 0.3f);
    Draw_Round(HUB_IN, y, HUB_CW, h, HUB_R, tone.p2);
    if (title) {
        Draw_Caps(FONT_HUB_SECTION, HUB_IN + HUB_PAD, y + HUB_PAD + 12.0f, tone.ink, title, 0.8f);
    }
    if (aside) {
        Hub_Plain(FONT_HUB_ASIDE, HUB_IN + HUB_CW - HUB_PAD - Plain_Width(FONT_HUB_ASIDE, aside, 1.2f), y + HUB_PAD + 12.0f, tone.ink2, aside, 1.2f);
    }
    return y + HUB_PAD + (title ? 24.0f : 0.0f);
}

static float Para_Height(int font, float width, float lineH, const char* text) {
    return Draw_Para(font, 0.0f, -100000.0f, width, lineH, 0, text) + 100000.0f;
}

static float Hub_Empty(float x, float y, float width, const char* text, bool draw) {
    float h = Para_Height(FONT_HUB_BIO, width, 24.0f, text);

    if (draw) {
        Draw_Para(FONT_HUB_BIO, x, y, width, 24.0f, tone.ink2, text);
    }
    return h;
}

static float Hub_Note(float y, const char* text) {
    Draw_Para(FONT_HUB_BIO, HUB_IN, y, HUB_CW, 24.0f, tone.ink2, text);
    return y + 24.0f;
}

static const char* Season_Name(int season) {
    static char name[24];

    SDL_snprintf(name, sizeof(name), T(TXT_HUB_SEASON), season + 1);
    return name;
}

static float Hub_Header(float y) {
    const hubPlayer_t* pl = &hubPlayer;
    const pic_t* pic;
    char line[200], clean[96];
    float cover = pl->banner[0] ? SDL_floorf(HUB_CW * 215.0f / 1000.0f) : 72.0f, strip, top, tx, mid, bw, ax, ay, x;
    bool title = pl->title[0] != '\0';

    strip = 16.0f + 36.0f + (title ? 24.0f : 0.0f) + 10.0f + 16.0f + 18.0f;
    Draw_Round(HUB_IN, y, HUB_CW, cover + strip, HUB_R, tone.p3);
    pic = Pic_Get("B:", pl->banner);
    if (pic) {
        Draw_RoundImage(&pic->img, HUB_IN, y, HUB_CW, cover + HUB_R, HUB_R, Col_Gray(1.0f, pic->heat));
        Draw_Rect(HUB_IN, y + cover, HUB_CW, HUB_R, tone.p3);
    }
    top = y + cover;
    ax = HUB_IN + 28.0f;
    ay = top + 16.0f - 54.0f;
    pic = Pic_Get("A:", pl->avatar);
    if (pic) {
        Draw_RoundImage(&pic->img, ax, ay, 104.0f, 104.0f, 8.0f, Col_Gray(1.0f, pic->heat));
    } else {
        Hub_Initial(pl->raw, ax, ay, 104.0f, 8.0f, FONT_HUB_INITIAL);
    }
    tx = ax + 104.0f + 18.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SITE), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_SITE, HUB_IN + HUB_CW - 28.0f - bw, top + (strip - 40.0f) * 0.5f, T(TXT_HUB_SITE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    mid = top + 16.0f + 18.0f;
    Draw_NameFit(FONT_HUB_NAME, tx, mid, tone.ink, Text_Upper(pl->raw), 1.2f, HUB_IN + HUB_CW - 28.0f - bw - 24.0f - tx);
    mid += 18.0f;
    if (title) {
        Draw_CapsFit(FONT_HUB_TITLE, tx, mid + 6.0f + 9.0f, pl->titleColor, pl->title, 0.42f, HUB_IN + HUB_CW - 28.0f - bw - 24.0f - tx);
        mid += 24.0f;
    }
    mid += 10.0f + 8.0f;
    x = tx;
    pic = Pic_Get("f:", pl->country);
    if (pic) {
        Draw_Image(&pic->img, x, mid - 8.0f, 16.0f, 16.0f, pic->heat);
        x += 22.0f;
    }
    Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, Country_Name(pl->country), 0.48f);
    x += Caps_Width(FONT_HUB_DATA, Country_Name(pl->country), 0.48f) + 16.0f;
    if (pl->clan) {
        pic = Pic_Get("c:", pl->flag[0] ? pl->flag : CLAN_DEFAULT);
        Draw_Round(x, mid - 7.0f, 28.0f, 14.0f, 4.0f, tone.p4);
        if (pic) {
            Draw_RoundImage(&pic->img, x, mid - 7.0f, 28.0f, 14.0f, 4.0f, Col_Gray(1.0f, pic->heat));
        }
        x += 34.0f;
        Server_Name(pl->clanName, clean, sizeof(clean));
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, clean, 0.48f);
        x += Caps_Width(FONT_HUB_DATA, clean, 0.48f) + 16.0f;
    }
    if (pl->sinceMonth) {
        Date_Text(clean, sizeof(clean), T(TXT_DATE_MONTH_YEAR), -1, 0, pl->sinceMonth, pl->sinceYear);
        SDL_snprintf(line, sizeof(line), T(TXT_HUB_SINCE), clean);
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink2, line, 0.48f);
    }
    return top + strip;
}

static int Caps_Wrap(int font, float x, float mid, float step, Uint32 rgba, const char* text, float track, float width, bool draw) {
    char part[128];
    const char* start = text;
    int lines = 0;

    while (*start) {
        const char* end = NULL;
        const char* p;

        for (p = start; *p; p++) {
            if (*p == ' ') {
                SDL_strlcpy(part, start, SDL_min(sizeof(part), (size_t)(p - start + 1)));
                if (Caps_Width(font, part, track) + track > width) {
                    break;
                }
                end = p;
            }
        }
        if (!*p && Caps_Width(font, start, track) + track <= width) {
            end = p;
        }
        if (!end) {
            end = SDL_strchr(start, ' ');
            if (!end) {
                end = start + SDL_strlen(start);
            }
        }
        SDL_strlcpy(part, start, SDL_min(sizeof(part), (size_t)(end - start + 1)));
        if (draw) {
            Draw_CapsFit(font, x, mid + step * (float)lines, rgba, part, track, width);
        }
        lines++;
        start = *end ? end + 1 : end;
    }
    return SDL_max(lines, 1);
}

static float Hub_Tile(float x, float y, float w, float h, const char* label, Uint32 fill) {
    Draw_Round(x, y, w, h, 8.0f, fill);
    return 15.75f * (float)(Caps_Wrap(FONT_HUB_LABEL, x + 18.0f, y + 24.3f, 15.75f, tone.ink2, label, 1.05f, w - 36.0f, true) - 1);
}

static void Hub_Mark(float x, float mid, int why, int left) {
    char line[48];
    Uint32 c = why == WHY_INACTIVE ? 0x8D867CFF : why == WHY_BANNED ? 0xCD6448FF : tone.gold;
    float w;

    if (why == WHY_NONE) {
        return;
    }
    if (why == WHY_PLACEMENT && left > 0) {
        SDL_snprintf(line, sizeof(line), "%s %d", T(TXT_HUB_CALIBRATING), left);
    } else {
        SDL_strlcpy(line, T(why == WHY_PLACEMENT ? TXT_HUB_CALIBRATING : why == WHY_INACTIVE ? TXT_HUB_INACTIVE : TXT_HUB_BANNED), sizeof(line));
    }
    c = Col_Alpha(c, 0.85f);
    w = Caps_Width(FONT_HUB_MARK, line, 0.7f) + 8.0f;
    Draw_Rect(x, mid - 8.5f, w, 1.0f, c);
    Draw_Rect(x, mid + 7.5f, w, 1.0f, c);
    Draw_Rect(x, mid - 7.5f, 1.0f, 15.0f, c);
    Draw_Rect(x + w - 1.0f, mid - 7.5f, 1.0f, 15.0f, c);
    Draw_Caps(FONT_HUB_MARK, x + 4.0f, mid, c, line, 0.7f);
}

static float Hub_StatsCard(float y) {
    const hubStats_t* st = &hubStats;
    const hubPlayer_t* pl = &hubPlayer;
    const char* mode = hubModeName[hubMode];
    char aside[96], line[96], a[24], b[24];
    bool closed = hubSeason < HUB_SEASONS - 1, clutch = hubMode == 0 && !closed;
    int elo, wins, losses, draws, games, rate, n = clutch ? 6 : 5;
    float inner = HUB_CW - HUB_PAD * 2.0f, unit = (inner - 10.0f * (float)(n - 1)) / (1.55f + (float)(n - 1)), x, w, ty, o, h;

    if (closed) {
        elo = st->elo;
        wins = st->wins;
        losses = st->losses;
        draws = st->draws;
    } else {
        elo = pl->rating[hubMode];
        wins = pl->wins[hubMode];
        losses = pl->losses[hubMode];
        draws = pl->draws[hubMode];
    }
    games = wins + losses + draws;
    rate = games > 0 ? (int)SDL_floorf((float)wins * 100.0f / (float)games + 0.5f) : 0;
    SDL_snprintf(aside, sizeof(aside), "%s \xc2\xb7 %s", Text_Upper(mode), Season_Name(hubSeason));
    h = 150.0f + 15.75f * (float)(Caps_Wrap(FONT_HUB_LABEL, 0.0f, 0.0f, 0.0f, 0, T(TXT_HUB_FAV), 1.05f, unit - 36.0f, false) - 1);
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + h, T(TXT_HUB_STATS), aside) + 16.0f;
    x = HUB_IN + HUB_PAD;

    w = unit * 1.55f;
    Hub_Tile(x, ty, w, h, T(TXT_HUB_TIER), tone.p3);
    ty += (h - 150.0f) * 0.5f;
    Hub_Icon(hubTierImage[Tier_Of(elo)], x + 18.0f + 28.0f, ty + 88.3f, 56.0f);
    SDL_snprintf(line, sizeof(line), "%d", Roll_Int("elo", elo, true));
    Hub_Plain(FONT_HUB_FIGURE, x + 18.0f + 56.0f + 16.0f, ty + 81.0f, tone.ink, line, 0.28f);
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_ELO), Text_Upper(mode));
    Draw_Caps(FONT_HUB_LABEL, x + 18.0f + 56.0f + 16.0f, ty + 103.0f, tone.ink2, line, 0.84f);
    Hub_Mark(x + 18.0f + 56.0f + 16.0f + Caps_Width(FONT_HUB_LABEL, line, 0.84f) + 6.0f, ty + 103.0f, st->why, st->left);
    ty -= (h - 150.0f) * 0.5f;
    x += w + 10.0f;

    w = unit;
    if (!closed && st->haveRank && st->rank > 0) {
        float hot = hubLive ? heat[BTN_HUB_RANKLINK] : 0.0f;

        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_GLOBAL), Col_Mix(tone.p3, tone.p4, hot));
        Hub_Set(BTN_HUB_RANKLINK, x, ty, w, h);
        SDL_snprintf(line, sizeof(line), "#%d", Roll_Int("rank", st->rank, true));
        Num_Text(st->total, a, sizeof(a));
        SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_PLAYERS), a);
    } else if (closed) {
        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_GLOBAL), tone.p3);
        if (st->haveRank && st->rank > 0) {
            SDL_snprintf(line, sizeof(line), "#%d", st->rank);
            Num_Text(st->total, a, sizeof(a));
            SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_PLAYERS_IN), a, Season_Name(hubSeason));
        } else {
            SDL_strlcpy(line, T(TXT_HUB_UNRANKED), sizeof(line));
            if (st->played > 0) {
                SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_FEWER), st->minGames, Season_Name(hubSeason));
            } else {
                SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_DIDNT), Season_Name(hubSeason));
            }
        }
    } else {
        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_GLOBAL), tone.p3);
        if (st->why == WHY_PLACEMENT) {
            SDL_snprintf(line, sizeof(line), "%d", st->left);
        } else {
            SDL_strlcpy(line, T(TXT_HUB_UNRANKED), sizeof(line));
        }
        SDL_strlcpy(aside, T(st->why == WHY_PLACEMENT ? TXT_HUB_TO_ENTER : TXT_HUB_COME_BACK), sizeof(aside));
    }
    Hub_Plain(FONT_HUB_FIGURE, x + 18.0f, ty + o + 59.3f, tone.ink, Text_Fit(FONT_HUB_FIGURE, line, w - 36.0f), 0.28f);
    Caps_Wrap(FONT_HUB_LABEL, x + 18.0f, ty + o + 85.4f, 14.7f, tone.ink2, aside, 0.84f, w - 36.0f, true);
    x += w + 10.0f;

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_RECORD), tone.p3);
    SDL_snprintf(line, sizeof(line), "%d-%d", Roll_Int("wins", wins, true), Roll_Int("losses", losses, true));
    Hub_Plain(FONT_HUB_FIGURE, x + 18.0f, ty + o + 59.3f, tone.ink, line, 0.28f);
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_WINRATE), Roll_Int("rate", rate, true));
    o += 14.7f * (float)(Caps_Wrap(FONT_HUB_LABEL, x + 18.0f, ty + o + 85.4f, 14.7f, tone.ink2, line, 0.84f, w - 36.0f, true) - 1);
    Draw_Round(x + 18.0f, ty + o + 106.7f, w - 36.0f, 4.0f, 2.0f, tone.p1);
    if (rate > 0) {
        Draw_Round(x + 18.0f, ty + o + 106.7f, SDL_max(4.0f, (w - 36.0f) * Roll_Get("rate", (float)rate, true) / 100.0f), 4.0f, 2.0f, tone.ink);
    }
    x += w + 10.0f;

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_KD), tone.p3);
    SDL_snprintf(line, sizeof(line), "%.2f", Roll_Get("kd", st->kills > 0 ? (float)st->kills / (float)SDL_max(st->deaths, 1) : 0.0f, true));
    Hub_Plain(FONT_HUB_FIGURE, x + 18.0f, ty + o + 59.3f, tone.ink, line, 0.28f);
    Num_Text(st->kills, a, sizeof(a));
    Num_Text(st->deaths, b, sizeof(b));
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_FRAGS), a, b);
    Caps_Wrap(FONT_HUB_LABEL, x + 18.0f, ty + o + 85.4f, 14.7f, tone.ink2, line, 0.84f, w - 36.0f, true);
    x += w + 10.0f;

    if (clutch) {
        o = Hub_Tile(x, ty, w, h, T(TXT_HUB_CLUTCH), tone.p3);
        if (st->haveClutch) {
            Num_Text(st->clutches, line, sizeof(line));
            Num_Text(st->lastAlive, a, sizeof(a));
            SDL_snprintf(aside, sizeof(aside), T(TXT_HUB_CLUTCH_OF), a);
        } else {
            SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            SDL_strlcpy(aside, T(TXT_HUB_CLUTCH_SOON), sizeof(aside));
        }
        Hub_Plain(FONT_HUB_FIGURE, x + 18.0f, ty + o + 59.3f, tone.ink, line, 0.28f);
        Caps_Wrap(FONT_HUB_LABEL, x + 18.0f, ty + o + 85.4f, 14.7f, tone.ink2, aside, 0.84f, w - 36.0f, true);
        x += w + 10.0f;
    }

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_FAV), tone.p3);
    Hub_Shot(st->favMap[0] ? st->favMap : "", x + 18.0f, ty + o + 44.6f, w - 36.0f, 64.0f, 6.0f, 1.0f);
    Draw_CapsFit(FONT_HUB_LABEL, x + 18.0f, ty + o + 128.0f, tone.ink2, st->favMap[0] ? Map_Title(st->favMap) : T(TXT_HUB_FAV_NONE), 0.84f, w - 36.0f);
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + h;
}

static int Chart_Points(const hubStats_t* st, float x, float y, float w, float h, float* px, float* py, float* lo, float* hi) {
    float minE = 1e9f, maxE = -1e9f, range, pad, m[HUB_ELO_MAX], d[HUB_ELO_MAX], vy[HUB_ELO_MAX], step;
    int n = st->eloCount, i, k, sub, count = 0;

    for (i = 0; i < n; i++) {
        minE = SDL_min(minE, (float)st->eloValue[i]);
        maxE = SDL_max(maxE, (float)st->eloValue[i]);
    }
    range = maxE - minE > 0.0f ? maxE - minE : 100.0f;
    pad = range * 0.15f;
    *lo = minE - pad;
    *hi = maxE + pad;
    step = w / (float)(n - 1);
    for (i = 0; i < n; i++) {
        vy[i] = y + 8.0f + (1.0f - ((float)st->eloValue[i] - *lo) / (*hi - *lo)) * (h - 16.0f);
    }
    for (i = 0; i < n - 1; i++) {
        d[i] = (vy[i + 1] - vy[i]) / step;
    }
    m[0] = d[0];
    m[n - 1] = d[n - 2];
    for (i = 1; i < n - 1; i++) {
        m[i] = d[i - 1] * d[i] <= 0.0f ? 0.0f : (d[i - 1] + d[i]) * 0.5f;
    }
    for (i = 0; i < n - 1; i++) {
        if (d[i] == 0.0f) {
            m[i] = m[i + 1] = 0.0f;
        } else {
            float a = m[i] / d[i], b = m[i + 1] / d[i], s = a * a + b * b;

            if (s > 9.0f) {
                float t = 3.0f / SDL_sqrtf(s);

                m[i] = t * a * d[i];
                m[i + 1] = t * b * d[i];
            }
        }
    }
    sub = n < 50 ? 8 : n < 200 ? 3 : 1;
    while ((n - 1) * sub + 1 > HUB_CHART_PTS && sub > 1) {
        sub--;
    }
    for (i = 0; i < n - 1 && count < HUB_CHART_PTS - 1; i++) {
        for (k = 0; k < sub && count < HUB_CHART_PTS - 1; k++) {
            float t = (float)k / (float)sub, t2 = t * t, t3 = t2 * t;

            px[count] = x + step * ((float)i + t);
            py[count] = (2.0f * t3 - 3.0f * t2 + 1.0f) * vy[i] + (t3 - 2.0f * t2 + t) * step * m[i] + (-2.0f * t3 + 3.0f * t2) * vy[i + 1] +
                        (t3 - t2) * step * m[i + 1];
            count++;
        }
    }
    px[count] = x + w;
    py[count] = vy[n - 1];
    return count + 1;
}

static SDL_FColor Chart_Color(Uint32 rgba, float alpha) {
    SDL_FColor c;

    rgba = Col_Fade(rgba);
    c.r = (float)((rgba >> 24) & 255) / 255.0f;
    c.g = (float)((rgba >> 16) & 255) / 255.0f;
    c.b = (float)((rgba >> 8) & 255) / 255.0f;
    c.a = (float)(rgba & 255) / 255.0f * alpha;
    return c;
}

static void Chart_Vertex(int i, float x, float y, SDL_FColor c) {
    chartV[i].position.x = SDL_roundf(x * uiScale * 4.0f) / 4.0f;
    chartV[i].position.y = SDL_roundf(y * uiScale * 4.0f) / 4.0f;
    chartV[i].color = c;
    chartV[i].tex_coord.x = 0.0f;
    chartV[i].tex_coord.y = 0.0f;
}

static void Hub_Chart(float x, float y, float w, float h) {
    static float px[HUB_CHART_PTS], py[HUB_CHART_PTS];
    const hubStats_t* st = &hubStats;
    SDL_FColor fill, line, clear;
    float lo, hi, half = 1.25f, feather = 0.6f / uiScale;
    char text[48], num[24];
    int n, i, nv = 0, ni = 0;

    Xf_Pick(x, y, w, h);
    fill = Chart_Color(tone.gold, 0.08f);
    line = Chart_Color(tone.gold, 1.0f);
    clear = Chart_Color(tone.gold, 0.0f);

    n = Chart_Points(st, x, y, w, h, px, py, &lo, &hi);
    for (i = 0; i < n; i++) {
        Chart_Vertex(nv++, px[i], py[i], fill);
        Chart_Vertex(nv++, px[i], y + h, fill);
    }
    for (i = 0; i < n - 1; i++) {
        chartI[ni++] = i * 2;
        chartI[ni++] = i * 2 + 2;
        chartI[ni++] = i * 2 + 1;
        chartI[ni++] = i * 2 + 1;
        chartI[ni++] = i * 2 + 2;
        chartI[ni++] = i * 2 + 3;
    }
    SDL_RenderGeometry(renderer, NULL, chartV, nv, chartI, ni);
    nv = ni = 0;
    for (i = 0; i < n; i++) {
        float dx = px[SDL_min(i + 1, n - 1)] - px[SDL_max(i - 1, 0)], dy = py[SDL_min(i + 1, n - 1)] - py[SDL_max(i - 1, 0)];
        float len = SDL_sqrtf(dx * dx + dy * dy), nx = len > 0.0f ? -dy / len : 0.0f, ny = len > 0.0f ? dx / len : 1.0f;

        Chart_Vertex(nv++, px[i] + nx * (half + feather), py[i] + ny * (half + feather), clear);
        Chart_Vertex(nv++, px[i] + nx * (half - feather), py[i] + ny * (half - feather), line);
        Chart_Vertex(nv++, px[i] - nx * (half - feather), py[i] - ny * (half - feather), line);
        Chart_Vertex(nv++, px[i] - nx * (half + feather), py[i] - ny * (half + feather), clear);
    }
    for (i = 0; i < n - 1; i++) {
        int k, a = i * 4, b = i * 4 + 4;

        for (k = 0; k < 3; k++) {
            chartI[ni++] = a + k;
            chartI[ni++] = b + k;
            chartI[ni++] = a + k + 1;
            chartI[ni++] = a + k + 1;
            chartI[ni++] = b + k;
            chartI[ni++] = b + k + 1;
        }
    }
    SDL_RenderGeometry(renderer, NULL, chartV, nv, chartI, ni);
    Num_Text((int)SDL_roundf(hi), num, sizeof(num));
    Hub_Plain(FONT_HUB_AXIS, x + 8.0f, y + 6.0f + 6.0f, tone.ink2, num, 0.0f);
    Num_Text((int)SDL_roundf(lo), num, sizeof(num));
    Hub_Plain(FONT_HUB_AXIS, x + 8.0f, y + h - 6.0f - 6.0f, tone.ink2, num, 0.0f);
    if (hubLive && hubMouseX >= x && hubMouseX <= x + w && hubMouseY >= y && hubMouseY <= y + h && hubMouseY >= hubClipTop &&
        hubMouseY <= hubClipBottom) {
        int k = (int)SDL_floorf((hubMouseX - x) / w * (float)(st->eloCount - 1) + 0.5f);
        float dx, dy, gw, gh, gx, w1, w2, w3 = 0.0f;
        const char* change = NULL;
        char up[32];

        k = SDL_clamp(k, 0, st->eloCount - 1);
        dx = x + w * (float)k / (float)(st->eloCount - 1);
        dy = y + 8.0f + (1.0f - ((float)st->eloValue[k] - lo) / (hi - lo)) * (h - 16.0f);
        Draw_Round(dx - 5.0f, dy - 5.0f, 10.0f, 10.0f, 5.0f, tone.p2);
        Draw_Round(dx - 3.0f, dy - 3.0f, 6.0f, 6.0f, 3.0f, tone.gold);
        Num_Text(st->eloValue[k], num, sizeof(num));
        SDL_snprintf(text, sizeof(text), T(TXT_HUB_ELO_AT), num);
        w1 = Text_Width(FONT_HUB_GLOBEB, text, -1);
        w2 = Text_Width(FONT_HUB_GLOBE, st->eloDate[k], -1);
        if (st->eloChange[k] != 0) {
            SDL_snprintf(up, sizeof(up), T(st->eloChange[k] > 0 ? TXT_HUB_UP : TXT_HUB_DOWN), SDL_abs(st->eloChange[k]));
            change = up;
            w3 = Text_Width(FONT_HUB_GLOBE, up, -1);
        }
        gw = SDL_max(w1, SDL_max(w2, w3)) + 20.0f;
        gh = 12.0f + 16.0f + 1.0f + 15.0f + (change ? 16.0f : 0.0f);
        gx = (dx - x) / w > 0.75f ? dx - gw : dx;
        Draw_Round(gx, y + 8.0f, gw, gh, 6.0f, tone.p4);
        Hub_Plain(FONT_HUB_GLOBEB, gx + 10.0f, y + 8.0f + 6.0f + 8.0f, tone.ink, text, 0.0f);
        Hub_Plain(FONT_HUB_GLOBE, gx + 10.0f, y + 8.0f + 6.0f + 17.0f + 7.5f, tone.ink2, st->eloDate[k], 0.0f);
        if (change) {
            Hub_Plain(FONT_HUB_GLOBE, gx + 10.0f, y + 8.0f + 6.0f + 33.0f + 7.5f, st->eloChange[k] > 0 ? COL_OK : COL_MAL, change, 0.0f);
        }
    }
}

static float Hub_HistoryCard(float y) {
    const char* note = NULL;
    float body = 140.0f, ty;

    if (hubSeason == 0) {
        note = T(TXT_HUB_HISTORY_S1);
    } else if (hubStats.eloCount < 2) {
        note = T(TXT_HUB_HISTORY_FEW);
    }
    if (note) {
        body = Hub_Empty(0.0f, 0.0f, HUB_CW - HUB_PAD * 2.0f, note, false);
    }
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_HUB_HISTORY), NULL) + 16.0f;
    if (note) {
        Hub_Empty(HUB_IN + HUB_PAD, ty, HUB_CW - HUB_PAD * 2.0f, note, true);
    } else if (Hub_Visible(ty, body)) {
        Hub_Chart(HUB_IN + HUB_PAD, ty, HUB_CW - HUB_PAD * 2.0f, body);
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static int Name_Lines(int font, const char* text, float width, char* first, size_t size, const char** rest) {
    const char* p;
    const char* cut = NULL;
    char probe[96];

    *rest = NULL;
    if (Caps_Width(font, text, 0.66f) <= width) {
        SDL_strlcpy(first, text, size);
        return 1;
    }
    for (p = text; *p; p++) {
        if (*p == ' ') {
            SDL_strlcpy(probe, text, SDL_min(sizeof(probe), (size_t)(p - text + 1)));
            if (Caps_Width(font, probe, 0.66f) <= width) {
                cut = p;
            }
        }
    }
    if (!cut) {
        SDL_strlcpy(first, text, size);
        return 1;
    }
    SDL_strlcpy(first, text, SDL_min(size, (size_t)(cut - text + 1)));
    *rest = cut + 1;
    return 2;
}

static float Hub_Grid(float x, float y, float w, int count, const int* order, const char* const* names, const char* const* icons, const char* const* data,
                      bool draw) {
    float col = (w - 10.0f * 7.0f) / 8.0f, rowH = 0.0f, top = y;
    int i;

    for (i = 0; i < count; i++) {
        char first[96];
        const char* rest;
        int lines = Name_Lines(FONT_HUB_WEAPON, names[order[i]], col, first, sizeof(first), &rest);
        float h = 36.0f + 6.0f + 13.75f * (float)lines + 6.0f + 16.0f, cx = x + (col + 10.0f) * (float)(i % 8) + col * 0.5f;

        if (i % 8 == 0 && i) {
            y += rowH + 22.0f;
            rowH = 0.0f;
        }
        rowH = SDL_max(rowH, h);
        if (draw && Hub_Visible(y, h)) {
            Hub_Icon(icons[order[i]], cx, y + 18.0f, 36.0f);
            Hub_CapsCenter(FONT_HUB_WEAPON, cx, y + 42.0f + 6.9f, tone.ink, first, 0.66f);
            if (rest) {
                Hub_CapsCenter(FONT_HUB_WEAPON, cx, y + 42.0f + 13.75f + 6.9f, tone.ink, rest, 0.66f);
            }
            Hub_Center(FONT_HUB_DATO, cx, y + 42.0f + 13.75f * (float)lines + 6.0f + 8.0f, tone.ink2, data[i]);
        }
    }
    return count ? y + rowH - top : 0.0f;
}

static float Hub_IconsCard(float y, bool medals) {
    static char data[16][32];
    const char* list[16];
    const hubStats_t* st = &hubStats;
    const char* note;
    char text[160];
    int order[16], count = 0, i;
    float body, ty, inner = HUB_CW - HUB_PAD * 2.0f;

    if (medals) {
        for (i = 0; i < st->medalCount; i++) {
            order[count] = st->medalOrder[i];
            Num_Text(st->medal[order[count]], data[count], sizeof(data[0]));
            list[count] = data[count];
            count++;
        }
    } else {
        for (i = 0; i < st->weaponCount; i++) {
            char acc[16];
            int k = st->weaponOrder[i];

            if (k == 8) {
                continue;
            }
            Acc_Text(st->weapons[k].acc, acc, sizeof(acc));
            SDL_snprintf(data[count], sizeof(data[0]), T(TXT_HUB_ACC), acc);
            list[count] = data[count];
            order[count++] = k;
        }
    }
    if (!count) {
        if (hubSeason < HUB_SEASONS - 1) {
            SDL_snprintf(text, sizeof(text), T(medals ? TXT_HUB_NO_MEDALS_IN : TXT_HUB_NO_WEAPONS_IN), hubModeName[hubMode], Season_Name(hubSeason));
        } else {
            SDL_snprintf(text, sizeof(text), T(medals ? TXT_HUB_NO_MEDALS : TXT_HUB_NO_WEAPONS), hubModeName[hubMode]);
        }
        note = text;
        body = Hub_Empty(0.0f, 0.0f, inner, note, false);
        ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(medals ? TXT_HUB_MEDALS : TXT_HUB_ACCURACY), NULL) + 16.0f;
        Hub_Empty(HUB_IN + HUB_PAD, ty, inner, note, true);
        return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
    }
    body = Hub_Grid(0.0f, 0.0f, inner, count, order, medals ? hubMedalName : hubWeaponName, medals ? hubMedalIcon : hubWeaponIcon, list, false);
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 18.0f + body, T(medals ? TXT_HUB_MEDALS : TXT_HUB_ACCURACY), NULL) + 18.0f;
    Hub_Grid(HUB_IN + HUB_PAD, ty, inner, count, order, medals ? hubMedalName : hubWeaponName, medals ? hubMedalIcon : hubWeaponIcon, list, true);
    return y + HUB_PAD * 2.0f + 24.0f + 18.0f + body;
}

static void Game_Columns(float x, float w, float* col) {
    float fr = (w - 432.0f - 84.0f) / 2.6f;

    col[0] = x;
    col[1] = col[0] + 40.0f + 14.0f;
    col[2] = col[1] + 64.0f + 14.0f;
    col[3] = col[2] + fr * 1.8f + 14.0f;
    col[4] = col[3] + fr * 0.8f + 14.0f;
    col[5] = col[4] + 144.0f + 14.0f;
    col[6] = col[5] + 72.0f + 14.0f;
    col[7] = col[6] + 112.0f;
}

static void Hub_GameHead(float x, float w, float mid) {
    static const int labels[5] = {TXT_HUB_COL_SERVER, TXT_HUB_COL_VS, TXT_HUB_COL_FRAGS, TXT_HUB_COL_ELO, TXT_HUB_COL_DATE};
    float col[8];
    int i;

    Game_Columns(x + 8.0f, w - 16.0f, col);
    for (i = 0; i < 5; i++) {
        Draw_Caps(FONT_HUB_MONO, col[2 + i], mid, tone.ink2, T(labels[i]), 1.6f);
    }
}

static void Hub_GameRow(const hubGame_t* g, int index, float x, float y, float w) {
    char line[96];
    float col[8], mid = y + 27.0f, hot;
    Uint32 c;

    hot = Hub_Hit(HIT_MATCH, index, g->id, x, y, w, 54.0f);
    Hub_RowBack(x, y, w, 54.0f, hot);
    Game_Columns(x + 8.0f, w - 16.0f, col);
    c = g->win ? COL_OK : g->draw ? tone.ink2 : COL_MAL;
    Hub_Center(FONT_HUB_RESULT, col[0] + 20.0f, mid, c, g->win ? "W" : g->draw ? "E" : "L");
    Hub_Shot(g->map, col[1], mid - 20.0f, 64.0f, 40.0f, 6.0f, 1.0f);
    Draw_CapsFit(FONT_HUB_SEASON, col[2], mid - 8.0f, tone.ink, g->server, 0.4f, col[3] - col[2] - 14.0f);
    SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(g->mode), Map_Title(g->map));
    Draw_CapsFit(FONT_HUB_MAPLINE, col[2], mid + 9.0f, tone.ink2, line, 0.69f, col[3] - col[2] - 14.0f);
    if (g->rival[0]) {
        Draw_NameFit(FONT_HUB_RIVAL, col[3], mid, tone.ink, g->rival, 0.6f, col[4] - col[3] - 14.0f);
    } else {
        Hub_Plain(FONT_HUB_RIVAL, col[3], mid, tone.ink2, "-", 0.0f);
    }
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_GAME_FRAGS), g->kills, g->deaths);
    Hub_Fit(FONT_HUB_DATO, col[4], mid, tone.ink2, line, col[5] - col[4] - 14.0f);
    if (g->counts && g->elo != 0) {
        SDL_snprintf(line, sizeof(line), "%+d", g->elo);
        Hub_Plain(FONT_HUB_GLOBEB, col[5], mid, g->elo > 0 ? COL_OK : COL_MAL, line, 0.0f);
    } else {
        Hub_Plain(FONT_HUB_GLOBEB, col[5], mid, tone.ink2, "-", 0.0f);
    }
    line[0] = '\0';
    if (g->month) {
        Date_Text(line, sizeof(line), T(TXT_DATE_DAY_MONTH), -1, g->day, g->month, 0);
    }
    Hub_Fit(FONT_HUB_DATO, col[6], mid, tone.ink2, line, col[7] - col[6]);
}

static float Hub_RecentCard(float y) {
    const hubStats_t* st = &hubStats;
    char text[160];
    float body, ty, x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, bw;
    int i;

    if (!st->gameCount) {
        if (hubSeason < HUB_SEASONS - 1) {
            SDL_snprintf(text, sizeof(text), T(TXT_HUB_NO_GAMES_IN), hubModeName[hubMode], Season_Name(hubSeason));
        } else {
            SDL_snprintf(text, sizeof(text), T(TXT_HUB_NO_GAMES), hubModeName[hubMode]);
        }
        body = Hub_Empty(0.0f, 0.0f, w, text, false);
        ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_HUB_RECENT), NULL) + 16.0f;
        Hub_Empty(x, ty, w, text, true);
        return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
    }
    body = 28.0f + (float)st->gameCount * 54.0f;
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_HUB_RECENT), NULL) + 16.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SEE_ALL), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_ALL, HUB_IN + HUB_CW - HUB_PAD - bw, y + HUB_PAD - 8.0f, T(TXT_HUB_SEE_ALL), tone.p3, tone.p4);
    Hub_GameHead(x, w, ty + 10.0f);
    for (i = 0; i < st->gameCount; i++) {
        float ry = ty + 28.0f + 54.0f * (float)i;

        if (Hub_Visible(ry, 54.0f)) {
            Hub_GameRow(&st->games[i], i, x, ry, w);
        }
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static float Hub_Status(float y, const slot_t* s, int failText) {
    int status = *(const int*)s->shown;

    if (!Slot_Ready(s)) {
        return Hub_Note(y, T(TXT_HUB_LOADING));
    }
    return Hub_Note(y, T(status == PRO_MISSING ? TXT_PRO_MISSING : failText));
}

static float Hub_ProfileView(float y) {
    static const char* modes[HUB_MODES];
    static const char* seasons[HUB_SEASONS];
    static char seasonText[HUB_SEASONS][24];
    float bio;
    int i;

    if (!hubWho[0]) {
        return Hub_Note(y, T(TXT_PRO_MISSING));
    }
    if (!Slot_Ready(&slotPlayer) || hubPlayer.status != PRO_READY) {
        return Hub_Status(y, &slotPlayer, TXT_PRO_FAILED);
    }
    for (i = 0; i < HUB_MODES; i++) {
        modes[i] = hubModeName[i];
    }
    for (i = 0; i < HUB_SEASONS; i++) {
        SDL_strlcpy(seasonText[i], Season_Name(i), sizeof(seasonText[i]));
        seasons[i] = seasonText[i];
    }
    y = Hub_Header(y) + HUB_SECTION;
    if (hubPlayer.bio[0]) {
        bio = Para_Height(FONT_HUB_BIO, HUB_CW - HUB_PAD * 2.0f, 24.0f, hubPlayer.bio);
        Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 12.0f + bio, T(TXT_HUB_ABOUT), NULL);
        Draw_Para(FONT_HUB_BIO, HUB_IN + HUB_PAD, y + HUB_PAD + 24.0f + 12.0f, HUB_CW - HUB_PAD * 2.0f, 24.0f, tone.ink, hubPlayer.bio);
        y += HUB_PAD * 2.0f + 24.0f + 12.0f + bio + HUB_SECTION;
    }
    Hub_Tabs(BTN_HUB_MODE_0, HUB_MODES, modes, hubMode, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
    Hub_Tabs(BTN_HUB_SEASON_0, HUB_SEASONS, seasons, hubSeason, HUB_IN, y + 44.0f, FONT_HUB_SEASON, 0.78f, 20.0f);
    y += 54.0f + 24.0f;
    if (!Slot_Ready(&slotStats) || hubStats.status != PRO_READY) {
        return Hub_Status(y, &slotStats, TXT_HUB_FAILED);
    }
    y = Hub_StatsCard(y) + HUB_SECTION;
    y = Hub_HistoryCard(y) + HUB_SECTION;
    y = Hub_IconsCard(y, false) + HUB_SECTION;
    y = Hub_IconsCard(y, true) + HUB_SECTION;
    return Hub_ProDemos(Hub_RecentCard(y));
}

static float Hub_Pages(float y, int page, int pages) {
    char line[48];
    float pw, nw, mid = y + 20.0f;

    if (pages <= 1) {
        return y;
    }
    pw = Hub_Button(BTN_HUB_PREV, HUB_IN + HUB_PAD, y, T(TXT_HUB_PREV), tone.p3, tone.p4);
    nw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_NEXT), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_NEXT, HUB_IN + HUB_CW - HUB_PAD - nw, y, T(TXT_HUB_NEXT), tone.p3, tone.p4);
    if (page <= 1) {
        buttons[BTN_HUB_PREV].visible = false;
    }
    if (page >= pages) {
        buttons[BTN_HUB_NEXT].visible = false;
    }
    (void)pw;
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_PAGE), page, pages);
    Hub_Center(FONT_HUB_DATO, HUB_IN + HUB_CW * 0.5f, mid, tone.ink2, line);
    return y + 40.0f;
}

static float Hub_GamesView(float y) {
    static const char* modes[HUB_MODES + 1];
    const hubGames_t* gs = &hubGames;
    const char* modeName = hubGamesMode ? hubModeName[hubGamesMode - 1] : NULL;
    char line[128], num[24];
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body;
    int i;

    if (!hubWho[0]) {
        return Hub_Note(y, T(TXT_PRO_MISSING));
    }
    modes[0] = T(TXT_HUB_ALL);
    for (i = 0; i < HUB_MODES; i++) {
        modes[i + 1] = hubModeName[i];
    }
    if (Slot_Ready(&slotGames) && gs->status == PRO_READY) {
        Num_Text(gs->total, num, sizeof(num));
        if (!gs->total) {
            if (modeName) {
                SDL_snprintf(line, sizeof(line), T(TXT_HUB_NO_GAMES), modeName);
            } else {
                SDL_strlcpy(line, T(TXT_HUB_NONE_YET), sizeof(line));
            }
        } else if (modeName) {
            SDL_snprintf(line, sizeof(line), T(gs->total == 1 ? TXT_HUB_COUNT_MODE_ONE : TXT_HUB_COUNT_MODE), num, modeName);
        } else {
            SDL_snprintf(line, sizeof(line), T(gs->total == 1 ? TXT_HUB_COUNT_ALL_ONE : TXT_HUB_COUNT_ALL), num);
        }
        Hub_Plain(FONT_HUB_BIO, HUB_IN, y + 10.0f, tone.ink2, line, 0.0f);
    }
    y += 40.0f;
    Hub_Tabs(BTN_HUB_MODE_0, HUB_MODES + 1, modes, hubGamesMode, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
    y += 20.0f + 24.0f;
    if (!Slot_Ready(&slotGames) || gs->status != PRO_READY) {
        return Hub_Status(y, &slotGames, TXT_HUB_FAILED);
    }
    if (!gs->count) {
        if (modeName) {
            SDL_snprintf(line, sizeof(line), T(TXT_HUB_EMPTY_MODE), modeName);
        } else {
            SDL_strlcpy(line, T(TXT_HUB_EMPTY_ALL), sizeof(line));
        }
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    body = 28.0f + (float)gs->count * 54.0f + (gs->pages > 1 ? 24.0f + 40.0f : 0.0f);
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    Hub_GameHead(x, w, ty + 10.0f);
    for (i = 0; i < gs->count; i++) {
        float ry = ty + 28.0f + 54.0f * (float)i;

        if (Hub_Visible(ry, 54.0f)) {
            Hub_GameRow(&gs->games[i], i, x, ry, w);
        }
    }
    Hub_Pages(ty + 28.0f + 54.0f * (float)gs->count + 24.0f, gs->page, gs->pages);
    return y + HUB_PAD * 2.0f + body;
}

static float Demo_WatchWidth(void) {
    return 32.0f;
}

static void Demo_Columns(float x, float w, float* col) {
    float bw = Demo_WatchWidth(), fr = (w - 64.0f - 92.0f - 44.0f - 64.0f - bw - 8.0f - 32.0f - 14.0f * 6.0f) / 2.5f;

    col[0] = x;
    col[1] = col[0] + 64.0f + 14.0f;
    col[2] = col[1] + fr * 1.5f + 14.0f;
    col[3] = col[2] + fr + 14.0f;
    col[4] = col[3] + 92.0f + 14.0f;
    col[5] = col[4] + 44.0f + 14.0f;
    col[6] = col[5] + 64.0f + 14.0f;
    col[7] = col[6] + bw + 8.0f;
    col[8] = col[7] + 32.0f;
}

static void Demo_Head(float x, float w, float mid) {
    static const int labels[5] = {TXT_HUB_COL_SERVER, TXT_DEMO_BY, TXT_DEMO_RESULT, TXT_DEMO_TIME, TXT_DEMO_SIZE};
    float col[9];
    int i;

    Demo_Columns(x + 8.0f, w - 16.0f, col);
    for (i = 0; i < 5; i++) {
        Draw_Caps(FONT_HUB_MONO, col[1 + i], mid, tone.ink2, T(labels[i]), 1.6f);
    }
}

static void Date_Text(char* out, size_t size, const char* pattern, int weekday, int day, int month, int year) {
    size_t n = 0;

    while (*pattern && n + 1 < size) {
        const char* add = NULL;
        char number[16];

        if (pattern[0] == '{' && pattern[1] && pattern[2] == '}') {
            switch (pattern[1]) {
                case 'W':
                    add = weekday >= 0 && weekday < 7 ? T(TXT_DAY_0 + weekday) : "";
                    break;
                case 'M':
                    add = month >= 1 && month <= 12 ? T(TXT_MONTHF_1 + month - 1) : "";
                    break;
                case 'L':
                    add = month >= 1 && month <= 12 ? T(TXT_MONTH_1 + month - 1) : "";
                    break;
                case 'm':
                    SDL_snprintf(number, sizeof(number), "%d", month);
                    add = number;
                    break;
                case 'd':
                    SDL_snprintf(number, sizeof(number), "%d", day);
                    add = number;
                    break;
                case 'y':
                    SDL_snprintf(number, sizeof(number), "%d", year);
                    add = number;
                    break;
                default:
                    break;
            }
        }
        if (add) {
            n += SDL_strlcpy(out + n, add, size - n);
            if (n >= size) {
                n = size - 1;
            }
            pattern += 3;
        } else {
            out[n++] = *pattern++;
        }
    }
    out[n] = '\0';
}

static void Demo_Size(int bytes, char* out, size_t size) {
    if (bytes >= 1024 * 1024) {
        int tenths = (int)((float)bytes / (1024.0f * 1024.0f) * 10.0f + 0.5f);

        SDL_snprintf(out, size, T(TXT_SIZE_MB), tenths / 10, tenths % 10);
    } else {
        SDL_snprintf(out, size, T(TXT_SIZE_KB), SDL_max(1, (bytes + 512) / 1024));
    }
}

static void Demo_DayName(const char* day, char* out, size_t size) {
    SDL_DateTime now, ago;
    SDL_Time t;
    char today[12] = "", yesterday[12] = "";
    int y, m, d, wd;

    if (SDL_GetCurrentTime(&t) && SDL_TimeToDateTime(t, &now, true) && SDL_TimeToDateTime(t - (SDL_Time)86400 * SDL_NS_PER_SECOND, &ago, true)) {
        SDL_snprintf(today, sizeof(today), "%04d-%02d-%02d", now.year, now.month, now.day);
        SDL_snprintf(yesterday, sizeof(yesterday), "%04d-%02d-%02d", ago.year, ago.month, ago.day);
    }
    if (!SDL_strcmp(day, today)) {
        SDL_strlcpy(out, T(TXT_DEMO_TODAY), size);
    } else if (!SDL_strcmp(day, yesterday)) {
        SDL_strlcpy(out, T(TXT_DEMO_YESTERDAY), size);
    } else if (SDL_sscanf(day, "%d-%d-%d", &y, &m, &d) == 3 && m >= 1 && m <= 12 && (wd = SDL_GetDayOfWeek(y, m, d)) >= 0) {
        Date_Text(out, size, T(TXT_DATE_WEEKDAY), wd, d, m, y);
    } else {
        SDL_strlcpy(out, day, size);
    }
}

static float Row_Fill(int kind, int index, bool profile, float x, float y, float w, float h, Uint32* ink) {
    float hot = Hub_Hit(kind, index, profile ? "p" : "", x, y, w, h);

    Draw_Round(x, y, w, h, 6.0f, Col_Mix(tone.p3, tone.p4, hot));
    *ink = Col_Mix(tone.ink2, tone.ink, hot);
    return hot;
}

static void Demo_Row(const hubDemos_t* ds, int index, bool profile, float x, float y, float w) {
    const hubDemo_t* d = &ds->demos[index];
    char line[160];
    float col[9], mid = y + DEMO_ROW * 0.5f, nx, bh = 32.0f, by = mid - bh * 0.5f;
    bool busy = Demo_Busy() && !SDL_strcmp(demoName, d->local), failed = demoFail[0] && !SDL_strcmp(demoFail, d->local);
    Uint32 ink;

    Demo_Columns(x + 8.0f, w - 16.0f, col);
    Hub_Shot(d->map, col[0], mid - 20.0f, 64.0f, 40.0f, 6.0f, 1.0f);
    Draw_CapsFit(FONT_HUB_SEASON, col[1], mid - 8.0f, tone.ink, d->server[0] ? d->server : "-", 0.4f, col[2] - col[1] - 14.0f);
    if (failed) {
        Hub_Fit(FONT_HUB_DATO, col[1], mid + 9.0f, COL_MAL, T(TXT_DEMO_FAILED), col[2] - col[1] - 14.0f);
    } else {
        SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(d->mode), Map_Title(d->map));
        Draw_CapsFit(FONT_HUB_MAPLINE, col[1], mid + 9.0f, tone.ink2, line, 0.69f, col[2] - col[1] - 14.0f);
    }
    if (d->raw[0]) {
        float hot = 0.0f, end;

        nx = Hub_Badges(d->raw, d->avatar, d->country, d->clan, d->clanPic, d->clanTag, col[2], mid);
        end = col[3] - 14.0f;
        if (d->steamId[0] && SDL_strcmp(d->steamId, hubDemoWho)) {
            hot = Hub_Hit(HIT_PLAYER, index, d->steamId, col[2], mid - 14.0f, end - col[2], 28.0f);
        }
        Draw_NameFit(FONT_HUB_RIVAL, nx, mid, Col_Mix(tone.ink, COL_PURE, hot), d->raw, 0.6f, end - nx);
    } else {
        Hub_Plain(FONT_HUB_RIVAL, col[2], mid, tone.ink2, "-", 0.0f);
    }
    if (d->spec) {
        Hub_Plain(FONT_HUB_DATO, col[3], mid, tone.ink2, T(TXT_DEMO_LOOKING), 0.0f);
    } else if (d->result && d->score) {
        float rw = Caps_Width(FONT_HUB_GLOBEB, "W", 0.0f) + 8.0f;

        Hub_Plain(FONT_HUB_GLOBEB, col[3], mid, d->result == 1 ? COL_OK : COL_MAL, d->result == 1 ? "W" : "L", 0.0f);
        SDL_snprintf(line, sizeof(line), "%d-%d", d->result == 1 ? d->hi : d->lo, d->result == 1 ? d->lo : d->hi);
        Hub_Plain(FONT_HUB_DATO, col[3] + rw, mid, tone.ink, line, 0.0f);
    } else {
        Hub_Fit(FONT_HUB_DATO, col[3], mid, tone.ink2, T(TXT_DEMO_NO_RESULT), col[4] - col[3] - 14.0f);
    }
    Hub_Plain(FONT_HUB_DATO, col[4], mid, tone.ink2, d->hour[0] ? d->hour : "-", 0.0f);
    Demo_Size(d->bytes, line, sizeof(line));
    Hub_Plain(FONT_HUB_DATO, col[5], mid, tone.ink2, line, 0.0f);
    Row_Fill(HIT_DEMO_PLAY, index, profile, col[6], by, col[7] - 8.0f - col[6], bh, &ink);
    if (busy && demoWatch) {
        float p = Demo_Progress();

        Draw_Round(col[6], by + bh * (1.0f - p), 32.0f, bh * p, 6.0f, Col_Alpha(COL_GOLD, 0.35f));
    }
    Draw_Spin(&iconPlay, col[6] + (32.0f - CHECK_ICON) * 0.5f + 1.0f, mid - CHECK_ICON * 0.5f, 0.0f, ink);
    if (d->have) {
        Draw_Round(col[7], by, 32.0f, bh, 6.0f, Col_Alpha(tone.p3, 0.5f));
        Draw_Spin(&iconCheck, col[7] + (32.0f - CHECK_ICON) * 0.5f, mid - CHECK_ICON * 0.5f, 0.0f, COL_OK);
    } else {
        float ax = col[7] + 16.0f;

        Row_Fill(HIT_DEMO_GET, index, profile, col[7], by, 32.0f, bh, &ink);
        if (busy && !demoWatch) {
            float p = Demo_Progress();

            Draw_Round(col[7], by + bh * (1.0f - p), 32.0f, bh * p, 6.0f, Col_Alpha(COL_GOLD, 0.35f));
        }
        if (failed) {
            ink = COL_MAL;
        }
        Draw_Rect(ax - 1.0f, mid - 8.0f, 2.0f, 11.0f, ink);
        Draw_Spin(&iconMore, ax - MORE_ICON * 0.5f, mid - MORE_ICON * 0.5f + 1.0f, 180.0f, ink);
        Draw_Rect(ax - 7.0f, mid + 8.0f, 14.0f, 2.0f, ink);
    }
}

static int Demo_Groups(const hubDemos_t* ds, int count) {
    int i, n = 0;

    for (i = 0; i < count; i++) {
        n += !i || SDL_strcmp(ds->demos[i].day, ds->demos[i - 1].day);
    }
    return n;
}

static float Demo_ListHeight(const hubDemos_t* ds, int count) {
    return 28.0f + (float)Demo_Groups(ds, count) * DEMO_DAY + (float)count * DEMO_ROW;
}

static float Demo_List(const hubDemos_t* ds, int count, bool profile, float x, float y, float w) {
    char day[64];
    int i;

    Demo_Head(x, w, y + 10.0f);
    y += 28.0f;
    for (i = 0; i < count; i++) {
        if (!i || SDL_strcmp(ds->demos[i].day, ds->demos[i - 1].day)) {
            if (Hub_Visible(y, DEMO_DAY)) {
                if (i) {
                    Draw_Rect(x + 8.0f, y + 6.0f, w - 16.0f, 1.0f, Col_Alpha(tone.ink2, 0.18f));
                }
                Demo_DayName(ds->demos[i].day, day, sizeof(day));
                Draw_Caps(FONT_HUB_SEASON, x + 8.0f, y + DEMO_DAY * 0.5f + 4.0f, tone.ink, day, 0.78f);
            }
            y += DEMO_DAY;
        }
        if (Hub_Visible(y, DEMO_ROW)) {
            Demo_Row(ds, i, profile, x, y, w);
        }
        y += DEMO_ROW;
    }
    return y;
}

typedef struct {
    char file[128], title[128], map[32], mode[16], day[12], hour[8];
    Sint64 bytes;
    SDL_Time when;
} localDemo_t;
static localDemo_t localDemos[LOCAL_MAX];
static int localCount;

static bool Local_Word(const char* s, size_t most, bool digits) {
    size_t n = SDL_strlen(s), i;

    if (n < 2 || n >= most) {
        return false;
    }
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];

        if (!SDL_isalpha(c) && !(digits && (SDL_isdigit(c) || c == '_'))) {
            return false;
        }
    }
    return true;
}

static void Local_Parse(localDemo_t* d) {
    char base[128], *p, sep;
    const char* field[6];
    int n = 0;
    size_t i;

    SDL_strlcpy(base, d->file, sizeof(base));
    p = SDL_strrchr(base, '.');
    if (p) {
        *p = '\0';
    }
    SDL_strlcpy(d->title, base, sizeof(d->title));
    d->map[0] = d->mode[0] = '\0';
    sep = SDL_strchr(base, '~') ? '~' : '-';
    p = base;
    while (n < 6) {
        char* cut = SDL_strchr(p, sep);

        field[n++] = p;
        if (!cut) {
            break;
        }
        *cut = '\0';
        p = cut + 1;
    }
    if (sep == '~' && n >= 4) {
        field[0] = field[2];
        field[1] = field[3];
    } else if (sep == '-' && n >= 5 && !SDL_strcasecmp(field[1], "vs")) {
        int k = 4;

        while (k < n && !SDL_isdigit((unsigned char)field[k][0])) {
            k++;
        }
        if (k >= n) {
            return;
        }
        field[0] = "Duel";
        field[1] = field[k - 1];
    } else if (sep == '-' && n >= 3) {
        int k = 2;

        while (k < n && !SDL_isdigit((unsigned char)field[k][0])) {
            k++;
        }
        if (k >= n) {
            return;
        }
        field[1] = field[k - 1];
    } else {
        return;
    }
    if (!Local_Word(field[0], sizeof(d->mode), false) || !Local_Word(field[1], sizeof(d->map), true)) {
        return;
    }
    SDL_strlcpy(d->mode, field[0], sizeof(d->mode));
    SDL_strlcpy(d->map, field[1], sizeof(d->map));
    for (i = 0; d->map[i]; i++) {
        d->map[i] = (char)SDL_tolower((unsigned char)d->map[i]);
    }
}

static SDL_EnumerationResult SDLCALL Local_Each(void* data, const char* dir, const char* name) {
    char path[1200];
    const char* ext = SDL_strrchr(name, '.');
    SDL_PathInfo info;
    SDL_DateTime dt;
    localDemo_t* d;

    (void)data;
    if (!ext || SDL_strncasecmp(ext, ".dm_", 4) || SDL_strlen(name) >= sizeof(localDemos[0].file) || !Demo_SafeName(name)) {
        return SDL_ENUM_CONTINUE;
    }
    SDL_snprintf(path, sizeof(path), "%s%s", dir, name);
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) {
        return SDL_ENUM_CONTINUE;
    }
    if (localCount < LOCAL_MAX) {
        d = &localDemos[localCount++];
    } else {
        int i, oldest = 0;

        for (i = 1; i < localCount; i++) {
            if (localDemos[i].when < localDemos[oldest].when) {
                oldest = i;
            }
        }
        if (info.modify_time <= localDemos[oldest].when) {
            return SDL_ENUM_CONTINUE;
        }
        d = &localDemos[oldest];
    }
    SDL_zerop(d);
    SDL_strlcpy(d->file, name, sizeof(d->file));
    d->bytes = (Sint64)info.size;
    d->when = info.modify_time;
    if (SDL_TimeToDateTime(info.modify_time, &dt, true)) {
        SDL_snprintf(d->day, sizeof(d->day), "%04d-%02d-%02d", dt.year, dt.month, dt.day);
        SDL_snprintf(d->hour, sizeof(d->hour), "%02d:%02d", dt.hour, dt.minute);
    }
    Local_Parse(d);
    return SDL_ENUM_CONTINUE;
}

static int SDLCALL Local_Newer(const void* a, const void* b) {
    SDL_Time ta = ((const localDemo_t*)a)->when, tb = ((const localDemo_t*)b)->when;

    return ta < tb ? 1 : ta > tb ? -1 : 0;
}

static void Local_Scan(void) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%sbaseqz/demos", basePath);
    localCount = 0;
    SDL_EnumerateDirectory(path, Local_Each, NULL);
    if (localCount > 1) {
        SDL_qsort(localDemos, (size_t)localCount, sizeof(localDemos[0]), Local_Newer);
    }
    localAt = SDL_GetTicks();
}

static void Local_Folder(void) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%sbaseqz/demos", basePath);
    SDL_CreateDirectory(path);
    Path_Reveal(path);
}

static void Local_Row(const localDemo_t* d, int index, float x, float y, float w, const float* col) {
    char line[160], size[24];
    float mid = y + LOCAL_ROW * 0.5f, bh = 32.0f, by = mid - bh * 0.5f;
    Uint32 ink;

    Hub_Shot(d->map, x + 8.0f, mid - 20.0f, 64.0f, 40.0f, 6.0f, 1.0f);
    if (d->map[0]) {
        SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(d->mode), Map_Title(d->map));
        Draw_CapsFit(FONT_HUB_SEASON, col[0], mid - 8.0f, tone.ink, line, 0.4f, col[1] - col[0] - 14.0f);
        Hub_Fit(FONT_HUB_DATO, col[0], mid + 10.0f, tone.ink2, d->file, col[1] - col[0] - 14.0f);
    } else {
        Hub_Fit(FONT_HUB_RIVAL, col[0], mid, tone.ink, d->title, col[1] - col[0] - 14.0f);
    }
    Hub_Plain(FONT_HUB_DATO, col[1], mid, tone.ink2, d->hour[0] ? d->hour : "-", 0.0f);
    Demo_Size((int)SDL_min(d->bytes, (Sint64)SDL_MAX_SINT32), size, sizeof(size));
    Hub_Plain(FONT_HUB_DATO, col[2], mid, tone.ink2, size, 0.0f);
    Row_Fill(HIT_LOCAL_PLAY, index, false, col[3], by, 32.0f, bh, &ink);
    Draw_Spin(&iconPlay, col[3] + (32.0f - CHECK_ICON) * 0.5f + 1.0f, mid - CHECK_ICON * 0.5f, 0.0f, ink);
}

static float Local_View(float y, float top) {
    char day[64];
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, bw = Caps_Width(FONT_BOXBTN, T(TXT_DEMO_FOLDER), TRACK_BUTTON) + 36.0f;
    float col[4], ty, body, ry;
    int i, groups = 0;

    Hub_Button(BTN_HUB_FOLDER, HUB_IN + HUB_CW - bw, top + 10.0f - 20.0f, T(TXT_DEMO_FOLDER), tone.p3, tone.p4);
    if (!localAt || SDL_GetTicks() - localAt > 5000) {
        Local_Scan();
    }
    if (!localCount) {
        body = Hub_Empty(0.0f, 0.0f, w, T(TXT_DEMO_LOCAL_EMPTY), false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, T(TXT_DEMO_LOCAL_EMPTY), true);
        return y + HUB_PAD * 2.0f + body;
    }
    for (i = 0; i < localCount; i++) {
        groups += !i || SDL_strcmp(localDemos[i].day, localDemos[i - 1].day);
    }
    body = 28.0f + (float)groups * DEMO_DAY + (float)localCount * LOCAL_ROW;
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    col[3] = x + w - 8.0f - 32.0f;
    col[2] = col[3] - 14.0f - 72.0f;
    col[1] = col[2] - 14.0f - 56.0f;
    col[0] = x + 8.0f + 64.0f + 14.0f;
    Draw_Caps(FONT_HUB_MONO, col[0], ty + 10.0f, tone.ink2, T(TXT_DEMO_NAME), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[1], ty + 10.0f, tone.ink2, T(TXT_DEMO_TIME), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[2], ty + 10.0f, tone.ink2, T(TXT_DEMO_SIZE), 1.6f);
    ry = ty + 28.0f;
    for (i = 0; i < localCount; i++) {
        if (!i || SDL_strcmp(localDemos[i].day, localDemos[i - 1].day)) {
            if (Hub_Visible(ry, DEMO_DAY)) {
                if (i) {
                    Draw_Rect(x + 8.0f, ry + 6.0f, w - 16.0f, 1.0f, Col_Alpha(tone.ink2, 0.18f));
                }
                Demo_DayName(localDemos[i].day, day, sizeof(day));
                Draw_Caps(FONT_HUB_SEASON, x + 8.0f, ry + DEMO_DAY * 0.5f + 4.0f, tone.ink, day, 0.78f);
            }
            ry += DEMO_DAY;
        }
        if (Hub_Visible(ry, LOCAL_ROW)) {
            Local_Row(&localDemos[i], i, x, ry, w, col);
        }
        ry += LOCAL_ROW;
    }
    return y + HUB_PAD * 2.0f + body;
}

static float Hub_DemosView(float y) {
    static const char* modes[HUB_DEMO_MODES + 1];
    const char* tabs[3] = {T(TXT_DEMO_LOCAL), T(TXT_DEMO_CLUB), T(TXT_DEMO_MINE)};
    const hubDemos_t* ds = &hubDemos;
    const char* modeName = hubDemoMode ? hubModeName[hubDemoModes[hubDemoMode - 1]] : NULL;
    char line[128];
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body;
    bool mine = Club_On();
    int i, selected = hubDemoLocal ? 0 : !hubDemoWho[0] ? 1 : mine && !SDL_strcmp(hubDemoWho, meProfile.steamId) ? 2 : -1;

    if (!mine) {
        return Local_View(y + 20.0f + 24.0f, y);
    }
    Hub_Tabs(BTN_HUB_SUB_0, 3, tabs, selected, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
    if (hubDemoLocal) {
        return Local_View(y + 20.0f + 24.0f, y);
    }
    modes[0] = T(TXT_HUB_ALL);
    for (i = 0; i < HUB_DEMO_MODES; i++) {
        modes[i + 1] = hubModeName[hubDemoModes[i]];
    }
    Hub_Tabs(BTN_HUB_MODE_0, HUB_DEMO_MODES + 1, modes, hubDemoMode, HUB_IN, y + 44.0f, FONT_HUB_SEASON, 0.78f, 20.0f);
    y += 54.0f + 24.0f;
    if (!Slot_Ready(&slotDemos) || ds->status != PRO_READY) {
        return Hub_Status(y, &slotDemos, TXT_HUB_FAILED);
    }
    if (!ds->count) {
        if (modeName) {
            SDL_snprintf(line, sizeof(line), T(TXT_DEMO_EMPTY_MODE), modeName);
        } else {
            SDL_strlcpy(line, T(TXT_DEMO_EMPTY), sizeof(line));
        }
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    body = Demo_ListHeight(ds, ds->count) + (ds->pages > 1 ? 24.0f + 40.0f : 0.0f);
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    Hub_Pages(Demo_List(ds, ds->count, false, x, ty, w) + 24.0f, ds->page, ds->pages);
    return y + HUB_PAD * 2.0f + body;
}

static float Hub_ProDemos(float y) {
    const hubDemos_t* ds = &hubProDemos;
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, body, ty, bw;
    int count;

    if (!Slot_Ready(&slotProDemos) || ds->status != PRO_READY) {
        return y;
    }
    y += HUB_SECTION;
    count = SDL_min(ds->count, HUB_DEMO_MINI);
    if (!count) {
        body = Hub_Empty(0.0f, 0.0f, w, T(TXT_DEMO_EMPTY), false);
        ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_DEMOS), NULL) + 16.0f;
        Hub_Empty(x, ty, w, T(TXT_DEMO_EMPTY), true);
        return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
    }
    body = Demo_ListHeight(ds, count);
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_DEMOS), NULL) + 16.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SEE_ALL), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_DEMOS_ALL, HUB_IN + HUB_CW - HUB_PAD - bw, y + HUB_PAD - 8.0f, T(TXT_HUB_SEE_ALL), tone.p3, tone.p4);
    Demo_List(ds, count, true, x, ty, w);
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static void Rank_Columns(float x, float w, bool clutch, float* col, float* width) {
    static const float fixedCa[9] = {52.0f, 0.0f, 128.0f, 80.0f, 96.0f, 64.0f, 48.0f, 64.0f, 56.0f};
    static const float fixed[7] = {52.0f, 0.0f, 128.0f, 80.0f, 48.0f, 64.0f, 56.0f};
    const float* f = clutch ? fixedCa : fixed;
    int n = clutch ? 9 : 7, i;
    float sum = 0.0f;

    for (i = 0; i < n; i++) {
        sum += f[i];
    }
    for (i = 0; i < n; i++) {
        width[i] = i == 1 ? w - sum - 10.0f * (float)(n - 1) : f[i];
        col[i] = i ? col[i - 1] + width[i - 1] + 10.0f : x;
    }
}

static float Hub_RankView(float y) {
    static const char* modes[HUB_RANK_MODES];
    const hubRanking_t* rk = &hubRank;
    int mode = hubRankModes[hubRankMode], labels[9], n, i, pages;
    bool clutch = mode == 0;
    float col[9], width[9], x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body;
    char line[128], num[24];

    for (i = 0; i < HUB_RANK_MODES; i++) {
        modes[i] = hubModeName[hubRankModes[i]];
    }
    Hub_Tabs(BTN_HUB_MODE_0, HUB_RANK_MODES, modes, hubRankMode, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
    y += 20.0f + 24.0f;
    if (!Slot_Ready(&slotRank) || rk->status != PRO_READY) {
        return Hub_Status(y, &slotRank, TXT_HUB_FAILED);
    }
    if (!rk->count) {
        SDL_snprintf(line, sizeof(line), T(TXT_HUB_RANK_EMPTY), hubModeName[mode]);
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    pages = (rk->total + HUB_RANK_PAGE - 1) / HUB_RANK_PAGE;
    body = 28.0f + (float)rk->count * RANK_ROW + (pages > 1 ? 24.0f + 40.0f : 0.0f);
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    Rank_Columns(x + 8.0f, w - 16.0f, clutch, col, width);
    n = 0;
    labels[n++] = TXT_HUB_COL_RANK;
    labels[n++] = TXT_HUB_COL_PLAYER;
    labels[n++] = TXT_HUB_COL_GAMES;
    labels[n++] = TXT_HUB_COL_WINS;
    if (clutch) {
        labels[n++] = TXT_HUB_COL_LAST;
        labels[n++] = TXT_HUB_CLUTCH;
    }
    labels[n++] = TXT_HUB_TIER;
    labels[n++] = TXT_HUB_COL_ELO;
    labels[n++] = TXT_HUB_COL_KD;
    for (i = 0; i < n; i++) {
        if (i == 1) {
            Draw_Caps(FONT_HUB_MONO, col[i], ty + 10.0f, tone.ink2, T(labels[i]), 1.6f);
        } else {
            Hub_CapsCenter(FONT_HUB_MONO, col[i] + width[i] * 0.5f, ty + 10.0f, tone.ink2, T(labels[i]), 1.6f);
        }
    }
    for (i = 0; i < rk->count; i++) {
        const hubRank_t* r = &rk->rows[i];
        const pic_t* cover = r->banner[0] ? Pic_Get("R:", r->banner) : NULL;
        float ry = ty + 28.0f + RANK_ROW * (float)i, mid = ry + RANK_ROW * 0.5f, hot, nx, fade = slideFade;
        int c = 2;

        if (!Hub_Visible(ry, RANK_ROW)) {
            continue;
        }
        hot = Hub_Hit(HIT_PLAYER, i, r->steamId, x, ry, w, RANK_ROW);
        if (r->inactive) {
            slideFade = fade * (0.45f + 0.45f * hot);
        }
        if (cover) {
            Draw_Banner(&cover->img, x, ry, w, RANK_ROW, 8.0f, (0.62f + 0.28f * hot) * cover->heat);
        } else {
            Hub_RowBack(x, ry, w, RANK_ROW, hot);
        }
        SDL_strlcpy(line, r->rank > 0 ? "" : "\xe2\x80\x94", sizeof(line));
        if (r->rank > 0) {
            SDL_snprintf(line, sizeof(line), "#%d", r->rank);
        }
        if (cover) {
            Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), line);
        }
        Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid, r->rank > 0 ? tone.ink : tone.ink2, line);
        nx = Hub_Badges(r->raw, r->avatar, r->country, r->clan, r->clanPic, r->clanTag, col[1], mid);
        if (cover) {
            runePlain = true;
            Draw_NameFit(FONT_HUB_RANKNAME, nx, mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), r->raw, 0.0f, col[1] + width[1] - nx);
            runePlain = false;
        }
        Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, r->raw, 0.0f, col[1] + width[1] - nx);
        SDL_snprintf(line, sizeof(line), "%d", r->games);
        Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
        c++;
        if (r->haveWin) {
            SDL_snprintf(line, sizeof(line), "%d %%", r->winRate);
        } else {
            SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
        }
        Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
        c++;
        if (clutch) {
            if (r->haveLast) {
                SDL_snprintf(line, sizeof(line), "%d", r->lastAlive);
            } else {
                SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            }
            Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
            c++;
            if (r->haveClutch) {
                SDL_snprintf(line, sizeof(line), "%d", r->clutches);
            } else {
                SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            }
            Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, line);
            c++;
        }
        Hub_Icon(hubTierImage[Tier_Of(r->rating)], col[c] + width[c] * 0.5f, mid, 24.0f);
        c++;
        SDL_snprintf(line, sizeof(line), "%d", r->rating);
        Hub_Center(FONT_HUB_RANKNUM, col[c] + width[c] * 0.5f, mid, tone.ink, line);
        c++;
        SDL_snprintf(num, sizeof(num), "%.2f", r->kd);
        Hub_Center(FONT_HUB_RANKSTAT, col[c] + width[c] * 0.5f, mid, tone.ink2, num);
        slideFade = fade;
    }
    Hub_Pages(ty + 28.0f + RANK_ROW * (float)rk->count + 24.0f, hubRankPage, pages);
    return y + HUB_PAD * 2.0f + body;
}

static float Clan_Flag(const char* avatar, float x, float mid, float w, float h, float radius) {
    const pic_t* pic = Pic_Get("c:", avatar[0] ? avatar : CLAN_DEFAULT_URL);

    if (pic) {
        Draw_RoundImage(&pic->img, x, mid - h * 0.5f, w, h, radius, Col_Gray(1.0f, pic->heat));
    } else {
        Draw_Round(x, mid - h * 0.5f, w, h, radius, tone.p3);
    }
    return x + w;
}

static void Clan_Columns(float x, float w, float* col, float* width) {
    static const float fixed[6] = {52.0f, 0.0f, 96.0f, 48.0f, 64.0f, 56.0f};
    float sum = 0.0f;
    int i;

    for (i = 0; i < 6; i++) {
        sum += fixed[i];
    }
    for (i = 0; i < 6; i++) {
        width[i] = i == 1 ? w - sum - 50.0f : fixed[i];
        col[i] = i ? col[i - 1] + width[i - 1] + 10.0f : x;
    }
}

static void Clan_Head(float ty, const float* col, const float* width) {
    static const int labels[6] = {TXT_HUB_COL_RANK, TXT_CLAN_COL, TXT_CLAN_PEOPLE, TXT_HUB_TIER, TXT_HUB_COL_ELO, TXT_HUB_COL_KD};
    int i;

    for (i = 0; i < 6; i++) {
        if (i == 1) {
            Draw_Caps(FONT_HUB_MONO, col[i], ty + 10.0f, tone.ink2, T(labels[i]), 1.6f);
        } else {
            Hub_CapsCenter(FONT_HUB_MONO, col[i] + width[i] * 0.5f, ty + 10.0f, tone.ink2, T(labels[i]), 1.6f);
        }
    }
}

static float Clan_Pill(float x, float mid, bool draw) {
    const char* text = T(TXT_HUB_UNRANKED);
    float w = Caps_Width(FONT_HUB_MARK, text, 1.2f) + 18.0f;

    if (draw) {
        Draw_Round(x, mid - 9.0f, w, 18.0f, 9.0f, tone.p3);
        Draw_Caps(FONT_HUB_MARK, x + 9.0f, mid, tone.ink2, text, 1.2f);
    }
    return w;
}

static void Clan_Row(int index, float x, float y, float w, const float* col, const float* width) {
    const hubClan_t* c = &hubClans.clans[index];
    const pic_t* pic;
    float mid = y + CLAN_ROW * 0.5f, hot, nx, room, fade = slideFade, pill = c->ranked ? 0.0f : Clan_Pill(0.0f, 0.0f, false) + 10.0f;
    char line[48];

    hot = Hub_Hit(HIT_CLAN, index, "", x, y, w, CLAN_ROW);
    if (!c->ranked) {
        slideFade = fade * (0.45f + 0.35f * hot);
    }
    Hub_RowBack(x, y, w, CLAN_ROW, hot);
    if (c->ranked) {
        SDL_snprintf(line, sizeof(line), "#%d", c->rank);
        Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid, tone.ink, line);
    } else {
        Hub_Center(FONT_HUB_RANKNUM, col[0] + width[0] * 0.5f, mid, tone.ink2, "\xe2\x80\x94");
    }
    nx = Clan_Flag(c->avatar, col[1], mid, 44.0f, 22.0f, 6.0f) + 10.0f;
    pic = c->country[0] ? Pic_Get("f:", c->country) : NULL;
    if (pic) {
        Draw_Image(&pic->img, nx, mid - FLAG_SIDE * 0.5f, FLAG_SIDE, FLAG_SIDE, pic->heat);
    }
    nx += FLAG_SIDE + 10.0f;
    room = col[1] + width[1] - nx - pill;
    nx += Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, c->name, 0.0f, room);
    if (!c->ranked) {
        Clan_Pill(nx + 10.0f, mid, true);
    }
    SDL_snprintf(line, sizeof(line), "%d", c->members);
    Hub_Center(FONT_HUB_RANKSTAT, col[2] + width[2] * 0.5f, mid, tone.ink2, line);
    Hub_Icon(hubTierImage[Tier_Of(c->elo)], col[3] + width[3] * 0.5f, mid, 24.0f);
    SDL_snprintf(line, sizeof(line), "%d", c->elo);
    Hub_Center(FONT_HUB_RANKNUM, col[4] + width[4] * 0.5f, mid, tone.ink, line);
    SDL_snprintf(line, sizeof(line), "%.2f", c->kd);
    Hub_Center(FONT_HUB_RANKSTAT, col[5] + width[5] * 0.5f, mid, tone.ink2, line);
    slideFade = fade;
}

static float Hub_ClansView(float y) {
    static const char* modes[HUB_RANK_MODES];
    const hubClans_t* cs = &hubClans;
    float col[6], width[6], x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body;
    char line[160];
    int i;

    for (i = 0; i < HUB_RANK_MODES; i++) {
        modes[i] = hubModeName[hubRankModes[i]];
    }
    Hub_Tabs(BTN_HUB_MODE_0, HUB_RANK_MODES, modes, hubClansMode, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
    y += 20.0f + 24.0f;
    if (!Slot_Ready(&slotClans) || cs->status != PRO_READY) {
        return Hub_Status(y, &slotClans, TXT_HUB_FAILED);
    }
    if (!cs->count) {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_NONE_IN), Text_Upper(hubModeName[hubRankModes[hubClansMode]]));
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        return y + HUB_PAD * 2.0f + body;
    }
    body = 28.0f + (float)cs->count * CLAN_ROW;
    ty = Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
    Clan_Columns(x + 8.0f, w - 16.0f, col, width);
    Clan_Head(ty, col, width);
    for (i = 0; i < cs->count; i++) {
        float ry = ty + 28.0f + CLAN_ROW * (float)i;

        if (Hub_Visible(ry, CLAN_ROW)) {
            Clan_Row(i, x, ry, w, col, width);
        }
    }
    return y + HUB_PAD * 2.0f + body;
}

static const char* Clan_People(int count) {
    static char line[48];

    if (count == 1) {
        SDL_strlcpy(line, T(TXT_CLAN_ONE), sizeof(line));
    } else {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_MANY), count);
    }
    return line;
}

static float Clan_Header(float y) {
    const hubClanPage_t* cp = &hubClan;
    const pic_t* pic;
    char line[200], clean[96];
    float cover = SDL_floorf(HUB_CW * 215.0f / 1000.0f), strip, top, tx, mid, bw, ax, ay, x;
    bool title = cp->title[0] != '\0';

    strip = 16.0f + 36.0f + (title ? 24.0f : 0.0f) + 10.0f + 16.0f + 18.0f;
    Draw_Round(HUB_IN, y, HUB_CW, cover + strip, HUB_R, tone.p3);
    pic = cp->banner[0] ? Pic_Get("B:", cp->banner) : NULL;
    if (pic) {
        Draw_RoundImage(&pic->img, HUB_IN, y, HUB_CW, cover + HUB_R, HUB_R, Col_Gray(1.0f, pic->heat));
    } else if ((pic = Pic_Get("z:", cp->avatar[0] ? cp->avatar : CLAN_DEFAULT_URL)) != NULL) {
        Draw_RoundZoom(&pic->img, HUB_IN, y, HUB_CW, cover + HUB_R, HUB_R, Col_Gray(1.0f, pic->heat), 1.25f);
        Draw_Round(HUB_IN, y, HUB_CW, cover + HUB_R, HUB_R, Col_Alpha(COL_BLACK, 0.3f * pic->heat));
    }
    Draw_Rect(HUB_IN, y + cover, HUB_CW, HUB_R, tone.p3);
    top = y + cover;
    ax = HUB_IN + 28.0f;
    ay = top + 16.0f - 54.0f;
    pic = Pic_Get("R:", cp->avatar[0] ? cp->avatar : CLAN_DEFAULT_URL);
    Draw_Round(ax, ay, 176.0f, 94.0f, 8.0f, tone.p4);
    if (pic) {
        Draw_RoundZoom(&pic->img, ax, ay, 176.0f, 94.0f, 8.0f, Col_Gray(1.0f, pic->heat), 1.12f);
    }
    tx = ax + 176.0f + 18.0f;
    bw = Caps_Width(FONT_BOXBTN, T(TXT_HUB_SITE), TRACK_BUTTON) + 36.0f;
    Hub_Button(BTN_HUB_SITE, HUB_IN + HUB_CW - 28.0f - bw, top + (strip - 40.0f) * 0.5f, T(TXT_HUB_SITE), tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f));
    mid = top + 16.0f + 18.0f;
    Draw_NameFit(FONT_HUB_NAME, tx, mid, tone.ink, Text_Upper(cp->name), 1.2f, HUB_IN + HUB_CW - 28.0f - bw - 24.0f - tx);
    mid += 18.0f;
    if (title) {
        Draw_CapsFit(FONT_HUB_TITLE, tx, mid + 6.0f + 9.0f, cp->titleColor, cp->title, 0.42f, HUB_IN + HUB_CW - 28.0f - bw - 24.0f - tx);
        mid += 24.0f;
    }
    mid += 10.0f + 8.0f;
    x = tx;
    if (cp->country[0]) {
        pic = Pic_Get("f:", cp->country);
        if (pic) {
            Draw_Image(&pic->img, x, mid - 8.0f, 16.0f, 16.0f, pic->heat);
            x += 22.0f;
        }
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, Country_Name(cp->country), 0.48f);
        x += Caps_Width(FONT_HUB_DATA, Country_Name(cp->country), 0.48f) + 16.0f;
    }
    Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink, Clan_People(cp->members), 0.48f);
    x += Caps_Width(FONT_HUB_DATA, Clan_People(cp->members), 0.48f) + 16.0f;
    if (cp->sinceMonth) {
        Date_Text(clean, sizeof(clean), T(TXT_DATE_MONTH_YEAR), -1, 0, cp->sinceMonth, cp->sinceYear);
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_FORMED), clean);
        Draw_Caps(FONT_HUB_DATA, x, mid, tone.ink2, line, 0.48f);
    }
    return top + strip;
}

static float Clan_Person(float x, float ty, float w, float h, int label, const char* steamId, const char* raw, const char* avatar, int elo, bool haveElo) {
    char line[64];
    const pic_t* pic;
    float hot = Hub_Hit(HIT_PLAYER, 0, steamId, x, ty, w, h), o;

    o = Hub_Tile(x, ty, w, h, T(label), Col_Mix(tone.p3, tone.p4, hot));
    pic = avatar[0] ? Pic_Get("A:", avatar) : NULL;
    if (pic) {
        Draw_RoundImage(&pic->img, x + 18.0f, ty + o + 38.0f, 48.0f, 48.0f, 8.0f, Col_Gray(1.0f, pic->heat));
    } else {
        Hub_Initial(raw, x + 18.0f, ty + o + 38.0f, 48.0f, 8.0f, FONT_HUB_RANKNAME);
    }
    Draw_NameFit(FONT_HUB_RANKNAME, x + 18.0f, ty + o + 104.0f, tone.ink, Text_Upper(raw), 0.0f, w - 36.0f);
    if (haveElo) {
        SDL_snprintf(line, sizeof(line), "%d %s ELO", elo, Text_Upper(hubModeName[hubClanModes[hubClanMode]]));
        Draw_CapsFit(FONT_HUB_LABEL, x + 18.0f, ty + o + 125.0f, tone.ink2, line, 0.84f, w - 36.0f);
    }
    return o;
}

static float Clan_StatsCard(float y) {
    const hubClanPage_t* cp = &hubClan;
    char mode[16], line[96], sub[96];
    int losses = SDL_max(0, cp->played - cp->wins), rate = cp->played > 0 ? (int)SDL_floorf((float)cp->wins * 100.0f / (float)cp->played + 0.5f) : 0;
    int n = cp->star >= 0 ? 5 : 4;
    float inner = HUB_CW - HUB_PAD * 2.0f, unit = (inner - 10.0f * (float)(n - 1)) / (1.55f + (float)(n - 1)), x, w, ty, o, h = 150.0f, hot;

    SDL_strlcpy(mode, Text_Upper(hubModeName[hubClanModes[hubClanMode]]), sizeof(mode));
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + h, T(TXT_HUB_STATS), mode) + 16.0f;
    x = HUB_IN + HUB_PAD;

    w = unit * 1.55f;
    Hub_Tile(x, ty, w, h, T(TXT_HUB_TIER), tone.p3);
    Hub_Icon(hubTierImage[Tier_Of(cp->elo)], x + 18.0f + 28.0f, ty + 88.3f, 56.0f);
    SDL_snprintf(line, sizeof(line), "%d", cp->elo);
    Hub_Plain(FONT_HUB_FIGURE, x + 18.0f + 56.0f + 16.0f, ty + 81.0f, tone.ink, line, 0.28f);
    SDL_snprintf(line, sizeof(line), T(TXT_CLAN_AVG_ELO), mode);
    Draw_CapsFit(FONT_HUB_LABEL, x + 18.0f + 56.0f + 16.0f, ty + 103.0f, tone.ink2, line, 0.84f, w - 18.0f - 56.0f - 16.0f - 18.0f);
    x += w + 10.0f;

    w = unit;
    if (cp->rank > 0) {
        hot = hubLive ? heat[BTN_HUB_RANKLINK] : 0.0f;
        o = Hub_Tile(x, ty, w, h, T(TXT_CLAN_RANKING), Col_Mix(tone.p3, tone.p4, hot));
        Hub_Set(BTN_HUB_RANKLINK, x, ty, w, h);
        SDL_snprintf(line, sizeof(line), "#%d", cp->rank);
        SDL_snprintf(sub, sizeof(sub), T(TXT_CLAN_TOTAL), cp->total);
    } else {
        o = Hub_Tile(x, ty, w, h, T(TXT_CLAN_RANKING), tone.p3);
        SDL_strlcpy(line, T(TXT_HUB_UNRANKED), sizeof(line));
        SDL_snprintf(sub, sizeof(sub), T(TXT_CLAN_NOT_IN), mode);
    }
    Hub_Plain(FONT_HUB_FIGURE, x + 18.0f, ty + o + 59.3f, tone.ink, Text_Fit(FONT_HUB_FIGURE, line, w - 36.0f), 0.28f);
    Caps_Wrap(FONT_HUB_LABEL, x + 18.0f, ty + o + 85.4f, 14.7f, tone.ink2, sub, 0.84f, w - 36.0f, true);
    x += w + 10.0f;

    o = Hub_Tile(x, ty, w, h, T(TXT_HUB_RECORD), tone.p3);
    SDL_snprintf(line, sizeof(line), "%d-%d", cp->wins, losses);
    Hub_Plain(FONT_HUB_FIGURE, x + 18.0f, ty + o + 59.3f, tone.ink, Text_Fit(FONT_HUB_FIGURE, line, w - 36.0f), 0.28f);
    SDL_snprintf(line, sizeof(line), T(TXT_HUB_WINRATE), rate);
    o += 14.7f * (float)(Caps_Wrap(FONT_HUB_LABEL, x + 18.0f, ty + o + 85.4f, 14.7f, tone.ink2, line, 0.84f, w - 36.0f, true) - 1);
    Draw_Round(x + 18.0f, ty + o + 106.7f, w - 36.0f, 4.0f, 2.0f, tone.p1);
    if (rate > 0) {
        Draw_Round(x + 18.0f, ty + o + 106.7f, SDL_max(4.0f, (w - 36.0f) * (float)rate / 100.0f), 4.0f, 2.0f, tone.ink);
    }
    x += w + 10.0f;

    if (cp->founder >= 0) {
        const hubMember_t* f = &cp->men[cp->founder];

        Clan_Person(x, ty, w, h, TXT_CLAN_FOUNDER, f->steamId, cp->founderRaw[0] ? cp->founderRaw : f->raw, f->avatar, f->rating, true);
    } else {
        Clan_Person(x, ty, w, h, TXT_CLAN_FOUNDER, cp->founderId, cp->founderRaw, "", 0, false);
    }
    x += w + 10.0f;

    if (cp->star >= 0) {
        const hubMember_t* s = &cp->men[cp->star];

        Clan_Person(x, ty, w, h, TXT_CLAN_STAR, s->steamId, s->raw, s->avatar, s->rating, true);
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + h;
}

static void Roster_Columns(float x, float w, float* col, float* width) {
    static const float fixed[5] = {52.0f, 0.0f, 48.0f, 64.0f, 88.0f};
    float sum = 0.0f;
    int i;

    for (i = 0; i < 5; i++) {
        sum += fixed[i];
    }
    for (i = 0; i < 5; i++) {
        width[i] = i == 1 ? w - sum - 48.0f : fixed[i];
        col[i] = i ? col[i - 1] + width[i - 1] + 12.0f : x;
    }
}

static float Clan_RosterCard(float y) {
    static const int roles[4] = {TXT_CLAN_FOUNDER, TXT_CLAN_ADMIN, TXT_CLAN_MEMBER, TXT_CLAN_MOD};
    const hubClanPage_t* cp = &hubClan;
    float col[5], width[5], x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body, nx;
    char line[48];
    int i;

    body = 28.0f + (float)cp->count * ROSTER_ROW;
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_CLAN_ROSTER), Text_Upper(Clan_People(cp->members))) + 16.0f;
    Roster_Columns(x + 8.0f, w - 16.0f, col, width);
    Draw_Caps(FONT_HUB_MONO, col[0], ty + 10.0f, tone.ink2, T(TXT_HUB_COL_RANK), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[1], ty + 10.0f, tone.ink2, T(TXT_HUB_COL_PLAYER), 1.6f);
    Hub_CapsCenter(FONT_HUB_MONO, col[2] + width[2] * 0.5f, ty + 10.0f, tone.ink2, T(TXT_HUB_TIER), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[3] + width[3] - Caps_Width(FONT_HUB_MONO, T(TXT_HUB_COL_ELO), 1.6f), ty + 10.0f, tone.ink2, T(TXT_HUB_COL_ELO), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[4] + width[4] - Caps_Width(FONT_HUB_MONO, T(TXT_CLAN_ROLE), 1.6f), ty + 10.0f, tone.ink2, T(TXT_CLAN_ROLE), 1.6f);
    for (i = 0; i < cp->count; i++) {
        const hubMember_t* m = &cp->men[i];
        const pic_t* cover = m->banner[0] ? Pic_Get("R:", m->banner) : NULL;
        float ry = ty + 28.0f + ROSTER_ROW * (float)i, mid = ry + ROSTER_ROW * 0.5f, hot;
        const char* role = T(roles[m->role]);
        Uint32 rankInk = tone.ink;

        if (!Hub_Visible(ry, ROSTER_ROW)) {
            continue;
        }
        hot = Hub_Hit(HIT_PLAYER, i, m->steamId, x, ry, w, ROSTER_ROW);
        if (cover) {
            Draw_Banner(&cover->img, x, ry, w, ROSTER_ROW, 8.0f, (0.62f + 0.28f * hot) * cover->heat);
        } else {
            Hub_RowBack(x, ry, w, ROSTER_ROW, hot);
        }
        if (m->rank > 0) {
            SDL_snprintf(line, sizeof(line), "#%d", m->rank);
        } else if (m->why == WHY_PLACEMENT) {
            if (m->left > 0) {
                SDL_snprintf(line, sizeof(line), "%d", m->left);
            } else {
                SDL_strlcpy(line, T(TXT_CLAN_CAL), sizeof(line));
            }
            rankInk = tone.gold;
        } else {
            SDL_strlcpy(line, "\xe2\x80\x94", sizeof(line));
            rankInk = tone.ink2;
        }
        if (cover) {
            Hub_Plain(FONT_HUB_RANKNUM, col[0], mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), line, 0.0f);
        }
        Hub_Plain(FONT_HUB_RANKNUM, col[0], mid, rankInk, line, 0.0f);
        nx = Hub_Badges(m->raw, m->avatar, m->country, true, cp->avatar, cp->tag, col[1], mid);
        if (cover) {
            runePlain = true;
            Draw_NameFit(FONT_HUB_RANKNAME, nx, mid + 1.0f, Col_Alpha(COL_BLACK, 0.6f), m->raw, 0.0f, col[1] + width[1] - nx);
            runePlain = false;
        }
        Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, m->raw, 0.0f, col[1] + width[1] - nx);
        Hub_Icon(hubTierImage[Tier_Of(m->rating)], col[2] + width[2] * 0.5f, mid, 24.0f);
        SDL_snprintf(line, sizeof(line), "%d", m->rating);
        Hub_Plain(FONT_HUB_RANKNUM, col[3] + width[3] - Plain_Width(FONT_HUB_RANKNUM, line, 0.0f), mid, tone.ink, line, 0.0f);
        Draw_Caps(FONT_HUB_MONO, col[4] + width[4] - Caps_Width(FONT_HUB_MONO, role, 1.6f), mid, tone.ink2, role, 1.6f);
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static void Clan_GameColumns(float x, float w, float* col) {
    float fr = w - 40.0f - 64.0f - 96.0f - 120.0f - 14.0f * 5.0f;

    col[0] = x;
    col[1] = col[0] + 40.0f + 14.0f;
    col[2] = col[1] + 64.0f + 14.0f;
    col[3] = col[2] + fr * 0.55f + 14.0f;
    col[4] = col[3] + fr * 0.45f + 14.0f;
    col[5] = col[4] + 96.0f + 14.0f;
    col[6] = col[5] + 120.0f;
}

static const char* Clan_Avatar(const char* steamId) {
    int i;

    for (i = 0; i < hubClan.count; i++) {
        if (!SDL_strcmp(hubClan.men[i].steamId, steamId)) {
            return hubClan.men[i].avatar;
        }
    }
    return "";
}

static void Clan_GameRow(const hubClanGame_t* g, int index, float x, float y, float w) {
    char line[256];
    float col[7], mid = y + 27.0f, hot, fx;
    Uint32 c;
    int i;

    hot = Hub_Hit(HIT_MATCH, index, g->id, x, y, w, 54.0f);
    Hub_RowBack(x, y, w, 54.0f, hot);
    Clan_GameColumns(x + 8.0f, w - 16.0f, col);
    c = g->draw ? tone.ink2 : g->win ? COL_OK : COL_MAL;
    Hub_Center(FONT_HUB_RESULT, col[0] + 20.0f, mid, c, g->draw ? "-" : g->win ? "W" : "L");
    Hub_Shot(g->map, col[1], mid - 20.0f, 64.0f, 40.0f, 6.0f, 1.0f);
    Draw_CapsFit(FONT_HUB_SEASON, col[2], mid - 8.0f, tone.ink, g->server[0] ? g->server : T(TXT_CLAN_NO_SERVER), 0.4f, col[3] - col[2] - 14.0f);
    SDL_snprintf(line, sizeof(line), "%s - %s", Text_Upper(g->mode), Map_Title(g->map));
    Draw_CapsFit(FONT_HUB_MAPLINE, col[2], mid + 9.0f, tone.ink2, line, 0.69f, col[3] - col[2] - 14.0f);
    fx = col[3];
    for (i = 0; i < g->faces; i++) {
        const char* avatar = Clan_Avatar(g->steamIds[i]);
        const pic_t* pic = avatar[0] ? Pic_Get("a:", avatar) : NULL;

        Draw_Round(fx - 1.0f, mid - 11.0f, 22.0f, 22.0f, 6.0f, tone.p2);
        if (pic) {
            Draw_RoundImage(&pic->img, fx, mid - 10.0f, 20.0f, 20.0f, 5.0f, Col_Gray(1.0f, pic->heat));
        } else {
            Draw_Round(fx, mid - 10.0f, 20.0f, 20.0f, 5.0f, tone.p4);
        }
        fx += 14.0f;
    }
    fx += g->faces ? 12.0f : 0.0f;
    if (g->people <= 1) {
        SDL_strlcpy(line, g->first, sizeof(line));
    } else if (g->people == 2) {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_TWO), g->first, g->second);
    } else {
        SDL_snprintf(line, sizeof(line), T(TXT_CLAN_MORE), g->first, g->second, g->people - 2);
    }
    Draw_NameFit(FONT_HUB_SEASON, fx, mid, tone.ink, line, 0.4f, col[4] - fx - 14.0f);
    SDL_snprintf(line, sizeof(line), "%d-%d", g->ours, g->theirs);
    Hub_Plain(FONT_HUB_GLOBEB, col[4], mid, tone.ink, line, 0.0f);
    line[0] = '\0';
    if (g->month) {
        Date_Text(line, sizeof(line), T(TXT_DATE_DAY_MONTH), -1, g->day, g->month, 0);
    }
    Hub_Fit(FONT_HUB_DATO, col[5], mid, tone.ink2, line, col[6] - col[5]);
}

static float Clan_GamesCard(float y) {
    const hubClanPage_t* cp = &hubClan;
    float col[7], x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body;
    int i;

    body = 28.0f + (float)cp->gameCount * 54.0f;
    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + body, T(TXT_CLAN_TOGETHER), Text_Upper(hubModeName[hubClanModes[hubClanMode]])) + 16.0f;
    Clan_GameColumns(x + 8.0f, w - 16.0f, col);
    Draw_Caps(FONT_HUB_MONO, col[2], ty + 10.0f, tone.ink2, T(TXT_HUB_COL_SERVER), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[3], ty + 10.0f, tone.ink2, T(TXT_CLAN_OF), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[4], ty + 10.0f, tone.ink2, T(TXT_CLAN_SCORE), 1.6f);
    Draw_Caps(FONT_HUB_MONO, col[5], ty + 10.0f, tone.ink2, T(TXT_HUB_COL_DATE), 1.6f);
    for (i = 0; i < cp->gameCount; i++) {
        float ry = ty + 28.0f + 54.0f * (float)i;

        if (Hub_Visible(ry, 54.0f)) {
            Clan_GameRow(&cp->games[i], i, x, ry, w);
        }
    }
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + body;
}

static float Hub_ClanView(float y) {
    static const char* modes[5];
    const hubClanPage_t* cp = &hubClan;
    float about;
    int i;

    if (!Slot_Ready(&slotClan) || cp->status != PRO_READY) {
        return Hub_Status(y, &slotClan, TXT_HUB_FAILED);
    }
    for (i = 0; i < 5; i++) {
        modes[i] = hubModeName[hubClanModes[i]];
    }
    y = Clan_Header(y) + HUB_SECTION;
    if (cp->about[0]) {
        about = Para_Height(FONT_HUB_BIO, HUB_CW - HUB_PAD * 2.0f, 24.0f, cp->about);
        Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 12.0f + about, T(TXT_CLAN_ABOUT), NULL);
        Draw_Para(FONT_HUB_BIO, HUB_IN + HUB_PAD, y + HUB_PAD + 24.0f + 12.0f, HUB_CW - HUB_PAD * 2.0f, 24.0f, tone.ink, cp->about);
        y += HUB_PAD * 2.0f + 24.0f + 12.0f + about + HUB_SECTION;
    }
    Hub_Tabs(BTN_HUB_MODE_0, 5, modes, hubClanMode, HUB_IN, y + 10.0f, FONT_HUB_TAB, 0.96f, 30.0f);
    y += 20.0f + 24.0f;
    y = Clan_StatsCard(y) + HUB_SECTION;
    y = Clan_RosterCard(y);
    if (cp->gameCount) {
        y = Clan_GamesCard(y + HUB_SECTION);
    }
    return y;
}

static bool Find_Match(const char* text) {
    char plain[160];

    Server_Name(text, plain, sizeof(plain));
    return SDL_strcasestr(plain, findText) != NULL;
}

static float Find_Field(float y) {
    float h = 52.0f, mid = y + h * 0.5f, tx = HUB_IN + 20.0f + SEARCH_ICON + 14.0f, room = HUB_CW - (tx - HUB_IN) - 24.0f;
    const char* shown;

    Draw_Shadow(HUB_IN, y, HUB_CW, h, HUB_R, 0.3f);
    Draw_Round(HUB_IN, y, HUB_CW, h, HUB_R, tone.p2);
    Draw_Icon(&iconSearch, HUB_IN + 20.0f, mid - SEARCH_ICON * 0.5f, SEARCH_ICON, tone.ink2);
    if (!findText[0]) {
        Draw_Text(FONT_HUB_BIO, tx, Text_Mid(FONT_HUB_BIO, mid), Col_Alpha(tone.ink2, 0.8f), Text_Fit(FONT_HUB_BIO, T(TXT_SEARCH_HINT), room), -1);
        shown = "";
    } else {
        shown = findText;
        while (*shown && Text_Width(FONT_HUB_RANKNAME, shown, -1) > room - 8.0f) {
            shown++;
            while ((*shown & 0xC0) == 0x80) {
                shown++;
            }
        }
        Draw_Text(FONT_HUB_RANKNAME, tx, Text_Mid(FONT_HUB_RANKNAME, mid), tone.ink, shown, -1);
    }
    if (findTyping && (SDL_GetTicks() / 530) % 2 == 0) {
        Draw_Rect(tx + (shown[0] ? Text_Width(FONT_HUB_RANKNAME, shown, -1) + 2.0f : 0.0f), mid - 11.0f, 2.0f, 22.0f, tone.ink);
    }
    return y + h + 24.0f;
}

static float Find_Me(float y) {
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, mid, hot, nx;

    ty = Hub_Card(y, HUB_PAD * 2.0f + 24.0f + 16.0f + RANK_ROW, T(TXT_SEARCH_YOU), NULL) + 16.0f;
    mid = ty + RANK_ROW * 0.5f;
    hot = Hub_Hit(HIT_PLAYER, 0, meProfile.steamId, x, ty, w, RANK_ROW);
    Hub_RowBack(x, ty, w, RANK_ROW, hot);
    nx = Hub_Badges(meProfile.raw, meProfile.avatar, meProfile.country, meProfile.clan, meProfile.flag, meProfile.clanTag, x + 8.0f, mid);
    Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, meProfile.raw, 0.0f, x + w - nx);
    return y + HUB_PAD * 2.0f + 24.0f + 16.0f + RANK_ROW;
}

static float Hub_SearchView(float y) {
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, ty, body, mid, hot, nx;
    int clanPick[8], srvPick[8], clans = 0, srvs = 0, i;
    bool players = SDL_utf8strlen(findText) >= FIND_MIN, have;
    char line[160];

    y = Find_Field(y);
    if (!findText[0]) {
        return Find_Me(y);
    }
    for (i = 0; Slot_Ready(&slotClans) && hubClans.status == PRO_READY && i < hubClans.count && clans < 8; i++) {
        if (Find_Match(hubClans.clans[i].name) || Find_Match(hubClans.clans[i].tag)) {
            clanPick[clans++] = i;
        }
    }
    for (i = 0; i < srvCount && srvs < 8; i++) {
        if (Find_Match(srvList[i].s.name) || Find_Match(srvList[i].s.map)) {
            srvPick[srvs++] = i;
        }
    }
    have = players && Slot_Ready(&slotFind) && hubFind.status == PRO_READY;
    if (players && !Slot_Ready(&slotFind) && !clans && !srvs) {
        return Hub_Status(y, &slotFind, TXT_HUB_FAILED);
    }
    if (have && hubFind.count) {
        body = 24.0f + 16.0f + (float)hubFind.count * RANK_ROW;
        ty = Hub_Card(y, HUB_PAD * 2.0f + body, T(TXT_SEARCH_PLAYERS), NULL) + 16.0f;
        for (i = 0; i < hubFind.count; i++) {
            const hubFound_t* f = &hubFind.players[i];
            float ry = ty + RANK_ROW * (float)i;

            mid = ry + RANK_ROW * 0.5f;
            if (!Hub_Visible(ry, RANK_ROW)) {
                continue;
            }
            hot = Hub_Hit(HIT_PLAYER, i, f->steamId, x, ry, w, RANK_ROW);
            Hub_RowBack(x, ry, w, RANK_ROW, hot);
            nx = Hub_Badges(f->raw, f->avatar, "", false, "", "", x + 8.0f, mid);
            Draw_NameFit(FONT_HUB_RANKNAME, nx, mid, tone.ink, f->raw, 0.0f, x + w - nx);
        }
        y += HUB_PAD * 2.0f + body + HUB_SECTION;
    } else if (!players && (clans || srvs)) {
        y = Hub_Note(y, T(TXT_SEARCH_SHORT)) + 16.0f;
    }
    if (clans) {
        float col[6], width[6];

        body = 24.0f + 16.0f + 28.0f + (float)clans * CLAN_ROW;
        ty = Hub_Card(y, HUB_PAD * 2.0f + body, T(TXT_NAV_CLANS), NULL) + 16.0f;
        Clan_Columns(x + 8.0f, w - 16.0f, col, width);
        Clan_Head(ty, col, width);
        for (i = 0; i < clans; i++) {
            float ry = ty + 28.0f + CLAN_ROW * (float)i;

            if (Hub_Visible(ry, CLAN_ROW)) {
                Clan_Row(clanPick[i], x, ry, w, col, width);
            }
        }
        y += HUB_PAD * 2.0f + body + HUB_SECTION;
    }
    if (srvs) {
        body = 24.0f + 16.0f + (float)srvs * RANK_ROW;
        ty = Hub_Card(y, HUB_PAD * 2.0f + body, T(TXT_HUB_SERVERS), NULL) + 16.0f;
        for (i = 0; i < srvs; i++) {
            const server_t* s = &srvList[srvPick[i]].s;
            float ry = ty + RANK_ROW * (float)i, tw;

            mid = ry + RANK_ROW * 0.5f;
            if (!Hub_Visible(ry, RANK_ROW)) {
                continue;
            }
            hot = Hub_Hit(HIT_SERVER, srvPick[i], s->addr, x, ry, w, RANK_ROW);
            Hub_RowBack(x, ry, w, RANK_ROW, hot);
            SDL_snprintf(line, sizeof(line), "%s   %d/%d", s->map, s->players, s->max);
            tw = Text_Width(FONT_HUB_RANKSTAT, line, -1);
            Draw_Text(FONT_HUB_RANKSTAT, x + w - 8.0f - tw, Text_Mid(FONT_HUB_RANKSTAT, mid), tone.ink2, line, -1);
            Draw_NameFit(FONT_HUB_RANKNAME, x + 8.0f, mid, tone.ink, s->name, 0.0f, w - tw - 32.0f);
        }
        y += HUB_PAD * 2.0f + body + HUB_SECTION;
    }
    if (!clans && !srvs && (!players || (have && !hubFind.count))) {
        SDL_snprintf(line, sizeof(line), T(TXT_SEARCH_NONE), findText);
        body = Hub_Empty(0.0f, 0.0f, w, line, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, line, true);
        y += HUB_PAD * 2.0f + body;
    }
    return y;
}

static steamWorld_t worldRaw[STEAMW_MAX];
static int hubSrvTab;
static Uint64 worldAskAt;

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

static void World_Want(Uint64 every) {
    Uint64 now = SDL_GetTicks();
    int state = SteamW_State();

    if (gameProcess || state == STEAMW_LOADING || (worldAskAt && now - worldAskAt < every && state != STEAMW_IDLE)) {
        return;
    }
    worldAskAt = now;
    SteamW_Ask();
}

#ifdef LAUNCHER_SHOT
static bool World_Fake(void) {
    const char* v = SDL_getenv("LAUNCHER_MUNDO");

    return v && SDL_strcmp(v, "vacio") && SDL_strcmp(v, "real");
}

static int World_Sample(void) {
    static const char* const rows[][4] = {{"Frag Cave | Clan Arena | Frankfurt", "campgrounds", "clanarena,pql", "10.0.0.1:27960"},
                                          {"North Duel #2", "bloodrun", "duel", "10.0.0.2:27961"},
                                          {"Instagib Party", "almostlost", "ffa,instagib", "10.0.0.3:27962"},
                                          {"Old School CTF", "shiningforces", "ctf", "10.0.0.4:27963"},
                                          {"Freeze Tag Pub", "furiousheights", "freezetag", "10.0.0.5:27964"},
                                          {"TDM 4v4", "hiddenfortress", "tdm", "10.0.0.6:27965"}};
    static const int nums[][4] = {{14, 16, 0, 38}, {2, 2, 0, 52}, {9, 24, 3, 131}, {6, 16, 0, 160}, {0, 16, 0, 74}, {0, 8, 0, 210}};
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
        w->vac = true;
    }
    return n;
}
#endif

#define PING_MAX 1400
#define PING_BURST 20
#define PING_CLUB_EVERY 20000
#define PING_STATUS 1399

typedef struct {
    Uint64 key, sent;
    int ping, humans, arena;
    char need[24];
} pingJob_t;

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
                    Ping_Send(s, pingJobs[next].key, status, (int)sizeof(status) - 1);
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

static void Ping_Merge(void) {
    int i, old = pingKnownCount;

    for (i = 0; i < pingJobCount; i++) {
        pingJob_t* known = Ping_Find(pingJobs[i].key, old);

        if (known) {
            known->ping = pingJobs[i].ping;
            known->humans = pingJobs[i].humans;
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
    bool all, club;

    if (state == 1 || gameProcess) {
        return;
    }
    if (state == 2) {
        Ping_Merge();
        SDL_SetAtomicInt(&pingState, 0);
        srvAt = 0;
        return;
    }
    all = !pingAt || now - pingAt >= every;
    club = !pingClubAt || now - pingClubAt >= PING_CLUB_EVERY;
    pingJobCount = 0;
    for (i = 0; i < srvCount && pingJobCount < PING_MAX; i++) {
        key = Ping_Key(srvList[i].s.addr);
        if (key && (all || (club && Srv_Club(srvList[i].s.addr) >= 0) || !Ping_Find(key, pingKnownCount))) {
            pingJobs[pingJobCount].key = key;
            pingJobs[pingJobCount].sent = 0;
            pingJobs[pingJobCount].ping = -1;
            pingJobs[pingJobCount].humans = -1;
            pingJobs[pingJobCount].arena = -1;
            pingJobs[pingJobCount].need[0] = '\0';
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

static int SDLCALL Srv_Order(const void* a, const void* b) {
    const listed_t* x = (const listed_t*)a;
    const listed_t* y = (const listed_t*)b;
    int px = x->ping < 0 ? SDL_MAX_SINT32 : x->ping, py = y->ping < 0 ? SDL_MAX_SINT32 : y->ping, d;

    if (srvSort == 1 && x->s.players != y->s.players) {
        return y->s.players - x->s.players;
    }
    if (srvSort == 2 && (!x->s.mode[0] || !y->s.mode[0]) && x->s.mode[0] != y->s.mode[0]) {
        return x->s.mode[0] ? -1 : 1;
    }
    if (srvSort == 2 && (d = SDL_strcasecmp(x->s.mode, y->s.mode)) != 0) {
        return d;
    }
    if (srvSort == 3 && (d = SDL_strcasecmp(x->s.name, y->s.name)) != 0) {
        return d;
    }
    if (px != py) {
        return px < py ? -1 : 1;
    }
    if (x->s.players != y->s.players) {
        return y->s.players - x->s.players;
    }
    return SDL_strcmp(x->s.name, y->s.name);
}

static void Srv_Build(void) {
    Uint64 now = SDL_GetTicks();
    bool seen[SRV_MAX];
    int n, i, k;

    if (srvAt && now - srvAt < 500) {
        return;
    }
    srvAt = now;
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
        if (w->password || (!w->vac && k < 0)) {
            continue;
        }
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
#ifdef LAUNCHER_SHOT
        if (World_Fake()) {
            l->ping = w->ping;
        }
#endif
        l->club = k >= 0 && Club_On();
        srvCount++;
    }
    for (k = 0; k < serverCount && srvCount < STEAMW_MAX; k++) {
        if (!seen[k]) {
            srvList[srvCount].s = servers[k];
            srvList[srvCount].tags[0] = '\0';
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
    for (k = 0; k < favCount && srvCount < STEAMW_MAX; k++) {
        listed_t* l = &srvList[srvCount];

        for (i = 0; i < srvCount && SDL_strcmp(srvList[i].s.addr, favAddr[k]); i++) {
        }
        if (i < srvCount) {
            continue;
        }
        SDL_zerop(l);
        SDL_strlcpy(l->s.addr, favAddr[k], sizeof(l->s.addr));
        SDL_strlcpy(l->s.name, favAddr[k], sizeof(l->s.name));
        Srv_Live(l);
        srvCount++;
    }
    SDL_qsort(srvList, (size_t)srvCount, sizeof(srvList[0]), Srv_Order);
}

static bool Shot_World(void) {
#ifdef LAUNCHER_SHOT
    const char* v = SDL_getenv("LAUNCHER_MUNDO");
    int state = SteamW_State();

    return !v || SDL_strcmp(v, "real") || ((state == STEAMW_DONE || state == STEAMW_FAILED) && SDL_GetAtomicInt(&pingState) == 0 && pingIdle) || SDL_GetTicks() > 60000;
#else
    return true;
#endif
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

static void Fav_Parse(const char* list) {
    char one[48];
    size_t n;

    favCount = 0;
    while (list && *list) {
        for (n = 0; list[n] && list[n] != ',' && list[n] != ' '; n++) {
        }
        if (n && n < sizeof(one)) {
            SDL_memcpy(one, list, n);
            one[n] = '\0';
            Fav_Add(one);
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

    Xf_Pick(cx - r, cy - r, r * 2.0f, r * 2.0f);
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

    if (hubSrvTab == SRV_FAV_TAB ? Fav_Find(s->addr) < 0 : hubSrvTab && (hubSrvTab == 1 ? !l->club : SDL_strcasecmp(s->mode, srvModes[hubSrvTab - 2]))) {
        return false;
    }
    return !srvText[0] || SDL_strcasestr(s->name, srvText) || SDL_strcasestr(s->map, srvText) || SDL_strcasestr(Map_Title(s->map), srvText) ||
           SDL_strcasestr(s->mode, srvText) || SDL_strcasestr(l->tags, srvText);
}

static bool Srv_Pass(const listed_t* l) {
    const server_t* s = &l->s;

    if ((srvNoEmpty && s->players <= 0) || (srvNoFull && ((s->max > 0 && s->players >= s->max) || l->arena == 1))) {
        return false;
    }
    return !srvPing || l->ping < 0 || l->ping <= srvPings[srvPing];
}

static bool Srv_Match(const listed_t* l) {
    return Srv_Pass(l) && Srv_Base(l);
}

static float Srv_Chip(int index, float x, float y, float h, const char* text, bool on) {
    float w = Text_Width(FONT_HUB_BIO, text, -1) + 36.0f;

    Draw_Shadow(x, y, w, h, HUB_R, 0.3f);
    Draw_Round(x, y, w, h, HUB_R, on ? tone.p4 : Col_Mix(tone.p2, tone.p3, heat[index]));
    Draw_Text(FONT_HUB_BIO, x + 18.0f, Text_Mid(FONT_HUB_BIO, y + h * 0.5f), on ? tone.ink : Col_Mix(tone.ink2, tone.ink, heat[index] * 0.7f), text, -1);
    Hub_Set(index, x, y, w, h);
    return w;
}

static float Srv_Filters(float y) {
    const char* chips[4] = {T(TXT_SRV_NO_EMPTY), T(TXT_SRV_NO_FULL), NULL, T(TXT_SRV_REFRESH)};
    bool on[4] = {srvNoEmpty, srvNoFull, srvPing != 0, SDL_GetAtomicInt(&serversState) == 1 || SteamW_State() == STEAMW_LOADING};
    float h = 44.0f, mid = y + h * 0.5f, gap = 12.0f, w = 0.0f, x, tx, room;
    const char* shown = srvText;
    char line[64];
    int i;

    if (srvPing) {
        SDL_snprintf(line, sizeof(line), T(TXT_SRV_PING_MAX), srvPings[srvPing]);
    } else {
        SDL_strlcpy(line, T(TXT_SRV_PING_ANY), sizeof(line));
    }
    chips[2] = line;
    for (i = 0; i < 4; i++) {
        w += Text_Width(FONT_HUB_BIO, chips[i], -1) + 36.0f + gap;
    }
    w = HUB_CW - w;
    tx = HUB_IN + 18.0f + SEARCH_ICON + 12.0f;
    room = w - (tx - HUB_IN) - 14.0f;
    Draw_Shadow(HUB_IN, y, w, h, HUB_R, 0.3f);
    Draw_Round(HUB_IN, y, w, h, HUB_R, tone.p2);
    Draw_Icon(&iconSearch, HUB_IN + 18.0f, mid - SEARCH_ICON * 0.5f, SEARCH_ICON, tone.ink2);
    if (!srvText[0]) {
        Draw_Text(FONT_HUB_BIO, tx, Text_Mid(FONT_HUB_BIO, mid), Col_Alpha(tone.ink2, 0.8f), Text_Fit(FONT_HUB_BIO, T(TXT_SRV_FIND), room), -1);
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
    x = HUB_IN + w + gap;
    for (i = 0; i < 4; i++) {
        x += Srv_Chip(BTN_HUB_SUB_0 + i, x, y, h, chips[i], on[i]) + gap;
    }
    return y + h + 20.0f;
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
    Hub_Plain(FONT_HUB_RANKNUM, x, mid - 3.0f, c, num, 0.0f);
    Hub_Plain(FONT_HUB_RANKSTAT, right - rw + 2.0f, mid - 2.0f, tone.ink2, rest, 0.0f);
    x -= 18.0f;
    Draw_Round(x + 3.0f, mid - 10.0f, 6.0f, 6.0f, 3.0f, c);
    Draw_Round(x, mid - 2.5f, 12.0f, 7.0f, 3.5f, c);
    Draw_Fill(right - 64.0f, mid + 10.0f, 64.0f, s);
}

static void Srv_Head(int sort, float x, float ty, const char* text) {
    int index = BTN_SRV_SORT_0 + sort;
    float w = Caps_Width(FONT_HUB_MONO, text, 1.6f);

    Draw_Caps(FONT_HUB_MONO, x, ty + 10.0f, srvSort == sort ? COL_WHITE : Col_Mix(tone.ink2, tone.ink, heat[index] * 0.7f), text, 1.6f);
    if (srvSort == sort) {
        Draw_Rect(x, ty + 21.0f, w, 2.0f, COL_WHITE);
    }
    Hub_Set(index, x - 6.0f, ty + 2.0f, w + 12.0f, 26.0f);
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

static float Hub_ServersView(float y) {
    static const char* tabs[SRV_MODES + 3];
    char line[96], need[24], outdated[256];
    float x = HUB_IN + HUB_PAD, w = HUB_CW - HUB_PAD * 2.0f, bw = Caps_Width(FONT_BOXBTN, T(TXT_JOIN), TRACK_BUTTON) + 32.0f;
    float name = x + 8.0f + 56.0f + 14.0f, meta = name + 400.0f, end = x + w - 24.0f, ping = end - 104.0f - 36.0f - 96.0f, bx = ping - 24.0f - bw;
    float ty, body;
    int i, k = 0, shown = 0, hidden = 0, state = SteamW_State();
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
    Fav_Steam();
    Hub_Tabs(BTN_HUB_MODE_0, SRV_MODES + 2 + club, club ? tabs : tabs + 1, club || !hubSrvTab ? hubSrvTab : hubSrvTab - 1, HUB_IN, y + 10.0f, FONT_HUB_SEASON, 0.78f, 20.0f);
    y = Srv_Filters(y + 20.0f + 24.0f);
    World_Want(60000);
    Srv_Build();
    Ping_Want(60000);
    srvShownCount = 0;
    for (i = 0; i < srvCount; i++) {
        bool match = Srv_Match(&srvList[i]);

        shown += match;
        hidden += !match && Srv_Base(&srvList[i]);
    }
    if (hidden) {
        SDL_snprintf(line, sizeof(line), T(TXT_SRV_HIDDEN), hidden);
    }
    if (Srv_NeedVersion(need, sizeof(need))) {
        SDL_snprintf(outdated, sizeof(outdated), T(TXT_SRV_OUTDATED), installedVersion, need);
        body = Hub_Empty(0.0f, 0.0f, w, outdated, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, outdated, true);
        y += HUB_PAD * 2.0f + body + 16.0f;
    }
    if (!shown) {
        bool busy = (steam && state != STEAMW_DONE && state != STEAMW_FAILED) || (!serversLoaded && !serversFailed);
        const char* note = hidden ? line : T(srvCount ? TXT_SRV_NO_MATCH : busy ? TXT_WORLD_LOADING : TXT_WORLD_EMPTY);

        body = Hub_Empty(0.0f, 0.0f, w, note, false);
        Hub_Card(y, HUB_PAD * 2.0f + body, NULL, NULL);
        Hub_Empty(x, y + HUB_PAD, w, note, true);
        y += HUB_PAD * 2.0f + body;
    } else {
        ty = Hub_Card(y, HUB_PAD * 2.0f + 28.0f + (float)shown * SRV_ROW, NULL, NULL);
        Srv_Head(3, name, ty, T(TXT_COL_SERVER));
        Srv_Head(2, meta, ty, T(TXT_COL_MODE));
        Srv_Head(0, ping, ty, T(TXT_COL_PING));
        Srv_Head(1, end - Caps_Width(FONT_HUB_MONO, T(TXT_COL_PLAYERS), 1.6f), ty, T(TXT_COL_PLAYERS));
        for (i = 0; i < srvCount; i++) {
            const listed_t* l = &srvList[i];
            const server_t* s = &l->s;
            char head[sizeof(s->name)];
            const char *fit, *rest;
            float ry, mid, hot, join, room, at, star;
            bool fav = Fav_Find(s->addr) >= 0;

            if (!Srv_Match(l)) {
                continue;
            }
            ry = ty + 28.0f + SRV_ROW * (float)k++;
            mid = ry + SRV_ROW * 0.5f;
            if (!Hub_Visible(ry, SRV_ROW)) {
                continue;
            }
            if (srvShownCount < (int)SDL_arraysize(srvShown)) {
                srvShown[srvShownCount++] = i;
            }
            hot = Hub_Hit(HIT_SERVER, i, s->addr, x, ry, bx - 7.0f - x, SRV_ROW);
            hot = SDL_max(hot, Hub_Hit(HIT_SERVER, i, s->addr, bx + bw + 7.0f, ry, x + w - bx - bw - 7.0f - 22.0f, SRV_ROW));
            star = Hub_Hit(HIT_SERVER_FAV, i, s->addr, x + w - 22.0f, ry, 22.0f, SRV_ROW);
            hot = SDL_max(hot, star);
            join = Hub_Hit(HIT_SERVER_JOIN, i, s->addr, bx, mid - 15.0f, bw, 30.0f);
            hot = SDL_max(hot, join);
            Hub_RowBack(x, ry, w, SRV_ROW, hot);
            if (hot > 0.0f) {
                Draw_Round(bx, mid - 15.0f, bw, 30.0f, 6.0f, Col_Alpha(Col_Mix(tone.p4, Col_Mix(tone.p4, tone.ink, 0.12f), join), hot));
                Hub_CapsCenter(FONT_BOXBTN, bx + bw * 0.5f, mid, Col_Alpha(Col_Mix(tone.ink2, tone.ink, join), hot), T(TXT_JOIN), TRACK_BUTTON);
            }
            Draw_Thumb(s->map, x + 8.0f, mid - 16.0f, 56.0f, 32.0f);
            room = meta - name - 14.0f;
            rest = Text_Split(FONT_SV_LIST, s->name, room, head, sizeof(head));
            if (rest) {
                Draw_Text(FONT_SV_LIST, name, Text_Mid(FONT_SV_LIST, mid - 8.5f), tone.ink, Text_Fit(FONT_SV_LIST, head, room), -1);
            }
            at = rest ? mid + 8.5f : mid;
            fit = Text_Fit(FONT_SV_LIST, rest ? rest : s->name, room - (l->club ? SEAL_ICON + 6.0f : 0.0f));
            Draw_Text(FONT_SV_LIST, name, Text_Mid(FONT_SV_LIST, at), tone.ink, fit, -1);
            if (l->club) {
                Draw_Seal(name + Text_Width(FONT_SV_LIST, fit, -1) + 6.0f, at, SEAL_ICON);
            }
            if (l->arena == 1) {
                SDL_snprintf(line, sizeof(line), "%s - %s - %s", s->mode, Map_Title(s->map), T(TXT_SRV_ARENA_FULL));
            } else {
                SDL_snprintf(line, sizeof(line), "%s - %s", s->mode, Map_Title(s->map));
            }
            Draw_CapsFit(FONT_HUB_MONO, meta, mid, tone.ink2, line, 1.6f, bx - 14.0f - meta);
            Srv_Ping(ping, mid, l->ping);
            Srv_People(end, mid, s);
            Draw_Star(x + w - 11.0f, mid, 7.0f, fav ? tone.ink : Col_Alpha(tone.ink2, 0.35f + 0.5f * star));
        }
        y = ty + 28.0f + (float)shown * SRV_ROW + HUB_PAD;
        if (hidden) {
            y = Hub_Note(y + 16.0f, line);
        }
    }
    if (!steam) {
        y = Hub_Note(y + 16.0f, T(TXT_WORLD_STEAM));
    }
    return y;
}

static void Hub_ManName(const hubMan_t* man, float x, float mid, float width) {
    float nx = Hub_Badges(man->raw, man->avatar, man->country, man->clan, man->clanPic, man->clanTag, x, mid);

    Draw_NameFit(FONT_HUB_MANNAME, nx, mid, tone.ink, man->raw, 0.65f, x + width - nx);
}

static int Match_Team(const hubMatch_t* mt, int team, int* list) {
    int i, n = 0;

    for (i = 0; i < mt->count; i++) {
        if (!mt->teams || mt->men[i].team == team) {
            int k = n++;

            while (k > 0 && mt->men[list[k - 1]].score < mt->men[i].score) {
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
    int list[HUB_MEN], n = Match_Team(mt, team, list), i, k;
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
    Draw_Caps(FONT_HUB_MONO, x + 8.0f, ty + 10.0f, tone.ink2, T(TXT_HUB_COL_PLAYER), 1.6f);
    for (i = 0; i < columns; i++) {
        Hub_CapsCenter(FONT_HUB_MONO, col[i + 1] + widths[i] * 0.5f, ty + 10.0f, tone.ink2, T(labels[i]), 1.6f);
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
    int list[HUB_MEN], n = Match_Team(mt, team, list), i, k;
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
    } else if (Match_Team(mt, 0, list) > 0) {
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

static void Hub_Head(int v, float shown) {
    static const int names[HUB_VIEWS] = {TXT_HUB_PROFILE, TXT_HUB_GAMES_OF, TXT_HUB_RANKING, TXT_HUB_SERVERS, TXT_HUB_MATCHES, TXT_DEMOS, TXT_NAV_CLANS, TXT_NAV_CLANS, TXT_SEARCH, TXT_CMD_TITLE};
    float x = HUB_IN, mid = HUB_Y + HEAD_H * 0.5f, w = 36.0f, room = HUB_CW - w - 24.0f, tw, base = slideFade, bx = HUB_X + HUB_W - 14.0f - w, hot;
    bool who = Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY;
    const char* owner = v == HUB_DEMOS ? Demo_Owner() : NULL;
    const char* title = v == HUB_MATCHES && !who ? T(TXT_HUB_MATCHES)
                        : owner                  ? T(TXT_DEMOS_OF)
                        : v == HUB_CLAN && Slot_Ready(&slotClan) && hubClan.status == PRO_READY ? hubClan.name
                        : v != HUB_MATCH         ? T(names[v])
                        : Slot_Ready(&slotMatch) && hubMatch.status == PRO_READY ? hubMatch.title
                                                                                  : T(TXT_HUB_MATCHES);
    const char* fit;

    slideFade = base * shown;
    textTrack = TRACK_HEAD;
    fit = Text_Fit(FONT_PANEL, Text_Upper(title), room);
    tw = Text_Width(FONT_PANEL, fit, -1);
    Draw_Text(FONT_PANEL, x, Text_Mid(FONT_PANEL, mid), COL_WHITE, fit, -1);
    textTrack = 0.0f;
    if ((v == HUB_MATCHES && who) || owner) {
        Draw_NameFit(FONT_PANEL, x + tw + 6.0f, mid, COL_WHITE, owner ? owner : hubPlayer.raw, TRACK_HEAD, room - tw - 6.0f);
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

static bool Hub_Ready(int v) {
    switch (v) {
        case HUB_PROFILE:
            return Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY;
        case HUB_MATCHES:
            return Slot_Ready(&slotGames) && hubGames.status == PRO_READY;
        case HUB_RANKING:
            return Slot_Ready(&slotRank) && hubRank.status == PRO_READY;
        case HUB_SERVERS:
            return serversLoaded;
        case HUB_DEMOS:
            return hubDemoLocal || (Slot_Ready(&slotDemos) && hubDemos.status == PRO_READY);
        case HUB_CLANS:
            return Slot_Ready(&slotClans) && hubClans.status == PRO_READY;
        case HUB_CLAN:
            return Slot_Ready(&slotClan) && hubClan.status == PRO_READY;
        case HUB_SEARCH:
        case HUB_COMMANDS:
            return true;
        default:
            return Slot_Ready(&slotMatch) && hubMatch.status == PRO_READY;
    }
}

static void Hub_Draw(void) {
    float k = hubHeat, e, rise, top, bottom, end, y, content = 0.0f, shown, shift;
    int v = hubShown >= 0 ? hubShown : Hub_View();
    bool leaving = v != Hub_View(), hued, ready;
    SDL_Rect clip;

    hubHitCount = 0;
    hubLive = false;
    cardTop = PANEL_Y;
    if (k <= 0.4f || !hubFonts) {
        waveView = -1;
        return;
    }
    e = (k - 0.4f) / 0.6f;
    e = 1.0f - (1.0f - e) * (1.0f - e) * (1.0f - e) * (1.0f - e);
    rise = (1.0f - e) * (PANEL_Y - HUB_Y);
    cardTop = HUB_Y + rise;
    end = PANEL_END - rise;
    hubLive = k >= 1.0f && hubOpen && !boxOpen && !optsOpen && !langOpen && !leaving;
    shown = 1.0f - (1.0f - hubSwap) * (1.0f - hubSwap);
    shift = leaving ? (shown - 1.0f) * 10.0f : (1.0f - shown) * 18.0f;
    View_Shift(rise);
    hued = v == HUB_PROFILE && Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY && hubPlayer.hue >= 0;
    Hub_Tone(hued ? hubPlayer.hue : -1);
    if (hued) {
        hubHueBody = tone.p1;
        hubHueStrip = tone.p2;
    }
    Draw_Sheet(HUB_X, HUB_Y, HUB_W, end - HUB_Y, Col_Mix(COL_P1, hubHueBody, hubHue * e));
    Draw_Strip(HUB_X, HUB_Y, HUB_W, Col_Mix(COL_P2, hubHueStrip, hubHue * e));
    Draw_Snow(1, HUB_X, HUB_Y, HUB_W, 1.3f);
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
    y = top + 24.0f - hubView[v] + shift;
    ready = Hub_Ready(v);
    if (v != waveView || (ready && !waveReady)) {
        waveHub.at = Anim_Now();
    }
    waveView = v;
    waveReady = ready;
    waveHub.top = top;
    waveNow = &waveHub;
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
        case HUB_SEARCH:
            content = Hub_SearchView(y) - y;
            break;
        case HUB_COMMANDS:
            content = Hub_CommandsView(y) - y;
            break;
        default:
            content = Hub_MatchView(y) - y;
            break;
    }
    waveNow = NULL;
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
                   dragMode == 3 ? COL_W70 : COL_DOT);
    }
    slideFade = 1.0f;
    View_Shift(0.0f);
}

static void Hub_Pics(void) {
    int i;

    if (!hubOpen) {
        return;
    }
    if (Hub_View() == HUB_PROFILE && Slot_Ready(&slotPlayer) && hubPlayer.status == PRO_READY) {
        const hubPlayer_t* pl = &hubPlayer;

        Pic_Want("A:", pl->avatar);
        Pic_Want("f:", pl->country);
        Pic_Want("c:", pl->clan ? (pl->flag[0] ? pl->flag : CLAN_DEFAULT) : "");
        Pic_Want("B:", pl->banner);
        if (Slot_Ready(&slotStats) && hubStats.status == PRO_READY) {
            const hubStats_t* st = &hubStats;
            int elo = hubSeason < HUB_SEASONS - 1 ? st->elo : pl->rating[hubMode];

            Pic_Want("i:", hubTierImage[Tier_Of(elo)]);
            for (i = 0; i < st->weaponCount; i++) {
                Pic_Want("i:", hubWeaponIcon[st->weaponOrder[i]]);
            }
            for (i = 0; i < st->medalCount; i++) {
                Pic_Want("i:", hubMedalIcon[st->medalOrder[i]]);
            }
        }
    }
    if (Hub_View() == HUB_RANKING && Slot_Ready(&slotRank) && hubRank.status == PRO_READY) {
        float first = hubView[HUB_RANKING] - 200.0f;
        int start = SDL_max(0, (int)(first / RANK_ROW));

        for (i = 0; i < 8; i++) {
            Pic_Want("i:", hubTierImage[i]);
        }
        for (i = start; i < SDL_min(hubRank.count, start + 20); i++) {
            const hubRank_t* r = &hubRank.rows[i];

            Pic_Want("a:", r->avatar);
            Pic_Want("f:", r->country);
            Pic_Want("c:", r->clan ? (r->clanPic[0] ? r->clanPic : CLAN_DEFAULT) : "");
            Pic_Want("R:", r->banner);
        }
    }
    if (Hub_View() == HUB_DEMOS || Hub_View() == HUB_PROFILE) {
        const slot_t* s = Hub_View() == HUB_DEMOS ? &slotDemos : &slotProDemos;
        const hubDemos_t* ds = Hub_View() == HUB_DEMOS ? &hubDemos : &hubProDemos;
        int start = Hub_View() == HUB_DEMOS ? SDL_max(0, (int)((hubView[HUB_DEMOS] - 240.0f) / (DEMO_ROW + 12.0f))) : 0;
        int stop = SDL_min(ds->count, Hub_View() == HUB_DEMOS ? start + 16 : HUB_DEMO_MINI);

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
    if ((Hub_View() == HUB_CLANS || Hub_View() == HUB_SEARCH) && Slot_Ready(&slotClans) && hubClans.status == PRO_READY) {
        int start = Hub_View() == HUB_CLANS ? SDL_max(0, (int)((hubView[HUB_CLANS] - 200.0f) / CLAN_ROW)) : 0;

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
    if (Hub_View() == HUB_SEARCH) {
        Pic_Want("a:", meProfile.avatar);
        Pic_Want("f:", meProfile.country);
        Pic_Want("c:", meProfile.clan ? (meProfile.flag[0] ? meProfile.flag : CLAN_DEFAULT) : "");
        for (i = 0; Slot_Ready(&slotFind) && hubFind.status == PRO_READY && i < hubFind.count; i++) {
            Pic_Want("a:", hubFind.players[i].avatar);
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

static bool Hub_Press(int index) {
    int v = Hub_View(), k;

    if (index >= BTN_HUB_MODE_0 && index < BTN_HUB_MODE_0 + HUB_MODES + 1) {
        int i = index - BTN_HUB_MODE_0;

        if (v == HUB_PROFILE && i < HUB_MODES) {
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
        } else if (v == HUB_SERVERS && i <= SRV_MODES + 1 + (int)Club_On()) {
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
        srvSort = index - BTN_SRV_SORT_0;
        srvAt = 0;
        Settings_Save();
        return true;
    }
    if (index == BTN_HUB_SUB_0 + 3 && v == HUB_SERVERS) {
        Servers_Fetch();
        World_Want(0);
        Ping_Want(0);
        srvAt = 0;
        return true;
    }
    if (index >= BTN_HUB_SUB_0 && index < BTN_HUB_SUB_0 + 3 && v == HUB_SERVERS) {
        if (index == BTN_HUB_SUB_0) {
            srvNoEmpty = !srvNoEmpty;
        } else if (index == BTN_HUB_SUB_0 + 1) {
            srvNoFull = !srvNoFull;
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
        } else if (hit->kind == HIT_PLAYER && Steam_IdValid(hit->id) && Club_On()) {
            Hub_Open(HUB_PROFILE, hit->id);
            hubGoal[HUB_PROFILE] = hubView[HUB_PROFILE] = 0.0f;
        } else if (hit->kind == HIT_CLAN && Club_On() && Slot_Shows(&slotClans) && hit->index < hubClans.count) {
            hubClanFrom = hubTab;
            SDL_strlcpy(hubClanSlug, hubClans.clans[hit->index].slug, sizeof(hubClanSlug));
            hubGoal[HUB_CLAN] = hubView[HUB_CLAN] = 0.0f;
            hubTab = HUB_CLANS;
        } else if (hit->kind == HIT_SERVER_FAV) {
            Fav_Toggle(hit->id);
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
                SDL_snprintf(url, sizeof(url), SITE "/perfil/%s", hubWho);
            }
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
    int v = Hub_View();

    return v == HUB_SERVERS ? srvText : v == HUB_COMMANDS ? cmdText : findText;
}

static void Find_Changed(void) {
    if (Hub_View() == HUB_SERVERS || Hub_View() == HUB_COMMANDS) {
        hubGoal[Hub_View()] = 0.0f;
        return;
    }
    findAt = SDL_GetTicks();
    hubGoal[HUB_SEARCH] = 0.0f;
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
    if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && hubHitCount > 0 && buf == findText) {
        Hub_Press(BTN_HUB_ROW_0);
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
    bool want = hubOpen && ((hubTab == HUB_SEARCH && Club_On()) || Hub_View() == HUB_SERVERS || Hub_View() == HUB_COMMANDS) && !boxOpen && !optsOpen && !langOpen && !reportOpen;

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

    if ((v == HUB_SEARCH || v == HUB_SERVERS || v == HUB_COMMANDS) && findTyping && Find_Key(key)) {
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
    dragMode = 3;
    SDL_CaptureMouse(true);
    Hub_BarDrag(y);
    return true;
}

static void Draw_Content(void) {
    Buttons_Hide(BTN_NEXT, BTN_OPT_D);
    Draw_Feed(notesHeat);
    Draw_Card();
}

static void Draw_Flashes(void) {
    int i;

    for (i = 0; i < animCount; i++) {
        int index = animIndex[i];
        const button_t* b = &buttons[index];
        float t = Anim_Since(pressAt[index]), k, grow, s, w, h, r;

        if (t >= 0.35f || !b->visible) {
            continue;
        }
        k = 1.0f - t / 0.35f;
        grow = 7.0f * (1.0f - k * k * k);
        s = Press_Scale(index);
        w = b->w * s;
        h = b->h * s;
        r = SDL_min(BUTTON_R, h * 0.5f);
        Draw_Round(b->x, b->y, b->w, b->h, r, Col_Alpha(COL_WHITE, 0.14f * k * k));
        Draw_RoundLine(b->x + (b->w - w) * 0.5f - grow, b->y + (b->h - h) * 0.5f - grow, w + grow * 2.0f, h + grow * 2.0f, r + grow,
                       Col_Alpha(COL_WHITE, 0.4f * k));
    }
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

static void Fr_Enrich(void) {
    int i, k;

    for (i = 0; i < frCount; i++) {
        steamFriend_t* f = &frList[i];
        const server_t* s;

        if (f->game != STEAMF_GAME_QL || SDL_strcmp(f->state, "match")) {
            continue;
        }
        if (!f->connect[0] || frSpotted[i]) {
            f->connect[0] = '\0';
            frSpotted[i] = false;
            for (k = 0; k < frSpotCount; k++) {
                if (frSpots[k].id == f->id) {
                    SDL_strlcpy(f->connect, frSpots[k].addr, sizeof(f->connect));
                    frSpotted[i] = true;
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
    if (frSample || !frOpen || frState != STEAMF_UP || !serversLoaded || (frSpotWhen && now - frSpotWhen < FR_SPOT_EVERY)) {
        return;
    }
    for (i = 0; i < frCount && !want; i++) {
        const steamFriend_t* f = &frList[i];

        want = f->game == STEAMF_GAME_QL && !SDL_strcmp(f->state, "match") && (!f->connect[0] || frSpotted[i]);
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

static void Fr_Face(int index, float x, float y, float size, float radius) {
    const steamFriend_t* f = &frList[index];
    const frAvatar_t* av = Fr_Avatar(f->id);
    const char* p = frPlain[index];
    const char* q = p;
    const char* up;
    char first[8];
    float level = f->persona == STEAMF_OFF ? 0.55f : 1.0f;
    int font = size < 30.0f ? FONT_TINY : FONT_SV_COUNT;

    if (av && av->img.tex) {
        Draw_RoundImage(&av->img, x, y, size, size, radius, Col_Gray(level, av->heat));
        return;
    }
    Text_Code(&q);
    SDL_strlcpy(first, p, SDL_min(sizeof(first), (size_t)(q - p) + 1));
    up = Text_Upper(first);
    Draw_Round(x, y, size, size, radius, Col_Mix(COL_P2, Col_Hue(p), level));
    Draw_Text(font, x + (size - Text_Width(font, up, -1)) * 0.5f, Text_Mid(font, y + size * 0.5f),
              Col_Gray(0.95f * level, 1.0f), up, -1);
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
    float ay = y + (FR_ROW - FR_AVATAR) * 0.5f, hot = SDL_max(heat[BTN_FR_ROW_0 + k], heat[BTN_FR_JOIN_0 + k]), tx, limit;
    bool card = Fr_Addr(f->connect);
    bool invite = myMatch[0] && f->persona != STEAMF_OFF && SDL_strcmp(f->connect, myMatch);
    Uint32 color = Fr_Color(f);

    frRowId[k] = f->id;
    Button_Set(BTN_FR_ROW_0 + k, x, clipTop, w, clipBottom - clipTop, frOpen && card && clipBottom > clipTop + 1.0f);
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
    Draw_NameFit(FONT_SV_NAME, tx, y + 17.0f, f->persona == STEAMF_OFF ? COL_W70 : COL_WHITE, f->name, 0.5f, limit - tx);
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
    float tx = ax + FR_AVATAR + 12.0f;
    Uint32 color = Fr_Color(f);

    Fr_Face(index, ax, ay, FR_AVATAR, 6.0f);
    Draw_Round(ax + FR_AVATAR - 8.0f, ay + FR_AVATAR - 8.0f, 12.0f, 12.0f, 6.0f, COL_P2);
    Draw_Round(ax + FR_AVATAR - 5.5f, ay + FR_AVATAR - 5.5f, 7.0f, 7.0f, 3.5f, Col_Mix(COL_P2, color | 0xFFu, (float)(color & 255) / 255.0f));
    boxInviteId[k] = f->id;
    Fr_Pill(BTN_INV_0 + k, px, y + (FR_ROW - 20.0f) * 0.5f, boxClipTop, boxClipBottom, text, boxOpen, sent);
    Draw_NameFit(FONT_SV_NAME, tx, y + 17.0f, COL_WHITE, f->name, 0.5f, px - 8.0f - tx);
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
            Fr_Face(index, x + 6.0f, mid - 12.0f, 24.0f, 6.0f);
            Fr_Name(&frList[index], x + 38.0f, mid, COL_WHITE, w - 44.0f);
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
    if (frState == STEAMF_DOWN || frState == STEAMF_REFUSED) {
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
    float right = px + FR_W - 20.0f, mid = py + FR_HEAD * 0.5f;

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

static void Friends_Draw(void) {
    float px = FR_X, py = FR_Y, keep = slideFade;

    if (!frOpen) {
        return;
    }
    Button_Set(BTN_FR_PANEL, FR_X, FR_Y, FR_W, FR_H, true);
    Draw_Sheet(px, py, FR_W, FR_H, COL_P1);
    Draw_Strip(px, py, FR_W, COL_P2);
    Draw_Snow(2, px, py, FR_W, 4.1f);
    slideFade = hubFonts ? SDL_clamp(1.0f - hubHeat / 0.4f, 0.0f, 1.0f) : 1.0f;
    Friends_Head(px, py);
    Friends_List(px, py);
    slideFade = keep;
}

static void Fr_TakeAvatar(steamAvatar_t* a) {
    frAvatar_t* av = Fr_Avatar(a->id);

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
        Image_Make(&av->img, a->rgba, a->w, a->h, FR_AVATAR);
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
    frOpen = side;
    colW = side ? FR_X - 12.0f - COL_LEFT : COL_WIDE;
    colX = COL_LEFT;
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
}

static void Friends_Press(int index) {
    if (index == BTN_FR_FOLD) {
        frFold = !frFold;
    } else if (index == BTN_FR_STEAM) {
        SDL_OpenURL("steam://open/main");
        steamChecked = 0;
    } else if (index >= BTN_FR_JOIN_0 && index < BTN_FR_ROW_0) {
        Fr_Join(frRowId[index - BTN_FR_JOIN_0]);
    } else if (index >= BTN_FR_ROW_0 && index < BTN_FR_INV_0) {
        Fr_Card(frRowId[index - BTN_FR_ROW_0]);
    } else if (index >= BTN_FR_INV_0 && index < BTN_FR_PANEL) {
        Fr_MatchInvite(frRowId[index - BTN_FR_INV_0]);
    }
}

static bool Friends_Wheel(float x, float y, float amount) {
    if (!Friends_Over(x, y)) {
        return false;
    }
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
        Uint32 c = Col_Hue(sample[i].name);
        int p;

        if (i % 4 == 3 || !(a.rgba = SDL_malloc(64 * 64 * 4))) {
            continue;
        }
        a.id = frList[i].id;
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
    if (!SDL_strcmp(mode, "tarjeta") || !SDL_strcmp(mode, "invitar") || !SDL_strcmp(mode, "afuera")) {
        frCardWant = FR_SAMPLE_ID + (mode[0] == 'a' ? 1 : 0);
        frCardInvite = mode[0] == 'i';
    }
}

#endif

#define REPORT_URL "https://www.quakeclub.com/api/qz/reporte"
#define REPORT_TEXT 5000
#define REPORT_NAME 40
#define REPORT_IMAGE_MAX (5 * 1024 * 1024)
#define REPORT_LOG_MAX (768 * 1024)
#define REPORT_DUMP_MAX (8 * 1024 * 1024)
#define REPORT_W 980.0f
#define REPORT_H 570.0f
#define REPORT_PAD 30.0f
#define REPORT_LEFT 470.0f
#define REPORT_LINE 24.0f

enum { REPORT_IDLE, REPORT_SENDING, REPORT_DONE, REPORT_NET, REPORT_LIMIT, REPORT_EMPTY };
enum { REPORT_SYSTEM, REPORT_VERSIONS, REPORT_LOGS, REPORT_CRASH, REPORT_CONFIG };

typedef struct {
    char* data;
    size_t len, cap;
    bool bad;
} reportBuf_t;

typedef struct {
    char best[1024];
    SDL_Time at;
} reportShot_t;

static const int reportLabels[REPORT_CHECKS] = {TXT_REPORT_SYSTEM, TXT_REPORT_VERSIONS, TXT_REPORT_LOGS, TXT_REPORT_CRASH, TXT_REPORT_CONFIG};
static float reportHeat, reportTextH, reportScroll, reportViewH, reportViewMost, reportRowH[REPORT_CHECKS];
static char reportText[REPORT_TEXT + 8], reportName[REPORT_NAME + 8], reportPickPath[1024], reportType[96];
static char reportImages[REPORT_IMAGES][1024];
static char reportDraw[16384];
static int reportFocus, reportImageCount, reportId, reportShown;
static bool reportChecks[REPORT_CHECKS], reportPreview, reportHasCrash, reportTyping;
static SDL_AtomicInt reportState, reportPicked;
static SDL_Thread* reportThread;
static reportBuf_t reportBody, reportView;

static void Report_Put(reportBuf_t* b, const void* data, size_t n) {
    if (b->bad) {
        return;
    }
    if (b->len + n + 1 > b->cap) {
        size_t cap = SDL_max(b->cap * 2, b->len + n + 4096);
        char* grown = SDL_realloc(b->data, cap);

        if (!grown) {
            b->bad = true;
            return;
        }
        b->data = grown;
        b->cap = cap;
    }
    SDL_memcpy(b->data + b->len, data, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void Report_Puts(reportBuf_t* b, const char* text) {
    Report_Put(b, text, SDL_strlen(text));
}

static void Report_Free(reportBuf_t* b) {
    SDL_free(b->data);
    SDL_zerop(b);
}

static void Report_Json(reportBuf_t* b, const char* key, const char* value) {
    const unsigned char* p;
    char esc[8];

    Report_Puts(b, b->len > 1 ? ",\n  \"" : "\n  \"");
    Report_Puts(b, key);
    Report_Puts(b, "\": \"");
    for (p = (const unsigned char*)value; *p; p++) {
        if (*p == '"' || *p == '\\') {
            esc[0] = '\\';
            esc[1] = (char)*p;
            Report_Put(b, esc, 2);
        } else if (*p < 0x20 || *p == 0x7f) {
            SDL_snprintf(esc, sizeof(esc), "\\u%04x", *p);
            Report_Puts(b, esc);
        } else {
            Report_Put(b, p, 1);
        }
    }
    Report_Puts(b, "\"");
}

static void Report_Tail(const char* text, const char* key, char* out, size_t size) {
    const char* hit = NULL;
    const char* p = text;
    size_t len = 0;

    while ((p = SDL_strstr(p, key)) != NULL) {
        hit = p;
        p++;
    }
    if (!hit) {
        return;
    }
    hit += SDL_strlen(key);
    while (hit[len] && hit[len] != '\r' && hit[len] != '\n' && len + 1 < size) {
        len++;
    }
    SDL_memcpy(out, hit, len);
    out[len] = '\0';
}

static void Report_Gpu(char* out, size_t size) {
    char path[1200];
    size_t n = 0;
    char* log;

    out[0] = '\0';
    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/qconsole.log", basePath);
    log = SDL_LoadFile(path, &n);
    if (!log) {
        return;
    }
    Report_Tail(log, "VK_RENDERER: ", out, size);
    if (!out[0]) {
        Report_Tail(log, "GL_RENDERER: ", out, size);
    }
    SDL_free(log);
}

static void Report_Cpu(char* out, size_t size) {
    out[0] = '\0';
#ifdef _WIN32
    {
        DWORD bytes = (DWORD)size;

        if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", RRF_RT_REG_SZ, NULL,
                         out, &bytes) != ERROR_SUCCESS) {
            out[0] = '\0';
        }
    }
#elif defined(__linux__)
    {
        size_t n = 0;
        char* info = SDL_LoadFile("/proc/cpuinfo", &n);

        if (info) {
            Report_Tail(info, "model name\t: ", out, size);
            SDL_free(info);
        }
    }
#endif
}

static void Report_Os(char* out, size_t size) {
    out[0] = '\0';
#ifdef _WIN32
    {
        char build[32] = "", version[32] = "";
        DWORD a = sizeof(build), b = sizeof(version);

        RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "CurrentBuildNumber", RRF_RT_REG_SZ, NULL, build, &a);
        RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "DisplayVersion", RRF_RT_REG_SZ, NULL, version, &b);
        if (build[0]) {
            SDL_snprintf(out, size, "build %s%s%s", build, version[0] ? " " : "", version);
        }
    }
#elif defined(__linux__)
    {
        size_t n = 0;
        char* info = SDL_LoadFile("/etc/os-release", &n);

        if (info) {
            Report_Tail(info, "PRETTY_NAME=", out, size);
            SDL_free(info);
        }
    }
#endif
}

static void Report_Datos(reportBuf_t* b) {
    char line[256], extra[160];
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));

    Report_Puts(b, "{");
    if (reportChecks[REPORT_SYSTEM]) {
        Report_Os(extra, sizeof(extra));
        SDL_snprintf(line, sizeof(line), "%s%s%s", SDL_GetPlatform(), extra[0] ? " " : "", extra);
        Report_Json(b, "sistema", line);
        Report_Cpu(extra, sizeof(extra));
        SDL_snprintf(line, sizeof(line), "%s%s%d threads", extra, extra[0] ? ", " : "", SDL_GetNumLogicalCPUCores());
        Report_Json(b, "procesador", line);
        SDL_snprintf(line, sizeof(line), "%d MB", SDL_GetSystemRAM());
        Report_Json(b, "memoria", line);
        Report_Gpu(extra, sizeof(extra));
        if (extra[0]) {
            Report_Json(b, "grafica", extra);
        }
        if (mode) {
            SDL_snprintf(line, sizeof(line), "%dx%d @ %.0f Hz", mode->w, mode->h, mode->refresh_rate);
            Report_Json(b, "pantalla", line);
        }
    }
    if (reportChecks[REPORT_VERSIONS]) {
        Report_Json(b, "version", installedVersion);
        Report_Json(b, "launcher", PRODUCT_VERSION);
        Report_Json(b, "canal", betaChannel ? "beta" : "stable");
        Report_Json(b, "renderer", Renderer_Vulkan() ? "vulkan" : "opengl");
        Report_Json(b, "idioma", langCodes[lang]);
    }
    Report_Puts(b, b->len > 1 ? "\n}" : "}");
}

static char* Report_Log(const char* file, size_t* size) {
    char path[1200];
    char* data;
    char* clean;
    size_t n = 0, from = 0, i;

    *size = 0;
    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/%s", basePath, file);
    data = SDL_LoadFile(path, &n);
    if (!data) {
        return NULL;
    }
    if (n > REPORT_LOG_MAX - 8192) {
        from = n - (REPORT_LOG_MAX - 8192);
        while (from < n && data[from] != '\n') {
            from++;
        }
        if (from < n) {
            from++;
        }
    }
    clean = SDL_malloc((n - from) * 2 + 16);
    if (!clean) {
        SDL_free(data);
        return NULL;
    }
    *size = Crash_Hide(data + from, n - from, clean);
    SDL_free(data);
    for (i = 0; i < *size; i++) {
        if (!clean[i]) {
            clean[i] = ' ';
        }
    }
    if (*size > REPORT_LOG_MAX) {
        *size = REPORT_LOG_MAX;
    }
    return clean;
}

static const char* Report_Kind(const unsigned char* d, size_t n) {
    if (n >= 8 && d[0] == 0x89 && d[1] == 'P' && d[2] == 'N' && d[3] == 'G' && d[4] == 0x0d && d[5] == 0x0a && d[6] == 0x1a && d[7] == 0x0a) {
        return "png";
    }
    if (n >= 3 && d[0] == 0xff && d[1] == 0xd8 && d[2] == 0xff) {
        return "jpg";
    }
    return NULL;
}

static void Report_Size(reportBuf_t* view, const char* field, const char* name, size_t n) {
    char line[200];

    SDL_snprintf(line, sizeof(line), "%s: %s (%d KB)\n", field, name, (int)((n + 1023) / 1024));
    Report_Puts(view, line);
}

static void Report_Part(reportBuf_t* body, const char* bound, const char* field, const char* name, const char* type) {
    Report_Puts(body, "--");
    Report_Puts(body, bound);
    Report_Puts(body, "\r\nContent-Disposition: form-data; name=\"");
    Report_Puts(body, field);
    if (name) {
        Report_Puts(body, "\"; filename=\"");
        Report_Puts(body, name);
        Report_Puts(body, "\"\r\nContent-Type: ");
        Report_Puts(body, type);
    } else {
        Report_Puts(body, "\"");
    }
    Report_Puts(body, "\r\n\r\n");
}

static void Report_File(reportBuf_t* body, reportBuf_t* view, const char* bound, const char* field, const char* name, const char* type,
                        const void* data, size_t n) {
    if (body) {
        Report_Part(body, bound, field, name, type);
        Report_Put(body, data, n);
        Report_Puts(body, "\r\n");
    }
    if (view) {
        Report_Size(view, field, name, n);
    }
}

static void Report_Logs(reportBuf_t* body, reportBuf_t* view, const char* bound, const char* file, const char* name) {
    size_t n;
    char* data = Report_Log(file, &n);

    if (data) {
        Report_File(body, view, bound, "registro", name, "text/plain", data, n);
        SDL_free(data);
    }
}

static void Report_Dump(reportBuf_t* body, reportBuf_t* view, const char* bound) {
    char path[1200], txt[1200];
    SDL_PathInfo dump, crash;
    size_t n = 0;
    unsigned char* data;

    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/crash.dmp", basePath);
    SDL_snprintf(txt, sizeof(txt), "%s" BASE_DIR "/crash.txt", basePath);
    if (!SDL_GetPathInfo(path, &dump) || dump.type != SDL_PATHTYPE_FILE || dump.size > REPORT_DUMP_MAX) {
        return;
    }
    if (!SDL_GetPathInfo(txt, &crash) || dump.modify_time + SDL_SECONDS_TO_NS(120) < crash.modify_time) {
        return;
    }
    data = SDL_LoadFile(path, &n);
    if (data && n >= 32 && n <= REPORT_DUMP_MAX && !SDL_memcmp(data, "MDMP", 4)) {
        Report_File(body, view, bound, "volcado", "crash.dmp", "application/octet-stream", data, n);
    }
    SDL_free(data);
}

static bool Report_Build(reportBuf_t* body, reportBuf_t* view) {
    reportBuf_t datos;
    char bound[48], name[32];
    int i;

    SDL_zero(datos);
    SDL_snprintf(bound, sizeof(bound), "qzreporte%08x%08x", (unsigned)SDL_rand_bits(), (unsigned)SDL_rand_bits());
    SDL_snprintf(reportType, sizeof(reportType), "multipart/form-data; boundary=%s", bound);
    Report_Datos(&datos);
    if (body) {
        Report_Part(body, bound, "texto", NULL, NULL);
        Report_Puts(body, reportText);
        Report_Puts(body, "\r\n");
        if (reportName[0]) {
            Report_Part(body, bound, "discord", NULL, NULL);
            Report_Puts(body, reportName);
            Report_Puts(body, "\r\n");
        }
        Report_Part(body, bound, "datos", NULL, NULL);
        Report_Puts(body, datos.data ? datos.data : "{}");
        Report_Puts(body, "\r\n");
    }
    if (view) {
        Report_Puts(view, "texto\n");
        Report_Puts(view, reportText[0] ? reportText : "-");
        Report_Puts(view, "\n\ndiscord\n");
        Report_Puts(view, reportName[0] ? reportName : "-");
        Report_Puts(view, "\n\ndatos\n");
        Report_Puts(view, datos.data ? datos.data : "{}");
        Report_Puts(view, "\n\n");
    }
    Report_Free(&datos);
    if (reportChecks[REPORT_LOGS]) {
        Report_Logs(body, view, bound, "qconsole.log", "qconsole.log");
        Report_Logs(body, view, bound, "launcher.log", "launcher.log");
    }
    if (reportChecks[REPORT_CRASH] && reportHasCrash) {
        Report_Logs(body, view, bound, "crash.txt", "crash.txt");
        Report_Dump(body, view, bound);
    }
    if (reportChecks[REPORT_CONFIG]) {
        Report_Logs(body, view, bound, "qzconfig.cfg", "config.cfg");
    }
    for (i = 0; i < reportImageCount; i++) {
        size_t n = 0;
        void* data = SDL_LoadFile(reportImages[i], &n);
        const char* kind = data ? Report_Kind(data, n) : NULL;

        if (kind && n <= REPORT_IMAGE_MAX) {
            SDL_snprintf(name, sizeof(name), "imagen-%d.%s", i + 1, kind);
            Report_File(body, view, bound, "imagen", name, kind[0] == 'p' ? "image/png" : "image/jpeg", data, n);
        }
        SDL_free(data);
    }
    if (body) {
        Report_Puts(body, "--");
        Report_Puts(body, bound);
        Report_Puts(body, "--\r\n");
    }
    return !(body && body->bad) && !(view && view->bad);
}

static int SDLCALL Report_Thread(void* data) {
    char out[512];
    const char* v;
    long code;
    int id = 0;

    (void)data;
    code = Http_Upload(REPORT_URL, reportBody.data, reportBody.len, reportType, out, sizeof(out));
    if (code == 200 && (v = Json_Value(out, "\"id\"")) != NULL) {
        id = SDL_atoi(v);
    }
    reportId = id;
    SDL_SetAtomicInt(&reportState, id > 0 ? REPORT_DONE : code == 429 ? REPORT_LIMIT : REPORT_NET);
    Wake();
    return 0;
}

static void Report_Send(void) {
    const char* p = reportText;

    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    while (*p == ' ' || *p == '\n' || *p == '\t') {
        p++;
    }
    if (SDL_strlen(p) < 5) {
        reportShown = REPORT_EMPTY;
        reportFocus = 0;
        return;
    }
    Report_Free(&reportBody);
    if (!Report_Build(&reportBody, NULL)) {
        Report_Free(&reportBody);
        reportShown = REPORT_NET;
        return;
    }
    reportShown = REPORT_IDLE;
    SDL_SetAtomicInt(&reportState, REPORT_SENDING);
    reportThread = SDL_CreateThread(Report_Thread, "report", NULL);
    if (!reportThread) {
        SDL_SetAtomicInt(&reportState, REPORT_IDLE);
        Report_Free(&reportBody);
        reportShown = REPORT_NET;
    }
}

static void Report_ViewMake(void) {
    Report_Free(&reportView);
    if (!Report_Build(NULL, &reportView)) {
        Report_Free(&reportView);
    }
    reportScroll = 0.0f;
}

static void Report_AddImage(const char* path) {
    SDL_PathInfo info;
    unsigned char head[8];
    SDL_IOStream* io;
    size_t got;
    int i;

    if (reportImageCount >= REPORT_IMAGES || !path[0]) {
        return;
    }
    for (i = 0; i < reportImageCount; i++) {
        if (!SDL_strcmp(reportImages[i], path)) {
            return;
        }
    }
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || info.size > REPORT_IMAGE_MAX || info.size < 8) {
        return;
    }
    io = SDL_IOFromFile(path, "rb");
    if (!io) {
        return;
    }
    got = SDL_ReadIO(io, head, sizeof(head));
    SDL_CloseIO(io);
    if (!Report_Kind(head, got)) {
        return;
    }
    SDL_strlcpy(reportImages[reportImageCount++], path, sizeof(reportImages[0]));
    reportShown = REPORT_IDLE;
    if (reportPreview) {
        Report_ViewMake();
    }
}

static void SDLCALL Report_PickDone(void* userdata, const char* const* files, int filter) {
    (void)userdata;
    (void)filter;
    if (files && files[0] && !SDL_GetAtomicInt(&reportPicked)) {
        SDL_strlcpy(reportPickPath, files[0], sizeof(reportPickPath));
        SDL_SetAtomicInt(&reportPicked, 1);
        Wake();
    }
}

static SDL_EnumerationResult SDLCALL Report_Shot(void* userdata, const char* dir, const char* name) {
    reportShot_t* shot = userdata;
    const char* dot = SDL_strrchr(name, '.');
    size_t len = SDL_strlen(dir);
    char path[1024];
    SDL_PathInfo info;
    int i;

    if (!dot || (SDL_strcasecmp(dot, ".png") && SDL_strcasecmp(dot, ".jpg") && SDL_strcasecmp(dot, ".jpeg"))) {
        return SDL_ENUM_CONTINUE;
    }
    SDL_snprintf(path, sizeof(path), "%s%s%s", dir, len && (dir[len - 1] == '/' || dir[len - 1] == '\\') ? "" : "/", name);
    for (i = 0; i < reportImageCount; i++) {
        if (!SDL_strcmp(reportImages[i], path)) {
            return SDL_ENUM_CONTINUE;
        }
    }
    if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE && info.size <= REPORT_IMAGE_MAX && info.modify_time > shot->at) {
        shot->at = info.modify_time;
        SDL_strlcpy(shot->best, path, sizeof(shot->best));
    }
    return SDL_ENUM_CONTINUE;
}

static void Report_Recent(void) {
    char dir[1200];
    reportShot_t shot;

    SDL_zero(shot);
    shot.at = -1;
    SDL_snprintf(dir, sizeof(dir), "%s" BASE_DIR "/screenshots", basePath);
    SDL_EnumerateDirectory(dir, Report_Shot, &shot);
    if (shot.best[0]) {
        Report_AddImage(shot.best);
    }
}

static void Report_Open(void) {
    char path[1200];
    SDL_PathInfo info;
    int i;

    SDL_snprintf(path, sizeof(path), "%s" BASE_DIR "/crash.txt", basePath);
    reportHasCrash = gameFound && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
    for (i = 0; i < REPORT_CHECKS; i++) {
        reportChecks[i] = i != REPORT_CONFIG;
    }
    reportChecks[REPORT_CRASH] = reportHasCrash;
    reportPreview = false;
    reportShown = REPORT_IDLE;
    reportFocus = 0;
    reportScroll = 0.0f;
    reportOpen = true;
    optsOpen = false;
    langOpen = false;
    boxOpen = false;
}

static void Report_Close(void) {
    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    reportOpen = false;
    reportPreview = false;
    Report_Free(&reportView);
}

static void Report_Type(const char* text) {
    char* buf = reportFocus ? reportName : reportText;
    size_t max = reportFocus ? REPORT_NAME : REPORT_TEXT, n = SDL_strlen(buf);
    const unsigned char* p = (const unsigned char*)text;

    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    while (*p) {
        unsigned char c = *p;
        size_t len = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : 4, k;

        for (k = 1; k < len && p[k]; k++) {
        }
        if (k < len) {
            break;
        }
        if (len == 1 && (c == '\r' || c == 0x7f || (c < 0x20 && c != '\n' && c != '\t') || (reportFocus && (c == '\n' || c == '\t')))) {
            p++;
            continue;
        }
        if (n + len > max) {
            break;
        }
        if (c == '\t') {
            buf[n++] = ' ';
        } else {
            SDL_memcpy(buf + n, p, len);
            n += len;
        }
        p += len;
    }
    buf[n] = '\0';
    reportShown = REPORT_IDLE;
}

static void Report_Key(SDL_Keycode key) {
    char* buf = reportFocus ? reportName : reportText;
    bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;

    if (key == SDLK_ESCAPE) {
        Report_Close();
        return;
    }
    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    if (key == SDLK_TAB) {
        reportFocus = !reportFocus;
    } else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && ctrl) {
        Report_Send();
    } else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && !reportFocus) {
        Report_Type("\n");
    } else if (key == SDLK_BACKSPACE) {
        size_t n = SDL_strlen(buf);

        while (n > 0 && ((unsigned char)buf[n - 1] & 0xC0) == 0x80) {
            n--;
        }
        if (n > 0) {
            n--;
        }
        buf[n] = '\0';
    } else if (key == SDLK_V && ctrl) {
        char* clip = SDL_GetClipboardText();

        if (clip) {
            Report_Type(clip);
            SDL_free(clip);
        }
    }
}

static void Report_Wheel(float y) {
    if (reportPreview) {
        reportScroll = SDL_clamp(reportScroll - y * 48.0f, 0.0f, reportViewMost);
    }
}

static void Report_Press(int index) {
    if (index == BTN_REPORT_CANCEL) {
        Report_Close();
        return;
    }
    if (SDL_GetAtomicInt(&reportState) == REPORT_SENDING) {
        return;
    }
    if (index == BTN_REPORT_TEXT || index == BTN_REPORT_NAME) {
        reportFocus = index == BTN_REPORT_NAME;
    } else if (index == BTN_REPORT_ATTACH) {
        static const SDL_DialogFileFilter filters[] = {{"PNG, JPG", "png;jpg;jpeg"}};

        SDL_ShowOpenFileDialog(Report_PickDone, NULL, window, filters, 1, NULL, false);
    } else if (index == BTN_REPORT_RECENT) {
        Report_Recent();
    } else if (index >= BTN_REPORT_IMG_0 && index < BTN_REPORT_IMG_0 + reportImageCount) {
        int i;

        for (i = index - BTN_REPORT_IMG_0; i + 1 < reportImageCount; i++) {
            SDL_strlcpy(reportImages[i], reportImages[i + 1], sizeof(reportImages[0]));
        }
        reportImageCount--;
        if (reportPreview) {
            Report_ViewMake();
        }
    } else if (index >= BTN_REPORT_CHK_0 && index < BTN_REPORT_CHK_0 + REPORT_CHECKS) {
        reportChecks[index - BTN_REPORT_CHK_0] = !reportChecks[index - BTN_REPORT_CHK_0];
    } else if (index == BTN_REPORT_PREVIEW) {
        reportPreview = !reportPreview;
        if (reportPreview) {
            Report_ViewMake();
        } else {
            Report_Free(&reportView);
        }
    } else if (index == BTN_REPORT_SEND) {
        Report_Send();
    }
}

static void Report_Poll(void) {
    int state = SDL_GetAtomicInt(&reportState);

    if (state != REPORT_IDLE && state != REPORT_SENDING) {
        SDL_WaitThread(reportThread, NULL);
        reportThread = NULL;
        Report_Free(&reportBody);
        SDL_SetAtomicInt(&reportState, REPORT_IDLE);
        if (state == REPORT_DONE) {
            char line[200];

            SDL_snprintf(line, sizeof(line), T(TXT_REPORT_DONE), reportId);
            Toast(line);
            if (reportChecks[REPORT_CRASH] && reportHasCrash) {
                Crash_Clear();
            }
            reportText[0] = '\0';
            reportName[0] = '\0';
            reportImageCount = 0;
            Report_Close();
        } else {
            reportShown = state;
        }
    }
    if (SDL_GetAtomicInt(&reportPicked)) {
        Report_AddImage(reportPickPath);
        SDL_SetAtomicInt(&reportPicked, 0);
    }
    if (reportOpen && !SDL_TextInputActive(window)) {
        SDL_StartTextInput(window);
    } else if (!reportOpen && reportTyping && !findTyping) {
        SDL_StopTextInput(window);
    }
    reportTyping = reportOpen;
}

static float Report_Lines(int font, float x, float y, float width, float lineH, Uint32 rgba, const char* text) {
    char* line = reportDraw;
    char* end;

    SDL_strlcpy(reportDraw, text, sizeof(reportDraw));
    wrapPlain = true;
    for (;;) {
        end = SDL_strchr(line, '\n');
        if (end) {
            *end = '\0';
        }
        y = line[0] ? Draw_Wrapped(font, x, y, width, lineH, rgba, line) : y + lineH;
        if (!end) {
            break;
        }
        line = end + 1;
    }
    wrapPlain = false;
    return y;
}

static void Report_Clip(float x, float y, float w, float h) {
    SDL_Rect clip;

    clip.x = (int)(x * uiScale);
    clip.y = (int)(y * uiScale);
    clip.w = (int)(w * uiScale);
    clip.h = (int)(h * uiScale) + 1;
    SDL_SetRenderClipRect(renderer, &clip);
}

static void Report_Field(int index, float x, float y, float w, float h, bool focus) {
    Button_Set(index, x, y, w, h, true);
    Draw_Round(x, y, w, h, ITEM_R, COL_P1);
    Draw_RoundLine(x, y, w, h, ITEM_R, focus ? COL_W70 : Col_Mix(COL_P4, COL_W40, heat[index]));
}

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
    if (option && !SDL_strcmp(option, "buscar") && id) {
        SDL_strlcpy(findText, id, sizeof(findText));
        findAt = 0;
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
    bool running = true, moving = false, inside = false, shown = false, failed = false;
    int lastState = CHECK_RUNNING, forced = -1, press = -1, autoSteps = 0;
    Uint64 last, now;
    char stale[1100], failure[256];

    if (argc == 2 && !SDL_strcmp(argv[1], VULKAN_CHECK)) {
#ifdef _WIN32
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
        return Vulkan_Check();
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
                     : !SDL_strcmp(option, "buscar")                                     ? HUB_SEARCH
                     : !SDL_strcmp(option, "comandos")                                   ? HUB_COMMANDS
                                                                                         : HUB_PROFILE;
    }
    notesGoal = option && option[0] == '3' ? 260.0f : 0.0f;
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
    Open_FromArgs();
#ifndef LAUNCHER_SHOT
    if (!Instance_Take()) {
        if (openDemo[0]) {
            Open_Forward();
        }
        SDL_Quit();
        return 0;
    }
#endif
    {
        char target[1100];

        if (!movedNow && gameArgCount == 0 && !openDemo[0] && Folder_Want(target, sizeof(target)) && !Game_Running() && Folder_Move(target)) {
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
    SteamF_Init();

    Fonts_Load();
    Hub_FontsStart();
    Image_FromPng(&logo, launcherLogo, launcherLogoSize, LOGO);
    Image_FromPng(&iconSteam, launcherSteam, launcherSteamSize, STEAM_ICON);
    Image_FromPng(&iconDiscord, launcherDiscord, launcherDiscordSize, DISCORD_ICON);
    Image_FromPng(&iconSeal, launcherSeal, launcherSealSize, SEAL_ICON);
    Icons_Load();
    Lang_Flags();
    Image_LoadHero();
    Lights_Load();
    Image_FromPng(&hat, launcherHat, sizeof(launcherHat), LOGO * HAT_SIZE);
    Art_Blur();
    Image_Vignette();
    Settings_Load();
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
    option = SDL_getenv("LAUNCHER_STEAMF");
    if (option && option[0]) {
        frForce = true;
        frProbeUntil = SDL_GetTicks() + (Uint64)SDL_atoi(option) * 1000;
    }
    option = SDL_getenv("LAUNCHER_MUNDO");
    if (option && !SDL_strcmp(option, "real")) {
        frForce = true;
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
        bool have = SDL_WaitEventTimeout(&event, !shown || moving ? 1 : lastState == CHECK_RUNNING || busy || Snow_Wanted() ? 33 : inside || findTyping ? 40 : 500);

        while (have) {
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
                        bool boxWas = boxOpen, hubWas = hubOpen;

                        if (Hub_BarGrab(mx, my)) {
                            break;
                        }
                        if (hit >= 0 && hit != BTN_VEIL && buttons[hit].w * buttons[hit].h < 200000.0f) {
                            pressAt[hit] = Anim_Now();
                        } else if (hit < 0 && Play_Refused(mx, my)) {
                            shakeAt[BTN_PLAY] = Anim_Now();
                        }
                        if ((hit >= 0 || !Feed_Grab(mx, my)) && Button_Press(hit) && !Game_Stay() && Quit_Ok()) {
                            running = false;
                        }
                        if (hit >= 0 && ((boxOpen && !boxWas) || (hubOpen && !hubWas && buttons[hit].y > TOP_MID * 2.0f))) {
                            pressAt[hit] = 0;
                        }
                    } else if (event.button.button == SDL_BUTTON_RIGHT) {
                        Addr_Hit(Button_At(event.button.x / uiScale, event.button.y / uiScale));
                    } else if (event.button.button == SDL_BUTTON_X1) {
                        Setup_Back();
                    }
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (dragMode == 3) {
                        Hub_BarDrag(event.motion.y / uiScale);
                    } else if (dragMode) {
                        Feed_Drag(event.motion.y / uiScale);
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (event.button.button == SDL_BUTTON_LEFT && dragMode) {
                        dragMode = 0;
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
                    } else if (setup.step == STEP_NONE && !install.active) {
                        Notes_Scroll(-event.wheel.y * 72.0f);
                    }
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (Key_Press(event.key.key) && !Game_Stay() && Quit_Ok()) {
                        running = false;
                    }
                    break;
                case SDL_EVENT_TEXT_INPUT:
                    if (reportOpen && event.text.text) {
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
        if (lastState == CHECK_RUNNING && SDL_GetAtomicInt(&checkState) == CHECK_DONE && updateAvailable &&
            SDL_strcmp(toldVersion, latestVersion) && Game_Open()) {
            char told[160];

            SDL_strlcpy(toldVersion, latestVersion, sizeof(toldVersion));
            SDL_snprintf(told, sizeof(told), T(SDL_strstr(latestVersion, "-preview-") ? TXT_NEW_VERSION_BETA : TXT_NEW_VERSION),
                         latestVersion);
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
        Open_Poll();
        if (Job_Poll() || (Launch_Poll() && !Game_Stay())) {
            running = false;
        }
        Game_Poll();
        Taskbar_Update();
        Servers_Poll();
        if (!shot) {
            Update_Auto();
        }
        if (checkPending && Check_Again()) {
            checkPending = false;
        }
        Steam_Poll(SDL_GetTicks());
        Friends_Poll();
        busy = SDL_GetAtomicInt(&jobRun) == RUN_BUSY;
        if (!shot) {
            inside = Hover_Poll();
        }
#ifdef LAUNCHER_SHOT
        if (!Probe_Tick()) {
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
#ifdef LAUNCHER_SHOT
        probeDraw = SDL_GetTicksNS();
#endif
        Draw_Frame();
#ifdef LAUNCHER_SHOT
        probeDraw = SDL_GetTicksNS() - probeDraw;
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
            Box_Open(&servers[SDL_min(boxWant - 1, serverCount - 1)]);
        } else if (shot && frCardWant && (serversLoaded || serversFailed) && !boxOpen) {
            Fr_Card(frCardWant);
            boxInvite = frCardInvite;
            frCardWant = 0;
        } else if (shot && !frProbeUntil && !moving && lastState != CHECK_RUNNING && !busy && SDL_GetAtomicInt(&serversState) == 0 && SDL_GetAtomicInt(&shotsState) == 0 &&
                   SDL_GetAtomicInt(&liveState) == 0 && SDL_GetAtomicInt(&picsState) == 0 && (!(boxWant || boxOpen) || liveLoaded || liveFailed) && !frCardWant &&
                   SDL_GetAtomicInt(&meState) != 1 && !Hub_Busy() && (hubShotTab < 0 || hubShotDone) && Shot_World()) {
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
            option = SDL_getenv("LAUNCHER_SLIDE");
            if (option && option[0]) {
                stepHeat = (float)SDL_atof(option);
            }
#endif
            optsHeat = optsOpen ? 1.0f : 0.0f;
            langHeat = langOpen ? 1.0f : 0.0f;
            for (k = 0; k < shotCount; k++) {
                shots[k].heat = 1.0f;
            }
            boxHeat = boxOpen ? 1.0f : 0.0f;
            reportHeat = reportOpen ? 1.0f : 0.0f;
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
            notesScroll = notesGoal;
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
        SDL_RenderPresent(renderer);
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
    if (shotsThread) {
        SDL_WaitThread(shotsThread, NULL);
    }
    SDL_SetAtomicInt(&checkStop, 1);
    if (checkThread) {
        SDL_WaitThread(checkThread, NULL);
    }
    Friends_Shutdown();
    if (tray) {
        SDL_DestroyTray(tray);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
