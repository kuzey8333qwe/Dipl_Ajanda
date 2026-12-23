# Tasarım kararları

Her karar kısa: ne seçildi, neden, alternatif neydi.

## 1. Çekirdek zamanı kendisi ölçmez, `tick(saniye)` ile alır
Gerçek saat okumak testi yavaşlatır ve sonucu rastgele yapar. Zaman dışarıdan verilince 25 dakikalık bir dilim testte milisaniyede geçer. Tarayıcıda bu tick'i bir zamanlayıcı çağıracak (adım 3).

## 2. Dilim bitince durum `Idle` olur, sayaç kendiliğinden başlamaz
Alternatif: sıradaki dilim otomatik başlar. Seçilmedi çünkü mola bittiğinde kullanıcı masada olmayabilir; çalışma süresi o gelmeden akmaya başlamasın.

## 3. Fazla saniyeler sonraki dilime taşmaz
`tick(500)` ile kalan süre 10 sn olan bir dilim bitirilirse tek dilim geçilir, fazlası atılır. Tarayıcı sekmesi uykudayken büyük bir sıçrama gelebilir; bu durumda "birkaç dilimi birden geç" davranışı kullanıcıyı şaşırtır.

## 4. Yalnız molalar atlanabilir (`skip_break`)
Yarım kalmış çalışma dilimini "atlamak" pomodoro sayısını ya da uzun mola zamanlamasını bozardı. Çalışmayı bırakmak istenirse `reset()` vardır.

## 5. `create()` istisna fırlatmaz, `std::optional` döner
Çekirdek WebAssembly'ye derlenecek; istisnalar orada varsayılan olarak kapalıdır. Geçersiz ayar `std::nullopt` ile bildirilir.

## 6. Test için dış kütüphane yok
Küçük bir test düzeni (`tests/mini_test.hpp`) yazıldı. Gerekçe: bağımlılık indirmeden çalışır, derleme sade kalır. Büyürse GoogleTest'e geçilebilir.

## 7. Testlerin gerçekten hata yakaladığı denendi
Uzun mola kuralı bilerek bozuldu (`== 0` yerine `== 1`), 5 test düştü, kural geri alındı. Hiç düşmeyen test ya yanlış şeyi ölçüyordur ya da hiçbir şey ölçmüyordur.

## 8. Görev id'si bir daha kullanılmaz
Alternatif: silinen görevin id'si yeni göreve verilir. Seçilmedi çünkü bir göreve id ile bağlanan bir şey (adım 4'te pomodoro) silme sonrasında yanlış göreve bağlanırdı.

## 9. `find` işaretçi değil kopya döner
`std::vector` büyüyünce ya da bir öğe silinince elemanlarına verilmiş işaretçiler geçersiz kalır; onu okumak tanımsız davranıştır. Görev küçük olduğu için kopya ucuzdur.

## 10. Başlık sınırı karakter sayısıdır
`std::string::size()` bayt sayar ve "ş" UTF-8'de 2 bayttır. Bayt sınırı Türkçe yazan kullanıcıya daha kısa başlık bırakırdı. Sayılan, UTF-8 kod noktasıdır (bazı emojiler birden fazla kod noktasıdır). Gelen metnin geçerli UTF-8 olduğu varsayılır.

## 11. Görevlerde tarih ve öncelik yok
Bu adımda yalnız liste var. İhtiyaç görülmeden alan eklenmedi.

## 12. Köprü düz C işlevleri, durum tek JSON
JavaScript yalnız sayı ve metin geçirir, ekranı `aj_state_json()` çıktısından kurar. Alternatif: Embind ile C++ sınıflarını doğrudan açmak. Seçilmedi çünkü düz işlevler yerel derlemede de test edilir ve Emscripten'e bağımlılık tek makroda kalır.

## 13. Süre vuruş sayılarak değil saatten hesaplanır
Arka plan sekmesinde `setInterval` yavaşlar; her vuruşu 250 ms saymak sayacı geride bırakırdı. `web/clock.js` geçen süreyi ölçer, tam saniyeleri `tick`'e verir, kesri taşır. Dilim bitince, atlanınca ve sıfırlanınca kesir atılır. `performance.now` yerine `Date.now` kullanılır: bazı sistemlerde ilki bilgisayar uyurken durur. Bedeli: sistem saati elle ileri alınırsa sayaç da atlar.

## 14. Her komuttan önce saat güncellenir
Yavaşlamış sekmede süre dolmuş ama henüz işlenmemiş olabilir. Önce o süre işlenir, sonra düğmenin işi yapılır; böylece dolan dilim komuttan önceki duruma yazılır.

## 15. Ses ve sistem bildirimi yok
Dilim bitince sayfada yazı ve sekme başlığı değişir. İzin penceresi açmamak için `Notification` istenmedi.

## 16. Birleştirme ayrı bir sınıfta (`Agenda`)
Pomodoro görevleri, görev listesi sayacı bilmez; ikisini yalnız `Agenda` tanır ve dışarıya salt okunur erişim verir. Alternatif: `Pomodoro`'ya "dilim bitti" geri çağrısı eklemek. Seçilmedi çünkü tek dinleyici için gereksiz karmaşıklık olurdu.

## 17. Pomodoro, dilim bittiği anda seçili göreve yazılır
Çalışırken görev değiştirilirse tamamı yeni göreve sayılır, süre bölünmez. Bölmek için görev başına saniye tutmak gerekirdi ve "yarım pomodoro" diye bir şey tekniğin kendisinde yok. Dilim sırasında seçim kalkarsa o pomodoro yalnız genel sayaçta görünür.

## 18. Tamamlanan görev seçili kalamaz
Seçim yalnız tamamlanmamış göreve yapılır; tamamlama ve silme seçimi kaldırır. Bu yüzden `clear_done` için ayrı kural gerekmez: silinen görevler zaten seçili olamaz. Tamamlamayı geri almak eski seçimi geri getirmez.

