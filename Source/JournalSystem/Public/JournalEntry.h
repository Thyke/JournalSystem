#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "JournalEntry.generated.h"

/**
 * FJournalEntryDefinition
 * * Represents the static data of a journal entry. 
 * This struct is intended to be used within a DataTable.
 * Because this data is static (read-only at runtime), it will NOT be saved in the SaveGame file.
 */
USTRUCT(BlueprintType)
struct JOURNALSYSTEM_API FJournalEntryDefinition : public FTableRowBase
{
    GENERATED_BODY()

public:
    FJournalEntryDefinition()
        : Title(FText::GetEmpty())
        , Content(FText::GetEmpty())
        , SortOrder(0)
    {}

    // The display title of the entry.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
    FText Title;

    // The main body text of the entry.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI", meta = (MultiLine = true))
    FText Content;

    // Replaces the old Enum. Allows for flexible categorization (e.g., "Journal.Type.Lore", "Journal.Type.Clue").
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
    FGameplayTag CategoryTag;

    // Optional: An icon or image associated with this entry.
    // Using TSoftObjectPtr to prevent loading the texture into memory until it's actually displayed in the UI.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
    TSoftObjectPtr<UTexture2D> EntryImage;
    
    // Entry sound
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
    TSoftObjectPtr<USoundBase> EntrySound;

    // Default sort order in the list. Can be overridden by logic if needed.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration")
    int32 SortOrder;
};

/**
 * FJournalEntryState
 * * Represents the dynamic, runtime state of a journal entry.
 * This is the ONLY struct that needs to be serialized into the SaveGame.
 */
USTRUCT(BlueprintType)
struct JOURNALSYSTEM_API FJournalEntryState
{
    GENERATED_BODY()

public:
    FJournalEntryState()
        : bIsDiscovered(false)
        , bIsRead(false)
        , DiscoveryTime(0)
    {}

    // Has the player found this entry?
    UPROPERTY(SaveGame, BlueprintReadOnly, Category = "State")
    bool bIsDiscovered;

    // Has the player actually opened/read this entry in the menu? 
    // Useful for showing "New!" indicators in the UI.
    UPROPERTY(SaveGame, BlueprintReadOnly, Category = "State")
    bool bIsRead;

    // The exact time when the entry was discovered.
    UPROPERTY(SaveGame, BlueprintReadOnly, Category = "State")
    FDateTime DiscoveryTime;
};

/**
 * FJournalEntry
 * * A transient struct used to pass data to the UI.
 * Combines the static definition (from DataTable) and the runtime state (from SaveGame/Memory).
 * This struct should NOT be saved or stored permanently.
 */
USTRUCT(BlueprintType)
struct JOURNALSYSTEM_API FJournalEntry
{
    GENERATED_BODY()

public:
    FJournalEntry() {}

    FJournalEntry(const FName& InID, const FJournalEntryDefinition& InDef, const FJournalEntryState& InState)
        : EntryID(InID)
        , Definition(InDef)
        , State(InState)
    {}

    // The unique ID (RowName) of the entry.
    UPROPERTY(BlueprintReadOnly, Category = "Data")
    FName EntryID;

    // The static data (Title, Content, etc.)
    UPROPERTY(BlueprintReadOnly, Category = "Data")
    FJournalEntryDefinition Definition;

    // The runtime state (Discovered, Read, Time)
    UPROPERTY(BlueprintReadOnly, Category = "Data")
    FJournalEntryState State;
};