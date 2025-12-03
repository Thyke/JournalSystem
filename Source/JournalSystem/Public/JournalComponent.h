// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "JournalEntry.h"
#include "GameplayTagContainer.h"
#include "JournalComponent.generated.h"

// Delegate for when a single entry is discovered (useful for immediate UI toasts/notifications).
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnJournalEntryDiscovered, const FName&, EntryID);

// Delegate for when the journal state changes significantly (e.g., batch update, read status change).
// UI should usually listen to this to refresh the list content.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnJournalStateChanged);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class JOURNALSYSTEM_API UJournalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UJournalComponent(const FObjectInitializer& ObjectInitializer);

protected:
    virtual void BeginPlay() override;

    /**
     * Runtime state of the journal.
     * Maps EntryID (RowName) -> State (Discovered/Read/Time).
     * Only this map is saved to the disk.
     */
    UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Journal Data")
    TMap<FName, FJournalEntryState> JournalStates;
	
	/**
	 * Default entry sound
	 * The default sound to be played if there is no specific sound for the entry.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> DefaultDiscoverySound;
	
    /**
     * The master data table containing all static definitions (Text, Images, Tags).
     * This is the "Source of Truth".
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Configuration")
    UDataTable* JournalDataTable;
public:
    // ==============================================================================
    // Core Discovery Logic
    // ==============================================================================

    /**
     * Attempts to discover a single journal entry.
     * @param EntryID The RowName in the DataTable.
     * @return True if the entry was valid and newly discovered. False if already discovered or invalid.
     */
    UFUNCTION(BlueprintCallable, Category = "Journal|Logic")
    bool DiscoverEntry(FName EntryID);

    /**
     * Batch discovery for multiple entries at once.
     * Useful for unlocking a set of notes when entering a new zone or completing a quest step.
     * More efficient than calling DiscoverEntry in a loop as it triggers events only once.
     * @param EntryIDs Array of RowNames to discover.
     */
    UFUNCTION(BlueprintCallable, Category = "Journal|Logic")
    void DiscoverEntriesBatch(const TArray<FName>& EntryIDs);

    /**
     * Marks an entry as "Read" (removes the "New!" indicator in UI).
     * Usually called when the player clicks on the entry in the Journal Menu.
     */
    UFUNCTION(BlueprintCallable, Category = "Journal|Logic")
    void MarkEntryAsRead(FName EntryID);

    // ==============================================================================
    // Data Retrieval (Getters)
    // ==============================================================================

    /**
     * Combines Static Definition and Runtime State to return a full view for the UI.
     * @param EntryID The ID to look up.
     * @param OutEntry The resulting view struct.
     * @return True if the entry exists in the DataTable.
     */
    UFUNCTION(BlueprintCallable, Category = "Journal|Query")
    bool GetEntry(FName EntryID, FJournalEntry& OutEntry) const;

    /**
     * Gets all entries that match the filter criteria.
     * Optimized to avoid unnecessary copying if possible, but returns by value for Blueprint safety.
     * @param bIncludeUndiscovered If true, returns locked entries as well (useful for showing "???" slots).
     * @param TagFilter Optional. If valid, only returns entries matching this GameplayTag.
     */
    UFUNCTION(BlueprintCallable, Category = "Journal|Query")
    TArray<FJournalEntry> GetAllEntries(bool bIncludeUndiscovered = false, FGameplayTag TagFilter = FGameplayTag());

    /**
     * Returns a list of entries that are Discovered but NOT Read yet.
     * Useful for "You have 3 unread notes" notifications.
     */
    UFUNCTION(BlueprintCallable, Category = "Journal|Query")
    TArray<FJournalEntry> GetUnreadEntries() const;

    // ==============================================================================
    // Progress & Utility
    // ==============================================================================

    UFUNCTION(BlueprintCallable, Category = "Journal|Progress")
    int32 GetDiscoveredCount() const;

    UFUNCTION(BlueprintCallable, Category = "Journal|Progress")
    int32 GetTotalEntriesCount() const;

    /**
     * Checks if an entry is discovered without constructing the full struct.
     * Fast lookup.
     */
    UFUNCTION(BlueprintCallable, Category = "Journal|Query")
    bool IsDiscovered(FName EntryID) const;

    // ==============================================================================
    // Events
    // ==============================================================================

    UPROPERTY(BlueprintAssignable, Category = "Journal|Events")
    FOnJournalEntryDiscovered OnJournalEntryDiscovered;

    UPROPERTY(BlueprintAssignable, Category = "Journal|Events")
    FOnJournalStateChanged OnJournalStateChanged;
};