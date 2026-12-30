//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: info_radar_target (for base HL2) and dynamic HUD waypoint system
//          for both HL2 and Episodic.
//
//          Gated at runtime by ce_config.h: ce_radar_waypoints (bool)
//
//=============================================================================//

#ifndef HL2CE_CE_RADAR_WAYPOINTS_H
#define HL2CE_CE_RADAR_WAYPOINTS_H
#ifdef _WIN32
#pragma once
#endif

namespace hl2ce
{

// Forces an immediate radar/waypoint update broadcast to players.
void ForceUpdateRadarWaypoints();

} // namespace hl2ce

#endif // HL2CE_CE_RADAR_WAYPOINTS_H
