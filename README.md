# JournalSystem

A data-driven, event-based journal and lore tracking system for Unreal Engine.

---

*Read this in other languages: [English](#journalsystem), [Turkish](#journalsystem-türkçe)*

---

## Overview

JournalSystem is a robust C++ module designed to handle in-game journals, quest logs, and lore entries. It separates static data (defined in DataTables) from runtime state (discovery status, read status), ensuring efficient memory usage and easy serialization for SaveGame systems. It leverages GameplayTags for categorization and includes a delegate-based event system for UI integration.

## Features

- **Data-Driven Architecture**: Define all journal content (Title, Text, Images, Audio) in DataTables using `FJournalEntryDefinition`.
- **SaveGame Ready**: Runtime state (Discovered, IsRead, Time) is isolated in `FJournalEntryState` for easy serialization.
- **GameplayTag Categorization**: Filter and organize entries using the GameplayTags system (e.g., "Journal.Lore", "Journal.Quests").
- **Event-Driven UI**: Delegates for `OnJournalEntryDiscovered` and `OnJournalStateChanged` eliminate the need for ticking.
- **Batch Processing**: Discover multiple entries at once efficiently.
- **Audio Integration**: Support for individual entry sounds or a default discovery sound.
- **Read/Unread Tracking**: Built-in logic to track "New" items for UI badges.
- **Filtering & Sorting**: Helper functions to get all entries, unread entries, or filtered by tags.
- **Blueprint Accessible**: All core functionality is exposed to Blueprints.

## Installation

1. Copy the `JournalSystem` folder to your project's `Plugins` directory (create one if it doesn't exist).
2. Right-click your `.uproject` file and select "Generate Visual Studio project files".
3. Open your project solution in Visual Studio and build the project.
4. Enable the plugin in the Unreal Editor (Edit > Plugins).

## Basic Usage

### 1. Setup Data

1. Create a **DataTable** in the editor.
2. Choose `FJournalEntryDefinition` as the Row Structure.
3. Add your journal entries (Title, Content, Tag, Icon, etc.). The Row Name acts as the `EntryID`.

### 2. Component Setup

Add the `JournalComponent` to your `PlayerController` or `Character`.

1. Select the component in the Blueprint editor.
2. In the Details panel, assign your DataTable to the **Journal Data Table** property.
3. (Optional) Set a **Default Discovery Sound**.

### 3. Discovering Entries

Call `DiscoverEntry` when a player interacts with an object or enters a trigger.
```cpp
// Within an Actor or Gameplay Logic
UJournalComponent* JournalComp = PlayerCharacter->FindComponentByClass<UJournalComponent>();

if (JournalComp)
{
    // "Note_01" corresponds to the Row Name in your DataTable
    bool bSuccess = JournalComp->DiscoverEntry(FName("Note_01"));
}
```

### 4. Updating UI (Mark as Read)

When the player clicks an entry in the UI, mark it as read to remove the "New!" indicator.
```cpp
// In your UI Widget logic
JournalComp->MarkEntryAsRead(EntryID);
```

### 5. Fetching Data for UI

Use `GetAllEntries` to populate your Journal UI list.
```cpp
// Get all discovered entries, filtered by a tag (optional)
TArray<FJournalEntry> MyEntries = JournalComp->GetAllEntries(false, FGameplayTag::RequestGameplayTag("Journal.Lore"));

for (const FJournalEntry& Entry : MyEntries)
{
    // Entry.Definition -> Title, Content, Image
    // Entry.State -> bIsRead, DiscoveryTime
}
```

## Example: Saving the Journal

Since the component separates static and dynamic data, you only need to save the `JournalStates` map.
```cpp
// In your SaveGame object
UPROPERTY()
TMap<FName, FJournalEntryState> SavedJournalStates;

// While Saving:
MySaveGame->SavedJournalStates = JournalComponent->JournalStates;

// While Loading:
// You would typically create a function in JournalComponent to RestoreState
JournalComponent->RestoreState(MySaveGame->SavedJournalStates);
```

## API Reference

### UJournalComponent

| Method | Description |
|--------|-------------|
| `DiscoverEntry` | Attempts to unlock a journal entry by ID. Returns true if newly discovered. |
| `DiscoverEntriesBatch` | Unlocks multiple entries at once, triggering the state change event only once. |
| `MarkEntryAsRead` | Sets the `bIsRead` flag to true for a specific entry. |
| `GetEntry` | Retrieves the combined definition and state for a single ID. |
| `GetAllEntries` | Returns a sorted list of entries based on filters (Undiscovered, Tags). |
| `GetUnreadEntries` | Returns a list of all discovered but unread entries. |
| `GetDiscoveredCount` | Returns the total number of unlocked entries. |
| `IsDiscovered` | Fast lookup to check if an entry is unlocked. |

### FJournalEntryDefinition (DataTable)

| Property | Description |
|----------|-------------|
| `Title` | The display title of the entry (Text). |
| `Content` | The main body text, supports multi-line. |
| `CategoryTag` | GameplayTag for categorization (e.g., Lore, Tutorial). |
| `EntryImage` | Soft reference to a Texture2D. |
| `EntrySound` | Soft reference to a SoundBase (overrides default). |
| `SortOrder` | Integer for controlling list order. |

### Delegates

| Delegate | Description |
|----------|-------------|
| `OnJournalEntryDiscovered` | Fired immediately when a single entry is unlocked. Passes `EntryID`. |
| `OnJournalStateChanged` | Fired when the list content changes significantly (Batch unlock, Read status update). |

## Best Practices

1. **Use Soft References**: The definition struct uses `TSoftObjectPtr` for images and sounds. This prevents loading all journal assets into memory at game start.
2. **Event Driven UI**: Do not check `GetUnreadEntries` in a Tick. Bind your UI refresh function to `OnJournalStateChanged`.
3. **GameplayTags**: Use hierarchical tags (e.g., `Journal.Region1.Notes`) to easily filter content for specific UI tabs.
4. **Validation**: The system logs errors if the DataTable is missing. Always check your Output Log.
5. **Batching**: Use `DiscoverEntriesBatch` when giving the player multiple notes at once (e.g., Quest completion) to avoid UI flickering.

## License

Copyright Epic Games, Inc. All Rights Reserved.

---
---
---

# JournalSystem (Türkçe)

Unreal Engine için veri odaklı, olay tabanlı günlük ve hikaye takip sistemi.

---

*Bu belgeyi diğer dillerde okuyun: [English](#journalsystem), [Turkish](#journalsystem-türkçe)*

---

## Genel Bakış

JournalSystem, oyun içi günlükler, görev kayıtları ve hikaye notlarını yönetmek için tasarlanmış sağlam bir C++ modülüdür. Statik verileri (Data Table içinde tanımlananlar) çalışma zamanı durumundan (keşfedilme, okunma durumu) ayırarak bellek kullanımını optimize eder ve SaveGame (Kayıt) işlemleri için uygun bir yapı sunar. Kategorizasyon için GameplayTags kullanır ve UI entegrasyonu için delegate tabanlı bir olay sistemi içerir.

## Özellikler

- **Veri Odaklı Mimari**: Tüm günlük içeriklerini (Başlık, Metin, Resim, Ses) `FJournalEntryDefinition` yapısını kullanarak Data Table üzerinden yönetin.
- **Kayıt Sistemi Uyumlu (SaveGame)**: Çalışma zamanı verileri (`bIsDiscovered`, `bIsRead`, `DiscoveryTime`) `FJournalEntryState` içinde izole edilmiştir, böylece kolayca kaydedilebilir.
- **GameplayTag Kategorizasyonu**: İçerikleri GameplayTags sistemiyle filtreleyin ve organize edin (örn. "Journal.Lore", "Journal.Quests").
- **Olay Tabanlı UI**: `OnJournalEntryDiscovered` ve `OnJournalStateChanged` delegate'leri sayesinde Tick kullanmadan UI güncellemeleri yapın.
- **Toplu İşlem**: Birden fazla girdiyi aynı anda verimli bir şekilde keşfedin.
- **Ses Entegrasyonu**: Her girdi için özel ses veya varsayılan keşif sesi desteği.
- **Okundu/Okunmadı Takibi**: UI üzerindeki "Yeni!" rozetleri için yerleşik takip mantığı.
- **Filtreleme ve Sıralama**: Tüm girdileri, okunmamışları veya etiket bazlı filtrelemeleri getiren yardımcı fonksiyonlar.
- **Blueprint Erişimi**: Tüm temel fonksiyonlar Blueprint üzerinden erişilebilir.

## Kurulum

1. `JournalSystem` klasörünü projenizin `Plugins` dizinine kopyalayın (yoksa oluşturun).
2. `.uproject` dosyasına sağ tıklayın ve "Generate Visual Studio project files" seçeneğini seçin.
3. Proje çözümünü Visual Studio'da açın ve derleyin (Build).
4. Unreal Editor içinde eklentiyi aktifleştirin (Edit > Plugins).

## Temel Kullanım

### 1. Veri Hazırlığı

1. Editörde bir **DataTable** oluşturun.
2. Satır Yapısı (Row Structure) olarak `FJournalEntryDefinition` seçin.
3. Günlük girdilerinizi ekleyin (Başlık, İçerik, Etiket, İkon vb.). Satır İsmi (Row Name) `EntryID` olarak kullanılacaktır.

### 2. Bileşen (Component) Kurulumu

`JournalComponent` bileşenini `PlayerController` veya `Character` sınıfınıza ekleyin.

1. Blueprint editöründe bileşeni seçin.
2. Detaylar panelinde **Journal Data Table** özelliğine oluşturduğunuz DataTable'ı atayın.
3. (İsteğe bağlı) **Default Discovery Sound** ile varsayılan bir ses seçin.

### 3. Girdileri Keşfetme

Oyuncu bir nesneyle etkileşime girdiğinde veya bir tetikleyiciye (trigger) girdiğinde `DiscoverEntry` fonksiyonunu çağırın.
```cpp
// Bir Aktör veya Oyun Mantığı içinde
UJournalComponent* JournalComp = PlayerCharacter->FindComponentByClass<UJournalComponent>();

if (JournalComp)
{
    // "Note_01", DataTable içindeki Satır İsmine (Row Name) karşılık gelir
    bool bSuccess = JournalComp->DiscoverEntry(FName("Note_01"));
}
```

### 4. UI Güncelleme (Okundu Olarak İşaretleme)

Oyuncu menüde bir girdiye tıkladığında, "Yeni!" ibaresini kaldırmak için onu okundu olarak işaretleyin.
```cpp
// UI Widget mantığı içinde
JournalComp->MarkEntryAsRead(EntryID);
```

### 5. UI İçin Veri Çekme

Günlük listenizi doldurmak için `GetAllEntries` fonksiyonunu kullanın.
```cpp
// Tüm keşfedilmiş girdileri getir, opsiyonel olarak bir etikete göre filtrele
TArray<FJournalEntry> MyEntries = JournalComp->GetAllEntries(false, FGameplayTag::RequestGameplayTag("Journal.Lore"));

for (const FJournalEntry& Entry : MyEntries)
{
    // Entry.Definition -> Başlık, İçerik, Resim
    // Entry.State -> Okundu mu?, Keşif Zamanı
}
```

## Örnek: Günlüğü Kaydetme

Bileşen statik ve dinamik verileri ayırdığı için sadece `JournalStates` haritasını (Map) kaydetmeniz yeterlidir.
```cpp
// SaveGame nesneniz içinde
UPROPERTY()
TMap<FName, FJournalEntryState> SavedJournalStates;

// Kaydederken:
MySaveGame->SavedJournalStates = JournalComponent->JournalStates;

// Yüklerken:
// JournalComponent içinde RestoreState gibi bir fonksiyonla durumu geri yükleyin
JournalComponent->RestoreState(MySaveGame->SavedJournalStates);
```

## API Referansı

### UJournalComponent

| Metot | Açıklama |
|-------|----------|
| `DiscoverEntry` | ID'ye göre bir günlük girdisini açmaya çalışır. Yeni keşfedildiyse true döner. |
| `DiscoverEntriesBatch` | Birden fazla girdiyi aynı anda açar, durum değişimi olayını (event) sadece bir kez tetikler. |
| `MarkEntryAsRead` | Belirtilen girdi için `bIsRead` bayrağını true yapar. |
| `GetEntry` | Tek bir ID için tanım ve durum verisini birleştirerek döner. |
| `GetAllEntries` | Filtrelere (Keşfedilmemiş, Etiketler) göre sıralı bir liste döner. |
| `GetUnreadEntries` | Keşfedilmiş ama henüz okunmamış tüm girdileri döner. |
| `GetDiscoveredCount` | Toplam açılmış girdi sayısını döner. |
| `IsDiscovered` | Bir girdinin açılıp açılmadığını hızlıca kontrol eder. |

### FJournalEntryDefinition (DataTable)

| Özellik | Açıklama |
|---------|----------|
| `Title` | Girdinin görünen başlığı (Text). |
| `Content` | Ana metin içeriği, çoklu satır destekler. |
| `CategoryTag` | Kategorizasyon için GameplayTag (örn. Lore, Tutorial). |
| `EntryImage` | Texture2D için Soft Reference (Bellek dostu). |
| `EntrySound` | SoundBase için Soft Reference (Varsayılanı ezer). |
| `SortOrder` | Liste sıralamasını kontrol etmek için tamsayı. |

### Delegate'ler (Delegates)

| Delegate | Açıklama |
|----------|----------|
| `OnJournalEntryDiscovered` | Tek bir girdi açıldığında hemen tetiklenir. `EntryID` parametresi geçer. |
| `OnJournalStateChanged` | Liste içeriği önemli ölçüde değiştiğinde (Toplu açma, Okundu durumu değişimi) tetiklenir. |

## En İyi Uygulamalar

1. **Soft Reference Kullanımı**: Tanım yapısı (`Definition`) resimler ve sesler için `TSoftObjectPtr` kullanır. Bu, oyun başladığında tüm günlük resimlerinin belleğe yüklenmesini engeller.
2. **Olay Tabanlı UI**: `GetUnreadEntries` fonksiyonunu Tick içinde çağırmayın. UI yenileme fonksiyonunuzu `OnJournalStateChanged` delegate'ine bağlayın.
3. **GameplayTags**: İçerikleri belirli UI sekmeleri için kolayca filtrelemek adına hiyerarşik etiketler kullanın (örn. `Journal.Region1.Notes`).
4. **Doğrulama (Validation)**: DataTable eksikse sistem hata logları basar. Output Log'u mutlaka kontrol edin.
5. **Toplu İşlem**: Oyuncuya aynı anda birden fazla not verirken (örn. Görev tamamlama) UI titremesini önlemek için `DiscoverEntriesBatch` kullanın.

## Lisans

Copyright Epic Games, Inc. All Rights Reserved.