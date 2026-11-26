#include "ActorProcessor.h"
#include "FormUtil.h"
#include <algorithm>

bool init = false;
RE::ActorValueInfo* healthAV = NULL;

void ActorProcessor::Init() {
    healthAV = FormUtil::GetFormAs<RE::ActorValueInfo>("Fallout4.esm", 0x2D4);
    if (healthAV == NULL) {
        REX::ERROR("Could not load health actor value.");
        init = false;
        return;
    }

    init = true;
}

void static ProcessUnevenLevels(RE::TESNPC* npc) {
    auto calcLevelMin = npc->actorData.calcLevelMin;
    auto calcLevelMax = npc->actorData.calcLevelMax;

    if (calcLevelMax < calcLevelMin) {
        calcLevelMax = calcLevelMin + (100 - std::min(calcLevelMin, (uint16_t)100)) / 2;
        npc->actorData.calcLevelMax = calcLevelMax;
    }

    if (npc->actorData.level > calcLevelMax) {
        npc->actorData.level = calcLevelMax;
    }
}

struct NpcRecord {
    float health = 0.0f;
    uint16_t minLvl = 0;
    uint16_t maxLvl = 0;

    NpcRecord() {}

    NpcRecord(float h, uint16_t min, uint16_t max) {
        health = h;
        minLvl = min;
        maxLvl = max;
    } 
};

NpcRecord static GetLvlNPCHealth(RE::TESLevCharacter* lvlNpc, float healthLimit) {
    RE::TESNPC* favNpc = NULL;
    uint16_t maxLevel = 0;

    auto leveledLists = lvlNpc->leveledLists;
    auto leveledCount = leveledLists == NULL ? 0 : lvlNpc->baseListCount;
    for (int i = 0; i < leveledCount; i++) {
        auto& lvlObj = *(leveledLists + i);
        if (lvlObj.form == NULL || !lvlObj.form->Is<RE::TESNPC>()) {
            continue;
        }

        auto npc = lvlObj.form->As<RE::TESNPC>();
        if (npc->data.autoCalcHealth <= 0) {
            continue;
        }

        auto npcLevel = npc->actorData.level;
        if (npcLevel == maxLevel) {
            favNpc = npc;
        } else if (npcLevel > maxLevel && npc->data.autoCalcHealth <= healthLimit) {
            favNpc = npc;
            maxLevel = npcLevel;
        }
    }

    auto scriptLists = lvlNpc->scriptAddedLists;
    auto scriptCount = scriptLists == NULL ? 0 : lvlNpc->scriptListCount;
    for (int i = 0; i < scriptCount; i++) {
        auto lvlObj = *(scriptLists + i);
        if (lvlObj == NULL) {
            continue;
        }

        if (lvlObj->form == NULL || !lvlObj->form->Is<RE::TESNPC>()) {
            continue;
        }

        auto npc = lvlObj->form->As<RE::TESNPC>();
        if (npc->data.autoCalcHealth <= 0) {
            continue;
        }

        auto npcLevel = npc->actorData.level;
        if (npcLevel == maxLevel) {
            favNpc = npc;
        } else if (npcLevel > maxLevel && npc->data.autoCalcHealth <= healthLimit) {
            favNpc = npc;
            maxLevel = npcLevel;
        }
    }

    if (favNpc == NULL) {
        return NpcRecord();
    }

    REX::INFO(std::format("Fav npc {:x}", favNpc->GetFormID()));

    return NpcRecord(favNpc->data.autoCalcHealth, favNpc->actorData.calcLevelMin, favNpc->actorData.calcLevelMax);
}

NpcRecord static GetTmpNPCHealth(RE::TESNPC* npc) {
    float health = 0.0f;
    for (auto tuple : *npc->properties)
    {
        if (tuple.first == healthAV && tuple.second.f > 0.0f)
        {
            // REX::INFO(std::format("Found tmp NPC property health {}.", tuple.second.f));
            health = tuple.second.f;
        }
    }

    if (health <= 0.0f) {
        // REX::INFO(std::format("Found tmp NPC auto calc health {}.", npc->data.autoCalcHealth));
        health = npc->data.autoCalcHealth;
    }

    return NpcRecord(health, npc->actorData.calcLevelMin, npc->actorData.calcLevelMax);
}

NpcRecord static GetNPCRecord(RE::TESNPC* npc, float baseHealth) {
    float health = std::max((float)npc->data.autoCalcHealth, baseHealth);
    uint16_t minLvl = npc->actorData.calcLevelMin;
    uint16_t maxLvl = npc->actorData.calcLevelMax;
    
    for (auto tuple : *npc->properties)
    {
        if (tuple.first == healthAV && tuple.second.f > health)
        {
            health = tuple.second.f;
        }
    }

    auto templateForm = npc->baseTemplateForm;
    if (templateForm != NULL) {
        if (templateForm->Is<RE::TESNPC>()) {
            auto tmpNpc = templateForm->As<RE::TESNPC>();
            auto tmpRecord = GetTmpNPCHealth(tmpNpc);

            health = tmpRecord.health > health ? tmpRecord.health : health;
            minLvl = tmpRecord.minLvl > minLvl ? tmpRecord.minLvl : minLvl;
            maxLvl = tmpRecord.maxLvl > maxLvl ? tmpRecord.maxLvl : maxLvl;
        }

        if (templateForm->Is<RE::TESLevCharacter>()) {
            auto lvlNpc = templateForm->As<RE::TESLevCharacter>();
            auto tmpRecord = GetLvlNPCHealth(lvlNpc, health);

            health = tmpRecord.health > health ? tmpRecord.health : health;
            minLvl = tmpRecord.minLvl > minLvl ? tmpRecord.minLvl : minLvl;
            maxLvl = tmpRecord.maxLvl > maxLvl ? tmpRecord.maxLvl : maxLvl;
        }
    }

    return NpcRecord(health, minLvl, maxLvl);
}

void ActorProcessor::Process(RE::Actor* actor)
{
    if (!init) {
        return;
    }

    if (actor == NULL) {
        return;
    }

    if (actor->IsDeleted() || actor->IsDisabled()) {
        return;
    }

    auto npc = actor->GetNPC();
    if (npc == NULL) {
        return;
    }

    // TODO: Skip player, nora, nate and some robots

    if (npc->HasPCLevelMult()) {
        REX::INFO(std::format("Skipping Actor [{0}] with PC mult flag.", npc->GetFullName()));

        // TODO: Somehow set health, especially for gator claws etc

        return;
    }

    // REX::INFO(std::format("Processing Actor [{0}].", npc->GetFullName()));

    ProcessUnevenLevels(npc);

    auto maxHealth = actor->GetBaseActorValue(*healthAV);
    auto health = actor->GetActorValue(*healthAV);
    auto npcRecord = GetNPCRecord(npc, maxHealth);
    uint16_t lvlMin = std::max(npc->actorData.calcLevelMin, npcRecord.minLvl);
    uint16_t lvlMax = std::max(npc->actorData.calcLevelMax, npcRecord.maxLvl);
    uint16_t lvlDiff = 0;

    // if (health != maxHealth) {
        REX::INFO(std::format("Actor [0x{0:x}] '{1}' level diff {2} lvl min {3} lvl max {4} base health {5} max health {6} health {7}.", npc->GetFormID(), npc->GetFullName(), lvlDiff, lvlMin, lvlMax, npcRecord.health, maxHealth, health));
    // }
}