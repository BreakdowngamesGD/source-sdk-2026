//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Extended Logic Suite & Entity Finder ported from Mapbase reference:
//          - logic_math
//          - logic_switch
//          - logic_format
//          - point_entity_finder
//
//          Gated at runtime by ce_config.h: ce_logic_suite_extended (bool)
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"
#include "entityoutput.h"
#include "entitylist.h"
#include "filters.h"
#include "tier1/strtools.h"
#include <math.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// 1. logic_math
//=============================================================================
enum ELogicMathOp : int32
{
	LOGIC_MATH_ADD      = 0,
	LOGIC_MATH_SUBTRACT = 1,
	LOGIC_MATH_MULTIPLY = 2,
	LOGIC_MATH_DIVIDE   = 3,
	LOGIC_MATH_MODULO   = 4,
	LOGIC_MATH_POWER    = 5,
	LOGIC_MATH_MIN      = 6,
	LOGIC_MATH_MAX      = 7,
	LOGIC_MATH_ABS      = 8,
	LOGIC_MATH_FLOOR    = 9,
	LOGIC_MATH_CEIL     = 10,
	LOGIC_MATH_ROUND    = 11,
	LOGIC_MATH_SQRT     = 12,
	LOGIC_MATH_SIN      = 13,
	LOGIC_MATH_COS      = 14,
	LOGIC_MATH_CLAMP    = 15,
};

class CLogicMath : public CLogicalEntity
{
	DECLARE_CLASS( CLogicMath, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CLogicMath()
		: m_flValueA( 0.0f )
		, m_flValueB( 0.0f )
		, m_flMin( 0.0f )
		, m_flMax( 1.0f )
		, m_nOperation( LOGIC_MATH_ADD )
	{
	}

private:
	void EvaluateAndFire( CBaseEntity *pActivator );

	void InputSetValueA( inputdata_t &inputdata );
	void InputSetValueB( inputdata_t &inputdata );
	void InputSetOperation( inputdata_t &inputdata );
	void InputEvaluate( inputdata_t &inputdata );
	void InputEvaluateWithA( inputdata_t &inputdata );
	void InputEvaluateWithB( inputdata_t &inputdata );
	void InputAdd( inputdata_t &inputdata );
	void InputSubtract( inputdata_t &inputdata );
	void InputMultiply( inputdata_t &inputdata );
	void InputDivide( inputdata_t &inputdata );

	float m_flValueA;
	float m_flValueB;
	float m_flMin;
	float m_flMax;
	int32 m_nOperation;

	COutputFloat m_OutValue;
	COutputInt   m_OutIntValue;
	COutputEvent m_OnError;
};

LINK_ENTITY_TO_CLASS( logic_math, CLogicMath );

BEGIN_DATADESC( CLogicMath )
	DEFINE_KEYFIELD( m_flValueA,   FIELD_FLOAT,   "ValueA" ),
	DEFINE_KEYFIELD( m_flValueB,   FIELD_FLOAT,   "ValueB" ),
	DEFINE_KEYFIELD( m_flMin,      FIELD_FLOAT,   "MinValue" ),
	DEFINE_KEYFIELD( m_flMax,      FIELD_FLOAT,   "MaxValue" ),
	DEFINE_KEYFIELD( m_nOperation, FIELD_INTEGER, "Operation" ),

	DEFINE_INPUTFUNC( FIELD_FLOAT,   "SetValueA",      InputSetValueA ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "SetValueB",      InputSetValueB ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetOperation",   InputSetOperation ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Evaluate",       InputEvaluate ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "EvaluateWithA",  InputEvaluateWithA ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "EvaluateWithB",  InputEvaluateWithB ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "Add",            InputAdd ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "Subtract",       InputSubtract ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "Multiply",       InputMultiply ),
	DEFINE_INPUTFUNC( FIELD_FLOAT,   "Divide",         InputDivide ),

	DEFINE_OUTPUT( m_OutValue,    "OutValue" ),
	DEFINE_OUTPUT( m_OutIntValue, "OutIntValue" ),
	DEFINE_OUTPUT( m_OnError,     "OnError" ),
END_DATADESC()

void CLogicMath::EvaluateAndFire( CBaseEntity *pActivator )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;

	float flResult = 0.0f;
	bool bError = false;

	switch ( m_nOperation )
	{
	case LOGIC_MATH_ADD:
		flResult = m_flValueA + m_flValueB;
		break;
	case LOGIC_MATH_SUBTRACT:
		flResult = m_flValueA - m_flValueB;
		break;
	case LOGIC_MATH_MULTIPLY:
		flResult = m_flValueA * m_flValueB;
		break;
	case LOGIC_MATH_DIVIDE:
		if ( fabsf( m_flValueB ) < 1e-6f )
			bError = true;
		else
			flResult = m_flValueA / m_flValueB;
		break;
	case LOGIC_MATH_MODULO:
		if ( fabsf( m_flValueB ) < 1e-6f )
			bError = true;
		else
			flResult = fmodf( m_flValueA, m_flValueB );
		break;
	case LOGIC_MATH_POWER:
		flResult = powf( m_flValueA, m_flValueB );
		break;
	case LOGIC_MATH_MIN:
		flResult = MIN( m_flValueA, m_flValueB );
		break;
	case LOGIC_MATH_MAX:
		flResult = MAX( m_flValueA, m_flValueB );
		break;
	case LOGIC_MATH_ABS:
		flResult = fabsf( m_flValueA );
		break;
	case LOGIC_MATH_FLOOR:
		flResult = floorf( m_flValueA );
		break;
	case LOGIC_MATH_CEIL:
		flResult = ceilf( m_flValueA );
		break;
	case LOGIC_MATH_ROUND:
		flResult = floorf( m_flValueA + 0.5f );
		break;
	case LOGIC_MATH_SQRT:
		if ( m_flValueA < 0.0f )
			bError = true;
		else
			flResult = sqrtf( m_flValueA );
		break;
	case LOGIC_MATH_SIN:
		flResult = sinf( DEG2RAD( m_flValueA ) );
		break;
	case LOGIC_MATH_COS:
		flResult = cosf( DEG2RAD( m_flValueA ) );
		break;
	case LOGIC_MATH_CLAMP:
		flResult = clamp( m_flValueA, m_flMin, m_flMax );
		break;
	default:
		bError = true;
		break;
	}

	if ( bError || !IsFinite( flResult ) )
	{
		m_OnError.FireOutput( pActivator, this );
		return;
	}

	m_OutValue.Set( flResult, pActivator, this );
	m_OutIntValue.Set( static_cast<int>( flResult ), pActivator, this );
}

void CLogicMath::InputSetValueA( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_flValueA = inputdata.value.Float();
}

void CLogicMath::InputSetValueB( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_flValueB = inputdata.value.Float();
}

void CLogicMath::InputSetOperation( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_nOperation = inputdata.value.Int();
}

void CLogicMath::InputEvaluate( inputdata_t &inputdata )
{
	EvaluateAndFire( inputdata.pActivator );
}

void CLogicMath::InputEvaluateWithA( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_flValueA = inputdata.value.Float();
	EvaluateAndFire( inputdata.pActivator );
}

void CLogicMath::InputEvaluateWithB( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_flValueB = inputdata.value.Float();
	EvaluateAndFire( inputdata.pActivator );
}

void CLogicMath::InputAdd( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_flValueA += inputdata.value.Float();
	m_OutValue.Set( m_flValueA, inputdata.pActivator, this );
	m_OutIntValue.Set( static_cast<int>( m_flValueA ), inputdata.pActivator, this );
}

void CLogicMath::InputSubtract( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_flValueA -= inputdata.value.Float();
	m_OutValue.Set( m_flValueA, inputdata.pActivator, this );
	m_OutIntValue.Set( static_cast<int>( m_flValueA ), inputdata.pActivator, this );
}

void CLogicMath::InputMultiply( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	m_flValueA *= inputdata.value.Float();
	m_OutValue.Set( m_flValueA, inputdata.pActivator, this );
	m_OutIntValue.Set( static_cast<int>( m_flValueA ), inputdata.pActivator, this );
}

void CLogicMath::InputDivide( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;
	const float flDiv = inputdata.value.Float();
	if ( fabsf( flDiv ) < 1e-6f )
	{
		m_OnError.FireOutput( inputdata.pActivator, this );
		return;
	}
	m_flValueA /= flDiv;
	m_OutValue.Set( m_flValueA, inputdata.pActivator, this );
	m_OutIntValue.Set( static_cast<int>( m_flValueA ), inputdata.pActivator, this );
}

//=============================================================================
// 2. logic_switch
//=============================================================================
class CLogicSwitch : public CLogicalEntity
{
	DECLARE_CLASS( CLogicSwitch, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CLogicSwitch()
		: m_bState( false )
		, m_bDisabled( false )
		, m_nState( 0 )
		, m_nMaxState( 1 )
	{
	}

	virtual void Spawn() OVERRIDE
	{
		BaseClass::Spawn();
		if ( m_nMaxState < 1 )
			m_nMaxState = 1;
		m_nState = clamp( m_nState, 0, m_nMaxState );
		m_bState = ( m_nState != 0 ) || m_bState;
		if ( m_bState && m_nState == 0 )
			m_nState = 1;
	}

private:
	void ApplyState( int32 nNewState, CBaseEntity *pActivator );

	void InputToggle( inputdata_t &inputdata );
	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );
	void InputSetState( inputdata_t &inputdata );
	void InputCycleState( inputdata_t &inputdata );
	void InputTest( inputdata_t &inputdata );
	void InputEnable( inputdata_t &inputdata );
	void InputDisable( inputdata_t &inputdata );

	bool  m_bState;
	bool  m_bDisabled;
	int32 m_nState;
	int32 m_nMaxState;

	COutputEvent m_OnTurnedOn;
	COutputEvent m_OnTurnedOff;
	COutputEvent m_OnTrue;
	COutputEvent m_OnFalse;
	COutputInt   m_OutState;
};

LINK_ENTITY_TO_CLASS( logic_switch, CLogicSwitch );

BEGIN_DATADESC( CLogicSwitch )
	DEFINE_KEYFIELD( m_bState,    FIELD_BOOLEAN, "InitialState" ),
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_KEYFIELD( m_nState,    FIELD_INTEGER, "State" ),
	DEFINE_KEYFIELD( m_nMaxState, FIELD_INTEGER, "MaxState" ),

	DEFINE_INPUTFUNC( FIELD_VOID,    "Toggle",     InputToggle ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "TurnOn",     InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "TurnOff",    InputTurnOff ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetState",   InputSetState ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "CycleState", InputCycleState ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Test",       InputTest ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Enable",     InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID,    "Disable",    InputDisable ),

	DEFINE_OUTPUT( m_OnTurnedOn,  "OnTurnedOn" ),
	DEFINE_OUTPUT( m_OnTurnedOff, "OnTurnedOff" ),
	DEFINE_OUTPUT( m_OnTrue,      "OnTrue" ),
	DEFINE_OUTPUT( m_OnFalse,     "OnFalse" ),
	DEFINE_OUTPUT( m_OutState,    "OutState" ),
END_DATADESC()

void CLogicSwitch::ApplyState( int32 nNewState, CBaseEntity *pActivator )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() || m_bDisabled )
		return;

	const int32 nClamped = clamp( nNewState, 0, MAX( m_nMaxState, 1 ) );
	const bool bWasOn = m_bState;

	m_nState = nClamped;
	m_bState = ( m_nState != 0 );

	m_OutState.Set( m_nState, pActivator, this );
	if ( m_bState && !bWasOn )
	{
		m_OnTurnedOn.FireOutput( pActivator, this );
	}
	else if ( !m_bState && bWasOn )
	{
		m_OnTurnedOff.FireOutput( pActivator, this );
	}
}

void CLogicSwitch::InputToggle( inputdata_t &inputdata )
{
	ApplyState( m_bState ? 0 : 1, inputdata.pActivator );
}

void CLogicSwitch::InputTurnOn( inputdata_t &inputdata )
{
	ApplyState( 1, inputdata.pActivator );
}

void CLogicSwitch::InputTurnOff( inputdata_t &inputdata )
{
	ApplyState( 0, inputdata.pActivator );
}

void CLogicSwitch::InputSetState( inputdata_t &inputdata )
{
	ApplyState( inputdata.value.Int(), inputdata.pActivator );
}

void CLogicSwitch::InputCycleState( inputdata_t &inputdata )
{
	const int32 nMax = MAX( m_nMaxState, 1 );
	const int32 nNext = ( m_nState + 1 ) % ( nMax + 1 );
	ApplyState( nNext, inputdata.pActivator );
}

void CLogicSwitch::InputTest( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() || m_bDisabled )
		return;

	m_OutState.Set( m_nState, inputdata.pActivator, this );
	if ( m_bState )
		m_OnTrue.FireOutput( inputdata.pActivator, this );
	else
		m_OnFalse.FireOutput( inputdata.pActivator, this );
}

void CLogicSwitch::InputEnable( inputdata_t &inputdata )
{
	m_bDisabled = false;
}

void CLogicSwitch::InputDisable( inputdata_t &inputdata )
{
	m_bDisabled = true;
}

//=============================================================================
// 3. logic_format (ported from Mapbase with safe non-strtok parser)
//=============================================================================
#define MAX_LOGIC_FORMAT_PARAMETERS 8

class CLogicFormat : public CLogicalEntity
{
	DECLARE_CLASS( CLogicFormat, CLogicalEntity );
	DECLARE_DATADESC();

public:
	string_t m_iszInput;
	string_t m_iszParameter[MAX_LOGIC_FORMAT_PARAMETERS];
	string_t m_iszBackupParameter;

	void FormatString( const char *pszStringToFormat, char *pszOutput, intp nOutputLen );

	void InputGetFormattedString( inputdata_t &inputdata );

	COutputString m_OutFormattedString;
};

LINK_ENTITY_TO_CLASS( logic_format, CLogicFormat );

BEGIN_DATADESC( CLogicFormat )
	DEFINE_INPUT( m_iszInput,           FIELD_STRING, "SetInputValue" ),
	DEFINE_INPUT( m_iszParameter[0],    FIELD_STRING, "SetParameter0" ),
	DEFINE_INPUT( m_iszParameter[1],    FIELD_STRING, "SetParameter1" ),
	DEFINE_INPUT( m_iszParameter[2],    FIELD_STRING, "SetParameter2" ),
	DEFINE_INPUT( m_iszParameter[3],    FIELD_STRING, "SetParameter3" ),
	DEFINE_INPUT( m_iszParameter[4],    FIELD_STRING, "SetParameter4" ),
	DEFINE_INPUT( m_iszParameter[5],    FIELD_STRING, "SetParameter5" ),
	DEFINE_INPUT( m_iszParameter[6],    FIELD_STRING, "SetParameter6" ),
	DEFINE_INPUT( m_iszParameter[7],    FIELD_STRING, "SetParameter7" ),
	DEFINE_INPUT( m_iszBackupParameter, FIELD_STRING, "SetBackupParameter" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "GetFormattedValue", InputGetFormattedString ),

	DEFINE_OUTPUT( m_OutFormattedString, "OutFormattedValue" ),
END_DATADESC()

void CLogicFormat::InputGetFormattedString( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;

	if ( m_iszInput != NULL_STRING )
	{
		char szFormatted[512];
		FormatString( STRING( m_iszInput ), szFormatted, static_cast<intp>( sizeof( szFormatted ) ) );
		m_OutFormattedString.Set( AllocPooledString( szFormatted ), inputdata.pActivator, this );
	}
}

void CLogicFormat::FormatString( const char *pszStringToFormat, char *pszOutput, intp nOutputLen )
{
	if ( !pszOutput || nOutputLen <= 0 )
		return;

	pszOutput[0] = '\0';
	if ( !pszStringToFormat || !pszStringToFormat[0] )
		return;

	const char *pszBackup = ( m_iszBackupParameter != NULL_STRING ) ? STRING( m_iszBackupParameter ) : "<null>";
	const char *rgParams[MAX_LOGIC_FORMAT_PARAMETERS];
	for ( int i = 0; i < MAX_LOGIC_FORMAT_PARAMETERS; ++i )
	{
		rgParams[i] = ( m_iszParameter[i] != NULL_STRING ) ? STRING( m_iszParameter[i] ) : pszBackup;
	}

	intp nWrite = 0;
	const intp nLimit = nOutputLen - 1;
	const char *p = pszStringToFormat;

	while ( *p && nWrite < nLimit )
	{
		if ( *p == '{' )
		{
			const char *pClose = V_strchr( p + 1, '}' );
			if ( pClose )
			{
				const int nParamIdx = atoi( p + 1 );
				const char *pszInsert = pszBackup;
				if ( nParamIdx >= 0 && nParamIdx < MAX_LOGIC_FORMAT_PARAMETERS )
				{
					pszInsert = rgParams[nParamIdx];
				}
				else
				{
					Warning( "[HL2:CE] logic_format: Parameter %d out of bounds in \"%s\"\n", nParamIdx, pszStringToFormat );
				}

				while ( *pszInsert && nWrite < nLimit )
				{
					pszOutput[nWrite++] = *pszInsert++;
				}

				p = pClose + 1;
				continue;
			}
		}

		pszOutput[nWrite++] = *p++;
	}

	pszOutput[nWrite] = '\0';
}

//=============================================================================
// 4. point_entity_finder (ported from Mapbase with x64 datamap audit fixes)
//=============================================================================
enum EntFinderMethod_t : int32
{
	ENT_FIND_METHOD_NEAREST  = 0,
	ENT_FIND_METHOD_FARTHEST = 1,
	ENT_FIND_METHOD_RANDOM   = 2,
};

class CPointEntityFinder : public CBaseEntity
{
	DECLARE_CLASS( CPointEntityFinder, CBaseEntity );
	DECLARE_DATADESC();

public:
	virtual void Activate( void ) OVERRIDE;

private:
	bool ShouldSkipEntity( CBaseEntity *pEntity ) const;
	void FindEntity( void );
	void FindByDistance( void );
	void FindByRandom( void );

	void InputFindEntity( inputdata_t &inputdata );

	EHANDLE                    m_hEntity;
	string_t                   m_iFilterName;
	CHandle<class CBaseFilter> m_hFilter;
	string_t                   m_iRefName;
	EHANDLE                    m_hReference;
	int32                      m_FindMethod;

	COutputEvent   m_OnFoundEntity;
	COutputEHANDLE m_OutFoundEntity;
	COutputEvent   m_OnNotFound;
};

LINK_ENTITY_TO_CLASS( point_entity_finder, CPointEntityFinder );

BEGIN_DATADESC( CPointEntityFinder )
	DEFINE_FIELD(    m_hEntity,     FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_FindMethod,  FIELD_INTEGER, "method" ),
	DEFINE_KEYFIELD( m_iFilterName, FIELD_STRING,  "filtername" ),
	DEFINE_FIELD(    m_hFilter,     FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_iRefName,    FIELD_STRING,  "referencename" ),
	DEFINE_FIELD(    m_hReference,  FIELD_EHANDLE ),

	DEFINE_OUTPUT( m_OnFoundEntity,  "OnFoundEntity" ),
	DEFINE_OUTPUT( m_OutFoundEntity, "OutFoundEntity" ),
	DEFINE_OUTPUT( m_OnNotFound,     "OnNotFound" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "FindEntity", InputFindEntity ),
END_DATADESC()

void CPointEntityFinder::Activate( void )
{
	if ( m_iFilterName != NULL_STRING )
	{
		m_hFilter = dynamic_cast<CBaseFilter *>( gEntList.FindEntityByName( NULL, m_iFilterName ) );
	}

	BaseClass::Activate();
}

bool CPointEntityFinder::ShouldSkipEntity( CBaseEntity *pEntity ) const
{
	if ( !pEntity || pEntity == this )
		return true;

	const char *pszClass = STRING( pEntity->m_iClassname );
	if ( FStrEq( pszClass, "worldspawn" )
		|| FStrEq( pszClass, "soundent" )
		|| FStrEq( pszClass, "player_manager" )
		|| FStrEq( pszClass, "bodyque" )
		|| FStrEq( pszClass, "ai_network" ) )
	{
		return true;
	}

	return false;
}

void CPointEntityFinder::FindEntity( void )
{
	if ( m_iRefName != NULL_STRING )
	{
		m_hReference = gEntList.FindEntityByName( NULL, m_iRefName );
	}

	switch ( m_FindMethod )
	{
	case ENT_FIND_METHOD_NEAREST:
	case ENT_FIND_METHOD_FARTHEST:
		FindByDistance();
		break;
	case ENT_FIND_METHOD_RANDOM:
		FindByRandom();
		break;
	default:
		m_hEntity = NULL;
		break;
	}
}

void CPointEntityFinder::FindByDistance( void )
{
	m_hEntity = NULL;
	CBaseFilter *pFilter = m_hFilter.Get();
	const Vector vecStart = m_hReference.Get() ? m_hReference->GetAbsOrigin() : GetAbsOrigin();

	float flBestDist = 0.0f;
	for ( CBaseEntity *pEntity = gEntList.FirstEnt(); pEntity != NULL; pEntity = gEntList.NextEnt( pEntity ) )
	{
		if ( ShouldSkipEntity( pEntity ) )
			continue;

		if ( pFilter && !pFilter->PassesFilter( this, pEntity ) )
			continue;

		const float flNewDist = ( pEntity->GetAbsOrigin() - vecStart ).LengthSqr();
		if ( m_hEntity == NULL )
		{
			m_hEntity  = pEntity;
			flBestDist = flNewDist;
			continue;
		}

		if ( m_FindMethod == ENT_FIND_METHOD_NEAREST && flNewDist < flBestDist )
		{
			m_hEntity  = pEntity;
			flBestDist = flNewDist;
		}
		else if ( m_FindMethod == ENT_FIND_METHOD_FARTHEST && flNewDist > flBestDist )
		{
			m_hEntity  = pEntity;
			flBestDist = flNewDist;
		}
	}
}

void CPointEntityFinder::FindByRandom( void )
{
	m_hEntity = NULL;
	CBaseFilter *pFilter = m_hFilter.Get();
	CUtlVector<EHANDLE> vecValidEnts;

	for ( CBaseEntity *pEntity = gEntList.FirstEnt(); pEntity != NULL; pEntity = gEntList.NextEnt( pEntity ) )
	{
		if ( ShouldSkipEntity( pEntity ) )
			continue;

		if ( !pFilter || pFilter->PassesFilter( this, pEntity ) )
		{
			vecValidEnts.AddToTail( EHANDLE( pEntity ) );
		}
	}

	if ( vecValidEnts.Count() > 0 )
	{
		m_hEntity = vecValidEnts[RandomInt( 0, vecValidEnts.Count() - 1 )];
	}
}

void CPointEntityFinder::InputFindEntity( inputdata_t &inputdata )
{
	if ( !hl2ce::GetConfig().UseLogicSuiteExtended() )
		return;

	FindEntity();

	if ( m_hEntity.Get() )
	{
		m_OnFoundEntity.FireOutput( inputdata.pActivator, m_hEntity.Get() );
		m_OutFoundEntity.Set( m_hEntity.Get(), inputdata.pActivator, this );
	}
	else
	{
		m_OnNotFound.FireOutput( inputdata.pActivator, this );
	}
}
