//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Remaining standalone Mapbase Logic & Math entities (x64-safe).
//          Gated at runtime by ce_config.h: ce_mapbase_extras_enabled (bool).
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"
#include "entityoutput.h"
#include "entitylist.h"
#include "baseanimating.h"
#include "basecombatweapon.h"
#include "player.h"
#include "datamap.h"
#include "ai_criteria.h"
#include "convar.h"
#include "filesystem.h"
#include "KeyValues.h"
#include "tier1/strtools.h"
#include <math.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// 1. logic_skill
//=============================================================================
class CLogicSkill : public CLogicalEntity
{
	DECLARE_CLASS( CLogicSkill, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputTest( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		const int nSkill = g_pGameRules ? g_pGameRules->GetSkillLevel() : 2;
		m_OutSkill.Set( nSkill, inputdata.pActivator, this );
		if ( nSkill <= 1 )
			m_OnEasy.FireOutput( inputdata.pActivator, this );
		else if ( nSkill == 2 )
			m_OnNormal.FireOutput( inputdata.pActivator, this );
		else
			m_OnHard.FireOutput( inputdata.pActivator, this );
	}

	COutputEvent m_OnEasy;
	COutputEvent m_OnNormal;
	COutputEvent m_OnHard;
	COutputInt   m_OutSkill;
};

LINK_ENTITY_TO_CLASS( logic_skill, CLogicSkill );
BEGIN_DATADESC( CLogicSkill )
	DEFINE_INPUTFUNC( FIELD_VOID, "Test", InputTest ),
	DEFINE_OUTPUT( m_OnEasy,   "OnEasy" ),
	DEFINE_OUTPUT( m_OnNormal, "OnNormal" ),
	DEFINE_OUTPUT( m_OnHard,   "OnHard" ),
	DEFINE_OUTPUT( m_OutSkill, "OutSkill" ),
END_DATADESC()

//=============================================================================
// 2. logic_substring
//=============================================================================
class CLogicSubstring : public CLogicalEntity
{
	DECLARE_CLASS( CLogicSubstring, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CLogicSubstring() : m_nStartIndex( 0 ), m_nLength( -1 ), m_iszSource( NULL_STRING ) {}

	void InputGetSubstring( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		const char *pszSrc = ( m_iszSource != NULL_STRING ) ? STRING( m_iszSource ) : "";
		const intp nTotal = static_cast<intp>( V_strlen( pszSrc ) );
		const intp nStart = clamp( static_cast<intp>( m_nStartIndex ), static_cast<intp>( 0 ), nTotal );
		intp nCount = ( m_nLength < 0 ) ? ( nTotal - nStart ) : MIN( static_cast<intp>( m_nLength ), nTotal - nStart );
		char szOut[512];
		nCount = MIN( nCount, static_cast<intp>( sizeof( szOut ) - 1 ) );
		if ( nCount > 0 )
			V_memcpy( szOut, pszSrc + nStart, static_cast<size_t>( nCount ) );
		szOut[nCount] = '\0';
		m_OutValue.Set( AllocPooledString( szOut ), inputdata.pActivator, this );
	}

	string_t      m_iszSource;
	int32         m_nStartIndex;
	int32         m_nLength;
	COutputString m_OutValue;
};

LINK_ENTITY_TO_CLASS( logic_substring, CLogicSubstring );
BEGIN_DATADESC( CLogicSubstring )
	DEFINE_KEYFIELD( m_iszSource,   FIELD_STRING,  "SourceString" ),
	DEFINE_KEYFIELD( m_nStartIndex, FIELD_INTEGER, "StartIndex" ),
	DEFINE_KEYFIELD( m_nLength,     FIELD_INTEGER, "Length" ),
	DEFINE_INPUT( m_iszSource,      FIELD_STRING,  "SetSourceString" ),
	DEFINE_INPUT( m_nStartIndex,    FIELD_INTEGER, "SetStartIndex" ),
	DEFINE_INPUT( m_nLength,        FIELD_INTEGER, "SetLength" ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "GetSubstring", InputGetSubstring ),
	DEFINE_OUTPUT( m_OutValue,      "OutValue" ),
END_DATADESC()

//=============================================================================
// 3. logic_register_activator
//=============================================================================
class CLogicRegisterActivator : public CLogicalEntity
{
	DECLARE_CLASS( CLogicRegisterActivator, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputRegister( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		m_hActivator = inputdata.pActivator;
		m_OnRegistered.FireOutput( m_hActivator.Get(), this );
	}

	void InputFireRegisteredAsActivator( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		m_OnFired.FireOutput( m_hActivator.Get(), this );
		m_OutActivator.Set( m_hActivator.Get(), m_hActivator.Get(), this );
	}

	void InputClear( inputdata_t &inputdata ) { m_hActivator = NULL; }

	EHANDLE        m_hActivator;
	COutputEvent   m_OnRegistered;
	COutputEvent   m_OnFired;
	COutputEHANDLE m_OutActivator;
};

LINK_ENTITY_TO_CLASS( logic_register_activator, CLogicRegisterActivator );
BEGIN_DATADESC( CLogicRegisterActivator )
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Register",                  InputRegister ),
	DEFINE_INPUTFUNC( FIELD_VOID, "FireRegisteredAsActivator", InputFireRegisteredAsActivator ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Clear",                     InputClear ),
	DEFINE_OUTPUT( m_OnRegistered, "OnRegistered" ),
	DEFINE_OUTPUT( m_OnFired,      "OnFired" ),
	DEFINE_OUTPUT( m_OutActivator, "OutActivator" ),
END_DATADESC()

//=============================================================================
// 4. logic_random_outputs
//=============================================================================
#define CE_MAX_RANDOM_OUTPUTS 16

class CLogicRandomOutputs : public CLogicalEntity
{
	DECLARE_CLASS( CLogicRandomOutputs, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CLogicRandomOutputs() : m_nMinOutputs( 1 ), m_nMaxOutputs( 1 ) {}

	void InputTrigger( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CUtlVector<int> vecActive;
		for ( int i = 0; i < CE_MAX_RANDOM_OUTPUTS; ++i )
		{
			if ( m_OnTrigger[i].NumberOfElements() > 0 )
				vecActive.AddToTail( i );
		}
		if ( vecActive.Count() == 0 )
			return;
		const int nLo = clamp( m_nMinOutputs, 1, vecActive.Count() );
		const int nHi = clamp( m_nMaxOutputs, nLo, vecActive.Count() );
		const int nPick = RandomInt( nLo, nHi );
		for ( int k = 0; k < nPick && vecActive.Count() > 0; ++k )
		{
			const int nIdx = RandomInt( 0, vecActive.Count() - 1 );
			const int nOut = vecActive[nIdx];
			vecActive.FastRemove( nIdx );
			m_OnTrigger[nOut].FireOutput( inputdata.pActivator, this );
		}
	}

	int32        m_nMinOutputs;
	int32        m_nMaxOutputs;
	COutputEvent m_OnTrigger[CE_MAX_RANDOM_OUTPUTS];
};

LINK_ENTITY_TO_CLASS( logic_random_outputs, CLogicRandomOutputs );
BEGIN_DATADESC( CLogicRandomOutputs )
	DEFINE_KEYFIELD( m_nMinOutputs, FIELD_INTEGER, "MinOutputs" ),
	DEFINE_KEYFIELD( m_nMaxOutputs, FIELD_INTEGER, "MaxOutputs" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Trigger", InputTrigger ),
	DEFINE_OUTPUT( m_OnTrigger[0],  "OnTrigger1" ),
	DEFINE_OUTPUT( m_OnTrigger[1],  "OnTrigger2" ),
	DEFINE_OUTPUT( m_OnTrigger[2],  "OnTrigger3" ),
	DEFINE_OUTPUT( m_OnTrigger[3],  "OnTrigger4" ),
	DEFINE_OUTPUT( m_OnTrigger[4],  "OnTrigger5" ),
	DEFINE_OUTPUT( m_OnTrigger[5],  "OnTrigger6" ),
	DEFINE_OUTPUT( m_OnTrigger[6],  "OnTrigger7" ),
	DEFINE_OUTPUT( m_OnTrigger[7],  "OnTrigger8" ),
	DEFINE_OUTPUT( m_OnTrigger[8],  "OnTrigger9" ),
	DEFINE_OUTPUT( m_OnTrigger[9],  "OnTrigger10" ),
	DEFINE_OUTPUT( m_OnTrigger[10], "OnTrigger11" ),
	DEFINE_OUTPUT( m_OnTrigger[11], "OnTrigger12" ),
	DEFINE_OUTPUT( m_OnTrigger[12], "OnTrigger13" ),
	DEFINE_OUTPUT( m_OnTrigger[13], "OnTrigger14" ),
	DEFINE_OUTPUT( m_OnTrigger[14], "OnTrigger15" ),
	DEFINE_OUTPUT( m_OnTrigger[15], "OnTrigger16" ),
END_DATADESC()

//=============================================================================
// 5. logic_sequence
//=============================================================================
class CLogicSequence : public CLogicalEntity
{
	DECLARE_CLASS( CLogicSequence, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CLogicSequence() : m_nCurrentStep( 0 ), m_nMaxSteps( 16 ), m_bLoop( false ) {}

	void InputStep( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		const int nLimit = clamp( m_nMaxSteps, 1, CE_MAX_RANDOM_OUTPUTS );
		if ( m_nCurrentStep >= nLimit )
		{
			if ( m_bLoop )
				m_nCurrentStep = 0;
			else
				return;
		}
		m_OnStep[m_nCurrentStep].FireOutput( inputdata.pActivator, this );
		++m_nCurrentStep;
		m_OutStep.Set( m_nCurrentStep, inputdata.pActivator, this );
		if ( m_nCurrentStep >= nLimit )
			m_OnFinished.FireOutput( inputdata.pActivator, this );
	}

	void InputReset( inputdata_t &inputdata ) { m_nCurrentStep = 0; }

	int32        m_nCurrentStep;
	int32        m_nMaxSteps;
	bool         m_bLoop;
	COutputInt   m_OutStep;
	COutputEvent m_OnFinished;
	COutputEvent m_OnStep[CE_MAX_RANDOM_OUTPUTS];
};

LINK_ENTITY_TO_CLASS( logic_sequence, CLogicSequence );
BEGIN_DATADESC( CLogicSequence )
	DEFINE_FIELD( m_nCurrentStep, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_nMaxSteps, FIELD_INTEGER, "MaxSteps" ),
	DEFINE_KEYFIELD( m_bLoop,     FIELD_BOOLEAN, "Loop" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Step",  InputStep ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Reset", InputReset ),
	DEFINE_OUTPUT( m_OutStep,    "OutStep" ),
	DEFINE_OUTPUT( m_OnFinished, "OnFinished" ),
	DEFINE_OUTPUT( m_OnStep[0],  "OnStep1" ),
	DEFINE_OUTPUT( m_OnStep[1],  "OnStep2" ),
	DEFINE_OUTPUT( m_OnStep[2],  "OnStep3" ),
	DEFINE_OUTPUT( m_OnStep[3],  "OnStep4" ),
	DEFINE_OUTPUT( m_OnStep[4],  "OnStep5" ),
	DEFINE_OUTPUT( m_OnStep[5],  "OnStep6" ),
	DEFINE_OUTPUT( m_OnStep[6],  "OnStep7" ),
	DEFINE_OUTPUT( m_OnStep[7],  "OnStep8" ),
	DEFINE_OUTPUT( m_OnStep[8],  "OnStep9" ),
	DEFINE_OUTPUT( m_OnStep[9],  "OnStep10" ),
	DEFINE_OUTPUT( m_OnStep[10], "OnStep11" ),
	DEFINE_OUTPUT( m_OnStep[11], "OnStep12" ),
	DEFINE_OUTPUT( m_OnStep[12], "OnStep13" ),
	DEFINE_OUTPUT( m_OnStep[13], "OnStep14" ),
	DEFINE_OUTPUT( m_OnStep[14], "OnStep15" ),
	DEFINE_OUTPUT( m_OnStep[15], "OnStep16" ),
END_DATADESC()

//=============================================================================
// 6. logic_relay_queue
//=============================================================================
class CLogicRelayQueue : public CLogicalEntity
{
	DECLARE_CLASS( CLogicRelayQueue, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CLogicRelayQueue() : m_nQueuedCount( 0 ), m_flDispatchDelay( 0.5f ), m_bDisabled( false ) {}

	void QueueThink()
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_bDisabled || m_nQueuedCount <= 0 )
		{
			SetThink( NULL );
			return;
		}
		--m_nQueuedCount;
		m_OnTrigger.FireOutput( m_hLastActivator.Get(), this );
		if ( m_nQueuedCount > 0 )
		{
			SetNextThink( gpGlobals->curtime + MAX( m_flDispatchDelay, 0.05f ) );
		}
		else
		{
			SetThink( NULL );
			m_OnQueueEmpty.FireOutput( m_hLastActivator.Get(), this );
		}
	}

	void InputEnqueue( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_bDisabled )
			return;
		m_hLastActivator = inputdata.pActivator;
		++m_nQueuedCount;
		if ( GetNextThink() <= 0.0f )
		{
			SetThink( &CLogicRelayQueue::QueueThink );
			SetNextThink( gpGlobals->curtime + 0.01f );
		}
	}

	void InputClear( inputdata_t &inputdata )   { m_nQueuedCount = 0; SetThink( NULL ); }
	void InputEnable( inputdata_t &inputdata )  { m_bDisabled = false; }
	void InputDisable( inputdata_t &inputdata ) { m_bDisabled = true; }

	int32        m_nQueuedCount;
	float        m_flDispatchDelay;
	bool         m_bDisabled;
	EHANDLE      m_hLastActivator;
	COutputEvent m_OnTrigger;
	COutputEvent m_OnQueueEmpty;
};

LINK_ENTITY_TO_CLASS( logic_relay_queue, CLogicRelayQueue );
BEGIN_DATADESC( CLogicRelayQueue )
	DEFINE_FIELD( m_nQueuedCount,      FIELD_INTEGER ),
	DEFINE_FIELD( m_hLastActivator,    FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_flDispatchDelay, FIELD_FLOAT,   "DispatchDelay" ),
	DEFINE_KEYFIELD( m_bDisabled,       FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_THINKFUNC( QueueThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Trigger", InputEnqueue ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enqueue", InputEnqueue ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Clear",   InputClear ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable",  InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_OUTPUT( m_OnTrigger,    "OnTrigger" ),
	DEFINE_OUTPUT( m_OnQueueEmpty, "OnQueueEmpty" ),
END_DATADESC()

//=============================================================================
// 7. logic_convar & 8. logic_console
//=============================================================================
class CLogicConvar : public CLogicalEntity
{
	DECLARE_CLASS( CLogicConvar, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputGetValue( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszConvar == NULL_STRING )
			return;
		ConVarRef ref( STRING( m_iszConvar ) );
		if ( !ref.IsValid() )
			return;
		m_OutString.Set( AllocPooledString( ref.GetString() ), inputdata.pActivator, this );
		m_OutFloat.Set( ref.GetFloat(), inputdata.pActivator, this );
		m_OutInt.Set( ref.GetInt(), inputdata.pActivator, this );
		if ( ref.GetBool() )
			m_OnTrue.FireOutput( inputdata.pActivator, this );
		else
			m_OnFalse.FireOutput( inputdata.pActivator, this );
	}

	string_t      m_iszConvar;
	COutputString m_OutString;
	COutputFloat  m_OutFloat;
	COutputInt    m_OutInt;
	COutputEvent  m_OnTrue;
	COutputEvent  m_OnFalse;
};

LINK_ENTITY_TO_CLASS( logic_convar, CLogicConvar );
BEGIN_DATADESC( CLogicConvar )
	DEFINE_KEYFIELD( m_iszConvar, FIELD_STRING, "convar" ),
	DEFINE_INPUT( m_iszConvar,    FIELD_STRING, "SetConvar" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "GetValue", InputGetValue ),
	DEFINE_OUTPUT( m_OutString, "OutValue" ),
	DEFINE_OUTPUT( m_OutFloat,  "OutFloat" ),
	DEFINE_OUTPUT( m_OutInt,    "OutInt" ),
	DEFINE_OUTPUT( m_OnTrue,    "OnTrue" ),
	DEFINE_OUTPUT( m_OnFalse,   "OnFalse" ),
END_DATADESC()

class CLogicConsole : public CLogicalEntity
{
	DECLARE_CLASS( CLogicConsole, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputCommand( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		const char *pszCmd = inputdata.value.String();
		if ( pszCmd && pszCmd[0] )
		{
			engine->ServerCommand( UTIL_VarArgs( "%s\n", pszCmd ) );
		}
	}
};

LINK_ENTITY_TO_CLASS( logic_console, CLogicConsole );
BEGIN_DATADESC( CLogicConsole )
	DEFINE_INPUTFUNC( FIELD_STRING, "Command", InputCommand ),
END_DATADESC()

//=============================================================================
// 9. logic_entity_position
//=============================================================================
class CLogicEntityPosition : public CLogicalEntity
{
	DECLARE_CLASS( CLogicEntityPosition, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputGetPosition( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBaseEntity *pTarget = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, inputdata.pActivator, inputdata.pCaller )
			: inputdata.pActivator;
		if ( !pTarget )
			return;
		Vector vFwd;
		AngleVectors( pTarget->GetAbsAngles(), &vFwd );
		m_OutOrigin.Set( pTarget->GetAbsOrigin(), inputdata.pActivator, this );
		m_OutAngles.Set( Vector( pTarget->GetAbsAngles().x, pTarget->GetAbsAngles().y, pTarget->GetAbsAngles().z ), inputdata.pActivator, this );
		m_OutVelocity.Set( pTarget->GetAbsVelocity(), inputdata.pActivator, this );
		m_OutForward.Set( vFwd, inputdata.pActivator, this );
	}

	COutputVector m_OutOrigin;
	COutputVector m_OutAngles;
	COutputVector m_OutVelocity;
	COutputVector m_OutForward;
};

LINK_ENTITY_TO_CLASS( logic_entity_position, CLogicEntityPosition );
BEGIN_DATADESC( CLogicEntityPosition )
	DEFINE_INPUTFUNC( FIELD_VOID, "GetPosition", InputGetPosition ),
	DEFINE_OUTPUT( m_OutOrigin,   "OutOrigin" ),
	DEFINE_OUTPUT( m_OutAngles,   "OutAngles" ),
	DEFINE_OUTPUT( m_OutVelocity, "OutVelocity" ),
	DEFINE_OUTPUT( m_OutForward,  "OutForward" ),
END_DATADESC()

//=============================================================================
// 10. logic_playerinfo
//=============================================================================
class CLogicPlayerInfo : public CLogicalEntity
{
	DECLARE_CLASS( CLogicPlayerInfo, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputQuery( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		if ( !pPlayer )
			return;
		m_OutHealth.Set( pPlayer->GetHealth(), pPlayer, this );
		m_OutArmor.Set( pPlayer->ArmorValue(), pPlayer, this );
		m_OutSpeed.Set( pPlayer->GetAbsVelocity().Length(), pPlayer, this );
		m_OutCrouched.Set( ( pPlayer->GetFlags() & FL_DUCKING ) ? 1 : 0, pPlayer, this );
		m_OutInVehicle.Set( pPlayer->IsInAVehicle() ? 1 : 0, pPlayer, this );
		CBaseCombatWeapon *pWep = pPlayer->GetActiveWeapon();
		m_OutWeapon.Set( AllocPooledString( pWep ? pWep->GetClassname() : "" ), pPlayer, this );
	}

	COutputInt    m_OutHealth;
	COutputInt    m_OutArmor;
	COutputFloat  m_OutSpeed;
	COutputInt    m_OutCrouched;
	COutputInt    m_OutInVehicle;
	COutputString m_OutWeapon;
};

LINK_ENTITY_TO_CLASS( logic_playerinfo, CLogicPlayerInfo );
BEGIN_DATADESC( CLogicPlayerInfo )
	DEFINE_INPUTFUNC( FIELD_VOID, "Query", InputQuery ),
	DEFINE_OUTPUT( m_OutHealth,    "OutHealth" ),
	DEFINE_OUTPUT( m_OutArmor,     "OutArmor" ),
	DEFINE_OUTPUT( m_OutSpeed,     "OutSpeed" ),
	DEFINE_OUTPUT( m_OutCrouched,  "OutCrouched" ),
	DEFINE_OUTPUT( m_OutInVehicle, "OutInVehicle" ),
	DEFINE_OUTPUT( m_OutWeapon,    "OutActiveWeapon" ),
END_DATADESC()

//=============================================================================
// 11. logic_keyfield & 12. logic_datadesc_accessor
//=============================================================================
class CLogicKeyfieldAccessor : public CLogicalEntity
{
	DECLARE_CLASS( CLogicKeyfieldAccessor, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputRead( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszKey == NULL_STRING )
			return;
		CBaseEntity *pTarget = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, inputdata.pActivator, inputdata.pCaller )
			: inputdata.pActivator;
		if ( !pTarget )
		{
			m_OnFailed.FireOutput( inputdata.pActivator, this );
			return;
		}
		const char *pszKey = STRING( m_iszKey );
		for ( datamap_t *pMap = pTarget->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
		{
			for ( int i = 0; i < pMap->dataNumFields; ++i )
			{
				const typedescription_t &f = pMap->dataDesc[i];
				const bool bMatch = ( f.externalName && !V_stricmp( f.externalName, pszKey ) ) ||
									( f.fieldName && !V_stricmp( f.fieldName, pszKey ) );
				if ( !bMatch )
					continue;
				const char *pPtr = reinterpret_cast<const char *>( pTarget ) + static_cast<intp>( f.fieldOffset[TD_OFFSET_NORMAL] );
				char szVal[256] = { 0 };
				if ( f.fieldType == FIELD_STRING || f.fieldType == FIELD_MODELNAME || f.fieldType == FIELD_SOUNDNAME )
					V_strncpy( szVal, STRING( *reinterpret_cast<const string_t *>( pPtr ) ), sizeof( szVal ) );
				else if ( f.fieldType == FIELD_INTEGER )
					V_snprintf( szVal, sizeof( szVal ), "%d", *reinterpret_cast<const int *>( pPtr ) );
				else if ( f.fieldType == FIELD_FLOAT || f.fieldType == FIELD_TIME )
					V_snprintf( szVal, sizeof( szVal ), "%g", *reinterpret_cast<const float *>( pPtr ) );
				else if ( f.fieldType == FIELD_BOOLEAN )
					V_snprintf( szVal, sizeof( szVal ), "%d", ( *reinterpret_cast<const bool *>( pPtr ) ) ? 1 : 0 );
				else
					continue;
				m_OutValue.Set( AllocPooledString( szVal ), inputdata.pActivator, this );
				return;
			}
		}
		m_OnFailed.FireOutput( inputdata.pActivator, this );
	}

	void InputSetValue( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszKey == NULL_STRING )
			return;
		CBaseEntity *pTarget = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, inputdata.pActivator, inputdata.pCaller )
			: inputdata.pActivator;
		if ( !pTarget || !pTarget->KeyValue( STRING( m_iszKey ), inputdata.value.String() ) )
		{
			m_OnFailed.FireOutput( inputdata.pActivator, this );
		}
	}

	string_t      m_iszKey;
	COutputString m_OutValue;
	COutputEvent  m_OnFailed;
};

LINK_ENTITY_TO_CLASS( logic_keyfield, CLogicKeyfieldAccessor );
LINK_ENTITY_TO_CLASS( logic_datadesc_accessor, CLogicKeyfieldAccessor );
BEGIN_DATADESC( CLogicKeyfieldAccessor )
	DEFINE_KEYFIELD( m_iszKey, FIELD_STRING, "keyname" ),
	DEFINE_INPUT( m_iszKey,    FIELD_STRING, "SetKey" ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "Test",     InputRead ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "GetValue", InputRead ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetValue", InputSetValue ),
	DEFINE_OUTPUT( m_OutValue, "OutValue" ),
	DEFINE_OUTPUT( m_OnFailed, "OnFailed" ),
END_DATADESC()

//=============================================================================
// 13. logic_modelinfo
//=============================================================================
class CLogicModelInfo : public CLogicalEntity
{
	DECLARE_CLASS( CLogicModelInfo, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputQuery( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		CBaseEntity *pTarget = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, inputdata.pActivator, inputdata.pCaller )
			: inputdata.pActivator;
		if ( !pTarget )
			return;
		m_OutModel.Set( pTarget->GetModelName(), inputdata.pActivator, this );
		CBaseAnimating *pAnim = pTarget->GetBaseAnimating();
		if ( pAnim )
		{
			m_OutSkin.Set( pAnim->m_nSkin.Get(), inputdata.pActivator, this );
			m_OutBody.Set( pAnim->m_nBody.Get(), inputdata.pActivator, this );
			m_OutSequence.Set( pAnim->GetSequence(), inputdata.pActivator, this );
		}
	}

	COutputString m_OutModel;
	COutputInt    m_OutSkin;
	COutputInt    m_OutBody;
	COutputInt    m_OutSequence;
};

LINK_ENTITY_TO_CLASS( logic_modelinfo, CLogicModelInfo );
BEGIN_DATADESC( CLogicModelInfo )
	DEFINE_INPUTFUNC( FIELD_VOID, "Query", InputQuery ),
	DEFINE_OUTPUT( m_OutModel,    "OutModel" ),
	DEFINE_OUTPUT( m_OutSkin,     "OutSkin" ),
	DEFINE_OUTPUT( m_OutBody,     "OutBody" ),
	DEFINE_OUTPUT( m_OutSequence, "OutSequence" ),
END_DATADESC()

//=============================================================================
// 14. logic_context_accessor
//=============================================================================
class CLogicContextAccessor : public CLogicalEntity
{
	DECLARE_CLASS( CLogicContextAccessor, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputReadContext( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || m_iszContext == NULL_STRING )
			return;
		CBaseEntity *pTarget = ( m_target != NULL_STRING )
			? gEntList.FindEntityByName( NULL, m_target, this, inputdata.pActivator, inputdata.pCaller )
			: inputdata.pActivator;
		if ( !pTarget )
			return;
		const char *pszCtx = STRING( m_iszContext );
		AI_CriteriaSet set;
		pTarget->ModifyOrAppendCriteria( set );
		const int idx = set.FindCriterionIndex( pszCtx );
		if ( idx >= 0 )
		{
			const char *pszVal = set.GetValue( idx );
			m_OutValue.Set( AllocPooledString( pszVal ? pszVal : "" ), inputdata.pActivator, this );
			return;
		}
		m_OnMissing.FireOutput( inputdata.pActivator, this );
	}

	string_t      m_iszContext;
	COutputString m_OutValue;
	COutputEvent  m_OnMissing;
};

LINK_ENTITY_TO_CLASS( logic_context_accessor, CLogicContextAccessor );
BEGIN_DATADESC( CLogicContextAccessor )
	DEFINE_KEYFIELD( m_iszContext, FIELD_STRING, "context" ),
	DEFINE_INPUT( m_iszContext,    FIELD_STRING, "SetContext" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ReadContext", InputReadContext ),
	DEFINE_OUTPUT( m_OutValue,  "OutValue" ),
	DEFINE_OUTPUT( m_OnMissing, "OnMissing" ),
END_DATADESC()

//=============================================================================
// 15. logic_externaldata
//=============================================================================
class CLogicExternalData : public CLogicalEntity
{
	DECLARE_CLASS( CLogicExternalData, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputReadKey( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !filesystem || m_iszFile == NULL_STRING )
			return;
		const char *pszKey = inputdata.value.String();
		if ( !pszKey || !pszKey[0] )
			pszKey = ( m_iszKey != NULL_STRING ) ? STRING( m_iszKey ) : "";
		if ( !pszKey[0] )
			return;

		KeyValues *pKV = new KeyValues( "ExternalData" );
		if ( pKV->LoadFromFile( filesystem, STRING( m_iszFile ), "GAME" ) )
		{
			const char *pszVal = pKV->GetString( pszKey, NULL );
			if ( pszVal )
				m_OutValue.Set( AllocPooledString( pszVal ), inputdata.pActivator, this );
			else
				m_OnFailed.FireOutput( inputdata.pActivator, this );
		}
		else
		{
			m_OnFailed.FireOutput( inputdata.pActivator, this );
		}
		pKV->deleteThis();
	}

	string_t      m_iszFile;
	string_t      m_iszKey;
	COutputString m_OutValue;
	COutputEvent  m_OnFailed;
};

LINK_ENTITY_TO_CLASS( logic_externaldata, CLogicExternalData );
BEGIN_DATADESC( CLogicExternalData )
	DEFINE_KEYFIELD( m_iszFile, FIELD_STRING, "filename" ),
	DEFINE_KEYFIELD( m_iszKey,  FIELD_STRING, "keyname" ),
	DEFINE_INPUTFUNC( FIELD_STRING, "ReadKey", InputReadKey ),
	DEFINE_OUTPUT( m_OutValue, "OutValue" ),
	DEFINE_OUTPUT( m_OnFailed, "OnFailed" ),
END_DATADESC()

//=============================================================================
// 16. game_globalvars & 17. func_null
//=============================================================================
class CGameGlobalVars : public CLogicalEntity
{
	DECLARE_CLASS( CGameGlobalVars, CLogicalEntity );
	DECLARE_DATADESC();

public:
	void InputQuery( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return;
		m_OutCurTime.Set( gpGlobals->curtime, inputdata.pActivator, this );
		m_OutFrameTime.Set( gpGlobals->frametime, inputdata.pActivator, this );
		m_OutMapName.Set( gpGlobals->mapname, inputdata.pActivator, this );
		m_OutMaxClients.Set( gpGlobals->maxClients, inputdata.pActivator, this );
	}

	COutputFloat  m_OutCurTime;
	COutputFloat  m_OutFrameTime;
	COutputString m_OutMapName;
	COutputInt    m_OutMaxClients;
};

LINK_ENTITY_TO_CLASS( game_globalvars, CGameGlobalVars );
BEGIN_DATADESC( CGameGlobalVars )
	DEFINE_INPUTFUNC( FIELD_VOID, "Query", InputQuery ),
	DEFINE_OUTPUT( m_OutCurTime,    "OutCurTime" ),
	DEFINE_OUTPUT( m_OutFrameTime,  "OutFrameTime" ),
	DEFINE_OUTPUT( m_OutMapName,    "OutMapName" ),
	DEFINE_OUTPUT( m_OutMaxClients, "OutMaxClients" ),
END_DATADESC()

class CCENullEntity : public CPointEntity
{
	DECLARE_CLASS( CCENullEntity, CPointEntity );
public:
	virtual void Spawn() OVERRIDE { UTIL_Remove( this ); }
};
LINK_ENTITY_TO_CLASS( func_null, CCENullEntity );

//=============================================================================
// 18-24. Math Suite Extras: math_bits, math_clamp, math_mod, math_vector,
//        math_generate, math_counter_advanced, math_lightpattern
//=============================================================================
class CMathBits : public CLogicalEntity
{
	DECLARE_CLASS( CMathBits, CLogicalEntity );
	DECLARE_DATADESC();
public:
	void InputAnd( inputdata_t &in )  { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_nValue &= in.value.Int(); m_OutValue.Set( m_nValue, in.pActivator, this ); }
	void InputOr( inputdata_t &in )   { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_nValue |= in.value.Int(); m_OutValue.Set( m_nValue, in.pActivator, this ); }
	void InputXor( inputdata_t &in )  { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_nValue ^= in.value.Int(); m_OutValue.Set( m_nValue, in.pActivator, this ); }
	void InputNot( inputdata_t &in )  { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_nValue = ~m_nValue; m_OutValue.Set( m_nValue, in.pActivator, this ); }
	void InputSet( inputdata_t &in )  { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_nValue = in.value.Int(); m_OutValue.Set( m_nValue, in.pActivator, this ); }
	int32      m_nValue;
	COutputInt m_OutValue;
};
LINK_ENTITY_TO_CLASS( math_bits, CMathBits );
BEGIN_DATADESC( CMathBits )
	DEFINE_KEYFIELD( m_nValue, FIELD_INTEGER, "InitialValue" ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "And", InputAnd ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "Or",  InputOr ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "Xor", InputXor ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Not", InputNot ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetValue", InputSet ),
	DEFINE_OUTPUT( m_OutValue, "OutValue" ),
END_DATADESC()

class CMathClamp : public CLogicalEntity
{
	DECLARE_CLASS( CMathClamp, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CMathClamp() : m_flMin( 0.0f ), m_flMax( 1.0f ) {}
	void InputInValue( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return;
		m_OutValue.Set( clamp( in.value.Float(), m_flMin, m_flMax ), in.pActivator, this );
	}
	float        m_flMin;
	float        m_flMax;
	COutputFloat m_OutValue;
};
LINK_ENTITY_TO_CLASS( math_clamp, CMathClamp );
BEGIN_DATADESC( CMathClamp )
	DEFINE_KEYFIELD( m_flMin, FIELD_FLOAT, "min" ),
	DEFINE_KEYFIELD( m_flMax, FIELD_FLOAT, "max" ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "InValue", InputInValue ),
	DEFINE_OUTPUT( m_OutValue, "OutValue" ),
END_DATADESC()

class CMathMod : public CLogicalEntity
{
	DECLARE_CLASS( CMathMod, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CMathMod() : m_flDivisor( 1.0f ) {}
	void InputInValue( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || fabsf( m_flDivisor ) < 1e-6f ) return;
		m_OutValue.Set( fmodf( in.value.Float(), m_flDivisor ), in.pActivator, this );
	}
	float        m_flDivisor;
	COutputFloat m_OutValue;
};
LINK_ENTITY_TO_CLASS( math_mod, CMathMod );
BEGIN_DATADESC( CMathMod )
	DEFINE_KEYFIELD( m_flDivisor, FIELD_FLOAT, "divisor" ),
	DEFINE_INPUT( m_flDivisor,    FIELD_FLOAT, "SetDivisor" ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "InValue", InputInValue ),
	DEFINE_OUTPUT( m_OutValue, "OutValue" ),
END_DATADESC()

class CMathVector : public CLogicalEntity
{
	DECLARE_CLASS( CMathVector, CLogicalEntity );
	DECLARE_DATADESC();
public:
	void InputAdd( inputdata_t &in )       { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; Vector v; in.value.Vector3D( v ); m_vecA += v; m_OutVec.Set( m_vecA, in.pActivator, this ); }
	void InputSubtract( inputdata_t &in )  { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; Vector v; in.value.Vector3D( v ); m_vecA -= v; m_OutVec.Set( m_vecA, in.pActivator, this ); }
	void InputScale( inputdata_t &in )     { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_vecA *= in.value.Float(); m_OutVec.Set( m_vecA, in.pActivator, this ); }
	void InputNormalize( inputdata_t &in ) { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; VectorNormalize( m_vecA ); m_OutVec.Set( m_vecA, in.pActivator, this ); }
	void InputDot( inputdata_t &in )       { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; Vector v; in.value.Vector3D( v ); m_OutFloat.Set( DotProduct( m_vecA, v ), in.pActivator, this ); }
	void InputLength( inputdata_t &in )    { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_OutFloat.Set( m_vecA.Length(), in.pActivator, this ); }
	Vector        m_vecA;
	COutputVector m_OutVec;
	COutputFloat  m_OutFloat;
};
LINK_ENTITY_TO_CLASS( math_vector, CMathVector );
BEGIN_DATADESC( CMathVector )
	DEFINE_KEYFIELD( m_vecA, FIELD_VECTOR, "InitialVector" ),
	DEFINE_INPUT( m_vecA,    FIELD_VECTOR, "SetVector" ),
	DEFINE_INPUTFUNC( FIELD_VECTOR, "Add",       InputAdd ),
	DEFINE_INPUTFUNC( FIELD_VECTOR, "Subtract",  InputSubtract ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,  "Scale",     InputScale ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "Normalize", InputNormalize ),
	DEFINE_INPUTFUNC( FIELD_VECTOR, "Dot",       InputDot ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "Length",    InputLength ),
	DEFINE_OUTPUT( m_OutVec,   "OutVector" ),
	DEFINE_OUTPUT( m_OutFloat, "OutFloat" ),
END_DATADESC()

class CMathGenerate : public CLogicalEntity
{
	DECLARE_CLASS( CMathGenerate, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CMathGenerate() : m_flMin( 0.0f ), m_flMax( 1.0f ) {}
	void InputGenerate( inputdata_t &in )
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return;
		const float flVal = RandomFloat( m_flMin, m_flMax );
		m_OutFloat.Set( flVal, in.pActivator, this );
		m_OutInt.Set( static_cast<int>( flVal ), in.pActivator, this );
	}
	float        m_flMin;
	float        m_flMax;
	COutputFloat m_OutFloat;
	COutputInt   m_OutInt;
};
LINK_ENTITY_TO_CLASS( math_generate, CMathGenerate );
BEGIN_DATADESC( CMathGenerate )
	DEFINE_KEYFIELD( m_flMin, FIELD_FLOAT, "min" ),
	DEFINE_KEYFIELD( m_flMax, FIELD_FLOAT, "max" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Generate", InputGenerate ),
	DEFINE_OUTPUT( m_OutFloat, "OutValue" ),
	DEFINE_OUTPUT( m_OutInt,   "OutIntValue" ),
END_DATADESC()

class CMathCounterAdvanced : public CLogicalEntity
{
	DECLARE_CLASS( CMathCounterAdvanced, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CMathCounterAdvanced() : m_flValue( 0.0f ), m_flMin( 0.0f ), m_flMax( 100.0f ) {}
	void EmitVal( CBaseEntity *pAct )
	{
		m_OutValue.Set( m_flValue, pAct, this );
		if ( m_flMax > m_flMin )
			m_OutFraction.Set( clamp( ( m_flValue - m_flMin ) / ( m_flMax - m_flMin ), 0.0f, 1.0f ), pAct, this );
	}
	void InputAdd( inputdata_t &in )      { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_flValue = clamp( m_flValue + in.value.Float(), m_flMin, m_flMax ); EmitVal( in.pActivator ); }
	void InputSubtract( inputdata_t &in ) { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_flValue = clamp( m_flValue - in.value.Float(), m_flMin, m_flMax ); EmitVal( in.pActivator ); }
	void InputMultiply( inputdata_t &in ) { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_flValue = clamp( m_flValue * in.value.Float(), m_flMin, m_flMax ); EmitVal( in.pActivator ); }
	void InputDivide( inputdata_t &in )   { if ( !hl2ce::GetConfig().UseMapbaseExtras() || fabsf( in.value.Float() ) < 1e-6f ) return; m_flValue = clamp( m_flValue / in.value.Float(), m_flMin, m_flMax ); EmitVal( in.pActivator ); }
	void InputSetValue( inputdata_t &in ) { if ( !hl2ce::GetConfig().UseMapbaseExtras() ) return; m_flValue = clamp( in.value.Float(), m_flMin, m_flMax ); EmitVal( in.pActivator ); }
	float        m_flValue;
	float        m_flMin;
	float        m_flMax;
	COutputFloat m_OutValue;
	COutputFloat m_OutFraction;
};
LINK_ENTITY_TO_CLASS( math_counter_advanced, CMathCounterAdvanced );
BEGIN_DATADESC( CMathCounterAdvanced )
	DEFINE_KEYFIELD( m_flValue, FIELD_FLOAT, "startvalue" ),
	DEFINE_KEYFIELD( m_flMin,   FIELD_FLOAT, "min" ),
	DEFINE_KEYFIELD( m_flMax,   FIELD_FLOAT, "max" ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "Add",      InputAdd ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "Subtract", InputSubtract ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "Multiply", InputMultiply ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "Divide",   InputDivide ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetValue", InputSetValue ),
	DEFINE_OUTPUT( m_OutValue,    "OutValue" ),
	DEFINE_OUTPUT( m_OutFraction, "OutFraction" ),
END_DATADESC()

class CMathLightPattern : public CLogicalEntity
{
	DECLARE_CLASS( CMathLightPattern, CLogicalEntity );
	DECLARE_DATADESC();
public:
	CMathLightPattern() : m_flRate( 10.0f ), m_bEnabled( false ), m_iszPattern( NULL_STRING ) {}
	void PatternThink()
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !m_bEnabled || m_iszPattern == NULL_STRING )
		{
			SetThink( NULL );
			return;
		}
		const char *pszPat = STRING( m_iszPattern );
		const intp nLen = static_cast<intp>( V_strlen( pszPat ) );
		if ( nLen > 0 )
		{
			const intp nIdx = static_cast<intp>( gpGlobals->curtime * MAX( m_flRate, 0.1f ) ) % nLen;
			const int nChar = tolower( static_cast<unsigned char>( pszPat[nIdx] ) );
			const float flVal = clamp( static_cast<float>( nChar - 'a' ) / 25.0f, 0.0f, 1.0f );
			m_OutValue.Set( flVal, this, this );
		}
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
	void InputEnable( inputdata_t &in )  { m_bEnabled = true; SetThink( &CMathLightPattern::PatternThink ); SetNextThink( gpGlobals->curtime + 0.05f ); }
	void InputDisable( inputdata_t &in ) { m_bEnabled = false; SetThink( NULL ); }
	string_t     m_iszPattern;
	float        m_flRate;
	bool         m_bEnabled;
	COutputFloat m_OutValue;
};
LINK_ENTITY_TO_CLASS( math_lightpattern, CMathLightPattern );
BEGIN_DATADESC( CMathLightPattern )
	DEFINE_KEYFIELD( m_iszPattern, FIELD_STRING,  "pattern" ),
	DEFINE_KEYFIELD( m_flRate,     FIELD_FLOAT,   "rate" ),
	DEFINE_KEYFIELD( m_bEnabled,   FIELD_BOOLEAN, "StartEnabled" ),
	DEFINE_THINKFUNC( PatternThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable",  InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_OUTPUT( m_OutValue, "OutValue" ),
END_DATADESC()
