//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Remaining standalone Mapbase Point, Trigger, AI Helper, and
//          Gameplay Utility entities (x64-safe).
//          Gated at runtime by ce_config.h: ce_mapbase_extras_enabled (bool).
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"
#include "entityoutput.h"
#include "entitylist.h"
#include "filters.h"
#include "triggers.h"
#include "items.h"
#include "player.h"
#include "ai_basenpc.h"
#include "RagdollBoogie.h"
#include "igameevents.h"
#include "recipientfilter.h"
#include "usermessages.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// 1. point_copy_size
//=============================================================================
class CPointCopySize : public CPointEntity
{
	DECLARE_CLASS( CPointCopySize, CPointEntity );
	DECLARE_DATADESC();
public:
	string_t m_iszSource;
	void InputCopySize( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszSource == NULL_STRING || m_target == NULL_STRING )
			return;
		CBaseEntity *pSrc = gEntList.FindEntityByName( NULL, m_iszSource );
		CBaseEntity *pDst = gEntList.FindEntityByName( NULL, m_target );
		if ( pSrc && pDst )
		{
			UTIL_SetSize( pDst, pSrc->CollisionProp()->OBBMins(), pSrc->CollisionProp()->OBBMaxs() );
		}
	}
};
LINK_ENTITY_TO_CLASS( point_copy_size, CPointCopySize );
BEGIN_DATADESC( CPointCopySize )
	DEFINE_KEYFIELD( m_iszSource, FIELD_STRING, "source" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "CopySize", InputCopySize ),
END_DATADESC()

//=============================================================================
// 2. point_entity_replace
//=============================================================================
class CPointEntityReplace : public CPointEntity
{
	DECLARE_CLASS( CPointEntityReplace, CPointEntity );
	DECLARE_DATADESC();
public:
	string_t       m_iszReplacementClass;
	COutputEHANDLE m_OutNewEntity;

	void InputReplace( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszReplacementClass == NULL_STRING )
			return;
		CBaseEntity *pOld = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, in.pActivator, in.pCaller )
			: in.pActivator;
		if ( !pOld )
			return;

		CBaseEntity *pNew = CreateEntityByName( STRING( m_iszReplacementClass ) );
		if ( !pNew )
			return;
		pNew->SetAbsOrigin( pOld->GetAbsOrigin() );
		pNew->SetAbsAngles( pOld->GetAbsAngles() );
		pNew->SetName( pOld->GetEntityName() );
		DispatchSpawn( pNew );
		pNew->Activate();
		UTIL_Remove( pOld );
		m_OutNewEntity.Set( pNew, in.pActivator, this );
	}
};
LINK_ENTITY_TO_CLASS( point_entity_replace, CPointEntityReplace );
BEGIN_DATADESC( CPointEntityReplace )
	DEFINE_KEYFIELD( m_iszReplacementClass, FIELD_STRING, "ReplacementClass" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Replace", InputReplace ),
	DEFINE_OUTPUT( m_OutNewEntity, "OutNewEntity" ),
END_DATADESC()

//=============================================================================
// 3. point_radiation_source
//=============================================================================
class CPointRadiationSource : public CPointEntity
{
	DECLARE_CLASS( CPointRadiationSource, CPointEntity );
	DECLARE_DATADESC();
public:
	CPointRadiationSource() : m_flRadius( 256.0f ), m_flDamage( 5.0f ), m_flInterval( 0.5f ), m_bDisabled( false ) {}

	virtual void Spawn() OVERRIDE
	{
		BaseClass::Spawn();
		if ( !m_bDisabled )
		{
			SetThink( &CPointRadiationSource::RadThink );
			SetNextThink( gpGlobals->curtime + MAX( m_flInterval, 0.1f ) );
		}
	}

	void RadThink()
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_bDisabled )
		{
			SetThink( NULL );
			return;
		}
		if ( m_flRadius > 0.0f && m_flDamage > 0.0f )
		{
			CBaseEntity *pEnt = NULL;
			while ( ( pEnt = gEntList.FindEntityInSphere( pEnt, GetAbsOrigin(), m_flRadius ) ) != NULL )
			{
				if ( pEnt->m_takedamage == DAMAGE_NO )
					continue;
				const float flDist = ( pEnt->WorldSpaceCenter() - GetAbsOrigin() ).Length();
				const float flScale = clamp( 1.0f - ( flDist / m_flRadius ), 0.1f, 1.0f );
				CTakeDamageInfo info( this, this, m_flDamage * flScale, DMG_RADIATION );
				pEnt->TakeDamage( info );
			}
		}
		SetNextThink( gpGlobals->curtime + MAX( m_flInterval, 0.1f ) );
	}

	void InputEnable( inputdata_t &in )  { m_bDisabled = false; SetThink( &CPointRadiationSource::RadThink ); SetNextThink( gpGlobals->curtime + 0.1f ); }
	void InputDisable( inputdata_t &in ) { m_bDisabled = true; SetThink( NULL ); }

	float m_flRadius;
	float m_flDamage;
	float m_flInterval;
	bool  m_bDisabled;
};
LINK_ENTITY_TO_CLASS( point_radiation_source, CPointRadiationSource );
BEGIN_DATADESC( CPointRadiationSource )
	DEFINE_KEYFIELD( m_flRadius,   FIELD_FLOAT,   "radius" ),
	DEFINE_KEYFIELD( m_flDamage,   FIELD_FLOAT,   "damage" ),
	DEFINE_KEYFIELD( m_flInterval, FIELD_FLOAT,   "interval" ),
	DEFINE_KEYFIELD( m_bDisabled,  FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_THINKFUNC( RadThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable",  InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
END_DATADESC()

//=============================================================================
// 4. point_ragdollboogie
//=============================================================================
class CPointRagdollBoogie : public CPointEntity
{
	DECLARE_CLASS( CPointRagdollBoogie, CPointEntity );
	DECLARE_DATADESC();
public:
	CPointRagdollBoogie() : m_flMagnitude( 100.0f ), m_flDuration( 3.0f ) {}
	void InputStart( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBaseEntity *pTarget = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, in.pActivator, in.pCaller )
			: in.pActivator;
		if ( pTarget )
		{
			CRagdollBoogie::Create( pTarget, m_flMagnitude, gpGlobals->curtime, m_flDuration, 0 );
		}
	}
	float m_flMagnitude;
	float m_flDuration;
};
LINK_ENTITY_TO_CLASS( point_ragdollboogie, CPointRagdollBoogie );
BEGIN_DATADESC( CPointRagdollBoogie )
	DEFINE_KEYFIELD( m_flMagnitude, FIELD_FLOAT, "magnitude" ),
	DEFINE_KEYFIELD( m_flDuration,  FIELD_FLOAT, "duration" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Start", InputStart ),
END_DATADESC()

//=============================================================================
// 5. point_damageinfo
//=============================================================================
class CPointDamageInfo : public CPointEntity
{
	DECLARE_CLASS( CPointDamageInfo, CPointEntity );
	DECLARE_DATADESC();
public:
	CPointDamageInfo() : m_flDamage( 10.0f ), m_nDamageType( DMG_GENERIC ) {}
	void InputInflict( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBaseEntity *pTarget = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, in.pActivator, in.pCaller )
			: in.pActivator;
		if ( !pTarget )
			return;
		CBaseEntity *pAttacker = ( m_iszAttacker != NULL_STRING ) ? gEntList.FindEntityByName( NULL, m_iszAttacker ) : this;
		CTakeDamageInfo info( this, pAttacker ? pAttacker : this, m_flDamage, m_nDamageType );
		pTarget->TakeDamage( info );
	}
	float    m_flDamage;
	int32    m_nDamageType;
	string_t m_iszAttacker;
};
LINK_ENTITY_TO_CLASS( point_damageinfo, CPointDamageInfo );
BEGIN_DATADESC( CPointDamageInfo )
	DEFINE_KEYFIELD( m_flDamage,    FIELD_FLOAT,   "damage" ),
	DEFINE_KEYFIELD( m_nDamageType, FIELD_INTEGER, "damagetype" ),
	DEFINE_KEYFIELD( m_iszAttacker, FIELD_STRING,  "attacker" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Inflict", InputInflict ),
END_DATADESC()

//=============================================================================
// 6. point_projectile
//=============================================================================
class CPointProjectile : public CPointEntity
{
	DECLARE_CLASS( CPointProjectile, CPointEntity );
	DECLARE_DATADESC();
public:
	CPointProjectile() : m_flSpeed( 1000.0f ), m_iszProjectileClass( NULL_STRING ) {}
	void InputLaunch( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszProjectileClass == NULL_STRING )
			return;
		CBaseEntity *pProj = CreateEntityByName( STRING( m_iszProjectileClass ) );
		if ( !pProj )
			return;
		Vector vFwd;
		AngleVectors( GetAbsAngles(), &vFwd );
		pProj->SetAbsOrigin( GetAbsOrigin() );
		pProj->SetAbsAngles( GetAbsAngles() );
		pProj->SetOwnerEntity( in.pActivator ? in.pActivator : this );
		DispatchSpawn( pProj );
		pProj->SetAbsVelocity( vFwd * m_flSpeed );
		m_OutProjectile.Set( pProj, in.pActivator, this );
	}
	string_t       m_iszProjectileClass;
	float          m_flSpeed;
	COutputEHANDLE m_OutProjectile;
};
LINK_ENTITY_TO_CLASS( point_projectile, CPointProjectile );
BEGIN_DATADESC( CPointProjectile )
	DEFINE_KEYFIELD( m_iszProjectileClass, FIELD_STRING, "ProjectileClass" ),
	DEFINE_KEYFIELD( m_flSpeed,            FIELD_FLOAT,  "Speed" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Launch", InputLaunch ),
	DEFINE_OUTPUT( m_OutProjectile, "OutProjectile" ),
END_DATADESC()

//=============================================================================
// 7. point_event
//=============================================================================
class CPointEvent : public CLogicalEntity
{
	DECLARE_CLASS( CPointEvent, CLogicalEntity );
	DECLARE_DATADESC();
public:
	string_t m_iszEventName;
	void InputFireEvent( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !gameeventmanager || m_iszEventName == NULL_STRING )
			return;
		IGameEvent *pEvent = gameeventmanager->CreateEvent( STRING( m_iszEventName ) );
		if ( pEvent )
		{
			gameeventmanager->FireEvent( pEvent );
		}
	}
};
LINK_ENTITY_TO_CLASS( point_event, CPointEvent );
BEGIN_DATADESC( CPointEvent )
	DEFINE_KEYFIELD( m_iszEventName, FIELD_STRING, "EventName" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "FireEvent", InputFireEvent ),
END_DATADESC()

//=============================================================================
// 8. point_advanced_finder
//=============================================================================
class CPointAdvancedFinder : public CPointEntity
{
	DECLARE_CLASS( CPointAdvancedFinder, CPointEntity );
	DECLARE_DATADESC();
public:
	CPointAdvancedFinder() : m_flRadius( 512.0f ), m_bRequireLOS( false ) {}
	string_t       m_iszClassFilter;
	float          m_flRadius;
	bool           m_bRequireLOS;
	COutputEHANDLE m_OutEntity;
	COutputEvent   m_OnNotFound;

	void InputFind( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBaseEntity *pBest = NULL;
		float flBestDistSqr = ( m_flRadius > 0.0f ) ? ( m_flRadius * m_flRadius ) : FLT_MAX;
		for ( CBaseEntity *pEnt = gEntList.FirstEnt(); pEnt != NULL; pEnt = gEntList.NextEnt( pEnt ) )
		{
			if ( pEnt == this )
				continue;
			if ( m_iszClassFilter != NULL_STRING && !FClassnameIs( pEnt, STRING( m_iszClassFilter ) ) )
				continue;
			const float flDistSqr = ( pEnt->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr();
			if ( flDistSqr >= flBestDistSqr )
				continue;
			if ( m_bRequireLOS && !FVisible( pEnt ) )
				continue;
			flBestDistSqr = flDistSqr;
			pBest = pEnt;
		}
		if ( pBest )
			m_OutEntity.Set( pBest, in.pActivator, this );
		else
			m_OnNotFound.FireOutput( in.pActivator, this );
	}
};
LINK_ENTITY_TO_CLASS( point_advanced_finder, CPointAdvancedFinder );
BEGIN_DATADESC( CPointAdvancedFinder )
	DEFINE_KEYFIELD( m_iszClassFilter, FIELD_STRING,  "ClassFilter" ),
	DEFINE_KEYFIELD( m_flRadius,       FIELD_FLOAT,   "radius" ),
	DEFINE_KEYFIELD( m_bRequireLOS,    FIELD_BOOLEAN, "RequireLOS" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "FindEntity", InputFind ),
	DEFINE_OUTPUT( m_OutEntity,  "OutFoundEntity" ),
	DEFINE_OUTPUT( m_OnNotFound, "OnNotFound" ),
END_DATADESC()

//=============================================================================
// 9. env_closecaption
//=============================================================================
class CEnvCloseCaption : public CLogicalEntity
{
	DECLARE_CLASS( CEnvCloseCaption, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CEnvCloseCaption() : m_flDuration( 3.0f ), m_bFromPlayer( false ) {}
	string_t m_iszToken;
	float    m_flDuration;
	bool     m_bFromPlayer;

	void InputEmit( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszToken == NULL_STRING )
			return;
		if ( usermessages && usermessages->LookupUserMessage( "CloseCaption" ) >= 0 )
		{
			CReliableBroadcastRecipientFilter filter;
			UserMessageBegin( filter, "CloseCaption" );
			WRITE_STRING( STRING( m_iszToken ) );
			WRITE_SHORT( clamp( static_cast<int>( m_flDuration * 10.0f ), 1, 32767 ) );
			WRITE_BYTE( m_bFromPlayer ? 1 : 0 );
			MessageEnd();
		}
	}
};
LINK_ENTITY_TO_CLASS( env_closecaption, CEnvCloseCaption );
BEGIN_DATADESC( CEnvCloseCaption )
	DEFINE_KEYFIELD( m_iszToken,    FIELD_STRING,  "TokenName" ),
	DEFINE_KEYFIELD( m_flDuration,  FIELD_FLOAT,   "Duration" ),
	DEFINE_KEYFIELD( m_bFromPlayer, FIELD_BOOLEAN, "FromPlayer" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Emit", InputEmit ),
END_DATADESC()

//=============================================================================
// 10. trigger_fall & 11. trigger_world
//=============================================================================
class CTriggerFall : public CBaseTrigger
{
	DECLARE_CLASS( CTriggerFall, CBaseTrigger );
	DECLARE_DATADESC();
public:
	virtual void Spawn() OVERRIDE { InitTrigger(); }
	virtual void StartTouch( CBaseEntity *pOther ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !PassesTriggerFilters( pOther ) )
			return;
		m_OnFall.FireOutput( pOther, this );
	}
	COutputEvent m_OnFall;
};
LINK_ENTITY_TO_CLASS( trigger_fall, CTriggerFall );
BEGIN_DATADESC( CTriggerFall )
	DEFINE_OUTPUT( m_OnFall, "OnFall" ),
END_DATADESC()

class CTriggerWorld : public CBaseTrigger
{
	DECLARE_CLASS( CTriggerWorld, CBaseTrigger );
	DECLARE_DATADESC();
public:
	virtual void Spawn() OVERRIDE { InitTrigger(); }
	virtual void StartTouch( CBaseEntity *pOther ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !PassesTriggerFilters( pOther ) )
			return;
		m_OnStartTouch.FireOutput( pOther, this );
	}
};
LINK_ENTITY_TO_CLASS( trigger_world, CTriggerWorld );
BEGIN_DATADESC( CTriggerWorld )
END_DATADESC()

//=============================================================================
// 12. game_timer
//=============================================================================
class CGameTimer : public CLogicalEntity
{
	DECLARE_CLASS( CGameTimer, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CGameTimer() : m_flDuration( 10.0f ), m_flRemaining( 10.0f ), m_bRunning( false ) {}

	void TimerThink()
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !m_bRunning )
		{
			SetThink( NULL );
			return;
		}
		m_flRemaining = MAX( m_flRemaining - 0.1f, 0.0f );
		m_OutRemaining.Set( m_flRemaining, this, this );
		if ( m_flRemaining <= 0.0f )
		{
			m_bRunning = false;
			SetThink( NULL );
			m_OnFinished.FireOutput( this, this );
			return;
		}
		SetNextThink( gpGlobals->curtime + 0.1f );
	}

	void InputStart( inputdata_t &in )  { m_flRemaining = m_flDuration; m_bRunning = true; SetThink( &CGameTimer::TimerThink ); SetNextThink( gpGlobals->curtime + 0.1f ); }
	void InputPause( inputdata_t &in )  { m_bRunning = false; SetThink( NULL ); }
	void InputResume( inputdata_t &in ) { if ( m_flRemaining > 0.0f ) { m_bRunning = true; SetThink( &CGameTimer::TimerThink ); SetNextThink( gpGlobals->curtime + 0.1f ); } }
	void InputReset( inputdata_t &in )  { m_flRemaining = m_flDuration; }
	void InputAddTime( inputdata_t &in ){ m_flRemaining = MAX( m_flRemaining + in.value.Float(), 0.0f ); }

	float        m_flDuration;
	float        m_flRemaining;
	bool         m_bRunning;
	COutputFloat m_OutRemaining;
	COutputEvent m_OnFinished;
};
LINK_ENTITY_TO_CLASS( game_timer, CGameTimer );
BEGIN_DATADESC( CGameTimer )
	DEFINE_KEYFIELD( m_flDuration, FIELD_FLOAT, "Duration" ),
	DEFINE_FIELD( m_flRemaining, FIELD_FLOAT ),
	DEFINE_FIELD( m_bRunning,    FIELD_BOOLEAN ),
	DEFINE_THINKFUNC( TimerThink ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "Start",   InputStart ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "Pause",   InputPause ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "Resume",  InputResume ),
	DEFINE_INPUTFUNC( FIELD_VOID,  "Reset",   InputReset ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "AddTime", InputAddTime ),
	DEFINE_OUTPUT( m_OutRemaining, "OutTimeRemaining" ),
	DEFINE_OUTPUT( m_OnFinished,   "OnFinished" ),
END_DATADESC()

//=============================================================================
// 13. mapbase_game_logger & 14. scripted_sound
//=============================================================================
class CMapbaseGameLogger : public CLogicalEntity
{
	DECLARE_CLASS( CMapbaseGameLogger, CLogicalEntity );
	DECLARE_DATADESC();
public:
	void InputLog( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		Msg( "[HL2:CE GameLog] %s\n", in.value.String() );
	}
};
LINK_ENTITY_TO_CLASS( mapbase_game_logger, CMapbaseGameLogger );
BEGIN_DATADESC( CMapbaseGameLogger )
	DEFINE_INPUTFUNC( FIELD_STRING, "Log", InputLog ),
END_DATADESC()

class CScriptedSound : public CPointEntity
{
	DECLARE_CLASS( CScriptedSound, CPointEntity );
	DECLARE_DATADESC();
public:
	string_t     m_iszSoundName;
	COutputEvent m_OnSoundFinished;

	void SoundFinishedThink() { m_OnSoundFinished.FireOutput( this, this ); SetThink( NULL ); }
	void InputPlay( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszSoundName == NULL_STRING )
			return;
		float flDur = 0.0f;
		EmitSound( STRING( m_iszSoundName ), 0.0f, &flDur );
		if ( flDur > 0.0f )
		{
			SetThink( &CScriptedSound::SoundFinishedThink );
			SetNextThink( gpGlobals->curtime + flDur );
		}
	}
	void InputStop( inputdata_t &in )
	{
		if ( m_iszSoundName != NULL_STRING )
			StopSound( STRING( m_iszSoundName ) );
		SetThink( NULL );
	}
};
LINK_ENTITY_TO_CLASS( scripted_sound, CScriptedSound );
BEGIN_DATADESC( CScriptedSound )
	DEFINE_KEYFIELD( m_iszSoundName, FIELD_SOUNDNAME, "soundname" ),
	DEFINE_THINKFUNC( SoundFinishedThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Play", InputPlay ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Stop", InputStop ),
	DEFINE_OUTPUT( m_OnSoundFinished, "OnSoundFinished" ),
END_DATADESC()

//=============================================================================
// 15. ai_monitor & 16. ai_relationship_classify
//=============================================================================
class CAI_Monitor : public CLogicalEntity
{
	DECLARE_CLASS( CAI_Monitor, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CAI_Monitor() : m_nLastState( -1 ), m_bDisabled( false ) {}
	virtual void Activate() OVERRIDE
	{
		BaseClass::Activate();
		if ( !m_bDisabled )
		{
			SetThink( &CAI_Monitor::MonitorThink );
			SetNextThink( gpGlobals->curtime + 0.25f );
		}
	}
	void MonitorThink()
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_bDisabled )
		{
			SetThink( NULL );
			return;
		}
		CBaseEntity *pTarget = ( m_target != NULL_STRING ) ? gEntList.FindEntityByName( NULL, m_target ) : NULL;
		CAI_BaseNPC *pNPC = pTarget ? pTarget->MyNPCPointer() : NULL;
		if ( pNPC )
		{
			const int32 nState = static_cast<int32>( pNPC->GetState() );
			if ( nState != m_nLastState )
			{
				m_nLastState = nState;
				m_OutState.Set( nState, pNPC, this );
			}
		}
		SetNextThink( gpGlobals->curtime + 0.25f );
	}
	void InputEnable( inputdata_t &in )  { m_bDisabled = false; SetThink( &CAI_Monitor::MonitorThink ); SetNextThink( gpGlobals->curtime + 0.1f ); }
	void InputDisable( inputdata_t &in ) { m_bDisabled = true; SetThink( NULL ); }
	int32      m_nLastState;
	bool       m_bDisabled;
	COutputInt m_OutState;
};
LINK_ENTITY_TO_CLASS( ai_monitor, CAI_Monitor );
BEGIN_DATADESC( CAI_Monitor )
	DEFINE_FIELD( m_nLastState, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_THINKFUNC( MonitorThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable",  InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_OUTPUT( m_OutState, "OutState" ),
END_DATADESC()

class CAI_ClassRelationship : public CLogicalEntity
{
	DECLARE_CLASS( CAI_ClassRelationship, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CAI_ClassRelationship() : m_nSubjectClass( CLASS_NONE ), m_nTargetClass( CLASS_NONE ), m_nDisposition( D_NU ), m_nPriority( 0 ) {}
	void InputApply( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBaseCombatCharacter::SetDefaultRelationship(
			static_cast<Class_T>( m_nSubjectClass ),
			static_cast<Class_T>( m_nTargetClass ),
			static_cast<Disposition_t>( m_nDisposition ),
			m_nPriority );
	}
	int32 m_nSubjectClass;
	int32 m_nTargetClass;
	int32 m_nDisposition;
	int32 m_nPriority;
};
LINK_ENTITY_TO_CLASS( ai_relationship_classify, CAI_ClassRelationship );
BEGIN_DATADESC( CAI_ClassRelationship )
	DEFINE_KEYFIELD( m_nSubjectClass, FIELD_INTEGER, "subject" ),
	DEFINE_KEYFIELD( m_nTargetClass,  FIELD_INTEGER, "target" ),
	DEFINE_KEYFIELD( m_nDisposition,  FIELD_INTEGER, "disposition" ),
	DEFINE_KEYFIELD( m_nPriority,     FIELD_INTEGER, "rank" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ApplyRelationship", InputApply ),
END_DATADESC()

//=============================================================================
// 17. prop_flare, 18. item_battery_custom, 19. item_healthkit_custom
//=============================================================================
class CPropFlare : public CPointEntity
{
	DECLARE_CLASS( CPropFlare, CPointEntity );
	DECLARE_DATADESC();
public:
	CPropFlare() : m_flBurnTime( 30.0f ) {}
	void InputIgnite( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		m_OnIgnite.FireOutput( in.pActivator, this );
	}
	float        m_flBurnTime;
	COutputEvent m_OnIgnite;
};
LINK_ENTITY_TO_CLASS( prop_flare, CPropFlare );
BEGIN_DATADESC( CPropFlare )
	DEFINE_KEYFIELD( m_flBurnTime, FIELD_FLOAT, "BurnTime" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Ignite", InputIgnite ),
	DEFINE_OUTPUT( m_OnIgnite, "OnIgnite" ),
END_DATADESC()

class CItemBatteryCustom : public CItem
{
	DECLARE_CLASS( CItemBatteryCustom, CItem );
	DECLARE_DATADESC();
public:
	CItemBatteryCustom() : m_nChargeAmount( 15 ) {}
	virtual void Spawn() OVERRIDE
	{
		Precache();
		SetModel( GetModelName() != NULL_STRING ? STRING( GetModelName() ) : "models/items/battery.mdl" );
		BaseClass::Spawn();
	}
	virtual void Precache() OVERRIDE
	{
		PrecacheModel( GetModelName() != NULL_STRING ? STRING( GetModelName() ) : "models/items/battery.mdl" );
	}
	virtual bool MyTouch( CBasePlayer *pPlayer ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pPlayer )
			return false;
		if ( pPlayer->ArmorValue() >= 100 )
			return false;
		pPlayer->IncrementArmorValue( m_nChargeAmount, 100 );
		return true;
	}
	int32 m_nChargeAmount;
};
LINK_ENTITY_TO_CLASS( item_battery_custom, CItemBatteryCustom );
BEGIN_DATADESC( CItemBatteryCustom )
	DEFINE_KEYFIELD( m_nChargeAmount, FIELD_INTEGER, "ChargeAmount" ),
END_DATADESC()

class CHealthKitCustom : public CItem
{
	DECLARE_CLASS( CHealthKitCustom, CItem );
	DECLARE_DATADESC();
public:
	CHealthKitCustom() : m_nHealAmount( 25 ) {}
	virtual void Spawn() OVERRIDE
	{
		Precache();
		SetModel( GetModelName() != NULL_STRING ? STRING( GetModelName() ) : "models/items/healthkit.mdl" );
		BaseClass::Spawn();
	}
	virtual void Precache() OVERRIDE
	{
		PrecacheModel( GetModelName() != NULL_STRING ? STRING( GetModelName() ) : "models/items/healthkit.mdl" );
	}
	virtual bool MyTouch( CBasePlayer *pPlayer ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pPlayer )
			return false;
		return ( pPlayer->TakeHealth( static_cast<float>( m_nHealAmount ), DMG_GENERIC ) > 0 );
	}
	int32 m_nHealAmount;
};
LINK_ENTITY_TO_CLASS( item_healthkit_custom, CHealthKitCustom );
BEGIN_DATADESC( CHealthKitCustom )
	DEFINE_KEYFIELD( m_nHealAmount, FIELD_INTEGER, "HealAmount" ),
END_DATADESC()
