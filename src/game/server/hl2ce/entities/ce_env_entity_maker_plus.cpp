//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: env_entity_maker+ post-spawn KeyValue and output injection helpers.
//
//          Gated at runtime by ce_config.h: ce_env_entity_maker_plus (bool)
//
//=============================================================================//

#include "cbase.h"
#include "ce_env_entity_maker_plus.h"
#include "ce_config.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace hl2ce
{

static void TrimWhitespaceInPlace( char *pszStr )
{
	if ( !pszStr || !pszStr[0] )
		return;

	char *pStart = pszStr;
	while ( *pStart && isspace( static_cast<unsigned char>( *pStart ) ) )
		++pStart;

	if ( pStart != pszStr )
	{
		V_memmove( pszStr, pStart, V_strlen( pStart ) + 1 );
	}

	intp nLen = static_cast<intp>( V_strlen( pszStr ) );
	while ( nLen > 0 && isspace( static_cast<unsigned char>( pszStr[nLen - 1] ) ) )
	{
		pszStr[--nLen] = '\0';
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parse semicolon-delimited "key=value" or "key value" entries and
//          apply each via CBaseEntity::KeyValue().
//-----------------------------------------------------------------------------
void ApplyPostSpawnKeyValues( CUtlVector<CBaseEntity *> &vecSpawned, const char *pszKeyValuesSpec )
{
	if ( !GetConfig().UseEnvEntityMakerPlus() )
		return;

	if ( !pszKeyValuesSpec || !pszKeyValuesSpec[0] || vecSpawned.Count() == 0 )
		return;

	const char *pCursor = pszKeyValuesSpec;
	while ( *pCursor )
	{
		const char *pSemi = V_strchr( pCursor, ';' );
		const intp nEntryLen = pSemi ? static_cast<intp>( pSemi - pCursor ) : static_cast<intp>( V_strlen( pCursor ) );

		if ( nEntryLen > 0 )
		{
			char szEntry[256];
			const intp nCopy = MIN( nEntryLen, static_cast<intp>( sizeof( szEntry ) - 1 ) );
			V_memcpy( szEntry, pCursor, static_cast<size_t>( nCopy ) );
			szEntry[nCopy] = '\0';
			TrimWhitespaceInPlace( szEntry );

			if ( szEntry[0] )
			{
				char *pSep = V_strchr( szEntry, '=' );
				if ( !pSep )
				{
					pSep = V_strchr( szEntry, ' ' );
				}

				if ( pSep )
				{
					*pSep = '\0';
					char *pszKey = szEntry;
					char *pszVal = pSep + 1;
					TrimWhitespaceInPlace( pszKey );
					TrimWhitespaceInPlace( pszVal );

					if ( pszKey[0] )
					{
						for ( int i = 0; i < vecSpawned.Count(); ++i )
						{
							CBaseEntity *pEnt = vecSpawned[i];
							if ( pEnt )
							{
								pEnt->KeyValue( pszKey, pszVal );
							}
						}
					}
				}
			}
		}

		if ( !pSemi )
			break;
		pCursor = pSemi + 1;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parse semicolon-delimited "OutputName EventAction" entries and
//          wire outputs on each spawned entity via CBaseEntity::KeyValue().
//-----------------------------------------------------------------------------
void ApplyPostSpawnOutputs( CUtlVector<CBaseEntity *> &vecSpawned, const char *pszOutputsSpec )
{
	if ( !GetConfig().UseEnvEntityMakerPlus() )
		return;

	if ( !pszOutputsSpec || !pszOutputsSpec[0] || vecSpawned.Count() == 0 )
		return;

	const char *pCursor = pszOutputsSpec;
	while ( *pCursor )
	{
		const char *pSemi = V_strchr( pCursor, ';' );
		const intp nEntryLen = pSemi ? static_cast<intp>( pSemi - pCursor ) : static_cast<intp>( V_strlen( pCursor ) );

		if ( nEntryLen > 0 )
		{
			char szEntry[512];
			const intp nCopy = MIN( nEntryLen, static_cast<intp>( sizeof( szEntry ) - 1 ) );
			V_memcpy( szEntry, pCursor, static_cast<size_t>( nCopy ) );
			szEntry[nCopy] = '\0';
			TrimWhitespaceInPlace( szEntry );

			if ( szEntry[0] )
			{
				// Format: "OnUser1 target,Input,Param,0,-1" or "OnUser1=target,Input,Param,0,-1"
				char *pSep = V_strchr( szEntry, '=' );
				if ( !pSep )
				{
					pSep = V_strchr( szEntry, ' ' );
				}

				if ( pSep )
				{
					*pSep = '\0';
					char *pszOutputName = szEntry;
					char *pszActionData = pSep + 1;
					TrimWhitespaceInPlace( pszOutputName );
					TrimWhitespaceInPlace( pszActionData );

					if ( pszOutputName[0] && pszActionData[0] )
					{
						for ( int i = 0; i < vecSpawned.Count(); ++i )
						{
							CBaseEntity *pEnt = vecSpawned[i];
							if ( pEnt )
							{
								pEnt->KeyValue( pszOutputName, pszActionData );
							}
						}
					}
				}
			}
		}

		if ( !pSemi )
			break;
		pCursor = pSemi + 1;
	}
}

} // namespace hl2ce
