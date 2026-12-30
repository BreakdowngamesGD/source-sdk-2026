//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Hook registry and script_hook dispatcher for HL2:CE Squirrel VScript.
//
//=============================================================================//

IncludeScript( "hl2ce/ce_stdlib.nut" );

if ( !("HL2CE_Hooks" in getroottable()) )
{
	::HL2CE_Hooks <-
	{
		_listeners = {},

		function Register( hookName, fnCallback )
		{
			if ( hookName == null || hookName == "" || typeof fnCallback != "function" )
				return false;

			if ( !(hookName in _listeners) )
			{
				_listeners[hookName] <- [];
				if ( "CE_ListenHook" in getroottable() )
					::CE_ListenHook( hookName );
			}

			_listeners[hookName].append( fnCallback );
			return true;
		},

		function Dispatch( hookName, params )
		{
			if ( !(hookName in _listeners) )
				return 0;

			local count = 0;
			foreach ( fn in _listeners[hookName] )
			{
				fn( params );
				count++;
			}
			return count;
		},

		function Fire( hookName, params = {} )
		{
			Dispatch( hookName, params );
			if ( "CE_FireScriptHook" in getroottable() )
				return ::CE_FireScriptHook( hookName, params );
			return true;
		},

		function Clear( hookName = null )
		{
			if ( hookName == null )
				_listeners.clear();
			else if ( hookName in _listeners )
				delete _listeners[hookName];
		}
	};
}
