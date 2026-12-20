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
