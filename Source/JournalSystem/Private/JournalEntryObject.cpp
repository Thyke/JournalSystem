// Fill out your copyright notice in the Description page of Project Settings.


#include "JournalEntryObject.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(JournalEntryObject)

void UJournalEntryObject::Init(const FJournalEntry& InEntry)
{
	EntryData = InEntry;
}
