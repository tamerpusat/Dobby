// Dobby, Mac'te: saydam iki pencere (kendisi ve evi), menü çubuğunda bir pati.
// ARC kullanılmaz; nesnelerin hepsi uygulama açık kaldıkça yaşar.
#import <AppKit/AppKit.h>
#include <math.h>
#include "beyin.h"
#import "kedi.h"
#include <spawn.h>
#include <sys/wait.h>
#include <fcntl.h>
extern char **environ;
#ifdef GNUSTEP
#define USTUNE NSCompositeSourceOver
#define CERCEVESIZ NSBorderlessWindowMask
#define CERCEVESIZ_PANEL NSBorderlessWindowMask
#else
#define USTUNE NSCompositingOperationSourceOver
#define CERCEVESIZ NSWindowStyleMaskBorderless
#define CERCEVESIZ_PANEL (NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel)
#endif
enum { KEDI_EN = 520, KEDI_BOY = 424, KEDI_X = 260, KEDI_Y = 336, EV_EN = 672, EV_BOY = 432, EV_X = 336, EV_Y = 405 };
#define KAPI -126.0     // kapının evin ortasına uzaklığı
#define KALP_X -126.0   // evin kalbi
#define KALP_Y -244.0
#define ENSE 152.0      // tutulduğu yer
#define SAKLA 14        // bellekte duran en çok hareket

// ---- kareler ----
@interface Klip : NSObject { @public NSImage *resim; int kare, sutun, en, boy, px, py; double hiz; unsigned long kullanim; BOOL isteniyor, tunek; NSString *dosya; } @end
@implementation Klip @end

@interface Kareler : NSObject { NSMutableDictionary *hepsi; NSCondition *kilit; NSMutableArray *istek; unsigned long saat; @public NSString *stil; }
- (Klip *)bilgi:(const char *)ad yon:(int)yon; - (Klip *)al:(const char *)ad yon:(int)yon; - (BOOL)var:(NSString *)kiyafet; - (BOOL)cizili:(NSString *)t kiyafet:(NSString *)k; - (void)kedileriOku; @end
@implementation Kareler
- (id)init {
  if (!(self = [super init])) return nil; hepsi = [NSMutableDictionary new]; istek = [NSMutableArray new]; kilit = [NSCondition new];
  NSString *yol = [[NSBundle mainBundle] pathForResource:@"kareler" ofType:@"txt" inDirectory:@"kareler"], *metin = [NSString stringWithContentsOfFile:yol encoding:NSUTF8StringEncoding error:NULL];
  [self listeyiOku:metin yer:nil]; [self kedileriOku];
  if (![hepsi count]) { NSLog(@"Dobby: kareler bulunamadı"); exit(1); }
  [NSThread detachNewThreadSelector:@selector(yukle:) toTarget:self withObject:nil]; return self;
}
- (void)listeyiOku:(NSString *)metin yer:(NSString *)yer {   // yer: kişinin kendi kedisinin klasörü; nil: Dobby
  for (NSString *satir in [metin componentsSeparatedByString:@"\n"]) {   // stil klip yön kare hız döngü sütun en boy px py
    NSArray *p = [satir componentsSeparatedByString:@" "]; if ([p count] < 11) continue; Klip *k = [Klip new]; k->kare = [[p objectAtIndex:3] intValue]; k->hiz = [[p objectAtIndex:4] doubleValue]; k->sutun = [[p objectAtIndex:6] intValue]; k->en = [[p objectAtIndex:7] intValue]; k->boy = [[p objectAtIndex:8] intValue]; k->px = [[p objectAtIndex:9] intValue]; k->py = [[p objectAtIndex:10] intValue]; if (k->kare < 1 || k->hiz <= 0 || k->sutun < 1) continue;
    k->tunek = pencere_klibi([[p objectAtIndex:1] UTF8String]) || [[p objectAtIndex:1] isEqual:@"wup"];
    NSString *st = yer ? [NSString stringWithFormat:@"%@/%@", [p objectAtIndex:0], [yer lastPathComponent]] : [p objectAtIndex:0], *kok = yer ? [yer stringByAppendingPathComponent:[p objectAtIndex:0]] : [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:[@"kareler" stringByAppendingPathComponent:[p objectAtIndex:0]]];
    k->dosya = [[kok stringByAppendingPathComponent:[NSString stringWithFormat:@"%@_%@.png", [p objectAtIndex:1], [p objectAtIndex:2]]] retain]; [kilit lock]; [hepsi setObject:k forKey:[NSString stringWithFormat:@"%@/%@_%@", st, [p objectAtIndex:1], [p objectAtIndex:2]]]; [kilit unlock];
  }
}
- (void)kedileriOku { for (NSString *k in [Kediler hepsi]) [self listeyiOku:[NSString stringWithContentsOfFile:[[Kediler yolu:k] stringByAppendingPathComponent:@"kareler.txt"] encoding:NSUTF8StringEncoding error:NULL] yer:[Kediler yolu:k]]; }
- (BOOL)cizili:(NSString *)t kiyafet:(NSString *)k { return k && [hepsi objectForKey:[NSString stringWithFormat:@"%@/%@/stand_r", t, k]] != nil; }
- (BOOL)var:(NSString *)kiyafet { return [self cizili:@"gercekci" kiyafet:kiyafet]; }
- (Klip *)bilgi:(const char *)ad yon:(int)yon { Klip *k = yon < 0 ? [hepsi objectForKey:[NSString stringWithFormat:@"%@/%s_l", stil, ad]] : nil; return k ? k : [hepsi objectForKey:[NSString stringWithFormat:@"%@/%s_r", stil, ad]]; }
// Hazırsa verir; değilse arka planda yüklenmesini ister ve nil döner.
- (Klip *)al:(const char *)ad yon:(int)yon { Klip *k = [self bilgi:ad yon:yon]; if (!k) return nil; [kilit lock]; k->kullanim = ++saat; BOOL var = k->resim != nil; if (!var && !k->isteniyor) { k->isteniyor = YES; [istek addObject:k]; [kilit signal]; } [kilit unlock]; return var ? k : nil; }
- (void)yukle:(id)yok {
  (void)yok; for (;;) { NSAutoreleasePool *havuz = [NSAutoreleasePool new]; [kilit lock]; while (![istek count]) [kilit wait]; Klip *k = [istek objectAtIndex:0]; [istek removeObjectAtIndex:0]; [kilit unlock];
    NSString *yol = k->dosya; NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithData:[NSData dataWithContentsOfFile:yol]]; NSImage *r = nil;
    if (rep) { NSSize b = NSMakeSize([rep pixelsWide], [rep pixelsHigh]); [rep setSize:b]; (void)[rep bitmapData]; r = [[NSImage alloc] initWithSize:b]; [r addRepresentation:rep]; [rep release]; }
    [kilit lock]; k->resim = r; k->isteniyor = NO; int say = 0; Klip *eski = nil; for (Klip *o in [hepsi objectEnumerator]) if (o->resim) { say++; if (o != k && (!eski || o->kullanim < eski->kullanim)) eski = o; } if (say > SAKLA && eski) { [eski->resim autorelease]; eski->resim = nil; } [kilit unlock]; [havuz release]; }
}
@end

// ---- sahne: tek bir kareyi çizer, hareketler arasında yumuşak geçer ----
@class Uygulama;
@interface Sahne : NSView { Klip *klip, *onceki, *taban; NSImage *resim, *oncekiResim, *tabanResim; int no, oncekiNo; double gecis; NSPoint basildi; BOOL basili, tasiniyor; @public double olcek; int px, py, isik; double kat; BOOL piksel, evMi; Uygulama *sahip; }   // kat: bir resim pikseli kaç birim
- (void)goster:(Klip *)k kare:(int)n sure:(double)dt; - (void)taban:(Klip *)k; - (void)tabansiz; - (BOOL)tabanVar; - (void)unut; @end

@interface Uygulama : NSObject <KediSahibi, NSMenuDelegate> { Kediler *kediler; NSString *kedim; NSMenu *kediMenu;  Beyin b; Kareler *kareler; NSPanel *kediP, *evP; Sahne *kedi, *ev; NSStatusItem *cubuk; NSMenu *menu; NSTimeInterval son; double evX, evYeri; NSString *boyut; BOOL evVar; NSScreen *ekran; NSString *tarz, *kiyafet, *yeniSurum; BOOL istendi, kuruluyor; NSMenuItem *mPencere, *mSade; NSMenu *kiyafetMenu; }
- (void)tiklandi:(Sahne *)s; - (void)kaldirildi:(Sahne *)s; - (void)tasindi:(Sahne *)s; - (void)birakildi:(Sahne *)s; - (NSMenu *)menu; - (void)olc; - (void)kaydet; - (void)giydir; - (void)tarzla; - (double)ekranKati; - (void)kur; - (void)guncelleYazisi:(NSMenuItem *)i; - (void)soyle:(NSString *)b ayrinti:(NSString *)a; @end

@implementation Sahne
- (BOOL)isFlipped { return YES; }
- (BOOL)isOpaque { return NO; }
- (BOOL)acceptsFirstMouse:(NSEvent *)e { (void)e; return YES; }
- (void)goster:(Klip *)k kare:(int)n sure:(double)dt {
  if (gecis > 0) { gecis -= dt / .16; [self setNeedsDisplay:YES]; if (gecis <= 0) { [oncekiResim release]; oncekiResim = nil; onceki = nil; } }
  if (!k) return; if (k == klip && n == no && resim == k->resim) return;
  if (k != klip) { if (klip && !piksel && !k->tunek && !klip->tunek && [k->dosya rangeOfString:@"/lea"].location == NSNotFound && [k->dosya rangeOfString:@"/land"].location == NSNotFound) {   // zıplarken geçiş yok: çift görünür (tünek kareleri zaten arka arkaya gelir)
    [oncekiResim release]; oncekiResim = [resim retain]; onceki = klip; oncekiNo = no; gecis = 1; } klip = k; }
  if (resim != k->resim) { [resim release]; resim = [k->resim retain]; } no = n; [self setNeedsDisplay:YES];
}
- (void)unut { [resim release]; [oncekiResim release]; [tabanResim release]; resim = oncekiResim = tabanResim = nil; klip = onceki = taban = nil; gecis = 0; }
- (void)taban:(Klip *)k { if (!k || (k == taban && tabanResim == k->resim)) return; taban = k; [tabanResim release]; tabanResim = [k->resim retain]; [self setNeedsDisplay:YES]; }   // boş ev ya da tünek: içindeki hareketler bunun üstüne çizilir
- (void)tabansiz { if (!taban) return; [tabanResim release]; tabanResim = nil; taban = nil; [self setNeedsDisplay:YES]; }
- (BOOL)tabanVar { return taban != nil; }
- (void)ciz:(Klip *)k resim:(NSImage *)r kare:(int)n opak:(double)a {
  if (!r) return; double q = piksel ? kat : 1, s = olcek * q; int c = n % k->sutun, l = n / k->sutun; double H = [r size].height; NSRect al = NSMakeRect(c * k->en, H - (l + 1) * k->boy, k->en, k->boy), ver = NSMakeRect((round(px / q) - k->px) * s, (round(py / q) - k->py) * s, k->en * s, k->boy * s);   // pikseller hep tam noktaya oturur, yoksa kenarları bulanır
  [r drawInRect:ver fromRect:al operation:USTUNE fraction:a respectFlipped:YES hints:nil];
}
- (void)drawRect:(NSRect)d {
  (void)d; [[NSColor clearColor] set]; NSRectFill([self bounds]); [[NSGraphicsContext currentContext] setImageInterpolation:piksel ? NSImageInterpolationNone : NSImageInterpolationHigh];
  if (evMi && !taban) return; if (taban) [self ciz:taban resim:tabanResim kare:0 opak:1];
  if (onceki && gecis > 0) { [self ciz:onceki resim:oncekiResim kare:oncekiNo opak:fmin(1, 2 * gecis)]; [self ciz:klip resim:resim kare:no opak:fmin(1, 2 - 2 * gecis)]; } else if (klip) [self ciz:klip resim:resim kare:no opak:1];
  if (evMi && isik && klip) {   // evin kalbindeki ışık: yeşil güncel, kırmızı yeni sürüm var
    double x = (px + KALP_X) * olcek, y = (py + KALP_Y) * olcek, r = fmax(2, 5.5 * olcek); NSColor *c = isik == 2 ? [NSColor colorWithCalibratedRed:1 green:.27 blue:.23 alpha:1] : [NSColor colorWithCalibratedRed:.30 green:.85 blue:.39 alpha:1]; [[c colorWithAlphaComponent:.35] set];
    if (!piksel) { [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - r * 1.8, y - r * 1.8, r * 3.6, r * 3.6)] fill]; [c set]; [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - r, y - r, 2 * r, 2 * r)] fill]; } else { double s = olcek * kat; [c set]; NSRectFill(NSMakeRect((floor(x / s) - 1) * s, (floor(y / s) - 1) * s, 3 * s, 3 * s)); }
  }
}
- (void)mouseDown:(NSEvent *)e { if ([e modifierFlags] & NSControlKeyMask) { [self rightMouseDown:e]; return; } basildi = [NSEvent mouseLocation]; basili = YES; tasiniyor = NO; }
- (void)mouseDragged:(NSEvent *)e { (void)e; if (!basili) return; NSPoint p = [NSEvent mouseLocation]; if (!tasiniyor && fabs(p.x - basildi.x) + fabs(p.y - basildi.y) > 6) { tasiniyor = YES; [sahip kaldirildi:self]; } if (tasiniyor) [sahip tasindi:self]; }
- (void)mouseUp:(NSEvent *)e { (void)e; if (!basili) return; basili = NO; if (tasiniyor) [sahip birakildi:self]; else [sahip tiklandi:self]; tasiniyor = NO; }
- (void)rightMouseDown:(NSEvent *)e { [NSMenu popUpContextMenu:[sahip menu] withEvent:e forView:self]; }
@end

// ---- uygulama ----
static NSString *tarzi(NSString *t) { return [t isEqual:@"pixelart"] ? @"pixelart" : [t isEqual:@"piksel"] ? @"piksel" : [t isEqual:@"detayli"] ? @"detayli" : @"gercekci"; }
static Kareler *K;

static int kareSay(const char *k) { Klip *x = [K bilgi:k yon:1]; return x ? x->kare : 1; }
static double kareHiz(const char *k) { Klip *x = [K bilgi:k yon:1]; return x ? x->hiz : 1; }
static bool kareVar(const char *k) { return [K bilgi:k yon:1] != nil; }   // bu görünümde bu hareket var mı
static bool kareHazir(const char *k, int yon) { if (pencere_klibi(k) && ![K al:"window" yon:1]) return false; return [K al:k yon:yon] != nil; }
static int saatKac(void) { time_t t = time(NULL); struct tm m; localtime_r(&t, &m); return m.tm_hour; }

@implementation Uygulama
- (NSString *)girisDosyasi { return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/LaunchAgents/io.github.tamerpusat.dobby.plist"]; }
- (BOOL)acilistaGelir { return [[NSFileManager defaultManager] fileExistsAtPath:[self girisDosyasi]]; }
// Mac her açıldığında gelsin diye: sadece bu kullanıcı için, gizli değil, menüden kapatılır.
- (void)acilistaGelsin:(BOOL)evet {
  NSFileManager *f = [NSFileManager defaultManager]; NSString *d = [self girisDosyasi]; if (!evet) { [f removeItemAtPath:d error:NULL]; return; }
  [f createDirectoryAtPath:[d stringByDeletingLastPathComponent] withIntermediateDirectories:YES attributes:nil error:NULL];
  [[NSDictionary dictionaryWithObjectsAndKeys:@"io.github.tamerpusat.dobby", @"Label", [NSArray arrayWithObject:[[NSBundle mainBundle] executablePath]], @"ProgramArguments", [NSArray arrayWithObject:@"io.github.tamerpusat.dobby"], @"AssociatedBundleIdentifiers", [NSNumber numberWithBool:YES], @"RunAtLoad", nil] writeToFile:d atomically:YES];
}
- (NSPanel *)panel:(NSSize)s {
  NSPanel *p = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, s.width, s.height) styleMask:CERCEVESIZ_PANEL backing:NSBackingStoreBuffered defer:NO]; [p setOpaque:NO]; [p setBackgroundColor:[NSColor clearColor]]; [p setHasShadow:NO]; [p setLevel:NSStatusWindowLevel]; [p setHidesOnDeactivate:NO]; [p setReleasedWhenClosed:NO]; [p setFloatingPanel:YES]; [p setLevel:NSStatusWindowLevel];
  [p setCollectionBehavior:NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle]; return p;   // tam ekran filmlerin üstüne çıkmaz
}
- (double)olcek { double s = [boyut isEqualToString:@"kucuk"] ? .42 : [boyut isEqualToString:@"buyuk"] ? .86 : .60; if (!kedi || !kedi->piksel) return s; double q = kedi->kat * [self ekranKati]; return fmax(1, round(s * q)) / q; }   // piksel görünümlerinde her piksel ekranda tam sayıda nokta kaplar
#ifdef GNUSTEP
- (double)ekranKati { return 1; }
#else
- (double)ekranKati { return fmax(1, [ekran backingScaleFactor]); }
#endif
- (void)basla {
  NSUserDefaults *a = [NSUserDefaults standardUserDefaults]; [a registerDefaults:[NSDictionary dictionaryWithObjectsAndKeys:@"gercekci", @"stil", @"kucuk", @"boyut", @"kazak", @"kiyafet", [NSNumber numberWithBool:YES], @"ev", [NSNumber numberWithDouble:.80], @"evYeri", nil]];
  K = kareler = [Kareler new]; tarz = tarzi([a stringForKey:@"stil"]); if (![a boolForKey:@"kucukBasla"]) { [a setBool:YES forKey:@"kucukBasla"]; if ([[a stringForKey:@"boyut"] isEqualToString:@"orta"]) [a setObject:@"kucuk" forKey:@"boyut"]; }   // 2.0: baştaki boy artık küçük
  NSString *ky = [a stringForKey:@"kiyafet"]; kiyafet = [([kareler var:ky] || [kareler cizili:@"detayli" kiyafet:ky] ? ky : @"kazak") retain]; kedim = [([kareler var:[a stringForKey:@"kedi"]] && [[a stringForKey:@"kedi"] length] ? [a stringForKey:@"kedi"] : @"") retain]; kediler = [Kediler new]; kediler->sahip = self; [self giydir]; boyut = [[a stringForKey:@"boyut"] retain]; evVar = [a boolForKey:@"ev"]; evYeri = [a doubleForKey:@"evYeri"];
  if (![a boolForKey:@"tanisti"]) { [a setBool:YES forKey:@"tanisti"]; [self acilistaGelsin:YES]; } else if ([self acilistaGelir]) [self acilistaGelsin:YES];   // uygulama taşındıysa yolu tazelenir
  beyin_basla(&b, (unsigned)time(NULL)); b.kare = kareSay; b.hiz = kareHiz; b.hazir = kareHazir; b.var = kareVar; b.saat = saatKac; ekran = [[NSScreen mainScreen] retain];
  evP = [self panel:NSMakeSize(EV_EN, EV_BOY)]; kediP = [self panel:NSMakeSize(KEDI_EN, KEDI_BOY)]; ev = [[Sahne alloc] initWithFrame:NSMakeRect(0, 0, EV_EN, EV_BOY)]; kedi = [[Sahne alloc] initWithFrame:NSMakeRect(0, 0, KEDI_EN, KEDI_BOY)]; ev->sahip = kedi->sahip = self; ev->evMi = YES; ev->px = EV_X; ev->py = EV_Y; kedi->px = KEDI_X; kedi->py = KEDI_Y; [self tarzla]; [evP setContentView:ev]; [kediP setContentView:kedi];
  [self olc]; b.x = (b.sol + b.sag) / 2; b.y = b.zemin; cubuk = [[[NSStatusBar systemStatusBar] statusItemWithLength:NSVariableStatusItemLength] retain]; [cubuk setMenu:[self menu]];
#ifndef GNUSTEP
  [[cubuk button] setTitle:@"🐾"]; [[cubuk button] setToolTip:@"Dobby"];
#endif
  NSString *d = [[[NSProcessInfo processInfo] environment] objectForKey:@"DOBBY_DENEME"]; if (d) [self performSelector:NSSelectorFromString([d stringByAppendingString:@":"]) withObject:nil afterDelay:2]; else beyin_selamla(&b);   // denemeler için: sev, odul, saldir, uyut, evine, pencere, guncelle, yeniKedi, kediDene
  [self performSelector:@selector(guncellemeyeBak:) withObject:nil afterDelay:d ? 1 : 10]; [NSTimer scheduledTimerWithTimeInterval:4 * 3600 target:self selector:@selector(guncellemeyeBak:) userInfo:nil repeats:YES];
  son = [NSDate timeIntervalSinceReferenceDate]; NSTimer *t = [NSTimer timerWithTimeInterval:1 / 60.0 target:self selector:@selector(tik:) userInfo:nil repeats:YES]; 
#ifdef GNUSTEP
  [[NSRunLoop currentRunLoop] addTimer:t forMode:NSDefaultRunLoopMode];
#else
  [[NSRunLoop currentRunLoop] addTimer:t forMode:NSRunLoopCommonModes];
#endif
}
// Beyin için y aşağı doğru artar; Mac'te yukarı doğru. Çevirme sadece burada ve yerlestir'de.
- (void)olc {
  NSArray *hep = [NSScreen screens]; if (![hep containsObject:ekran] && [hep count]) { [ekran release]; ekran = [[hep objectAtIndex:0] retain]; } double s = [self olcek]; NSRect g = [ekran visibleFrame], t = [ekran frame]; b.olcek = s; b.sol = NSMinX(g) + 90 * s; b.sag = NSMaxX(g) - 90 * s; double z = -NSMinY(g); b.zemin = fabs(z - b.zemin) > 90 || b.zemin == 0 ? z : b.zemin + (z - b.zemin) * .25; if (fabs(z - b.zemin) < .5) b.zemin = z; b.sarkabilir = NSMinY(g) - NSMinY(t) > 40 * s;
  double yari = EV_X * s; evX = fmax(NSMinX(g) + yari, fmin(NSMaxX(g) - yari, NSMinX(g) + evYeri * NSWidth(g))); b.kapi = fmax(b.sol, fmin(b.sag, evX + KAPI * s)); b.evVar = evVar;
}
- (void)yerlestir:(NSPanel *)p sahne:(Sahne *)s en:(int)en boy:(int)boy x:(double)x y:(double)y {
  double o = [self olcek]; s->olcek = o; double k = [self ekranKati]; NSRect r = NSMakeRect(round((x - s->px * o) * k) / k, round(-y - (boy - s->py) * o), ceil(en * o), ceil(boy * o)); if (!NSEqualSizes([p frame].size, r.size)) [p setFrame:r display:YES]; else if (!NSEqualPoints([p frame].origin, r.origin)) [p setFrameOrigin:r.origin];
}
- (void)tik:(NSTimer *)t {
  (void)t; NSTimeInterval su = [NSDate timeIntervalSinceReferenceDate]; double dt = fmax(0, fmin(.1, su - son)); son = su; [self olc]; NSPoint f = [NSEvent mouseLocation]; b.fareVar = true; b.fareX = f.x; b.fareY = -f.y; beyin_adim(&b, dt); bool ic = ev_klibi(b.klip);
  if (evVar || ic) { [ev taban:[kareler al:"house" yon:1]]; [ev goster:[kareler al:ic ? b.klip : "house" yon:1] kare:ic ? b.no : 0 sure:dt]; [self yerlestir:evP sahne:ev en:EV_EN boy:EV_BOY x:evX y:b.zemin]; if (![evP isVisible]) [evP orderFrontRegardless]; } else if ([evP isVisible]) [evP orderOut:nil];
  double gor = [kediP alphaValue]; if (ic) { if ([kediP isVisible]) { gor -= dt / .22; if (gor <= 0) { [kediP orderOut:nil]; [kedi unut]; gor = 0; } [kediP setAlphaValue:gor]; } } else { if (gor < 1) [kediP setAlphaValue:fmin(1, gor + dt / .22)];   // kapıda birden kaybolmaz, birden belirmez
     if (pencere_klibi(b.klip)) [kedi taban:[kareler al:"window" yon:1]]; else [kedi tabansiz];   // tünekte boş tünek altta durur
     [kedi goster:pencere_klibi(b.klip) && ![kedi tabanVar] ? nil : [kareler al:b.klip yon:b.yon] kare:b.no sure:dt]; [self yerlestir:kediP sahne:kedi en:KEDI_EN boy:KEDI_BOY x:b.x y:b.y]; if (![kediP isVisible]) [kediP orderFrontRegardless]; }
}
- (void)tiklandi:(Sahne *)s { if (s->evMi && !beyin_evde(&b)) beyin_evine(&b); else beyin_sev(&b); }
- (void)kaldirildi:(Sahne *)s { if (!s->evMi) beyin_tut(&b); }
- (void)tasindi:(Sahne *)s {
  NSPoint p = [NSEvent mouseLocation]; for (NSScreen *e in [NSScreen screens]) if (NSPointInRect(p, [e frame]) && e != ekran) { [ekran release]; ekran = [e retain]; b.zemin = 0; }
  if (s->evMi) { NSRect g = [ekran visibleFrame]; evYeri = fmax(0, fmin(1, (p.x - NSMinX(g)) / NSWidth(g))); } else { b.x = p.x; b.y = -p.y + ENSE * [self olcek]; }
}
- (void)birakildi:(Sahne *)s { if (s->evMi) [self kaydet]; else { [self olc]; beyin_birak(&b); } }
- (void)kaydet { NSUserDefaults *a = [NSUserDefaults standardUserDefaults]; [a setObject:tarz forKey:@"stil"]; [a setObject:kiyafet forKey:@"kiyafet"]; [a setObject:kedim forKey:@"kedi"]; [a setObject:boyut forKey:@"boyut"]; [a setBool:evVar forKey:@"ev"]; [a setDouble:evYeri forKey:@"evYeri"]; [a synchronize]; [self olc]; }

// ---- menü ----
- (NSMenuItem *)satir:(NSString *)ad yap:(SEL)yap deger:(NSString *)d menu:(NSMenu *)m { NSMenuItem *i = [[[NSMenuItem alloc] initWithTitle:D(ad) action:yap keyEquivalent:@""] autorelease]; [i setTarget:self]; [i setRepresentedObject:d]; [m addItem:i]; return i; }
- (NSMenu *)menu {
  if (menu) return menu; menu = [[NSMenu alloc] initWithTitle:@"Dobby"]; [self satir:@"Sev" yap:@selector(sev:) deger:nil menu:menu]; [self satir:@"Ödül ver" yap:@selector(odul:) deger:nil menu:menu]; [self satir:@"İmleci kovala" yap:@selector(saldir:) deger:nil menu:menu]; [self satir:@"Uyut" yap:@selector(uyut:) deger:nil menu:menu]; [self satir:@"Evine gönder" yap:@selector(evine:) deger:nil menu:menu]; mPencere = [self satir:@"Pencereden baksın" yap:@selector(pencere:) deger:nil menu:menu]; [menu setDelegate:self]; [menu addItem:[NSMenuItem separatorItem]];
  NSMenu *g = [[[NSMenu alloc] initWithTitle:@"Görünüm"] autorelease], *o = [[[NSMenu alloc] initWithTitle:@"Boyut"] autorelease]; [self satir:@"Gerçekçi" yap:@selector(stilSec:) deger:@"gercekci" menu:g]; [self satir:@"Daha gerçekçi" yap:@selector(stilSec:) deger:@"detayli" menu:g]; [self satir:@"Pixel art" yap:@selector(stilSec:) deger:@"pixelart" menu:g]; [self satir:@"Piksel" yap:@selector(stilSec:) deger:@"piksel" menu:g]; [self satir:@"Küçük" yap:@selector(boyutSec:) deger:@"kucuk" menu:o]; [self satir:@"Orta" yap:@selector(boyutSec:) deger:@"orta" menu:o]; [self satir:@"Büyük" yap:@selector(boyutSec:) deger:@"buyuk" menu:o];
  kediMenu = [[NSMenu alloc] initWithTitle:@"Kedi"]; [kediMenu setDelegate:self]; [menu setSubmenu:kediMenu forItem:[self satir:@"Kedi" yap:NULL deger:nil menu:menu]];
  NSMenu *d = [[[NSMenu alloc] initWithTitle:@"Kıyafet"] autorelease]; [self satir:@"Renkli kazak" yap:@selector(kiyafetSec:) deger:@"kazak" menu:d]; [self satir:@"Çizgili yelek" yap:@selector(kiyafetSec:) deger:@"cizgili" menu:d]; [self satir:@"Haki yelek" yap:@selector(kiyafetSec:) deger:@"haki" menu:d]; [self satir:@"Annemin ördüğü" yap:@selector(kiyafetSec:) deger:@"orgu" menu:d]; mSade = [self satir:@"Kıyafetsiz" yap:@selector(kiyafetSec:) deger:@"sade" menu:d]; kiyafetMenu = d; [d setDelegate:self]; [menu setSubmenu:d forItem:[self satir:@"Kıyafet" yap:NULL deger:nil menu:menu]];
  [menu setSubmenu:g forItem:[self satir:@"Görünüm" yap:NULL deger:nil menu:menu]]; [menu setSubmenu:o forItem:[self satir:@"Boyut" yap:NULL deger:nil menu:menu]]; [self satir:@"Evini göster" yap:@selector(evGoster:) deger:nil menu:menu]; [self satir:@"Mac açılınca gelsin" yap:@selector(acilis:) deger:nil menu:menu]; [menu addItem:[NSMenuItem separatorItem]]; [self satir:@"Güncelle" yap:@selector(guncelle:) deger:nil menu:menu]; [self satir:@"Çıkış" yap:@selector(cik:) deger:nil menu:menu]; return menu;
}
- (BOOL)validateMenuItem:(NSMenuItem *)i {
  SEL a = [i action]; if (a == @selector(uyut:)) [i setTitle:D(beyin_uyuyor(&b) ? @"Uyandır" : @"Uyut")]; else if (a == @selector(pencere:)) [i setTitle:D(beyin_pencerede(&b) ? @"Pencereden insin" : @"Pencereden baksın")]; else if (a == @selector(evine:)) [i setTitle:D(beyin_evde(&b) ? @"Evinden çağır" : @"Evine gönder")]; else if (a == @selector(evGoster:)) [i setState:evVar]; else if (a == @selector(acilis:)) [i setState:[self acilistaGelir]]; else if (a == @selector(stilSec:)) { [i setState:[[i representedObject] isEqual:tarz]]; return !([kedim length] && [[i representedObject] isEqual:@"detayli"]); } else if (a == @selector(kiyafetSec:)) { [i setState:![kedim length] && [[i representedObject] isEqual:kiyafet]]; return ![kedim length]; } else if (a == @selector(kediSec:)) [i setState:[[i representedObject] isEqual:kedim]]; else if (a == @selector(yeniKedi:)) return [kediler yuzde] < 0; else if (a == @selector(kediDuzenle:) || a == @selector(kediSil:)) return [kediler yuzde] < 0; else if (a == @selector(guncelle:)) { [self guncelleYazisi:i]; return !kuruluyor; } else if (a == @selector(boyutSec:)) [i setState:[[i representedObject] isEqual:boyut]]; return YES;
}
- (void)sev:(id)s { (void)s; beyin_sev(&b); }
- (void)odul:(id)s { (void)s; beyin_odul(&b); }
- (void)saldir:(id)s { (void)s; beyin_saldir(&b); }
- (void)uyut:(id)s { (void)s; if (beyin_uyuyor(&b)) beyin_uyandir(&b); else beyin_uyut(&b); }
- (void)pencere:(id)s { (void)s; beyin_pencere(&b); }
- (void)evine:(id)s { (void)s; if (beyin_evde(&b)) { beyin_cagir(&b); return; } if (!evVar) { evVar = YES; [self kaydet]; } beyin_evine(&b); }
- (void)evGoster:(id)s { (void)s; evVar = !evVar; if (!evVar) beyin_cagir(&b); [self kaydet]; }
- (void)acilis:(id)s { (void)s; [self acilistaGelsin:![self acilistaGelir]]; }
// "Daha gerçekçi" yalnız Dobby'de var; kıyafetsiz hâli de yalnız onda. Seçim korunur, çizili olmayan yerde gerçekçi kazak gösterilir.
- (void)giydir {
  NSString *t = [kedim length] && [tarz isEqual:@"detayli"] ? @"gercekci" : tarz, *g = [kedim length] ? kedim : kiyafet;
  if (![kareler cizili:t kiyafet:g]) g = @"kazak"; if (![kareler cizili:t kiyafet:g]) t = @"gercekci";
  NSString *s = [[NSString alloc] initWithFormat:@"%@/%@", t, g]; [kareler->stil release]; kareler->stil = s;
}
// ---- kediler: Dobby hep listenin başındadır ve silinemez ----
- (void)menuNeedsUpdate:(NSMenu *)m {
#ifndef GNUSTEP
  if (m == menu) [mPencere setHidden:!kareVar("window")];
  if (m == kiyafetMenu) [mSade setHidden:[kedim length] || ![tarz isEqual:@"detayli"] || ![kareler cizili:@"detayli" kiyafet:@"sade"]];
#endif
  if (m != kediMenu) return; [m removeAllItems]; [self satir:@"Dobby" yap:@selector(kediSec:) deger:@"" menu:m]; for (NSString *k in [Kediler hepsi]) { NSMenuItem *i = [self satir:@"" yap:@selector(kediSec:) deger:k menu:m]; NSString *a = [[Kediler oku:k] objectForKey:@"ad"]; [i setTitle:a ? a : k]; }
  [m addItem:[NSMenuItem separatorItem]]; int y = [kediler yuzde]; NSMenuItem *i = [self satir:@"Yeni kedi…" yap:@selector(yeniKedi:) deger:nil menu:m]; if (y >= 0) [i setTitle:[NSString stringWithFormat:@"%@ %%%d", D(@"Çiziliyor"), y]]; if ([kedim length]) { [self satir:@"Düzenle…" yap:@selector(kediDuzenle:) deger:nil menu:m]; [self satir:@"Sil…" yap:@selector(kediSil:) deger:nil menu:m]; }
}
- (void)kediOl:(NSString *)k { [kedim autorelease]; kedim = [k copy]; [self giydir]; [kedi unut]; [ev unut]; [self kaydet]; beyin_selamla(&b); }
- (void)kediSec:(NSMenuItem *)i { [self kediOl:[i representedObject]]; }
- (void)yeniKedi:(id)s { (void)s; [kediler ac:nil]; }
- (void)kediDene:(id)s { (void)s; [kediler dene:[[[NSProcessInfo processInfo] environment] objectForKey:@"DOBBY_FOTO"]]; }   // denemeler için
- (void)kediDuzenle:(id)s { (void)s; [kediler ac:kedim]; }
- (void)kediSil:(id)s {
  (void)s; NSString *k = [[kedim retain] autorelease]; [NSApp activateIgnoringOtherApps:YES]; NSAlert *u = [[NSAlert new] autorelease]; [u setMessageText:[NSString stringWithFormat:@"%@ %@", [[Kediler oku:k] objectForKey:@"ad"], D(@"silinsin mi?")]]; [u setInformativeText:D(@"Bu kedi ve çizimleri bilgisayardan silinir. Dobby kalır.")]; [u addButtonWithTitle:D(@"Vazgeç")]; [u addButtonWithTitle:D(@"Sil")];
  if ([u runModal] == NSAlertSecondButtonReturn) { [self kediOl:@""]; [kediler sil:k]; }
}
- (void)kediHazir:(NSString *)k { [kareler kedileriOku]; [self kediOl:k]; }
- (void)applicationWillTerminate:(NSNotification *)n { (void)n; [kediler durdur]; }
- (void)tarzla { kedi->piksel = ev->piksel = [tarz isEqualToString:@"pixelart"] || [tarz isEqualToString:@"piksel"]; kedi->kat = ev->kat = [tarz isEqualToString:@"pixelart"] ? 240 / 72. : 4; }
- (void)stilSec:(NSMenuItem *)i { tarz = tarzi([i representedObject]); [self giydir]; [self tarzla]; [kedi unut]; [ev unut]; beyin_yenile(&b); [self kaydet]; }
- (void)kiyafetSec:(NSMenuItem *)i { [kiyafet release]; kiyafet = [[i representedObject] retain]; [self giydir]; [kedi unut]; [ev unut]; beyin_yenile(&b); [self kaydet]; }

// ---- güncelleme: GitHub'daki son sürümün numarasına bakar, istenirse kurulum betiğini yeniden çalıştırır ----
- (NSString *)surum { NSString *s = [[[NSBundle mainBundle] infoDictionary] objectForKey:@"CFBundleShortVersionString"]; return s ? s : @"0.0.0"; }
- (BOOL)yeniVar { return yeniSurum && [yeniSurum compare:[self surum] options:NSNumericSearch] == NSOrderedDescending; }
- (void)guncellemeyeBak:(id)t { (void)t; [NSThread detachNewThreadSelector:@selector(surumuOku) toTarget:self withObject:nil]; }
- (void)surumuOku {   // arka planda
  NSAutoreleasePool *h = [NSAutoreleasePool new]; NSString *k = [[[NSProcessInfo processInfo] environment] objectForKey:@"DOBBY_KAYNAK"]; if (!k) k = @"https://github.com/tamerpusat/Dobby/releases/latest/download";
  NSString *s = [NSString stringWithContentsOfURL:[NSURL URLWithString:[k stringByAppendingString:@"/surum.txt"]] encoding:NSUTF8StringEncoding error:NULL]; s = [s stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
  if (![s length] || [s length] > 20 || [s rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789."] invertedSet]].location != NSNotFound) s = nil; [self performSelectorOnMainThread:@selector(surumGeldi:) withObject:s waitUntilDone:NO]; [h release];
}
- (void)surumGeldi:(NSString *)s {
  if (s) { [yeniSurum release]; yeniSurum = [s retain]; ev->isik = [self yeniVar] ? 2 : 1; [ev setNeedsDisplay:YES]; } if (!istendi) return; istendi = NO;   // evin kalbi: yeşil güncel, kırmızı yeni sürüm var
  if ([self yeniVar]) [self kur]; else if (s) [self soyle:@"Dobby güncel" ayrinti:[NSString stringWithFormat:@"%@ %@", D(@"En son sürüm sende:"), [self surum]]]; else [self soyle:@"Güncellemeye bakılamadı" ayrinti:@"İnternet bağlantını kontrol edip tekrar dener misin?"];
}
- (void)guncelle:(id)s { (void)s; if (kuruluyor) return; istendi = YES; [self guncellemeyeBak:nil]; }
- (void)guncelleYazisi:(NSMenuItem *)i {
  if (kuruluyor) { [i setTitle:D(@"Güncelleniyor…")]; return; } [i setTitle:D(@"Güncelle")];
#ifndef GNUSTEP
  if (![self yeniVar]) { [i setAttributedTitle:nil]; return; } NSMutableAttributedString *y = [[[NSMutableAttributedString alloc] initWithString:[NSString stringWithFormat:@"%@  ●  %@ %@", D(@"Güncelle"), yeniSurum, D(@"hazır")] attributes:[NSDictionary dictionaryWithObject:[NSFont menuFontOfSize:0] forKey:NSFontAttributeName]] autorelease];
  [y addAttribute:NSForegroundColorAttributeName value:[NSColor systemRedColor] range:[[y string] rangeOfString:@"●"]]; [i setAttributedTitle:y];
#endif
}
- (void)soyle:(NSString *)baslik ayrinti:(NSString *)a { [NSApp activateIgnoringOtherApps:YES]; NSAlert *u = [[NSAlert new] autorelease]; [u setMessageText:D(baslik)]; [u setInformativeText:D(a)]; [u addButtonWithTitle:D(@"Tamam")]; [u runModal]; }
- (void)kur { kuruluyor = YES; [NSThread detachNewThreadSelector:@selector(kurArkada) toTarget:self withObject:nil]; }
- (void)kurArkada {   // betik Dobby'yi kapatıp yenisini açar; kendi oturumunda çalışır ki onunla birlikte kapanmasın
  unsetenv("DOBBY_DENEME");   // yeni açılan Dobby denemeyi tekrarlamasın
  NSAutoreleasePool *h = [NSAutoreleasePool new]; NSString *yol = [[NSBundle mainBundle] pathForResource:@"kur" ofType:@"sh"], *kayit = [NSTemporaryDirectory() stringByAppendingPathComponent:@"dobby-guncelleme.txt"]; pid_t p = 0; int d = 1;
#ifndef GNUSTEP
  if (yol) {
    posix_spawn_file_actions_t f; posix_spawn_file_actions_init(&f); posix_spawn_file_actions_addopen(&f, 0, "/dev/null", O_RDONLY, 0); posix_spawn_file_actions_addopen(&f, 1, [kayit fileSystemRepresentation], O_WRONLY | O_CREAT | O_TRUNC, 0600); posix_spawn_file_actions_adddup2(&f, 1, 2);
    posix_spawnattr_t o; posix_spawnattr_init(&o); posix_spawnattr_setflags(&o, POSIX_SPAWN_SETSID); char *arg[] = {"bash", (char *)[yol fileSystemRepresentation], NULL}; if (!posix_spawn(&p, "/bin/bash", &f, &o, arg, environ)) waitpid(p, &d, 0); posix_spawnattr_destroy(&o); posix_spawn_file_actions_destroy(&f);
  }
#endif
  (void)yol; (void)kayit; (void)p; (void)d; [self performSelectorOnMainThread:@selector(kurulamadi) withObject:nil waitUntilDone:NO]; [h release];   // başarılı olsaydı bu Dobby çoktan kapanmıştı
}
- (void)kurulamadi { kuruluyor = NO; [self soyle:@"Güncellenemedi" ayrinti:@"Dobby eski hâliyle duruyor. İnternet bağlantını kontrol edip tekrar dener misin?"]; }
- (void)boyutSec:(NSMenuItem *)i { [boyut release]; boyut = [[i representedObject] retain]; [self kaydet]; }
- (void)cik:(id)s { [NSApp terminate:s]; }
- (void)applicationDidFinishLaunching:(NSNotification *)n { (void)n; [self basla]; }
@end

int main(void) {
  NSAutoreleasePool *havuz = [NSAutoreleasePool new]; NSString *dil = [[NSLocale preferredLanguages] count] ? [[NSLocale preferredLanguages] objectAtIndex:0] : @"en"; dil_sec([dil UTF8String]); NSApplication *a = [NSApplication sharedApplication]; 
#ifndef GNUSTEP
  if ([[NSRunningApplication runningApplicationsWithBundleIdentifier:@"io.github.tamerpusat.dobby"] count] > 1) return 0;   // Dobby bir tane
  [a setActivationPolicy:NSApplicationActivationPolicyAccessory];
#endif
  Uygulama *u = [Uygulama new]; [a setDelegate:(id)u]; [a run]; [havuz release]; return 0;
}
