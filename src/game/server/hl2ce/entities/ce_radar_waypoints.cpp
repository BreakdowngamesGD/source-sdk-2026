//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: info_radar_target (on base HL2) & dynamic HUD waypoint broadcaster
//          supporting both HL2 and Episodic without colliding with Episodic's
//          vehicle_jeep_episodic.cpp CRadarTarget.
//
//          Gated at runtime by ce_config.h: ce_radar_waypoints (bool)
//
//=============================================================================//

#include "cbase.h"
#include "ce_radar_waypoints.h"
#include "ce_config.h"
#include "hl2_vehicle_radar.h"
#include "igamesystem.h"
#include "entitylist.h"
#include "datamap.h"
#include "player.h"
#include "recipientfilter.h"
#include "usermessages.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// 1. info_radar_target on base HL2 (Episodic defines CRadarTarget in
//    episodic/vehicle_jeep_episodic.cpp — never duplicate LINK_ENTITY_TO_CLASS)
//=============================================================================
#ifndef HL2_EPISODIC

class CCERadarTarget : public CPointEntity
{
	DECLARE_CLASS( CCERadarTarget, CPointEntity );
	DECLARE_DATADESC();

public:
	CCERadarTarget()
		: m_bDisabled( false )
		, m_iType( RADAR_CONTACT_GENERIC )
		, m_iMode( 0 )
		, m_flRadius( 0.0f )
	{
	}

	virtual void Spawn() OVERRIDE
	{
		BaseClass::Spawn();
		AddEffects( EF_NODRAW );
		SetMoveType( MOVETYPE_NONE );
		SetSolid( SOLID_NONE );
	}

	virtual int ObjectCaps() OVERRIDE
	{
		return BaseClass::ObjectCaps() | FCAP_ACROSS_TRANSITION;
	}

	void InputEnable( inputdata_t &inputdata )  { m_bDisabled = false; }
	void InputDisable( inputdata_t &inputdata ) { m_bDisabled = true; }
	void InputSetType( inputdata_t &inputdata ) { m_iType = inputdata.value.Int(); }
	void InputSetRadius( inputdata_t &inputdata ) { m_flRadius = inputdata.value.Float(); }

	bool  m_bDisabled;
	int32 m_iType;
	int32 m_iMode;
	float m_flRadius;
};

LINK_ENTITY_TO_CLASS( info_radar_target, CCERadarTarget );

BEGIN_DATADESC( CCERadarTarget )
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_KEYFIELD( m_flRadius,  FIELD_FLOAT,   "radius" ),
	DEFINE_KEYFIELD( m_iType,     FIELD_INTEGER, "type" ),
	DEFINE_KEYFIELD( m_iMode,     FIELD_INTEGER, "mode" ),

	DEFINE_INPUTFUNC( FIELD_VOID,    "Enable",    InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Disable",   InputDisable ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetType",   InputSetType ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "SetRadius", InputSetRadius ),
END_DATADESC()

#endif // !HL2_EPISODIC

//=============================================================================
// 2. info_radar_waypoint — dynamic HUD waypoint entity (HL2 & Episodic)
//=============================================================================
class CCEDynamicWaypoint : public CPointEntity
{
	DECLARE_CLASS( CCEDynamicWaypoint, CPointEntity );
	DECLARE_DATADESC();

public:
	CCEDynamicWaypoint()
		: m_bDisabled( false )
		, m_iType( RADAR_CONTACT_GENERIC )
		, m_iMode( 0 )
		, m_flRadius( 0.0f )
		, m_bPlayerInside( false )
		, m_iszLabel( NULL_STRING )
	{
	}

	virtual void Spawn() OVERRIDE
	{
		BaseClass::Spawn();
		AddEffects( EF_NODRAW );
		SetMoveType( MOVETYPE_NONE );
		SetSolid( SOLID_NONE );
	}

	virtual int ObjectCaps() OVERRIDE
	{
		return BaseClass::ObjectCaps() | FCAP_ACROSS_TRANSITION;
	}

	void InputEnable( inputdata_t &inputdata )    { m_bDisabled = false; }
	void InputDisable( inputdata_t &inputdata )   { m_bDisabled = true; }
	void InputToggle( inputdata_t &inputdata )    { m_bDisabled = !m_bDisabled; }
	void InputSetType( inputdata_t &inputdata )   { m_iType = inputdata.value.Int(); }
	void InputSetRadius( inputdata_t &inputdata ) { m_flRadius = inputdata.value.Float(); }
	void InputSetLabel( inputdata_t &inputdata )
	{
		inputdata.value.Convert( FIELD_STRING );
		m_iszLabel = inputdata.value.StringID();
	}

	void UpdateProximityOutputs( CBasePlayer *pPlayer )
	{
		if ( !pPlayer || m_bDisabled || m_flRadius <= 0.0f )
			return;

		const float flDistSqr = ( pPlayer->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
		const bool bInside = ( flDistSqr <= ( m_flRadius * m_flRadius ) );

		if ( bInside && !m_bPlayerInside )
		{
			m_bPlayerInside = true;
			m_OnPlayerEntered.FireOutput( pPlayer, this );
		}
		else if ( !bInside && m_bPlayerInside )
		{
			m_bPlayerInside = false;
			m_OnPlayerExited.FireOutput( pPlayer, this );
		}
	}

	bool     m_bDisabled;
	int32    m_iType;
	int32    m_iMode;
	float    m_flRadius;
	bool     m_bPlayerInside;
	string_t m_iszLabel;

	COutputEvent m_OnPlayerEntered;
	COutputEvent m_OnPlayerExited;
};

LINK_ENTITY_TO_CLASS( info_radar_waypoint, CCEDynamicWaypoint );

BEGIN_DATADESC( CCEDynamicWaypoint )
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_KEYFIELD( m_flRadius,  FIELD_FLOAT,   "radius" ),
	DEFINE_KEYFIELD( m_iType,     FIELD_INTEGER, "type" ),
	DEFINE_KEYFIELD( m_iMode,     FIELD_INTEGER, "mode" ),
	DEFINE_KEYFIELD( m_iszLabel,  FIELD_STRING,  "label" ),
	DEFINE_FIELD( m_bPlayerInside, FIELD_BOOLEAN ),

	DEFINE_INPUTFUNC( FIELD_VOID,    "Enable",    InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Disable",   InputDisable ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Toggle",    InputToggle ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetType",   InputSetType ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "SetRadius", InputSetRadius ),
	DEFINE_INPUTFUNC( FIELD_STRING,  "SetLabel",  InputSetLabel ),

	DEFINE_OUTPUT( m_OnPlayerEntered, "OnPlayerEnteredRadius" ),
	DEFINE_OUTPUT( m_OnPlayerExited,  "OnPlayerExitedRadius" ),
END_DATADESC()

//=============================================================================
// 3. Dynamic HUD Waypoint Broadcaster (CAutoGameSystemPerFrame)
//=============================================================================
namespace hl2ce
{

struct RadarContactRecord_t
{
	Vector m_vecOrigin;
	int32  m_iType;
};

// Reads radar target fields via datamap_t (x64-safe) so it works seamlessly
// with both Episodic's CRadarTarget and HL2's CCERadarTarget.
static bool ReadRadarTargetFields( CBaseEntity *pEnt, bool &bDisabled, float &flRadius, int32 &iType )
{
	bDisabled = false;
	flRadius  = 0.0f;
	iType     = RADAR_CONTACT_GENERIC;

	if ( !pEnt )
		return false;

	for ( datamap_t *pMap = pEnt->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
	{
		for ( int i = 0; i < pMap->dataNumFields; ++i )
		{
			const typedescription_t &field = pMap->dataDesc[i];
			if ( !field.externalName )
				continue;

			const char *pPtr = reinterpret_cast<const char *>( pEnt ) + static_cast<intp>( field.fieldOffset[TD_OFFSET_NORMAL] );
			if ( field.fieldType == FIELD_BOOLEAN && !V_stricmp( field.externalName, "StartDisabled" ) )
			{
				bDisabled = *reinterpret_cast<const bool *>( pPtr );
			}
			else if ( field.fieldType == FIELD_FLOAT && !V_stricmp( field.externalName, "radius" ) )
			{
				flRadius = *reinterpret_cast<const float *>( pPtr );
			}
			else if ( field.fieldType == FIELD_INTEGER && !V_stricmp( field.externalName, "type" ) )
			{
				iType = *reinterpret_cast<const int32 *>( pPtr );
			}
		}
	}

	return true;
}

class CCERadarWaypointSystem : public CAutoGameSystemPerFrame
{
public:
	CCERadarWaypointSystem()
		: CAutoGameSystemPerFrame( "HL2CE_RadarWaypoints" )
		, m_flNextUpdateTime( 0.0f )
	{
	}

	virtual void LevelInitPostEntity() OVERRIDE
	{
		m_flNextUpdateTime = 0.0f;
	}

	virtual void FrameUpdatePostEntityThink() OVERRIDE
	{
		if ( !GetConfig().UseRadarWaypoints() )
			return;

		if ( gpGlobals->curtime < m_flNextUpdateTime )
			return;

		m_flNextUpdateTime = gpGlobals->curtime + RADAR_UPDATE_FREQUENCY_FAST;
		BroadcastWaypoints();
	}

	void BroadcastWaypoints()
	{
		if ( !GetConfig().UseRadarWaypoints() )
			return;

		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		if ( !pPlayer || !pPlayer->IsAlive() )
			return;

		// Do not fight with the Episodic Jalopy's own UpdateRadar loop while driving it
		if ( pPlayer->IsInAVehicle() )
			return;

		RadarContactRecord_t contacts[RADAR_MAX_CONTACTS];
		int32 nContacts = 0;

		// Collect active info_radar_waypoint entities
		for ( CBaseEntity *pEnt = gEntList.FindEntityByClassname( NULL, "info_radar_waypoint" );
			  pEnt != NULL && nContacts < RADAR_MAX_CONTACTS;
			  pEnt = gEntList.FindEntityByClassname( pEnt, "info_radar_waypoint" ) )
		{
			CCEDynamicWaypoint *pWaypoint = static_cast<CCEDynamicWaypoint *>( pEnt );
			pWaypoint->UpdateProximityOutputs( pPlayer );

			if ( pWaypoint->m_bDisabled )
				continue;

			if ( pWaypoint->m_flRadius > 0.0f )
			{
				const float flDistSqr = ( pPlayer->GetAbsOrigin() - pWaypoint->GetAbsOrigin() ).LengthSqr();
				if ( flDistSqr > ( pWaypoint->m_flRadius * pWaypoint->m_flRadius ) )
					continue;
			}

			contacts[nContacts].m_vecOrigin = pWaypoint->GetAbsOrigin();
			contacts[nContacts].m_iType     = clamp( pWaypoint->m_iType, 0, ( 1 << RADAR_CONTACT_TYPE_BITS ) - 1 );
			++nContacts;
		}

		// Collect active info_radar_target entities
		for ( CBaseEntity *pEnt = gEntList.FindEntityByClassname( NULL, "info_radar_target" );
			  pEnt != NULL && nContacts < RADAR_MAX_CONTACTS;
			  pEnt = gEntList.FindEntityByClassname( pEnt, "info_radar_target" ) )
		{
			bool bDisabled = false;
			float flRadius = 0.0f;
			int32 iType    = RADAR_CONTACT_GENERIC;
			ReadRadarTargetFields( pEnt, bDisabled, flRadius, iType );

			if ( bDisabled )
				continue;

			if ( flRadius > 0.0f )
			{
				const float flDistSqr = ( pPlayer->GetAbsOrigin() - pEnt->GetAbsOrigin() ).LengthSqr();
				if ( flDistSqr > ( flRadius * flRadius ) )
					continue;
			}

			contacts[nContacts].m_vecOrigin = pEnt->GetAbsOrigin();
			contacts[nContacts].m_iType     = clamp( iType, 0, ( 1 << RADAR_CONTACT_TYPE_BITS ) - 1 );
			++nContacts;
		}

		if ( nContacts == 0 )
			return;

		// Only broadcast if the UpdateRadar usermessage is registered in this build
		if ( usermessages && usermessages->LookupUserMessage( "UpdateRadar" ) >= 0 )
		{
			CSingleUserRecipientFilter filter( pPlayer );
			filter.MakeReliable();

			UserMessageBegin( filter, "UpdateRadar" );
			WRITE_BYTE( static_cast<unsigned char>( nContacts ) );
			for ( int32 i = 0; i < nContacts; ++i )
			{
				WRITE_FLOAT( contacts[i].m_vecOrigin.x );
				WRITE_FLOAT( contacts[i].m_vecOrigin.y );
				WRITE_FLOAT( contacts[i].m_vecOrigin.z );
				WRITE_BYTE( static_cast<unsigned char>( contacts[i].m_iType ) );
			}
			MessageEnd();
		}
	}

private:
	float m_flNextUpdateTime;
};

static CCERadarWaypointSystem g_CERadarWaypointSystem;

void ForceUpdateRadarWaypoints()
{
	g_CERadarWaypointSystem.BroadcastWaypoints();
}

} // namespace hl2ce
