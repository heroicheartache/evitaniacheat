#include "overlay.hpp"
#include "imgui.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace {
std::string ToLowerAscii(std::string s) {
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool ContainsCaseInsensitive(const std::string& haystack, const char* needle) {
    if (!needle || !*needle)
        return true;
    return ToLowerAscii(haystack).find(ToLowerAscii(needle)) != std::string::npos;
}

int ItemCategoryOf(const std::string& name) {
    const std::string n = ToLowerAscii(name);
    auto has = [&](const char* s) { return n.find(s) != std::string::npos; };
    if (has("pet") || has("egg") || has("drake") || has("slime")) return 5;
    if (has("sword") || has("bow") || has("staff") || has("axe") || has("dagger") ||
        has("spear") || has("mace") || has("wand") || has("weapon") || has("rod") || has("crossbow")) return 1;
    if (has("helmet") || has("helm") || has("chest") || has("armor") || has("armour") ||
        has("boots") || has("legs") || has("belt") || has("shield") || has("pauldron")) return 2;
    if (has("amulet") || has("ring") || has("trinket") || has("necklace") || has("pendant") || has("earring")) return 3;
    if (has("potion") || has("elixir") || has("tonic") || has("food") || has("meat") || has("fish") ||
        has("bread") || has("stew") || has("berry") || has("herb") || has("remedy") || has("scroll")) return 4;
    if (has("bone") || has("ore") || has("ingot") || has("gem") || has("crystal") || has("shard") ||
        has("essence") || has("dust") || has("scrap") || has("fragment") || has("coal") ||
        has("iron") || has("steel") || has("wood") || has("stone") || has("clay")) return 6;
    return 7;
}
} // namespace

OverlayUI::OverlayUI(Memory& memory, GameReader& reader, GameSnapshot& snapshot, std::function<void(bool)> onSetMenuOpen)
    : m_memory(memory)
    , m_reader(reader)
    , m_snapshot(snapshot)
    , m_onSetMenuOpen(std::move(onSetMenuOpen)) {}

void OverlayUI::Log(const std::string& message) {
    m_log.push_back(message);
    while (m_log.size() > 16)
        m_log.pop_front();
}

void OverlayUI::Draw() {
    m_open = true;
    ImGui::SetNextWindowSize(ImVec2(920, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("meow", &m_open, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        if (!m_open && m_onSetMenuOpen)
            m_onSetMenuOpen(false);
        return;
    }

    if (!m_open && m_onSetMenuOpen)
        m_onSetMenuOpen(false);

    if (ImGui::BeginTabBar("tabs")) {
        if (ImGui::BeginTabItem("Status"))    { DrawStatusTab();    ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Player"))    { DrawPlayerTab();    ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Inventory")) { DrawInventoryTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Pets"))      { DrawPetsTab();      ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Enemies"))   { DrawEnemiesTab();   ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Time"))      { DrawTimeTab();      ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Settings"))  { DrawSettingsTab();  ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::End();
}

void OverlayUI::DrawCatalogPicker(const char* id, const std::vector<ItemCatalogSnapshot>& catalog, int& selected) {
    if (catalog.empty()) {
        ImGui::TextUnformatted("No items in ItemDatabase.");
        return;
    }
    if (selected >= static_cast<int>(catalog.size()))
        selected = -1;

    const char* preview = selected >= 0 ? catalog[selected].name.c_str() : "Select item";
    if (!ImGui::BeginCombo(id, preview))
        return;

    static char filter[128] = "";
    ImGui::InputTextWithHint("##filter", "Filter...", filter, sizeof(filter));
    ImGui::BeginChild("##catalog_scroll", ImVec2(360, 240), true);
    for (int i = 0; i < static_cast<int>(catalog.size()); ++i) {
        const ItemCatalogSnapshot& entry = catalog[i];
        if (m_itemCategory != 0 && ItemCategoryOf(entry.name) != m_itemCategory)
            continue;
        if (!ContainsCaseInsensitive(entry.name, filter))
            continue;
        if (ImGui::Selectable(entry.name.c_str(), selected == i))
            selected = i;
    }
    ImGui::EndChild();
    ImGui::EndCombo();
}

void OverlayUI::DrawStatusTab() {
    ImGui::Text("Process: EvitaniaOnline.exe");
    ImGui::Text("PID: %lu", m_snapshot.pid);
    ImGui::Text("Attached: %s", m_snapshot.attached ? "yes" : "no");
    ImGui::Text("GameAssembly.dll: %s", m_snapshot.moduleFound ? "found" : "missing");
    ImGui::Text("Base: 0x%llX", static_cast<unsigned long long>(m_snapshot.gameAssemblyBase));
    ImGui::Separator();
    ImGui::Text("HeroService: 0x%llX", static_cast<unsigned long long>(m_snapshot.hero.service));
    ImGui::Text("View: 0x%llX", static_cast<unsigned long long>(m_snapshot.hero.view));
    ImGui::Text("Vitality: 0x%llX", static_cast<unsigned long long>(m_snapshot.hero.vitality));
    ImGui::Text("PlayerData: 0x%llX", static_cast<unsigned long long>(m_snapshot.hero.playerData));
    ImGui::Text("HeroModel: 0x%llX", static_cast<unsigned long long>(m_snapshot.hero.heroModel));
    ImGui::Text("Pets: %d", m_snapshot.petCount);
    ImGui::Text("Enemies: %d total / %d alive", m_snapshot.enemyCount, m_snapshot.aliveEnemyCount);
    ImGui::Text("Currencies: %d", m_snapshot.currencyCount);
    ImGui::Text("Inventory items: %d   Catalog: %d", m_snapshot.inventoryCount, m_snapshot.itemCatalogCount);
    ImGui::Separator();
    ImGui::TextUnformatted("Log");
    ImGui::BeginChild("log", ImVec2(0, 0), true);
    for (const auto& line : m_log)
        ImGui::TextUnformatted(line.c_str());
    ImGui::EndChild();
}

void OverlayUI::DrawPlayerTab() {
    const HeroSnapshot& h = m_snapshot.hero;
    if (!h.service) {
        ImGui::TextUnformatted("HeroService not found. Is the game loaded?");
        return;
    }

    ImGui::Text("Loaded: %s   Dead: %s", h.loaded ? "yes" : "no", h.dead ? "yes" : "no");
    ImGui::Text("Direction: %d   Movespeed: %.3f", h.direction, h.movespeed);
    ImGui::Text("Cell: %d, %d, %d", h.cell.x, h.cell.y, h.cell.z);
    if (h.hasTargetCell)
        ImGui::Text("Target cell: %d, %d, %d", h.targetCell.x, h.targetCell.y, h.targetCell.z);
    if (h.hasDestination)
        ImGui::Text("Destination: %.2f, %.2f, %.2f", h.destination.x, h.destination.y, h.destination.z);
    ImGui::Text("Hidden camera: 0x%llX", static_cast<unsigned long long>(h.hiddenCamera));
    ImGui::Separator();

    static uintptr_t lastHero = 0;
    static float hp = 0.0f;
    static float mp = 0.0f;
    static float range = 0.0f;
    if (h.heroModel != lastHero) {
        lastHero = h.heroModel;
        hp = h.health;
        mp = h.mana;
        range = h.attackRange;
    }

    ImGui::Text("Hero: %s   Id: %s   Class: %d",
        h.heroName.empty() ? "?" : h.heroName.c_str(),
        h.heroId.empty() ? "?" : h.heroId.c_str(),
        h.heroClass);
    ImGui::Text("HP: %.2f   MP: %.2f", h.health, h.mana);
    ImGui::Separator();

    bool autoFight = h.autoFighting;
    if (ImGui::Checkbox("Auto Fight", &autoFight)) {
        if (m_reader.SetHeroAutoFight(autoFight))
            Log(autoFight ? "Auto fight enabled" : "Auto fight disabled");
    }
    ImGui::SameLine();
    bool autoSpells = h.autoSpells;
    if (ImGui::Checkbox("Auto Spells", &autoSpells)) {
        if (m_reader.SetHeroAutoSpells(autoSpells))
            Log(autoSpells ? "Auto spells enabled" : "Auto spells disabled");
    }
    ImGui::Text("Manually moving: %s   Climbing: %s",
        h.manuallyMoving ? "yes" : "no",
        h.isClimbing ? "yes" : "no");

    ImGui::InputFloat("HP", &hp, 1.0f, 10.0f, "%.2f");
    ImGui::SameLine();
    if (ImGui::Button("Set HP"))
        Log(m_reader.SetHeroHealth(hp) ? "Set hero HP" : "Failed to set hero HP");

    ImGui::InputFloat("MP", &mp, 1.0f, 10.0f, "%.2f");
    ImGui::SameLine();
    if (ImGui::Button("Set MP"))
        Log(m_reader.SetHeroMana(mp) ? "Set hero MP" : "Failed to set hero MP");

    ImGui::InputFloat("Attack range", &range, 0.1f, 1.0f, "%.2f");
    ImGui::SameLine();
    if (ImGui::Button("Set range"))
        Log(m_reader.SetHeroAttackRange(range) ? "Set attack range" : "Failed to set attack range");

    ImGui::Separator();
    ImGui::Text("Enhancements / traits (%d)", m_snapshot.enhancementCount);

    static uintptr_t lastEnhHero = 0;
    static std::vector<int> enhVals;
    const int enhCount = static_cast<int>(m_snapshot.enhancements.size());
    if (h.heroModel != lastEnhHero || static_cast<int>(enhVals.size()) != enhCount) {
        lastEnhHero = h.heroModel;
        enhVals.resize(enhCount);
        for (int i = 0; i < enhCount; ++i)
            enhVals[i] = m_snapshot.enhancements[i].level;
    }

    ImGui::BeginChild("enh_list", ImVec2(0, 180), true);
    for (int i = 0; i < enhCount; ++i) {
        const EnhancementEntry& e = m_snapshot.enhancements[i];
        ImGui::PushID(i);
        ImGui::SetNextItemWidth(80);
        ImGui::InputInt("##lvl", &enhVals[i]);
        ImGui::SameLine();
        ImGui::TextUnformatted(e.key.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Set")) {
            Log(m_reader.SetEnhancementLevel(e.valueAddr, enhVals[i])
                ? "Set enhancement level"
                : "Failed to set enhancement level");
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void OverlayUI::DrawAddPetSection() {
    ImGui::TextUnformatted("Add pet");
    ImGui::Separator();

    if (m_snapshot.petUnlocks.empty()) {
        ImGui::TextUnformatted("No pet unlock items found in ItemDatabase.");
        ImGui::Separator();
        return;
    }

    if (m_selectedPetUnlock >= static_cast<int>(m_snapshot.petUnlocks.size()))
        m_selectedPetUnlock = -1;

    const char* preview = m_selectedPetUnlock >= 0
        ? m_snapshot.petUnlocks[m_selectedPetUnlock].petName.c_str()
        : "Select pet";

    if (ImGui::BeginCombo("Pet", preview)) {
        for (int i = 0; i < static_cast<int>(m_snapshot.petUnlocks.size()); ++i) {
            const PetUnlockSnapshot& p = m_snapshot.petUnlocks[i];
            std::string label = p.petName + (p.paid ? " (paid)" : " (free)") + " T" + std::to_string(p.defaultTier);
            if (!p.itemId.empty())
                label += " [" + p.itemId + "]";
            if (ImGui::Selectable(label.c_str(), m_selectedPetUnlock == i))
                m_selectedPetUnlock = i;
        }
        ImGui::EndCombo();
    }

    static int grantAmount = 1;
    ImGui::InputInt("Unlock item amount", &grantAmount);
    ImGui::SameLine();
    if (ImGui::Button("Add unlock item") && m_selectedPetUnlock >= 0) {
        const PetUnlockSnapshot& p = m_snapshot.petUnlocks[m_selectedPetUnlock];
        Log(m_reader.GrantInventoryItem(p.item, grantAmount)
            ? "Granted pet unlock item"
            : "Failed to grant pet unlock item");
    }
    ImGui::SameLine();
    if (ImGui::Button("Unlock now") && m_selectedPetUnlock >= 0) {
        const PetUnlockSnapshot& p = m_snapshot.petUnlocks[m_selectedPetUnlock];
        Log(m_reader.UnlockPet(p.petScriptable) ? "Unlocked pet" : "Failed to unlock pet");
    }
    ImGui::SameLine();
    if (ImGui::Button("Unlock all pets")) {
        const int count = m_reader.UnlockAllPets();
        Log("UnlockAllPets: unlocked " + std::to_string(count) + " pets");
    }
    ImGui::Separator();
}

void OverlayUI::DrawPetsTab() {
    DrawAddPetSection();

    if (m_snapshot.pets.empty()) {
        ImGui::TextUnformatted("No pets loaded.");
        return;
    }

    if (m_selectedPet >= static_cast<int>(m_snapshot.pets.size()))
        m_selectedPet = -1;

    ImGui::BeginChild("pet_list", ImVec2(220, 0), true);
    for (int i = 0; i < static_cast<int>(m_snapshot.pets.size()); ++i) {
        const PetSnapshot& p = m_snapshot.pets[i];
        std::string label = (p.name.empty() ? "Pet" : p.name) + " Lv" + std::to_string(p.level);
        if (ImGui::Selectable(label.c_str(), m_selectedPet == i))
            m_selectedPet = i;
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("pet_detail", ImVec2(0, 0), true);

    if (m_selectedPet < 0) {
        ImGui::TextUnformatted("Select a pet.");
    } else {
        const PetSnapshot& p = m_snapshot.pets[m_selectedPet];
        static uintptr_t lastPet = 0;
        static int level = 0, tier = 0, characterId = 0, petSlot = 0;
        static float xp = 0.0f, tierXp = 0.0f;
        static bool locked = false, unlocked = false;
        if (p.ptr != lastPet) {
            lastPet = p.ptr;
            level = p.level;
            xp = p.currentXp;
            tier = p.tier;
            tierXp = p.tierXp;
            characterId = p.characterId;
            petSlot = p.petSlot;
            locked = p.locked;
            unlocked = p.unlocked;
        }

        ImGui::Text("Name: %s", p.name.empty() ? "?" : p.name.c_str());
        ImGui::Text("Skin: %s", p.skinGuid.empty() ? "?" : p.skinGuid.c_str());
        ImGui::Text("Ptr: 0x%llX", static_cast<unsigned long long>(p.ptr));
        ImGui::Separator();

        ImGui::InputInt("Level", &level);
        ImGui::SameLine(); if (ImGui::Button("Set##lvl")) m_reader.SetPetLevel(p.ptr, level);

        ImGui::InputFloat("XP", &xp, 1.0f, 10.0f, "%.2f");
        ImGui::SameLine(); if (ImGui::Button("Set##xp")) m_reader.SetPetCurrentXp(p.ptr, xp);

        ImGui::InputInt("Tier", &tier);
        ImGui::SameLine(); if (ImGui::Button("Set##tier")) m_reader.SetPetTier(p.ptr, tier);

        ImGui::InputFloat("Tier XP", &tierXp, 1.0f, 10.0f, "%.2f");
        ImGui::SameLine(); if (ImGui::Button("Set##tierxp")) m_reader.SetPetTierXp(p.ptr, tierXp);

        ImGui::InputInt("Character id", &characterId);
        ImGui::SameLine(); if (ImGui::Button("Set##cid")) m_reader.SetPetCharacterId(p.ptr, characterId);

        ImGui::InputInt("Pet slot", &petSlot);
        ImGui::SameLine(); if (ImGui::Button("Set##slot")) m_reader.SetPetSlot(p.ptr, petSlot);

        if (ImGui::Button("Force pet equip"))
            Log(m_reader.EquipPet(p.ptr, petSlot) ? "PetService.ActivatePet called" : "EquipPet failed");
        ImGui::SameLine();
        ImGui::TextDisabled("Calls PetService.ActivatePet(pet, slot).");

        if (ImGui::Button("Force pets GUI"))
            Log(m_reader.ShowPetsWindow() ? "Opened PetsWindow" : "Failed to open PetsWindow");

        ImGui::Checkbox("Locked", &locked);
        ImGui::SameLine(); if (ImGui::Button("Apply locked")) m_reader.SetPetLocked(p.ptr, locked);

        ImGui::Checkbox("Unlocked", &unlocked);
        ImGui::SameLine(); if (ImGui::Button("Apply unlocked")) m_reader.SetPetUnlocked(p.ptr, unlocked);
    }
    ImGui::EndChild();
}

void OverlayUI::DrawAddItemSection() {
    ImGui::TextUnformatted("Add item");
    ImGui::Separator();

    if (m_snapshot.itemCatalog.empty()) {
        ImGui::TextUnformatted("No items found in ItemDatabase.");
        ImGui::Separator();
        return;
    }

    if (m_selectedCatalogItem >= static_cast<int>(m_snapshot.itemCatalog.size()))
        m_selectedCatalogItem = -1;

    ImGui::TextUnformatted("Category:");
    static const char* kCategories[] = { "All", "Weapon", "Armor", "Accessory", "Consumable", "Pet", "Material", "Other" };
    for (int i = 0; i < 8; ++i) {
        ImGui::SameLine();
        const bool active = (m_itemCategory == i);
        if (active)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::SmallButton(kCategories[i]))
            m_itemCategory = i;
        if (active)
            ImGui::PopStyleColor();
    }

    DrawCatalogPicker("##item_picker", m_snapshot.itemCatalog, m_selectedCatalogItem);

    if (m_selectedCatalogItem >= 0) {
        const ItemCatalogSnapshot& entry = m_snapshot.itemCatalog[m_selectedCatalogItem];
        static int64_t amount = 1;
        ImGui::Text("Selected: %s", entry.name.c_str());
        ImGui::InputScalar("Amount", ImGuiDataType_S64, &amount);
        ImGui::SameLine();
        if (ImGui::Button("Grant item")) {
            Log(m_reader.GrantInventoryItem(entry.item, amount) ? "Granted item" : "Grant item failed");
        }
    }
    ImGui::TextDisabled("Grants via PlayerInventoryService.GrantItem remotely.");
    ImGui::Separator();
}

void OverlayUI::DrawInventoryTab() {
    DrawAddItemSection();

    if (m_snapshot.inventory.empty()) {
        ImGui::TextUnformatted("No inventory items loaded.");
        return;
    }

    if (m_selectedInventory >= static_cast<int>(m_snapshot.inventory.size()))
        m_selectedInventory = -1;

    ImGui::BeginChild("inventory_list", ImVec2(300, 0), true);
    for (int i = 0; i < static_cast<int>(m_snapshot.inventory.size()); ++i) {
        const InventoryItemSnapshot& item = m_snapshot.inventory[i];
        std::string label = (item.name.empty() ? "Item" : item.name) + " x" + std::to_string(item.amount);
        if (item.enhancement > 0)
            label += " +" + std::to_string(item.enhancement);
        if (item.locked)
            label += " [locked]";
        if (ImGui::Selectable(label.c_str(), m_selectedInventory == i))
            m_selectedInventory = i;
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("inventory_detail", ImVec2(0, 0), true);

    if (m_selectedInventory < 0) {
        ImGui::TextUnformatted("Select an item.");
    } else {
        const InventoryItemSnapshot& item = m_snapshot.inventory[m_selectedInventory];
        static uintptr_t lastItem = 0;
        static int64_t amount = 0;
        static int32_t level = 0, enhancement = 0, durability = 0;
        static bool hasDurability = false, locked = false;
        if (item.ptr != lastItem) {
            lastItem = item.ptr;
            amount = item.amount;
            level = item.level;
            enhancement = item.enhancement;
            durability = item.durability;
            hasDurability = item.hasDurability;
            locked = item.locked;
        }

        ImGui::Text("Name: %s", item.name.c_str());
        ImGui::Text("Scripted: %s", item.scriptedId.empty() ? "?" : item.scriptedId.c_str());
        ImGui::Text("Guid: %s", item.guid.empty() ? "?" : item.guid.c_str());
        ImGui::Text("Amount: %lld   Stackable: %s", static_cast<long long>(item.amount), item.stackable ? "yes" : "no");
        ImGui::Text("Level: %d   Enhancement: %d", item.level, item.enhancement);
        ImGui::Text("Durability: %s%d", item.hasDurability ? "" : "none ", item.durability);
        ImGui::Text("Locked: %s   Ptr: 0x%llX", item.locked ? "yes" : "no", static_cast<unsigned long long>(item.ptr));
        ImGui::Separator();

        ImGui::InputScalar("Amount", ImGuiDataType_S64, &amount);
        ImGui::SameLine(); if (ImGui::Button("Set##amt")) m_reader.SetInventoryAmount(item.ptr, amount);
        ImGui::SameLine(); if (ImGui::Button("Add##amt")) m_reader.SetInventoryAmount(item.ptr, item.amount + amount);

        ImGui::InputInt("Item level", &level);
        ImGui::SameLine(); if (ImGui::Button("Set##lvl")) m_reader.SetItemLevel(item.ptr, level);

        ImGui::InputInt("Enhancement +", &enhancement);
        ImGui::SameLine(); if (ImGui::Button("Set##enh")) m_reader.SetItemEnhancement(item.ptr, enhancement);
        ImGui::SameLine(); if (ImGui::Button("Max##enh")) m_reader.SetItemEnhancement(item.ptr, 20);

        ImGui::Checkbox("Has durability", &hasDurability);
        ImGui::InputInt("Durability", &durability);
        ImGui::SameLine(); if (ImGui::Button("Set##dur")) m_reader.SetItemDurability(item.ptr, hasDurability, durability);

        ImGui::Checkbox("Locked", &locked);
        ImGui::SameLine(); if (ImGui::Button("Apply lock")) m_reader.SetItemLocked(item.ptr, locked);
    }
    ImGui::EndChild();
}

void OverlayUI::DrawEnemiesTab() {
    if (m_snapshot.enemies.empty()) {
        ImGui::TextUnformatted("No enemies in registry.");
        return;
    }

    if (m_selectedEnemy >= static_cast<int>(m_snapshot.enemies.size()))
        m_selectedEnemy = -1;

    ImGui::BeginChild("enemy_list", ImVec2(260, 0), true);
    for (int i = 0; i < static_cast<int>(m_snapshot.enemies.size()); ++i) {
        const EnemySnapshot& e = m_snapshot.enemies[i];
        std::string label = e.name;
        if (e.level > 0)
            label += " Lv" + std::to_string(e.level);
        if (!e.alive)
            label += " (dead)";
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s##e%d", label.c_str(), i);
        if (ImGui::Selectable(buf, m_selectedEnemy == i))
            m_selectedEnemy = i;
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("enemy_detail", ImVec2(0, 0), true);

    if (m_selectedEnemy < 0) {
        ImGui::TextUnformatted("Select an enemy.");
    } else {
        const EnemySnapshot& e = m_snapshot.enemies[m_selectedEnemy];
        static uintptr_t lastEnemy = 0;
        static float hp = 0.0f;
        static bool alive = false;
        if (e.ptr != lastEnemy) {
            lastEnemy = e.ptr;
            hp = e.health;
            alive = e.alive;
        }

        ImGui::Text("Name: %s", e.name.c_str());
        ImGui::Text("Scripted: %s", e.scriptedId.empty() ? "?" : e.scriptedId.c_str());
        ImGui::Text("Level: %d   Act: %d", e.level, e.act);
        ImGui::Text("HP: %.2f   Loot x: %.2f", e.health, e.lootMultiplier);
        ImGui::Text("Cell: %d, %d, %d%s", e.cell.x, e.cell.y, e.cell.z, e.hasCell ? "" : " (none)");
        ImGui::Text("Dir: %d", e.direction);
        ImGui::Text("Ghost: %s  Portal: %s  Breach: %s  Tower: %s",
            e.ghost ? "y" : "n",
            e.spawnPortal ? "y" : "n",
            e.breach ? "y" : "n",
            e.inTower ? "y" : "n");
        ImGui::Text("Ptr: 0x%llX", static_cast<unsigned long long>(e.ptr));
        ImGui::Separator();

        ImGui::InputFloat("Health", &hp, 1.0f, 10.0f, "%.2f");
        ImGui::SameLine(); if (ImGui::Button("Set HP")) m_reader.SetEnemyHealth(e.ptr, hp);
        ImGui::Checkbox("Alive", &alive);
        ImGui::SameLine(); if (ImGui::Button("Apply alive")) m_reader.SetEnemyAlive(e.ptr, alive);
        ImGui::SameLine(); if (ImGui::Button("Kill")) m_reader.SetEnemyAlive(e.ptr, false);
    }
    ImGui::EndChild();
}

void OverlayUI::DrawTimeTab() {
    const HourglassSnapshot& hg = m_snapshot.hourglass;
    ImGui::Text("Hourglass model: 0x%llX", static_cast<unsigned long long>(hg.ptr));
    ImGui::Text("Level: %d / %d   Unlock blocks: %d", hg.level, hg.maxLevel, hg.unlockedUpgradeBlocks);
    ImGui::Text("Prestige currency: %.2f   Bank: %.2f", hg.prestigeCurrency, hg.prestigeBank);
    ImGui::Text("Time echoes: %lld   Remort: %d", static_cast<long long>(hg.timeEchoes), hg.remortCount);
    ImGui::Separator();

    static int32_t level = 0, blocks = 0, remort = 0;
    static double prestige = 0.0, bank = 0.0;
    static int64_t echoes = 0, eggTime = 0;
    static uintptr_t lastHg = 0;
    if (hg.ptr != lastHg) {
        lastHg = hg.ptr;
        level = hg.level;
        blocks = hg.unlockedUpgradeBlocks;
        remort = hg.remortCount;
        prestige = hg.prestigeCurrency;
        bank = hg.prestigeBank;
        echoes = hg.timeEchoes;
        eggTime = 0;
    }

    ImGui::InputInt("Hourglass level", &level);
    ImGui::SameLine(); if (ImGui::Button("Set##hglvl")) m_reader.SetHourglassLevel(level);

    ImGui::InputInt("Unlock blocks", &blocks);
    ImGui::SameLine(); if (ImGui::Button("Set##hgblk")) m_reader.SetHourglassUnlockBlocks(blocks);

    ImGui::InputDouble("Prestige currency", &prestige, 1.0, 100.0, "%.2f");
    ImGui::SameLine(); if (ImGui::Button("Set##hgp")) m_reader.SetHourglassPrestige(prestige);

    ImGui::InputDouble("Prestige bank", &bank, 1.0, 100.0, "%.2f");
    ImGui::SameLine(); if (ImGui::Button("Set##hgb")) m_reader.SetHourglassBank(bank);

    ImGui::InputScalar("Time echoes", ImGuiDataType_S64, &echoes);
    ImGui::SameLine(); if (ImGui::Button("Set##hge")) m_reader.SetHourglassTimeEchoes(echoes);

    ImGui::InputInt("Remort count", &remort);
    ImGui::SameLine(); if (ImGui::Button("Set##hgr")) m_reader.SetHourglassRemort(remort);

    ImGui::Separator();
    ImGui::TextUnformatted("Pet egg timer (PetsModel.lastPetEggUtc)");
    ImGui::InputScalar("Unix time", ImGuiDataType_S64, &eggTime);
    ImGui::SameLine(); if (ImGui::Button("Set egg time")) m_reader.SetPetEggTimer(eggTime);
    ImGui::SameLine(); if (ImGui::Button("Reset egg timer")) m_reader.SetPetEggTimer(0);
}

void OverlayUI::DrawSettingsTab() {
    if (ImGui::Button("Reattach")) {
        m_memory.Detach();
        const bool ok = m_memory.Attach();
        m_reader.Refresh(m_snapshot);
        Log(ok ? "Reattached to EvitaniaOnline.exe" : "Reattach failed");
    }
    ImGui::SameLine();
    if (ImGui::Button("Hide menu") && m_onSetMenuOpen)
        m_onSetMenuOpen(false);

    ImGui::Separator();
    if (ImGui::Button("Disable all tutorials")) {
        const int touched = m_reader.DisableAllTutorials();
        Log("DisableAllTutorials updated " + std::to_string(touched) + " entries");
    }
    ImGui::SameLine();
    ImGui::TextDisabled("Sets TutorialLibrary.isEnabled=false and marks progress completed.");

    ImGui::Separator();
    ImGui::TextUnformatted("Hotkeys");
    ImGui::BulletText("INSERT - toggle menu / click-through");
    ImGui::BulletText("END - exit");
}
