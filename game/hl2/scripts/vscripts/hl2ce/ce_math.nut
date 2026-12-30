//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Pure Squirrel + x64 CE_* vector, angle, and scalar math utilities.
//
//=============================================================================//

if ( !("HL2CE_Math" in getroottable()) )
{
	::HL2CE_Math <-
	{
		function Clamp( val, lo, hi )
		{
			if ( "CE_ClampFloat" in getroottable() )
				return ::CE_ClampFloat( val.tofloat(), lo.tofloat(), hi.tofloat() );
			if ( val < lo ) return lo;
			if ( val > hi ) return hi;
			return val;
		},

		function Lerp( a, b, t )
		{
			return a + (b - a) * t;
		},

		function RemapValClamped( val, inMin, inMax, outMin, outMax )
		{
			if ( inMax == inMin )
				return outMin;
			local t = Clamp( (val - inMin).tofloat() / (inMax - inMin).tofloat(), 0.0, 1.0 );
			return Lerp( outMin, outMax, t );
		},

		function SmoothStep( edge0, edge1, x )
		{
			local t = RemapValClamped( x, edge0, edge1, 0.0, 1.0 );
			return t * t * (3.0 - 2.0 * t);
		},

		function VectorLerp( vecA, vecB, t )
		{
			if ( "CE_VectorLerp" in getroottable() )
				return ::CE_VectorLerp( vecA, vecB, t.tofloat() );
			return vecA + (vecB - vecA) * t;
		},

		function Forward( ang )
		{
			return ::CE_AngleForward( ang );
		},

		function Right( ang )
		{
			return ::CE_AngleRight( ang );
		},

		function Up( ang )
		{
			return ::CE_AngleUp( ang );
		},

		function VectorToAngles( dir )
		{
			return ::CE_VectorToAngles( dir );
		}
	};
}
