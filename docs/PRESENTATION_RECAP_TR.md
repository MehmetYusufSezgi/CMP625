# CMP625 | 1 Aralık ara sunumu

**Araştırma sorum:** İki olası aktarıcıdan birinin sinyali hâlâ güçlü ama giderek zayıflıyorsa, AODV-PLR bu eğilimi hesaba katarak daha uygun bir yol seçebilir mi?

## Bir dakikada anlatım

“Önce ns-3.29 üzerinde yayımlanmış AODV-PLR kodunu çalıştırdım. Bu protokol komşulardan gelen yoklama paketlerinin sayısını ve son alınan sinyal gücünü kullanarak bir bağlantı maliyeti hesaplıyor. İlk denemede 595 paketin tamamı ulaştı. Ancak kaydı incelediğimizde hiç rota isteği gönderilmediğini gördük. Bu yüzden araya zorunlu bir aktarıcı koyduk. Aktarıcı açıkken 12 paket ulaştı, iletimi kapatınca hiçbiri ulaşmadı.

Sonra kendi katkımızı ekledik. Her komşunun son üç yoklamasını izliyoruz. Sinyal giderek zayıflıyorsa, rota keşfinde o bağlantının maliyetini sınırlı biçimde artırıyoruz. İki aktarıcılı deneyde orijinal protokol sekiz paketin tamamını güçlü ama zayıflayan yoldan gönderdi. Ek maliyeti açınca aynı sekiz paket sabit sinyalli yoldan gitti. İki durumda da sekiz paket ulaştı. Şu anda gösterebildiğimiz sonuç, rota seçimini değiştirebildiğimiz. Bunun hareketli araçlarda teslim oranına, gecikmeye ve kontrol trafiğine etkisini sırada ölçeceğiz.”

## Üç deney, üç ayrı soru

| Deney | Neyi sorduk? | Gözlem |
|---|---|---|
| 50 düğüm, 5 akış | Simülatör ve trafik çalışıyor mu? | 595/595 teslim. Tanılama kaydında 0 rota isteği. |
| Zorunlu aktarıcı | Veri gerçekten başka düğüm üzerinden geçiyor mu? | İki atlamalı yolda 12/12. Aktarıcı kapalıyken 0/12. Doğrudan erişime izin verince 12/12. |
| İki aktarıcı | Aynı senaryoda sinyal eğilimi yol seçimini değiştiriyor mu? | Orijinal ve λ=0 için sekiz paket A'dan, λ=8 için sekiz paket B'den geçti. |

~~~mermaid
flowchart LR
    S["Kaynak"] --> A["A · güçlü ama zayıflıyor"]
    S --> B["B · daha zayıf ama sabit"]
    A --> D["Hedef"]
    B --> D
~~~

Dört düğüm sabit konumda. A yolunun iki bağlantısındaki kaybı simülasyonda adım adım artırdık. B yolunun kaybını sabit tuttuk. Kaynak ile hedefin doğrudan haberleşmesini engelledik. Her çalıştırmada aynı zamanlamayı ve rastgele sayı ayarlarını kullandık.

## Hoca sorarsa

- **PLR nedir?** Bu çalışmada *Power-based Light Reverse ETX*. AODV ihtiyaç olduğunda yol keşfeder. PLR bağlantıları puanlamak için komşulardan alınan yoklamaları ve alınan gücü kullanır. Daha küçük maliyet tercih edilir.
- **Zaten sinyale bakıyorsa ne eklediniz?** Önceden komşunun son güç ölçümü vardı. Biz geçmiş üç ölçümün zamanlarını ve güçlerini kullanarak sinyalin hangi yönde, ne hızda değiştiğini hesaba kattık.
- **Somut bir hesap?** Üç ölçümde saniyede ortalama 1,5 dB düşüş varsa, prototipin 3 dB/s ölçeğine göre ceza 0,5 olur. λ=8 ile 4 maliyet birimi eklenir. Gerçek metrik testinde 38 → 42 gördük.
- **Neden sınırlı?** Hızlı bir düşüşün ekleyebileceği maliyeti λ ile sınırlıyoruz. Üç güncel örnek yoksa, son ölçüm sabit veya daha iyiyse ya da geçmiş bayatsa ek maliyet sıfır. Kodlanmış maliyet en fazla 255.
- **Hareket başlayınca anında rota mı değişiyor?** Prototip yeni bir rota aramasını tetiklemiyor. Eğilim, protokolün normal rota keşfindeki maliyet hesabına giriyor. İki aktarıcı deneyi, ilk yol seçimindeki farkı ölçüyor.
- **λ=0 kontrolü neden önemli?** Orijinal sürümden önce ayrı bir iletim kaydı aldık. Yeni kodda λ=0 ile sekiz paketin sıra numaraları, aktarıcıları ve simülasyon zamanları o kayıtla eşleşti.
- **λ=8 en iyi değer mi?** Kontrollü deneyde ölçülebilir fark oluşturacak örnek bir değer seçtik. En uygun değeri araştırmadık.
- **Daha başarılı olduğunu kanıtladınız mı?** Her iki sürüm de 8/8 teslim etti. Araç hareketliliği altında birden fazla eşleştirilmiş koşuda teslim oranını, gecikmeyi ve yönlendirme ek yükünü karşılaştıracağız.
- **Hangi kaynak kodunu kullandınız?** ns-3.29 ve 2019 IEEE Access çalışmasına ait yayımlanmış PLR kodu. İncelenen 2024 çalışmasıyla bire bir uygulama eşdeğerliği doğrulanmadı.

## İki günlük çalışma

**29 Kasım:** Üç deneyi sırayla çiz. Her biri için “Neyi öğrenmek istedim, neyi değiştirdim, ne ölçtüm?” sorularını cevapla. Aşağıdaki komutu kendi bilgisayarında çalıştır, iki forwarding.csv dosyasında aynı paket sıra numarasının hangi aktarıcıdan geçtiğini bul.

**30 Kasım:** Bir dakikalık metni kendi kelimelerinle anlat. Ardından şekli kullanarak “λ=0 neden gerekli?” ve “8/8 sonucu neyi gösteriyor?” sorularını cevapla. Sunumda göstermek için terminal çıktısını veya sonuç tablosunu hazır tut.

## Kanıtı nerede gösterebilirim?

- Orijinal kontrol kaydı [upstream/forwarding.csv](../results/trend-checkpoint/upstream/forwarding.csv).
- Yeni çalıştırmanın komutu, metrik testleri, paket kayıtları ve çıkış kodu [proje günlüğünde](PROJECT_LOG.md) son tarihli deneyin altında.
- İki aktarıcılı düzenek [plr-diamond-check.cc](../ns3/scratch/plr-diamond-check.cc). Ceza hesabı [aodv-neighbor-etx.cc](../ns3/src/aodv/model/aodv-neighbor-etx.cc) içinde.
- Yapılandırılmış bir kopyada `bash scripts/run-trend-check.sh`. İlk derleme için önce `bash scripts/build-baseline.sh`. Betik her çalıştırmayı ayrı bir sonuç klasörüne kaydeder ve proje günlüğüne ekler.
