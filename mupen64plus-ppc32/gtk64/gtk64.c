/*
 * GTK64 - Mupen64Plus-GTK2
 * A customizable launcher for Mupen64Plus using GTK2.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <gtk/gtk.h>
#include <gdk/gdkkeysyms.h>
#include <glib/gstdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "gtk64_logo.h"

#define GTK64_NAME    "Mupen64Plus-GTK2"
#define GTK64_VERSION "0.1"
#define GTK64_COMMENT "A customizable launcher for Mupen64Plus using GTK2."

extern char **environ;

/* ------------------------------------------------------------------------ */
/* Settings                                                                 */
/* ------------------------------------------------------------------------ */

typedef struct {
    /* Paths */
    gchar *exe;          /* mupen64plus executable */
    gchar *corelib;      /* optional: core library (--corelib) */
    gchar *plugindir;
    gchar *datadir;
    GPtrArray *romdirs;  /* gchar* */
    /* Emulation: 0 pure interpreter, 1 cached interpreter, 2 dynamic recompiler */
    gint emumode;
    /* Graphics */
    gboolean fullscreen;
    gchar *resolution;
    /* Plugins (file stem, "" = mupen64plus default) */
    gchar *video, *audio, *input, *rsp;
    /* Sound */
    gboolean sound_apply;
    gchar *sdl_driver;   /* "" = system default */
    gchar *resampler;
    gint primary_target, primary_size, secondary_size;
} Settings;

static Settings cfg;

static gchar *config_file(void)
{
    return g_build_filename(g_get_user_config_dir(), "gtk64", "gtk64.conf", NULL);
}

static gchar *log_file(void)
{
    return g_build_filename(g_get_user_config_dir(), "gtk64", "last-run.log", NULL);
}

static gchar *first_existing(const gchar *a, const gchar *b)
{
    if (a && g_file_test(a, G_FILE_TEST_EXISTS)) return g_strdup(a);
    if (b && g_file_test(b, G_FILE_TEST_EXISTS)) return g_strdup(b);
    return NULL;
}

/* Defaults: if GTK64 is installed next to mupen64plus (same bin/), use that tree */
static void settings_defaults(void)
{
    gchar *self = g_file_read_link("/proc/self/exe", NULL);
    gchar *bindir = self ? g_path_get_dirname(self) : g_strdup(".");
    gchar *prefix = g_path_get_dirname(bindir);
    gchar *exe = g_build_filename(bindir, "mupen64plus", NULL);
    gchar *lib1 = g_build_filename(prefix, "lib", "libmupen64plus.so.2", NULL);
    gchar *lib2 = g_build_filename(prefix, "lib", "libmupen64plus.so.2.0.0", NULL);
    gchar *plug = g_build_filename(prefix, "lib", "mupen64plus", NULL);
    gchar *data = g_build_filename(prefix, "share", "mupen64plus", NULL);

    memset(&cfg, 0, sizeof(cfg));
    if (g_file_test(exe, G_FILE_TEST_IS_EXECUTABLE)) {
        cfg.exe = g_strdup(exe);
        cfg.corelib = first_existing(lib1, lib2);
        cfg.plugindir = g_file_test(plug, G_FILE_TEST_IS_DIR) ? g_strdup(plug) : NULL;
        cfg.datadir = g_file_test(data, G_FILE_TEST_IS_DIR) ? g_strdup(data) : NULL;
    } else {
        gchar *p = g_find_program_in_path("mupen64plus");
        cfg.exe = p ? p : g_strdup("mupen64plus");
    }
    if (!cfg.corelib) cfg.corelib = g_strdup("");
    if (!cfg.plugindir) cfg.plugindir = g_strdup("");
    if (!cfg.datadir) cfg.datadir = g_strdup("");
    cfg.romdirs = g_ptr_array_new_with_free_func(g_free);
    cfg.emumode = 2;
    cfg.fullscreen = FALSE;
    cfg.resolution = g_strdup("640x480");
    cfg.video = g_strdup("mupen64plus-video-rice");
    cfg.audio = g_strdup("");
    cfg.input = g_strdup("");
    cfg.rsp = g_strdup("");
    cfg.sound_apply = TRUE;
    cfg.sdl_driver = g_strdup("alsa");
    cfg.resampler = g_strdup("trivial");
    cfg.primary_target = 8192;
    cfg.primary_size = 32768;
    cfg.secondary_size = 4096;

    g_free(self); g_free(bindir); g_free(prefix); g_free(exe);
    g_free(lib1); g_free(lib2); g_free(plug); g_free(data);
}

static void kf_str(GKeyFile *kf, const gchar *grp, const gchar *key, gchar **dst)
{
    gchar *v = g_key_file_get_string(kf, grp, key, NULL);
    if (v) { g_free(*dst); *dst = v; }
}
static void kf_int(GKeyFile *kf, const gchar *grp, const gchar *key, gint *dst)
{
    GError *e = NULL;
    gint v = g_key_file_get_integer(kf, grp, key, &e);
    if (!e) *dst = v; else g_error_free(e);
}
static void kf_bool(GKeyFile *kf, const gchar *grp, const gchar *key, gboolean *dst)
{
    GError *e = NULL;
    gboolean v = g_key_file_get_boolean(kf, grp, key, &e);
    if (!e) *dst = v; else g_error_free(e);
}

static void settings_load(void)
{
    gchar *fn = config_file();
    GKeyFile *kf = g_key_file_new();
    settings_defaults();
    if (g_key_file_load_from_file(kf, fn, G_KEY_FILE_NONE, NULL)) {
        gsize n = 0, i;
        gchar **dirs;
        kf_str(kf, "Paths", "Executable", &cfg.exe);
        kf_str(kf, "Paths", "CoreLibrary", &cfg.corelib);
        kf_str(kf, "Paths", "PluginDir", &cfg.plugindir);
        kf_str(kf, "Paths", "DataDir", &cfg.datadir);
        dirs = g_key_file_get_string_list(kf, "Paths", "RomDirs", &n, NULL);
        if (dirs) {
            for (i = 0; i < n; i++)
                if (dirs[i][0]) g_ptr_array_add(cfg.romdirs, g_strdup(dirs[i]));
            g_strfreev(dirs);
        }
        kf_int(kf, "Emulation", "Mode", &cfg.emumode);
        kf_bool(kf, "Graphics", "Fullscreen", &cfg.fullscreen);
        kf_str(kf, "Graphics", "Resolution", &cfg.resolution);
        kf_str(kf, "Plugins", "Video", &cfg.video);
        kf_str(kf, "Plugins", "Audio", &cfg.audio);
        kf_str(kf, "Plugins", "Input", &cfg.input);
        kf_str(kf, "Plugins", "RSP", &cfg.rsp);
        kf_bool(kf, "Sound", "Apply", &cfg.sound_apply);
        kf_str(kf, "Sound", "SDLAudioDriver", &cfg.sdl_driver);
        kf_str(kf, "Sound", "Resampler", &cfg.resampler);
        kf_int(kf, "Sound", "PrimaryBufferTarget", &cfg.primary_target);
        kf_int(kf, "Sound", "PrimaryBufferSize", &cfg.primary_size);
        kf_int(kf, "Sound", "SecondaryBufferSize", &cfg.secondary_size);
    }
    if (cfg.emumode < 0 || cfg.emumode > 2) cfg.emumode = 2;
    g_key_file_free(kf);
    g_free(fn);
}

static void settings_save(void)
{
    gchar *fn = config_file();
    gchar *dir = g_path_get_dirname(fn);
    GKeyFile *kf = g_key_file_new();
    gchar *data;
    gsize len;

    g_key_file_set_string(kf, "Paths", "Executable", cfg.exe);
    g_key_file_set_string(kf, "Paths", "CoreLibrary", cfg.corelib);
    g_key_file_set_string(kf, "Paths", "PluginDir", cfg.plugindir);
    g_key_file_set_string(kf, "Paths", "DataDir", cfg.datadir);
    g_key_file_set_string_list(kf, "Paths", "RomDirs",
                               (const gchar * const *)cfg.romdirs->pdata, cfg.romdirs->len);
    g_key_file_set_integer(kf, "Emulation", "Mode", cfg.emumode);
    g_key_file_set_boolean(kf, "Graphics", "Fullscreen", cfg.fullscreen);
    g_key_file_set_string(kf, "Graphics", "Resolution", cfg.resolution);
    g_key_file_set_string(kf, "Plugins", "Video", cfg.video);
    g_key_file_set_string(kf, "Plugins", "Audio", cfg.audio);
    g_key_file_set_string(kf, "Plugins", "Input", cfg.input);
    g_key_file_set_string(kf, "Plugins", "RSP", cfg.rsp);
    g_key_file_set_boolean(kf, "Sound", "Apply", cfg.sound_apply);
    g_key_file_set_string(kf, "Sound", "SDLAudioDriver", cfg.sdl_driver);
    g_key_file_set_string(kf, "Sound", "Resampler", cfg.resampler);
    g_key_file_set_integer(kf, "Sound", "PrimaryBufferTarget", cfg.primary_target);
    g_key_file_set_integer(kf, "Sound", "PrimaryBufferSize", cfg.primary_size);
    g_key_file_set_integer(kf, "Sound", "SecondaryBufferSize", cfg.secondary_size);

    g_mkdir_with_parents(dir, 0755);
    data = g_key_file_to_data(kf, &len, NULL);
    g_file_set_contents(fn, data, len, NULL);
    g_free(data);
    g_key_file_free(kf);
    g_free(dir);
    g_free(fn);
}

/* ------------------------------------------------------------------------ */
/* ROM list                                                                 */
/* ------------------------------------------------------------------------ */

enum { COL_NAME, COL_COUNTRY, COL_SIZE, COL_FILE, COL_PATH, COL_SIZE_BYTES, N_COLS };

static GtkWidget *main_window;
static GtkListStore *rom_store;
static GtkWidget *rom_view;
static GtkWidget *statusbar;
static guint status_ctx;
static GPid running_pid;

static void set_status(const gchar *fmt, ...) G_GNUC_PRINTF(1, 2);
static void set_status(const gchar *fmt, ...)
{
    va_list ap;
    gchar *msg;
    va_start(ap, fmt);
    msg = g_strdup_vprintf(fmt, ap);
    va_end(ap);
    gtk_statusbar_pop(GTK_STATUSBAR(statusbar), status_ctx);
    gtk_statusbar_push(GTK_STATUSBAR(statusbar), status_ctx, msg);
    g_free(msg);
}

static gboolean is_rom_name(const gchar *name)
{
    gchar *l = g_ascii_strdown(name, -1);
    gboolean r = g_str_has_suffix(l, ".z64") || g_str_has_suffix(l, ".n64") ||
                 g_str_has_suffix(l, ".v64") || g_str_has_suffix(l, ".rom") ||
                 g_str_has_suffix(l, ".zip");
    g_free(l);
    return r;
}

static const gchar *country_name(guchar c)
{
    switch (c) {
    case 'A': return "Asia";
    case 'B': return "Brazil";
    case 'C': return "China";
    case 'D': return "Germany";
    case 'E': return "USA";
    case 'F': return "France";
    case 'H': return "Netherlands";
    case 'I': return "Italy";
    case 'J': return "Japan";
    case 'K': return "Korea";
    case 'N': return "Canada";
    case 'P': case 'X': case 'Y': return "Europe";
    case 'S': return "Spain";
    case 'U': return "Australia";
    case 'W': return "Scandinavia";
    default:  return "";
    }
}

/* Reads the 64-byte header and brings it into big-endian (.z64) order.
   Returns FALSE for unknown formats (e.g. zip). */
static gboolean read_header(const gchar *path, guchar hdr[64])
{
    FILE *f = g_fopen(path, "rb");
    gsize n;
    int i;
    if (!f) return FALSE;
    n = fread(hdr, 1, 64, f);
    fclose(f);
    if (n != 64) return FALSE;
    if (hdr[0] == 0x80 && hdr[1] == 0x37 && hdr[2] == 0x12 && hdr[3] == 0x40)
        return TRUE;                                     /* .z64 */
    if (hdr[0] == 0x37 && hdr[1] == 0x80 && hdr[2] == 0x40 && hdr[3] == 0x12) {
        for (i = 0; i < 64; i += 2) {                    /* .v64: 16-bit swapped */
            guchar t = hdr[i]; hdr[i] = hdr[i + 1]; hdr[i + 1] = t;
        }
        return TRUE;
    }
    if (hdr[0] == 0x40 && hdr[1] == 0x12 && hdr[2] == 0x37 && hdr[3] == 0x80) {
        for (i = 0; i < 64; i += 4) {                    /* .n64: 32-bit swapped */
            guchar t0 = hdr[i], t1 = hdr[i + 1];
            hdr[i] = hdr[i + 3]; hdr[i + 1] = hdr[i + 2];
            hdr[i + 2] = t1; hdr[i + 3] = t0;
        }
        return TRUE;
    }
    return FALSE;
}

static gchar *rom_title(const guchar hdr[64])
{
    gchar raw[21];
    gchar *utf8;
    memcpy(raw, hdr + 0x20, 20);
    raw[20] = 0;
    g_strchomp(raw);
    utf8 = g_convert(raw, -1, "UTF-8", "SHIFT_JIS", NULL, NULL, NULL);
    if (!utf8 || !g_utf8_validate(utf8, -1, NULL)) {
        int i;
        g_free(utf8);
        utf8 = g_strdup(raw);
        for (i = 0; utf8[i]; i++)
            if ((guchar)utf8[i] < 0x20 || (guchar)utf8[i] > 0x7e) utf8[i] = '?';
    }
    return utf8;
}

/* GoodName lookup from <datadir>/mupen64plus.ini, keyed by "CRC1 CRC2" of the header */
static GHashTable *goodnames;

static void load_goodnames(void)
{
    gchar *fn, *text = NULL, **lines;
    gchar *good = NULL;
    int i;
    if (goodnames) g_hash_table_destroy(goodnames);
    goodnames = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    if (!cfg.datadir[0]) return;
    fn = g_build_filename(cfg.datadir, "mupen64plus.ini", NULL);
    if (g_file_get_contents(fn, &text, NULL, NULL)) {
        lines = g_strsplit(text, "\n", -1);
        for (i = 0; lines[i]; i++) {
            gchar *l = g_strstrip(lines[i]);
            if (l[0] == '[') { g_free(good); good = NULL; }
            else if (g_str_has_prefix(l, "GoodName=")) { g_free(good); good = g_strdup(l + 9); }
            else if (g_str_has_prefix(l, "CRC=") && good) {
                gchar *key = g_ascii_strup(l + 4, -1);
                const gchar *old = g_hash_table_lookup(goodnames, key);
                /* prefer verified good dumps "[!]" */
                if (!old || (!strstr(old, "[!]") && strstr(good, "[!]")))
                    g_hash_table_replace(goodnames, key, g_strdup(good));
                else
                    g_free(key);
            }
        }
        g_strfreev(lines);
    }
    g_free(good);
    g_free(text);
    g_free(fn);
}

static void add_rom(const gchar *path)
{
    guchar hdr[64];
    GtkTreeIter it;
    GStatBuf st;
    gchar *base = g_path_get_basename(path);
    gchar *title = NULL, *size;
    const gchar *country = "";

    if (g_stat(path, &st) != 0) { g_free(base); return; }
    if (read_header(path, hdr)) {
        gchar key[18];
        const gchar *good;
        g_snprintf(key, sizeof(key), "%02X%02X%02X%02X %02X%02X%02X%02X",
                   hdr[0x10], hdr[0x11], hdr[0x12], hdr[0x13],
                   hdr[0x14], hdr[0x15], hdr[0x16], hdr[0x17]);
        good = goodnames ? g_hash_table_lookup(goodnames, key) : NULL;
        title = good ? g_strdup(good) : rom_title(hdr);
        country = country_name(hdr[0x3e]);
    }
    if (!title || !title[0]) {
        g_free(title);
        title = g_strdup(base);
    }
    size = g_strdup_printf("%.1f MB", st.st_size / (1024.0 * 1024.0));
    gtk_list_store_append(rom_store, &it);
    gtk_list_store_set(rom_store, &it, COL_NAME, title, COL_COUNTRY, country,
                       COL_SIZE, size, COL_FILE, base, COL_PATH, path,
                       COL_SIZE_BYTES, (gint64)st.st_size, -1);
    g_free(title); g_free(size); g_free(base);
}

static void scan_dir(const gchar *dir, int depth)
{
    GDir *d = g_dir_open(dir, 0, NULL);
    const gchar *name;
    if (!d) return;
    while ((name = g_dir_read_name(d)) != NULL) {
        gchar *p = g_build_filename(dir, name, NULL);
        if (g_file_test(p, G_FILE_TEST_IS_DIR)) {
            if (depth < 3 && name[0] != '.') scan_dir(p, depth + 1);
        } else if (is_rom_name(name)) {
            add_rom(p);
        }
        g_free(p);
    }
    g_dir_close(d);
}

static void refresh_list(void)
{
    guint i;
    gint n;
    gtk_list_store_clear(rom_store);
    load_goodnames();
    for (i = 0; i < cfg.romdirs->len; i++)
        scan_dir(g_ptr_array_index(cfg.romdirs, i), 0);
    n = gtk_tree_model_iter_n_children(GTK_TREE_MODEL(rom_store), NULL);
    if (cfg.romdirs->len == 0)
        set_status("No ROM directories configured (File > Settings > Paths).");
    else
        set_status("%d ROM%s found.", n, n == 1 ? "" : "s");
}

/* ------------------------------------------------------------------------ */
/* Launching mupen64plus                                                    */
/* ------------------------------------------------------------------------ */

static void message(GtkMessageType type, const gchar *fmt, ...) G_GNUC_PRINTF(2, 3);
static void message(GtkMessageType type, const gchar *fmt, ...)
{
    va_list ap;
    gchar *msg;
    GtkWidget *dlg;
    va_start(ap, fmt);
    msg = g_strdup_vprintf(fmt, ap);
    va_end(ap);
    dlg = gtk_message_dialog_new(GTK_WINDOW(main_window), GTK_DIALOG_MODAL, type,
                                 GTK_BUTTONS_CLOSE, "%s", msg);
    gtk_window_set_title(GTK_WINDOW(dlg), "GTK64");
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    g_free(msg);
}

static int child_log_fd = -1;

static void child_setup(gpointer data)
{
    (void)data;
    if (child_log_fd >= 0) {
        dup2(child_log_fd, 1);
        dup2(child_log_fd, 2);
    }
}

static void child_exited(GPid pid, gint status, gpointer data)
{
    gchar *lf = log_file();
    (void)data;
    g_spawn_close_pid(pid);
    running_pid = 0;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
        set_status("Mupen64Plus finished. Log: %s", lf);
    else if (WIFEXITED(status))
        set_status("Mupen64Plus exited with code %d. See Help > Show Last Log.", WEXITSTATUS(status));
    else
        set_status("Mupen64Plus terminated by signal %d. See Help > Show Last Log.",
                   WIFSIGNALED(status) ? WTERMSIG(status) : 0);
    g_free(lf);
}

/* GLideN64 needs OpenGL 3.3 core; Mesa on r600 (Radeon HD 69xx) reports less
 * by default, so force the version for this plugin. */
static gboolean video_is_gliden64(void)
{
    gchar *l = g_ascii_strdown(cfg.video, -1);
    gboolean r = strstr(l, "gliden64") != NULL;
    g_free(l);
    return r;
}

static gchar **build_env(void)
{
    gchar **env = g_strdupv(environ);
    if (video_is_gliden64()) {
        env = g_environ_setenv(env, "MESA_GL_VERSION_OVERRIDE", "3.3", TRUE);
        env = g_environ_setenv(env, "MESA_GLSL_VERSION_OVERRIDE", "330", TRUE);
    }
    if (cfg.sound_apply && cfg.sdl_driver[0])
        env = g_environ_setenv(env, "SDL_AUDIODRIVER", cfg.sdl_driver, TRUE);
    if (cfg.corelib[0]) {
        gchar *libdir = g_path_get_dirname(cfg.corelib);
        const gchar *old = g_environ_getenv(env, "LD_LIBRARY_PATH");
        gchar *v = (old && old[0]) ? g_strconcat(libdir, ":", old, NULL) : g_strdup(libdir);
        env = g_environ_setenv(env, "LD_LIBRARY_PATH", v, TRUE);
        g_free(v);
        g_free(libdir);
    }
    return env;
}

static void add_arg(GPtrArray *a, const gchar *s) { g_ptr_array_add(a, g_strdup(s)); }
static void add_arg2(GPtrArray *a, const gchar *opt, const gchar *val)
{
    add_arg(a, opt);
    add_arg(a, val);
}

static gchar **build_argv(const gchar *rom)
{
    GPtrArray *a = g_ptr_array_new();
    gchar *s;
    add_arg(a, cfg.exe);
    if (cfg.corelib[0])   add_arg2(a, "--corelib", cfg.corelib);
    if (cfg.plugindir[0]) add_arg2(a, "--plugindir", cfg.plugindir);
    if (cfg.datadir[0])   add_arg2(a, "--datadir", cfg.datadir);
    s = g_strdup_printf("%d", cfg.emumode);
    add_arg2(a, "--emumode", s);
    g_free(s);
    add_arg(a, cfg.fullscreen ? "--fullscreen" : "--windowed");
    if (cfg.resolution[0]) add_arg2(a, "--resolution", cfg.resolution);
    if (cfg.video[0]) add_arg2(a, "--gfx", cfg.video);
    if (cfg.audio[0]) add_arg2(a, "--audio", cfg.audio);
    if (cfg.input[0]) add_arg2(a, "--input", cfg.input);
    if (cfg.rsp[0])   add_arg2(a, "--rsp", cfg.rsp);
    if (cfg.sound_apply) {
        s = g_strdup_printf("Audio-SDL[RESAMPLE]=%s", cfg.resampler);
        add_arg2(a, "--set", s); g_free(s);
        s = g_strdup_printf("Audio-SDL[PRIMARY_BUFFER_TARGET]=%d", cfg.primary_target);
        add_arg2(a, "--set", s); g_free(s);
        s = g_strdup_printf("Audio-SDL[PRIMARY_BUFFER_SIZE]=%d", cfg.primary_size);
        add_arg2(a, "--set", s); g_free(s);
        s = g_strdup_printf("Audio-SDL[SECONDARY_BUFFER_SIZE]=%d", cfg.secondary_size);
        add_arg2(a, "--set", s); g_free(s);
    }
    add_arg(a, rom);
    g_ptr_array_add(a, NULL);
    return (gchar **)g_ptr_array_free(a, FALSE);
}

static void launch_rom(const gchar *rom)
{
    gchar **argv, **env, *lf, *dir;
    GError *err = NULL;
    GPid pid;

    if (running_pid) {
        message(GTK_MESSAGE_INFO, "Mupen64Plus is already running.");
        return;
    }
    argv = build_argv(rom);
    env = build_env();
    lf = log_file();
    dir = g_path_get_dirname(lf);
    g_mkdir_with_parents(dir, 0755);
    child_log_fd = g_open(lf, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (child_log_fd >= 0) {
        /* first line of the log: the command line */
        gchar *q;
        int i;
        GString *c = g_string_new("");
        for (i = 0; env[i]; i++)
            if (g_str_has_prefix(env[i], "SDL_AUDIODRIVER=") ||
                g_str_has_prefix(env[i], "LD_LIBRARY_PATH=") ||
                g_str_has_prefix(env[i], "MESA_GL_VERSION_OVERRIDE=") ||
                g_str_has_prefix(env[i], "MESA_GLSL_VERSION_OVERRIDE="))
                g_string_append_printf(c, "%s ", env[i]);
        for (i = 0; argv[i]; i++) {
            q = g_shell_quote(argv[i]);
            g_string_append_printf(c, "%s%s", i ? " " : "", q);
            g_free(q);
        }
        g_string_append(c, "\n\n");
        if (write(child_log_fd, c->str, c->len) < 0) { /* ignore */ }
        g_string_free(c, TRUE);
    }
    if (g_spawn_async(NULL, argv, env, G_SPAWN_DO_NOT_REAP_CHILD | G_SPAWN_SEARCH_PATH,
                      child_setup, NULL, &pid, &err)) {
        gchar *base = g_path_get_basename(rom);
        running_pid = pid;
        g_child_watch_add(pid, child_exited, NULL);
        set_status("Running %s ...", base);
        g_free(base);
    } else {
        message(GTK_MESSAGE_ERROR, "Could not start Mupen64Plus:\n%s\n\n"
                "Check the executable in File > Settings > Paths.", err->message);
        g_error_free(err);
    }
    if (child_log_fd >= 0) { close(child_log_fd); child_log_fd = -1; }
    g_free(dir);
    g_free(lf);
    g_strfreev(env);
    g_strfreev(argv);
}

static void launch_selected(void)
{
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(rom_view));
    GtkTreeModel *model;
    GtkTreeIter it;
    gchar *path;
    if (!gtk_tree_selection_get_selected(sel, &model, &it)) {
        message(GTK_MESSAGE_INFO, "Please select a ROM first.");
        return;
    }
    gtk_tree_model_get(model, &it, COL_PATH, &path, -1);
    launch_rom(path);
    g_free(path);
}

/* ------------------------------------------------------------------------ */
/* Settings dialog                                                          */
/* ------------------------------------------------------------------------ */

typedef struct {
    GtkWidget *exe, *corelib, *plugindir, *datadir;
    GtkListStore *dirs;
    GtkWidget *dirview;
    GtkWidget *emu[3];
    GtkWidget *fullscreen, *resolution;
    GtkWidget *video, *audio, *input, *rsp;
    GtkWidget *sound_apply, *sdl_driver, *resampler;
    GtkWidget *ptarget, *psize, *ssize;
} SettingsDlg;

static GtkWidget *label_left(const gchar *text)
{
    GtkWidget *l = gtk_label_new(text);
    gtk_misc_set_alignment(GTK_MISC(l), 0.0, 0.5);
    return l;
}

typedef struct { GtkWidget *entry; GtkFileChooserAction action; const gchar *title; } BrowseInfo;

static void browse_clicked(GtkButton *b, gpointer data)
{
    BrowseInfo *bi = data;
    GtkWidget *dlg = gtk_file_chooser_dialog_new(bi->title,
        GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(b))), bi->action,
        GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_OPEN, GTK_RESPONSE_ACCEPT, NULL);
    const gchar *cur = gtk_entry_get_text(GTK_ENTRY(bi->entry));
    if (cur[0]) {
        if (bi->action == GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER)
            gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dlg), cur);
        else
            gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(dlg), cur);
    }
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gtk_entry_set_text(GTK_ENTRY(bi->entry), fn);
        g_free(fn);
    }
    gtk_widget_destroy(dlg);
}

/* row: label | entry | Browse... */
static GtkWidget *path_row(GtkWidget *table, int row, const gchar *label, const gchar *value,
                           GtkFileChooserAction action, const gchar *title)
{
    GtkWidget *entry = gtk_entry_new();
    GtkWidget *btn = gtk_button_new_with_label("Browse...");
    BrowseInfo *bi = g_new0(BrowseInfo, 1);
    bi->entry = entry; bi->action = action; bi->title = title;
    gtk_entry_set_text(GTK_ENTRY(entry), value ? value : "");
    g_signal_connect_data(btn, "clicked", G_CALLBACK(browse_clicked), bi,
                          (GClosureNotify)g_free, 0);
    gtk_table_attach(GTK_TABLE(table), label_left(label), 0, 1, row, row + 1, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), entry, 1, 2, row, row + 1, GTK_EXPAND | GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), btn, 2, 3, row, row + 1, GTK_FILL, 0, 4, 3);
    return entry;
}

static void romdir_add(GtkButton *b, gpointer data)
{
    SettingsDlg *d = data;
    GtkWidget *dlg = gtk_file_chooser_dialog_new("Add ROM Directory",
        GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(b))), GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_ADD, GTK_RESPONSE_ACCEPT, NULL);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        GtkTreeIter it;
        gtk_list_store_append(d->dirs, &it);
        gtk_list_store_set(d->dirs, &it, 0, fn, -1);
        g_free(fn);
    }
    gtk_widget_destroy(dlg);
}

static void romdir_remove(GtkButton *b, gpointer data)
{
    SettingsDlg *d = data;
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(d->dirview));
    GtkTreeIter it;
    (void)b;
    if (gtk_tree_selection_get_selected(sel, NULL, &it))
        gtk_list_store_remove(d->dirs, &it);
}

/* romdir entries can also be edited in place */
static void romdir_edited(GtkCellRendererText *r, gchar *path, gchar *text, gpointer data)
{
    SettingsDlg *d = data;
    GtkTreeIter it;
    (void)r;
    if (gtk_tree_model_get_iter_from_string(GTK_TREE_MODEL(d->dirs), &it, path))
        gtk_list_store_set(d->dirs, &it, 0, text, -1);
}

static gint cmp_strptr(gconstpointer a, gconstpointer b)
{
    return g_strcmp0(*(const gchar * const *)a, *(const gchar * const *)b);
}

/* fill a plugin combo from <plugindir>/mupen64plus-<type>-*.so */
static void fill_plugin_combo(GtkWidget *combo, const gchar *plugindir, const gchar *type,
                              const gchar *current)
{
    GtkTreeModel *m = gtk_combo_box_get_model(GTK_COMBO_BOX(combo));
    gchar *prefix = g_strdup_printf("mupen64plus-%s-", type);
    GPtrArray *names = g_ptr_array_new_with_free_func(g_free);
    GDir *dir = plugindir[0] ? g_dir_open(plugindir, 0, NULL) : NULL;
    const gchar *n;
    guint i;
    int active = 0, idx = 1;

    gtk_list_store_clear(GTK_LIST_STORE(m));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), "(Mupen64Plus default)");
    if (dir) {
        while ((n = g_dir_read_name(dir)) != NULL)
            if (g_str_has_prefix(n, prefix) && g_str_has_suffix(n, ".so"))
                g_ptr_array_add(names, g_strndup(n, strlen(n) - 3));
        g_dir_close(dir);
    }
    if (!strcmp(type, "audio")) g_ptr_array_add(names, g_strdup("dummy"));
    if (current[0]) {
        gboolean found = FALSE;
        for (i = 0; i < names->len; i++)
            if (!strcmp(g_ptr_array_index(names, i), current)) found = TRUE;
        if (!found) g_ptr_array_add(names, g_strdup(current));
    }
    g_ptr_array_sort(names, cmp_strptr);
    for (i = 0; i < names->len; i++, idx++) {
        const gchar *s = g_ptr_array_index(names, i);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), s);
        if (current[0] && !strcmp(s, current)) active = idx;
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), active);
    g_ptr_array_free(names, TRUE);
    g_free(prefix);
}

static gchar *combo_plugin_value(GtkWidget *combo)
{
    gint i = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
    if (i <= 0) return g_strdup("");
    return gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo));
}

static void plugindir_changed(GtkEditable *e, gpointer data)
{
    SettingsDlg *d = data;
    const gchar *dir = gtk_entry_get_text(GTK_ENTRY(e));
    gchar *v;
    v = combo_plugin_value(d->video); fill_plugin_combo(d->video, dir, "video", v); g_free(v);
    v = combo_plugin_value(d->audio); fill_plugin_combo(d->audio, dir, "audio", v); g_free(v);
    v = combo_plugin_value(d->input); fill_plugin_combo(d->input, dir, "input", v); g_free(v);
    v = combo_plugin_value(d->rsp);   fill_plugin_combo(d->rsp, dir, "rsp", v);     g_free(v);
}

static GtkWidget *combo_entry_with(const gchar * const *items, const gchar *current)
{
    GtkWidget *c = gtk_combo_box_text_new_with_entry();
    int i;
    for (i = 0; items[i]; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c), items[i]);
    gtk_entry_set_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(c))), current ? current : "");
    return c;
}

static const gchar *combo_entry_text(GtkWidget *c)
{
    return gtk_entry_get_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(c))));
}

static GtkWidget *page_box(GtkWidget *notebook, const gchar *title)
{
    GtkWidget *v = gtk_vbox_new(FALSE, 6);
    gtk_container_set_border_width(GTK_CONTAINER(v), 10);
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), v, gtk_label_new(title));
    return v;
}

static GtkWidget *spin(gint value, gint min, gint max, gint step)
{
    GtkWidget *s = gtk_spin_button_new_with_range(min, max, step);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s), value);
    return s;
}

static void sound_apply_toggled(GtkToggleButton *t, gpointer data)
{
    gtk_widget_set_sensitive(GTK_WIDGET(data), gtk_toggle_button_get_active(t));
}

static void settings_dialog(void)
{
    SettingsDlg d;
    GtkWidget *dlg, *nb, *page, *table, *frame, *sw, *hb, *vb, *btn, *w;
    GtkCellRenderer *r;
    GtkTreeIter it;
    GSList *group = NULL;
    guint i;
    static const gchar * const resolutions[] = {
        "640x480", "800x600", "1024x768", "1152x864", "1280x720", "1280x960",
        "1280x1024", "1366x768", "1440x900", "1600x1200", "1680x1050", "1920x1080", NULL };
    static const gchar * const drivers[] = { "", "alsa", "pulseaudio", "pipewire", "dsp", NULL };
    static const gchar * const resamplers[] = {
        "trivial", "speex-fixed-0", "speex-fixed-2", "speex-fixed-4", "speex-fixed-7",
        "speex-fixed-10", "src-zero-order-hold", "src-linear", "src-sinc-fastest",
        "src-sinc-medium-quality", "src-sinc-best-quality", NULL };
    static const gchar *emu_names[3] = { "Pure Interpreter", "Cached Interpreter", "Dynamic Recompiler" };

    memset(&d, 0, sizeof(d));
    dlg = gtk_dialog_new_with_buttons("Settings", GTK_WINDOW(main_window), GTK_DIALOG_MODAL,
                                      GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
                                      GTK_STOCK_SAVE, GTK_RESPONSE_ACCEPT, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 620, 420);
    nb = gtk_notebook_new();
    gtk_container_set_border_width(GTK_CONTAINER(nb), 6);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))), nb, TRUE, TRUE, 0);

    /* --- Paths --- */
    page = page_box(nb, "Paths");
    table = gtk_table_new(4, 3, FALSE);
    gtk_box_pack_start(GTK_BOX(page), table, FALSE, FALSE, 0);
    d.exe = path_row(table, 0, "Mupen64Plus executable:", cfg.exe,
                     GTK_FILE_CHOOSER_ACTION_OPEN, "Mupen64Plus executable");
    d.corelib = path_row(table, 1, "Core library (optional):", cfg.corelib,
                         GTK_FILE_CHOOSER_ACTION_OPEN, "Mupen64Plus core library");
    d.plugindir = path_row(table, 2, "Plugins directory:", cfg.plugindir,
                           GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER, "Plugins directory");
    d.datadir = path_row(table, 3, "Data directory:", cfg.datadir,
                         GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER, "Data directory");

    frame = gtk_frame_new("ROM Directories");
    gtk_box_pack_start(GTK_BOX(page), frame, TRUE, TRUE, 4);
    hb = gtk_hbox_new(FALSE, 6);
    gtk_container_set_border_width(GTK_CONTAINER(hb), 6);
    gtk_container_add(GTK_CONTAINER(frame), hb);
    d.dirs = gtk_list_store_new(1, G_TYPE_STRING);
    for (i = 0; i < cfg.romdirs->len; i++) {
        gtk_list_store_append(d.dirs, &it);
        gtk_list_store_set(d.dirs, &it, 0, g_ptr_array_index(cfg.romdirs, i), -1);
    }
    d.dirview = gtk_tree_view_new_with_model(GTK_TREE_MODEL(d.dirs));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(d.dirview), FALSE);
    r = gtk_cell_renderer_text_new();
    g_object_set(r, "editable", TRUE, NULL);
    g_signal_connect(r, "edited", G_CALLBACK(romdir_edited), &d);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(d.dirview), -1, "Directory", r,
                                                "text", 0, NULL);
    sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_IN);
    gtk_container_add(GTK_CONTAINER(sw), d.dirview);
    gtk_box_pack_start(GTK_BOX(hb), sw, TRUE, TRUE, 0);
    vb = gtk_vbox_new(FALSE, 4);
    gtk_box_pack_start(GTK_BOX(hb), vb, FALSE, FALSE, 0);
    btn = gtk_button_new_from_stock(GTK_STOCK_ADD);
    g_signal_connect(btn, "clicked", G_CALLBACK(romdir_add), &d);
    gtk_box_pack_start(GTK_BOX(vb), btn, FALSE, FALSE, 0);
    btn = gtk_button_new_from_stock(GTK_STOCK_REMOVE);
    g_signal_connect(btn, "clicked", G_CALLBACK(romdir_remove), &d);
    gtk_box_pack_start(GTK_BOX(vb), btn, FALSE, FALSE, 0);

    /* --- Emulation --- */
    page = page_box(nb, "Emulation");
    frame = gtk_frame_new("R4300 CPU emulator");
    gtk_box_pack_start(GTK_BOX(page), frame, FALSE, FALSE, 0);
    vb = gtk_vbox_new(FALSE, 4);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 8);
    gtk_container_add(GTK_CONTAINER(frame), vb);
    for (i = 0; i < 3; i++) {
        d.emu[i] = gtk_radio_button_new_with_label(group, emu_names[i]);
        group = gtk_radio_button_get_group(GTK_RADIO_BUTTON(d.emu[i]));
        gtk_box_pack_start(GTK_BOX(vb), d.emu[i], FALSE, FALSE, 0);
    }
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(d.emu[cfg.emumode]), TRUE);
    w = label_left("The Dynamic Recompiler needs a core built with PPC_DYNAREC=1.\n"
                   "Without it Mupen64Plus falls back to the Cached Interpreter.");
    gtk_box_pack_start(GTK_BOX(page), w, FALSE, FALSE, 6);

    /* --- Graphics --- */
    page = page_box(nb, "Graphics");
    d.fullscreen = gtk_check_button_new_with_label("Fullscreen");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(d.fullscreen), cfg.fullscreen);
    gtk_box_pack_start(GTK_BOX(page), d.fullscreen, FALSE, FALSE, 0);
    hb = gtk_hbox_new(FALSE, 6);
    gtk_box_pack_start(GTK_BOX(page), hb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hb), label_left("Resolution:"), FALSE, FALSE, 0);
    d.resolution = combo_entry_with(resolutions, cfg.resolution);
    gtk_box_pack_start(GTK_BOX(hb), d.resolution, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page),
        label_left("Size of the output window (or the screen mode in fullscreen), e.g. 800x600."),
        FALSE, FALSE, 6);

    /* --- Plugins --- */
    page = page_box(nb, "Plugins");
    table = gtk_table_new(4, 2, FALSE);
    gtk_box_pack_start(GTK_BOX(page), table, FALSE, FALSE, 0);
    d.video = gtk_combo_box_text_new();
    d.audio = gtk_combo_box_text_new();
    d.input = gtk_combo_box_text_new();
    d.rsp = gtk_combo_box_text_new();
    gtk_table_attach(GTK_TABLE(table), label_left("Video Plugin:"), 0, 1, 0, 1, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.video, 1, 2, 0, 1, GTK_EXPAND | GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), label_left("Audio Plugin:"), 0, 1, 1, 2, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.audio, 1, 2, 1, 2, GTK_EXPAND | GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), label_left("Input Plugin:"), 0, 1, 2, 3, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.input, 1, 2, 2, 3, GTK_EXPAND | GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), label_left("RSP Plugin:"), 0, 1, 3, 4, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.rsp, 1, 2, 3, 4, GTK_EXPAND | GTK_FILL, 0, 4, 3);
    fill_plugin_combo(d.video, cfg.plugindir, "video", cfg.video);
    fill_plugin_combo(d.audio, cfg.plugindir, "audio", cfg.audio);
    fill_plugin_combo(d.input, cfg.plugindir, "input", cfg.input);
    fill_plugin_combo(d.rsp, cfg.plugindir, "rsp", cfg.rsp);
    g_signal_connect(d.plugindir, "changed", G_CALLBACK(plugindir_changed), &d);
    gtk_box_pack_start(GTK_BOX(page),
        label_left("The lists show the plugins found in the Plugins directory (tab Paths).\n"
                   "With GLideN64, MESA_GL_VERSION_OVERRIDE=3.3 and\n"
                   "MESA_GLSL_VERSION_OVERRIDE=330 are set automatically."),
        FALSE, FALSE, 6);

    /* --- Sound --- */
    page = page_box(nb, "Sound");
    d.sound_apply = gtk_check_button_new_with_label("Pass these audio settings to Mupen64Plus");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(d.sound_apply), cfg.sound_apply);
    gtk_box_pack_start(GTK_BOX(page), d.sound_apply, FALSE, FALSE, 0);
    table = gtk_table_new(5, 2, FALSE);
    gtk_box_pack_start(GTK_BOX(page), table, FALSE, FALSE, 0);
    d.sdl_driver = combo_entry_with(drivers, cfg.sdl_driver);
    d.resampler = combo_entry_with(resamplers, cfg.resampler);
    d.ptarget = spin(cfg.primary_target, 256, 262144, 256);
    d.psize = spin(cfg.primary_size, 1024, 1048576, 1024);
    d.ssize = spin(cfg.secondary_size, 256, 65536, 256);
    gtk_table_attach(GTK_TABLE(table), label_left("SDL_AUDIODRIVER:"), 0, 1, 0, 1, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.sdl_driver, 1, 2, 0, 1, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), label_left("Resampler (RESAMPLE):"), 0, 1, 1, 2, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.resampler, 1, 2, 1, 2, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), label_left("PRIMARY_BUFFER_TARGET:"), 0, 1, 2, 3, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.ptarget, 1, 2, 2, 3, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), label_left("PRIMARY_BUFFER_SIZE:"), 0, 1, 3, 4, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.psize, 1, 2, 3, 4, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), label_left("SECONDARY_BUFFER_SIZE:"), 0, 1, 4, 5, GTK_FILL, 0, 4, 3);
    gtk_table_attach(GTK_TABLE(table), d.ssize, 1, 2, 4, 5, GTK_FILL, 0, 4, 3);
    gtk_widget_set_sensitive(table, cfg.sound_apply);
    g_signal_connect(d.sound_apply, "toggled", G_CALLBACK(sound_apply_toggled), table);
    gtk_box_pack_start(GTK_BOX(page),
        label_left("Empty SDL_AUDIODRIVER = system default. Use alsa against stuttering;\n"
                   "if the sound device is busy, try pulseaudio or pipewire.\n"
                   "Larger buffers reduce drop-outs but increase the audio latency."),
        FALSE, FALSE, 6);

    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gboolean ok;
        g_free(cfg.exe);       cfg.exe = g_strdup(gtk_entry_get_text(GTK_ENTRY(d.exe)));
        g_free(cfg.corelib);   cfg.corelib = g_strdup(gtk_entry_get_text(GTK_ENTRY(d.corelib)));
        g_free(cfg.plugindir); cfg.plugindir = g_strdup(gtk_entry_get_text(GTK_ENTRY(d.plugindir)));
        g_free(cfg.datadir);   cfg.datadir = g_strdup(gtk_entry_get_text(GTK_ENTRY(d.datadir)));
        g_strstrip(cfg.exe); g_strstrip(cfg.corelib); g_strstrip(cfg.plugindir); g_strstrip(cfg.datadir);
        g_ptr_array_set_size(cfg.romdirs, 0);
        for (ok = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(d.dirs), &it); ok;
             ok = gtk_tree_model_iter_next(GTK_TREE_MODEL(d.dirs), &it)) {
            gchar *s;
            gtk_tree_model_get(GTK_TREE_MODEL(d.dirs), &it, 0, &s, -1);
            g_strstrip(s);
            if (s[0]) g_ptr_array_add(cfg.romdirs, s); else g_free(s);
        }
        for (i = 0; i < 3; i++)
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(d.emu[i]))) cfg.emumode = i;
        cfg.fullscreen = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(d.fullscreen));
        g_free(cfg.resolution); cfg.resolution = g_strstrip(g_strdup(combo_entry_text(d.resolution)));
        g_free(cfg.video); cfg.video = combo_plugin_value(d.video);
        g_free(cfg.audio); cfg.audio = combo_plugin_value(d.audio);
        g_free(cfg.input); cfg.input = combo_plugin_value(d.input);
        g_free(cfg.rsp);   cfg.rsp = combo_plugin_value(d.rsp);
        cfg.sound_apply = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(d.sound_apply));
        g_free(cfg.sdl_driver); cfg.sdl_driver = g_strstrip(g_strdup(combo_entry_text(d.sdl_driver)));
        g_free(cfg.resampler);  cfg.resampler = g_strstrip(g_strdup(combo_entry_text(d.resampler)));
        if (!cfg.resampler[0]) { g_free(cfg.resampler); cfg.resampler = g_strdup("trivial"); }
        cfg.primary_target = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(d.ptarget));
        cfg.primary_size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(d.psize));
        cfg.secondary_size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(d.ssize));
        settings_save();
        refresh_list();
    }
    gtk_widget_destroy(dlg);
    g_object_unref(d.dirs);
}

/* ------------------------------------------------------------------------ */
/* Menu actions                                                             */
/* ------------------------------------------------------------------------ */

static void on_open_rom(GtkWidget *w, gpointer data)
{
    GtkWidget *dlg;
    GtkFileFilter *f;
    (void)w; (void)data;
    dlg = gtk_file_chooser_dialog_new("Open ROM", GTK_WINDOW(main_window),
        GTK_FILE_CHOOSER_ACTION_OPEN, GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
        GTK_STOCK_OPEN, GTK_RESPONSE_ACCEPT, NULL);
    f = gtk_file_filter_new();
    gtk_file_filter_set_name(f, "N64 ROMs (*.z64, *.n64, *.v64, *.rom, *.zip)");
    gtk_file_filter_add_pattern(f, "*.[zZ]64");
    gtk_file_filter_add_pattern(f, "*.[nN]64");
    gtk_file_filter_add_pattern(f, "*.[vV]64");
    gtk_file_filter_add_pattern(f, "*.[rR][oO][mM]");
    gtk_file_filter_add_pattern(f, "*.[zZ][iI][pP]");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg), f);
    f = gtk_file_filter_new();
    gtk_file_filter_set_name(f, "All files");
    gtk_file_filter_add_pattern(f, "*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg), f);
    if (cfg.romdirs->len)
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dlg), g_ptr_array_index(cfg.romdirs, 0));
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gtk_widget_destroy(dlg);
        launch_rom(fn);
        g_free(fn);
        return;
    }
    gtk_widget_destroy(dlg);
}

static void on_refresh(GtkWidget *w, gpointer data) { (void)w; (void)data; refresh_list(); }
static void on_settings(GtkWidget *w, gpointer data) { (void)w; (void)data; settings_dialog(); }
static void on_start(GtkWidget *w, gpointer data) { (void)w; (void)data; launch_selected(); }
static void on_quit(GtkWidget *w, gpointer data) { (void)w; (void)data; gtk_main_quit(); }

static void on_row_activated(GtkTreeView *v, GtkTreePath *p, GtkTreeViewColumn *c, gpointer data)
{
    (void)v; (void)p; (void)c; (void)data;
    launch_selected();
}

static void on_show_log(GtkWidget *w, gpointer data)
{
    gchar *lf = log_file(), *text = NULL;
    GtkWidget *dlg, *sw, *tv;
    (void)w; (void)data;
    if (!g_file_get_contents(lf, &text, NULL, NULL))
        text = g_strdup("No log yet. Start a ROM first.");
    if (!g_utf8_validate(text, -1, NULL)) {
        gchar *t = g_convert(text, -1, "UTF-8", "ISO-8859-1", NULL, NULL, NULL);
        g_free(text);
        text = t ? t : g_strdup("(log is not valid text)");
    }
    dlg = gtk_dialog_new_with_buttons("Last Mupen64Plus Log", GTK_WINDOW(main_window), 0,
                                      GTK_STOCK_CLOSE, GTK_RESPONSE_CLOSE, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 760, 480);
    tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), GTK_WRAP_CHAR);
    gtk_widget_modify_font(tv, pango_font_description_from_string("Monospace 9"));
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv)), text, -1);
    sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sw), tv);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))), sw, TRUE, TRUE, 0);
    gtk_widget_show_all(dlg);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    g_free(text);
    g_free(lf);
}

/* Logo embedded from gtk64.png, decoded once. */
static GdkPixbuf *logo_pixbuf(void)
{
    static GdkPixbuf *pb;
    if (!pb) {
        GdkPixbufLoader *ld = gdk_pixbuf_loader_new_with_type("png", NULL);
        if (ld && gdk_pixbuf_loader_write(ld, gtk64_logo_png, gtk64_logo_png_len, NULL) &&
            gdk_pixbuf_loader_close(ld, NULL)) {
            pb = gdk_pixbuf_loader_get_pixbuf(ld);
            if (pb) g_object_ref(pb);
        }
        if (ld) g_object_unref(ld);
    }
    return pb;
}

static GdkPixbuf *logo_scaled(int size)
{
    GdkPixbuf *pb = logo_pixbuf();
    return pb ? gdk_pixbuf_scale_simple(pb, size, size, GDK_INTERP_BILINEAR) : NULL;
}

static void on_about(GtkWidget *w, gpointer data)
{
    GtkWidget *dlg = gtk_about_dialog_new();
    GdkPixbuf *logo = logo_scaled(128);
    if (logo) {
        gtk_about_dialog_set_logo(GTK_ABOUT_DIALOG(dlg), logo);
        g_object_unref(logo);
    }
    (void)w; (void)data;
    gtk_window_set_title(GTK_WINDOW(dlg), "About GTK64");
    gtk_window_set_transient_for(GTK_WINDOW(dlg), GTK_WINDOW(main_window));
    gtk_about_dialog_set_program_name(GTK_ABOUT_DIALOG(dlg), GTK64_NAME);
    gtk_about_dialog_set_version(GTK_ABOUT_DIALOG(dlg), GTK64_VERSION);
    gtk_about_dialog_set_comments(GTK_ABOUT_DIALOG(dlg), GTK64_COMMENT);
    gtk_about_dialog_set_license(GTK_ABOUT_DIALOG(dlg),
        "This program is free software; you can redistribute it and/or modify it under the\n"
        "terms of the GNU General Public License as published by the Free Software\n"
        "Foundation; either version 2 of the License, or (at your option) any later version.");
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

/* ------------------------------------------------------------------------ */
/* Main window                                                              */
/* ------------------------------------------------------------------------ */

static GtkWidget *menu_item(GtkWidget *menu, const gchar *stock, const gchar *label,
                            GCallback cb, GtkAccelGroup *ag, guint key, GdkModifierType mods)
{
    GtkWidget *mi;
    if (stock) {
        mi = gtk_image_menu_item_new_with_mnemonic(label);
        gtk_image_menu_item_set_image(GTK_IMAGE_MENU_ITEM(mi),
                                      gtk_image_new_from_stock(stock, GTK_ICON_SIZE_MENU));
    } else {
        mi = gtk_menu_item_new_with_mnemonic(label);
    }
    if (key) gtk_widget_add_accelerator(mi, "activate", ag, key, mods, GTK_ACCEL_VISIBLE);
    g_signal_connect(mi, "activate", cb, NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
    return mi;
}

static GtkWidget *text_column(const gchar *title, int col, gboolean expand)
{
    GtkCellRenderer *r = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(title, r, "text", col, NULL);
    gtk_tree_view_column_set_resizable(c, TRUE);
    gtk_tree_view_column_set_sort_column_id(c, col == COL_SIZE ? COL_SIZE_BYTES : col);
    gtk_tree_view_column_set_expand(c, expand);
    if (expand) g_object_set(r, "ellipsize", PANGO_ELLIPSIZE_END, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(rom_view), c);
    return GTK_WIDGET(c);
}

int main(int argc, char **argv)
{
    GtkWidget *vbox, *menubar, *menu, *top, *sw, *hb, *btn;
    GtkAccelGroup *ag;

    gtk_init(&argc, &argv);
    settings_load();
    /* first start: write the defaults, so the file can also be edited by hand */
    {
        gchar *fn = config_file();
        if (!g_file_test(fn, G_FILE_TEST_EXISTS)) settings_save();
        g_free(fn);
    }

    {   /* application icon for all windows */
        GList *icons = NULL;
        static const int sizes[] = { 16, 32, 48, 64, 128 };
        unsigned i;
        for (i = 0; i < G_N_ELEMENTS(sizes); i++) {
            GdkPixbuf *pb = logo_scaled(sizes[i]);
            if (pb) icons = g_list_append(icons, pb);
        }
        if (icons) {
            gtk_window_set_default_icon_list(icons);
            g_list_foreach(icons, (GFunc)g_object_unref, NULL);
            g_list_free(icons);
        }
    }
    main_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(main_window), "GTK64");
    gtk_window_set_default_size(GTK_WINDOW(main_window), 760, 480);
    g_signal_connect(main_window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    ag = gtk_accel_group_new();
    gtk_window_add_accel_group(GTK_WINDOW(main_window), ag);

    vbox = gtk_vbox_new(FALSE, 0);
    gtk_container_add(GTK_CONTAINER(main_window), vbox);

    menubar = gtk_menu_bar_new();
    gtk_box_pack_start(GTK_BOX(vbox), menubar, FALSE, FALSE, 0);

    menu = gtk_menu_new();
    top = gtk_menu_item_new_with_mnemonic("_File");
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(top), menu);
    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), top);
    menu_item(menu, GTK_STOCK_OPEN, "_Open ROM ...", G_CALLBACK(on_open_rom), ag, GDK_o, GDK_CONTROL_MASK);
    menu_item(menu, GTK_STOCK_REFRESH, "_Refresh List", G_CALLBACK(on_refresh), ag, GDK_F5, 0);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    menu_item(menu, GTK_STOCK_PREFERENCES, "_Settings ...", G_CALLBACK(on_settings), ag, GDK_s, GDK_CONTROL_MASK);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    menu_item(menu, GTK_STOCK_QUIT, "_Quit", G_CALLBACK(on_quit), ag, GDK_q, GDK_CONTROL_MASK);

    menu = gtk_menu_new();
    top = gtk_menu_item_new_with_mnemonic("_Help");
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(top), menu);
    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), top);
    menu_item(menu, NULL, "Show _Last Log", G_CALLBACK(on_show_log), ag, 0, 0);
    menu_item(menu, GTK_STOCK_ABOUT, "_About GTK64", G_CALLBACK(on_about), ag, 0, 0);

    rom_store = gtk_list_store_new(N_COLS, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                                   G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT64);
    gtk_tree_sortable_set_sort_column_id(GTK_TREE_SORTABLE(rom_store), COL_NAME, GTK_SORT_ASCENDING);
    rom_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(rom_store));
    gtk_tree_view_set_rules_hint(GTK_TREE_VIEW(rom_view), TRUE);
    gtk_tree_view_set_search_column(GTK_TREE_VIEW(rom_view), COL_NAME);
    text_column("Name", COL_NAME, TRUE);
    text_column("Country", COL_COUNTRY, FALSE);
    text_column("Size", COL_SIZE, FALSE);
    text_column("File", COL_FILE, TRUE);
    g_signal_connect(rom_view, "row-activated", G_CALLBACK(on_row_activated), NULL);
    sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_IN);
    gtk_container_add(GTK_CONTAINER(sw), rom_view);
    gtk_container_set_border_width(GTK_CONTAINER(sw), 4);
    gtk_box_pack_start(GTK_BOX(vbox), sw, TRUE, TRUE, 0);

    hb = gtk_hbox_new(FALSE, 6);
    gtk_container_set_border_width(GTK_CONTAINER(hb), 4);
    gtk_box_pack_start(GTK_BOX(vbox), hb, FALSE, FALSE, 0);
    btn = gtk_button_new_with_mnemonic("_Start");
    gtk_button_set_image(GTK_BUTTON(btn), gtk_image_new_from_stock(GTK_STOCK_MEDIA_PLAY, GTK_ICON_SIZE_BUTTON));
    g_signal_connect(btn, "clicked", G_CALLBACK(on_start), NULL);
    gtk_box_pack_end(GTK_BOX(hb), btn, FALSE, FALSE, 0);
    btn = gtk_button_new_from_stock(GTK_STOCK_REFRESH);
    g_signal_connect(btn, "clicked", G_CALLBACK(on_refresh), NULL);
    gtk_box_pack_end(GTK_BOX(hb), btn, FALSE, FALSE, 0);

    statusbar = gtk_statusbar_new();
    status_ctx = gtk_statusbar_get_context_id(GTK_STATUSBAR(statusbar), "status");
    gtk_box_pack_start(GTK_BOX(vbox), statusbar, FALSE, FALSE, 0);

    gtk_widget_show_all(main_window);
    refresh_list();
    gtk_main();
    return 0;
}
