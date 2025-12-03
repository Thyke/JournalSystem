// Fill out your copyright notice in the Description page of Project Settings.


#include "JournalComponent.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JournalComponent)

UJournalComponent::UJournalComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Disable ticking to maximize performance. This component is event-driven.
	PrimaryComponentTick.bCanEverTick = false;
}

void UJournalComponent::BeginPlay()
{
	// Critical validation: Ensure a DataTable is assigned.
	if (!JournalDataTable)
	{
		UE_LOG(LogTemp, Error, TEXT("JournalComponent: [BeginPlay] No JournalDataTable assigned on %s! The system will not function."), *GetOwner()->GetName());
	}
}


bool UJournalComponent::DiscoverEntry(FName EntryID)
{
    // 1. Validation: Check if the DataTable is valid.
    if (!JournalDataTable)
    {
        return false;
    }

    // 2. Validation: Check if the EntryID exists in the static definitions.
    // We don't need the data yet, just checking existence.
    if (!JournalDataTable->GetRowMap().Contains(EntryID))
    {
        UE_LOG(LogTemp, Warning, TEXT("JournalComponent: [DiscoverEntry] Attempted to discover invalid EntryID: %s"), *EntryID.ToString());
        return false;
    }

    // 3. Check State: If it's already discovered, we do nothing.
    FJournalEntryState* ExistingState = JournalStates.Find(EntryID);
    if (ExistingState && ExistingState->bIsDiscovered)
    {
        // Already discovered.
        return false;
    }

    // 4. Update State: Create or update the state entry.
    FJournalEntryState& NewState = JournalStates.FindOrAdd(EntryID);
    NewState.bIsDiscovered = true;
    NewState.bIsRead = false; // Mark as unread so the UI can show a "New!" badge.
    NewState.DiscoveryTime = FDateTime::Now();
    
    // 5. Play Sound if Sounds is valid
    USoundBase* SoundToPlay = DefaultDiscoverySound;
    const FJournalEntryDefinition* Definition = JournalDataTable->FindRow<FJournalEntryDefinition>(EntryID, TEXT("AudioLookup"));
    if (Definition && !Definition->EntrySound.IsNull())
    {
        SoundToPlay = Definition->EntrySound.LoadSynchronous();
    }
    if (SoundToPlay)
    {
        UGameplayStatics::PlaySound2D(this, SoundToPlay);
    }
    
    // 6. Broadcast Events
    // Notify specifically about this entry (e.g., for a "Journal Updated" toast notification).
    OnJournalEntryDiscovered.Broadcast(EntryID);
    
    // Notify that the general state of the journal has changed (e.g., to refresh the UI list).
    OnJournalStateChanged.Broadcast();

    UE_LOG(LogTemp, Verbose, TEXT("JournalComponent: Discovered entry %s"), *EntryID.ToString());
    return true;
}

void UJournalComponent::DiscoverEntriesBatch(const TArray<FName>& EntryIDs)
{
    if (!JournalDataTable || EntryIDs.Num() == 0)
    {
        return;
    }

    bool bAnyNewDiscovery = false;

    // Iterate through all requested IDs.
    for (const FName& EntryID : EntryIDs)
    {
        // Verify existence in DataTable first.
        if (!JournalDataTable->GetRowMap().Contains(EntryID))
        {
            continue;
        }

        // Check/Get State.
        FJournalEntryState& State = JournalStates.FindOrAdd(EntryID);
        
        // If not discovered yet, update it.
        if (!State.bIsDiscovered)
        {
            State.bIsDiscovered = true;
            State.bIsRead = false;
            State.DiscoveryTime = FDateTime::Now();

            // Broadcast individual discovery event immediately (for sequential toasts).
            OnJournalEntryDiscovered.Broadcast(EntryID);
            
            bAnyNewDiscovery = true;
        }
    }

    // Only broadcast the heavy "State Changed" event once at the end if anything actually changed.
    if (bAnyNewDiscovery)
    {
        OnJournalStateChanged.Broadcast();
    }
}

void UJournalComponent::MarkEntryAsRead(FName EntryID)
{
    FJournalEntryState* State = JournalStates.Find(EntryID);

    // Only proceed if the entry exists, is discovered, and is currently unread.
    if (State && State->bIsDiscovered && !State->bIsRead)
    {
        State->bIsRead = true;
        
        // Broadcast state change to update UI (remove the "New!" badge).
        OnJournalStateChanged.Broadcast();
        
        UE_LOG(LogTemp, Verbose, TEXT("JournalComponent: Marked entry %s as read"), *EntryID.ToString());
    }
}

bool UJournalComponent::GetEntry(FName EntryID, FJournalEntry& OutEntry) const
{
    if (!JournalDataTable)
    {
        return false;
    }

    // 1. Fetch Static Data (Definition)
    const FJournalEntryDefinition* Definition = JournalDataTable->FindRow<FJournalEntryDefinition>(EntryID, TEXT("JournalComponent::GetEntry"));
    
    if (!Definition)
    {
        return false;
    }

    // 2. Fetch Runtime Data (State)
    // If state doesn't exist in the map, we create a default "Undiscovered" state for the view.
    const FJournalEntryState* StatePtr = JournalStates.Find(EntryID);
    FJournalEntryState DefaultState; 
    
    // 3. Construct the View Struct
    OutEntry.EntryID = EntryID;
    OutEntry.Definition = *Definition;
    OutEntry.State = StatePtr ? *StatePtr : DefaultState;

    return true;
}

TArray<FJournalEntry> UJournalComponent::GetAllEntries(bool bIncludeUndiscovered, FGameplayTag TagFilter)
{
    TArray<FJournalEntry> ResultEntries;

    if (!JournalDataTable)
    {
        return ResultEntries;
    }

    // Iterate over the DataTable to get the canonical list of all possible entries.
    // This ensures we respect the static data's existence and order.
    const TMap<FName, uint8*>& RowMap = JournalDataTable->GetRowMap();

    for (const auto& Pair : RowMap)
    {
        FName RowName = Pair.Key;
        
        // Cast the raw pointer to our definition struct.
        const FJournalEntryDefinition* Definition = reinterpret_cast<const FJournalEntryDefinition*>(Pair.Value);
        if (!Definition)
        {
            continue;
        }

        // Apply Tag Filter if valid.
        // MatchesTag returns true if the filter is empty, or if the entry has the exact tag or a child tag.
        if (TagFilter.IsValid() && !Definition->CategoryTag.MatchesTag(TagFilter))
        {
            continue;
        }

        // Check Discovery State.
        const FJournalEntryState* StatePtr = JournalStates.Find(RowName);
        bool bIsDiscovered = StatePtr && StatePtr->bIsDiscovered;

        // Skip if we shouldn't show undiscovered entries.
        if (!bIncludeUndiscovered && !bIsDiscovered)
        {
            continue;
        }

        // Construct the result item.
        FJournalEntry NewEntry;
        NewEntry.EntryID = RowName;
        NewEntry.Definition = *Definition;
        NewEntry.State = StatePtr ? *StatePtr : FJournalEntryState(); // Default if not found

        ResultEntries.Add(NewEntry);
    }

    // Sort the results based on the Definition's SortOrder.
    // StableSort preserves relative order of elements with equal keys.
    ResultEntries.StableSort([](const FJournalEntry& A, const FJournalEntry& B)
    {
        return A.Definition.SortOrder < B.Definition.SortOrder;
    });

    return ResultEntries;
}

TArray<FJournalEntry> UJournalComponent::GetUnreadEntries() const
{
    TArray<FJournalEntry> UnreadEntries;

    if (!JournalDataTable)
    {
        return UnreadEntries;
    }

    // Iterate specifically over the discovered states (more efficient than iterating the whole table).
    for (const auto& Pair : JournalStates)
    {
        const FName& EntryID = Pair.Key;
        const FJournalEntryState& State = Pair.Value;

        // Filter: Must be Discovered AND Not Read.
        if (State.bIsDiscovered && !State.bIsRead)
        {
            // We need to fetch the definition to return a full FJournalEntry.
            const FJournalEntryDefinition* Definition = JournalDataTable->FindRow<FJournalEntryDefinition>(EntryID, TEXT("JournalComponent::GetUnreadEntries"));
            
            if (Definition)
            {
                FJournalEntry Entry;
                Entry.EntryID = EntryID;
                Entry.Definition = *Definition;
                Entry.State = State;
                
                UnreadEntries.Add(Entry);
            }
        }
    }

    // Optional: Sort unread entries by discovery time (newest first).
    UnreadEntries.Sort([](const FJournalEntry& A, const FJournalEntry& B)
    {
        return A.State.DiscoveryTime > B.State.DiscoveryTime;
    });

    return UnreadEntries;
}

int32 UJournalComponent::GetDiscoveredCount() const
{
    int32 Count = 0;
    for (const auto& Pair : JournalStates)
    {
        if (Pair.Value.bIsDiscovered)
        {
            Count++;
        }
    }
    return Count;
}

int32 UJournalComponent::GetTotalEntriesCount() const
{
    return JournalDataTable ? JournalDataTable->GetRowMap().Num() : 0;
}

bool UJournalComponent::IsDiscovered(FName EntryID) const
{
    const FJournalEntryState* State = JournalStates.Find(EntryID);
    return State && State->bIsDiscovered;
}