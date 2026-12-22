// Dobby, Linux'ta (GTK 3, X11 ya da XWayland): saydam iki pencere ve bir menü
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <X11/Xatom.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "beyin.h"
#include "dil.h"
#include "kedi.h"
#ifndef SURUM
#define SURUM "0.0.0"
#endif
enum { KEDI_EN = 520, KEDI_BOY = 424, KEDI_X = 260, KEDI_Y = 336, EV_EN = 672, EV_BOY = 432, EV_X = 336, EV_Y = 405, SAKLA = 14 };
#define KAPI -126.0
#define ENSE 152.0
#define KALP_X -126.0
#define KALP_Y -244.0

// ---- kareler ----
typedef struct { char *dosya; cairo_surface_t *resim; int kare, sutun, en, boy, px, py; double hiz; unsigned long kullanim; gboolean isteniyor; } Klip;
static GHashTable *hepsi; static GMutex kilit; static GAsyncQueue *istek; static unsigned long saatNo; static char *dizin; static char stil[48] = "gercekci/kazak", tarz[12] = "gercekci", kiyafet[12] = "kazak", kedim[24] = "";   // kedim boşsa Dobby
static Klip *bilgi(const char *ad, int yon) { char a[96]; Klip *k = NULL; if (yon < 0) { g_snprintf(a, sizeof a, "%s/%s_l", stil, ad); k = g_hash_table_lookup(hepsi, a); } if (!k) { g_snprintf(a, sizeof a, "%s/%s_r", stil, ad); k = g_hash_table_lookup(hepsi, a); } return k; }
static Klip *al(const char *ad, int yon) { Klip *k = bilgi(ad, yon); g_mutex_lock(&kilit); k->kullanim = ++saatNo; gboolean var = k->resim != NULL; if (!var && !k->isteniyor) { k->isteniyor = TRUE; g_async_queue_push(istek, k); } g_mutex_unlock(&kilit); return var ? k : NULL; }
static gpointer yukle(gpointer yok) {
  (void)yok; for (;;) { Klip *k = g_async_queue_pop(istek); cairo_surface_t *r = cairo_image_surface_create_from_png(k->dosya); if (cairo_surface_status(r)) g_error("Dobby: %s açılamadı", k->dosya);
    g_mutex_lock(&kilit); k->resim = r; k->isteniyor = FALSE; int say = 0; Klip *eski = NULL, *o; GHashTableIter i; g_hash_table_iter_init(&i, hepsi); while (g_hash_table_iter_next(&i, NULL, (gpointer *)&o)) if (o->resim) { say++; if (o != k && (!eski || o->kullanim < eski->kullanim)) eski = o; } if (say > SAKLA && eski) { cairo_surface_destroy(eski->resim); eski->resim = NULL; } g_mutex_unlock(&kilit); } return NULL;
}
static void listeyiOku(const char *yer, const char *kimlik) {   // kimlik: kişinin kendi kedisi; NULL: Dobby
  char *yol = g_build_filename(yer, "kareler.txt", NULL), *metin = NULL; if (!g_file_get_contents(yol, &metin, NULL, NULL)) { g_free(yol); return; } char **s = g_strsplit(metin, "\n", 0);
  for (int i = 0; s[i]; i++) { char **p = g_strsplit(s[i], " ", 0); if (g_strv_length(p) >= 11 && atoi(p[3]) > 0 && atoi(p[6]) > 0 && g_ascii_strtod(p[4], NULL) > 0) { Klip *k = g_new0(Klip, 1); k->kare = atoi(p[3]); k->hiz = g_ascii_strtod(p[4], NULL); k->sutun = atoi(p[6]); k->en = atoi(p[7]); k->boy = atoi(p[8]); k->px = atoi(p[9]); k->py = atoi(p[10]); k->dosya = g_strdup_printf("%s/%s/%s_%s.png", yer, p[0], p[1], p[2]); char *ad = kimlik ? g_strdup_printf("%s/%s/%s_%s", p[0], kimlik, p[1], p[2]) : g_strdup_printf("%s/%s_%s", p[0], p[1], p[2]); g_mutex_lock(&kilit); g_hash_table_replace(hepsi, ad, k); g_mutex_unlock(&kilit); } g_strfreev(p); }
  g_strfreev(s); g_free(metin); g_free(yol);
}
static void kedileriOku(void) { GPtrArray *a = kediler(); for (guint i = 0; i < a->len; i++) { Kedi *k = a->pdata[i]; char *y = kedi_yolu(k->kimlik); listeyiOku(y, k->kimlik); g_free(y); } g_ptr_array_free(a, TRUE); }
static void kareleriOku(void) { hepsi = g_hash_table_new(g_str_hash, g_str_equal); istek = g_async_queue_new(); listeyiOku(dizin, NULL); if (!g_hash_table_size(hepsi)) g_error("Dobby: %s içinde kareler bulunamadı", dizin); kedileriOku(); g_thread_new("kareler", yukle, NULL); }

// ---- sahne ----
typedef struct { GtkWidget *w; Klip *klip, *onceki; cairo_surface_t *resim, *oncekiResim; int no, oncekiNo, px, py, en, boy, x, y, isik; double gecis, olcek; gboolean ev, basili, tasiniyor, sekil; double bx, by; } Sahne;
static Beyin b; static Sahne kedi, ev; static double evX, evYeri = .80; static char boyut[8] = "kucuk"; static gboolean evVar = TRUE; static GtkWidget *menu, *mUyut, *mEv, *mGoster, *mAcilis, *mGuncelle, *mKediler, *mKiyafet; static GdkMonitor *ekran; static gint64 son; static gboolean ayarliyor;
static gboolean piksel(void) { return strcmp(tarz, "gercekci") != 0; }
static double kat(void) { return !strcmp(tarz, "pixelart") ? 240 / 72. : piksel() ? 4 : 1; }   // bir resim pikseli kaç birim
static void giydir(void) { char a[64]; g_snprintf(a, sizeof a, "gercekci/%s/stand_r", kiyafet); if (hepsi && !g_hash_table_contains(hepsi, a)) strcpy(kiyafet, "kazak"); g_snprintf(a, sizeof a, "gercekci/%s/stand_r", kedim); if (hepsi && *kedim && !g_hash_table_contains(hepsi, a)) *kedim = 0; g_snprintf(stil, sizeof stil, "%s/%s", tarz, *kedim ? kedim : kiyafet); }
static double olcek(void) { double s = !strcmp(boyut, "kucuk") ? .42 : !strcmp(boyut, "buyuk") ? .86 : .60; if (!piksel()) return s; double q = kat() * (kedi.w ? gtk_widget_get_scale_factor(kedi.w) : 1); return fmax(1, round(s * q)) / q; }   // piksel görünümlerinde her piksel ekranda tam sayıda nokta kaplar
static void unut(Sahne *s) { if (s->resim) cairo_surface_destroy(s->resim); if (s->oncekiResim) cairo_surface_destroy(s->oncekiResim); s->resim = s->oncekiResim = NULL; s->klip = s->onceki = NULL; s->gecis = 0; }
static void ciz(cairo_t *c, Sahne *s, Klip *k, cairo_surface_t *r, int n, double a) {
  if (!r) return; int st = n % k->sutun, l = n / k->sutun; cairo_save(c); double q = kat(); cairo_scale(c, s->olcek * q, s->olcek * q); double px = piksel() ? round(s->px / q) : s->px, py = piksel() ? round(s->py / q) : s->py; cairo_translate(c, px - k->px, py - k->py); cairo_rectangle(c, 0, 0, k->en, k->boy); cairo_clip(c);
  cairo_set_source_surface(c, r, -st * k->en, -l * k->boy); cairo_pattern_set_filter(cairo_get_source(c), piksel() ? CAIRO_FILTER_NEAREST : CAIRO_FILTER_GOOD); cairo_paint_with_alpha(c, a); cairo_restore(c);
}
static gboolean boya(GtkWidget *w, cairo_t *c, gpointer v) { (void)w; Sahne *s = v; cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_set_source_rgba(c, 0, 0, 0, 0); cairo_paint(c); cairo_set_operator(c, CAIRO_OPERATOR_OVER); if (s->onceki && s->gecis > 0) { ciz(c, s, s->onceki, s->oncekiResim, s->oncekiNo, 1); if (s->klip) ciz(c, s, s->klip, s->resim, s->no, 1 - s->gecis); } else if (s->klip) ciz(c, s, s->klip, s->resim, s->no, 1);
  if (s->ev && s->klip) {   // evin duvarında küçük bir tabela
    double o = s->olcek, x = (s->px + 144) * o, z = (s->py - 40) * o; cairo_text_extents_t t; cairo_font_extents_t f; const char *y = yaz("Dobby'nin anısına"); cairo_select_font_face(c, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL); cairo_set_font_size(c, fmax(7, 13.5 * o)); cairo_text_extents(c, y, &t); cairo_font_extents(c, &f); double w = t.x_advance + 12 * o, h = f.height + 3 * o;
    cairo_rectangle(c, x - w / 2, z - h / 2, w, h); cairo_set_source_rgb(c, .95, .92, .86); cairo_fill_preserve(c); cairo_set_source_rgb(c, .50, .41, .33); cairo_set_line_width(c, fmax(.7, 1.4 * o)); cairo_stroke(c); cairo_move_to(c, x - t.x_advance / 2, z + (f.ascent - f.descent) / 2); cairo_set_source_rgb(c, .27, .20, .15); cairo_show_text(c, y);
  }
  if (s->ev && s->isik && s->klip) {   // evin kalbindeki ışık: yeşil güncel, kırmızı yeni sürüm var
    double x = (s->px + KALP_X) * s->olcek, y = (s->py + KALP_Y) * s->olcek, r = fmax(2, 5.5 * s->olcek), k = s->isik == 2 ? 1 : .30, g = s->isik == 2 ? .27 : .85, m = s->isik == 2 ? .23 : .39;
    if (piksel()) { double p = s->olcek * kat(); cairo_set_source_rgb(c, k, g, m); cairo_rectangle(c, (floor(x / p) - 1) * p, (floor(y / p) - 1) * p, 3 * p, 3 * p); cairo_fill(c); } else { cairo_set_source_rgba(c, k, g, m, .35); cairo_arc(c, x, y, r * 1.8, 0, 2 * G_PI); cairo_fill(c); cairo_set_source_rgb(c, k, g, m); cairo_arc(c, x, y, r, 0, 2 * G_PI); cairo_fill(c); }
  } return TRUE; }
// Boş yerlere yapılan tıklamalar arkadaki pencereye gitsin.
static void tiklanir(Sahne *s) { if (!s->klip || s->basili) return; double o = s->olcek; int en = MAX(1, (int)ceil(s->en * o)), boy = MAX(1, (int)ceil(s->boy * o)); cairo_surface_t *m = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, en, boy); cairo_t *c = cairo_create(m); ciz(c, s, s->klip, s->resim, s->no, 1); cairo_destroy(c); cairo_region_t *r = gdk_cairo_region_create_from_surface(m); gtk_widget_input_shape_combine_region(s->w, r); cairo_region_destroy(r); cairo_surface_destroy(m); }
static void goster(Sahne *s, Klip *k, int n, double dt) {
  if (s->gecis > 0) { s->gecis -= dt / .16; gtk_widget_queue_draw(s->w); if (s->gecis <= 0) { cairo_surface_destroy(s->oncekiResim); s->oncekiResim = NULL; s->onceki = NULL; } }
  if (!k || (k == s->klip && n == s->no && s->resim == k->resim)) return;
  if (k != s->klip) { if (s->klip && !piksel() && !strstr(k->dosya, "/leap") && !strstr(k->dosya, "/land")) {   // zıplarken geçiş yok: çift görünür
    if (s->oncekiResim) cairo_surface_destroy(s->oncekiResim); s->oncekiResim = cairo_surface_reference(s->resim); s->onceki = s->klip; s->oncekiNo = s->no; s->gecis = 1; } s->klip = k; }
  if (s->resim != k->resim) { if (s->resim) cairo_surface_destroy(s->resim); s->resim = cairo_surface_reference(k->resim); } s->no = n; gtk_widget_queue_draw(s->w); s->sekil = TRUE;
}
static void yerlestir(Sahne *s, double x, double y) { double o = olcek(); int nx = (int)round(x - s->px * o), ny = (int)round(y - s->py * o); if (s->olcek != o) { s->olcek = o; gtk_window_resize(GTK_WINDOW(s->w), (int)ceil(s->en * o), (int)ceil(s->boy * o)); s->sekil = TRUE; } if (nx != s->x || ny != s->y) { s->x = nx; s->y = ny; gtk_window_move(GTK_WINDOW(s->w), nx, ny); } if (!gtk_widget_get_visible(s->w)) { gtk_widget_show(s->w); s->sekil = TRUE; } if (s->sekil && gtk_widget_get_realized(s->w)) { tiklanir(s); s->sekil = FALSE; } }

// ---- ayarlar ----
static char *ayarYolu(void) { return g_build_filename(g_get_user_config_dir(), "dobby", "ayarlar", NULL); }
static char *acilisYolu(void) { return g_build_filename(g_get_user_config_dir(), "autostart", "dobby.desktop", NULL); }
static gboolean acilistaGelir(void) { char *y = acilisYolu(); gboolean v = g_file_test(y, G_FILE_TEST_EXISTS); g_free(y); return v; }
static void acilistaGelsin(gboolean evet) { char *y = acilisYolu(), *d = g_path_get_dirname(y); if (!evet) unlink(y); else { char ben[4096]; ssize_t n = readlink("/proc/self/exe", ben, sizeof ben - 1); if (n > 0) { ben[n] = 0; g_mkdir_with_parents(d, 0755); char *m = g_strdup_printf("[Desktop Entry]\nType=Application\nName=Dobby\nComment=Masaüstünde yaşayan Dobby\nExec=\"%s\"\nX-GNOME-Autostart-enabled=true\n", ben); g_file_set_contents(y, m, -1, NULL); g_free(m); } } g_free(d); g_free(y); }
static void kaydet(void) { GKeyFile *f = g_key_file_new(); g_key_file_set_string(f, "dobby", "surum", SURUM); g_key_file_set_string(f, "dobby", "stil", tarz); g_key_file_set_string(f, "dobby", "kiyafet", kiyafet); g_key_file_set_string(f, "dobby", "kedi", kedim); g_key_file_set_string(f, "dobby", "boyut", boyut); g_key_file_set_boolean(f, "dobby", "ev", evVar); g_key_file_set_double(f, "dobby", "evYeri", evYeri); char *y = ayarYolu(), *d = g_path_get_dirname(y); g_mkdir_with_parents(d, 0755); g_key_file_save_to_file(f, y, NULL); g_free(d); g_free(y); g_key_file_free(f); }
static gboolean oku(void) { GKeyFile *f = g_key_file_new(); char *y = ayarYolu(); gboolean v = g_key_file_load_from_file(f, y, 0, NULL); if (v) { char *s = g_key_file_get_string(f, "dobby", "stil", NULL); if (s && (!strcmp(s, "piksel") || !strcmp(s, "pixelart"))) strcpy(tarz, s); g_free(s); s = g_key_file_get_string(f, "dobby", "kiyafet", NULL); if (s) g_strlcpy(kiyafet, s, sizeof kiyafet); g_free(s); s = g_key_file_get_string(f, "dobby", "kedi", NULL); if (s) g_strlcpy(kedim, s, sizeof kedim); g_free(s); s = g_key_file_get_string(f, "dobby", "boyut", NULL); if (s && (!strcmp(s, "buyuk") || (!strcmp(s, "orta") && g_key_file_has_key(f, "dobby", "surum", NULL)))) g_strlcpy(boyut, s, sizeof boyut); g_free(s);   /* 1.0'dan kalan orta boy küçüğe döner */ evVar = g_key_file_get_boolean(f, "dobby", "ev", NULL); evYeri = CLAMP(g_key_file_get_double(f, "dobby", "evYeri", NULL), 0, 1); } g_free(y); g_key_file_free(f); return v; }

// ---- zaman ----
static void olc(void) { GdkRectangle g, t; gdk_monitor_get_workarea(ekran, &g); gdk_monitor_get_geometry(ekran, &t); double s = olcek(); b.olcek = s; b.sol = g.x + 90 * s; b.sag = g.x + g.width - 90 * s; b.zemin = g.y + g.height; b.sarkabilir = t.y + t.height - b.zemin > 40 * s; double yari = EV_X * s; evX = fmax(g.x + yari, fmin(g.x + g.width - yari, g.x + evYeri * g.width)); b.kapi = fmax(b.sol, fmin(b.sag, evX + KAPI * s)); b.evVar = evVar; }
static gboolean tamEkran(void) {   // film veya oyun varken ortaya çıkmaz
  Display *d = gdk_x11_get_default_xdisplay(); Window kok = DefaultRootWindow(d), w = 0; Atom tur; int bicim; unsigned long n, kalan; unsigned char *v = NULL; gboolean evet = FALSE; gdk_x11_display_error_trap_push(gdk_display_get_default());
  if (!XGetWindowProperty(d, kok, XInternAtom(d, "_NET_ACTIVE_WINDOW", False), 0, 1, False, XA_WINDOW, &tur, &bicim, &n, &kalan, &v) && v) { if (n) w = *(Window *)v; XFree(v); } v = NULL;
  if (w && !XGetWindowProperty(d, w, XInternAtom(d, "_NET_WM_STATE", False), 0, 32, False, XA_ATOM, &tur, &bicim, &n, &kalan, &v) && v) { Atom f = XInternAtom(d, "_NET_WM_STATE_FULLSCREEN", False); for (unsigned long i = 0; i < n; i++) if (((Atom *)v)[i] == f) evet = TRUE; XFree(v); } gdk_x11_display_error_trap_pop_ignored(gdk_display_get_default()); return evet;
}
static gboolean tik(gpointer yok) {
  (void)yok; static int say; static gboolean gizli; gint64 su = g_get_monotonic_time(); double dt = CLAMP((su - son) / 1e6, 0, .1); son = su; if (++say % 40 == 0) { gizli = tamEkran(); if (!gizli && !gtk_widget_get_visible(menu)) { if (gtk_widget_get_visible(ev.w)) gdk_window_raise(gtk_widget_get_window(ev.w)); if (gtk_widget_get_visible(kedi.w)) gdk_window_raise(gtk_widget_get_window(kedi.w)); } }
  if (gizli) { gtk_widget_hide(kedi.w); gtk_widget_hide(ev.w); return TRUE; } olc(); int fx, fy; gdk_device_get_position(gdk_seat_get_pointer(gdk_display_get_default_seat(gdk_display_get_default())), NULL, &fx, &fy); b.fareVar = true; b.fareX = fx; b.fareY = fy; beyin_adim(&b, dt); bool ic = ev_klibi(b.klip);
  if (evVar || ic) { goster(&ev, al(ic ? b.klip : "house", 1), ic ? b.no : 0, dt); yerlestir(&ev, evX, b.zemin); } else gtk_widget_hide(ev.w);
  double gor = gtk_widget_get_opacity(kedi.w); if (ic) { if (gtk_widget_get_visible(kedi.w)) { gor -= dt / .22; if (gor <= 0) { gtk_widget_hide(kedi.w); unut(&kedi); gor = 0; } gtk_widget_set_opacity(kedi.w, gor); } } else { if (gor < 1) gtk_widget_set_opacity(kedi.w, fmin(1, gor + dt / .22));   /* kapıda birden kaybolmaz, birden belirmez */  goster(&kedi, al(b.klip, b.yon), b.no, dt); yerlestir(&kedi, b.x, b.y); } return TRUE;
}
// ---- güncelleme: GitHub'daki son sürümün numarasına bakar, istenirse kurulum betiğini yeniden çalıştırır ----
static char yeniSurum[24]; static gboolean istendi, kuruluyor;
static gboolean yeniVar(void) { int a[3] = {0}, y[3] = {0}; sscanf(SURUM, "%d.%d.%d", a, a + 1, a + 2); if (sscanf(yeniSurum, "%d.%d.%d", y, y + 1, y + 2) < 1) return FALSE; for (int i = 0; i < 3; i++) if (a[i] != y[i]) return y[i] > a[i]; return FALSE; }
static void soyle(const char *baslik, const char *ayrinti) { GtkWidget *d = gtk_message_dialog_new(NULL, 0, GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", yaz(baslik)); gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "%s", yaz(ayrinti)); gtk_window_set_title(GTK_WINDOW(d), "Dobby"); g_signal_connect(d, "response", G_CALLBACK(gtk_widget_destroy), NULL); gtk_widget_show(d); }
static void kurulamadi(GPid p, gint d, gpointer v) { (void)d; (void)v; g_spawn_close_pid(p); kuruluyor = FALSE; soyle("Güncellenemedi", "Dobby eski hâliyle duruyor. İnternet bağlantını kontrol edip tekrar dener misin?"); }   // başarılı olsaydı bu Dobby çoktan kapanmıştı
static void ayriOturum(gpointer v) { (void)v; setsid(); }
static void kur(void) {
  char *d = g_path_get_dirname(dizin), *b = g_build_filename(d, "kur.sh", NULL), *arg[] = {"bash", b, NULL}, **e = g_environ_unsetenv(g_get_environ(), "DOBBY_DENEME"); GPid p; kuruluyor = TRUE;
  if (g_spawn_async(NULL, arg, e, G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD | G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, ayriOturum, NULL, &p, NULL)) g_child_watch_add(p, kurulamadi, NULL); else kuruluyor = FALSE; g_strfreev(e); g_free(b); g_free(d);
}
static void surumGeldi(GObject *o, GAsyncResult *r, gpointer v) {
  (void)v; char *s = NULL; gboolean iyi = g_subprocess_communicate_utf8_finish(G_SUBPROCESS(o), r, &s, NULL, NULL) && g_subprocess_get_successful(G_SUBPROCESS(o)) && s; if (iyi) { g_strstrip(s); iyi = *s && strlen(s) < sizeof yeniSurum && strspn(s, "0123456789.") == strlen(s); }
  if (iyi) { strcpy(yeniSurum, s); ev.isik = yeniVar() ? 2 : 1; gtk_widget_queue_draw(ev.w); } g_free(s); if (!istendi) return; istendi = FALSE;   // evin kalbi: yeşil güncel, kırmızı yeni sürüm var
  if (yeniVar()) kur(); else if (iyi) { char *a = g_strdup_printf("%s " SURUM, yaz("En son sürüm sende:")); soyle("Dobby güncel", a); g_free(a); } else soyle("Güncellemeye bakılamadı", "İnternet bağlantını kontrol edip tekrar dener misin?");
}
static gboolean surumeBak(gpointer bir) { const char *k = g_getenv("DOBBY_KAYNAK"); char *u = g_strconcat(k ? k : "https://github.com/tamerpusat/Dobby/releases/latest/download", "/surum.txt", NULL); GSubprocess *s = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL, "curl", "-fsSL", "--max-time", "30", u, NULL); if (s) { g_subprocess_communicate_utf8_async(s, NULL, NULL, surumGeldi, NULL); g_object_unref(s); } g_free(u); return bir == NULL; }
// ---- fare ve menü ----
static gboolean bas(GtkWidget *w, GdkEventButton *e, gpointer v) { (void)w; Sahne *s = v; if (e->button == 3) { gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)e); return TRUE; } if (e->button != 1 || e->type != GDK_BUTTON_PRESS) return FALSE; s->basili = TRUE; s->tasiniyor = FALSE; s->bx = e->x_root; s->by = e->y_root; return TRUE; }
static gboolean oynat(GtkWidget *w, GdkEventMotion *e, gpointer v) { (void)w; Sahne *s = v; if (!s->basili) return FALSE; if (!s->tasiniyor && fabs(e->x_root - s->bx) + fabs(e->y_root - s->by) > 6) { s->tasiniyor = TRUE; if (!s->ev) beyin_tut(&b); } if (s->tasiniyor) { ekran = gdk_display_get_monitor_at_point(gdk_display_get_default(), (int)e->x_root, (int)e->y_root); if (s->ev) { GdkRectangle g; gdk_monitor_get_workarea(ekran, &g); evYeri = CLAMP((e->x_root - g.x) / g.width, 0, 1); } else { b.x = e->x_root; b.y = e->y_root + ENSE * olcek(); } } return TRUE; }
static gboolean birak(GtkWidget *w, GdkEventButton *e, gpointer v) { (void)w; Sahne *s = v; if (e->button != 1 || !s->basili) return FALSE; s->basili = FALSE; s->sekil = TRUE; if (s->tasiniyor) { if (s->ev) kaydet(); else { olc(); beyin_birak(&b); } } else if (s->ev && !beyin_evde(&b)) beyin_evine(&b); else beyin_sev(&b); return TRUE; }
static void yap(GtkWidget *w, gpointer v) {
  (void)w; const char *n = v; if (ayarliyor) return; if (!strcmp(n, "sev")) beyin_sev(&b); else if (!strcmp(n, "odul")) beyin_odul(&b); else if (!strcmp(n, "saldir")) beyin_saldir(&b); else if (!strcmp(n, "uyut")) { if (b.durus == UYUYOR) beyin_uyandir(&b); else beyin_uyut(&b); }
  else if (!strcmp(n, "evine")) { if (beyin_evde(&b)) beyin_cagir(&b); else { evVar = TRUE; b.evVar = true; kaydet(); beyin_evine(&b); } } else if (!strcmp(n, "goster")) { evVar = !evVar; if (!evVar) beyin_cagir(&b); kaydet(); } else if (!strcmp(n, "acilis")) acilistaGelsin(!acilistaGelir()); else if (!strcmp(n, "cik")) gtk_main_quit();
  else if (!strcmp(n, "gercekci") || !strcmp(n, "pixelart") || !strcmp(n, "piksel")) { strcpy(tarz, n); giydir(); unut(&kedi); unut(&ev); kaydet(); } else if (!strcmp(n, "kazak") || !strcmp(n, "cizgili") || !strcmp(n, "haki") || !strcmp(n, "orgu")) { strcpy(kiyafet, n); giydir(); unut(&kedi); unut(&ev); kaydet(); } else if (!strcmp(n, "yeniKedi")) kedi_ac(NULL); else if (!strcmp(n, "kediDene")) { kedi_ac(NULL); g_timeout_add(12000, kedi_dene, NULL); } else if (!strcmp(n, "guncelle")) { if (!kuruluyor) { istendi = TRUE; surumeBak(NULL); } } else { g_strlcpy(boyut, n, sizeof boyut); kaydet(); }
}
static GtkWidget *satir(GtkWidget *m, const char *ad, const char *ne, gboolean isaretli) { GtkWidget *i = isaretli ? gtk_check_menu_item_new_with_label(yaz(ad)) : gtk_menu_item_new_with_label(yaz(ad)); if (ne) g_signal_connect(i, "activate", G_CALLBACK(yap), (gpointer)ne); gtk_menu_shell_append(GTK_MENU_SHELL(m), i); return i; }
// ---- kediler: Dobby hep listenin başındadır ve silinemez ----
static void kediOl(const char *k) { g_strlcpy(kedim, k, sizeof kedim); giydir(); unut(&kedi); unut(&ev); kaydet(); beyin_selamla(&b); }
static void kediHazir(const char *k) { kedileriOku(); kediOl(k); }
static void kediSec(GtkWidget *w, gpointer v) { (void)v; if (!ayarliyor) kediOl(g_object_get_data(G_OBJECT(w), "kimlik")); }
static void kediYeni(GtkWidget *w, gpointer v) { (void)w; kedi_ac(v ? kedim : NULL); }
static void kediSil(GtkWidget *w, gpointer v) {
  (void)w; (void)v; Kedi *k = kedi_oku(kedim); if (!k) return; GtkWidget *d = gtk_message_dialog_new(NULL, 0, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE, "%s %s", k->ad, yaz("silinsin mi?")); gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "%s", yaz("Bu kedi ve çizimleri bilgisayardan silinir. Dobby kalır.")); gtk_dialog_add_buttons(GTK_DIALOG(d), yaz("Vazgeç"), GTK_RESPONSE_CANCEL, yaz("Sil"), GTK_RESPONSE_ACCEPT, NULL);
  if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) { kediOl(""); kedi_sil(k->kimlik); } gtk_widget_destroy(d); kedi_birak(k);
}
static GtkWidget *kediSatiri(const char *ad, const char *kimlik) { GtkWidget *i = gtk_check_menu_item_new_with_label(ad); gtk_check_menu_item_set_draw_as_radio(GTK_CHECK_MENU_ITEM(i), TRUE); gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(i), !strcmp(kimlik, kedim)); g_object_set_data_full(G_OBJECT(i), "kimlik", g_strdup(kimlik), g_free); g_signal_connect(i, "activate", G_CALLBACK(kediSec), NULL); gtk_menu_shell_append(GTK_MENU_SHELL(mKediler), i); return i; }
static void kediMenusu(void) {
  gtk_container_foreach(GTK_CONTAINER(mKediler), (GtkCallback)gtk_widget_destroy, NULL); kediSatiri("Dobby", ""); GPtrArray *a = kediler(); for (guint i = 0; i < a->len; i++) { Kedi *k = a->pdata[i]; kediSatiri(k->ad, k->kimlik); } g_ptr_array_free(a, TRUE); gtk_menu_shell_append(GTK_MENU_SHELL(mKediler), gtk_separator_menu_item_new());
  int y = kedi_yuzde(); char *t = y < 0 ? g_strdup(yaz("Yeni kedi…")) : g_strdup_printf("%s %%%d", yaz("Çiziliyor"), y); GtkWidget *i = gtk_menu_item_new_with_label(t); g_free(t); gtk_widget_set_sensitive(i, y < 0); g_signal_connect(i, "activate", G_CALLBACK(kediYeni), NULL); gtk_menu_shell_append(GTK_MENU_SHELL(mKediler), i);
  if (*kedim && y < 0) { i = gtk_menu_item_new_with_label(yaz("Düzenle…")); g_signal_connect(i, "activate", G_CALLBACK(kediYeni), kedim); gtk_menu_shell_append(GTK_MENU_SHELL(mKediler), i); i = gtk_menu_item_new_with_label(yaz("Sil…")); g_signal_connect(i, "activate", G_CALLBACK(kediSil), NULL); gtk_menu_shell_append(GTK_MENU_SHELL(mKediler), i); } gtk_widget_show_all(mKediler); gtk_widget_set_sensitive(mKiyafet, !*kedim);
}
static void acilirken(GtkWidget *w, gpointer v) { (void)w; (void)v; ayarliyor = TRUE; gtk_menu_item_set_label(GTK_MENU_ITEM(mUyut), yaz(b.durus == UYUYOR ? "Uyandır" : "Uyut")); gtk_menu_item_set_label(GTK_MENU_ITEM(mEv), yaz(beyin_evde(&b) ? "Evinden çağır" : "Evine gönder")); gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(mGoster), evVar); gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(mAcilis), acilistaGelir()); char *y = kuruluyor ? g_strdup(yaz("Güncelleniyor…")) : yeniVar() ? g_strdup_printf("%s  <span color=\"#FF453A\">●</span>  %s %s", yaz("Güncelle"), yeniSurum, yaz("hazır")) : g_strdup(yaz("Güncelle")); kediMenusu(); gtk_label_set_markup(GTK_LABEL(gtk_bin_get_child(GTK_BIN(mGuncelle))), y); g_free(y); ayarliyor = FALSE; }
static void menuYap(void) { menu = gtk_menu_new(); satir(menu, "Sev", "sev", 0); satir(menu, "Ödül ver", "odul", 0); satir(menu, "İmleci kovala", "saldir", 0); mUyut = satir(menu, "Uyut", "uyut", 0); mEv = satir(menu, "Evine gönder", "evine", 0); gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new()); GtkWidget *g = gtk_menu_new(), *o = gtk_menu_new(), *k = gtk_menu_new(); satir(k, "Renkli kazak", "kazak", 0); satir(k, "Çizgili yelek", "cizgili", 0); satir(k, "Haki yelek", "haki", 0); satir(k, "Annemin ördüğü", "orgu", 0); mKediler = gtk_menu_new(); gtk_menu_item_set_submenu(GTK_MENU_ITEM(satir(menu, "Kedi", NULL, 0)), mKediler); mKiyafet = satir(menu, "Kıyafet", NULL, 0); gtk_menu_item_set_submenu(GTK_MENU_ITEM(mKiyafet), k); satir(g, "Gerçekçi", "gercekci", 0); satir(g, "Pixel art", "pixelart", 0); satir(g, "Piksel", "piksel", 0); satir(o, "Küçük", "kucuk", 0); satir(o, "Orta", "orta", 0); satir(o, "Büyük", "buyuk", 0); gtk_menu_item_set_submenu(GTK_MENU_ITEM(satir(menu, "Görünüm", NULL, 0)), g); gtk_menu_item_set_submenu(GTK_MENU_ITEM(satir(menu, "Boyut", NULL, 0)), o); mGoster = satir(menu, "Evini göster", "goster", 1); mAcilis = satir(menu, "Bilgisayar açılınca gelsin", "acilis", 1); gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new()); mGuncelle = satir(menu, "Güncelle", "guncelle", 0); satir(menu, "Çıkış", "cik", 0); gtk_widget_show_all(menu); g_signal_connect(menu, "show", G_CALLBACK(acilirken), NULL); }
static void pencere(Sahne *s, gboolean evMi, int en, int boy, int px, int py) {
  s->ev = evMi; s->en = en; s->boy = boy; s->px = px; s->py = py; s->x = s->y = -99999; s->w = gtk_window_new(GTK_WINDOW_POPUP); gtk_window_set_title(GTK_WINDOW(s->w), evMi ? "Dobby'nin evi" : "Dobby"); GdkVisual *v = gdk_screen_get_rgba_visual(gtk_widget_get_screen(s->w)); if (v) gtk_widget_set_visual(s->w, v); else g_warning("Dobby: masaüstün saydam pencereleri desteklemiyor");
  gtk_widget_set_app_paintable(s->w, TRUE); gtk_window_set_accept_focus(GTK_WINDOW(s->w), FALSE); gtk_widget_add_events(s->w, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK); g_signal_connect(s->w, "draw", G_CALLBACK(boya), s); g_signal_connect(s->w, "button-press-event", G_CALLBACK(bas), s); g_signal_connect(s->w, "motion-notify-event", G_CALLBACK(oynat), s); g_signal_connect(s->w, "button-release-event", G_CALLBACK(birak), s);
}
static int kareSay(const char *k) { return bilgi(k, 1)->kare; }
static double kareHiz(const char *k) { return bilgi(k, 1)->hiz; }
static bool kareHazir(const char *k, int yon) { return al(k, yon) != NULL; }
static int saatKac(void) { time_t t = time(NULL); return localtime(&t)->tm_hour; }
static gboolean deneme(gpointer v) { yap(NULL, v); return FALSE; }
static void acildi(GApplication *a, gpointer v) {
  (void)v; if (kedi.w) return; g_application_hold(a); char ben[4096]; ssize_t n = readlink("/proc/self/exe", ben, sizeof ben - 1); ben[n > 0 ? n : 0] = 0; char *d = g_path_get_dirname(ben); dizin = g_build_filename(d, "kareler", NULL); kedi_cizer = g_build_filename(d, "kediyap", NULL); kedi_hazir = kediHazir; g_free(d); const gchar *const *dl = g_get_language_names(); dil_sec(dl[0]); if (!oku()) { acilistaGelsin(TRUE); kaydet(); } else if (acilistaGelir()) acilistaGelsin(TRUE); kareleriOku(); giydir();
  beyin_basla(&b, (unsigned)time(NULL)); b.kare = kareSay; b.hiz = kareHiz; b.hazir = kareHazir; b.saat = saatKac; ekran = gdk_display_get_primary_monitor(gdk_display_get_default()); if (!ekran) ekran = gdk_display_get_monitor(gdk_display_get_default(), 0); olc(); b.x = (b.sol + b.sag) / 2; b.y = b.zemin; pencere(&ev, TRUE, EV_EN, EV_BOY, EV_X, EV_Y); pencere(&kedi, FALSE, KEDI_EN, KEDI_BOY, KEDI_X, KEDI_Y); menuYap(); son = g_get_monotonic_time(); g_timeout_add(25, tik, NULL); const char *x = g_getenv("DOBBY_DENEME"); if (x) g_timeout_add(2000, deneme, (gpointer)x); else beyin_selamla(&b); g_timeout_add_seconds(x ? 1 : 10, surumeBak, GINT_TO_POINTER(1)); g_timeout_add_seconds(4 * 3600, surumeBak, NULL);
}
int main(int c, char **v) { gdk_set_allowed_backends("x11"); GtkApplication *a = gtk_application_new("io.github.tamerpusat.dobby", 0); g_signal_connect(a, "activate", G_CALLBACK(acildi), NULL); int r = g_application_run(G_APPLICATION(a), c, v); kedi_durdur(); return r; }
