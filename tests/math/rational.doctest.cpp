//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#define  PAX_RATIONAL_FLOATING_POINT_ARITHMETICS
#include <pax/math/rational.hpp>
#undef   PAX_RATIONAL_FLOATING_POINT_ARITHMETICS

#include <pax/doctest.hpp>
#include <cmath>		// std::trunc, std::round, ...


namespace pax::test {

	DOCTEST_TEST_CASE( "Rational ideas" ) {
	}
	DOCTEST_TEST_CASE( "Rational basics" ) {
		{	// Test the limits
			constexpr auto rat_min	  = std::numeric_limits< Rational::value_type >::lowest();
			constexpr auto rat_max	  = std::numeric_limits< Rational::value_type >::max();

			static_assert( Rational{ rat_min, rat_min }.num()		==  1 );
			static_assert( Rational{ rat_min, rat_min }.denom()		==  1 );
			static_assert( Rational{ rat_min, rat_max }.num()		==  rat_min );
			static_assert( Rational{ rat_min, rat_max }.denom()		==  rat_max );
			static_assert( Rational{ rat_max, rat_min+1 }.num()		== -1 );
			static_assert( Rational{ rat_max, rat_min+1 }.denom()	==  1 );
			static_assert( Rational{ rat_max-1, rat_min+1 }.num()	== -( rat_max-1 ) );
			static_assert( Rational{ rat_max-1, rat_min+1 }.denom()	== -( rat_min+1 ) );
			static_assert( Rational{ rat_max, rat_max }.num()		==  1 );
			static_assert( Rational{ rat_max, rat_max }.denom()		==  1 );
			
			// It is not possible to store abs( rat_min ) as signed...
			// DOCTEST_FAST_CHECK_GT( Rational{ rat_min, -1 }.num()		,  ??? );
			DOCTEST_FAST_CHECK_EQ( Rational{ rat_min, -1 }.denom()		,  1 );
			// DOCTEST_FAST_CHECK_LT( Rational{ rat_max, rat_min }.num()	,  ??? );
			// DOCTEST_FAST_CHECK_EQ( Rational{ rat_max, rat_min }.denom()	, -rat_min );

			static_assert( Rational{ 0, rat_max }.num()		==  0 );
			static_assert( Rational{ 0, rat_max }.denom()	==  1 );
			static_assert( Rational{ 0, rat_min }.num()		==  0 );
			static_assert( Rational{ 0, rat_min }.denom()	==  1 );
		}

		static_assert( Rational{} 				==  Rational{ 0, 1 } );
		static_assert( Rational{ 2 } 			==  Rational{ 2, 1 } );
		static_assert( Rational{ 0, -2 }.num()	==  0 );
		static_assert( Rational{ 0, -2 }.denom()==  1 );
		
		static_assert( double(  Rational{} ) 				==  0 );
		static_assert( double(  Rational{  2 } ) 			==  2 );
		static_assert( double(  Rational{  2,  4 } ) 		==  0.5 );
		static_assert( double( +Rational{  2,  4 } ) 		==  0.5 );
		static_assert( double( -Rational{  2,  4 } ) 		== -0.5 );
		static_assert( double(  Rational{ -2,  4 } ) 		== -0.5 );
		static_assert( double(  Rational{ -2, -4 } ) 		==  0.5 );
		static_assert( double(  Rational{  2, -4 } ) 		== -0.5 );
		static_assert( double(  Rational{  6,  8 } ) 		==  6./8 );

		static_assert(			Rational{ -2,  4 }.num() 	== -1 );
		static_assert(			Rational{ -2, -4 }.num() 	==  1 );
		static_assert(			Rational{  2, -4 }.num() 	== -1 );
		static_assert(			Rational{ -2, -4 }.num() 	==  1 );
		static_assert(			Rational{ -2,  4 }.denom()	==  2 );
		static_assert(			Rational{ -2, -4 }.denom()	==  2 );
		static_assert(			Rational{  2, -4 }.denom()	==  2 );
		static_assert(			Rational{ -2, -4 }.denom()	==  2 );
	}
	DOCTEST_TEST_CASE( "Rational cast" ) {
		// std::trunc, std::floor, std::ceil, std::round are not yet constexpr.
		DOCTEST_FAST_CHECK_EQ( trunc( Rational{  15,  4 } ), std::trunc(  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( trunc( Rational{ -15,  4 } ), std::trunc( -15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( floor( Rational{  15,  4 } ), std::floor(  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( floor( Rational{ -15,  4 } ), std::floor( -15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( ceil ( Rational{  15,  4 } ), std::ceil (  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( ceil ( Rational{ -15,  4 } ), std::ceil ( -15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{  13,  4 } ), std::round(  13.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{ -13,  4 } ), std::round( -13.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{  14,  4 } ), std::round(  14.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{ -14,  4 } ), std::round( -14.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{  15,  4 } ), std::round(  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{ -15,  4 } ), std::round( -15.0 / 4 ) );

		static_assert( 			trunc( Rational{  15,  4 } )		==  3 );
		static_assert( double(  Rational{  15,  4 }.fraction() ) 	==  0.75 );
		static_assert(			trunc( Rational{ -15,  4 } )		== -3 );
		static_assert( double(  Rational{ -15,  4 }.fraction() ) 	==  0.75 );
		static_assert(			trunc( Rational{  15, -4 } )		== -3 );
		static_assert( double(  Rational{  15, -4 }.fraction() ) 	==  0.75 );
		static_assert(			trunc( Rational{ -15, -4 } )		==  3 );
		static_assert( double(  Rational{ -15, -4 }.fraction() ) 	==  0.75 );

		DOCTEST_FAST_CHECK_EQ( trunc( Rational{  16,  4 } ), std::trunc(  16.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( trunc( Rational{  15,  4 } ), std::trunc(  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( trunc( Rational{ -15,  4 } ), std::trunc( -15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( floor( Rational{  16,  4 } ), std::floor(  16.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( floor( Rational{  15,  4 } ), std::floor(  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( floor( Rational{ -15,  4 } ), std::floor( -15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( ceil ( Rational{  16,  4 } ), std::ceil (  16.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( ceil ( Rational{  15,  4 } ), std::ceil (  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( ceil ( Rational{ -15,  4 } ), std::ceil ( -15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{  16,  4 } ), std::round(  16.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{  13,  4 } ), std::round(  13.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{ -13,  4 } ), std::round( -13.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{  14,  4 } ), std::round(  14.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{ -14,  4 } ), std::round( -14.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{  15,  4 } ), std::round(  15.0 / 4 ) );
		DOCTEST_FAST_CHECK_EQ( round( Rational{ -15,  4 } ), std::round( -15.0 / 4 ) );
	}
	DOCTEST_TEST_CASE( "Rational comparison" ) {
		static_assert(	  Rational{  15,  4 } == Rational{  15,  4 } );
		static_assert( !( Rational{  15,  4 } == Rational{  16,  4 } ) );
		static_assert( !( Rational{  15,  4 } != Rational{  15,  4 } ) );
		static_assert(	  Rational{  15,  4 } != Rational{  16,  4 } );

		static_assert(	  Rational{  15,  3 } == 5 );
		static_assert( !( Rational{  15,  3 } == 4 ) );
		static_assert( !( Rational{  15,  3 } != 5 ) );
		static_assert(	  Rational{  15,  3 } != 4 );

		static_assert(	  5 == Rational{  15,  3 } );
		static_assert( !( 4 == Rational{  15,  3 } ) );
		static_assert( !( 5 != Rational{  15,  3 } ) );
		static_assert(	  4 != Rational{  15,  3 } );

		static_assert(	  Rational{  15,  4 } == 3.75 );
		static_assert( !( Rational{  15,  4 } == 3.85 ) );
		static_assert( !( Rational{  15,  4 } != 3.75 ) );
		static_assert(    Rational{  15,  4 } != 3.85 );

		static_assert(	  3.75 == Rational{  15,  4 } );
		static_assert( !( 3.85 == Rational{  15,  4 } ) );
		static_assert( !( 3.75 != Rational{  15,  4 } ) );
		static_assert(	  3.85 != Rational{  15,  4 } );

		static_assert(	  Rational{  15,  4 } <  Rational{  16,  4 } );
		static_assert( !( Rational{  15,  4 } <  Rational{  15,  4 } ) );
		static_assert( !( Rational{  15,  4 } <  Rational{  14,  4 } ) );

		static_assert(	  Rational{  15,  4 } <= Rational{  16,  4 } );
		static_assert(	  Rational{  15,  4 } <= Rational{  15,  4 } );
		static_assert( !( Rational{  15,  4 } <= Rational{  14,  4 } ) );

		static_assert( !( Rational{  15,  4 } >= Rational{  16,  4 } ) );
		static_assert(	  Rational{  15,  4 } >= Rational{  15,  4 } );
		static_assert(	  Rational{  15,  4 } >= Rational{  14,  4 } );

		static_assert( !( Rational{  15,  4 } >  Rational{  16,  4 } ) );
		static_assert( !( Rational{  15,  4 } >  Rational{  15,  4 } ) );
		static_assert(	  Rational{  15,  4 } >  Rational{  14,  4 } );

		static_assert(	  Rational{  15,  3 } <  6 );
		static_assert( !( Rational{  15,  3 } <  5 ) );
		static_assert( !( Rational{  15,  3 } <  4 ) );

		static_assert(	  Rational{  15,  3 } <= 6 );
		static_assert(	  Rational{  15,  3 } <= 5 );
		static_assert( !( Rational{  15,  3 } <= 4 ) );

		static_assert( !( Rational{  15,  3 } >= 6 ) );
		static_assert(	  Rational{  15,  3 } >= 5 );
		static_assert(	  Rational{  15,  3 } >= 4 );

		static_assert( !( Rational{  15,  3 } >  6 ) );
		static_assert( !( Rational{  15,  3 } >  5 ) );
		static_assert(	  Rational{  15,  3 } >  4 );

		static_assert(	  6 >  Rational{  15,  3 } );
		static_assert( !( 5 >  Rational{  15,  3 } ) );
		static_assert( !( 4 >  Rational{  15,  3 } ) );

		static_assert(	  6 >= Rational{  15,  3 } );
		static_assert(	  5 >= Rational{  15,  3 } );
		static_assert( !( 4 >= Rational{  15,  3 } ) );

		static_assert( !( 6 <= Rational{  15,  3 } ) );
		static_assert(	  5 <= Rational{  15,  3 } );
		static_assert(	  4 <= Rational{  15,  3 } );

		static_assert( !( 6 <  Rational{  15,  3 } ) );
		static_assert( !( 5 <  Rational{  15,  3 } ) );
		static_assert(	  4 <  Rational{  15,  3 } );

		static_assert(	  Rational{  15,  4 } <  4.00 );
		static_assert( !( Rational{  15,  4 } <  3.75 ) );
		static_assert( !( Rational{  15,  4 } <  3.50 ) );

		static_assert(	  Rational{  15,  4 } <= 4.00 );
		static_assert(	  Rational{  15,  4 } <= 3.75 );
		static_assert( !( Rational{  15,  4 } <= 3.50 ) );

		static_assert( !( Rational{  15,  4 } >= 4.00 ) );
		static_assert(	  Rational{  15,  4 } >= 3.75 );
		static_assert(	  Rational{  15,  4 } >= 3.50 );

		static_assert( !( Rational{  15,  4 } >  4.00 ) );
		static_assert( !( Rational{  15,  4 } >  3.75 ) );
		static_assert(	  Rational{  15,  4 } >  3.50 );

		static_assert(	  4.00 >  Rational{  15,  4 } );
		static_assert( !( 3.75 >  Rational{  15,  4 } ) );
		static_assert( !( 3.50 >  Rational{  15,  4 } ) );

		static_assert(	  4.00 >= Rational{  15,  4 } );
		static_assert(	  3.75 >= Rational{  15,  4 } );
		static_assert( !( 3.50 >= Rational{  15,  4 } ) );

		static_assert( !( 4.00 <= Rational{  15,  4 } ) );
		static_assert(	  3.75 <= Rational{  15,  4 } );
		static_assert(	  3.50 <= Rational{  15,  4 } );

		static_assert( !( 4.00 <  Rational{  15,  4 } ) );
		static_assert( !( 3.75 <  Rational{  15,  4 } ) );
		static_assert(	  3.50 <  Rational{  15,  4 } );
		
		static_assert( max( Rational{ 5, 7 }, Rational{ 5, 8 } ) == Rational{ 5, 7 } );
		static_assert( min( Rational{ 5, 7 }, Rational{ 5, 8 } ) == Rational{ 5, 8 } );
		static_assert( dim( Rational{ 6, 7 }, Rational{ 5, 7 } ) == Rational{ 1, 7 } );
		static_assert( dim( Rational{ 5, 7 }, Rational{ 6, 7 } ) == Rational{} );
	}
	DOCTEST_TEST_CASE( "Rational arithmetics" ) {
		using R = Rational;

		static_assert( ++R{  2,  4 } == R{  3,  2 } );
		static_assert( --R{  2,  4 } == R{ -1,  2 } );
		static_assert( R{  2,  4 }++ == R{  1,  2 } );
		static_assert( R{  2,  4 }-- == R{  1,  2 } );

		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } += R{  3,  2 },  2    );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } -= R{  3,  2 }, -1    );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } *= R{  3,  2 },  0.75 );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } /= R{  3,  2 },  1./3 );
		DOCTEST_FAST_CHECK_EQ( R{ 17,  3 } %= R{  3,  5 }, R{ 4, 9 } );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } *= R{  3, -2 }, -0.75 );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } /= R{ -3,  2 }, -1./3 );

		static_assert( R{  2,  4 } +  R{  3,  2 } 	==	 2    );
		static_assert( R{  2,  4 } -  R{  3,  2 } 	==	-1    );
		static_assert( R{  2,  4 } *  R{  3,  2 } 	==	 0.75 );
		static_assert( R{  2,  4 } /  R{  3,  2 } 	==	 1./3 );
		static_assert( R{ 17,  3 } %  R{  3,  5 } 	==	R{ 4, 9 } );
		static_assert( R{  2,  4 } *  R{  3, -2 } 	==	-0.75 );
		static_assert( R{  2,  4 } /  R{ -3,  2 } 	==	-1./3 );

		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } += 1,		 1.5 );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } -= 1,		-0.5 );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } *= 2,		 1   );
		DOCTEST_FAST_CHECK_EQ( R{  2,  4 } /= 2,		 0.25 );
		DOCTEST_FAST_CHECK_EQ( R{ 17,  3 } %= 2,		R{ 5, 6 } );

		static_assert( R{  2,  4 } + 1			 	==  1.5 );
		static_assert( R{  2,  4 } - 1			 	== -0.5 );
		static_assert( R{  2,  4 } * 2			 	==  1   );
		static_assert( R{  2,  4 } / 2			 	==  0.25 );
		static_assert( R{ 17,  3 } % 2			 	==  R{ 5, 6 } );

		static_assert( 1 + R{  2,  4 }			 	==  1.5 );
		static_assert( 1 - R{  2,  4 }			 	==  0.5 );
		static_assert( 2 * R{  2,  4 }			 	==  1   );
		static_assert( 2 / R{  2,  4 }			 	==  4   );
		static_assert( 2 % R{ 17,  3 }			 	==  R{ 6, 17 } );

		static_assert( R{ -7, 4 }.invert()		 	== R{ -4, 7 }   );
		static_assert( R{  7, 4 } / -1			 	== R{ -7, 4 }   );
		static_assert( R{ -7, 4 } / -1			 	== R{  7, 4 }   );
		static_assert(  1 / R{ -7, 4 }				== R{ -4, 7 }   );
		static_assert( -1 / R{ -7, 4 }				== R{  4, 7 }   );
		static_assert( -1 / R{  7, 4 }				== R{ -4, 7 }   );
		static_assert(  R{  1 } / R{ -7, 4 }		== R{ -4, 7 }   );
		static_assert(  R{ -1 } / R{ -7, 4 }		== R{  4, 7 }   );

		static_assert( pow( R{ 3, 2 }, -3 )			== R{	 8,	27 } );
		static_assert( pow( R{ 3, 2 },  0 )			== R{	 1,	 1 } );
		static_assert( pow( R{ 3, 2 },  1 )			== R{	 3,	 2 } );
		static_assert( pow( R{ 3, 2 },  2 )			== R{	 9,	 4 } );
		static_assert( pow( R{ 3, 2 },  3 )			== R{	27,	 8 } );
		static_assert( pow( R{ 3, 2 },  4 )			== R{	81,	16 } );
		static_assert( pow( R{ 3, 2 },  5 )			== R{   243,	32 } );
		static_assert( pow( R{ 3, 2 },  8 )			== R{  6561,   256 } );
		static_assert( pow( R{ 3, 2 }, 12 )			== R{ 531441, 4096 } );

#		if defined( PAX_RATIONAL_FLOATING_POINT_ARITHMETICS )
			static_assert( Rational{ 1, 4 } + 1.0 == 0.25 + 1.00 );
			static_assert( Rational{ 1, 4 } - 1.0 == 0.25 - 1.00 );
			static_assert( Rational{ 1, 4 } * 1.0 == 0.25 * 1.00 );
			static_assert( Rational{ 1, 4 } / 1.0 == 0.25 / 1.00 );
			static_assert( 1.0 + Rational{ 1, 4 } == 1.00 + 0.25 );
			static_assert( 1.0 - Rational{ 1, 4 } == 1.00 - 0.25 );
			static_assert( 1.0 * Rational{ 1, 4 } == 1.00 * 0.25 );
			static_assert( 1.0 / Rational{ 1, 4 } == 1.00 / 0.25 );
#		endif
	}
	DOCTEST_TEST_CASE( "Rational output" ) {
		DOCTEST_FAST_CHECK_EQ( std::format( "{}", Rational{  8 } ),		"8" );
		DOCTEST_FAST_CHECK_EQ( std::format( "{}", Rational{ -8 } ),		"-8" );
		DOCTEST_FAST_CHECK_EQ( std::format( "{}", Rational{  8, 6 } ),  "(4/3)" );
		DOCTEST_FAST_CHECK_EQ( std::format( "{}", Rational{ -8, 6 } ),	"(-4/3)" );
	}
	DOCTEST_TEST_CASE( "Rational float2rational" ) {
		DOCTEST_FAST_CHECK_EQ( float2rational( 0.0 ), Rational{  0,  1 } );
		DOCTEST_FAST_CHECK_EQ( float2rational( 0.5 ), Rational{  1,  2 } );
		DOCTEST_FAST_CHECK_EQ( float2rational(-0.5 ), Rational{ -1,  2 } );
		DOCTEST_FAST_CHECK_EQ( float2rational( 0.000'01, 10'00'000 ), Rational{  1, 100'000 } );
		DOCTEST_FAST_CHECK_EQ( float2rational(-0.000'01, 10'00'000 ), Rational{ -1, 100'000 } );
	}

}	// namespace pax::test
