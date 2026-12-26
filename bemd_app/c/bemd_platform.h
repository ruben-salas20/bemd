/* Puente mínimo entre Blood y SDL3 + Pango + Cairo.
 *
 * Traduce y nada más: ninguna decisión de edición vive aquí.
 * Todas las medidas son píxeles físicos. Blood multiplica por la escala antes de llamar.
 * Las estructuras son espejo de las @repr(C) de bemd_render/style.blood, layout.blood y
 * bemd_app/ffi.blood; los _Static_assert de bemd_platform.c vigilan su tamaño. */
#ifndef BEMD_PLATFORM_H
#define BEMD_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

enum { BP_SLOTS = 4, BP_PAGES = 4 };

/* bp_open: flags */
enum {
    BP_HIDDEN = 1u,    /* ventana oculta; pinta en una textura, no en pantalla */
    BP_OFFSCREEN = 2u, /* además, sin conectarse a la sesión gráfica: para tests */
};

/* BpRun.flags y BpPara.flags. BP_SUPER, solo en BpRun: superíndice.
 * BP_ELLIPSIZE y BP_ELLIPSIZE_START, solo en BpPara y con width > 0: una línea por párrafo, y lo que no cabe se
 * cambia por «…», al final o, con los dos, al principio. */
enum {
    BP_BOLD = 1u,
    BP_ITALIC = 2u,
    BP_UNDERLINE = 4u,
    BP_STRIKE = 8u,
    BP_SUPER = 16u,
    BP_ELLIPSIZE = 32u,
    BP_ELLIPSIZE_START = 64u,
};

/* BpDraw.page desde aquí en adelante: la imagen page - BP_IMAGE_PAGE */
enum { BP_IMAGE_PAGE = 1000 };

/* BpEvent.kind */
enum {
    BP_EV_NONE = 0,
    BP_EV_QUIT,
    BP_EV_WINDOW, /* cambió el tamaño o la escala, o hay que redibujar */
    BP_EV_KEY,
    BP_EV_TEXT,
    BP_EV_PREEDIT, /* composición en curso; texto vacío = terminó */
    BP_EV_MOUSE_DOWN,
    BP_EV_MOUSE_UP,
    BP_EV_MOUSE_MOVE,
    BP_EV_WHEEL,
    BP_EV_DROP_FILE,
    BP_EV_GPU_RESET, /* las texturas perdieron su contenido */
    BP_EV_DIALOG_OPEN, /* ruta elegida; texto vacío = cancelado, y si además key es 1, bp_error explica el fallo */
    BP_EV_DIALOG_SAVE, /* igual */
    BP_EV_FILE_CHANGED, /* algo pasó con el archivo vigilado; puede ser un guardado propio */
    BP_EV_DIALOG_FOLDER, /* carpeta elegida; lo demás, como BP_EV_DIALOG_OPEN */
    BP_EV_DIR_CHANGED, /* apareció, desapareció o cambió de nombre algo en la carpeta vigilada */
    BP_EV_MOUSE_RIGHT, /* se pulsó el botón derecho; soltarlo no avisa */
    BP_EV_THEME_CHANGED, /* puede haber cambiado lo que da bp_system_theme */
};

/* BpEvent.key: ASCII en minúscula para letras; estas constantes para el resto */
enum {
    BP_KEY_BACKSPACE = 0x100,
    BP_KEY_DELETE,
    BP_KEY_ENTER,
    BP_KEY_TAB,
    BP_KEY_ESCAPE,
    BP_KEY_LEFT,
    BP_KEY_RIGHT,
    BP_KEY_UP,
    BP_KEY_DOWN,
    BP_KEY_HOME,
    BP_KEY_END,
    BP_KEY_PAGE_UP,
    BP_KEY_PAGE_DOWN,
    BP_KEY_F11,
    BP_KEY_F1,
    BP_KEY_F2,
};

/* BpEvent.mods */
enum {
    BP_SHIFT = 1u,
    BP_CTRL = 2u,
    BP_ALT = 4u,
    BP_REPEAT = 8u, /* solo en bp_inject: sale como BpEvent.repeat, no en mods */
};

typedef struct {
    uint32_t width, height;
    float scale;
} BpWindow;

typedef struct {
    uint32_t kind, key, mods, clicks;
    float x, y; /* posición, o desplazamiento en BP_EV_WHEEL */
    uint32_t text_len; /* bytes que devolverá bp_event_text */
    int32_t cursor;    /* cursor dentro de la composición, en caracteres; -1 si no consta */
    uint32_t repeat;   /* BP_EV_KEY y BP_EV_TEXT: 1 si llega por mantener la tecla pulsada */
} BpEvent;

typedef struct {
    uint32_t font; /* 0 Display, 1 Serif, 2 Sans, 3 Mono */
    float size, line, width; /* width <= 0: sin salto de línea */
    uint32_t color;          /* 0xRRGGBBAA */
    uint32_t flags;
    float spacing;
} BpPara;

typedef struct {
    uint32_t from, to; /* bytes del texto */
    uint32_t font;
    float size;
    uint32_t color, flags, line_color;
} BpRun;

typedef struct {
    uint32_t width, height, lines;
} BpExtent;

typedef struct {
    float x, y, w, h;
} BpRect;

typedef struct {
    int32_t page; /* -1: rectángulo de color; desde BP_IMAGE_PAGE, una imagen estirada a w×h */
    uint32_t color;
    float sx, sy;
    float x, y, w, h;
} BpDraw;

/* ---- proceso: nada de esto necesita ventana ---- */

/* 1 si la entrada estándar es un terminal. */
int32_t bp_stdin_is_tty(void);
/* Lee hasta cap bytes de la entrada estándar y devuelve cuántos: 0 al acabar, < 0 si falla. Puede dar menos de los
 * que quedan: hay que repetir hasta el 0. */
int64_t bp_read_stdin_chunk(uint8_t *buf, size_t cap);
/* Sigue en un proceso nuevo, en otra sesión y sin entrada estándar. El actual espera a bp_detach_ready y termina:
 * con 0 si llega, con 1 si el nuevo muere antes. Solo vuelve en el nuevo, con 0; si falla, sigue en el de siempre
 * con -1 y bp_error dice por qué.
 * Va antes de bp_open: ni la conexión con la pantalla ni los hilos pasan bien al proceso nuevo. */
int32_t bp_detach(void);
/* Con la ventana abierta: suelta la salida y los errores heredados y deja terminar a quien llamó. Sin bp_detach
 * antes no hace nada. */
void bp_detach_ready(void);

/* 0 si todo fue bien; si no, bp_error() explica el motivo. */
int32_t bp_open(const uint8_t *title, size_t title_len, int32_t w, int32_t h, float scale, uint32_t flags);
void bp_close(void);
uint32_t bp_error(uint8_t *out, size_t cap);
uint32_t bp_driver(uint8_t *out, size_t cap);
void bp_window(BpWindow *out);
void bp_set_title(const uint8_t *title, size_t len);
/* Familia para la fuente 1, la del cuerpo. Vacía, la de siempre. Lo ya compuesto hay que volver a componerlo. */
void bp_set_body_font(const uint8_t *name, size_t len);

/* timeout_ms: -1 espera sin consumir CPU, 0 no espera. Devuelve 1 si hay evento. */
int32_t bp_next_event(BpEvent *out, int32_t timeout_ms);
/* 1: también llegan los movimientos del ratón sin ningún botón pulsado. Solo mientras hagan falta: despiertan a
 * la aplicación. */
void bp_follow_pointer(uint32_t on);
uint32_t bp_event_text(uint8_t *out, size_t cap);
void bp_text_area(float x, float y, float h);
/* Encola en SDL un evento sintético, para pruebas y medidas: recorre la traducción real.
 * Admite teclas, texto, composición, archivo arrastrado, diálogos y cambio de archivo, de carpeta o de tema. También el
 * botón derecho y el movimiento del ratón, con la posición en key: x en los 16 bits bajos, y en los altos.
 * Hay que leerlo antes de encolar otros 16. */
void bp_inject(uint32_t kind, uint32_t key, uint32_t mods, const uint8_t *text, size_t len);

/* Copia hasta cap bytes y devuelve el tamaño total: si pasa de cap, hay que repetir con más sitio.
 * El texto viene de otro programa: puede no ser UTF-8 válido. */
uint32_t bp_clipboard_get(uint8_t *out, size_t cap);
/* 0 si se copió. Falla con un byte nulo, porque SDL cortaría ahí el texto. */
int32_t bp_clipboard_set(const uint8_t *text, size_t len);

/* Abre una dirección con el programa predeterminado del sistema. Falla si está vacía, no es UTF-8 válido o lleva
 * un byte nulo. 0 solo dice que se pidió: no espera a que se abra. Quien llama decide qué esquemas admite.
 * Con BP_OFFSCREEN no abre nada: apunta la dirección para bp_last_opened_url. */
int32_t bp_open_url(const uint8_t *url, size_t len);
/* Copia hasta cap bytes de la última dirección pedida con BP_OFFSCREEN y devuelve su tamaño total: 0 si ninguna. */
uint32_t bp_last_opened_url(uint8_t *out, size_t cap);

/* Vuelven enseguida; la respuesta llega como BP_EV_DIALOG_OPEN, BP_EV_DIALOG_SAVE o BP_EV_DIALOG_FOLDER.
 * Con BP_OFFSCREEN no abren nada y responden «cancelado». */
void bp_dialog_open(const uint8_t *default_dir, size_t len);
void bp_dialog_save(const uint8_t *default_path, size_t len);
void bp_dialog_folder(const uint8_t *default_dir, size_t len);

/* Vigila un solo archivo y sustituye al anterior. Observa su carpeta, así que detecta también los
 * guardados por renombrado y un archivo que aún no existe. No sigue un enlace simbólico final:
 * hay que pasar su destino. 0 si fue bien. */
int32_t bp_watch_file(const uint8_t *path, size_t len);
void bp_unwatch_file(void);

/* Vigila una carpeta y hasta 64 de las que contiene, las menos hondas primero, y sustituye a la anterior.
 * Sigue los enlaces a carpetas y las carpetas que aparezcan después. Avisa con BP_EV_DIR_CHANGED de lo que se
 * crea, se borra o cambia de nombre, no de lo que se escribe dentro de un archivo. Un guardado por renombrado
 * también avisa: desde fuera no se distingue de un archivo nuevo.
 * Lo oculto, node_modules y target no cuentan: el explorador tampoco los enseña.
 * Varios cambios seguidos dan un solo aviso, unos 60 ms después del primero. Si la propia carpeta se borra,
 * avisa, y hay que volver a llamar. Llamarla olvida los avisos pendientes: la carpeta se lee después, no antes.
 * Comparte hilo con bp_watch_file. 0 si fue bien. */
int32_t bp_watch_dir(const uint8_t *path, size_t len);
void bp_unwatch_dir(void);

/* Busca el tema de Omarchy en la carpeta personal `home` y sustituye a la búsqueda anterior. Si lo hay, avisa con
 * BP_EV_THEME_CHANGED cuando pasa de claro a oscuro o al revés; un cambio de tema tarda unos 60 ms en contarse.
 * Que no haya Omarchy no es un fallo: entonces solo avisa SDL. Vacía, deja de buscarlo.
 * Comparte hilo con bp_watch_file. 0 si fue bien. */
int32_t bp_watch_theme(const uint8_t *home, size_t len);
/* 1 si el tema del sistema es claro, 0 si es oscuro o no se sabe. Manda Omarchy, si bp_watch_theme lo encontró; si
 * no, lo que diga SDL. */
int32_t bp_system_theme(void);

void bp_shape(uint32_t slot, const uint8_t *text, size_t len, const BpRun *runs, size_t nruns,
              const BpPara *para, BpExtent *out);
void bp_caret(uint32_t slot, uint32_t byte, BpRect *out);
uint32_t bp_hit(uint32_t slot, float x, float y);
uint32_t bp_range_rects(uint32_t slot, uint32_t from, uint32_t to, BpRect *out, size_t cap);

/* Byte donde empieza cada línea. Devuelve cuántas escribió. */
uint32_t bp_lines(uint32_t slot, uint32_t *out, size_t cap);

/* Pinta la zona [y0, y0+h) del texto, desplazada pad a la derecha, en la imagen de trabajo. Si no hay memoria o
 * un lado pasa de 32767, no pinta, y el bp_upload siguiente no hace nada. */
void bp_paint(uint32_t slot, float pad, uint32_t y0, uint32_t w, uint32_t h);
int32_t bp_page(uint32_t page, uint32_t w, uint32_t h);
void bp_upload(uint32_t page, uint32_t x, uint32_t y, uint32_t w, uint32_t h);

/* ---- imágenes locales: PNG, JPEG, WebP y SVG ---- */

/* Lee una imagen y la guarda en una caché pequeña. La reconoce por su contenido; la extensión solo cuenta
 * en un .svg que no empieza por <svg ni <?xml.
 * La caché descarta primero la imagen que lleva más tiempo sin usarse, pero nunca una del último bp_draw ni
 * cargada después. Una imagen grande se guarda reducida; out_w y out_h son los del archivo. También recuerda
 * las que no se pueden leer, para no repetir el trabajo mientras no cambien. Devuelve su número, >= 0, y su
 * tamaño en píxeles. Si el archivo no ha cambiado, el número es el de antes; un número nunca pasa a otra
 * imagen. Devuelve < 0 si no es un archivo local, no es una imagen válida o un lado pasa de 8192 píxeles.
 * Una ruta relativa parte de la carpeta del proceso. No necesita ventana. */
int32_t bp_image_load(const uint8_t *path, size_t len, uint32_t *out_w, uint32_t *out_h);
/* Dibuja encima de lo que haya. Para respetar el orden de una lista, usa BpDraw con BP_IMAGE_PAGE.
 * No hace nada si la imagen ya no está en la caché: hay que volver a cargarla. */
void bp_image_draw(int32_t image_id, float x, float y, float w, float h);
void bp_image_clear_cache(void);

/* Dibuja la lista y la entrega a la GPU, sin presentar. */
void bp_draw(const BpDraw *draws, size_t n, uint32_t clear);
void bp_present(void);
int32_t bp_snapshot(const uint8_t *path, size_t len);

#endif
