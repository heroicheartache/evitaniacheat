#pragma once

#include <cstdint>

// Evitania Online (Unity 6000.5.8f1 / IL2CPP x64)
// Target module: GameAssembly.dll

namespace Offsets {
    namespace Runtime {
        constexpr uintptr_t Il2CppObject_Klass        = 0x00;
        constexpr uintptr_t Il2CppObject_Monitor      = 0x08;
        constexpr uintptr_t UnityObject_CachedPtr     = 0x10;
        constexpr uintptr_t Il2CppClass_StaticFields  = 0xA0;

        constexpr uintptr_t Il2CppString_Length       = 0x10;
        constexpr uintptr_t Il2CppString_Chars        = 0x14;
        constexpr uintptr_t Il2CppArray_MaxLength     = 0x18;
        constexpr uintptr_t Il2CppArray_Data          = 0x20;
        constexpr uintptr_t Il2CppList_Items          = 0x10;
        constexpr uintptr_t Il2CppList_Size           = 0x18;
        constexpr uintptr_t Il2CppDict_Entries        = 0x18;
        constexpr uintptr_t Il2CppDict_Count          = 0x20;
    }

    // GameAssembly.dll export RVAs used for remote managed invocation.
    namespace ExportRva {
        constexpr uintptr_t il2cpp_domain_get                 = 0x624E60;
        constexpr uintptr_t il2cpp_thread_attach              = 0x625B10;
        constexpr uintptr_t il2cpp_thread_detach              = 0x625B30;
        constexpr uintptr_t il2cpp_class_from_name            = 0x624B20;
        constexpr uintptr_t il2cpp_class_get_type             = 0x52EFC0;
        constexpr uintptr_t il2cpp_type_get_object            = 0x625D10;
        constexpr uintptr_t il2cpp_class_get_method_from_name = 0x624BD0;
        constexpr uintptr_t il2cpp_domain_get_assemblies      = 0x624E70;
        constexpr uintptr_t il2cpp_assembly_get_image         = 0x5FD470;
    }

    // Managed method RVAs relative to GameAssembly.dll base.
    namespace MethodRva {
        constexpr uintptr_t PlayerInventoryService_GrantItem       = 0x860C20;  // (Item, long, string)
        constexpr uintptr_t PetService_UnlockPet                   = 0x871480;  // (PetScriptable)
        constexpr uintptr_t PetService_ActivatePet                 = 0x86EF50;  // (Pet, int slot)
        constexpr uintptr_t PetService_SetActivePet                = 0x870EF0;  // (Pet, int slot, int characterId)
        constexpr uintptr_t UIService_ChangeWindow                 = 0x8B2540;  // (Type, bool systemPriority)
        constexpr uintptr_t UnityEngine_Object_FindObjectsOfTypeAll = 0x3DCD360; // (Type) -> Object[]
    }

    // TypeInfo pointer RVAs relative to GameAssembly.dll base.
    namespace TypeInfo {
        constexpr uintptr_t Services_HeroService                        = 0x561C488;
        constexpr uintptr_t Services_PetService                         = 0x56CBE30;
        constexpr uintptr_t Services_Save_PlayerDataStorageService      = 0x56D2028;
        constexpr uintptr_t PlayerInventoryService                      = 0x56D2A68;
        constexpr uintptr_t Items_ItemDatabase                          = 0x5679800;
        constexpr uintptr_t Items_Usable_PetUnlockItem                  = 0x56CC3E0;
    }

    namespace Fields {
        namespace HeroService {
            constexpr uintptr_t PlayerDataStorage = 0x10;
            constexpr uintptr_t GameplayCamera    = 0x48;
            constexpr uintptr_t PathFinderService = 0x50;
            constexpr uintptr_t HudRegistry       = 0x58;
            constexpr uintptr_t View              = 0x68;
            constexpr uintptr_t Vitality          = 0x70;
            constexpr uintptr_t IsDead            = 0x78;
            constexpr uintptr_t IsLoaded          = 0x79;
            constexpr uintptr_t IsAutoFighting    = 0x7B;
            constexpr uintptr_t IsManuallyMoving  = 0x7C;
            constexpr uintptr_t IsAutoSpells      = 0x7D;
            constexpr uintptr_t AttackRange       = 0x88;
        }

        namespace PlayerCharacter {
            constexpr uintptr_t MovementControl = 0x80;
            constexpr uintptr_t Direction       = 0xC0;
            constexpr uintptr_t IsClimbing      = 0xD8;
        }

        namespace MovementControl {
            constexpr uintptr_t DestinationPoint = 0x40;
            constexpr uintptr_t Target           = 0x58;
            constexpr uintptr_t PreviousCell     = 0x68;
            constexpr uintptr_t Movespeed        = 0x98;
        }

        namespace GameplayCamera {
            constexpr uintptr_t HiddenWorldCamera = 0x50;
        }

        namespace PlayerDataStorageService {
            constexpr uintptr_t PlayerDataModel = 0x40;
        }

        namespace PlayerDataModel {
            constexpr uintptr_t Heroes     = 0x20;
            constexpr uintptr_t Currency   = 0x30;
            constexpr uintptr_t Pets       = 0x48;
            constexpr uintptr_t RuneSystem = 0x88;
            constexpr uintptr_t Hourglass  = 0xC0;
            constexpr uintptr_t Tutorials  = 0x108;
        }

        namespace HeroesModel {
            constexpr uintptr_t LastSelectedHero = 0x10;
            constexpr uintptr_t Heroes           = 0x18;
        }

        namespace HeroModel {
            constexpr uintptr_t HeroId       = 0x10;
            constexpr uintptr_t Name         = 0x18;
            constexpr uintptr_t Health       = 0x20;
            constexpr uintptr_t Mana         = 0x24;
            constexpr uintptr_t Enhancements = 0x28;
            constexpr uintptr_t HeroClass    = 0x38;
            constexpr uintptr_t Inventory    = 0x68;
        }

        namespace PetService {
            constexpr uintptr_t LoadedModel = 0x38;
            constexpr uintptr_t PetData     = 0x48;
        }

        namespace PetData {
            constexpr uintptr_t RuntimePets = 0x18;
        }

        namespace Pet {
            constexpr uintptr_t State = 0x48;
        }

        namespace PetsModel {
            constexpr uintptr_t PetSaveData   = 0x18;
            constexpr uintptr_t LastPetEggUtc = 0x20;
        }

        namespace PetSaveData {
            constexpr uintptr_t PetName     = 0x10;
            constexpr uintptr_t Level       = 0x18;
            constexpr uintptr_t CurrentXp   = 0x1C;
            constexpr uintptr_t Tier        = 0x20;
            constexpr uintptr_t TierXp      = 0x24;
            constexpr uintptr_t SkinGuid    = 0x28;
            constexpr uintptr_t Locked      = 0x30;
            constexpr uintptr_t CharacterId = 0x34;
            constexpr uintptr_t PetSlot     = 0x38;
            constexpr uintptr_t IsUnlocked  = 0x3C;
        }

        namespace PathFinderService {
            constexpr uintptr_t EnemyRegistry = 0x10;
            constexpr uintptr_t EnemyTiles    = 0x18;
        }

        namespace EnemyRegistry {
            constexpr uintptr_t AllEnemies = 0x10;
            constexpr uintptr_t AliveCache = 0x18;
        }

        namespace EnemyNpcController {
            constexpr uintptr_t MovementEnabled  = 0x20;
            constexpr uintptr_t Config           = 0x28;
            constexpr uintptr_t IsGhost          = 0x30;
            constexpr uintptr_t IsSpawnPortalMob = 0x31;
            constexpr uintptr_t IsBreachMob      = 0x32;
            constexpr uintptr_t LootMultiplier   = 0x34;
            constexpr uintptr_t Alive            = 0x3C;
            constexpr uintptr_t IsInTower        = 0x48;
            constexpr uintptr_t Direction        = 0x60;
            constexpr uintptr_t CurrentHealth    = 0x90;
        }

        namespace EnemyCard {
            constexpr uintptr_t UniqueName   = 0x20;
            constexpr uintptr_t ScriptedId   = 0x28;
            constexpr uintptr_t MonsterLevel = 0x48;
            constexpr uintptr_t Act          = 0x4C;
        }

        namespace CurrencyModel {
            constexpr uintptr_t Currencies = 0x10;
        }

        namespace CurrencyData {
            constexpr uintptr_t Type = 0x10;
        }

        namespace ItemDatabase {
            constexpr uintptr_t Items = 0x18;
        }

        namespace Item {
            constexpr uintptr_t Guid       = 0x18;
            constexpr uintptr_t ScriptedId = 0x20;
            constexpr uintptr_t Stackable  = 0x30;
        }

        namespace PetUnlockItem {
            constexpr uintptr_t PetScriptable = 0x68;
        }

        namespace PetScriptable {
            constexpr uintptr_t PetName     = 0x18;
            constexpr uintptr_t DefaultTier = 0x20;
            constexpr uintptr_t Paid        = 0x24;
        }

        namespace ItemDetail {
            constexpr uintptr_t Item          = 0x10;
            constexpr uintptr_t Amount        = 0x18;
            constexpr uintptr_t Guid          = 0x20;
            constexpr uintptr_t Level         = 0x28;
            constexpr uintptr_t Enhancement   = 0x2C;
            constexpr uintptr_t HasDurability = 0x30;
            constexpr uintptr_t Durability    = 0x34;
            constexpr uintptr_t Locked        = 0x38;
        }

        namespace HourglassModel {
            constexpr uintptr_t Level                 = 0x10;
            constexpr uintptr_t MaxLevel              = 0x14;
            constexpr uintptr_t PrestigeCurrency      = 0x20;
            constexpr uintptr_t PrestigeBank          = 0x28;
            constexpr uintptr_t UnlockedUpgradeBlocks = 0x50;
            constexpr uintptr_t TimeEchoes            = 0x80;
            constexpr uintptr_t RemortCount           = 0xA0;
        }

        namespace Tutorials {
            constexpr uintptr_t Model_Entries        = 0x18;
            constexpr uintptr_t Model_HeroEntries    = 0x20;
            constexpr uintptr_t HeroModel_Entries    = 0x20;
            constexpr uintptr_t ProgressEntry_Status = 0x18;
            constexpr uintptr_t Library_IsEnabled    = 0x18;
            constexpr uintptr_t Library_Tutorials    = 0x20;
            constexpr uintptr_t GuidedFlow_Flows     = 0x18;
            constexpr uintptr_t Config_IsEnabled     = 0x20;
        }

        namespace Zenject {
            constexpr uintptr_t ProjectContext_Instance  = 0x20;
            constexpr uintptr_t ProjectContext_Container = 0x60;
            constexpr uintptr_t SceneContext_Container   = 0xA8;
            constexpr uintptr_t HudRegistry_Current      = 0x10;
            constexpr uintptr_t HudController_Container  = 0x70;
        }
    } // namespace Fields
} // namespace Offsets
