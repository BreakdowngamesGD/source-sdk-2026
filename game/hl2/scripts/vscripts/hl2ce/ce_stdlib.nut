//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Core x64-safe Squirrel standard library for HL2:CE VScript.
//          Compatible with the 2025 Source SDK 2013 MP x64 Squirrel VM.
//
//=============================================================================//

if ( !("HL2CE_Stdlib" in getroottable()) )
{
	::HL2CE_Stdlib <-
	{
		VERSION = "1.0.0-x64",

		function IsValidEnt( hEnt )
		{
			if ( hEnt == null )
				return false;
			if ( "CE_IsValidEnt" in getroottable() )
				return ::CE_IsValidEnt( hEnt );
			return hEnt.IsValid();
		},

		function IsValidHandle( hScript )
		{
			if ( hScript == null )
				return false;
			if ( "CE_IsValidHandle" in getroottable() )
				return ::CE_IsValidHandle( hScript );
			return true;
		},

		function Log( msg )
		{
			printl( "[HL2:CE VScript] " + msg );
		},

		function TableGetOrDefault( tbl, key, defaultVal )
		{
			if ( tbl != null && (key in tbl) )
				return tbl[key];
			return defaultVal;
		},

		function ArrayContains( arr, value )
		{
			if ( arr == null )
				return false;
			foreach ( item in arr )
			{
				if ( item == value )
					return true;
			}
			return false;
		},

		function SetPersistent( key, val )
		{
			if ( typeof val == "string" )
			{
				::CE_SetPersistentString( key, val );
			}
			else if ( typeof val == "integer" || typeof val == "float" )
			{
				::CE_SetPersistentFloat( key, val.tofloat() );
			}
			if ( "CE_Persistent" in getroottable() && ::CE_Persistent != null )
			{
				::CE_Persistent[key] <- val;
			}
		},

		function GetPersistentString( key, defaultVal = "" )
		{
			return ::CE_GetPersistentString( key, defaultVal );
		},

		function GetPersistentFloat( key, defaultVal = 0.0 )
		{
			return ::CE_GetPersistentFloat( key, defaultVal );
		}
	};
}
