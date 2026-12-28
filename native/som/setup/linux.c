/* linux.c: the first launch's window on Linux (GTK 3), on a desktop or a Steam Deck; the work is setup.c.
 *
 *   1 the player's ROMs, each checked by MD5 as it is chosen
 *   2 the data made from them, with progress
 *   3 ready: the ROMs can be put away; the game can be added to the desktop's applications, where Steam's Add a Non-Steam Game finds it;
 *     Play
 *
 * After an update, or in a copy of the game unpacked in a new place, there is only 2, and the game starts by itself. The game's own window
 * comes after this one, in the same run of the program.
 *
 * GTK is the system's, and is loaded only here, by name: the game itself runs without it. */
#define G_DISABLE_CAST_CHECKS               /* (the checks would call GTK by its own names) */
#include <dlfcn.h>
#include <gtk/gtk.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "setup.h"

/* ---- GTK, by name ------------------------------------------------------------------------- */
#define GTK_NAMES(F) \
    F(gtk_init_check) F(gtk_window_new) F(gtk_window_set_title) F(gtk_window_set_default_size) F(gtk_window_set_icon_from_file) \
    F(gtk_window_set_position) F(gtk_window_present) F(gtk_offscreen_window_new) F(gtk_offscreen_window_get_pixbuf) F(gdk_pixbuf_save) \
    F(gtk_widget_show_all) F(gtk_widget_destroy) F(gtk_widget_set_sensitive) F(gtk_widget_get_sensitive) F(gtk_widget_set_margin_top) \
    F(gtk_widget_set_size_request) F(gtk_widget_set_can_default) F(gtk_widget_grab_default) F(gtk_widget_get_style_context) \
    F(gtk_widget_get_preferred_height_for_width) F(gtk_style_context_add_class) F(gtk_box_new) F(gtk_box_pack_start) F(gtk_box_pack_end) \
    F(gtk_container_add) F(gtk_container_set_border_width) F(gtk_scrolled_window_new) F(gtk_scrolled_window_set_policy) \
    F(gtk_scrolled_window_set_min_content_height) F(gdk_display_get_default) F(gdk_display_get_primary_monitor) \
    F(gdk_display_get_monitor) F(gdk_monitor_get_workarea) F(gtk_label_new) F(gtk_label_set_markup) F(gtk_label_set_text) \
    F(gtk_label_set_xalign) F(gtk_label_set_line_wrap) F(gtk_label_set_max_width_chars) F(gtk_label_set_width_chars) \
    F(gtk_label_set_ellipsize) F(gtk_label_set_selectable) F(gtk_button_new_with_mnemonic) F(gtk_button_new_with_label) \
    F(gtk_progress_bar_new) F(gtk_progress_bar_set_fraction) F(gtk_file_chooser_native_new) F(gtk_native_dialog_run) \
    F(gtk_file_chooser_get_filename) F(gtk_file_chooser_add_filter) F(gtk_file_filter_new) F(gtk_file_filter_set_name) \
    F(gtk_file_filter_add_pattern) F(gtk_message_dialog_new) F(gtk_message_dialog_format_secondary_text) F(gtk_dialog_run) \
    F(gtk_main_iteration_do) F(gtk_events_pending) F(g_signal_connect_data) F(g_object_unref) F(g_free) F(g_markup_printf_escaped) \
    F(g_idle_add) F(g_timeout_add) F(g_set_prgname)
#define DECLARE(f) static __typeof__(f) *p_##f;
GTK_NAMES(DECLARE)

static int gtk_there(void)
{
    void *h = dlopen("libgtk-3.so.0", RTLD_NOW | RTLD_GLOBAL);      /* (it brings GLib and GDK) */
    if (!h)
        return 0;
#define FIND(f) if (!(p_##f = (__typeof__(f) *)dlsym(h, #f))) { fprintf(stderr, "setup: GTK has no %s\n", #f); return 0; }
    GTK_NAMES(FIND)
    return 1;
}
#define gtk_init_check p_gtk_init_check
#define gtk_window_new p_gtk_window_new
#define gtk_window_set_title p_gtk_window_set_title
#define gtk_window_set_default_size p_gtk_window_set_default_size
#define gtk_window_set_icon_from_file p_gtk_window_set_icon_from_file
#define gtk_window_set_position p_gtk_window_set_position
#define gtk_window_present p_gtk_window_present
#define gtk_offscreen_window_new p_gtk_offscreen_window_new
#define gtk_offscreen_window_get_pixbuf p_gtk_offscreen_window_get_pixbuf
#define gdk_pixbuf_save p_gdk_pixbuf_save
#define gtk_widget_show_all p_gtk_widget_show_all
#define gtk_widget_destroy p_gtk_widget_destroy
#define gtk_widget_set_sensitive p_gtk_widget_set_sensitive
#define gtk_widget_get_sensitive p_gtk_widget_get_sensitive
#define gtk_widget_set_margin_top p_gtk_widget_set_margin_top
#define gtk_widget_set_size_request p_gtk_widget_set_size_request
#define gtk_widget_set_can_default p_gtk_widget_set_can_default
#define gtk_widget_grab_default p_gtk_widget_grab_default
#define gtk_widget_get_style_context p_gtk_widget_get_style_context
#define gtk_widget_get_preferred_height_for_width p_gtk_widget_get_preferred_height_for_width
#define gtk_style_context_add_class p_gtk_style_context_add_class
#define gtk_box_new p_gtk_box_new
#define gtk_box_pack_start p_gtk_box_pack_start
#define gtk_box_pack_end p_gtk_box_pack_end
#define gtk_container_add p_gtk_container_add
#define gtk_container_set_border_width p_gtk_container_set_border_width
#define gtk_scrolled_window_new p_gtk_scrolled_window_new
#define gtk_scrolled_window_set_policy p_gtk_scrolled_window_set_policy
#define gtk_scrolled_window_set_min_content_height p_gtk_scrolled_window_set_min_content_height
#define gdk_display_get_default p_gdk_display_get_default
#define gdk_display_get_primary_monitor p_gdk_display_get_primary_monitor
#define gdk_display_get_monitor p_gdk_display_get_monitor
#define gdk_monitor_get_workarea p_gdk_monitor_get_workarea
#define gtk_label_new p_gtk_label_new
#define gtk_label_set_markup p_gtk_label_set_markup
#define gtk_label_set_text p_gtk_label_set_text
#define gtk_label_set_xalign p_gtk_label_set_xalign
#define gtk_label_set_line_wrap p_gtk_label_set_line_wrap
#define gtk_label_set_max_width_chars p_gtk_label_set_max_width_chars
#define gtk_label_set_width_chars p_gtk_label_set_width_chars
#define gtk_label_set_ellipsize p_gtk_label_set_ellipsize
#define gtk_label_set_selectable p_gtk_label_set_selectable
#define gtk_button_new_with_mnemonic p_gtk_button_new_with_mnemonic
#define gtk_button_new_with_label p_gtk_button_new_with_label
#define gtk_progress_bar_new p_gtk_progress_bar_new
#define gtk_progress_bar_set_fraction p_gtk_progress_bar_set_fraction
#define gtk_file_chooser_native_new p_gtk_file_chooser_native_new
#define gtk_native_dialog_run p_gtk_native_dialog_run
#define gtk_file_chooser_get_filename p_gtk_file_chooser_get_filename
#define gtk_file_chooser_add_filter p_gtk_file_chooser_add_filter
#define gtk_file_filter_new p_gtk_file_filter_new
#define gtk_file_filter_set_name p_gtk_file_filter_set_name
#define gtk_file_filter_add_pattern p_gtk_file_filter_add_pattern
#define gtk_message_dialog_new p_gtk_message_dialog_new
#define gtk_message_dialog_format_secondary_text p_gtk_message_dialog_format_secondary_text
#define gtk_dialog_run p_gtk_dialog_run
#define gtk_main_iteration_do p_gtk_main_iteration_do
#define gtk_events_pending p_gtk_events_pending
#define g_signal_connect_data p_g_signal_connect_data
#define g_object_unref p_g_object_unref
#undef g_free
#define g_free p_g_free
#define g_markup_printf_escaped p_g_markup_printf_escaped
#define g_idle_add p_g_idle_add
#define g_timeout_add p_g_timeout_add
#define g_set_prgname p_g_set_prgname

enum { WIDTH = 640, BORDER = 24 };
static GtkWidget *s_win, *s_page, *s_scroll, *s_content, *s_bar, *s_status, *s_go, *s_cancel_btn, *s_line[SETUP_ROMS];
static int s_why, s_working, s_leaving, s_answer;       /* s_answer: -1 while it is open */
static char s_rom[SETUP_ROMS][SETUP_LONG];
static int s_ok[SETUP_ROMS], s_checking[SETUP_ROMS];
static volatile int s_cancel;
static char s_err[1024];
static int s_done;
static const char *s_snapshots;

/* ---- the folders ----------------------------------------------------------------------------- */
const char *setup_beside(void)
{
    static char here[SETUP_LONG];
    ssize_t k;
    char *s;
    if (here[0])
        return here;
    k = readlink("/proc/self/exe", here, sizeof here - 1);
    if (k <= 0)
        return NULL;
    here[k] = 0;
    if ((s = strrchr(here, '/')) != NULL)
        *s = 0;
    return here;
}

/* $XDG_DATA_HOME, or its place in the player's home */
static int data_home(char *out, size_t n)
{
    const char *data = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    if (data && data[0] == '/')
        snprintf(out, n, "%s", data);
    else if (home && home[0])
        snprintf(out, n, "%s/.local/share", home);
    else
        return 0;
    return 1;
}

const char *setup_home(void)
{
    static char dir[SETUP_LONG];
    char base[SETUP_LONG];
    const char *e = getenv("SOM_HOMEDIR");
    if (!dir[0] && e && e[0])
        snprintf(dir, sizeof dir, "%s", e);
    if (!dir[0]) {
        if (!data_home(base, sizeof base))
            return NULL;
        setup_join(dir, sizeof dir, base, SETUP_ID);
    }
    return dir;
}

int setup_old_saves(int i, char *out, size_t n)
{
    if (i == 0)
        setup_join(out, n, setup_beside(), "save");
    return i == 0;
}

void setup_use_saves(const char *dir) { setenv("PORT_SAVEDIR", dir, 1); }

/* ---- layout ------------------------------------------------------------------------------------- */
static void clear_page(void)
{
    if (s_page)
        gtk_widget_destroy(s_page);
    s_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(s_page), BORDER);
    gtk_container_add(GTK_CONTAINER(s_win), s_page);
    s_content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    s_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(s_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(s_scroll), s_content);
    gtk_box_pack_start(GTK_BOX(s_page), s_scroll, TRUE, TRUE, 0);
    s_bar = s_status = s_go = s_cancel_btn = NULL;
    memset(s_line, 0, sizeof s_line);
}

static gboolean snapshot(gpointer);

/* The window grows with the page, up to what the screen has room for: a Steam Deck's is 800 high. Past that the page scrolls, and the
 * buttons stay in sight. */
static void fit_page(void)
{
    enum { AROUND = 140 };                  /* our borders and buttons, and the window's title */
    GdkDisplay *d = gdk_display_get_default();
    GdkMonitor *m = gdk_display_get_primary_monitor(d);
    GdkRectangle room = { 0, 0, 0, 720 };
    int height;
    if (m || (m = gdk_display_get_monitor(d, 0)) != NULL)
        gdk_monitor_get_workarea(m, &room);
    gtk_widget_get_preferred_height_for_width(s_content, WIDTH - 2 * BORDER, NULL, &height);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(s_scroll), MAX(200, MIN(height, room.height - AROUND)));
}

static void show_page(void)
{
    gtk_widget_show_all(s_page);
    fit_page();
    gtk_widget_show_all(s_win);
    if (s_snapshots)
        g_timeout_add(400, snapshot, NULL);
}

static GtkWidget *label(const char *markup, int wrap)
{
    GtkWidget *l = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(l), markup);
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), wrap);
    gtk_label_set_max_width_chars(GTK_LABEL(l), 70);
    if (wrap)                               /* (else the window is made as high as the text would be at its narrowest) */
        gtk_label_set_width_chars(GTK_LABEL(l), 60);
    return l;
}

static void put(GtkWidget *w, int above)
{
    if (above)
        gtk_widget_set_margin_top(w, above);
    gtk_box_pack_start(GTK_BOX(s_content), w, FALSE, FALSE, 0);
}

static GtkWidget *say(const char *format, const char *s, int wrap, int above)
{
    char *m = g_markup_printf_escaped(format, s);
    GtkWidget *l = label(m, wrap);
    g_free(m);
    put(l, above);
    return l;
}
#define TITLE "<span size='x-large' weight='bold'>%s</span>"

static void path_line(const char *s)
{
    GtkWidget *l = say("<tt>%s</tt>", s, 0, 0);
    gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_selectable(GTK_LABEL(l), TRUE);
}

/* the buttons' row, at the bottom right; its buttons are added from the right */
static GtkWidget *buttons(void)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_end(GTK_BOX(s_page), row, FALSE, FALSE, 0);
    return row;
}

static GtkWidget *button(GtkWidget *row, const char *s, GCallback cb, int def)
{
    GtkWidget *b = gtk_button_new_with_mnemonic(s);
    g_signal_connect(b, "clicked", cb, NULL);
    gtk_box_pack_end(GTK_BOX(row), b, FALSE, FALSE, 0);
    if (def) {
        gtk_widget_set_can_default(b, TRUE);
        gtk_style_context_add_class(gtk_widget_get_style_context(b), "suggested-action");
        gtk_widget_grab_default(b);
    }
    return b;
}

static void thread(void *(*fn)(void *), void *arg, size_t stack)
{
    pthread_attr_t a;
    pthread_t t;
    pthread_attr_init(&a);
    if (stack)
        pthread_attr_setstacksize(&a, stack);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_create(&t, &a, fn, arg);
    pthread_attr_destroy(&a);
}

static void message(GtkMessageType type, const char *head, const char *body)
{
    GtkWidget *m = gtk_message_dialog_new(GTK_WINDOW(s_win), GTK_DIALOG_MODAL, type, GTK_BUTTONS_OK, "%s", head);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(m), "%s", body);
    gtk_dialog_run(GTK_DIALOG(m));
    gtk_widget_destroy(m);
}

static int asks(void) { return s_why == SETUP_ASK || s_why == SETUP_ADD; }

/* ---- 1: the ROMs ------------------------------------------------------------------------------------ */
static void work(void);

static int checking(void)
{
    int i, n = 0;
    for (i = 0; i < SETUP_ROMS; i++)
        n += s_checking[i];
    return n;
}

static void ready(void)
{
    if (s_go)
        gtk_widget_set_sensitive(s_go, !checking() && setup_can_go(s_why, s_ok));
}

static void show_line(int which, const setup_check *c)
{
    const char *name = strrchr(s_rom[which], '/') ? strrchr(s_rom[which], '/') + 1 : s_rom[which];
    char t[2048], *m;
    if (!s_line[which])
        return;
    setup_line(which, name[0] ? name : NULL, c, t, sizeof t);
    if (c)
        m = g_markup_printf_escaped("<tt><span foreground='%s'>%s</span></tt>", c->ok ? "#2a9d4a" : "#d03030", t);
    else
        m = g_markup_printf_escaped("<tt>%s</tt>", t);
    gtk_label_set_markup(GTK_LABEL(s_line[which]), m);
    g_free(m);
}

typedef struct check_job { int which; char path[SETUP_LONG]; setup_check c; } check_job;

static gboolean checked(gpointer p)
{
    check_job *j = p;
    s_checking[j->which]--;
    if (!strcmp(j->path, s_rom[j->which])) {    /* (else another was chosen since) */
        s_ok[j->which] = j->c.ok;
        show_line(j->which, &j->c);
        fit_page();                             /* (the line has grown) */
    }
    free(j);
    ready();
    return G_SOURCE_REMOVE;
}

static void *check_thread(void *p)
{
    check_job *j = p;
    setup_check_rom(j->which, j->path, &j->c);
    g_idle_add(checked, j);
    return NULL;
}

static void start_check(int which)
{
    check_job *j = calloc(1, sizeof *j);
    if (!j)
        return;
    j->which = which;
    snprintf(j->path, sizeof j->path, "%s", s_rom[which]);
    s_ok[which] = 0;
    s_checking[which]++;
    show_line(which, NULL);
    ready();
    thread(check_thread, j, 0);
}

static void on_pick(GtkButton *b, gpointer p)
{
    static const char *const pats[] = { "*.sfc", "*.smc", "*.SFC", "*.SMC" };
    int which = GPOINTER_TO_INT(p), i;
    GtkFileChooserNative *d = gtk_file_chooser_native_new("Choose your ROM", GTK_WINDOW(s_win), GTK_FILE_CHOOSER_ACTION_OPEN, "_Choose", "_Cancel");
    GtkFileFilter *f = gtk_file_filter_new(), *all = gtk_file_filter_new();
    (void)b;
    gtk_file_filter_set_name(f, "ROM (.sfc, .smc)");
    for (i = 0; i < 4; i++)
        gtk_file_filter_add_pattern(f, pats[i]);
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
    gtk_file_filter_set_name(all, "All files");
    gtk_file_filter_add_pattern(all, "*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), all);
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        if (path) {
            snprintf(s_rom[which], sizeof s_rom[which], "%s", path);
            g_free(path);
            start_check(which);
        }
    }
    g_object_unref(d);
}

static void on_play(void) { s_answer = 1; }

static void stop(void)
{
    s_cancel = 1;
    if (s_cancel_btn)
        gtk_widget_set_sensitive(s_cancel_btn, FALSE);
    if (s_status)
        gtk_label_set_text(GTK_LABEL(s_status), "Stopping...");
}

/* the window closed: a setup under way is stopped first, and cleans up after itself */
static void leave(void)
{
    if (s_working) {
        s_leaving = 1;
        stop();
    } else {
        s_answer = 0;
    }
}
static gboolean on_close(void) { leave(); return TRUE; }

static void page_ask(void)
{
    const int more = s_why == SETUP_ADD;
    GtkWidget *r;
    int i;
    if (!more)
        s_why = SETUP_ASK;
    clear_page();
    say(TITLE, more ? SETUP_ADD_TITLE : SETUP_ASK_TITLE, 0, 0);
    say("%s", more ? SETUP_ADD_TEXT : SETUP_ASK_TEXT, 1, 4);
    for (i = 0; i < SETUP_ROMS; i++) {
        GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        char *m = g_markup_printf_escaped("<b>%s</b>\n%s", setup_roms[i].title, setup_roms[i].adds);
        gtk_box_pack_start(GTK_BOX(h), label(m, 0), TRUE, TRUE, 0);
        g_free(m);
        if (!setup_have(i)) {
            GtkWidget *c = gtk_button_new_with_label("Choose..."), *up = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
            g_signal_connect(c, "clicked", G_CALLBACK(on_pick), GINT_TO_POINTER(i));
            gtk_box_pack_start(GTK_BOX(up), c, FALSE, FALSE, 0);
            gtk_box_pack_end(GTK_BOX(h), up, FALSE, FALSE, 0);
        }
        put(h, 8);
        say("<tt>" SETUP_WANTED_MD5 "%s</tt>", setup_roms[i].md5, 0, 0);
        s_line[i] = say("%s", "", 1, 0);
        show_line(i, NULL);
    }
    r = buttons();
    s_go = button(r, more ? "_Add" : "_Set Up", G_CALLBACK(work), 1);
    button(r, more ? "_Not Now" : "_Quit", more ? G_CALLBACK(on_play) : G_CALLBACK(leave), 0);
    for (i = 0; i < SETUP_ROMS; i++)
        if (s_rom[i][0])
            start_check(i);
    ready();
    show_page();
}

/* ---- 2: the data -------------------------------------------------------------------------------------- */
static pthread_mutex_t s_pm = PTHREAD_MUTEX_INITIALIZER;        /* over the three below */
static double s_fraction;
static char s_status_text[256];
static int s_queued;

static gboolean progressed(gpointer p)
{
    (void)p;
    pthread_mutex_lock(&s_pm);
    s_queued = 0;
    if (s_bar)
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(s_bar), s_fraction);
    if (s_status && !s_cancel)
        gtk_label_set_text(GTK_LABEL(s_status), s_status_text);
    pthread_mutex_unlock(&s_pm);
    return G_SOURCE_REMOVE;
}

static void progress(void *ctx, double f, const char *s)
{
    (void)ctx;
    pthread_mutex_lock(&s_pm);
    s_fraction = f;
    if (s)
        snprintf(s_status_text, sizeof s_status_text, "%s", s);
    if (!s_queued) {
        s_queued = 1;
        g_idle_add(progressed, NULL);
    }
    pthread_mutex_unlock(&s_pm);
}

static gboolean done(gpointer p);

static void *work_thread(void *p)
{
    const char *rom[SETUP_ROMS];
    int i;
    (void)p;
    for (i = 0; i < SETUP_ROMS; i++)
        rom[i] = s_ok[i] ? s_rom[i] : NULL;
    s_done = setup_work(s_why, rom, progress, NULL, &s_cancel, s_err, sizeof s_err);
    g_idle_add(done, NULL);
    return NULL;
}

static void work(void)
{
    s_cancel = 0;
    s_working = 1;
    clear_page();
    say(TITLE, asks() ? SETUP_WORK_TITLE : SETUP_AGAIN_TITLE, 0, 0);
    s_bar = gtk_progress_bar_new();
    put(s_bar, 20);
    s_status = say("%s", "Starting", 1, 4);
    if (asks())
        s_cancel_btn = button(buttons(), "_Cancel", G_CALLBACK(stop), 0);
    show_page();
    thread(work_thread, NULL, SETUP_STACK);
}

/* ---- 3: the result --------------------------------------------------------------------------------------- */
/* the game among the player's applications: a desktop entry for where this folder is */
static int add_apps(void)
{
    char base[SETUP_LONG], dir[SETUP_LONG], file[SETUP_LONG], exe[SETUP_LONG], quoted[2 * SETUP_LONG];
    const char *p;
    char *q = quoted;
    FILE *f;
    int ok;
    if (!data_home(base, sizeof base))
        return 0;
    setup_join(dir, sizeof dir, base, "applications");
    setup_join(file, sizeof file, dir, "secretofmana.desktop");
    setup_join(exe, sizeof exe, setup_beside(), "secretofmana");
    for (p = exe; *p; p++) {                    /* (as the entry's rules have it: once for the string, once for the quotes) */
        if (*p == '\\')
            *q++ = '\\', *q++ = '\\', *q++ = '\\';
        else if (strchr("\"`$", *p))
            *q++ = '\\', *q++ = '\\';
        else if (*p == '%')
            *q++ = '%';
        *q++ = *p;
        if (q > quoted + sizeof quoted - 8)
            return 0;
    }
    *q = 0;
    if (!setup_mkdirs(dir) || !(f = setup_fopen(file, "w")))
        return 0;
    fprintf(f, "[Desktop Entry]\nType=Application\nName=" SETUP_PRODUCT "\nExec=\"%s\"\nIcon=%s/icon.png\nCategories=Game;RolePlaying;\n"
               "Terminal=false\n", quoted, setup_beside());
    ok = !ferror(f);
    return (fclose(f) == 0) & ok;
}

static void on_add_apps(GtkButton *b)
{
    if (add_apps()) {
        message(GTK_MESSAGE_INFO, SETUP_PRODUCT " is in your applications",
                "Find it in your desktop's menu. In Steam: Games, Add a Non-Steam Game to My Library, then tick it.");
        gtk_widget_set_sensitive(GTK_WIDGET(b), FALSE);
    } else {
        message(GTK_MESSAGE_ERROR, "It could not be added to your applications", "Is your home folder writable?");
    }
}

static gboolean done(gpointer p)
{
    GtkWidget *r;
    (void)p;
    s_working = 0;
    if (s_leaving) {
        s_answer = 0;
    } else if (s_done && !asks()) {
        s_answer = 1;
    } else if (s_done) {
        const char *saves = setup_save_dir();
        clear_page();
        say(TITLE, SETUP_DONE_TITLE, 0, 0);
        say("<b>%s</b>", SETUP_DONE_TEXT, 1, 4);
        say("%s", SETUP_DATA_TEXT, 1, 8);
        path_line(setup_data_dir());
        say("%s", SETUP_SAVES_TEXT, 1, 8);
        path_line(saves ? saves : "");
        say("%s", SETUP_MORE_TEXT, 1, 8);
        say("%s", SETUP_KEYS_TEXT " F11 switches to full screen and back.", 1, 8);
        say("%s", "Add to Applications puts it in your desktop's menu, where Steam's Add a Non-Steam Game finds it (on a Steam Deck, it "
            "then plays in Game Mode).", 1, 8);
        r = buttons();
        button(r, "_Play", G_CALLBACK(on_play), 1);
        button(r, "_Add to Applications", G_CALLBACK(on_add_apps), 0);
        button(r, "_Quit", G_CALLBACK(leave), 0);
        show_page();
    } else if (s_cancel) {
        page_ask();
    } else {
        clear_page();
        say(TITLE, SETUP_FAIL_TITLE, 0, 0);
        say("<span foreground='#d03030'>%s</span>", s_err, 1, 4);
        r = buttons();
        button(r, asks() ? "_Back" : "_Choose ROMs", G_CALLBACK(page_ask), 1);
        button(r, "_Quit", G_CALLBACK(leave), 0);
        show_page();
    }
    return G_SOURCE_REMOVE;
}

/* ---- the window ---------------------------------------------------------------------------------------------- */
/* SOM_SNAPSHOT: the page to a file, then on */
static gboolean snapshot(gpointer p)
{
    static int n;
    char path[SETUP_LONG + 32];
    GdkPixbuf *pb;
    (void)p;
    if (checking())
        return G_SOURCE_CONTINUE;               /* (a file's line is to come) */
    if ((pb = gtk_offscreen_window_get_pixbuf(GTK_OFFSCREEN_WINDOW(s_win))) != NULL) {
        snprintf(path, sizeof path, "%s/page%02d.png", s_snapshots, ++n);
        gdk_pixbuf_save(pb, path, "png", NULL, NULL);
        g_object_unref(pb);
    }
    if (s_working)
        return G_SOURCE_REMOVE;
    if (s_go && gtk_widget_get_sensitive(s_go))
        work();
    else
        s_answer = 0;
    return G_SOURCE_REMOVE;
}

int host_setup(int why)
{
    char icon[SETUP_LONG];
    int i;
    if (!gtk_there() || !gtk_init_check(NULL, NULL)) {
        if (why == SETUP_UPDATE || why == SETUP_TAKE)       /* (nothing to ask for) */
            return setup_plain(why);
        fprintf(stderr, "The first launch asks for your ROMs in a window, which needs a display and GTK 3. Install your system's package for "
                        "it (libgtk-3-0, gtk3) and start the game again.\n");
        return why == SETUP_ADD;
    }
    g_set_prgname("secretofmana");
    for (i = 0; i < SETUP_ROMS; i++)
        snprintf(s_rom[i], sizeof s_rom[i], "%s", setup_given[i]);
    s_snapshots = getenv("SOM_SNAPSHOT");
    s_win = s_snapshots ? gtk_offscreen_window_new() : gtk_window_new(GTK_WINDOW_TOPLEVEL);
    if (s_snapshots) {
        gtk_widget_set_size_request(s_win, WIDTH, 560);
    } else {
        gtk_window_set_title(GTK_WINDOW(s_win), SETUP_PRODUCT);
        gtk_window_set_default_size(GTK_WINDOW(s_win), WIDTH, 560);
        gtk_window_set_position(GTK_WINDOW(s_win), GTK_WIN_POS_CENTER);
        setup_join(icon, sizeof icon, setup_beside(), "icon.png");
        gtk_window_set_icon_from_file(GTK_WINDOW(s_win), icon, NULL);
    }
    g_signal_connect(s_win, "delete-event", G_CALLBACK(on_close), NULL);
    s_answer = -1;
    s_why = why;
    if (asks())
        page_ask();
    else
        work();
    if (!s_snapshots)
        gtk_window_present(GTK_WINDOW(s_win));
    while (s_answer < 0)
        gtk_main_iteration_do(TRUE);
    gtk_widget_destroy(s_win);
    while (gtk_events_pending())                /* (it goes from the screen before the game's comes) */
        gtk_main_iteration_do(FALSE);
    return s_answer;
}
