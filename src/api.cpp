// New Vegas Co-op by Zyrcxies (https://github.com/Zyrcxies/NewVegasCoop). Reusing this code? See LICENSE: credit and the same license are required.

// The read-only API other plugins may ask for (include/NVCoopApi.h). Co-op itself never calls it.

#include "nvse/PluginAPI.h"

#include "../include/NVCoopApi.h"
#include "plugin.h"

#include <cstring>

namespace
{
    NVCoopRole __cdecl Role()
    {
        switch (g_coop.GetRole())
        {
        case coop::Role::Host:
            return NVCoopRole_Host;
        case coop::Role::Friend:
            return g_coop.GetFriendState() == coop::FriendState::Joined ? NVCoopRole_Friend : NVCoopRole_None;
        default:
            return NVCoopRole_None;
        }
    }

    uint8_t __cdecl MyPlayerId() { return g_coop.MyPlayerId(); }

    uint32_t __cdecl Players(uint8_t* ids, uint32_t max)
    {
        if (Role() == NVCoopRole_None)
            return 0;
        uint32_t count = 0;
        auto add = [&](uint8_t id) {
            if (ids && count < max)
                ids[count] = id;
            ++count;
        };
        add(g_coop.MyPlayerId());
        for (const auto& [id, remote] : g_coop.Remotes())
            if (id != g_coop.MyPlayerId())
                add(id);
        return count;
    }

    uint32_t __cdecl PlayerName(uint8_t id, char* buffer, uint32_t size)
    {
        const std::string name = g_coop.NameOf(id);
        if (buffer && size)
        {
            const size_t n = name.size() < size - 1 ? name.size() : size - 1;
            std::memcpy(buffer, name.data(), n);
            buffer[n] = 0;
        }
        return static_cast<uint32_t>(name.size());
    }

    uint32_t __cdecl HostRefOf(uint32_t localRef)
    {
        if (Role() != NVCoopRole_Friend || !localRef)
            return localRef;
        if (uint32_t npc = g_npcs.HostRefOf(localRef))
            return npc;  // its own id unless the host's game made it
        return g_coop.HostItemOf(localRef);
    }

    uint32_t __cdecl LocalRefOf(uint32_t hostRef)
    {
        if (Role() != NVCoopRole_Friend || !hostRef)
            return hostRef;
        if (TESObjectREFR* npc = g_npcs.OurRefOf(hostRef))
            return game::RefId(npc);
        return g_coop.OurItemOf(hostRef);
    }

    uint32_t __cdecl PlayerRefOf(uint8_t id)
    {
        if (id == g_coop.MyPlayerId())
            return Role() == NVCoopRole_None ? 0 : game::RefId(game::Player());
        TESObjectREFR* standIn = g_standIns.Character(id);
        return standIn ? game::RefId(standIn) : 0;
    }

    const NVCoopApi kApi = {
        sizeof(NVCoopApi),
        NVCOOP_API_VERSION,
        Role,
        MyPlayerId,
        Players,
        PlayerName,
        HostRefOf,
        LocalRefOf,
        PlayerRefOf,
    };
}

extern "C" const NVCoopApi* __cdecl NVCoop_GetApi(uint32_t version)
{
    return version <= NVCOOP_API_VERSION ? &kApi : nullptr;
}
