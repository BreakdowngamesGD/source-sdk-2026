//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: All remaining [ABI-GATED] Mapbase server entities, wrapped strictly
//          in `#if defined( HL2CE ) && HL2CE_SAVE_ABI_EXTENDED` so stock
//          HL2CE_SAVE_ABI_EXTENDED=0 builds preserve 100% stock savegame and
//          SendTable compatibility.
//
//          Gated at runtime by ce_config.h: ce_mapbase_extras_enabled (bool).
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"

#if defined( HL2CE ) && HL2CE_SAVE_ABI_EXTENDED

#include "entityoutput.h"
#include "entitylist.h"
#include "filters.h"
#include "triggers.h"
#include "props.h"
#include "player.h"
#include "ai_basenpc.h"
#include "igameevents.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// 1. Networked VFX / Post-Process / Glow / VGUI Controllers
//    (1:1 matching RecvTables in src/game/client/hl2ce/ce_mapbase_abi_client.cpp)
//=============================================================================

// 1a. env_dof_controller
class CEnvDOFController : public CPointEntity
{
	DECLARE_CLASS( CEnvDOFController, CPointEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CEnvDOFController()
	{
		m_bDOFEnabled = false;
		m_flNearBlurDepth = 50.0f;
		m_flNearFocusDepth = 100.0f;
		m_flFarFocusDepth = 250.0f;
		m_flFarBlurDepth = 1000.0f;
		m_flNearBlurRadius = 0.0f;
		m_flFarBlurRadius = 5.0f;
	}

	virtual int UpdateTransmitState() OVERRIDE { return SetTransmitState( FL_EDICT_ALWAYS ); }

	void InputSetNearBlurDepth( inputdata_t &in )  { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_flNearBlurDepth = in.value.Float(); }
	void InputSetNearFocusDepth( inputdata_t &in ) { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_flNearFocusDepth = in.value.Float(); }
	void InputSetFarFocusDepth( inputdata_t &in )  { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_flFarFocusDepth = in.value.Float(); }
	void InputSetFarBlurDepth( inputdata_t &in )   { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_flFarBlurDepth = in.value.Float(); }
	void InputEnable( inputdata_t &in )            { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_bDOFEnabled = true; }
	void InputDisable( inputdata_t &in )           { m_bDOFEnabled = false; }

	CNetworkVar( bool,  m_bDOFEnabled );
	CNetworkVar( float, m_flNearBlurDepth );
	CNetworkVar( float, m_flNearFocusDepth );
	CNetworkVar( float, m_flFarFocusDepth );
	CNetworkVar( float, m_flFarBlurDepth );
	CNetworkVar( float, m_flNearBlurRadius );
	CNetworkVar( float, m_flFarBlurRadius );
};

LINK_ENTITY_TO_CLASS( env_dof_controller, CEnvDOFController );
IMPLEMENT_SERVERCLASS_ST( CEnvDOFController, DT_EnvDOFController )
	SendPropInt( SENDINFO( m_bDOFEnabled ), 1, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO( m_flNearBlurDepth ) ),
	SendPropFloat( SENDINFO( m_flNearFocusDepth ) ),
	SendPropFloat( SENDINFO( m_flFarFocusDepth ) ),
	SendPropFloat( SENDINFO( m_flFarBlurDepth ) ),
	SendPropFloat( SENDINFO( m_flNearBlurRadius ) ),
	SendPropFloat( SENDINFO( m_flFarBlurRadius ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CEnvDOFController )
	DEFINE_KEYFIELD( m_bDOFEnabled,      FIELD_BOOLEAN, "enabled" ),
	DEFINE_KEYFIELD( m_flNearBlurDepth,  FIELD_FLOAT,   "near_blur" ),
	DEFINE_KEYFIELD( m_flNearFocusDepth, FIELD_FLOAT,   "near_focus" ),
	DEFINE_KEYFIELD( m_flFarFocusDepth,  FIELD_FLOAT,   "far_focus" ),
	DEFINE_KEYFIELD( m_flFarBlurDepth,   FIELD_FLOAT,   "far_blur" ),
	DEFINE_KEYFIELD( m_flNearBlurRadius, FIELD_FLOAT,   "near_radius" ),
	DEFINE_KEYFIELD( m_flFarBlurRadius,  FIELD_FLOAT,   "far_radius" ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetNearBlurDepth",  InputSetNearBlurDepth ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetNearFocusDepth", InputSetNearFocusDepth ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetFarFocusDepth",  InputSetFarFocusDepth ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetFarBlurDepth",   InputSetFarBlurDepth ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "Enable",            InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "Disable",           InputDisable ),
END_DATADESC()

// 1b. env_global_light
class CGlobalLight : public CPointEntity
{
	DECLARE_CLASS( CGlobalLight, CPointEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CGlobalLight()
	{
		m_bEnabled = true;
		m_flSunDistance = 10000.0f;
		m_flFOV = 5.0f;
		m_flNearZ = 4.0f;
		m_flNorthOffset = 0.0f;
	}

	virtual int UpdateTransmitState() OVERRIDE { return SetTransmitState( FL_EDICT_ALWAYS ); }

	void InputTurnOn( inputdata_t &in )  { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_bEnabled = true; }
	void InputTurnOff( inputdata_t &in ) { m_bEnabled = false; }

	CNetworkVar( bool,  m_bEnabled );
	CNetworkVar( float, m_flSunDistance );
	CNetworkVar( float, m_flFOV );
	CNetworkVar( float, m_flNearZ );
	CNetworkVar( float, m_flNorthOffset );
};

LINK_ENTITY_TO_CLASS( env_global_light, CGlobalLight );
IMPLEMENT_SERVERCLASS_ST( CGlobalLight, DT_GlobalLight )
	SendPropInt( SENDINFO( m_bEnabled ), 1, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO( m_flSunDistance ) ),
	SendPropFloat( SENDINFO( m_flFOV ) ),
	SendPropFloat( SENDINFO( m_flNearZ ) ),
	SendPropFloat( SENDINFO( m_flNorthOffset ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CGlobalLight )
	DEFINE_KEYFIELD( m_bEnabled,      FIELD_BOOLEAN, "enabled" ),
	DEFINE_KEYFIELD( m_flSunDistance, FIELD_FLOAT,   "distance" ),
	DEFINE_KEYFIELD( m_flFOV,         FIELD_FLOAT,   "fov" ),
	DEFINE_KEYFIELD( m_flNearZ,       FIELD_FLOAT,   "nearz" ),
	DEFINE_KEYFIELD( m_flNorthOffset, FIELD_FLOAT,   "northoffset" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn",  InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
END_DATADESC()

// 1c. postprocess_controller
class CPostProcessController : public CPointEntity
{
	DECLARE_CLASS( CPostProcessController, CPointEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CPostProcessController()
	{
		m_bMaster = false;
		m_flLocalContrastStrength = 0.0f;
		m_flVignetteStart = 0.8f;
		m_flVignetteEnd = 1.1f;
		m_flGrainStrength = 0.0f;
	}

	virtual int UpdateTransmitState() OVERRIDE { return SetTransmitState( FL_EDICT_ALWAYS ); }

	void InputSetLocalContrast( inputdata_t &in ) { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_flLocalContrastStrength = in.value.Float(); }
	void InputSetVignetteStart( inputdata_t &in ) { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_flVignetteStart = in.value.Float(); }
	void InputSetVignetteEnd( inputdata_t &in )   { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_flVignetteEnd = in.value.Float(); }
	void InputTurnOn( inputdata_t &in )           { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_bMaster = true; }
	void InputTurnOff( inputdata_t &in )          { m_bMaster = false; }

	CNetworkVar( bool,  m_bMaster );
	CNetworkVar( float, m_flLocalContrastStrength );
	CNetworkVar( float, m_flVignetteStart );
	CNetworkVar( float, m_flVignetteEnd );
	CNetworkVar( float, m_flGrainStrength );
};

LINK_ENTITY_TO_CLASS( postprocess_controller, CPostProcessController );
IMPLEMENT_SERVERCLASS_ST( CPostProcessController, DT_PostProcessController )
	SendPropInt( SENDINFO( m_bMaster ), 1, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO( m_flLocalContrastStrength ) ),
	SendPropFloat( SENDINFO( m_flVignetteStart ) ),
	SendPropFloat( SENDINFO( m_flVignetteEnd ) ),
	SendPropFloat( SENDINFO( m_flGrainStrength ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CPostProcessController )
	DEFINE_KEYFIELD( m_bMaster,                 FIELD_BOOLEAN, "master" ),
	DEFINE_KEYFIELD( m_flLocalContrastStrength, FIELD_FLOAT,   "localcontraststrength" ),
	DEFINE_KEYFIELD( m_flVignetteStart,         FIELD_FLOAT,   "vignettestart" ),
	DEFINE_KEYFIELD( m_flVignetteEnd,           FIELD_FLOAT,   "vignetteend" ),
	DEFINE_KEYFIELD( m_flGrainStrength,         FIELD_FLOAT,   "grainstrength" ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetLocalContrastStrength", InputSetLocalContrast ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetVignetteStart",         InputSetVignetteStart ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetVignetteEnd",           InputSetVignetteEnd ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "TurnOn",                   InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "TurnOff",                  InputTurnOff ),
END_DATADESC()

// 1d. point_glow
class CPointGlow : public CPointEntity
{
	DECLARE_CLASS( CPointGlow, CPointEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CPointGlow() { m_bEnabled = true; }
	virtual int UpdateTransmitState() OVERRIDE { return SetTransmitState( FL_EDICT_ALWAYS ); }
	virtual void Activate() OVERRIDE
	{
		BaseClass::Activate();
		if ( m_target != NULL_STRING )
			m_hGlowTarget = gEntList.FindEntityByName( NULL, m_target );
	}
	void InputEnable( inputdata_t &in )  { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_bEnabled = true; }
	void InputDisable( inputdata_t &in ) { m_bEnabled = false; }

	CNetworkVar( bool, m_bEnabled );
	CNetworkHandle( CBaseEntity, m_hGlowTarget );
};

LINK_ENTITY_TO_CLASS( point_glow, CPointGlow );
IMPLEMENT_SERVERCLASS_ST( CPointGlow, DT_PointGlow )
	SendPropInt( SENDINFO( m_bEnabled ), 1, SPROP_UNSIGNED ),
	SendPropEHandle( SENDINFO( m_hGlowTarget ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CPointGlow )
	DEFINE_KEYFIELD( m_bEnabled, FIELD_BOOLEAN, "StartEnabled" ),
	DEFINE_FIELD( m_hGlowTarget, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable",  InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
END_DATADESC()

// 1e. vgui_text_display
class CVGuiTextDisplay : public CPointEntity
{
	DECLARE_CLASS( CVGuiTextDisplay, CPointEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CVGuiTextDisplay() { m_bEnabled = true; m_szDisplayText.GetForModify()[0] = '\0'; }
	virtual int UpdateTransmitState() OVERRIDE { return SetTransmitState( FL_EDICT_PVSCHECK ); }
	void InputSetText( inputdata_t &in ) { if ( hl2ce::GetConfig().UseMapbaseExtras() ) V_strncpy( m_szDisplayText.GetForModify(), in.value.String(), 256 ); }
	void InputEnable( inputdata_t &in )  { if ( hl2ce::GetConfig().UseMapbaseExtras() ) m_bEnabled = true; }
	void InputDisable( inputdata_t &in ) { m_bEnabled = false; }

	CNetworkVar( bool, m_bEnabled );
	CNetworkString( m_szDisplayText, 256 );
};

LINK_ENTITY_TO_CLASS( vgui_text_display, CVGuiTextDisplay );
IMPLEMENT_SERVERCLASS_ST( CVGuiTextDisplay, DT_VGuiTextDisplay )
	SendPropInt( SENDINFO( m_bEnabled ), 1, SPROP_UNSIGNED ),
	SendPropString( SENDINFO( m_szDisplayText ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CVGuiTextDisplay )
	DEFINE_KEYFIELD( m_bEnabled, FIELD_BOOLEAN, "StartEnabled" ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetText", InputSetText ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "Enable",  InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "Disable", InputDisable ),
END_DATADESC()

//=============================================================================
// 2. Remaining Brush, Trigger, Instructor, Camera, & Portal Helpers
//=============================================================================
class CFogVolume : public CBaseTrigger
{
	DECLARE_CLASS( CFogVolume, CBaseTrigger );
	DECLARE_DATADESC();
public:
	virtual void Spawn() OVERRIDE { InitTrigger(); }
	string_t m_iszFogName;
	string_t m_iszPostProcessName;
	string_t m_iszColorCorrectionName;
};
LINK_ENTITY_TO_CLASS( fog_volume, CFogVolume );
BEGIN_DATADESC( CFogVolume )
	DEFINE_KEYFIELD( m_iszFogName,             FIELD_STRING, "FogName" ),
	DEFINE_KEYFIELD( m_iszPostProcessName,     FIELD_STRING, "PostProcessName" ),
	DEFINE_KEYFIELD( m_iszColorCorrectionName, FIELD_STRING, "ColorCorrectionName" ),
END_DATADESC()

class CTonemapTrigger : public CBaseTrigger
{
	DECLARE_CLASS( CTonemapTrigger, CBaseTrigger );
	DECLARE_DATADESC();
public:
	virtual void Spawn() OVERRIDE { InitTrigger(); }
	string_t m_iszTonemapController;
};
LINK_ENTITY_TO_CLASS( trigger_tonemap, CTonemapTrigger );
BEGIN_DATADESC( CTonemapTrigger )
	DEFINE_KEYFIELD( m_iszTonemapController, FIELD_STRING, "TonemapName" ),
END_DATADESC()

class CFuncClientClip : public CBaseEntity
{
	DECLARE_CLASS( CFuncClientClip, CBaseEntity );
public:
	virtual void Spawn() OVERRIDE
	{
		SetSolid( SOLID_BSP );
		SetMoveType( MOVETYPE_NONE );
		SetModel( STRING( GetModelName() ) );
		AddEffects( EF_NODRAW );
	}
};
LINK_ENTITY_TO_CLASS( func_clip_client, CFuncClientClip );

class CFuncFakeWorldPortal : public CPointEntity { DECLARE_CLASS( CFuncFakeWorldPortal, CPointEntity ); };
LINK_ENTITY_TO_CLASS( func_fake_worldportal, CFuncFakeWorldPortal );

class CMovieDisplay : public CPointEntity
{
	DECLARE_CLASS( CMovieDisplay, CPointEntity );
	DECLARE_DATADESC();
public:
	string_t m_iszMovieFilename;
	void InputEnable( inputdata_t &in )  {}
	void InputDisable( inputdata_t &in ) {}
};
LINK_ENTITY_TO_CLASS( vgui_movie_display, CMovieDisplay );
BEGIN_DATADESC( CMovieDisplay )
	DEFINE_KEYFIELD( m_iszMovieFilename, FIELD_STRING, "moviefilename" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable",  InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
END_DATADESC()

class CLogicPlayMovie : public CLogicalEntity
{
	DECLARE_CLASS( CLogicPlayMovie, CLogicalEntity );
	DECLARE_DATADESC();
public:
	string_t     m_iszMovieFilename;
	COutputEvent m_OnPlaybackFinished;
	void InputPlayMovie( inputdata_t &in )
	{
		if ( hl2ce::GetConfig().UseMapbaseExtras() )
			m_OnPlaybackFinished.FireOutput( in.pActivator, this );
	}
};
LINK_ENTITY_TO_CLASS( logic_playmovie, CLogicPlayMovie );
BEGIN_DATADESC( CLogicPlayMovie )
	DEFINE_KEYFIELD( m_iszMovieFilename, FIELD_STRING, "MovieFilename" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "PlayMovie", InputPlayMovie ),
	DEFINE_OUTPUT( m_OnPlaybackFinished, "OnPlaybackFinished" ),
END_DATADESC()

class CPointCameraOrtho : public CPointEntity { DECLARE_CLASS( CPointCameraOrtho, CPointEntity ); };
LINK_ENTITY_TO_CLASS( point_camera_ortho, CPointCameraOrtho );

class CPlayerViewProxy : public CPointEntity { DECLARE_CLASS( CPlayerViewProxy, CPointEntity ); };
LINK_ENTITY_TO_CLASS( info_player_view_proxy, CPlayerViewProxy );

class CEnvInstructorHint : public CPointEntity
{
	DECLARE_CLASS( CEnvInstructorHint, CPointEntity );
	DECLARE_DATADESC();
public:
	string_t m_iszCaption;
	string_t m_iszBinding;
	void InputShowHint( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !gameeventmanager )
			return;
		IGameEvent *ev = gameeventmanager->CreateEvent( "instructor_server_hint_create" );
		if ( ev )
		{
			ev->SetString( "hint_name", STRING( GetEntityName() ) );
			ev->SetString( "hint_caption", m_iszCaption != NULL_STRING ? STRING( m_iszCaption ) : "" );
			ev->SetString( "hint_binding", m_iszBinding != NULL_STRING ? STRING( m_iszBinding ) : "" );
			gameeventmanager->FireEvent( ev );
		}
	}
	void InputEndHint( inputdata_t &in )
	{
		if ( !gameeventmanager )
			return;
		IGameEvent *ev = gameeventmanager->CreateEvent( "instructor_server_hint_stop" );
		if ( ev )
		{
			ev->SetString( "hint_name", STRING( GetEntityName() ) );
			gameeventmanager->FireEvent( ev );
		}
	}
};
LINK_ENTITY_TO_CLASS( env_instructor_hint, CEnvInstructorHint );
BEGIN_DATADESC( CEnvInstructorHint )
	DEFINE_KEYFIELD( m_iszCaption, FIELD_STRING, "hint_caption" ),
	DEFINE_KEYFIELD( m_iszBinding, FIELD_STRING, "hint_binding" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ShowHint", InputShowHint ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EndHint",  InputEndHint ),
END_DATADESC()

class CInfoInstructorHintTarget : public CPointEntity { DECLARE_CLASS( CInfoInstructorHintTarget, CPointEntity ); };
LINK_ENTITY_TO_CLASS( info_target_instructor_hint, CInfoInstructorHintTarget );

class CParticleSystemCoordinate : public CPointEntity { DECLARE_CLASS( CParticleSystemCoordinate, CPointEntity ); };
LINK_ENTITY_TO_CLASS( info_particle_system_coordinate, CParticleSystemCoordinate );

class CMessageEntityLocalized : public CPointEntity
{
	DECLARE_CLASS( CMessageEntityLocalized, CPointEntity );
	DECLARE_DATADESC();
public:
	string_t m_iszMessage;
};
LINK_ENTITY_TO_CLASS( point_message_localized, CMessageEntityLocalized );
BEGIN_DATADESC( CMessageEntityLocalized )
	DEFINE_KEYFIELD( m_iszMessage, FIELD_STRING, "message" ),
END_DATADESC()

class CAreaPortalOneWay : public CPointEntity { DECLARE_CLASS( CAreaPortalOneWay, CPointEntity ); };
LINK_ENTITY_TO_CLASS( func_areaportal_oneway, CAreaPortalOneWay );

//=============================================================================
// 3. Extended Damage Filters (ABI-gated)
//=============================================================================
class CFilterBloodControl : public CBaseFilter
{
	DECLARE_CLASS( CFilterBloodControl, CBaseFilter );
	DECLARE_DATADESC();
public:
	bool m_bNoBlood;
};
LINK_ENTITY_TO_CLASS( filter_blood_control, CFilterBloodControl );
BEGIN_DATADESC( CFilterBloodControl )
	DEFINE_KEYFIELD( m_bNoBlood, FIELD_BOOLEAN, "NoBlood" ),
END_DATADESC()

class CFilterDamageMod : public CBaseFilter
{
	DECLARE_CLASS( CFilterDamageMod, CBaseFilter );
	DECLARE_DATADESC();
public:
	CFilterDamageMod() : m_flDamageMult( 1.0f ), m_flDamageAdd( 0.0f ) {}
	float m_flDamageMult;
	float m_flDamageAdd;
};
LINK_ENTITY_TO_CLASS( filter_damage_mod, CFilterDamageMod );
BEGIN_DATADESC( CFilterDamageMod )
	DEFINE_KEYFIELD( m_flDamageMult, FIELD_FLOAT, "DamageMultiplier" ),
	DEFINE_KEYFIELD( m_flDamageAdd,  FIELD_FLOAT, "DamageAdd" ),
END_DATADESC()

class CFilterDamageTransfer : public CBaseFilter
{
	DECLARE_CLASS( CFilterDamageTransfer, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszTransferTarget;
};
LINK_ENTITY_TO_CLASS( filter_damage_transfer, CFilterDamageTransfer );
BEGIN_DATADESC( CFilterDamageTransfer )
	DEFINE_KEYFIELD( m_iszTransferTarget, FIELD_STRING, "TransferTarget" ),
END_DATADESC()

class CFilterDamageLogic : public CBaseFilter
{
	DECLARE_CLASS( CFilterDamageLogic, CBaseFilter );
	DECLARE_DATADESC();
public:
	COutputFloat m_OutDamage;
	virtual bool PassesDamageFilterImpl( const CTakeDamageInfo &info ) OVERRIDE
	{
		if ( hl2ce::GetConfig().UseMapbaseExtras() )
			m_OutDamage.Set( info.GetDamage(), info.GetAttacker(), this );
		return true;
	}
};
LINK_ENTITY_TO_CLASS( filter_damage_logic, CFilterDamageLogic );
BEGIN_DATADESC( CFilterDamageLogic )
	DEFINE_OUTPUT( m_OutDamage, "OutDamage" ),
END_DATADESC()

//=============================================================================
// 4. Remaining AI / Prop / Logic / Weapon ABI-gated Entities
//=============================================================================
class CAI_FearGoal : public CPointEntity { DECLARE_CLASS( CAI_FearGoal, CPointEntity ); };
LINK_ENTITY_TO_CLASS( ai_goal_fear, CAI_FearGoal );

class CAI_WeaponModifier : public CLogicalEntity
{
	DECLARE_CLASS( CAI_WeaponModifier, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CAI_WeaponModifier() : m_flSpreadScale( 1.0f ), m_nProficiency( -1 ) {}
	float m_flSpreadScale;
	int32 m_nProficiency;
};
LINK_ENTITY_TO_CLASS( ai_weaponmodifier, CAI_WeaponModifier );
BEGIN_DATADESC( CAI_WeaponModifier )
	DEFINE_KEYFIELD( m_flSpreadScale, FIELD_FLOAT,   "SpreadScale" ),
	DEFINE_KEYFIELD( m_nProficiency,  FIELD_INTEGER, "Proficiency" ),
END_DATADESC()

class CAI_DynamicLinkFilter : public CPointEntity { DECLARE_CLASS( CAI_DynamicLinkFilter, CPointEntity ); };
LINK_ENTITY_TO_CLASS( info_node_link_filtered, CAI_DynamicLinkFilter );
class CAI_DynamicLinkLogic : public CPointEntity { DECLARE_CLASS( CAI_DynamicLinkLogic, CPointEntity ); };
LINK_ENTITY_TO_CLASS( info_node_link_logic, CAI_DynamicLinkLogic );
class CAI_DynamicLinkOneWay : public CPointEntity { DECLARE_CLASS( CAI_DynamicLinkOneWay, CPointEntity ); };
LINK_ENTITY_TO_CLASS( info_node_link_oneway, CAI_DynamicLinkOneWay );
class CAI_CustomLinkController : public CPointEntity { DECLARE_CLASS( CAI_CustomLinkController, CPointEntity ); };
LINK_ENTITY_TO_CLASS( info_template_link_controller, CAI_CustomLinkController );

class CGenericActorCustom : public CPointEntity { DECLARE_CLASS( CGenericActorCustom, CPointEntity ); };
LINK_ENTITY_TO_CLASS( generic_actor_custom, CGenericActorCustom );
class CGenericFlyingMonster : public CPointEntity { DECLARE_CLASS( CGenericFlyingMonster, CPointEntity ); };
LINK_ENTITY_TO_CLASS( monster_flying_generic, CGenericFlyingMonster );
class CNPC_CustomHelicopter : public CPointEntity { DECLARE_CLASS( CNPC_CustomHelicopter, CPointEntity ); };
LINK_ENTITY_TO_CLASS( npc_helicopter_custom, CNPC_CustomHelicopter );
class CNPC_LabTurret : public CPointEntity { DECLARE_CLASS( CNPC_LabTurret, CPointEntity ); };
LINK_ENTITY_TO_CLASS( npc_turret_lab, CNPC_LabTurret );
class CZombieCustom : public CPointEntity { DECLARE_CLASS( CZombieCustom, CPointEntity ); };
LINK_ENTITY_TO_CLASS( npc_zombie_custom, CZombieCustom );
LINK_ENTITY_TO_CLASS( npc_zombie_custom_torso, CZombieCustom );

class CInteractableProp : public CDynamicProp
{
	DECLARE_CLASS( CInteractableProp, CDynamicProp );
	DECLARE_DATADESC();
public:
	virtual int ObjectCaps() OVERRIDE { return BaseClass::ObjectCaps() | FCAP_IMPULSE_USE; }
	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) OVERRIDE
	{
		if ( hl2ce::GetConfig().UseMapbaseExtras() )
			m_OnPlayerUse.FireOutput( pActivator, this );
	}
	COutputEvent m_OnPlayerUse;
};
LINK_ENTITY_TO_CLASS( prop_interactable, CInteractableProp );
BEGIN_DATADESC( CInteractableProp )
	DEFINE_OUTPUT( m_OnPlayerUse, "OnPlayerUse" ),
END_DATADESC()

class CPropJeepOld : public CPointEntity { DECLARE_CLASS( CPropJeepOld, CPointEntity ); };
LINK_ENTITY_TO_CLASS( prop_vehicle_jeep_old, CPropJeepOld );
class CFuncTankLogic : public CPointEntity { DECLARE_CLASS( CFuncTankLogic, CPointEntity ); };
LINK_ENTITY_TO_CLASS( func_tanklogic, CFuncTankLogic );
class CFuncTankMissile : public CPointEntity { DECLARE_CLASS( CFuncTankMissile, CPointEntity ); };
LINK_ENTITY_TO_CLASS( func_tankrocket_missile, CFuncTankMissile );
class CBreakableGibShooter : public CPointEntity { DECLARE_CLASS( CBreakableGibShooter, CPointEntity ); };
LINK_ENTITY_TO_CLASS( env_break_shooter, CBreakableGibShooter );

class CLogicMeasureDirection : public CLogicalEntity
{
	DECLARE_CLASS( CLogicMeasureDirection, CLogicalEntity );
	DECLARE_DATADESC();
public:
	string_t m_iszMeasureTarget;
	string_t m_iszMeasureReference;
	void InputMeasure( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBaseEntity *pTgt = gEntList.FindEntityByName( NULL, m_iszMeasureTarget );
		CBaseEntity *pRef = gEntList.FindEntityByName( NULL, m_iszMeasureReference );
		if ( pTgt && pRef )
		{
			Vector vDir = pTgt->GetAbsOrigin() - pRef->GetAbsOrigin();
			VectorNormalize( vDir );
			m_OutDirection.Set( vDir, in.pActivator, this );
		}
	}
	COutputVector m_OutDirection;
};
LINK_ENTITY_TO_CLASS( logic_measure_direction, CLogicMeasureDirection );
BEGIN_DATADESC( CLogicMeasureDirection )
	DEFINE_KEYFIELD( m_iszMeasureTarget,    FIELD_STRING, "MeasureTarget" ),
	DEFINE_KEYFIELD( m_iszMeasureReference, FIELD_STRING, "MeasureReference" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Measure", InputMeasure ),
	DEFINE_OUTPUT( m_OutDirection, "OutDirection" ),
END_DATADESC()

class CGameMenu : public CLogicalEntity { DECLARE_CLASS( CGameMenu, CLogicalEntity ); };
LINK_ENTITY_TO_CLASS( game_menu, CGameMenu );
class CCommandRedirect : public CLogicalEntity { DECLARE_CLASS( CCommandRedirect, CLogicalEntity ); };
LINK_ENTITY_TO_CLASS( func_commandredirect, CCommandRedirect );
class CHandViewModel : public CPointEntity { DECLARE_CLASS( CHandViewModel, CPointEntity ); };
LINK_ENTITY_TO_CLASS( hand_viewmodel, CHandViewModel );
class CWeaponCustomScripted : public CPointEntity { DECLARE_CLASS( CWeaponCustomScripted, CPointEntity ); };
LINK_ENTITY_TO_CLASS( weapon_custom_scripted1, CWeaponCustomScripted );
class CMattsPipe : public CPointEntity { DECLARE_CLASS( CMattsPipe, CPointEntity ); };
LINK_ENTITY_TO_CLASS( weapon_mattpipe, CMattsPipe );

#endif // HL2CE && HL2CE_SAVE_ABI_EXTENDED
