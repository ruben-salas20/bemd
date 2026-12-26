#define _DEFAULT_SOURCE /* O_CLOEXEC y st_mtim no son C estándar */
#include "bemd_platform.h"

#include <SDL3/SDL.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <librsvg/rsvg.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <poll.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h> /* jpeglib.h lo necesita y no lo incluye */
#include <string.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <unistd.h>
#include <webp/decode.h>

#include <jpeglib.h>
#include <jerror.h>

_Static_assert(sizeof(BpWindow) == 12 && sizeof(BpEvent) == 36, "espejo de ffi.blood");
_Static_assert(offsetof(BpEvent, x) == 16 && offsetof(BpEvent, text_len) == 24 && offsetof(BpEvent, cursor) == 28 &&
                   offsetof(BpEvent, repeat) == 32,
               "espejo de ffi.blood");
_Static_assert(BP_EV_DROP_FILE == 10 && BP_EV_GPU_RESET == 11 && BP_EV_DIALOG_OPEN == 12 && BP_EV_DIALOG_SAVE == 13 &&
                   BP_EV_FILE_CHANGED == 14 && BP_EV_DIALOG_FOLDER == 15 && BP_EV_DIR_CHANGED == 16 &&
                   BP_EV_MOUSE_RIGHT == 17 && BP_EV_THEME_CHANGED == 18,
               "constantes EV_* de ffi.blood");
_Static_assert(BP_KEY_PAGE_DOWN == 0x10c && BP_KEY_F11 == 0x10d && BP_KEY_F1 == 0x10e && BP_KEY_F2 == 0x10f,
               "constantes KEY_* de ffi.blood");
_Static_assert(sizeof(BpPara) == 28 && sizeof(BpRun) == 28, "espejo de style.blood");
_Static_assert(sizeof(BpExtent) == 12 && sizeof(BpRect) == 16, "espejo de layout.blood");
_Static_assert(sizeof(BpDraw) == 32, "espejo de scene.blood");
_Static_assert(BP_SUPER == 16 && BP_IMAGE_PAGE == 1000, "constantes SUPERSCRIPT e IMAGE_PAGE de rich.blood");
_Static_assert(BP_ELLIPSIZE == 32 && BP_ELLIPSIZE_START == 64, "constantes ELLIPSIZE y ELLIPSIZE_START de style.blood");
_Static_assert(G_BYTE_ORDER == G_LITTLE_ENDIAN, "los decodificadores dan BGRA, que solo así es el ARGB32 de Cairo");
_Static_assert((int)BP_PAGES <= (int)BP_IMAGE_PAGE, "una franja no se confunde con una imagen");

enum { DESC_CACHE = 48, IMAGE_CACHE = 32, IMAGE_MAX_SIDE = 8192 };
/* Cairo no crea imágenes más altas ni más anchas. */
enum { CAIRO_MAX_SIDE = 32767 };
/* Una imagen se guarda, como mucho, con este ancho y con los píxeles de un cuadrado de este lado. Limitar también
 * el alto dejaría ilegible una captura larga. */
static const double IMAGE_KEEP_SIDE = 1600;
/* Lo que se lee de un JPEG o un WebP, y de un SVG: el trabajo de dibujar un SVG crece con su texto. */
enum { IMAGE_MAX_FILE = 32 << 20, SVG_MAX_FILE = 4 << 20 };
/* Un SVG de 3 KB puede pedir horas de trabajo con referencias anidadas. Solo limita el dibujo, y librsvg lo mira
 * entre un elemento y el siguiente: ni leer el documento ni un filtro ya empezado se cortan. */
enum { SVG_MAX_MS = 2000 };
/* Un JPEG progresivo de pocos bytes puede pedir miles de pasadas sobre todos sus píxeles. Uno normal lleva unas 10. */
enum { JPEG_MAX_SCANS = 100 };
/* Donde cabe un SVG que no dice cuánto mide. */
static const double SVG_DEFAULT_W = 720, SVG_DEFAULT_H = 400;
/* Lo que ocupan entre todas las imágenes decodificadas, salvo que las de un solo fotograma pidan más. */
static const size_t IMAGE_MAX_BYTES = 256u << 20;
/* Mesa tarda hasta siete veces más con una subida de entre 0.5 y 1 MB que con la misma a trozos. */
static const uint32_t UPLOAD_BYTES = 256u << 10;

typedef struct {
    uint32_t font, style;
    float size;
    PangoFontDescription *desc;
    int ascent, descent; /* unidades de Pango; 0 hasta que se midan */
} Desc;

typedef struct {
    PangoLayout *layout;
    const PangoFontDescription *desc;
    int line;     /* alto de línea en píxeles */
    int baseline; /* de lo alto de la línea a la base de las letras */
    int ascent, descent;
    uint32_t color;
    uint8_t *input; /* lo que está compuesto: párrafo, tramos y texto, seguidos */
    size_t input_len, input_cap;
    BpExtent extent;
} Slot;

typedef struct {
    int32_t id;
    char *path;
    struct stat file; /* para saber si el archivo cambió */
    cairo_surface_t *pixels; /* NULL si no se pudo leer */
    const char *why;         /* entonces, el motivo; siempre un texto estático */
    int w, h;                /* los del archivo; `pixels` puede estar reducida */
    SDL_Texture *texture; /* al tamaño con que se dibujó por última vez; NULL si falta */
    int tw, th;
    uint64_t used;
} Image;

static struct {
    uint32_t flags;
    float forced_scale;
    int logical_w, logical_h;
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *target;
    SDL_Texture *pages[BP_PAGES];
    uint32_t page_w, page_h;
    PangoContext *pango;
    Slot slots[BP_SLOTS];
    Desc descs[DESC_CACHE];
    int ndescs;
    cairo_surface_t *scratch; /* vista de pixels, ajustada al ancho pedido */
    cairo_t *cr;
    uint8_t *pixels;
    size_t pixels_cap;
    uint32_t scratch_w, scratch_h;
    bool painted; /* la imagen de trabajo tiene lo último que se pidió pintar */
    GString *event_text;
    BpEvent wheel; /* sale justo después del BP_EV_MOUSE_MOVE que da su posición */
    bool wheel_waiting;
    bool follow_pointer;
    char *opened_url; /* la última pedida con BP_OFFSCREEN; NULL si ninguna */
    char error[256];
} g;

/* Fuera de `g`: se puede cargar una imagen sin ventana. Las primeras `count` están ocupadas. */
static struct {
    Image *items;
    int count, cap;
    int32_t next_id;
    uint64_t clock;
    uint64_t frame; /* `clock` al empezar el último bp_draw: lo usado después no se descarta */
} images;

/* Fuera de `g`: también los usan el hilo que vigila y el de los diálogos. */
static Uint32 app_event; /* tipo de SDL para los eventos propios; user.code es el BP_EV_* */
static SDL_AtomicInt file_change_queued, dir_change_queued, theme_change_queued;

/* Un solo hilo atiende al archivo, a la carpeta y al tema. Mientras corre, todo lo demás es suyo: quien quiera
 * cambiarlo lo para antes con stop_watching. Son varios inotify porque uno solo mezclaría las máscaras de una misma
 * carpeta. */
static struct {
    SDL_Thread *thread;
    int stop;
    int file;        /* -1 si no se vigila ningún archivo */
    char *file_name; /* dentro de su carpeta */
    int dir;         /* -1 si no se vigila ninguna carpeta */
    char *dir_path;
    Uint64 dir_due; /* cuándo toca avisar, en SDL_GetTicks; 0 si no hay nada pendiente */
    int theme;         /* -1 si no hay tema de Omarchy que vigilar */
    char *theme_dir;   /* la carpeta `current` de Omarchy, que contiene `theme` */
    Uint64 theme_due;  /* como dir_due */
    SDL_AtomicInt theme_seen; /* el último que se supo leer: 1 claro, 0 oscuro, -1 ninguno */
} watcher = {.stop = -1, .file = -1, .dir = -1, .theme = -1, .theme_seen = {-1}};

static const char *const FAMILIES[] = {
    "Noto Serif Display", "Noto Serif", "Adwaita Sans", "JetBrainsMono Nerd Font"};
enum { BODY_FONT = 1 };
/* Fuera de `g`: se elige antes de abrir la ventana y dura todo el proceso. NULL: la de FAMILIES. */
static char *body_family;

static int32_t fail(const char *what, const char *why) {
    SDL_snprintf(g.error, sizeof g.error, "%s: %s", what, why && *why ? why : "sin detalle");
    return -1;
}

/* Las texturas se rehacen al dibujar. */
static void drop_image_textures(void) {
    for (int i = 0; i < images.count; i++) {
        if (images.items[i].texture) SDL_DestroyTexture(images.items[i].texture);
        images.items[i].texture = NULL;
    }
}

static void drop_pages(void) {
    for (int i = 0; i < BP_PAGES; i++) {
        if (g.pages[i]) SDL_DestroyTexture(g.pages[i]);
        g.pages[i] = NULL;
    }
}

static uint32_t copy_out(const char *src, size_t n, uint8_t *out, size_t cap) {
    if (n > cap) n = cap;
    if (n) memcpy(out, src, n);
    return (uint32_t)n;
}

/* ---- proceso ---- */

int32_t bp_stdin_is_tty(void) { return isatty(STDIN_FILENO) ? 1 : 0; }

int64_t bp_read_stdin_chunk(uint8_t *buf, size_t cap) {
    ssize_t n;
    do n = read(STDIN_FILENO, buf, cap);
    while (n < 0 && errno == EINTR);
    return n < 0 ? fail("entrada estándar", strerror(errno)) : (int64_t)n;
}

/* Por aquí avisa el proceso nuevo a quien espera en bp_detach. Va fuera de `g`, que bp_open pone a cero. */
static int ready_pipe = -1;

int32_t bp_detach(void) {
    if (g.window) return fail("segundo plano", "la ventana ya está abierta");
    /* Antes de fork: si no se puede abrir, quien llamó aún está a tiempo de saberlo. */
    int null = open("/dev/null", O_RDWR | O_CLOEXEC);
    if (null < 0) return fail("/dev/null", strerror(errno));
    int fds[2];
    if (pipe(fds) < 0) {
        int why = errno;
        close(null);
        return fail("pipe", strerror(why));
    }
    /* Por encima de stderr: si quien llamó cerró alguno de los tres, la tubería ocuparía su sitio. */
    int from = fcntl(fds[0], F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
    int to = fcntl(fds[1], F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
    int why = errno;
    close(fds[0]);
    close(fds[1]);
    pid_t child = from < 0 || to < 0 ? -1 : fork();
    if (child < 0) {
        if (from >= 0 && to >= 0) why = errno;
        close(null);
        if (from >= 0) close(from);
        if (to >= 0) close(to);
        return fail("fork", strerror(why));
    }
    if (child > 0) {
        close(to);
        /* Si el hijo muere sin avisar, la tubería se cierra y la lectura da 0. */
        char ok = 0;
        ssize_t n;
        do n = read(from, &ok, 1);
        while (n < 0 && errno == EINTR);
        /* `exit` escribiría otra vez lo que quede en los búferes de stdio, que el hijo también tiene. */
        _exit(n == 1 && ok == 'O' ? 0 : 1);
    }
    close(from);
    ready_pipe = to;
    setsid();
    /* La salida y los errores siguen hasta bp_detach_ready: si la ventana no se abre, el motivo tiene que llegar. */
    dup2(null, STDIN_FILENO);
    if (null > STDERR_FILENO) close(null);
    return 0;
}

void bp_detach_ready(void) {
    if (ready_pipe < 0) return;
    /* Antes de avisar. Con una tubería heredada, quien llamó esperaría a que se cerrase la ventana. */
    int null = open("/dev/null", O_RDWR | O_CLOEXEC);
    if (null >= 0) {
        dup2(null, STDOUT_FILENO);
        dup2(null, STDERR_FILENO);
        if (null > STDERR_FILENO) close(null);
    }
    /* Si quien llamó ya no está, escribir no puede matar a este proceso. */
    void (*before)(int) = signal(SIGPIPE, SIG_IGN);
    while (write(ready_pipe, "O", 1) < 0 && errno == EINTR) {}
    signal(SIGPIPE, before);
    close(ready_pipe);
    ready_pipe = -1;
}

/* ---- ventana ---- */

static float window_scale(void) {
    if (g.forced_scale > 0) return g.forced_scale;
    float s = g.window ? SDL_GetWindowDisplayScale(g.window) : 1.0f;
    return s > 0 ? s : 1.0f;
}

static int32_t open_window(const char *title, int w, int h) {
    SDL_SetAppMetadata("bemd", "0.1.0", "bemd");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengles2");
    SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
    if (g.flags & BP_OFFSCREEN) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_Init(SDL_INIT_VIDEO)) return fail("SDL_Init", SDL_GetError());
    app_event = SDL_RegisterEvents(1);
    if (!app_event) return fail("SDL_RegisterEvents", SDL_GetError());

    SDL_WindowFlags wf = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (g.flags & BP_HIDDEN) wf |= SDL_WINDOW_HIDDEN;
    g.window = SDL_CreateWindow(title, w, h, wf);
    if (!g.window) return fail("SDL_CreateWindow", SDL_GetError());
    g.renderer = SDL_CreateRenderer(g.window, "opengles2");
    if (!g.renderer) return fail("SDL_CreateRenderer", SDL_GetError());

    if (g.flags & BP_HIDDEN) {
        SDL_SetRenderVSync(g.renderer, 0);
        g.target = SDL_CreateTexture(g.renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
                                     (int)lroundf((float)w * window_scale()), (int)lroundf((float)h * window_scale()));
        if (!g.target) return fail("SDL_CreateTexture", SDL_GetError());
    } else {
        SDL_SetRenderVSync(g.renderer, 1);
    }
    if (!SDL_StartTextInput(g.window)) return fail("SDL_StartTextInput", SDL_GetError());
    return 0;
}

int32_t bp_open(const uint8_t *title, size_t title_len, int32_t w, int32_t h, float scale, uint32_t flags) {
    bp_close();
    g.flags = flags;
    g.forced_scale = scale;
    g.logical_w = w;
    g.logical_h = h;
    g.event_text = g_string_new(NULL);

    char *t = g_strndup((const char *)title, title_len);
    int32_t rc = open_window(t, w, h);
    g_free(t);
    if (rc) return rc;

    g.pango = pango_font_map_create_context(pango_cairo_font_map_get_default());
    cairo_font_options_t *o = cairo_font_options_create();
    cairo_font_options_set_antialias(o, CAIRO_ANTIALIAS_GRAY);
    cairo_font_options_set_hint_style(o, CAIRO_HINT_STYLE_NONE);
    cairo_font_options_set_hint_metrics(o, CAIRO_HINT_METRICS_OFF);
    pango_cairo_context_set_font_options(g.pango, o);
    cairo_font_options_destroy(o);
    pango_context_set_round_glyph_positions(g.pango, FALSE);
    for (int i = 0; i < BP_SLOTS; i++) {
        g.slots[i].layout = pango_layout_new(g.pango);
        pango_layout_set_wrap(g.slots[i].layout, PANGO_WRAP_WORD_CHAR);
        pango_layout_set_auto_dir(g.slots[i].layout, FALSE);
    }
    return 0;
}

static void stop_watching(void);
static void release_file(void);
static void release_dir(void);
static void release_theme(void);

/* Los eventos propios sin leer guardan texto con g_strdup. */
static void drop_app_events(void) {
    SDL_Event e;
    while (app_event && SDL_PeepEvents(&e, 1, SDL_GETEVENT, app_event, app_event) == 1) g_free(e.user.data1);
    SDL_SetAtomicInt(&file_change_queued, 0);
    SDL_SetAtomicInt(&dir_change_queued, 0);
    SDL_SetAtomicInt(&theme_change_queued, 0);
}

void bp_close(void) {
    stop_watching();
    release_file();
    release_dir();
    release_theme();
    bp_image_clear_cache(); /* antes que el renderer, dueño de las texturas */
    if (g.window) drop_app_events();
    for (int i = 0; i < BP_SLOTS; i++) {
        if (g.slots[i].layout) g_object_unref(g.slots[i].layout);
        g_free(g.slots[i].input);
    }
    for (int i = 0; i < g.ndescs; i++) pango_font_description_free(g.descs[i].desc);
    if (g.pango) g_object_unref(g.pango);
    if (g.cr) cairo_destroy(g.cr);
    if (g.scratch) cairo_surface_destroy(g.scratch);
    SDL_aligned_free(g.pixels);
    if (g.renderer) SDL_DestroyRenderer(g.renderer); /* libera también las texturas */
    if (g.window) SDL_DestroyWindow(g.window);
    if (g.event_text) g_string_free(g.event_text, TRUE);
    g_free(g.opened_url);
    if (g.window) SDL_Quit();
    char error[sizeof g.error];
    memcpy(error, g.error, sizeof error);
    memset(&g, 0, sizeof g);
    memcpy(g.error, error, sizeof error);
}

uint32_t bp_error(uint8_t *out, size_t cap) { return copy_out(g.error, strlen(g.error), out, cap); }

uint32_t bp_driver(uint8_t *out, size_t cap) {
    char buf[96];
    const char *video = SDL_GetCurrentVideoDriver();
    const char *render = g.renderer ? SDL_GetRendererName(g.renderer) : NULL;
    int n = SDL_snprintf(buf, sizeof buf, "%s/%s", video ? video : "-", render ? render : "-");
    return copy_out(buf, (size_t)n, out, cap);
}

void bp_window(BpWindow *out) {
    int w = (int)lroundf((float)g.logical_w * window_scale()), h = (int)lroundf((float)g.logical_h * window_scale());
    if (g.window && !(g.flags & BP_HIDDEN)) SDL_GetWindowSizeInPixels(g.window, &w, &h);
    *out = (BpWindow){(uint32_t)w, (uint32_t)h, window_scale()};
}

void bp_set_title(const uint8_t *title, size_t len) {
    if (!g.window) return;
    char *t = g_strndup((const char *)title, len);
    SDL_SetWindowTitle(g.window, t);
    g_free(t);
}

/* ---- eventos ---- */

static const struct {
    SDL_Keycode sdl;
    uint32_t key;
} KEYS[] = {
    {SDLK_BACKSPACE, BP_KEY_BACKSPACE}, {SDLK_DELETE, BP_KEY_DELETE},   {SDLK_RETURN, BP_KEY_ENTER},
    {SDLK_KP_ENTER, BP_KEY_ENTER},      {SDLK_TAB, BP_KEY_TAB},         {SDLK_ESCAPE, BP_KEY_ESCAPE},
    {SDLK_LEFT, BP_KEY_LEFT},           {SDLK_RIGHT, BP_KEY_RIGHT},     {SDLK_UP, BP_KEY_UP},
    {SDLK_DOWN, BP_KEY_DOWN},           {SDLK_HOME, BP_KEY_HOME},       {SDLK_END, BP_KEY_END},
    {SDLK_PAGEUP, BP_KEY_PAGE_UP},      {SDLK_PAGEDOWN, BP_KEY_PAGE_DOWN}, {SDLK_F11, BP_KEY_F11},
    {SDLK_F1, BP_KEY_F1},                {SDLK_F2, BP_KEY_F2},
};

static uint32_t key_from_sdl(SDL_Keycode k) {
    /* Las del teclado numérico tienen código propio, también con Bloq Num apagado. */
    switch (k) {
    case SDLK_KP_PLUS: return '+';
    case SDLK_KP_MINUS: return '-';
    case SDLK_KP_0: return '0';
    default: break;
    }
    for (size_t i = 0; i < SDL_arraysize(KEYS); i++)
        if (KEYS[i].sdl == k) return KEYS[i].key;
    return k >= 0x20 && k < 0x7f ? k : 0;
}

static SDL_Keycode key_to_sdl(uint32_t key) {
    for (size_t i = 0; i < SDL_arraysize(KEYS); i++)
        if (KEYS[i].key == key) return KEYS[i].sdl;
    return key;
}

static uint32_t mods_from_sdl(SDL_Keymod m) {
    /* AltGr escribe símbolos en latam: no cuenta como Alt. */
    return (m & SDL_KMOD_SHIFT ? BP_SHIFT : 0) | (m & SDL_KMOD_CTRL ? BP_CTRL : 0) |
           (m & SDL_KMOD_LALT ? BP_ALT : 0);
}

static void set_text(BpEvent *out, const char *s) {
    g_string_assign(g.event_text, s ? s : "");
    out->text_len = (uint32_t)g.event_text->len;
}

/* `text` pasa a ser del evento. Se puede llamar desde cualquier hilo: despierta a SDL_WaitEvent. */
static bool push_app_event(uint32_t kind, char *text, bool failed) {
    SDL_Event e = {0};
    e.type = app_event;
    e.user.code = (Sint32)kind;
    e.user.data1 = text;
    e.user.data2 = failed ? &app_event : NULL;
    bool ok = SDL_PushEvent(&e);
    if (!ok) g_free(text);
    return ok;
}

static void push_changed(uint32_t kind, SDL_AtomicInt *queued) {
    /* Con uno en la cola basta: quien lo lea mirará el disco tal como esté entonces. */
    if (SDL_SetAtomicInt(queued, 1)) return;
    if (!push_app_event(kind, NULL, false)) SDL_SetAtomicInt(queued, 0);
}

static void push_file_changed(void) { push_changed(BP_EV_FILE_CHANGED, &file_change_queued); }
static void push_dir_changed(void) { push_changed(BP_EV_DIR_CHANGED, &dir_change_queued); }
static void push_theme_changed(void) { push_changed(BP_EV_THEME_CHANGED, &theme_change_queued); }

static void translate_app_event(const SDL_UserEvent *e, BpEvent *out) {
    out->kind = (uint32_t)e->code;
    if (out->kind == BP_EV_FILE_CHANGED) SDL_SetAtomicInt(&file_change_queued, 0);
    if (out->kind == BP_EV_DIR_CHANGED) SDL_SetAtomicInt(&dir_change_queued, 0);
    if (out->kind == BP_EV_THEME_CHANGED) SDL_SetAtomicInt(&theme_change_queued, 0);
    if (e->data2) {
        out->key = 1;
        fail("diálogo de archivos", e->data1);
    }
    set_text(out, e->data2 ? NULL : e->data1);
    g_free(e->data1);
}

/* La última tecla pulsada llegó por mantenerla. SDL no lo dice en el texto que escribe, que va justo detrás. */
static bool key_held;

static bool translate(const SDL_Event *e, BpEvent *out) {
    float d = g.window ? SDL_GetWindowPixelDensity(g.window) : 1.0f;
    if (d <= 0) d = 1.0f;
    *out = (BpEvent){.cursor = -1};
    if (app_event && e->type == app_event) {
        translate_app_event(&e->user, out);
        return true;
    }
    switch (e->type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: out->kind = BP_EV_QUIT; return true;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
    case SDL_EVENT_WINDOW_EXPOSED: out->kind = BP_EV_WINDOW; return true;
    case SDL_EVENT_KEY_UP: key_held = false; return false;
    case SDL_EVENT_KEY_DOWN:
        key_held = e->key.repeat;
        out->key = key_from_sdl(e->key.key);
        out->mods = mods_from_sdl(e->key.mod);
        out->repeat = e->key.repeat;
        /* Lo que escribe llega por TEXT_INPUT; aquí solo teclas de control y atajos. El espacio llega por los dos
         * lados: TEXT_INPUT no dice si iba con Shift. */
        if (!out->key || (out->key < 0x100 && out->key != ' ' && !(out->mods & (BP_CTRL | BP_ALT)))) return false;
        out->kind = BP_EV_KEY;
        return true;
    case SDL_EVENT_TEXT_INPUT:
        out->kind = BP_EV_TEXT;
        out->repeat = key_held;
        set_text(out, e->text.text);
        return true;
    case SDL_EVENT_TEXT_EDITING:
        out->kind = BP_EV_PREEDIT;
        out->cursor = e->edit.start;
        set_text(out, e->edit.text);
        return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e->button.button == SDL_BUTTON_RIGHT && e->button.down) out->kind = BP_EV_MOUSE_RIGHT;
        else if (e->button.button == SDL_BUTTON_LEFT) out->kind = e->button.down ? BP_EV_MOUSE_DOWN : BP_EV_MOUSE_UP;
        else return false;
        out->clicks = e->button.clicks;
        out->mods = mods_from_sdl(SDL_GetModState());
        out->x = e->button.x * d;
        out->y = e->button.y * d;
        return true;
    case SDL_EVENT_MOUSE_MOTION:
        if (!(e->motion.state & SDL_BUTTON_LMASK) && !g.follow_pointer) return false;
        out->kind = BP_EV_MOUSE_MOVE;
        out->x = e->motion.x * d;
        out->y = e->motion.y * d;
        return true;
    case SDL_EVENT_MOUSE_WHEEL:
        /* En la rueda, x e y son el desplazamiento, y los movimientos sin botón se suelen descartar arriba
           para no despertar a la aplicación. Sin este movimiento previo no se sabría sobre qué panel gira. */
        g.wheel = (BpEvent){.kind = BP_EV_WHEEL, .mods = mods_from_sdl(SDL_GetModState()),
                            .x = e->wheel.x, .y = e->wheel.y, .cursor = -1};
        g.wheel_waiting = true;
        out->kind = BP_EV_MOUSE_MOVE;
        out->x = e->wheel.mouse_x * d;
        out->y = e->wheel.mouse_y * d;
        return true;
    case SDL_EVENT_DROP_FILE: out->kind = BP_EV_DROP_FILE; set_text(out, e->drop.data); return true;
    case SDL_EVENT_SYSTEM_THEME_CHANGED: out->kind = BP_EV_THEME_CHANGED; return true;
    case SDL_EVENT_RENDER_TARGETS_RESET:
    case SDL_EVENT_RENDER_DEVICE_RESET:
        drop_image_textures();
        drop_pages();
        out->kind = BP_EV_GPU_RESET;
        return true;
    default: return false;
    }
}

int32_t bp_next_event(BpEvent *out, int32_t timeout_ms) {
    if (g.wheel_waiting) {
        g.wheel_waiting = false;
        *out = g.wheel;
        return 1;
    }
    SDL_Event e;
    Uint64 deadline = timeout_ms > 0 ? SDL_GetTicks() + (Uint64)timeout_ms : 0;
    for (;;) {
        bool got;
        if (timeout_ms < 0) {
            got = SDL_WaitEvent(&e);
        } else if (timeout_ms == 0) {
            got = SDL_PollEvent(&e);
        } else {
            Uint64 now = SDL_GetTicks();
            got = now < deadline ? SDL_WaitEventTimeout(&e, (Sint32)(deadline - now)) : SDL_PollEvent(&e);
        }
        if (!got) {
            *out = (BpEvent){.cursor = -1};
            return 0;
        }
        if (translate(&e, out)) return 1;
    }
}

void bp_follow_pointer(uint32_t on) { g.follow_pointer = on != 0; }

uint32_t bp_event_text(uint8_t *out, size_t cap) {
    return copy_out(g.event_text->str, g.event_text->len, out, cap);
}

void bp_text_area(float x, float y, float h) {
    if (!g.window) return;
    float d = SDL_GetWindowPixelDensity(g.window);
    if (d <= 0) d = 1.0f;
    SDL_Rect r = {(int)(x / d), (int)(y / d), 1, (int)(h / d)};
    SDL_SetTextInputArea(g.window, &r, 0);
}

void bp_inject(uint32_t kind, uint32_t key, uint32_t mods, const uint8_t *text, size_t len) {
    /* SDL no copia el texto: debe vivir hasta que se lea el evento. */
    static char ring[16][4096]; /* cabe una ruta */
    static unsigned at;
    char *t = ring[at++ % SDL_arraysize(ring)];
    if (len >= sizeof ring[0]) len = sizeof ring[0] - 1;
    if (len) memcpy(t, text, len);
    t[len] = 0;

    SDL_Event e = {0};
    SDL_WindowID id = SDL_GetWindowID(g.window);
    if (kind == BP_EV_TEXT) {
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.windowID = id;
        e.text.text = t;
    } else if (kind == BP_EV_PREEDIT) {
        e.type = SDL_EVENT_TEXT_EDITING;
        e.edit.windowID = id;
        e.edit.text = t;
        e.edit.start = (Sint32)g_utf8_strlen(t, -1);
    } else if (kind == BP_EV_KEY) {
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = id;
        e.key.down = true;
        e.key.repeat = mods & BP_REPEAT;
        e.key.key = key_to_sdl(key);
        e.key.mod = (mods & BP_SHIFT ? SDL_KMOD_LSHIFT : 0) | (mods & BP_CTRL ? SDL_KMOD_LCTRL : 0) |
                    (mods & BP_ALT ? SDL_KMOD_LALT : 0);
    } else if (kind == BP_EV_MOUSE_RIGHT) {
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.windowID = id;
        e.button.button = SDL_BUTTON_RIGHT;
        e.button.down = true;
        e.button.clicks = 1;
        e.button.x = (float)(key & 0xffff);
        e.button.y = (float)(key >> 16);
    } else if (kind == BP_EV_MOUSE_MOVE) {
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.windowID = id;
        e.motion.x = (float)(key & 0xffff);
        e.motion.y = (float)(key >> 16);
    } else if (kind == BP_EV_DROP_FILE) {
        e.type = SDL_EVENT_DROP_FILE;
        e.drop.windowID = id;
        e.drop.data = t;
    } else if (kind == BP_EV_DIALOG_OPEN || kind == BP_EV_DIALOG_SAVE || kind == BP_EV_DIALOG_FOLDER) {
        push_app_event(kind, g_strdup(t), key == 1);
        return;
    } else if (kind == BP_EV_FILE_CHANGED) {
        push_file_changed();
        return;
    } else if (kind == BP_EV_DIR_CHANGED) {
        push_dir_changed();
        return;
    } else if (kind == BP_EV_THEME_CHANGED) {
        push_theme_changed();
        return;
    } else {
        return;
    }
    SDL_PushEvent(&e);
}

/* ---- portapapeles, enlaces y diálogos ---- */

uint32_t bp_clipboard_get(uint8_t *out, size_t cap) {
    char *text = SDL_GetClipboardText();
    if (!text) return 0;
    size_t n = strlen(text);
    if (n > UINT32_MAX) n = 0;
    copy_out(text, n, out, cap);
    SDL_free(text);
    return (uint32_t)n;
}

int32_t bp_clipboard_set(const uint8_t *text, size_t len) {
    if (len && memchr(text, 0, len)) return fail("portapapeles", "el texto contiene un byte nulo");
    char *t = g_strndup((const char *)text, len);
    bool ok = SDL_SetClipboardText(t);
    g_free(t);
    return ok ? 0 : fail("SDL_SetClipboardText", SDL_GetError());
}

int32_t bp_open_url(const uint8_t *url, size_t len) {
    const char *what = "enlace";
    if (!len) return fail(what, "la dirección está vacía");
    if (memchr(url, 0, len)) return fail(what, "la dirección contiene un byte nulo");
    if (!g_utf8_validate((const char *)url, (gssize)len, NULL)) return fail(what, "la dirección no es UTF-8 válido");
    char *u = g_strndup((const char *)url, len);
    if (g.flags & BP_OFFSCREEN) {
        g_free(g.opened_url);
        g.opened_url = u;
        return 0;
    }
    bool ok = SDL_OpenURL(u);
    g_free(u);
    return ok ? 0 : fail("SDL_OpenURL", SDL_GetError());
}

uint32_t bp_last_opened_url(uint8_t *out, size_t cap) {
    if (!g.opened_url) return 0;
    size_t n = strlen(g.opened_url);
    copy_out(g.opened_url, n, out, cap);
    return (uint32_t)n;
}

/* Deben seguir vivos hasta que responda el diálogo. */
static const SDL_DialogFileFilter FILTERS[] = {{"Markdown", "md;markdown"}, {"Todos los archivos", "*"}};

/* SDL puede llamarla desde otro hilo: aquí no se toca `g`. */
static void SDLCALL dialog_done(void *kind, const char *const *files, int filter) {
    (void)filter;
    const char *text = !files ? SDL_GetError() : files[0] ? files[0] : "";
    push_app_event((uint32_t)(uintptr_t)kind, g_strdup(text), !files);
}

/* Para SDL, solo lo que acaba en / es una carpeta. NULL si no se pide ninguna. */
static char *dialog_folder_path(const uint8_t *dir, size_t len) {
    if (!len) return NULL;
    return g_strdup_printf("%.*s%s", (int)len, (const char *)dir, dir[len - 1] == '/' ? "" : "/");
}

void bp_dialog_open(const uint8_t *default_dir, size_t len) {
    void *kind = (void *)(uintptr_t)BP_EV_DIALOG_OPEN;
    const char *none[] = {NULL};
    if (g.flags & BP_OFFSCREEN) return dialog_done(kind, none, -1);
    char *dir = dialog_folder_path(default_dir, len);
    SDL_ShowOpenFileDialog(dialog_done, kind, g.window, FILTERS, SDL_arraysize(FILTERS), dir, false);
    g_free(dir);
}

void bp_dialog_save(const uint8_t *default_path, size_t len) {
    void *kind = (void *)(uintptr_t)BP_EV_DIALOG_SAVE;
    const char *none[] = {NULL};
    if (g.flags & BP_OFFSCREEN) return dialog_done(kind, none, -1);
    char *path = len ? g_strndup((const char *)default_path, len) : NULL;
    SDL_ShowSaveFileDialog(dialog_done, kind, g.window, FILTERS, SDL_arraysize(FILTERS), path);
    g_free(path);
}

void bp_dialog_folder(const uint8_t *default_dir, size_t len) {
    void *kind = (void *)(uintptr_t)BP_EV_DIALOG_FOLDER;
    const char *none[] = {NULL};
    if (g.flags & BP_OFFSCREEN) return dialog_done(kind, none, -1);
    char *dir = dialog_folder_path(default_dir, len);
    SDL_ShowOpenFolderDialog(dialog_done, kind, g.window, dir, false);
    g_free(dir);
}

/* ---- vigilancia del archivo, de la carpeta y del tema ---- */

/* Sin IN_MODIFY ni IN_CREATE: avisarían con el archivo a medio escribir. */
enum {
    WATCH_FOLDER = IN_DELETE_SELF | IN_MOVE_SELF,
    WATCH_MASK = IN_CLOSE_WRITE | IN_MOVED_TO | IN_MOVED_FROM | IN_DELETE | WATCH_FOLDER | IN_ONLYDIR,
    DIR_MASK = IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | WATCH_FOLDER | IN_ONLYDIR,
    THEME_MASK = IN_CREATE | IN_MOVED_TO | IN_MODIFY | IN_ATTRIB | IN_DELETE | IN_ONLYDIR,
};
enum { DIR_SUBFOLDERS = 64, DIR_SETTLE_MS = 60, THEME_SETTLE_MS = 60 };

/* Llama a `see` con cada suceso pendiente. Verdadero si alguno cuenta. */
static bool drain_inotify(int fd, bool (*see)(const struct inotify_event *)) {
    _Alignas(struct inotify_event) char buf[4096];
    bool hit = false;
    for (;;) {
        ssize_t n = read(fd, buf, sizeof buf);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return hit;
        for (char *p = buf; p < buf + n;) {
            const struct inotify_event *e = (const struct inotify_event *)p;
            if (see(e)) hit = true;
            p += sizeof *e + e->len;
        }
    }
}

/* Con la cola desbordada no se sabe qué se perdió: mejor mirar de más. */
static bool touches_file(const struct inotify_event *e) {
    return e->mask & (IN_Q_OVERFLOW | WATCH_FOLDER) || (e->len && !strcmp(e->name, watcher.file_name));
}

/* La misma lista que NOISE_DIRS en folder.blood. */
static bool is_noise(const char *name) {
    static const char *const NOISE[] = {".git",   ".blood", "node_modules", "target",  ".cache",   ".venv", "__pycache__",
                                        ".Trash", ".npm",   ".cargo",       ".rustup", ".mozilla", ".steam", ".wine",
                                        ".var"};
    for (size_t i = 0; i < SDL_arraysize(NOISE); i++)
        if (!strcmp(name, NOISE[i])) return true;
    return false;
}

/* Los archivos ocultos no salen en el explorador: temporales al guardar, historiales... */
static bool touches_dir(const struct inotify_event *e) {
    if (e->mask & (IN_Q_OVERFLOW | WATCH_FOLDER)) return true;
    return e->len && !is_noise(e->name) && (e->name[0] != '.' || e->mask & IN_ISDIR);
}

/* Vigila `root` y sus carpetas, por niveles. Falso, con errno, si no puede con `root`. Lo que no se pueda vigilar
 * de lo demás se omite: también si se agotan las vigilancias que Linux concede a cada persona. Lo oculto tiene
 * su propio cupo, como en el explorador. */
static bool watch_tree(int fd, const char *root) {
    char *paths[1 + 2 * DIR_SUBFOLDERS];
    int wds[1 + 2 * DIR_SUBFOLDERS];
    bool hidden[1 + 2 * DIR_SUBFOLDERS];
    int count = 1, used[2] = {0, 0};
    bool full = false;
    wds[0] = inotify_add_watch(fd, root, DIR_MASK);
    if (wds[0] < 0) return false;
    paths[0] = g_strdup(root);
    hidden[0] = false;
    for (int i = 0; i < count; i++) {
        /* Ya está vigilada: lo que aparezca después de leerla llega como suceso. */
        DIR *d = full ? NULL : opendir(paths[i]);
        struct dirent *e;
        while (d && !full && (e = readdir(d))) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || is_noise(e->d_name)) continue;
            if (e->d_type != DT_DIR && e->d_type != DT_LNK && e->d_type != DT_UNKNOWN) continue;
            bool under = hidden[i] || e->d_name[0] == '.';
            if (used[under] >= DIR_SUBFOLDERS) continue;
            char *path = g_build_filename(paths[i], e->d_name, NULL);
            int wd = inotify_add_watch(fd, path, DIR_MASK); /* IN_ONLYDIR descarta lo que no es carpeta */
            full = wd < 0 && errno == ENOSPC;
            /* Una carpeta repetida da el mismo número: así no se siguen los enlaces en círculo. */
            for (int j = 0; j < count && wd >= 0; j++)
                if (wds[j] == wd) wd = -1;
            if (wd < 0) {
                g_free(path);
                continue;
            }
            used[under]++;
            hidden[count] = under;
            paths[count] = path;
            wds[count++] = wd;
        }
        if (d) closedir(d);
        g_free(paths[i]);
    }
    return true;
}

/* Empieza de cero, para soltar también las carpetas que se fueron a otro sitio. Si la raíz ya no está, sigue con
 * lo que hubiera. */
static void rescan_dir(void) {
    int fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (fd < 0) return;
    if (watch_tree(fd, watcher.dir_path)) {
        int old = watcher.dir;
        watcher.dir = fd;
        fd = old;
    }
    close(fd);
}

/* Avisa si ya toca. Devuelve cuánto puede dormir el hilo: -1, sin límite. */
static int settle_dir(void) {
    if (!watcher.dir_due) return -1;
    Uint64 now = SDL_GetTicks();
    if (now < watcher.dir_due) return (int)(watcher.dir_due - now);
    watcher.dir_due = 0;
    /* Siempre: un enlace a una carpeta no lleva IN_ISDIR, y al borrarlo ya no se sabe qué era. Y antes de avisar:
     * lo que pase desde aquí dará otro aviso, y lo anterior lo verá quien lea este. */
    rescan_dir();
    push_dir_changed();
    return -1;
}

/* `clave = "valor"` en una línea de colors.toml. */
static bool toml_text(const char *line, const char *key, char *out, size_t cap) {
    size_t n = strlen(key);
    line += strspn(line, " \t");
    if (strncmp(line, key, n)) return false;
    line += n;
    line += strspn(line, " \t");
    if (*line++ != '=') return false;
    line += strspn(line, " \t");
    const char *end = *line == '"' || *line == '\'' ? strchr(line + 1, *line) : NULL;
    if (!end || (size_t)(end - line) > cap) return false;
    memcpy(out, line + 1, (size_t)(end - line - 1));
    out[end - line - 1] = 0;
    return true;
}

/* 1 si es un color claro. Lo que no sea #RRGGBB cuenta como oscuro. */
static int is_light_color(const char *s) {
    int v[6];
    if (s[0] != '#') return 0;
    for (int i = 0; i < 6; i++)
        if ((v[i] = g_ascii_xdigit_value(s[i + 1])) < 0) return 0;
    return 0.299 * (v[0] * 16 + v[1]) + 0.587 * (v[2] * 16 + v[3]) + 0.114 * (v[4] * 16 + v[5]) > 128;
}

/* 1 claro, 0 oscuro, -1 si no hay tema. En el mismo orden que omarchy-theme-color: lo que declara el tema, el
 * archivo light.mode de los antiguos y, por último, lo claro que sea su fondo. */
static int read_theme(const char *current) {
    char *dir = g_build_filename(current, "theme", NULL);
    char *colors = g_build_filename(dir, "colors.toml", NULL);
    char *mark = g_build_filename(dir, "light.mode", NULL);
    char mode[16] = "", type[16] = "", background[16] = "", line[512];
    int light = -1;
    if (g_file_test(dir, G_FILE_TEST_IS_DIR)) {
        FILE *f = g_file_test(colors, G_FILE_TEST_IS_REGULAR) ? fopen(colors, "re") : NULL;
        while (f && fgets(line, sizeof line, f)) {
            if (toml_text(line, "mode", mode, sizeof mode) || toml_text(line, "theme_type", type, sizeof type)) continue;
            toml_text(line, "background", background, sizeof background);
        }
        if (f) fclose(f);
        const char *said = *mode ? mode : type;
        light = !strcmp(said, "light")                   ? 1
                : !strcmp(said, "dark")                  ? 0
                : g_file_test(mark, G_FILE_TEST_EXISTS) ? 1
                                                         : is_light_color(background);
    }
    g_free(mark);
    g_free(colors);
    g_free(dir);
    return light;
}

static bool touches_theme(const struct inotify_event *e) { return !(e->mask & IN_IGNORED); }

/* Como settle_dir. Omarchy borra el tema antes de poner el nuevo: si justo ahora no hay, el cambio aún no ha
 * terminado, y lo que falta dará otro suceso. */
static int settle_theme(void) {
    if (!watcher.theme_due) return -1;
    Uint64 now = SDL_GetTicks();
    if (now < watcher.theme_due) return (int)(watcher.theme_due - now);
    watcher.theme_due = 0;
    int light = read_theme(watcher.theme_dir);
    if (light >= 0 && SDL_SetAtomicInt(&watcher.theme_seen, light) != light) push_theme_changed();
    return -1;
}

static int sooner(int a, int b) { return a < 0 ? b : b < 0 ? a : SDL_min(a, b); }

static int SDLCALL watch_loop(void *unused) {
    (void)unused;
    const short broken = POLLERR | POLLHUP | POLLNVAL;
    bool file_ok = true, dir_ok = true, theme_ok = true;
    for (;;) {
        int wait = sooner(settle_dir(), settle_theme());
        /* poll no mira los descriptores negativos. */
        struct pollfd fds[] = {{.fd = watcher.stop, .events = POLLIN},
                               {.fd = file_ok ? watcher.file : -1, .events = POLLIN},
                               {.fd = dir_ok ? watcher.dir : -1, .events = POLLIN},
                               {.fd = theme_ok ? watcher.theme : -1, .events = POLLIN}};
        if (poll(fds, SDL_arraysize(fds), wait) < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (fds[0].revents) return 0;
        if (fds[1].revents && drain_inotify(watcher.file, touches_file)) push_file_changed();
        if (fds[2].revents && drain_inotify(watcher.dir, touches_dir) && !watcher.dir_due)
            watcher.dir_due = SDL_GetTicks() + DIR_SETTLE_MS;
        if (fds[3].revents && drain_inotify(watcher.theme, touches_theme) && !watcher.theme_due)
            watcher.theme_due = SDL_GetTicks() + THEME_SETTLE_MS;
        if (fds[1].revents & broken) file_ok = false;
        if (fds[2].revents & broken) dir_ok = false;
        if (fds[3].revents & broken) theme_ok = false;
    }
}

static void stop_watching(void) {
    if (!watcher.thread) return;
    uint64_t one = 1;
    while (write(watcher.stop, &one, sizeof one) < 0 && errno == EINTR) {}
    SDL_WaitThread(watcher.thread, NULL);
    close(watcher.stop);
    watcher.thread = NULL;
    watcher.stop = -1;
}

/* Arranca el hilo si queda algo que vigilar. Lo que ocurrió con el hilo parado sigue en inotify. */
static int32_t start_watching(void) {
    if (watcher.file < 0 && watcher.dir < 0 && watcher.theme < 0) return 0;
    watcher.stop = eventfd(0, EFD_CLOEXEC);
    if (watcher.stop < 0) return fail("eventfd", g_strerror(errno));
    watcher.thread = SDL_CreateThread(watch_loop, "bemd-inotify", NULL);
    if (watcher.thread) return 0;
    close(watcher.stop);
    watcher.stop = -1;
    return fail("SDL_CreateThread", SDL_GetError());
}

/* Todas piden el hilo parado. */
static void release_file(void) {
    if (watcher.file >= 0) close(watcher.file);
    g_free(watcher.file_name);
    watcher.file = -1;
    watcher.file_name = NULL;
}

static void release_dir(void) {
    if (watcher.dir >= 0) close(watcher.dir);
    g_free(watcher.dir_path);
    watcher.dir = -1;
    watcher.dir_path = NULL;
    watcher.dir_due = 0;
}

static void release_theme(void) {
    if (watcher.theme >= 0) close(watcher.theme);
    g_free(watcher.theme_dir);
    watcher.theme = -1;
    watcher.theme_dir = NULL;
    watcher.theme_due = 0;
    SDL_SetAtomicInt(&watcher.theme_seen, -1);
}

void bp_unwatch_file(void) {
    if (watcher.file < 0) return;
    stop_watching();
    release_file();
    start_watching();
}

void bp_unwatch_dir(void) {
    if (watcher.dir < 0) return;
    stop_watching();
    release_dir();
    start_watching();
}

static int32_t open_file_watch(const uint8_t *path, size_t len) {
    watcher.file = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (watcher.file < 0) return fail("inotify", g_strerror(errno));
    char *file = g_strndup((const char *)path, len);
    char *dir = g_path_get_dirname(file);
    watcher.file_name = g_path_get_basename(file);
    int wd = inotify_add_watch(watcher.file, dir, WATCH_MASK);
    int why = errno;
    g_free(dir);
    g_free(file);
    return wd < 0 ? fail("inotify", g_strerror(why)) : 0;
}

static int32_t open_dir_watch(const uint8_t *path, size_t len) {
    watcher.dir = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (watcher.dir < 0) return fail("inotify", g_strerror(errno));
    watcher.dir_path = g_strndup((const char *)path, len);
    return watch_tree(watcher.dir, watcher.dir_path) ? 0 : fail("inotify", g_strerror(errno));
}

/* Si algo falla, lo otro sigue vigilado. */
int32_t bp_watch_file(const uint8_t *path, size_t len) {
    stop_watching();
    release_file();
    int32_t rc = !g.window                      ? fail("bp_watch_file", "no hay ventana abierta")
                 : !len || path[len - 1] == '/' ? fail("bp_watch_file", "la ruta no nombra un archivo")
                                                : open_file_watch(path, len);
    if (rc) release_file();
    int32_t started = start_watching();
    return rc ? rc : started;
}

int32_t bp_watch_dir(const uint8_t *path, size_t len) {
    stop_watching();
    release_dir();
    int32_t rc = !g.window                      ? fail("bp_watch_dir", "no hay ventana abierta")
                 : !len || memchr(path, 0, len) ? fail("bp_watch_dir", "la ruta no nombra una carpeta")
                                                : open_dir_watch(path, len);
    if (rc) release_dir();
    int32_t started = start_watching();
    return rc ? rc : started;
}

/* Omarchy guarda hoy el tema en uso en .local/state; antes lo hacía en .config. */
static char *find_theme_dir(const char *home) {
    static const char *const PLACES[] = {".local/state/omarchy/current", ".config/omarchy/current"};
    for (size_t i = 0; i < SDL_arraysize(PLACES); i++) {
        char *dir = g_build_filename(home, PLACES[i], NULL);
        if (read_theme(dir) >= 0) return dir;
        g_free(dir);
    }
    return NULL;
}

static int32_t open_theme_watch(const uint8_t *home, size_t len) {
    char *root = g_strndup((const char *)home, len);
    watcher.theme_dir = find_theme_dir(root);
    g_free(root);
    if (!watcher.theme_dir) return 0;
    watcher.theme = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (watcher.theme < 0) return fail("inotify", g_strerror(errno));
    int wd = inotify_add_watch(watcher.theme, watcher.theme_dir, THEME_MASK);
    int32_t rc = wd < 0 ? fail("inotify", g_strerror(errno)) : 0;
    /* Después de empezar a vigilar: un cambio entre medias da un suceso, y no se pierde. */
    SDL_SetAtomicInt(&watcher.theme_seen, read_theme(watcher.theme_dir));
    return rc;
}

int32_t bp_watch_theme(const uint8_t *home, size_t len) {
    stop_watching();
    release_theme();
    int32_t rc = !g.window ? fail("bp_watch_theme", "no hay ventana abierta") : len ? open_theme_watch(home, len) : 0;
    /* Sin vigilancia, al menos se sabe el tema de ahora: theme_dir se queda. */
    if (rc && watcher.theme >= 0) {
        close(watcher.theme);
        watcher.theme = -1;
    }
    int32_t started = start_watching();
    return rc ? rc : started;
}

int32_t bp_system_theme(void) {
    if (watcher.theme_dir) {
        int light = read_theme(watcher.theme_dir);
        /* A mitad de un cambio de tema no hay ninguno: vale el de antes. */
        if (light < 0) light = SDL_GetAtomicInt(&watcher.theme_seen);
        if (light >= 0) return light;
    }
    return SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT;
}

/* ---- composición ---- */

static void drop_descs(void) {
    for (int i = 0; i < BP_SLOTS; i++) g.slots[i].desc = NULL;
    for (int i = 0; i < g.ndescs; i++) pango_font_description_free(g.descs[i].desc);
    g.ndescs = 0;
}

void bp_set_body_font(const uint8_t *name, size_t len) {
    drop_descs(); /* apuntan al nombre anterior */
    for (int i = 0; i < BP_SLOTS; i++) g.slots[i].input_len = 0;
    g_free(body_family);
    body_family = len ? g_strndup((const char *)name, len) : NULL;
}

static Desc *find_desc(uint32_t font, uint32_t flags, float size) {
    uint32_t style = flags & (BP_BOLD | BP_ITALIC);
    if (font >= SDL_arraysize(FAMILIES)) font = BODY_FONT;
    for (int i = 0; i < g.ndescs; i++) {
        Desc *d = &g.descs[i];
        if (d->font == font && d->style == style && d->size == size) return d;
    }
    if (g.ndescs == DESC_CACHE) drop_descs(); /* solo pasa tras muchos cambios de tamaño */
    Desc *d = &g.descs[g.ndescs++];
    *d = (Desc){.font = font, .style = style, .size = size, .desc = pango_font_description_new()};
    pango_font_description_set_family_static(d->desc, font == BODY_FONT && body_family ? body_family : FAMILIES[font]);
    pango_font_description_set_absolute_size(d->desc, size * PANGO_SCALE);
    pango_font_description_set_weight(d->desc, style & BP_BOLD ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL);
    pango_font_description_set_style(d->desc, style & BP_ITALIC ? PANGO_STYLE_ITALIC : PANGO_STYLE_NORMAL);
    PangoFontMetrics *m = pango_context_get_metrics(g.pango, d->desc, NULL);
    d->ascent = pango_font_metrics_get_ascent(m);
    d->descent = pango_font_metrics_get_descent(m);
    pango_font_metrics_unref(m);
    return d;
}

static void add(PangoAttrList *l, PangoAttribute *a, uint32_t from, uint32_t to) {
    a->start_index = from;
    a->end_index = to;
    pango_attr_list_insert(l, a);
}

static guint16 channel(uint32_t rgba, int shift) { return (guint16)((rgba >> shift & 255) * 257); }

/* Una hoja que entra poco a poco en la ventana se pide igual en varios fotogramas seguidos. Verdadero si la
 * ranura ya la tiene; si no, apunta la nueva. */
static bool already_shaped(Slot *s, const uint8_t *text, size_t len, const BpRun *runs, size_t nruns,
                           const BpPara *para) {
    size_t styles = nruns * sizeof *runs, need = sizeof *para + styles + len;
    if (s->input_len == need && !memcmp(s->input, para, sizeof *para) &&
        (!styles || !memcmp(s->input + sizeof *para, runs, styles)) &&
        (!len || !memcmp(s->input + sizeof *para + styles, text, len)))
        return true;
    if (need > s->input_cap) {
        s->input_cap = need * 2;
        s->input = g_realloc(s->input, s->input_cap);
    }
    memcpy(s->input, para, sizeof *para);
    if (styles) memcpy(s->input + sizeof *para, runs, styles);
    if (len) memcpy(s->input + sizeof *para + styles, text, len);
    s->input_len = need;
    return false;
}

void bp_shape(uint32_t slot, const uint8_t *text, size_t len, const BpRun *runs, size_t nruns,
              const BpPara *para, BpExtent *out) {
    Slot *s = &g.slots[slot % BP_SLOTS];
    if (already_shaped(s, text, len, runs, nruns, para)) {
        *out = s->extent;
        return;
    }
    PangoLayout *l = s->layout;
    PangoAttrList *attrs = pango_attr_list_new();
    for (size_t i = 0; i < nruns; i++) {
        const BpRun *r = &runs[i];
        if (r->font != para->font || r->size != para->size || (r->flags ^ para->flags) & (BP_BOLD | BP_ITALIC))
            add(attrs, pango_attr_font_desc_new(find_desc(r->font, r->flags, r->size)->desc), r->from, r->to);
        if (r->color != para->color)
            add(attrs, pango_attr_foreground_new(channel(r->color, 24), channel(r->color, 16), channel(r->color, 8)),
                r->from, r->to);
        if (r->flags & BP_UNDERLINE) {
            add(attrs, pango_attr_underline_new(PANGO_UNDERLINE_SINGLE), r->from, r->to);
            add(attrs, pango_attr_underline_color_new(channel(r->line_color, 24), channel(r->line_color, 16),
                                                      channel(r->line_color, 8)), r->from, r->to);
        }
        if (r->flags & BP_STRIKE) add(attrs, pango_attr_strikethrough_new(TRUE), r->from, r->to);
        if (r->flags & BP_SUPER)
            add(attrs, pango_attr_rise_new((int)(para->size * 0.35f * PANGO_SCALE)), r->from, r->to);
    }
    if (para->spacing != 0)
        add(attrs, pango_attr_letter_spacing_new((int)(para->spacing * PANGO_SCALE)), 0, G_MAXUINT);

    /* Se busca al final: find_desc puede vaciar la caché mientras recorre los tramos. */
    Desc *base = find_desc(para->font, para->flags, para->size);
    if (s->desc != base->desc) {
        pango_layout_set_font_description(l, base->desc);
        s->desc = base->desc;
    }
    pango_layout_set_width(l, para->width > 0 ? (int)(para->width * PANGO_SCALE) : -1);
    /* La altura por defecto, -1, ya deja una línea por párrafo. Se quita siempre: la ranura se reutiliza. */
    PangoEllipsizeMode cut = PANGO_ELLIPSIZE_NONE;
    if (para->flags & BP_ELLIPSIZE && para->width > 0)
        cut = para->flags & BP_ELLIPSIZE_START ? PANGO_ELLIPSIZE_START : PANGO_ELLIPSIZE_END;
    pango_layout_set_ellipsize(l, cut);
    pango_layout_set_text(l, (const char *)text, (int)len);
    pango_layout_set_attributes(l, attrs);
    pango_attr_list_unref(attrs);

    int lines = pango_layout_get_line_count(l); /* aquí compone de verdad */
    s->line = SDL_max(1, (int)lroundf(para->line));
    s->ascent = PANGO_PIXELS(base->ascent);
    s->descent = PANGO_PIXELS(base->descent);
    s->baseline = (s->line - s->ascent - s->descent) / 2 + s->ascent;
    s->color = para->color;
    int width = 0;
    pango_layout_get_size(l, &width, NULL);
    s->extent = (BpExtent){(uint32_t)PANGO_PIXELS_CEIL(width), (uint32_t)(lines * s->line), (uint32_t)lines};
    *out = s->extent;
}

uint32_t bp_lines(uint32_t slot, uint32_t *out, size_t cap) {
    size_t n = 0;
    for (GSList *it = pango_layout_get_lines_readonly(g.slots[slot % BP_SLOTS].layout); it && n < cap; it = it->next)
        out[n++] = (uint32_t)pango_layout_line_get_start_index(it->data);
    return (uint32_t)n;
}

void bp_caret(uint32_t slot, uint32_t byte, BpRect *out) {
    Slot *s = &g.slots[slot % BP_SLOTS];
    int line = 0, x = 0;
    pango_layout_index_to_line_x(s->layout, (int)byte, FALSE, &line, &x);
    *out = (BpRect){(float)PANGO_PIXELS(x), (float)(line * s->line + s->baseline - s->ascent), 0,
                    (float)(s->ascent + s->descent)};
}

uint32_t bp_hit(uint32_t slot, float x, float y) {
    Slot *s = &g.slots[slot % BP_SLOTS];
    int n = pango_layout_get_line_count(s->layout);
    int i = SDL_clamp((int)floorf(y / (float)s->line), 0, n - 1);
    PangoLayoutLine *line = pango_layout_get_line_readonly(s->layout, i);
    int index = 0, trailing = 0;
    pango_layout_line_x_to_index(line, (int)(SDL_max(x, 0.0f) * PANGO_SCALE), &index, &trailing);
    const char *text = pango_layout_get_text(s->layout);
    const char *p = text + index;
    int end = pango_layout_line_get_start_index(line) + pango_layout_line_get_length(line);
    while (trailing-- > 0 && p - text < end) {
        const char *next = g_utf8_next_char(p);
        /* En un salto automático, el final de línea ya se dibuja en la siguiente. */
        if (next - text == end && i + 1 < n && *p == ' ') break;
        p = next;
    }
    return (uint32_t)(p - text);
}

uint32_t bp_range_rects(uint32_t slot, uint32_t from, uint32_t to, BpRect *out, size_t cap) {
    Slot *s = &g.slots[slot % BP_SLOTS];
    size_t count = 0;
    int i = 0;
    for (GSList *it = pango_layout_get_lines_readonly(s->layout); it; it = it->next, i++) {
        PangoLayoutLine *line = it->data;
        int start = pango_layout_line_get_start_index(line), end = start + pango_layout_line_get_length(line);
        if ((int)to <= start) break;
        /* También en las líneas vacías: con un tramo al revés, Pango avisa por stderr. */
        if ((int)from >= end) continue;
        int *ranges = NULL, n = 0;
        pango_layout_line_get_x_ranges(line, SDL_max((int)from, start), SDL_min((int)to, end), &ranges, &n);
        for (int r = 0; r < n && count < cap; r++) {
            float x0 = (float)PANGO_PIXELS(ranges[r * 2]), x1 = (float)PANGO_PIXELS(ranges[r * 2 + 1]);
            out[count++] = (BpRect){x0, (float)(i * s->line), x1 - x0, (float)s->line};
        }
        g_free(ranges);
    }
    return (uint32_t)count;
}

/* ---- pintado ---- */

static void source(uint32_t rgba) {
    cairo_set_source_rgba(g.cr, (rgba >> 24 & 255) / 255.0, (rgba >> 16 & 255) / 255.0, (rgba >> 8 & 255) / 255.0,
                          (rgba & 255) / 255.0);
}

/* Las filas van seguidas, sin relleno: si no, SDL hace otra copia al subirlas a OpenGL ES. */
static bool fit_scratch(uint32_t w, uint32_t h) {
    if (g.scratch && w == g.scratch_w && h <= g.scratch_h) return true;
    if (w > CAIRO_MAX_SIDE || h > CAIRO_MAX_SIDE) return false;
    size_t need = (size_t)w * h * 4, cap = SDL_max(need, g.pixels_cap);
    uint8_t *pixels = need > g.pixels_cap ? SDL_aligned_alloc(64, need) : g.pixels;
    if (!pixels) return false;
    /* Lo que sobre de una imagen ancha daría una estrecha más alta de lo que admite Cairo. */
    uint32_t rows = (uint32_t)SDL_min(cap / 4 / w, (size_t)CAIRO_MAX_SIDE);
    cairo_surface_t *s = cairo_image_surface_create_for_data(pixels, CAIRO_FORMAT_ARGB32, (int)w, (int)rows, (int)w * 4);
    cairo_t *cr = cairo_create(s);
    bool ok = cairo_surface_status(s) == CAIRO_STATUS_SUCCESS && cairo_status(cr) == CAIRO_STATUS_SUCCESS;
    if (!ok) {
        cairo_destroy(cr);
        cairo_surface_destroy(s);
        if (pixels != g.pixels) SDL_aligned_free(pixels);
        return false;
    }
    if (g.cr) cairo_destroy(g.cr);
    if (g.scratch) cairo_surface_destroy(g.scratch);
    if (pixels != g.pixels) SDL_aligned_free(g.pixels);
    g.pixels = pixels;
    g.pixels_cap = cap;
    g.scratch = s;
    g.cr = cr;
    g.scratch_w = w;
    g.scratch_h = rows;
    return true;
}

void bp_paint(uint32_t slot, float pad, uint32_t y0, uint32_t w, uint32_t h) {
    g.painted = false;
    if (!w || !h) return;
    Slot *s = &g.slots[slot % BP_SLOTS];
    if (!fit_scratch(w, h)) {
        fail("bp_paint", "no hay memoria o la imagen es demasiado grande");
        return;
    }
    g.painted = true;
    cairo_surface_flush(g.scratch);
    memset(g.pixels, 0, (size_t)w * h * 4);
    cairo_surface_mark_dirty(g.scratch);

    cairo_save(g.cr);
    cairo_rectangle(g.cr, 0, 0, w, h);
    cairo_clip(g.cr);
    source(s->color);
    int i = 0;
    for (GSList *it = pango_layout_get_lines_readonly(s->layout); it; it = it->next, i++) {
        int top = i * s->line - (int)y0;
        if (top + 2 * s->line < 0) continue; /* un trazo puede salirse de su línea */
        if (top - s->line > (int)h) break;
        cairo_move_to(g.cr, pad, top + s->baseline);
        pango_cairo_show_layout_line(g.cr, it->data);
    }
    cairo_restore(g.cr);
}

static bool create_page(uint32_t page) {
    SDL_Texture *t = SDL_CreateTexture(g.renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, (int)g.page_w,
                                       (int)g.page_h);
    if (!t) return false;
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    g.pages[page] = t;
    return true;
}

/* Crear una página cuesta más de 1 ms, un fotograma entero de presupuesto: con la primera se crean todas, para
 * que ninguna toque en mitad de un desplazamiento. Las que ya tienen ese tamaño sirven: una franja se sube entera
 * antes de dibujarla, así que lo que quede de antes no se ve. */
int32_t bp_page(uint32_t page, uint32_t w, uint32_t h) {
    if (!g.renderer) return 0;
    if (page >= BP_PAGES) return fail("bp_page", "página fuera de rango");
    if (w != g.page_w || h != g.page_h) drop_pages();
    g.page_w = w;
    g.page_h = h;
    if (!g.pages[page] && !create_page(page)) return fail("SDL_CreateTexture", SDL_GetError());
    /* Si falta sitio para las demás, se vuelve a intentar cuando se pidan. */
    for (uint32_t i = 0; i < BP_PAGES; i++)
        if (!g.pages[i] && !create_page(i)) break;
    return 0;
}

void bp_upload(uint32_t page, uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
    if (page >= BP_PAGES || !g.pages[page] || !g.painted || !w) return;
    cairo_surface_flush(g.scratch);
    const uint8_t *pixels = cairo_image_surface_get_data(g.scratch);
    int stride = cairo_image_surface_get_stride(g.scratch);
    uint32_t rows = SDL_max(UPLOAD_BYTES / (w * 4), 1u);
    for (uint32_t from = 0; from < h; from += rows) {
        SDL_Rect r = {(int)x, (int)(y + from), (int)w, (int)SDL_min(rows, h - from)};
        SDL_UpdateTexture(g.pages[page], &r, pixels + (size_t)from * (size_t)stride, stride);
    }
}

/* ---- imágenes ---- */

/* `https://`, `data:`, `file:`... o `//servidor/`. Con dos letras o más antes de los dos puntos. */
static bool is_remote(const char *path) {
    if (path[0] == '/' && path[1] == '/') return true;
    if (!g_ascii_isalpha(path[0])) return false;
    size_t n = 1;
    while (g_ascii_isalnum(path[n]) || strchr("+-.", path[n]) != NULL) {
        if (!path[n]) return false;
        n++;
    }
    return path[n] == ':' && n > 1;
}

static cairo_status_t read_all(void *fd, unsigned char *out, unsigned int len) {
    while (len) {
        ssize_t n = read(*(int *)fd, out, len);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return CAIRO_STATUS_READ_ERROR;
        out += n;
        len -= (unsigned int)n;
    }
    return CAIRO_STATUS_SUCCESS;
}

static uint32_t big_endian(const uint8_t *b) {
    return (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
}

static const char *check_size(double w, double h) {
    if (!(w > 0) || !(h > 0)) return "no tiene píxeles";
    return w > IMAGE_MAX_SIDE || h > IMAGE_MAX_SIDE ? "pasa de 8192 píxeles de lado" : NULL;
}

/* Lo que hay que reducir una imagen para guardarla; nunca pasa de 1. */
static double keep_scale(double w, double h) {
    return SDL_min(SDL_min(IMAGE_KEEP_SIDE / w, IMAGE_KEEP_SIDE / sqrt(w * h)), 1.0);
}

static int scaled(int side, double scale) { return SDL_max((int)(side * scale), 1); }

/* Un PNG de 16 bits por canal ocupa cuatro veces más: se guarda en 8. */
static cairo_surface_t *to_argb(cairo_surface_t *s, int w, int h, cairo_filter_t filter) {
    cairo_surface_t *out = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(out);
    cairo_scale(cr, (double)w / cairo_image_surface_get_width(s), (double)h / cairo_image_surface_get_height(s));
    cairo_set_source_surface(cr, s, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), filter);
    cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_PAD); /* sin borde transparente */
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_paint(cr);
    cairo_destroy(cr);
    cairo_surface_flush(out);
    return out;
}

/* Los decodificadores devuelven NULL y el motivo en `why`, o una imagen que puede estar en error. El tamaño se
 * comprueba en la cabecera, antes de pedir memoria para los píxeles. */
static cairo_surface_t *decode_png(int fd, const char **why) {
    uint8_t head[24];
    if (read_all(&fd, head, sizeof head) != CAIRO_STATUS_SUCCESS || memcmp(head + 12, "IHDR", 4))
        return *why = "el PNG está roto", NULL;
    if ((*why = check_size(big_endian(head + 16), big_endian(head + 20)))) return NULL;
    if (lseek(fd, 0, SEEK_SET) < 0) return *why = g_strerror(errno), NULL;
    return cairo_image_surface_create_from_png_stream(read_all, &fd);
}

typedef struct {
    struct jpeg_decompress_struct info;
    struct jpeg_error_mgr errors;
    struct jpeg_progress_mgr progress;
    jmp_buf failed;
    cairo_surface_t *out;
} Jpeg;

/* La de libjpeg llama a exit(). */
[[noreturn]] static void jpeg_failed(j_common_ptr info) { longjmp(((Jpeg *)info->client_data)->failed, 1); }

/* libjpeg rellena de gris lo que falta y solo avisa. Aquí un JPEG cortado o dañado es un error; los demás avisos
 * salen con archivos que se ven bien. */
static void jpeg_warned(j_common_ptr info, int level) {
    if (level >= 0) return;
    switch (info->err->msg_code) {
    case JWRN_JPEG_EOF:
    case JWRN_HIT_MARKER:
    case JWRN_HUFF_BAD_CODE:
    case JWRN_ARITH_BAD_CODE:
    case JWRN_MUST_RESYNC: jpeg_failed(info);
    }
}

static void jpeg_advanced(j_common_ptr info) {
    if (((j_decompress_ptr)info)->input_scan_number > JPEG_MAX_SCANS) jpeg_failed(info);
}

/* Aparte de decode_jpeg: longjmp puede estropear las variables locales de la función que llama a setjmp. */
static const char *read_jpeg(Jpeg *j, const uint8_t *data, size_t len) {
    if (setjmp(j->failed)) return "el JPEG está roto o no se admite";
    jpeg_create_decompress(&j->info);
    j->info.progress = &j->progress;
    jpeg_mem_src(&j->info, data, len);
    jpeg_read_header(&j->info, TRUE);
    const char *why = check_size(j->info.image_width, j->info.image_height);
    if (why) return why;
    if (j->info.jpeg_color_space == JCS_CMYK || j->info.jpeg_color_space == JCS_YCCK) return "es un JPEG en CMYK";
    j->info.out_color_space = JCS_EXT_BGRA; /* opaco: no hay nada que premultiplicar */
    jpeg_start_decompress(&j->info);
    j->out = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)j->info.output_width, (int)j->info.output_height);
    uint8_t *pixels = cairo_image_surface_get_data(j->out);
    if (!pixels) return NULL;
    size_t stride = (size_t)cairo_image_surface_get_stride(j->out);
    while (j->info.output_scanline < j->info.output_height) {
        JSAMPROW row = pixels + j->info.output_scanline * stride;
        jpeg_read_scanlines(&j->info, &row, 1);
    }
    cairo_surface_mark_dirty(j->out);
    return NULL;
}

static cairo_surface_t *decode_jpeg(const uint8_t *data, size_t len, const char **why) {
    Jpeg j = {.progress.progress_monitor = jpeg_advanced};
    j.info.err = jpeg_std_error(&j.errors);
    j.info.client_data = &j;
    j.errors.error_exit = jpeg_failed;
    j.errors.emit_message = jpeg_warned;
    *why = read_jpeg(&j, data, len);
    jpeg_destroy_decompress(&j.info);
    if (!*why) return j.out;
    if (j.out) cairo_surface_destroy(j.out);
    return NULL;
}

static cairo_surface_t *decode_webp(const uint8_t *data, size_t len, const char **why) {
    int w = 0, h = 0;
    if (!WebPGetInfo(data, len, &w, &h)) return *why = "el WebP está roto", NULL;
    if ((*why = check_size(w, h))) return NULL;
    cairo_surface_t *out = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    uint8_t *pixels = cairo_image_surface_get_data(out);
    if (!pixels) return out;
    int stride = cairo_image_surface_get_stride(out);
    size_t size = (size_t)stride * (size_t)h;
    if (!WebPDecodeBGRAInto(data, len, pixels, size, stride)) {
        cairo_surface_destroy(out);
        return *why = "el WebP está roto o es animado", NULL;
    }
    for (uint8_t *p = pixels; p < pixels + size; p += 4) {
        if (p[3] == 255) continue;
        for (int c = 0; c < 3; c++) p[c] = (uint8_t)((p[c] * p[3] + 127) / 255);
    }
    cairo_surface_mark_dirty(out);
    return out;
}

typedef struct {
    SDL_Semaphore *done;
    GCancellable *cancel;
} SvgTimer;

static int SDLCALL svg_timer(void *data) {
    SvgTimer *t = data;
    if (!SDL_WaitSemaphoreTimeout(t->done, SVG_MAX_MS)) g_cancellable_cancel(t->cancel);
    return 0;
}

static const char *draw_svg(RsvgHandle *svg, cairo_t *cr, double w, double h) {
    const char *why = NULL;
    SvgTimer timer = {SDL_CreateSemaphore(0), g_cancellable_new()};
    SDL_Thread *thread = timer.done ? SDL_CreateThread(svg_timer, "bemd-svg", &timer) : NULL;
    if (thread) {
        rsvg_handle_set_cancellable_for_rendering(svg, timer.cancel);
        bool ok = rsvg_handle_render_document(svg, cr, &(RsvgRectangle){0, 0, w, h}, NULL);
        SDL_SignalSemaphore(timer.done);
        SDL_WaitThread(thread, NULL);
        rsvg_handle_set_cancellable_for_rendering(svg, NULL);
        if (!ok && g_cancellable_is_cancelled(timer.cancel)) why = "el SVG tarda demasiado en dibujarse";
        else if (!ok || cairo_status(cr) != CAIRO_STATUS_SUCCESS) why = "el SVG no se puede dibujar";
    } else {
        why = "no se pudo crear el hilo que limita el tiempo del SVG";
    }
    SDL_DestroySemaphore(timer.done);
    g_object_unref(timer.cancel);
    return why;
}

/* Se dibuja ya reducido; `w` y `h` son los del documento. Sin ruta base, librsvg no abre los archivos que el SVG
 * nombre. */
static cairo_surface_t *decode_svg(const uint8_t *data, size_t len, int *w, int *h, const char **why) {
    RsvgHandle *svg = rsvg_handle_new_from_data(data, len, NULL);
    if (!svg) return *why = "el SVG está roto", NULL;
    rsvg_handle_set_dpi(svg, 96); /* el de CSS; librsvg usa 90 si no se le dice */
    double dw = 0, dh = 0;
    if (!rsvg_handle_get_intrinsic_size_in_pixels(svg, &dw, &dh)) {
        gboolean has_w, has_h, has_box;
        RsvgLength lw, lh;
        RsvgRectangle box = {0};
        rsvg_handle_get_intrinsic_dimensions(svg, &has_w, &lw, &has_h, &lh, &has_box, &box);
        dw = SVG_DEFAULT_W;
        dh = SVG_DEFAULT_H;
        if (has_box && box.width > 0 && box.height > 0) {
            double fit = SDL_min(dw / box.width, dh / box.height);
            dw = box.width * fit;
            dh = box.height * fit;
        }
    }
    cairo_surface_t *out = NULL;
    if (!(*why = check_size(dw, dh))) {
        *w = (int)ceil(dw);
        *h = (int)ceil(dh);
        double keep = keep_scale(*w, *h);
        int pw = scaled(*w, keep), ph = scaled(*h, keep);
        out = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, pw, ph);
        cairo_t *cr = cairo_create(out);
        cairo_scale(cr, pw / dw, ph / dh);
        *why = draw_svg(svg, cr, dw, dh);
        cairo_destroy(cr);
        cairo_surface_flush(out);
    }
    g_object_unref(svg);
    if (*why && out) {
        cairo_surface_destroy(out);
        out = NULL;
    }
    return out;
}

/* Un SVG no tiene bytes propios al principio: puede empezar por espacios, y por un comentario si el nombre lo dice. */
static bool is_svg(const char *path, const uint8_t *head, size_t len) {
    const char *p = (const char *)head, *end = p + len;
    if (len >= 3 && !memcmp(p, "\xef\xbb\xbf", 3)) p += 3;
    while (p < end && g_ascii_isspace(*p)) p++;
    size_t left = (size_t)(end - p);
    if ((left >= 4 && !memcmp(p, "<svg", 4)) || (left >= 5 && !memcmp(p, "<?xml", 5))) return true;
    size_t n = strlen(path);
    return left && *p == '<' && n >= 4 && !g_ascii_strcasecmp(path + n - 4, ".svg");
}

/* El formato sale del contenido: hay archivos con la extensión equivocada. */
static cairo_surface_t *decode_image(const char *path, int fd, size_t size, int *w, int *h, const char **why) {
    uint8_t head[256];
    size_t n = SDL_min(size, sizeof head);
    if (read_all(&fd, head, (unsigned int)n) != CAIRO_STATUS_SUCCESS || lseek(fd, 0, SEEK_SET) < 0)
        return *why = "no se puede leer", NULL;
    cairo_surface_t *s = NULL;
    if (n >= 8 && !memcmp(head, "\x89PNG\r\n\x1a\n", 8)) {
        s = decode_png(fd, why);
    } else {
        bool jpeg = n >= 3 && !memcmp(head, "\xff\xd8\xff", 3);
        bool webp = n >= 12 && !memcmp(head, "RIFF", 4) && !memcmp(head + 8, "WEBP", 4);
        bool svg = !jpeg && !webp && is_svg(path, head, n);
        if (!jpeg && !webp && !svg) return *why = "no es un PNG, JPEG, WebP ni SVG", NULL;
        if (size > (size_t)(svg ? SVG_MAX_FILE : IMAGE_MAX_FILE)) return *why = "el archivo es demasiado grande", NULL;
        uint8_t *data = g_try_malloc(size);
        if (!data) return *why = "no hay memoria", NULL;
        if (read_all(&fd, data, (unsigned int)size) != CAIRO_STATUS_SUCCESS) *why = "no se puede leer";
        else if (svg) s = decode_svg(data, size, w, h, why);
        else s = jpeg ? decode_jpeg(data, size, why) : decode_webp(data, size, why);
        g_free(data);
    }
    if (!s) return NULL;
    if (cairo_surface_status(s) == CAIRO_STATUS_SUCCESS && !*w) {
        cairo_format_t format = cairo_image_surface_get_format(s);
        *w = cairo_image_surface_get_width(s);
        *h = cairo_image_surface_get_height(s);
        double keep = keep_scale(*w, *h);
        if (keep >= 1 && (format == CAIRO_FORMAT_ARGB32 || format == CAIRO_FORMAT_RGB24)) return s;
        cairo_surface_t *small =
            to_argb(s, scaled(*w, keep), scaled(*h, keep), keep < 1 ? CAIRO_FILTER_GOOD : CAIRO_FILTER_NEAREST);
        cairo_surface_destroy(s);
        s = small;
    }
    if (cairo_surface_status(s) == CAIRO_STATUS_SUCCESS) return s;
    *why = cairo_status_to_string(cairo_surface_status(s));
    cairo_surface_destroy(s);
    return NULL;
}

static void drop_image(int i) {
    Image *m = &images.items[i];
    if (m->texture) SDL_DestroyTexture(m->texture);
    if (m->pixels) cairo_surface_destroy(m->pixels);
    g_free(m->path);
    *m = images.items[--images.count];
    images.items[images.count] = (Image){0};
}

void bp_image_clear_cache(void) {
    while (images.count) drop_image(images.count - 1);
    g_free(images.items);
    images.items = NULL;
    images.cap = 0;
}

static size_t image_bytes(cairo_surface_t *s) {
    if (!s) return 0;
    return (size_t)cairo_image_surface_get_stride(s) * (size_t)cairo_image_surface_get_height(s);
}

/* Descarta las que llevan más tiempo sin usarse hasta que quepa otra de `need` bytes. Si las que quedan son todas
 * del fotograma en curso, la caché crece: descartar una obligaría a leerla otra vez en cada fotograma. */
static void make_room(size_t need) {
    while (images.count) {
        size_t total = need;
        int oldest = 0;
        for (int i = 0; i < images.count; i++) {
            total += image_bytes(images.items[i].pixels);
            if (images.items[i].used < images.items[oldest].used) oldest = i;
        }
        if (images.count < IMAGE_CACHE && total <= IMAGE_MAX_BYTES) break;
        if (images.items[oldest].used > images.frame) break;
        drop_image(oldest);
    }
    if (images.count < images.cap) return;
    images.cap = SDL_max(images.cap * 2, (int)IMAGE_CACHE);
    images.items = g_renew(Image, images.items, images.cap);
}

static bool same_file(const struct stat *a, const struct stat *b) {
    return a->st_dev == b->st_dev && a->st_ino == b->st_ino && a->st_size == b->st_size &&
           a->st_mtim.tv_sec == b->st_mtim.tv_sec && a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
           a->st_ctim.tv_sec == b->st_ctim.tv_sec && a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}

static Image *load_image(const char *path, int fd, const char **why) {
    struct stat file;
    if (fstat(fd, &file) < 0) return *why = g_strerror(errno), NULL;
    if (!S_ISREG(file.st_mode)) return *why = "no es un archivo", NULL;
    for (int i = 0; i < images.count; i++) {
        if (strcmp(images.items[i].path, path)) continue;
        if (same_file(&images.items[i].file, &file)) return &images.items[i];
        drop_image(i);
        break;
    }
    int w = 0, h = 0;
    cairo_surface_t *s = decode_image(path, fd, (size_t)file.st_size, &w, &h, why);
    make_room(image_bytes(s));
    Image *m = &images.items[images.count++];
    *m = (Image){.path = g_strdup(path), .file = file, .pixels = s, .why = *why, .w = w, .h = h, .id = -1};
    if (!s) return m;
    m->id = images.next_id;
    images.next_id = images.next_id == INT32_MAX - BP_IMAGE_PAGE ? 0 : images.next_id + 1;
    return m;
}

int32_t bp_image_load(const uint8_t *path, size_t len, uint32_t *out_w, uint32_t *out_h) {
    *out_w = *out_h = 0;
    if (!len || memchr(path, 0, len)) return fail("imagen", "la ruta no es válida");
    char *file = g_strndup((const char *)path, len);
    const char *why = NULL;
    Image *m = NULL;
    if (is_remote(file)) {
        why = "solo se abren archivos locales";
    } else {
        /* O_NONBLOCK: abrir una tubería sin nadie al otro lado bloquearía la ventana. */
        int fd = open(file, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
        if (fd < 0) why = g_strerror(errno);
        else m = load_image(file, fd, &why);
        if (fd >= 0) close(fd);
    }
    g_free(file);
    if (!m) return fail("imagen", why);
    m->used = ++images.clock;
    if (!m->pixels) return fail("imagen", m->why);
    *out_w = (uint32_t)m->w;
    *out_h = (uint32_t)m->h;
    return m->id;
}

/* Reducir en la GPU da dientes de sierra: Cairo la deja al tamaño exacto y la GPU la copia tal cual.
 * Ampliar sí lo hace la GPU, para no gastar memoria. */
static void fit_texture(Image *m, float w, float h) {
    Sint64 most = SDL_GetNumberProperty(SDL_GetRendererProperties(g.renderer), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0);
    if (most <= 0) most = 2048;
    int pw = cairo_image_surface_get_width(m->pixels), ph = cairo_image_surface_get_height(m->pixels);
    int tw = (int)SDL_min(SDL_min(w, (float)pw), (float)most), th = (int)SDL_min(SDL_min(h, (float)ph), (float)most);
    if (m->texture && m->tw == tw && m->th == th) return;
    if (m->texture) SDL_DestroyTexture(m->texture);
    m->texture = SDL_CreateTexture(g.renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, tw, th);
    if (!m->texture) return;
    m->tw = tw;
    m->th = th;
    cairo_surface_t *s = to_argb(m->pixels, tw, th, CAIRO_FILTER_GOOD);
    if (cairo_surface_status(s) == CAIRO_STATUS_SUCCESS)
        SDL_UpdateTexture(m->texture, NULL, cairo_image_surface_get_data(s), cairo_image_surface_get_stride(s));
    cairo_surface_destroy(s);
    SDL_SetTextureBlendMode(m->texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
}

static void draw_image(int32_t id, SDL_FRect dst) {
    dst = (SDL_FRect){roundf(dst.x), roundf(dst.y), roundf(dst.w), roundf(dst.h)};
    if (!g.renderer || !(dst.w >= 1) || !(dst.h >= 1)) return;
    for (int i = 0; i < images.count; i++) {
        Image *m = &images.items[i];
        if (m->id != id || !m->pixels) continue;
        m->used = ++images.clock;
        fit_texture(m, dst.w, dst.h);
        if (!m->texture) return;
        bool exact = (float)m->tw == dst.w && (float)m->th == dst.h;
        SDL_SetTextureScaleMode(m->texture, exact ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
        SDL_RenderTexture(g.renderer, m->texture, NULL, &dst);
        return;
    }
}

void bp_image_draw(int32_t image_id, float x, float y, float w, float h) {
    if (!g.renderer) return;
    SDL_SetRenderTarget(g.renderer, g.target);
    draw_image(image_id, (SDL_FRect){x, y, w, h});
    SDL_FlushRenderer(g.renderer);
}

/* Rectángulos de color seguidos, que salen en una sola llamada: con una por rectángulo, las gotas de sangre
   se comen el margen de cada tecla. */
enum { QUADS = 256 };
static struct {
    SDL_Vertex at[QUADS * 4];
    int corners[QUADS * 6];
    int count;
} quads;

static void add_quad(const BpDraw *d) {
    SDL_FColor c = {(d->color >> 24) / 255.0f, (d->color >> 16 & 255) / 255.0f, (d->color >> 8 & 255) / 255.0f,
                    (d->color & 255) / 255.0f};
    int first = quads.count * 4;
    SDL_Vertex *v = &quads.at[first];
    int *k = &quads.corners[quads.count * 6];
    for (int i = 0; i < 4; i++) {
        v[i].position = (SDL_FPoint){d->x + (i == 1 || i == 2 ? d->w : 0), d->y + (i >= 2 ? d->h : 0)};
        v[i].color = c;
    }
    k[0] = first, k[1] = first + 1, k[2] = first + 2;
    k[3] = first, k[4] = first + 2, k[5] = first + 3;
    quads.count++;
}

static void flush_quads(void) {
    if (quads.count) SDL_RenderGeometry(g.renderer, NULL, quads.at, quads.count * 4, quads.corners, quads.count * 6);
    quads.count = 0;
}

void bp_draw(const BpDraw *draws, size_t n, uint32_t clear) {
    SDL_Renderer *r = g.renderer;
    if (!r) return;
    images.frame = images.clock;
    SDL_SetRenderTarget(r, g.target);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, clear >> 24, clear >> 16 & 255, clear >> 8 & 255, clear & 255);
    SDL_RenderClear(r);
    for (size_t i = 0; i < n; i++) {
        const BpDraw *d = &draws[i];
        SDL_FRect dst = {d->x, d->y, d->w, d->h};
        if (d->page < 0) {
            if (quads.count == QUADS) flush_quads();
            add_quad(d);
            continue;
        }
        flush_quads();
        if (d->page < BP_PAGES && g.pages[d->page]) {
            SDL_FRect src = {d->sx, d->sy, d->w, d->h};
            SDL_RenderTexture(r, g.pages[d->page], &src, &dst);
        } else if (d->page >= BP_IMAGE_PAGE) {
            draw_image(d->page - BP_IMAGE_PAGE, dst);
        }
    }
    flush_quads();
    SDL_FlushRenderer(r);
}

void bp_present(void) {
    if (g.renderer && !(g.flags & BP_HIDDEN)) SDL_RenderPresent(g.renderer);
}

int32_t bp_snapshot(const uint8_t *path, size_t len) {
    SDL_Surface *raw = SDL_RenderReadPixels(g.renderer, NULL);
    if (!raw) return fail("SDL_RenderReadPixels", SDL_GetError());
    SDL_Surface *px = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_ARGB8888);
    SDL_DestroySurface(raw);
    if (!px) return fail("SDL_ConvertSurface", SDL_GetError());
    cairo_surface_t *s =
        cairo_image_surface_create_for_data(px->pixels, CAIRO_FORMAT_RGB24, px->w, px->h, px->pitch);
    char *file = g_strndup((const char *)path, len);
    cairo_status_t st = cairo_surface_write_to_png(s, file);
    g_free(file);
    cairo_surface_destroy(s);
    SDL_DestroySurface(px);
    return st == CAIRO_STATUS_SUCCESS ? 0 : fail("PNG", cairo_status_to_string(st));
}
