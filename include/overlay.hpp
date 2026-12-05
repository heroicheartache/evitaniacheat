#pragma once

#include "game.hpp"
#include "memory.hpp"

#include <deque>
#include <functional>
#include <string>
#include <vector>

class OverlayUI {
public:
    OverlayUI(Memory& memory, GameReader& reader, GameSnapshot& snapshot, std::function<void(bool)> onSetMenuOpen);

    void Draw();
    void Log(const std::string& message);

private:
    Memory& m_memory;
    GameReader& m_reader;
    GameSnapshot& m_snapshot;
    std::function<void(bool)> m_onSetMenuOpen;

    bool m_open = true;
    int m_selectedPet = -1;
    int m_selectedEnemy = -1;
    int m_selectedInventory = -1;
    int m_selectedPetUnlock = -1;
    int m_selectedCatalogItem = -1;
    int m_itemCategory = 0;
    std::deque<std::string> m_log;

    void DrawStatusTab();
    void DrawPlayerTab();
    void DrawPetsTab();
    void DrawAddPetSection();
    void DrawInventoryTab();
    void DrawAddItemSection();
    void DrawEnemiesTab();
    void DrawTimeTab();
    void DrawSettingsTab();

    void DrawCatalogPicker(const char* id, const std::vector<ItemCatalogSnapshot>& catalog, int& selected);
};
