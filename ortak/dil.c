#include "dil.h"
#include <string.h>
static int turkce = 1;
static const char *const S[][2] = {
  {"Sev", "Pet"}, {"Ödül ver", "Give a treat"}, {"İmleci kovala", "Chase the pointer"}, {"Uyut", "Go to sleep"}, {"Uyandır", "Wake up"}, {"Evine gönder", "Send home"}, {"Evinden çağır", "Call out of the house"},
  {"Kedi", "Cat"}, {"Yeni kedi…", "New cat…"}, {"Düzenle…", "Edit…"}, {"Sil…", "Delete…"}, {"Kıyafet", "Outfit"}, {"Renkli kazak", "Colourful pullover"}, {"Çizgili yelek", "Striped vest"}, {"Haki yelek", "Khaki vest"}, {"Annemin ördüğü", "Knitted by Mum"}, {"El örgüsü", "Hand-knitted"}, {"Kıyafetsiz", "No outfit"},
  {"Görünüm", "Look"}, {"Gerçekçi", "Realistic"}, {"Piksel", "Pixelated"}, {"Boyut", "Size"}, {"Küçük", "Small"}, {"Orta", "Medium"}, {"Büyük", "Large"}, {"Evini göster", "Show the house"}, {"Pencereden baksın", "Look out of the window"}, {"Pencereden insin", "Come down from the window"}, {"Daha gerçekçi", "Extra realistic"}, {"Mac açılınca gelsin", "Open at login"}, {"Bilgisayar açılınca gelsin", "Open at login"},
  {"Güncelle", "Update"}, {"Güncelleniyor…", "Updating…"}, {"hazır", "is ready"}, {"Çıkış", "Quit"}, {"Tamam", "OK"}, {"Vazgeç", "Cancel"}, {"Sil", "Delete"},
  {"Dobby güncel", "Dobby is up to date"}, {"En son sürüm sende:", "You have the latest version:"}, {"Güncellemeye bakılamadı", "Could not check for updates"}, {"Güncellenemedi", "Could not update"}, {"İnternet bağlantını kontrol edip tekrar dener misin?", "Please check your internet connection and try again."}, {"Dobby eski hâliyle duruyor. İnternet bağlantını kontrol edip tekrar dener misin?", "Nothing was changed. Please check your internet connection and try again."},
  {"Kendi kedin", "Your own cat"}, {"Fotoğraf ya da video ekle…", "Add photos or videos…"}, {"Birkaç fotoğraf ya da video ekle. Hepsi bu bilgisayarda kalır.", "Add a few photos or videos. They all stay on this computer."}, {"Fotoğrafa tıkla, seçili rengi oradan alsın.", "Click the photo to pick up the selected colour."},
  {"Adı", "Name"}, {"Tüyü", "Coat"}, {"Tüysüz", "Hairless"}, {"Kısa", "Short"}, {"Uzun", "Long"}, {"Deseni", "Pattern"}, {"Düz", "Solid"}, {"Tekir", "Tabby"}, {"Smokin", "Tuxedo"}, {"Üç renkli", "Calico"}, {"Siyam", "Siamese"}, {"Kulakları", "Ears"},
  {"Ana renk", "Main"}, {"İkinci", "Second"}, {"Üçüncü", "Third"}, {"Göz", "Eyes"}, {"Burun", "Nose"}, {"Kaydet ve çiz", "Save and draw"}, {"Çiziliyor", "Drawing"}, {"Bütün hareketleri çizmek birkaç dakika sürer. Bu sırada pencereyi kapatabilirsin.", "Drawing all movements takes a few minutes. You can close this window meanwhile."},
  {"Çizilemedi", "Could not be drawn"}, {"Diskte yer olduğundan emin olup tekrar dener misin?", "Please make sure there is free disk space and try again."}, {"silinsin mi?", "– delete this cat?"}, {"Bu kedi ve çizimleri bilgisayardan silinir. Dobby kalır.", "This cat and its drawings are removed from this computer. Dobby stays."}, {"Kedim", "My cat"},
};
void dil_sec(const char *kod) { turkce = kod && !strncmp(kod, "tr", 2); }
const char *yaz(const char *t) { if (!turkce) for (unsigned i = 0; i < sizeof S / sizeof *S; i++) if (!strcmp(S[i][0], t)) return S[i][1]; return t; }
