#include "game.hpp"
#include "offsets.hpp"

#include <algorithm>
#include <cstring>
#include <unordered_set>

namespace R = Offsets::Runtime;
namespace F = Offsets::Fields;

uintptr_t GameReader::Singleton(uintptr_t typeInfoRva) const {
    const uintptr_t klass = ClassPtr(typeInfoRva);
    if (!klass)
        return 0;

    const uintptr_t staticFields = m_mem.ReadPtr(klass + R::Il2CppClass_StaticFields);
    if (!Memory::IsValidPointer(staticFields))
        return 0;

    return m_mem.ReadPtr(staticFields);
}

uintptr_t GameReader::ClassPtr(uintptr_t typeInfoRva) const {
    const uintptr_t base = m_mem.GameAssemblyBase();
    if (!base)
        return 0;

    const uintptr_t klass = m_mem.ReadPtr(base + typeInfoRva);
    return Memory::IsValidPointer(klass) ? klass : 0;
}

uintptr_t GameReader::HourglassModelPtr() const {
    const uintptr_t model = m_last.hourglass.ptr ? m_last.hourglass.ptr : m_last.hourglassModel;
    return Memory::IsValidPointer(model) ? model : 0;
}

uintptr_t GameReader::ReadPointerList(uintptr_t listPtr, std::vector<uintptr_t>& out, size_t maxItems) const {
    out.clear();
    if (!Memory::IsValidPointer(listPtr))
        return 0;

    const uintptr_t items = m_mem.ReadPtr(listPtr + R::Il2CppList_Items);
    const int32_t size = m_mem.ReadI32(listPtr + R::Il2CppList_Size);
    if (!Memory::IsValidPointer(items) || size <= 0)
        return items;

    const uint64_t maxLength = m_mem.ReadOr<uint64_t>(items + R::Il2CppArray_MaxLength, 0);
    size_t count = static_cast<size_t>(std::min<int64_t>(size, static_cast<int64_t>(maxLength)));
    count = std::min(count, maxItems);
    if (!count)
        return items;

    std::vector<uintptr_t> raw(count);
    if (!m_mem.ReadBytes(items + R::Il2CppArray_Data, raw.data(), count * sizeof(uintptr_t)))
        return items;

    out.reserve(count);
    for (uintptr_t ptr : raw) {
        if (Memory::IsValidPointer(ptr))
            out.push_back(ptr);
    }
    return items;
}

std::unordered_map<uintptr_t, Vector3Int> GameReader::ReadEnemyTiles(uintptr_t pathFinder) const {
    std::unordered_map<uintptr_t, Vector3Int> result;
    if (!Memory::IsValidPointer(pathFinder))
        return result;

    const uintptr_t dict = m_mem.ReadPtr(pathFinder + F::PathFinderService::EnemyTiles);
    if (!Memory::IsValidPointer(dict))
        return result;

    const uintptr_t entries = m_mem.ReadPtr(dict + R::Il2CppDict_Entries);
    const int32_t count = m_mem.ReadI32(dict + R::Il2CppDict_Count);
    if (!Memory::IsValidPointer(entries) || count <= 0 || count > 4096)
        return result;

    // Dictionary<Vector3Int, EnemyNpcController*>.Entry: int hash, int next, Vector3Int key, 4-byte pad, uintptr_t value
    constexpr size_t kEntrySize = 32;
    std::vector<uint8_t> data(static_cast<size_t>(count) * kEntrySize);
    if (!m_mem.ReadBytes(entries + R::Il2CppArray_Data, data.data(), data.size()))
        return result;

    for (int32_t i = 0; i < count; ++i) {
        const uint8_t* entry = data.data() + (static_cast<size_t>(i) * kEntrySize);
        Vector3Int cell{};
        std::memcpy(&cell, entry + 0x08, sizeof(Vector3Int));
        const uintptr_t enemy = *reinterpret_cast<const uintptr_t*>(entry + 0x18);
        if (Memory::IsValidPointer(enemy))
            result[enemy] = cell;
    }
    return result;
}

template <typename T>
bool GameReader::ReadNullable(uintptr_t address, T& out) const {
    if (!Memory::IsValidPointer(address) || !m_mem.ReadBool(address))
        return false;
    return m_mem.Read(address + 0x04, out);
}

void GameReader::ReadHero(GameSnapshot& out) {
    out.hero = HeroSnapshot{};
    const uintptr_t service = Singleton(Offsets::TypeInfo::Services_HeroService);
    if (!Memory::IsValidPointer(service))
        return;

    HeroSnapshot& h = out.hero;
    h.attached = true;
    h.service = service;
    h.loaded = m_mem.ReadBool(service + F::HeroService::IsLoaded);
    h.dead = m_mem.ReadBool(service + F::HeroService::IsDead);
    h.autoFighting = m_mem.ReadBool(service + F::HeroService::IsAutoFighting);
    h.autoSpells = m_mem.ReadBool(service + F::HeroService::IsAutoSpells);
    h.manuallyMoving = m_mem.ReadBool(service + F::HeroService::IsManuallyMoving);
    h.attackRange = m_mem.ReadFloat(service + F::HeroService::AttackRange);

    h.view = m_mem.ReadPtr(service + F::HeroService::View);
    h.vitality = m_mem.ReadPtr(service + F::HeroService::Vitality);
    h.storage = m_mem.ReadPtr(service + F::HeroService::PlayerDataStorage);
    h.gameplayCamera = m_mem.ReadPtr(service + F::HeroService::GameplayCamera);

    if (!Memory::IsValidPointer(h.storage))
        h.storage = Singleton(Offsets::TypeInfo::Services_Save_PlayerDataStorageService);
    if (Memory::IsValidPointer(h.storage))
        h.playerData = m_mem.ReadPtr(h.storage + F::PlayerDataStorageService::PlayerDataModel);

    if (Memory::IsValidPointer(h.view)) {
        h.movement = m_mem.ReadPtr(h.view + F::PlayerCharacter::MovementControl);
        h.direction = m_mem.ReadI32(h.view + F::PlayerCharacter::Direction);
        h.isClimbing = m_mem.ReadBool(h.view + F::PlayerCharacter::IsClimbing);
    }

    if (Memory::IsValidPointer(h.gameplayCamera))
        h.hiddenCamera = m_mem.ReadPtr(h.gameplayCamera + F::GameplayCamera::HiddenWorldCamera);

    if (Memory::IsValidPointer(h.movement)) {
        h.movespeed = m_mem.ReadFloat(h.movement + F::MovementControl::Movespeed);
        h.hasCell = m_mem.Read(h.movement + F::MovementControl::PreviousCell, h.cell);
        h.hasTargetCell = ReadNullable(h.movement + F::MovementControl::Target, h.targetCell);
        h.hasDestination = ReadNullable(h.movement + F::MovementControl::DestinationPoint, h.destination);
    }

    if (!Memory::IsValidPointer(h.playerData))
        return;

    out.hourglassModel = m_mem.ReadPtr(h.playerData + F::PlayerDataModel::Hourglass);
    out.runeSystemModel = m_mem.ReadPtr(h.playerData + F::PlayerDataModel::RuneSystem);

    const uintptr_t heroesModel = m_mem.ReadPtr(h.playerData + F::PlayerDataModel::Heroes);
    if (!Memory::IsValidPointer(heroesModel))
        return;

    h.heroIndex = m_mem.ReadI32(heroesModel + F::HeroesModel::LastSelectedHero);
    std::vector<uintptr_t> heroes;
    ReadPointerList(m_mem.ReadPtr(heroesModel + F::HeroesModel::Heroes), heroes);
    if (heroes.empty())
        return;

    if (h.heroIndex < 0 || static_cast<size_t>(h.heroIndex) >= heroes.size())
        h.heroIndex = 0;

    const uintptr_t hero = heroes[static_cast<size_t>(h.heroIndex)];
    if (!Memory::IsValidPointer(hero))
        return;

    h.heroModel = hero;
    h.heroId = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(hero + F::HeroModel::HeroId));
    h.heroName = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(hero + F::HeroModel::Name));
    h.health = m_mem.ReadFloat(hero + F::HeroModel::Health);
    h.mana = m_mem.ReadFloat(hero + F::HeroModel::Mana);
    h.heroClass = m_mem.ReadI32(hero + F::HeroModel::HeroClass);
}

void GameReader::ReadPets(GameSnapshot& out) {
    const uintptr_t petService = Singleton(Offsets::TypeInfo::Services_PetService);
    out.petServiceInstance = petService;

    uintptr_t petsModel = Memory::IsValidPointer(petService)
        ? m_mem.ReadPtr(petService + F::PetService::LoadedModel)
        : 0;
    if (!Memory::IsValidPointer(petsModel) && Memory::IsValidPointer(out.hero.playerData))
        petsModel = m_mem.ReadPtr(out.hero.playerData + F::PlayerDataModel::Pets);
    if (!Memory::IsValidPointer(petsModel))
        return;

    out.petsModel = petsModel;
    std::vector<uintptr_t> pets;
    ReadPointerList(m_mem.ReadPtr(petsModel + F::PetsModel::PetSaveData), pets);

    out.pets.clear();
    out.pets.reserve(pets.size());
    for (uintptr_t pet : pets) {
        PetSnapshot s{};
        s.ptr = pet;
        s.name = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(pet + F::PetSaveData::PetName));
        s.level = m_mem.ReadI32(pet + F::PetSaveData::Level);
        s.currentXp = m_mem.ReadFloat(pet + F::PetSaveData::CurrentXp);
        s.tier = m_mem.ReadI32(pet + F::PetSaveData::Tier);
        s.tierXp = m_mem.ReadFloat(pet + F::PetSaveData::TierXp);
        s.skinGuid = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(pet + F::PetSaveData::SkinGuid));
        s.locked = m_mem.ReadBool(pet + F::PetSaveData::Locked);
        s.characterId = m_mem.ReadI32(pet + F::PetSaveData::CharacterId);
        s.petSlot = m_mem.ReadI32(pet + F::PetSaveData::PetSlot);
        s.unlocked = m_mem.ReadBool(pet + F::PetSaveData::IsUnlocked);
        out.pets.push_back(std::move(s));
    }
    out.petCount = static_cast<int>(out.pets.size());
}

void GameReader::ReadEnemies(GameSnapshot& out) {
    out.enemies.clear();
    out.enemyCount = 0;
    out.aliveEnemyCount = 0;

    const uintptr_t pathFinder = Memory::IsValidPointer(out.hero.service)
        ? m_mem.ReadPtr(out.hero.service + F::HeroService::PathFinderService)
        : 0;
    if (!Memory::IsValidPointer(pathFinder))
        return;

    const uintptr_t registry = m_mem.ReadPtr(pathFinder + F::PathFinderService::EnemyRegistry);
    if (!Memory::IsValidPointer(registry))
        return;

    const uintptr_t aliveList = m_mem.ReadPtr(registry + F::EnemyRegistry::AliveCache);
    const uintptr_t allList = m_mem.ReadPtr(registry + F::EnemyRegistry::AllEnemies);

    std::vector<uintptr_t> enemies;
    ReadPointerList(aliveList, enemies);
    if (enemies.empty() && Memory::IsValidPointer(allList)) {
        std::vector<uintptr_t> all;
        ReadPointerList(allList, all);
        for (uintptr_t enemy : all) {
            if (m_mem.ReadBool(enemy + F::EnemyNpcController::Alive))
                enemies.push_back(enemy);
        }
    }

    const auto tiles = ReadEnemyTiles(pathFinder);
    out.enemies.reserve(enemies.size());

    for (uintptr_t enemy : enemies) {
        EnemySnapshot s{};
        s.ptr = enemy;
        s.config = m_mem.ReadPtr(enemy + F::EnemyNpcController::Config);
        s.alive = m_mem.ReadBool(enemy + F::EnemyNpcController::Alive);
        s.ghost = m_mem.ReadBool(enemy + F::EnemyNpcController::IsGhost);
        s.spawnPortal = m_mem.ReadBool(enemy + F::EnemyNpcController::IsSpawnPortalMob);
        s.breach = m_mem.ReadBool(enemy + F::EnemyNpcController::IsBreachMob);
        s.inTower = m_mem.ReadBool(enemy + F::EnemyNpcController::IsInTower);
        s.movementEnabled = m_mem.ReadBool(enemy + F::EnemyNpcController::MovementEnabled);
        s.direction = m_mem.ReadI32(enemy + F::EnemyNpcController::Direction);
        s.lootMultiplier = m_mem.ReadFloat(enemy + F::EnemyNpcController::LootMultiplier);
        s.health = m_mem.ReadFloat(enemy + F::EnemyNpcController::CurrentHealth);

        if (Memory::IsValidPointer(s.config)) {
            s.name = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(s.config + F::EnemyCard::UniqueName));
            s.scriptedId = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(s.config + F::EnemyCard::ScriptedId));
            s.level = m_mem.ReadI32(s.config + F::EnemyCard::MonsterLevel);
            s.act = m_mem.ReadI32(s.config + F::EnemyCard::Act);
        }
        if (s.name.empty())
            s.name = s.scriptedId.empty() ? "Enemy" : s.scriptedId;

        if (const auto it = tiles.find(enemy); it != tiles.end()) {
            s.cell = it->second;
            s.hasCell = true;
        }

        if (s.alive)
            ++out.aliveEnemyCount;
        out.enemies.push_back(std::move(s));
    }

    out.enemyCount = static_cast<int>(out.enemies.size());
}

void GameReader::ReadCurrencies(GameSnapshot& out) {
    out.currencies.clear();
    out.currencyCount = 0;
    if (!Memory::IsValidPointer(out.hero.playerData))
        return;

    const uintptr_t currencyModel = m_mem.ReadPtr(out.hero.playerData + F::PlayerDataModel::Currency);
    if (!Memory::IsValidPointer(currencyModel))
        return;

    std::vector<uintptr_t> currencies;
    ReadPointerList(m_mem.ReadPtr(currencyModel + F::CurrencyModel::Currencies), currencies);

    out.currencies.reserve(currencies.size());
    for (uintptr_t currency : currencies) {
        out.currencies.push_back(CurrencySnapshot{
            currency,
            m_mem.ReadI32(currency + F::CurrencyData::Type)
        });
    }
    out.currencyCount = static_cast<int>(out.currencies.size());
}

void GameReader::ReadInventory(GameSnapshot& out) {
    out.inventory.clear();
    out.inventoryCount = 0;
    if (!Memory::IsValidPointer(out.hero.heroModel))
        return;

    const uintptr_t array = m_mem.ReadPtr(out.hero.heroModel + F::HeroModel::Inventory);
    if (!Memory::IsValidPointer(array))
        return;

    const uint64_t length = m_mem.ReadOr<uint64_t>(array + R::Il2CppArray_MaxLength, 0);
    const size_t count = static_cast<size_t>(std::min<uint64_t>(length, 512));
    if (!count)
        return;

    std::vector<uintptr_t> items(count);
    if (!m_mem.ReadBytes(array + R::Il2CppArray_Data, items.data(), count * sizeof(uintptr_t)))
        return;

    out.inventory.reserve(count);
    for (uintptr_t detail : items) {
        if (!Memory::IsValidPointer(detail))
            continue;

        InventoryItemSnapshot s{};
        s.ptr = detail;
        s.item = m_mem.ReadPtr(detail + F::ItemDetail::Item);
        s.amount = m_mem.ReadI64(detail + F::ItemDetail::Amount);
        s.level = m_mem.ReadI32(detail + F::ItemDetail::Level);
        s.enhancement = m_mem.ReadI32(detail + F::ItemDetail::Enhancement);
        s.hasDurability = m_mem.ReadBool(detail + F::ItemDetail::HasDurability);
        s.durability = m_mem.ReadI32(detail + F::ItemDetail::Durability);
        s.locked = m_mem.ReadBool(detail + F::ItemDetail::Locked);
        s.guid = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(detail + F::ItemDetail::Guid));

        if (Memory::IsValidPointer(s.item)) {
            s.scriptedId = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(s.item + F::Item::ScriptedId));
            s.stackable = m_mem.ReadBool(s.item + F::Item::Stackable);
            const std::string itemGuid = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(s.item + F::Item::Guid));
            s.name = s.scriptedId.empty() ? itemGuid : s.scriptedId;
        }
        if (s.name.empty())
            s.name = s.guid.empty() ? "Item" : s.guid;

        out.inventory.push_back(std::move(s));
    }
    out.inventoryCount = static_cast<int>(out.inventory.size());
}

void GameReader::ReadPetUnlocks(GameSnapshot& out) {
    out.petUnlocks.clear();
    out.petUnlockCount = 0;

    const uintptr_t itemDb = Singleton(Offsets::TypeInfo::Items_ItemDatabase);
    const uintptr_t petUnlockKlass = ClassPtr(Offsets::TypeInfo::Items_Usable_PetUnlockItem);
    if (!Memory::IsValidPointer(itemDb) || !petUnlockKlass)
        return;

    std::vector<uintptr_t> allItems;
    ReadPointerList(m_mem.ReadPtr(itemDb + F::ItemDatabase::Items), allItems);

    for (uintptr_t item : allItems) {
        if (!Memory::IsValidPointer(item) || m_mem.ReadPtr(item) != petUnlockKlass)
            continue;

        const uintptr_t unlockable = m_mem.ReadPtr(item + F::PetUnlockItem::PetScriptable);
        if (!Memory::IsValidPointer(unlockable))
            continue;

        PetUnlockSnapshot s{};
        s.item = item;
        s.petScriptable = unlockable;
        s.petName = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(unlockable + F::PetScriptable::PetName));
        s.defaultTier = m_mem.ReadI32(unlockable + F::PetScriptable::DefaultTier);
        s.paid = m_mem.ReadBool(unlockable + F::PetScriptable::Paid);
        s.itemId = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(item + F::Item::ScriptedId));
        if (s.itemId.empty())
            s.itemId = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(item + F::Item::Guid));
        if (s.petName.empty())
            s.petName = s.itemId.empty() ? "Pet" : s.itemId;

        out.petUnlocks.push_back(std::move(s));
    }

    std::sort(out.petUnlocks.begin(), out.petUnlocks.end(), [](const PetUnlockSnapshot& a, const PetUnlockSnapshot& b) {
        return a.petName < b.petName;
    });
    out.petUnlockCount = static_cast<int>(out.petUnlocks.size());
}

void GameReader::ReadItemCatalog(GameSnapshot& out) {
    out.itemCatalog.clear();
    out.itemCatalogCount = 0;

    const uintptr_t itemDb = Singleton(Offsets::TypeInfo::Items_ItemDatabase);
    if (!Memory::IsValidPointer(itemDb)) {
        m_itemCatalogDb = 0;
        m_itemCatalog.clear();
        return;
    }

    if (m_itemCatalogDb == itemDb && !m_itemCatalog.empty()) {
        out.itemCatalog = m_itemCatalog;
        out.itemCatalogCount = static_cast<int>(out.itemCatalog.size());
        return;
    }

    std::vector<uintptr_t> allItems;
    ReadPointerList(m_mem.ReadPtr(itemDb + F::ItemDatabase::Items), allItems, 4096);

    out.itemCatalog.reserve(allItems.size());
    for (uintptr_t item : allItems) {
        if (!Memory::IsValidPointer(item))
            continue;

        std::string name = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(item + F::Item::ScriptedId));
        if (name.empty())
            name = m_mem.ReadIl2CppStringUtf8(m_mem.ReadPtr(item + F::Item::Guid));
        if (!name.empty())
            out.itemCatalog.push_back(ItemCatalogSnapshot{ item, std::move(name) });
    }

    std::sort(out.itemCatalog.begin(), out.itemCatalog.end(), [](const ItemCatalogSnapshot& a, const ItemCatalogSnapshot& b) {
        return a.name < b.name;
    });

    std::vector<ItemCatalogSnapshot> unique;
    unique.reserve(out.itemCatalog.size());
    std::unordered_set<std::string> seen;
    for (auto& entry : out.itemCatalog) {
        if (seen.insert(entry.name).second)
            unique.push_back(std::move(entry));
    }
    out.itemCatalog = std::move(unique);
    out.itemCatalogCount = static_cast<int>(out.itemCatalog.size());

    m_itemCatalog = out.itemCatalog;
    m_itemCatalogDb = itemDb;
}

void GameReader::ReadHourglass(GameSnapshot& out) {
    out.hourglass = HourglassSnapshot{};
    uintptr_t model = out.hourglassModel;
    if (!Memory::IsValidPointer(model) && Memory::IsValidPointer(out.hero.playerData))
        model = m_mem.ReadPtr(out.hero.playerData + F::PlayerDataModel::Hourglass);
    if (!Memory::IsValidPointer(model))
        return;

    HourglassSnapshot& h = out.hourglass;
    h.ptr = model;
    h.level = m_mem.ReadI32(model + F::HourglassModel::Level);
    h.maxLevel = m_mem.ReadI32(model + F::HourglassModel::MaxLevel);
    h.prestigeCurrency = m_mem.ReadOr<double>(model + F::HourglassModel::PrestigeCurrency, 0.0);
    h.prestigeBank = m_mem.ReadOr<double>(model + F::HourglassModel::PrestigeBank, 0.0);
    h.timeEchoes = m_mem.ReadI64(model + F::HourglassModel::TimeEchoes);
    h.remortCount = m_mem.ReadI32(model + F::HourglassModel::RemortCount);
    h.unlockedUpgradeBlocks = m_mem.ReadI32(model + F::HourglassModel::UnlockedUpgradeBlocks);
}

void GameReader::ReadEnhancements(GameSnapshot& out) {
    out.enhancements.clear();
    out.enhancementCount = 0;
    if (!Memory::IsValidPointer(out.hero.heroModel))
        return;

    const uintptr_t dict = m_mem.ReadPtr(out.hero.heroModel + F::HeroModel::Enhancements);
    if (!Memory::IsValidPointer(dict))
        return;

    const uintptr_t entries = m_mem.ReadPtr(dict + R::Il2CppDict_Entries);
    const int32_t count = m_mem.ReadI32(dict + R::Il2CppDict_Count);
    if (!Memory::IsValidPointer(entries) || count <= 0 || count > 512)
        return;

    // Dictionary<string, int>.Entry: int hash, int next, string key, int value, 4-byte pad
    constexpr size_t kEntrySize = 0x18;
    std::vector<uint8_t> data(static_cast<size_t>(count) * kEntrySize);
    if (!m_mem.ReadBytes(entries + R::Il2CppArray_Data, data.data(), data.size()))
        return;

    for (int32_t i = 0; i < count; ++i) {
        const uint8_t* entry = data.data() + (static_cast<size_t>(i) * kEntrySize);
        const uintptr_t keyPtr = *reinterpret_cast<const uintptr_t*>(entry + 0x08);
        if (!Memory::IsValidPointer(keyPtr))
            continue;

        std::string key = m_mem.ReadIl2CppStringUtf8(keyPtr);
        if (key.empty())
            continue;

        const uintptr_t valueAddr = entries + R::Il2CppArray_Data + (static_cast<size_t>(i) * kEntrySize) + 0x10;
        out.enhancements.push_back(EnhancementEntry{ std::move(key), m_mem.ReadI32(valueAddr), valueAddr });
    }
    out.enhancementCount = static_cast<int>(out.enhancements.size());
}

bool GameReader::Refresh(GameSnapshot& out) {
    out = GameSnapshot{};
    out.attached = m_mem.IsAttached();
    out.pid = m_mem.ProcessId();
    out.gameAssemblyBase = m_mem.GameAssemblyBase();
    out.moduleFound = out.gameAssemblyBase != 0;

    if (!out.attached || !out.moduleFound)
        return false;

    out.playerInventoryService = Singleton(Offsets::TypeInfo::PlayerInventoryService);

    ReadHero(out);
    ReadPets(out);
    ReadEnemies(out);
    ReadCurrencies(out);
    ReadInventory(out);
    ReadPetUnlocks(out);
    ReadItemCatalog(out);
    ReadHourglass(out);
    ReadEnhancements(out);
    m_last = out;
    return true;
}

bool GameReader::SetHeroAutoFight(bool value) {
    return Memory::IsValidPointer(m_last.hero.service) &&
           m_mem.Write<uint8_t>(m_last.hero.service + F::HeroService::IsAutoFighting, value ? 1 : 0);
}

bool GameReader::SetHeroAutoSpells(bool value) {
    return Memory::IsValidPointer(m_last.hero.service) &&
           m_mem.Write<uint8_t>(m_last.hero.service + F::HeroService::IsAutoSpells, value ? 1 : 0);
}

bool GameReader::SetHeroAttackRange(float value) {
    return Memory::IsValidPointer(m_last.hero.service) &&
           m_mem.Write<float>(m_last.hero.service + F::HeroService::AttackRange, value);
}

bool GameReader::SetHeroHealth(float value) {
    return Memory::IsValidPointer(m_last.hero.heroModel) &&
           m_mem.Write<float>(m_last.hero.heroModel + F::HeroModel::Health, value);
}

bool GameReader::SetHeroMana(float value) {
    return Memory::IsValidPointer(m_last.hero.heroModel) &&
           m_mem.Write<float>(m_last.hero.heroModel + F::HeroModel::Mana, value);
}

bool GameReader::SetEnhancementLevel(uintptr_t valueAddr, int32_t value) {
    return Memory::IsValidPointer(valueAddr) && m_mem.Write<int32_t>(valueAddr, value);
}

bool GameReader::SetEnemyHealth(uintptr_t enemy, float value) {
    return Memory::IsValidPointer(enemy) &&
           m_mem.Write<float>(enemy + F::EnemyNpcController::CurrentHealth, value);
}

bool GameReader::SetEnemyAlive(uintptr_t enemy, bool value) {
    return Memory::IsValidPointer(enemy) &&
           m_mem.Write<uint8_t>(enemy + F::EnemyNpcController::Alive, value ? 1 : 0);
}

bool GameReader::SetPetLevel(uintptr_t pet, int value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<int32_t>(pet + F::PetSaveData::Level, value);
}

bool GameReader::SetPetCurrentXp(uintptr_t pet, float value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<float>(pet + F::PetSaveData::CurrentXp, value);
}

bool GameReader::SetPetTier(uintptr_t pet, int value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<int32_t>(pet + F::PetSaveData::Tier, value);
}

bool GameReader::SetPetTierXp(uintptr_t pet, float value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<float>(pet + F::PetSaveData::TierXp, value);
}

bool GameReader::SetPetLocked(uintptr_t pet, bool value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<uint8_t>(pet + F::PetSaveData::Locked, value ? 1 : 0);
}

bool GameReader::SetPetUnlocked(uintptr_t pet, bool value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<uint8_t>(pet + F::PetSaveData::IsUnlocked, value ? 1 : 0);
}

bool GameReader::SetPetCharacterId(uintptr_t pet, int value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<int32_t>(pet + F::PetSaveData::CharacterId, value);
}

bool GameReader::SetPetSlot(uintptr_t pet, int value) {
    return Memory::IsValidPointer(pet) &&
           m_mem.Write<int32_t>(pet + F::PetSaveData::PetSlot, value);
}

bool GameReader::SetInventoryAmount(uintptr_t itemDetail, int64_t value) {
    return Memory::IsValidPointer(itemDetail) &&
           m_mem.Write<int64_t>(itemDetail + F::ItemDetail::Amount, value);
}

bool GameReader::SetItemLevel(uintptr_t itemDetail, int32_t value) {
    return Memory::IsValidPointer(itemDetail) &&
           m_mem.Write<int32_t>(itemDetail + F::ItemDetail::Level, value);
}

bool GameReader::SetItemEnhancement(uintptr_t itemDetail, int32_t value) {
    return Memory::IsValidPointer(itemDetail) &&
           m_mem.Write<int32_t>(itemDetail + F::ItemDetail::Enhancement, value);
}

bool GameReader::SetItemDurability(uintptr_t itemDetail, bool hasValue, int32_t value) {
    if (!Memory::IsValidPointer(itemDetail))
        return false;
    if (!m_mem.Write<uint8_t>(itemDetail + F::ItemDetail::HasDurability, hasValue ? 1 : 0))
        return false;
    return m_mem.Write<int32_t>(itemDetail + F::ItemDetail::Durability, value);
}

bool GameReader::SetItemLocked(uintptr_t itemDetail, bool value) {
    return Memory::IsValidPointer(itemDetail) &&
           m_mem.Write<uint8_t>(itemDetail + F::ItemDetail::Locked, value ? 1 : 0);
}

bool GameReader::SetPetEggTimer(int64_t unixTime) {
    return Memory::IsValidPointer(m_last.petsModel) &&
           m_mem.Write<int64_t>(m_last.petsModel + F::PetsModel::LastPetEggUtc, unixTime);
}

bool GameReader::SetHourglassLevel(int32_t value) {
    const uintptr_t model = HourglassModelPtr();
    return model && m_mem.Write<int32_t>(model + F::HourglassModel::Level, value);
}

bool GameReader::SetHourglassPrestige(double value) {
    const uintptr_t model = HourglassModelPtr();
    return model && m_mem.Write<double>(model + F::HourglassModel::PrestigeCurrency, value);
}

bool GameReader::SetHourglassBank(double value) {
    const uintptr_t model = HourglassModelPtr();
    return model && m_mem.Write<double>(model + F::HourglassModel::PrestigeBank, value);
}

bool GameReader::SetHourglassTimeEchoes(int64_t value) {
    const uintptr_t model = HourglassModelPtr();
    return model && m_mem.Write<int64_t>(model + F::HourglassModel::TimeEchoes, value);
}

bool GameReader::SetHourglassRemort(int32_t value) {
    const uintptr_t model = HourglassModelPtr();
    return model && m_mem.Write<int32_t>(model + F::HourglassModel::RemortCount, value);
}

bool GameReader::SetHourglassUnlockBlocks(int32_t value) {
    const uintptr_t model = HourglassModelPtr();
    return model && m_mem.Write<int32_t>(model + F::HourglassModel::UnlockedUpgradeBlocks, value);
}

bool GameReader::InvokeRemoteAbs(
    uintptr_t methodAbs,
    uintptr_t instance,
    const std::vector<uintptr_t>& args,
    uintptr_t* outResult) const {
    if (outResult)
        *outResult = 0;

    const uintptr_t base = m_mem.GameAssemblyBase();
    if (!base || !Memory::IsValidPointer(methodAbs) || !Memory::IsValidPointer(instance) || args.size() > 3)
        return false;

    constexpr size_t kCodeMax = 1024;
    const size_t allocSize = outResult ? 2048 : 256;
    uintptr_t remoteMem = 0;
    if (!m_mem.RemoteAlloc(allocSize, remoteMem))
        return false;

    const uintptr_t resultAddr = remoteMem + kCodeMax;
    const uintptr_t domainGet = base + Offsets::ExportRva::il2cpp_domain_get;
    const uintptr_t threadAttach = base + Offsets::ExportRva::il2cpp_thread_attach;
    const uintptr_t threadDetach = base + Offsets::ExportRva::il2cpp_thread_detach;

    std::vector<uint8_t> code;
    code.reserve(256);
    auto bytes = [&](std::initializer_list<uint8_t> b) { code.insert(code.end(), b.begin(), b.end()); };
    auto imm64 = [&](uint64_t v) {
        for (int i = 0; i < 8; ++i)
            code.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
    };
    auto movRax = [&](uint64_t v) { bytes({0x48, 0xB8}); imm64(v); };
    auto callRax = [&]() { bytes({0xFF, 0xD0}); };
    auto movRcxImm = [&](uint64_t v) { bytes({0x48, 0xB9}); imm64(v); };
    auto movRdxImm = [&](uint64_t v) { bytes({0x48, 0xBA}); imm64(v); };
    auto movR8Imm = [&](uint64_t v) { bytes({0x49, 0xB8}); imm64(v); };
    auto movR9Imm = [&](uint64_t v) { bytes({0x49, 0xB9}); imm64(v); };

    // Prologue + 16-byte stack alignment + shadow space
    bytes({0x55});                         // push rbp
    bytes({0x48, 0x89, 0xE5});             // mov rbp, rsp
    bytes({0x48, 0x83, 0xE4, 0xF0});       // and rsp, -16
    bytes({0x48, 0x83, 0xEC, 0x30});       // sub rsp, 0x30

    // Attach current thread to IL2CPP domain
    movRax(domainGet); callRax();
    bytes({0x48, 0x89, 0xC1});             // mov rcx, rax
    movRax(threadAttach); callRax();
    bytes({0x48, 0x89, 0x44, 0x24, 0x28}); // mov [rsp+0x28], rax

    // Call managed method(rcx = instance, rdx/r8/r9 = args[0..2])
    movRcxImm(instance);
    if (args.size() > 0) movRdxImm(args[0]); else bytes({0x31, 0xD2});
    if (args.size() > 1) movR8Imm(args[1]);  else bytes({0x4D, 0x31, 0xC0});
    if (args.size() > 2) movR9Imm(args[2]);  else bytes({0x45, 0x31, 0xC9});
    movRax(methodAbs); callRax();

    if (outResult) {
        movRcxImm(resultAddr);
        bytes({0x48, 0x89, 0x01});         // mov [rcx], rax
    }

    // Detach thread and return
    bytes({0x48, 0x8B, 0x4C, 0x24, 0x28}); // mov rcx, [rsp+0x28]
    movRax(threadDetach); callRax();
    bytes({0x48, 0x89, 0xEC});             // mov rsp, rbp
    code.push_back(0x5D);                  // pop rbp
    code.push_back(0xC3);                  // ret

    if (code.size() > allocSize || !m_mem.WriteBytes(remoteMem, code.data(), code.size())) {
        m_mem.RemoteFree(remoteMem);
        return false;
    }

    if (outResult)
        m_mem.Write<uint64_t>(resultAddr, 0);

    if (!m_mem.RemoteThread(remoteMem, 10000)) {
        // Leave remote memory unfreed on timeout so a still-running thread does not fault.
        return false;
    }

    if (outResult)
        *outResult = m_mem.ReadPtr(resultAddr);

    m_mem.RemoteFree(remoteMem);
    return true;
}

bool GameReader::RemoteCallManaged(uintptr_t methodRva, uintptr_t instance, const std::vector<uintptr_t>& args) const {
    const uintptr_t base = m_mem.GameAssemblyBase();
    return base && InvokeRemoteAbs(base + methodRva, instance, args, nullptr);
}

uintptr_t GameReader::RemoteCallManagedRet(uintptr_t methodRva, uintptr_t instance, const std::vector<uintptr_t>& args, bool* ok) const {
    const uintptr_t base = m_mem.GameAssemblyBase();
    uintptr_t result = 0;
    const bool success = base && InvokeRemoteAbs(base + methodRva, instance, args, &result);
    if (ok)
        *ok = success;
    return result;
}

uintptr_t GameReader::RemoteCallManagedAbs(uintptr_t methodAbs, uintptr_t instance, const std::vector<uintptr_t>& args, bool* ok) const {
    uintptr_t result = 0;
    const bool success = InvokeRemoteAbs(methodAbs, instance, args, &result);
    if (ok)
        *ok = success;
    return result;
}

bool GameReader::UnlockPet(uintptr_t petScriptable) {
    if (!Memory::IsValidPointer(petScriptable) || !Memory::IsValidPointer(m_last.petServiceInstance))
        return false;
    return RemoteCallManaged(Offsets::MethodRva::PetService_UnlockPet, m_last.petServiceInstance, { petScriptable });
}

int GameReader::UnlockAllPets() {
    int unlocked = 0;
    for (const PetUnlockSnapshot& p : m_last.petUnlocks) {
        if (Memory::IsValidPointer(p.petScriptable) && UnlockPet(p.petScriptable))
            ++unlocked;
    }
    return unlocked;
}

bool GameReader::EquipPet(uintptr_t petSaveData, int slot) {
    if (!Memory::IsValidPointer(petSaveData) || !Memory::IsValidPointer(m_last.petServiceInstance))
        return false;

    const uintptr_t petData = m_mem.ReadPtr(m_last.petServiceInstance + F::PetService::PetData);
    const uintptr_t runtimePets = Memory::IsValidPointer(petData)
        ? m_mem.ReadPtr(petData + F::PetData::RuntimePets)
        : 0;
    std::vector<uintptr_t> pets;
    ReadPointerList(runtimePets, pets);

    uintptr_t runtimePet = 0;
    for (uintptr_t pet : pets) {
        if (m_mem.ReadPtr(pet + F::Pet::State) == petSaveData) {
            runtimePet = pet;
            break;
        }
    }
    if (!Memory::IsValidPointer(runtimePet))
        return false;

    return RemoteCallManaged(Offsets::MethodRva::PetService_ActivatePet, m_last.petServiceInstance, {
        runtimePet,
        static_cast<uintptr_t>(slot)
    });
}

bool GameReader::GrantInventoryItem(uintptr_t item, int64_t amount) {
    if (!Memory::IsValidPointer(item) || !Memory::IsValidPointer(m_last.playerInventoryService))
        return false;
    return RemoteCallManaged(Offsets::MethodRva::PlayerInventoryService_GrantItem, m_last.playerInventoryService, {
        item,
        static_cast<uintptr_t>(amount),
        0
    });
}

bool GameReader::ShowGameWindow(const char* ns, const char* cls) {
    if (!ns || !cls)
        return false;

    const uintptr_t uiService = ResolveTypeInGame("Services.UI", "UIService");
    if (!uiService)
        return false;

    const uintptr_t klass = ResolveClassPtr(ns, cls);
    if (!klass)
        return false;

    const uintptr_t typeObj = GetIl2CppTypeObject(klass);
    if (!typeObj)
        return false;

    return RemoteCallManaged(Offsets::MethodRva::UIService_ChangeWindow, uiService, { typeObj, 0 });
}

bool GameReader::ShowPetsWindow() {
    return ShowGameWindow("GameSystems.Pets.UI", "PetsWindow");
}

std::vector<uintptr_t> GameReader::FindAllObjectsOfType(const char* ns, const char* cls, uintptr_t* klassOut) {
    std::vector<uintptr_t> result;
    if (klassOut)
        *klassOut = 0;

    const uintptr_t klass = ResolveClassPtr(ns, cls);
    if (!klass)
        return result;
    if (klassOut)
        *klassOut = klass;

    const uintptr_t typeObj = GetIl2CppTypeObject(klass);
    if (!typeObj)
        return result;

    bool ok = false;
    const uintptr_t arr = RemoteCallManagedRet(Offsets::MethodRva::UnityEngine_Object_FindObjectsOfTypeAll, typeObj, {}, &ok);
    if (!ok || !Memory::IsValidPointer(arr))
        return result;

    uint64_t len = m_mem.ReadOr<uint64_t>(arr + R::Il2CppArray_MaxLength, 0);
    len = std::min<uint64_t>(len, 1024);
    std::vector<uintptr_t> objs(static_cast<size_t>(len));
    if (len && m_mem.ReadBytes(arr + R::Il2CppArray_Data, objs.data(), len * sizeof(uintptr_t))) {
        for (uintptr_t obj : objs) {
            if (Memory::IsValidPointer(obj) && m_mem.ReadPtr(obj) == klass)
                result.push_back(obj);
        }
    }
    return result;
}

int GameReader::DisableAllTutorials() {
    int touched = 0;

    // 1) Mark every existing TutorialProgress entry as Completed (status = 2).
    const uintptr_t model = Memory::IsValidPointer(m_last.hero.playerData)
        ? m_mem.ReadPtr(m_last.hero.playerData + F::PlayerDataModel::Tutorials)
        : 0;
    if (Memory::IsValidPointer(model)) {
        std::vector<uintptr_t> entries;
        ReadPointerList(m_mem.ReadPtr(model + F::Tutorials::Model_Entries), entries);
        for (uintptr_t e : entries) {
            if (m_mem.Write<int32_t>(e + F::Tutorials::ProgressEntry_Status, 2))
                ++touched;
        }

        std::vector<uintptr_t> heroEntries;
        ReadPointerList(m_mem.ReadPtr(model + F::Tutorials::Model_HeroEntries), heroEntries);
        for (uintptr_t h : heroEntries) {
            std::vector<uintptr_t> tutorials;
            ReadPointerList(m_mem.ReadPtr(h + F::Tutorials::HeroModel_Entries), tutorials);
            for (uintptr_t e : tutorials) {
                if (m_mem.Write<int32_t>(e + F::Tutorials::ProgressEntry_Status, 2))
                    ++touched;
            }
        }
    }

    // 2) Disable every TutorialLibrary and every Tutorial inside it.
    for (uintptr_t lib : FindAllObjectsOfType("GameSystems.Tutorials", "TutorialLibrary")) {
        if (m_mem.Write<uint8_t>(lib + F::Tutorials::Library_IsEnabled, 0))
            ++touched;
        std::vector<uintptr_t> tutorials;
        ReadPointerList(m_mem.ReadPtr(lib + F::Tutorials::Library_Tutorials), tutorials);
        for (uintptr_t t : tutorials) {
            if (m_mem.Write<uint8_t>(t + F::Tutorials::Config_IsEnabled, 0))
                ++touched;
        }
    }

    // 3) Disable guided-flow tutorials.
    for (uintptr_t cat : FindAllObjectsOfType("GameSystems.Tutorials", "GuidedFlowCatalog")) {
        std::vector<uintptr_t> flows;
        ReadPointerList(m_mem.ReadPtr(cat + F::Tutorials::GuidedFlow_Flows), flows);
        for (uintptr_t t : flows) {
            if (m_mem.Write<uint8_t>(t + F::Tutorials::Config_IsEnabled, 0))
                ++touched;
        }
    }

    return touched;
}

uintptr_t GameReader::AllocRemoteString(const char* s) const {
    if (!s)
        return 0;

    const size_t len = std::strlen(s) + 1;
    const size_t allocSize = std::max<size_t>(64, len);
    uintptr_t buf = 0;
    if (!m_mem.RemoteAlloc(allocSize, buf))
        return 0;

    if (!m_mem.WriteBytes(buf, s, len)) {
        m_mem.RemoteFree(buf);
        return 0;
    }
    return buf;
}

uintptr_t GameReader::ResolveClassPtr(const char* ns, const char* cls) const {
    const uintptr_t base = m_mem.GameAssemblyBase();
    if (!base)
        return 0;

    const uintptr_t nsPtr = AllocRemoteString(ns);
    const uintptr_t namePtr = AllocRemoteString(cls);
    if (!nsPtr || !namePtr) {
        if (nsPtr) m_mem.RemoteFree(nsPtr);
        if (namePtr) m_mem.RemoteFree(namePtr);
        return 0;
    }

    bool ok = false;
    const uintptr_t domain = RemoteCallManagedRet(Offsets::ExportRva::il2cpp_domain_get, base, {}, &ok);
    uintptr_t klass = 0;
    if (ok && Memory::IsValidPointer(domain)) {
        uintptr_t sizeBuf = 0;
        if (m_mem.RemoteAlloc(16, sizeBuf)) {
            const uintptr_t assemblies = RemoteCallManagedRet(
                Offsets::ExportRva::il2cpp_domain_get_assemblies, domain, { sizeBuf }, &ok);
            size_t count = ok ? static_cast<size_t>(m_mem.ReadOr<uint64_t>(sizeBuf, 0)) : 0;
            count = std::min<size_t>(count, 512);
            if (Memory::IsValidPointer(assemblies) && count) {
                std::vector<uintptr_t> asmPtrs(count);
                if (m_mem.ReadBytes(assemblies, asmPtrs.data(), count * sizeof(uintptr_t))) {
                    for (uintptr_t asmPtr : asmPtrs) {
                        if (!Memory::IsValidPointer(asmPtr))
                            continue;
                        bool imgOk = false;
                        const uintptr_t image = RemoteCallManagedRet(
                            Offsets::ExportRva::il2cpp_assembly_get_image, asmPtr, {}, &imgOk);
                        if (!imgOk || !Memory::IsValidPointer(image))
                            continue;
                        bool clsOk = false;
                        const uintptr_t found = RemoteCallManagedRet(
                            Offsets::ExportRva::il2cpp_class_from_name, image, { nsPtr, namePtr }, &clsOk);
                        if (clsOk && Memory::IsValidPointer(found)) {
                            klass = found;
                            break;
                        }
                    }
                }
            }
            m_mem.RemoteFree(sizeBuf);
        }
    }

    m_mem.RemoteFree(nsPtr);
    m_mem.RemoteFree(namePtr);
    return klass;
}

uintptr_t GameReader::GetIl2CppTypeObject(uintptr_t klass) const {
    bool ok = false;
    const uintptr_t il2cppType = RemoteCallManagedRet(Offsets::ExportRva::il2cpp_class_get_type, klass, {}, &ok);
    if (!ok || !Memory::IsValidPointer(il2cppType))
        return 0;

    const uintptr_t typeObj = RemoteCallManagedRet(Offsets::ExportRva::il2cpp_type_get_object, il2cppType, {}, &ok);
    return (ok && Memory::IsValidPointer(typeObj)) ? typeObj : 0;
}

uintptr_t GameReader::GetMethodPointer(uintptr_t klass, const char* name, int argsCount) const {
    const uintptr_t namePtr = AllocRemoteString(name);
    if (!namePtr)
        return 0;

    bool ok = false;
    const uintptr_t methodInfo = RemoteCallManagedRet(
        Offsets::ExportRva::il2cpp_class_get_method_from_name,
        klass,
        { namePtr, static_cast<uintptr_t>(argsCount) },
        &ok);
    m_mem.RemoteFree(namePtr);
    if (!ok || !Memory::IsValidPointer(methodInfo))
        return 0;

    const uintptr_t methodPtr = m_mem.ReadPtr(methodInfo);
    return Memory::IsValidPointer(methodPtr) ? methodPtr : 0;
}

uintptr_t GameReader::ResolveTypeInGame(const char* ns, const char* cls) {
    const uintptr_t klass = ResolveClassPtr(ns, cls);
    if (!klass)
        return 0;
    const uintptr_t typeObj = GetIl2CppTypeObject(klass);
    if (!typeObj)
        return 0;

    const uintptr_t diKlass = ResolveClassPtr("Zenject", "DiContainer");
    if (!diKlass)
        return 0;
    const uintptr_t tryResolve = GetMethodPointer(diKlass, "TryResolve", 1);
    if (!tryResolve)
        return 0;

    std::vector<uintptr_t> containers;

    if (const uintptr_t projectKlass = ResolveClassPtr("Zenject", "ProjectContext")) {
        const uintptr_t staticFields = m_mem.ReadPtr(projectKlass + R::Il2CppClass_StaticFields);
        const uintptr_t project = Memory::IsValidPointer(staticFields)
            ? m_mem.ReadPtr(staticFields + F::Zenject::ProjectContext_Instance)
            : 0;
        const uintptr_t container = Memory::IsValidPointer(project)
            ? m_mem.ReadPtr(project + F::Zenject::ProjectContext_Container)
            : 0;
        if (Memory::IsValidPointer(container))
            containers.push_back(container);
    }

    for (uintptr_t sc : FindAllObjectsOfType("Zenject", "SceneContext")) {
        const uintptr_t container = m_mem.ReadPtr(sc + F::Zenject::SceneContext_Container);
        if (Memory::IsValidPointer(container))
            containers.push_back(container);
    }

    if (Memory::IsValidPointer(m_last.hero.service)) {
        const uintptr_t hudRegistry = m_mem.ReadPtr(m_last.hero.service + F::HeroService::HudRegistry);
        const uintptr_t hud = Memory::IsValidPointer(hudRegistry)
            ? m_mem.ReadPtr(hudRegistry + F::Zenject::HudRegistry_Current)
            : 0;
        const uintptr_t container = Memory::IsValidPointer(hud)
            ? m_mem.ReadPtr(hud + F::Zenject::HudController_Container)
            : 0;
        if (Memory::IsValidPointer(container))
            containers.push_back(container);
    }

    for (uintptr_t container : containers) {
        bool ok = false;
        const uintptr_t svc = RemoteCallManagedAbs(tryResolve, container, { typeObj }, &ok);
        if (ok && Memory::IsValidPointer(svc) && m_mem.ReadPtr(svc) == klass)
            return svc;
    }
    return 0;
}
