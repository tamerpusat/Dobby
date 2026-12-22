// Kendi kedin: fotoğraf ve videolardan renk alır, 3D modeli ona göre boyar, hareketleri bu Mac'te çizer. Hiçbir şey internete gitmez.
#import <AppKit/AppKit.h>
#include "dil.h"
#define D(x) [NSString stringWithUTF8String:yaz([(x) UTF8String])]
@protocol KediSahibi - (void)kediHazir:(NSString *)kimlik; @end
@interface Kediler : NSObject <NSWindowDelegate, NSTextFieldDelegate> { @public id<KediSahibi> sahip; }
+ (NSString *)klasor; + (NSArray *)hepsi;                                  // kimlikler, eskiden yeniye
+ (NSMutableDictionary *)oku:(NSString *)kimlik; + (NSString *)yolu:(NSString *)kimlik;   // ad, ozellik, kiyafet
- (void)ac:(NSString *)kimlik;                                             // nil: yeni kedi
- (void)dene:(NSString *)dosyalar; - (void)sil:(NSString *)kimlik; - (int)yuzde; - (NSString *)cizilen; - (void)durdur;   // -1: çizim yok
@end
