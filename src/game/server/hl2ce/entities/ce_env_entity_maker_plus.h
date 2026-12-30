//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: env_entity_maker+ helper interface for post-spawn KeyValue/output
//          injection and blocked-hull failure diagnostics.
//
//          Gated at runtime by ce_config.h: ce_env_entity_maker_plus (bool)
//
//=============================================================================//

#ifndef HL2CE_CE_ENV_ENTITY_MAKER_PLUS_H
#define HL2CE_CE_ENV_ENTITY_MAKER_PLUS_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"

class CBaseEntity;

namespace hl2ce
{

// Applies semicolon-separated "key=value" (or "key value") pairs to spawned entities.
void ApplyPostSpawnKeyValues( CUtlVector<CBaseEntity *> &vecSpawned, const char *pszKeyValuesSpec );

// Applies semicolon-separated "OutputName ActionData" entries to spawned entities
// (e.g. "OnUser1 target,Trigger,,0,-1").
void ApplyPostSpawnOutputs( CUtlVector<CBaseEntity *> &vecSpawned, const char *pszOutputsSpec );

} // namespace hl2ce

#endif // HL2CE_CE_ENV_ENTITY_MAKER_PLUS_H
