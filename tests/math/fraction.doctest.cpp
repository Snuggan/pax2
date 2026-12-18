//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#include <pax/math/rational.hpp>
#include <pax/doctest.hpp>
#include <cmath>


namespace pax::test {

	DOCTEST_TEST_CASE( "Rational basics" ) {
		static_assert( Rational{} 				==  Rational{ 0, 1 } );
		static_assert( Rational{ 2 } 			==  Rational{ 2, 1 } );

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
		static_assert(			Rational{ -2,  4 }.denum()	==  2 );
		static_assert(			Rational{ -2, -4 }.denum()	==  2 );
		static_assert(			Rational{  2, -4 }.denum()	==  2 );
		static_assert(			Rational{ -2, -4 }.denum()	==  2 );
	}
	DOCTEST_TEST_CASE( "Rational cast" ) {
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

		static_assert( 			Rational{  15,  4 }.integral  ()	==  3 );
		static_assert( double(  Rational{  15,  4 }.fractional() ) 	==  0.75 );
		static_assert(			Rational{ -15,  4 }.integral  ()	== -3 );
		static_assert( double(  Rational{ -15,  4 }.fractional() ) 	==  0.75 );
		static_assert(			Rational{  15, -4 }.integral  ()	== -3 );
		static_assert( double(  Rational{  15, -4 }.fractional() ) 	==  0.75 );
		static_assert(			Rational{ -15, -4 }.integral  ()	==  3 );
		static_assert( double(  Rational{ -15, -4 }.fractional() ) 	==  0.75 );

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
	}
	DOCTEST_TEST_CASE( "Rational equality" ) {
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } == Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } == Rational{  16,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } != Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } != Rational{  16,  4 } );

		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } == 3.75 );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } == 3.85 ) );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } != 3.75 ) );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } != 3.85 );

		DOCTEST_FAST_CHECK_UNARY(    3.75 == Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY( !( 3.85 == Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY( !( 3.75 != Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY(    3.85 != Rational{  15,  4 } );
	}
	DOCTEST_TEST_CASE( "Rational comparison" ) {
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } <  Rational{  16,  4 } );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } <  Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } <  Rational{  14,  4 } ) );

		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } <= Rational{  16,  4 } );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } <= Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } <= Rational{  14,  4 } ) );

		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } >= Rational{  16,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } >= Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } >= Rational{  14,  4 } );

		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } >  Rational{  16,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } >  Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } >  Rational{  14,  4 } );

		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } <  4.00 );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } <  3.75 ) );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } <  3.50 ) );

		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } <= 4.00 );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } <= 3.75 );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } <= 3.50 ) );

		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } >= 4.00 ) );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } >= 3.75 );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } >= 3.50 );

		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } >  4.00 ) );
		DOCTEST_FAST_CHECK_UNARY( !( Rational{  15,  4 } >  3.75 ) );
		DOCTEST_FAST_CHECK_UNARY(    Rational{  15,  4 } >  3.50 );

		DOCTEST_FAST_CHECK_UNARY(    4.00 >  Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY( !( 3.75 >  Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY( !( 3.50 >  Rational{  15,  4 } ) );

		DOCTEST_FAST_CHECK_UNARY(    4.00 >= Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY(    3.75 >= Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY( !( 3.50 >= Rational{  15,  4 } ) );

		DOCTEST_FAST_CHECK_UNARY( !( 4.00 <= Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY(    3.75 <= Rational{  15,  4 } );
		DOCTEST_FAST_CHECK_UNARY(    3.50 <= Rational{  15,  4 } );

		DOCTEST_FAST_CHECK_UNARY( !( 4.00 <  Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY( !( 3.75 <  Rational{  15,  4 } ) );
		DOCTEST_FAST_CHECK_UNARY(    3.50 <  Rational{  15,  4 } );
	}
	DOCTEST_TEST_CASE( "Rational arithmetics" ) {
		static_assert( double(  Rational{  2,  4 } + Rational{  3,  2 } ) 	==  2 );
		static_assert( double(  Rational{  2,  4 } - Rational{  3,  2 } ) 	== -1 );
		static_assert( double(  Rational{  2,  4 } + Rational{  3, -2 } ) 	== -1 );
		static_assert( double(  Rational{  2,  4 } - Rational{ -3,  2 } ) 	==  2 );

		static_assert( double(  Rational{  2,  4 } * Rational{  3,  2 } ) 	==  0.75 );
		static_assert( double(  Rational{  2,  4 } / Rational{  3,  2 } ) 	==  1./3 );
		static_assert( double(  Rational{  2,  4 } * Rational{  3, -2 } ) 	== -0.75 );
		static_assert( double(  Rational{  2,  4 } / Rational{ -3,  2 } ) 	== -1./3 );

		static_assert( double(  Rational{  2,  4 } + 1 ) 	==  1.5 );
		static_assert( double(  Rational{  2,  4 } - 1 ) 	== -0.5 );
		static_assert( double(  Rational{  2,  4 } * 2 ) 	==  1   );
		static_assert( double(  Rational{  2,  4 } / 2 ) 	==  0.25 );

		static_assert( double(  1 + Rational{  2,  4 } ) 	==  1.5 );
		static_assert( double(  1 - Rational{  2,  4 } ) 	==  0.5 );
		static_assert( double(  2 * Rational{  2,  4 } ) 	==  1   );
		static_assert( double(  2 / Rational{  2,  4 } ) 	==  4   );
	}

}	// namespace pax::poly::test
