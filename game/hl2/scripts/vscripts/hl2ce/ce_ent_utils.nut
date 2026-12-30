//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Entity I/O, datamap/NetProp, ConVar, and Trace helper library
//          backed by HL2:CE's 64-bit safe VScript C++ wrappers.
//
//=============================================================================//

IncludeScript( "hl2ce/ce_stdlib.nut" );

if ( !("HL2CE_EntUtils" in getroottable()) )
{
	::HL2CE_EntUtils <-
	{
		function FireIO( hTarget, inputName, param = "", delay = 0.0, hActivator = null, hCaller = null )
		{
			if ( !::HL2CE_Stdlib.IsValidEnt( hTarget ) )
				return false;
			return ::CE_FireEntityIO( hTarget, inputName, param.tostring(), delay.tofloat(), hActivator, hCaller );
		},

		function FireIOByName( targetName, inputName, param = "", delay = 0.0, hActivator = null, hCaller = null )
		{
			if ( targetName == null || targetName == "" )
				return false;
			return ::CE_FireEntityIOByName( targetName, inputName, param.tostring(), delay.tofloat(), hActivator, hCaller );
		},

		function GetPropInt( hEnt, propName )
		{
			if ( !::HL2CE_Stdlib.IsValidEnt( hEnt ) )
				return 0;
			return ::CE_GetPropInt( hEnt, propName );
		},

		function SetPropInt( hEnt, propName, value )
		{
			if ( !::HL2CE_Stdlib.IsValidEnt( hEnt ) )
				return false;
			return ::CE_SetPropInt( hEnt, propName, value.tointeger() );
		},

		function GetPropFloat( hEnt, propName )
		{
			if ( !::HL2CE_Stdlib.IsValidEnt( hEnt ) )
				return 0.0;
			return ::CE_GetPropFloat( hEnt, propName );
		},

		function SetPropFloat( hEnt, propName, value )
		{
			if ( !::HL2CE_Stdlib.IsValidEnt( hEnt ) )
				return false;
			return ::CE_SetPropFloat( hEnt, propName, value.tofloat() );
		},

		function GetPropString( hEnt, propName )
		{
			if ( !::HL2CE_Stdlib.IsValidEnt( hEnt ) )
				return "";
			return ::CE_GetPropString( hEnt, propName );
		},

		function TraceQuick( vStart, vEnd, mask = 33570827, hIgnore = null )
		{
			return {
				fraction = ::CE_TraceLineFraction( vStart, vEnd, mask, hIgnore ),
				pos      = ::CE_TraceLineHitPos( vStart, vEnd, mask, hIgnore ),
				entity   = ::CE_TraceLineHitEnt( vStart, vEnd, mask, hIgnore )
			};
		}
	};
}
