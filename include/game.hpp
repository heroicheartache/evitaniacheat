#pragma once

#include "game_structs.hpp"
#include "memory.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct HeroSnapshot {
    uintptr_t service = 0;
    uintptr_t view = 0;
    uintptr_t vitality = 0;
    uintptr_t storage = 0;
    uintptr_t playerData = 0;
    uintptr_t heroModel = 0;
    uintptr_t movement = 0;
    uintptr_t gameplayCamera = 0;
    uintptr_t hiddenCamera = 0;

    bool attached = false;
    bool loaded = false;
    bool dead = false;
    bool autoFighting = false;
    bool autoSpells = false;
    bool manuallyMoving = false;
    bool isClimbing = false;
    float attackRange = 0.0f;
    float movespeed = 0.0f;

    int heroIndex = -1;
    int heroClass = 0;
    std::string heroName;
    std::string heroId;
    float health = 0.0f;
    float mana = 0.0f;

    Vector3Int cell{};
    bool hasCell = false;
    Vector3Int targetCell{};
    bool hasTargetCell = false;
    Vector3 destination{};
    bool hasDestination = false;
    int direction = 0;
};

struct PetSnapshot {
    uintptr_t ptr = 0;
    std::string name;
    std::string skinGuid;
    int level = 0;
    float currentXp = 0.0f;
    int tier = 0;
    float tierXp = 0.0f;
    int characterId = 0;
    int petSlot = 0;
    bool locked = false;
    bool unlocked = false;
};

struct EnemySnapshot {
    uintptr_t ptr = 0;
    uintptr_t config = 0;
    std::string name;
    std::string scriptedId;
    int level = 0;
    int act = 0;
    float health = 0.0f;
    float lootMultiplier = 0.0f;
    bool alive = false;
    bool ghost = false;
    bool spawnPortal = false;
    bool breach = false;
    bool inTower = false;
    bool movementEnabled = false;
    int direction = 0;
    Vector3Int cell{};
    bool hasCell = false;
};

struct CurrencySnapshot {
    uintptr_t ptr = 0;
    int type = 0;
};

struct InventoryItemSnapshot {
    uintptr_t ptr = 0;
    uintptr_t item = 0;
    std::string name;
    std::string scriptedId;
    std::string guid;
    int64_t amount = 0;
    int32_t level = 0;
    int32_t enhancement = 0;
    int32_t durability = 0;
    bool hasDurability = false;
    bool locked = false;
    bool stackable = false;
};

struct PetUnlockSnapshot {
    uintptr_t item = 0;
    uintptr_t petScriptable = 0;
    std::string petName;
    std::string itemId;
    bool paid = false;
    int32_t defaultTier = 0;
};

struct ItemCatalogSnapshot {
    uintptr_t item = 0;
    std::string name;
};

struct EnhancementEntry {
    std::string key;
    int32_t level = 0;
    uintptr_t valueAddr = 0;
};

struct HourglassSnapshot {
    uintptr_t ptr = 0;
    int32_t level = 0;
    int32_t maxLevel = 0;
    double prestigeCurrency = 0.0;
    double prestigeBank = 0.0;
    int64_t timeEchoes = 0;
    int32_t remortCount = 0;
    int32_t unlockedUpgradeBlocks = 0;
};

struct GameSnapshot {
    bool attached = false;
    bool moduleFound = false;
    DWORD pid = 0;
    uintptr_t gameAssemblyBase = 0;

    HeroSnapshot hero;
    std::vector<PetSnapshot> pets;
    std::vector<EnemySnapshot> enemies;
    std::vector<CurrencySnapshot> currencies;
    std::vector<InventoryItemSnapshot> inventory;
    std::vector<PetUnlockSnapshot> petUnlocks;
    std::vector<ItemCatalogSnapshot> itemCatalog;

    int enemyCount = 0;
    int aliveEnemyCount = 0;
    int petCount = 0;
    int currencyCount = 0;
    int inventoryCount = 0;
    int petUnlockCount = 0;
    int itemCatalogCount = 0;

    uintptr_t playerInventoryService = 0;
    uintptr_t petServiceInstance = 0;
    uintptr_t petsModel = 0;
    uintptr_t hourglassModel = 0;
    uintptr_t runeSystemModel = 0;
    HourglassSnapshot hourglass;
    std::vector<EnhancementEntry> enhancements;
    int enhancementCount = 0;
};

class GameReader {
public:
    explicit GameReader(Memory& memory) : m_mem(memory) {}

    bool Refresh(GameSnapshot& out);

    // Hero
    bool SetHeroAutoFight(bool value);
    bool SetHeroAutoSpells(bool value);
    bool SetHeroAttackRange(float value);
    bool SetHeroHealth(float value);
    bool SetHeroMana(float value);
    bool SetEnhancementLevel(uintptr_t valueAddr, int32_t value);

    // Enemies
    bool SetEnemyHealth(uintptr_t enemy, float value);
    bool SetEnemyAlive(uintptr_t enemy, bool value);

    // Pets
    bool SetPetLevel(uintptr_t pet, int value);
    bool SetPetCurrentXp(uintptr_t pet, float value);
    bool SetPetTier(uintptr_t pet, int value);
    bool SetPetTierXp(uintptr_t pet, float value);
    bool SetPetLocked(uintptr_t pet, bool value);
    bool SetPetUnlocked(uintptr_t pet, bool value);
    bool SetPetCharacterId(uintptr_t pet, int value);
    bool SetPetSlot(uintptr_t pet, int value);
    bool UnlockPet(uintptr_t petScriptable);
    int UnlockAllPets();
    bool EquipPet(uintptr_t petSaveData, int slot);
    bool SetPetEggTimer(int64_t unixTime);

    // Inventory
    bool SetInventoryAmount(uintptr_t itemDetail, int64_t value);
    bool SetItemLevel(uintptr_t itemDetail, int32_t value);
    bool SetItemEnhancement(uintptr_t itemDetail, int32_t value);
    bool SetItemDurability(uintptr_t itemDetail, bool hasValue, int32_t value);
    bool SetItemLocked(uintptr_t itemDetail, bool value);
    bool GrantInventoryItem(uintptr_t item, int64_t amount);

    // Hourglass
    bool SetHourglassLevel(int32_t value);
    bool SetHourglassPrestige(double value);
    bool SetHourglassBank(double value);
    bool SetHourglassTimeEchoes(int64_t value);
    bool SetHourglassRemort(int32_t value);
    bool SetHourglassUnlockBlocks(int32_t value);

    // UI & Tutorials
    bool ShowGameWindow(const char* ns, const char* cls);
    bool ShowPetsWindow();
    int DisableAllTutorials();

    std::vector<uintptr_t> FindAllObjectsOfType(const char* ns, const char* cls, uintptr_t* klassOut = nullptr);

private:
    Memory& m_mem;
    GameSnapshot m_last;
    std::vector<ItemCatalogSnapshot> m_itemCatalog;
    uintptr_t m_itemCatalogDb = 0;

    uintptr_t Singleton(uintptr_t typeInfoRva) const;
    uintptr_t ClassPtr(uintptr_t typeInfoRva) const;
    uintptr_t HourglassModelPtr() const;
    uintptr_t ReadPointerList(uintptr_t listPtr, std::vector<uintptr_t>& out, size_t maxItems = 512) const;
    std::unordered_map<uintptr_t, Vector3Int> ReadEnemyTiles(uintptr_t pathFinder) const;

    template <typename T>
    bool ReadNullable(uintptr_t address, T& out) const;

    bool InvokeRemoteAbs(uintptr_t methodAbs, uintptr_t instance, const std::vector<uintptr_t>& args, uintptr_t* outResult = nullptr) const;
    bool RemoteCallManaged(uintptr_t methodRva, uintptr_t instance, const std::vector<uintptr_t>& args) const;
    uintptr_t RemoteCallManagedRet(uintptr_t methodRva, uintptr_t instance, const std::vector<uintptr_t>& args, bool* ok) const;
    uintptr_t RemoteCallManagedAbs(uintptr_t methodAbs, uintptr_t instance, const std::vector<uintptr_t>& args, bool* ok) const;

    uintptr_t ResolveClassPtr(const char* ns, const char* cls) const;
    uintptr_t GetIl2CppTypeObject(uintptr_t klass) const;
    uintptr_t GetMethodPointer(uintptr_t klass, const char* name, int argsCount) const;
    uintptr_t AllocRemoteString(const char* s) const;
    uintptr_t ResolveTypeInGame(const char* ns, const char* cls);

    void ReadHero(GameSnapshot& out);
    void ReadPets(GameSnapshot& out);
    void ReadEnemies(GameSnapshot& out);
    void ReadCurrencies(GameSnapshot& out);
    void ReadInventory(GameSnapshot& out);
    void ReadPetUnlocks(GameSnapshot& out);
    void ReadItemCatalog(GameSnapshot& out);
    void ReadHourglass(GameSnapshot& out);
    void ReadEnhancements(GameSnapshot& out);
};
