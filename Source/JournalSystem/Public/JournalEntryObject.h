// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "JournalEntry.h"
#include "JournalEntryObject.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class JOURNALSYSTEM_API UJournalEntryObject : public UObject
{
	GENERATED_BODY()
public:
	// Veriyi burada tutuyoruz
	UPROPERTY(BlueprintReadOnly, Category = "Journal")
	FJournalEntry EntryData;

	// Hızlı oluşturma için yardımcı fonksiyon
	void Init(const FJournalEntry& InEntry);
};
