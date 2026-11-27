#include "NpcProcessor.h"
#include "ExceptionManager.h"
#include <algorithm>

uint16_t static umin(uint16_t a, uint16_t b) {
    return std::min(a, b);
}

uint16_t static umax(uint16_t a, uint16_t b) {
    return std::max(a, b);
}

int16_t static imin(int16_t a, int16_t b) {
    return std::min(a, b);
}

int16_t static imax(int16_t a, int16_t b) {
    return std::max(a, b);
}

void ProcessPCLevelMultNPC(RE::TESNPC* npc)
{
    auto calcLevelMin = npc->actorData.calcLevelMin;
    auto calcLevelMax = npc->actorData.calcLevelMax;

    uint16_t diff = std::abs((int16_t)calcLevelMax - (int16_t)calcLevelMin);
    if (calcLevelMax > calcLevelMin && diff <= 25) {
        return;
    }

    int16_t minDiff = imax(0, 5 - calcLevelMin);
    calcLevelMin = calcLevelMin + minDiff;
    int16_t maxDiff = 10 + imax(0, imin(50 - calcLevelMin, 5));
    calcLevelMax = umin(calcLevelMin + maxDiff, 99);
    npc->actorData.calcLevelMin = calcLevelMin;
    npc->actorData.calcLevelMax = calcLevelMax;

    // REX::INFO(std::format("PC Mult NPC [{0}] '{1}' lvl min {2} lvl max {3}.", npc->GetFormID(), npc->GetFullName(), calcLevelMin, calcLevelMax));
}

void ProcessFixedNPC(RE::TESNPC* npc)
{
    auto calcLevelMin = npc->actorData.calcLevelMin;
    auto calcLevelMax = npc->actorData.calcLevelMax;

    if (calcLevelMin == 0 && calcLevelMax == 0)
    {
        npc->actorData.calcLevelMin = npc->actorData.level;
        npc->actorData.calcLevelMax = npc->actorData.level;
        return;
    }

    calcLevelMin = umax(calcLevelMin, npc->actorData.level);
    int16_t minDiff = imax(0, 5 - calcLevelMin);
    calcLevelMin = calcLevelMin + minDiff;

    int16_t maxDiff = 10 + imax(0, imin(50 - calcLevelMin, 5));
    calcLevelMax = calcLevelMax <= calcLevelMin ? calcLevelMin : umin(calcLevelMin + maxDiff, calcLevelMax);

    npc->actorData.calcLevelMin = calcLevelMin;
    npc->actorData.calcLevelMax = calcLevelMax;
    npc->actorData.level = umin(npc->actorData.level, calcLevelMax);

    // REX::INFO(std::format("NPC [0x{0:x}] '{1}' lvl min {2} lvl max {3}.", npc->GetFormID(), npc->GetFullName(), calcLevelMin, calcLevelMax));
}

void NpcProcessor::ProcessAll()
{
    auto dataHandler = RE::TESDataHandler::GetSingleton();
    if (dataHandler == NULL)
    {
        return;
    }

    for (auto currentNPC : dataHandler->GetFormArray<RE::TESNPC>())
    {
        if (currentNPC == NULL || ExceptionManager::Contains(currentNPC))
        {
            continue;
        }

        if (currentNPC->HasPCLevelMult())
        {
            ProcessPCLevelMultNPC(currentNPC);
        }
        else
        {
            ProcessFixedNPC(currentNPC);
        }
    }
}