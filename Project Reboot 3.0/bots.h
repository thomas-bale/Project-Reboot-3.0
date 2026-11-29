#pragma once

#include "FortGameModeAthena.h"
#include "OnlineReplStructs.h"
#include "FortAthenaAIBotController.h"
#include "BuildingContainer.h"
#include "botnames.h"
#include "SoloPracticePolicy.h"

#include <cmath>
#include <random>

class BotPOI
{
	FVector CenterLocation;
	FVector Range; // this just has to be FVector2D
};

class BotPOIEncounter
{
public:
	int NumChestsSearched;
	int NumAmmoBoxesSearched;
	int NumPlayersEncountered;
};

class PlayerBot
{
public:
	static inline UClass* PawnClass = nullptr;
	static inline UClass* ControllerClass = nullptr;

	AController* Controller = nullptr; // This can be 1. AFortAthenaAIBotController OR AFortPlayerControllerAthena
	bool bIsAthenaController = false;
	AFortPlayerPawnAthena* Pawn = nullptr;
	AFortPlayerStateAthena* PlayerState = nullptr;
	BotPOIEncounter currentBotEncounter;
	int TotalPlayersEncountered;
	std::vector<BotPOI> POIsTraveled;
	float NextThinkTime = 0.f;
	float AircraftJumpTime = 0.f;
	float TargetAcquiredTime = 0.f;
	float NextShotTime = 0.f;
	float PatrolHeading = 0.f;
	FVector Steering;
	AFortPlayerPawnAthena* PreviousTarget = nullptr;

	void OnPlayerEncountered()
	{
		currentBotEncounter.NumPlayersEncountered++;
		TotalPlayersEncountered++;
	}

	void MoveToNewPOI()
	{

	}

	static bool ShouldUseAIBotController()
	{
		return false;
		return Fortnite_Version >= 11 && Engine_Version < 500;
	}

	static void InitializeBotClasses()
	{
		static auto BlueprintGeneratedClassClass = FindObject<UClass>(L"/Script/Engine.BlueprintGeneratedClass");

		if (!ShouldUseAIBotController())
		{
			PawnClass = FindObject<UClass>(L"/Game/Athena/PlayerPawn_Athena.PlayerPawn_Athena_C");
			ControllerClass = AFortPlayerControllerAthena::StaticClass();
		}
		else
		{
			PawnClass = LoadObject<UClass>(L"/Game/Athena/AI/Phoebe/BP_PlayerPawn_Athena_Phoebe.BP_PlayerPawn_Athena_Phoebe_C", BlueprintGeneratedClassClass);
			// ControllerClass = PawnClass->CreateDefaultObject()->GetAIControllerClass();
		}

		if (/* !ControllerClass
			|| */ !PawnClass
			)
		{
			LOG_ERROR(LogBots, "Failed to find a class for the bots!");
			return;
		}
	}

	static bool IsReadyToSpawnBot()
	{
		return PawnClass;
	}

	void SetupInventory()
	{
		auto GameState = Cast<AFortGameStateAthena>(GetWorld()->GetGameState());
		auto GameMode = Cast<AFortGameModeAthena>(GetWorld()->GetGameMode());

		if (!ShouldUseAIBotController()) // TODO REWRITE
		{
			AFortInventory** Inventory = nullptr;

			if (auto FortPlayerController = Cast<AFortPlayerController>(Controller))
			{
				Inventory = &FortPlayerController->GetWorldInventory();
			}
			else
			{
				if (auto FortAthenaAIBotController = Cast<AFortAthenaAIBotController>(Controller))
				{
					static auto InventoryOffset = Controller->GetOffset("Inventory");
					Inventory = Controller->GetPtr<AFortInventory*>(InventoryOffset);
				}
			}

			if (!Inventory)
			{
				LOG_ERROR(LogBots, "No inventory pointer!");

				Pawn->K2_DestroyActor();
				Controller->K2_DestroyActor();
				return;
			}

			static auto FortInventoryClass = FindObject<UClass>(L"/Script/FortniteGame.FortInventory"); // AFortInventory::StaticClass()
			*Inventory = GetWorld()->SpawnActor<AFortInventory>(FortInventoryClass, FTransform{}, CreateSpawnParameters(ESpawnActorCollisionHandlingMethod::AlwaysSpawn, false, Controller));

			if (!*Inventory)
			{
				LOG_ERROR(LogBots, "Failed to spawn Inventory!");

				Pawn->K2_DestroyActor();
				Controller->K2_DestroyActor();
				return;
			}

			(*Inventory)->GetInventoryType() = EFortInventoryType::World;

			if (auto FortPlayerController = Cast<AFortPlayerController>(Controller))
			{
				static auto bHasInitializedWorldInventoryOffset = FortPlayerController->GetOffset("bHasInitializedWorldInventory");
				FortPlayerController->Get<bool>(bHasInitializedWorldInventoryOffset) = true;
			}

			// if (false)
			{
				if (Inventory)
				{
					auto& StartingItems = GameMode->GetStartingItems();

					for (int i = 0; i < StartingItems.Num(); ++i)
					{
						auto& StartingItem = StartingItems.at(i, FItemAndCount::GetStructSize());

						// TODO: Check if it is FortSmartBuildingItemDefinition

						(*Inventory)->AddItem(StartingItem.GetItem(), nullptr, StartingItem.GetCount());
					}

					if (auto FortPlayerController = Cast<AFortPlayerController>(Controller))
					{
						UFortItem* PickaxeInstance = FortPlayerController->AddPickaxeToInventory();

						if (PickaxeInstance)
						{
							FortPlayerController->ServerExecuteInventoryItemHook(FortPlayerController, PickaxeInstance->GetItemEntry()->GetItemGuid());
						}
					}

					(*Inventory)->Update();
				}
			}
		}
	}

	void PickRandomLoadout()
	{
		auto AllHeroTypes = GetAllObjectsOfClass(FindObject<UClass>(L"/Script/FortniteGame.FortHeroType"));
		std::vector<UFortItemDefinition*> AthenaHeroTypes;

		UFortItemDefinition* HeroType = FindObject<UFortItemDefinition>(L"/Game/Athena/Heroes/HID_030_Athena_Commando_M_Halloween.HID_030_Athena_Commando_M_Halloween");

		for (int i = 0; i < AllHeroTypes.size(); ++i)
		{
			auto CurrentHeroType = (UFortItemDefinition*)AllHeroTypes.at(i);

			if (CurrentHeroType->GetPathName().starts_with("/Game/Athena/Heroes/"))
				AthenaHeroTypes.push_back(CurrentHeroType);
		}

		if (AthenaHeroTypes.size())
		{
			HeroType = AthenaHeroTypes.at(std::rand() % AthenaHeroTypes.size());
		}

		static auto HeroTypeOffset = PlayerState->GetOffset("HeroType");
		PlayerState->Get(HeroTypeOffset) = HeroType;
	}

	void ApplyCosmeticLoadout()
	{
		static auto HeroTypeOffset = PlayerState->GetOffset("HeroType");
		const auto CurrentHeroType = PlayerState->Get(HeroTypeOffset);

		if (!CurrentHeroType)
		{
			LOG_WARN(LogBots, "CurrentHeroType called with an invalid HeroType!");
			return;
		}

		ApplyHID(Pawn, CurrentHeroType, true);
	}

	void SetName(const FString& NewName)
	{
		if (// true ||
			Fortnite_Version < 9
			)
		{
			if (auto PlayerController = Cast<APlayerController>(Controller))
			{
				PlayerController->ServerChangeName(NewName);
			}
		}
		else
		{
			auto GameMode = Cast<AFortGameModeAthena>(GetWorld()->GetGameMode());
			GameMode->ChangeName(Controller, NewName, true);
		}

		PlayerState->OnRep_PlayerName(); // ?
	}

	FString GetRandomName()
	{
		static int CurrentBotNum = 1;
		std::wstring BotNumWStr;
		FString NewName;

		if (Fortnite_Version < 9)
		{
			BotNumWStr = std::to_wstring(CurrentBotNum++);
			NewName = (L"RebootBot" + BotNumWStr).c_str();
		}
		else
		{
			if (Fortnite_Version < 11 || PlayerBotNames.empty())
			{
				BotNumWStr = std::to_wstring(CurrentBotNum++ + 200);
				NewName = (std::format(L"Anonymous[{}]", BotNumWStr)).c_str();
			}
			else
			{
				NewName = PlayerBotNames.back();
				PlayerBotNames.pop_back();
			}
		}

		return NewName;
	}

	void Initialize(const FTransform& SpawnTransform, AActor* InSpawnLocator)
	{
		auto GameState = Cast<AFortGameStateAthena>(GetWorld()->GetGameState());
		auto GameMode = Cast<AFortGameModeAthena>(GetWorld()->GetGameMode());

		if (!IsReadyToSpawnBot())
		{
			LOG_ERROR(LogBots, "We are not prepared to spawn a bot!");
			return;
		}

		if (!ShouldUseAIBotController())
		{
			Controller = GetWorld()->SpawnActor<AController>(ControllerClass);
			Pawn = GetWorld()->SpawnActor<AFortPlayerPawnAthena>(PawnClass, SpawnTransform, CreateSpawnParameters(ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn));
			if (Controller)
				PlayerState = Cast<AFortPlayerStateAthena>(Controller->GetPlayerState());
		}
		else
		{
			Pawn = GameMode->GetServerBotManager()->GetCachedBotMutator()->SpawnBot(PawnClass, InSpawnLocator, SpawnTransform.Translation, SpawnTransform.Rotation.Rotator(), false);

			if (Fortnite_Version < 17 && Pawn)
				Controller = Cast<AFortAthenaAIBotController>(Pawn->GetController());
			else if (Pawn)
				Controller = GetWorld()->SpawnActor<AFortAthenaAIBotController>(Pawn->GetAIControllerClass());

			if (Controller)
				PlayerState = Cast<AFortPlayerStateAthena>(Controller->GetPlayerState());
		}

		if (!Controller || !Pawn || !PlayerState)
		{
			LOG_ERROR(LogBots, "Failed to spawn controller, pawn or playerstate ({} {} {})!", Controller != nullptr, Pawn != nullptr, PlayerState != nullptr);
			if (Pawn) Pawn->K2_DestroyActor();
			if (Controller) Controller->K2_DestroyActor();
			Pawn = nullptr;
			Controller = nullptr;
			return;
		}

		PlayerState->SetIsBot(true);

		if (Controller->GetPawn() != Pawn)
		{
			Controller->Possess(Pawn);
		}

		FString BotNewName = GetRandomName();
		
		LOG_INFO(LogBots, "BotNewName: {}", BotNewName.ToString());
		SetName(BotNewName);

		PlayerState->GetTeamIndex() = GameMode->Athena_PickTeamHook(GameMode, 0, Controller);

		static auto SquadIdOffset = PlayerState->GetOffset("SquadId", false);

		if (SquadIdOffset != -1)
			PlayerState->GetSquadId() = PlayerState->GetTeamIndex() - NumToSubtractFromSquadId;

		GameState->AddPlayerStateToGameMemberInfo(PlayerState);

		Pawn->SetHealth(100);
		Pawn->SetMaxHealth(100);

		auto PlayerAbilitySet = GetPlayerAbilitySet();
		auto AbilitySystemComponent = PlayerState->GetAbilitySystemComponent();

		if (PlayerAbilitySet && AbilitySystemComponent)
		{
			PlayerAbilitySet->GiveToAbilitySystem(AbilitySystemComponent);
		}

		SetupInventory();
		if (Controller->IsActorBeingDestroyed() || Pawn->IsActorBeingDestroyed())
		{
			Controller = nullptr;
			Pawn = nullptr;
			return;
		}
		PickRandomLoadout();
		ApplyCosmeticLoadout();

		if (!ShouldUseAIBotController())
		{
			++GameState->GetPlayersLeft();
			GameState->OnRep_PlayersLeft();
		}

		if (auto FortPlayerControllerAthena = Cast<AFortPlayerControllerAthena>(Controller))
		{
			GameMode->GetAlivePlayers().Add(FortPlayerControllerAthena);
		}

		LOG_INFO(LogDev, "Finished spawning bot!")
	}
};

static inline std::vector<PlayerBot> AllPlayerBotsToTick;

namespace Bots
{
	static int GetSoloPracticeCount()
	{
		if (Fortnite_Version != 4.5 || Globals::bCreative ||
			!PlaylistName.ends_with(".Playlist_DefaultSolo")) return 0;
		char Value[16] = {};
		const auto Length = GetEnvironmentVariableA("REBOOT_SOLO_BOTS", Value, sizeof(Value));
		return Length < sizeof(Value) ? SoloPractice::ParseBotCount({ Value, Length }) : 0;
	}

	static float RandomPracticeValue()
	{
		static std::mt19937 Generator(std::random_device{}());
		return std::uniform_real_distribution<float>(0.f, 1.f)(Generator);
	}

	static AController* SpawnBot(FTransform SpawnTransform, AActor* InSpawnLocator)
	{
		auto playerBot = PlayerBot();
		playerBot.Initialize(SpawnTransform, InSpawnLocator);
		if (playerBot.Controller)
		{
			playerBot.PatrolHeading = RandomPracticeValue() * 6.283185f;
			AllPlayerBotsToTick.push_back(playerBot);
		}
		return playerBot.Controller;
	}

	static void SpawnBotsAtPlayerStarts(int AmountOfBots)
	{
		AllPlayerBotsToTick.clear();
		PlayerBot::InitializeBotClasses();
		static auto StartClass = FindObject<UClass>(L"/Script/FortniteGame.FortPlayerStartWarmup");
		if (!StartClass || !PlayerBot::IsReadyToSpawnBot()) return;
		auto Starts = UGameplayStatics::GetAllActorsOfClass(GetWorld(), StartClass);
		for (int Index = 0; Index < AmountOfBots && Index < Starts.Num(); ++Index)
		{
			if (auto Start = Starts.at(Index))
				SpawnBot(Start->GetTransform(), Start);
		}
		Starts.Free();
		LOG_INFO(LogBots, "Spawned {} of {} solo practice bots", AllPlayerBotsToTick.size(), AmountOfBots);
	}

	static FVector GroundDirection(FVector Offset)
	{
		const auto Length = std::hypot(Offset.X, Offset.Y);
		return Length > 1.f ? FVector{ Offset.X / Length, Offset.Y / Length, 0.f } : FVector{};
	}

	static void Tick()
	{
		if (AllPlayerBotsToTick.empty()) return;
		auto World = GetWorld();
		if (!World) return;
		auto GameState = Cast<AFortGameStateAthena>(World->GetGameState());
		auto GameMode = Cast<AFortGameModeAthena>(World->GetGameMode());
		if (!GameState || !GameMode) return;

		const auto Phase = GameState->GetGamePhase();
		if (Phase != EAthenaGamePhase::Aircraft && Phase != EAthenaGamePhase::SafeZones) return;

		static auto Move = FindObject<UFunction>(L"/Script/Engine.Pawn.AddMovementInput");
		static auto See = FindObject<UFunction>(L"/Script/Engine.Controller.LineOfSightTo");
		static auto Aim = FindObject<UFunction>(L"/Script/Engine.Controller.SetControlRotation");
		static auto Damage = FindObject<UFunction>(L"/Script/Engine.GameplayStatics.ApplyDamage");
		static auto Jump = FindObject<UFunction>(L"/Script/FortniteGame.FortPlayerControllerAthena.ServerAttemptAircraftJump");
		const auto Now = UGameplayStatics::GetTimeSeconds(World);
		auto& Alive = GameMode->GetAlivePlayers();

		for (auto& Bot : AllPlayerBotsToTick)
		{
			AFortPlayerControllerAthena* Controller = nullptr;
			for (int Index = 0; Index < Alive.Num(); ++Index)
			{
				if (Alive.at(Index) == Bot.Controller)
				{
					Controller = Alive.at(Index);
					break;
				}
			}
			if (!Controller || Controller->IsActorBeingDestroyed()) continue;
			auto State = Cast<AFortPlayerStateAthena>(Controller->GetPlayerState());
			if (!State) continue;

			if (Phase == EAthenaGamePhase::Aircraft)
			{
				if (Bot.AircraftJumpTime == 0.f) Bot.AircraftJumpTime = Now + 4.f + RandomPracticeValue() * 12.f;
				if (Jump && State->IsInAircraft() && Now >= Bot.AircraftJumpTime)
				{
					FRotator Rotation{};
					Controller->ProcessEvent(Jump, &Rotation);
					Bot.AircraftJumpTime = Now + 3.f;
				}
				continue;
			}

			auto Pawn = Cast<AFortPlayerPawnAthena>(Controller->GetPawn());
			if (!Pawn || Pawn->IsActorBeingDestroyed() || Pawn->IsDBNO()) continue;
			if (Bot.NextThinkTime <= Now)
			{
				Bot.NextThinkTime = Now + 0.2f;
				auto Position = Pawn->GetActorLocation();
				float DistanceSquared = SoloPractice::SightRange * SoloPractice::SightRange;
				AFortPlayerPawnAthena* Target = nullptr;
				for (int Index = 0; See && Index < Alive.Num(); ++Index)
				{
					auto Rival = Alive.at(Index);
					if (!Rival || Rival == Controller || Rival->IsActorBeingDestroyed()) continue;
					auto RivalState = Cast<AFortPlayerStateAthena>(Rival->GetPlayerState());
					auto RivalPawn = Cast<AFortPlayerPawnAthena>(Rival->GetPawn());
					if (!RivalState || RivalState->IsInAircraft() || RivalState->GetTeamIndex() == State->GetTeamIndex() ||
						!RivalPawn || RivalPawn->IsActorBeingDestroyed() || RivalPawn->IsDBNO()) continue;

					const auto CandidateDistance = (RivalPawn->GetActorLocation() - Position).SizeSquared();
					if (CandidateDistance >= DistanceSquared) continue;
					struct { AActor* Other; FVector ViewPoint; bool AlternateChecks; bool Visible; } Sight{ RivalPawn, {}, false, false };
					Controller->ProcessEvent(See, &Sight);
					if (!Sight.Visible) continue;
					Target = RivalPawn;
					DistanceSquared = static_cast<float>(CandidateDistance);
				}

				if (Target != Bot.PreviousTarget) Bot.TargetAcquiredTime = Now;
				Bot.PreviousTarget = Target;
				if (!Target)
				{
					Bot.PatrolHeading += (RandomPracticeValue() - 0.5f) * 0.35f;
					Bot.Steering = FVector{ std::cos(Bot.PatrolHeading), std::sin(Bot.PatrolHeading), 0.f };
				}
				else
				{
					auto Offset = Target->GetActorLocation() - Position;
					const auto Direction = GroundDirection(Offset);
					const auto Distance = std::sqrt(DistanceSquared);
					Bot.Steering = Distance > 2200.f ? Direction : FVector{ -Direction.Y, Direction.X, 0.f };
					if (Aim)
					{
						constexpr float Degrees = 57.2957795f;
						FRotator Rotation{ std::atan2(Offset.Z, std::hypot(Offset.X, Offset.Y)) * Degrees,
							std::atan2(Offset.Y, Offset.X) * Degrees, 0.f };
						Controller->ProcessEvent(Aim, &Rotation);
					}
					if (Damage && Now >= Bot.NextShotTime && SoloPractice::CanShoot(Distance, Now - Bot.TargetAcquiredTime))
					{
						Bot.NextShotTime = Now + SoloPractice::ShotInterval + RandomPracticeValue() * 0.35f;
						if (RandomPracticeValue() < SoloPractice::HitProbability(Distance))
						{
							struct { AActor* Target; float Amount; AController* Instigator; AActor* Causer; UClass* Type; float Result; }
								Hit{ Target, 18.f, Controller, Pawn, nullptr, 0.f };
							UGameplayStatics::StaticClass()->ProcessEvent(Damage, &Hit);
						}
					}
				}
			}

			if (Move)
			{
				struct { FVector Direction; float Scale; bool Force; } Input{ Bot.Steering, 1.f, true };
				Pawn->ProcessEvent(Move, &Input);
			}
		}
	}
}

namespace Bosses
{

}
