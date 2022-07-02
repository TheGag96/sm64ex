#include <stdio.h>
#include "../network.h"
#include "pc/debuglog.h"

void network_send_player_settings(void) {
    char playerName[MAX_PLAYER_STRING+1] = { 0 };
    if (snprintf(playerName, MAX_PLAYER_STRING, "%s", configPlayerName) < 0) {
        LOG_INFO("truncating player name");
    }

    struct Packet p = { 0 };
    packet_init(&p, PACKET_PLAYER_SETTINGS, true, PLMT_NONE);
    packet_write(&p, &gNetworkPlayers[0].globalIndex, sizeof(u8));
    packet_write(&p, playerName, MAX_PLAYER_STRING * sizeof(u8));
    packet_write(&p, &configPlayerModel, sizeof(u8));
    packet_write(&p, &configPlayerPalette, sizeof(u8));
    packet_write(&p, &configPlayerPaletteReal, sizeof(struct PlayerPalette));

    if (gNetworkPlayerLocal != NULL) {
        if (snprintf(gNetworkPlayerLocal->name, MAX_PLAYER_STRING, "%s", playerName) < 0) {
            LOG_INFO("truncating player name");
        }
    }

    network_send(&p);
}

void network_receive_player_settings(struct Packet* p) {
    u8 globalId;
    char playerName[MAX_PLAYER_STRING+1] = { 0 };
    u8 playerModel;
    u8 playerPalette;
    struct PlayerPalette playerPaletteReal; //TODO GAG: Rename

    packet_read(p, &globalId, sizeof(u8));
    packet_read(p, &playerName, MAX_PLAYER_STRING * sizeof(u8));
    packet_read(p, &playerModel, sizeof(u8));
    packet_read(p, &playerPalette, sizeof(u8));
    packet_read(p, &playerPaletteReal, sizeof(struct PlayerPalette));

    if (globalId == gNetworkPlayers[0].globalIndex || globalId > MAX_PLAYERS) {
        LOG_ERROR("Received player settings from improper player.");
        return;
    }

    // anti spoof
    if (packet_spoofed(p, globalId)) {
        LOG_ERROR("rx spoofed player settings");
        return;
    }

    // sanity check
    if (playerModel >= CT_MAX) { playerModel = CT_MARIO; }
    if (playerPalette >= PALETTE_MAX) { playerPalette = 0; }

    struct NetworkPlayer* np = network_player_from_global_index(globalId);
    if (snprintf(np->name, MAX_PLAYER_STRING, "%s", playerName) < 0) {
        LOG_INFO("truncating player name");
    }

    if (np->modelIndex   == np->overrideModelIndex)   { np->overrideModelIndex   = playerModel;   }
    if (np->paletteIndex == np->overridePaletteIndex) { np->overridePaletteIndex = playerPalette; }
    if (memcmp(&np->palette, &np->overridePalette, sizeof(struct PlayerPalette)) == 0) { np->overridePalette = playerPaletteReal; }

    np->modelIndex   = playerModel;
    np->paletteIndex = playerPalette;
    np->palette      = playerPaletteReal;

    network_player_update_model(np->localIndex);
}
