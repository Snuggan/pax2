//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#include <pax/math/fraction.hpp>
#include <pax/doctest.hpp>


namespace pax::test {

	DOCTEST_TEST_CASE( "Fraction" ) {
		static_assert( double(  Fraction{} ) 			==  0 );
		static_assert( double(  Fraction{  2 } ) 		==  2 );
		static_assert( double(  Fraction{  2,  4 } ) 	==  0.5 );
		static_assert( double( +Fraction{  2,  4 } ) 	==  0.5 );
		static_assert( double( -Fraction{  2,  4 } ) 	== -0.5 );
		static_assert( double(  Fraction{ -2,  4 } ) 	== -0.5 );
		static_assert( double(  Fraction{ -2, -4 } ) 	==  0.5 );
		static_assert( double(  Fraction{  2, -4 } ) 	== -0.5 );
		static_assert( double(  Fraction{  6,  8 } ) 	==  6./8 );

		static_assert( double(  Fraction{  2,  4 } + Fraction{  3,  2 } ) 	==  2 );
		static_assert( double(  Fraction{  2,  4 } - Fraction{  3,  2 } ) 	== -1 );
		static_assert( double(  Fraction{  2,  4 } + Fraction{  3, -2 } ) 	== -1 );
		static_assert( double(  Fraction{  2,  4 } - Fraction{ -3,  2 } ) 	==  2 );

		static_assert( double(  Fraction{  2,  4 } * Fraction{  3,  2 } ) 	==  0.75 );
		static_assert( double(  Fraction{  2,  4 } / Fraction{  3,  2 } ) 	==  1./3 );
		static_assert( double(  Fraction{  2,  4 } * Fraction{  3, -2 } ) 	== -0.75 );
		static_assert( double(  Fraction{  2,  4 } / Fraction{ -3,  2 } ) 	== -1./3 );

		static_assert( double(  Fraction{  2,  4 } + 1 ) 	==  1.5 );
		static_assert( double(  Fraction{  2,  4 } - 1 ) 	== -0.5 );
		static_assert( double(  Fraction{  2,  4 } * 2 ) 	==  1   );
		static_assert( double(  Fraction{  2,  4 } / 2 ) 	==  0.25 );

		static_assert( double(  1 + Fraction{  2,  4 } ) 	==  1.5 );
		static_assert( double(  1 - Fraction{  2,  4 } ) 	==  0.5 );
		static_assert( double(  2 * Fraction{  2,  4 } ) 	==  1   );
		static_assert( double(  2 / Fraction{  2,  4 } ) 	==  4   );
	}

}	// namespace pax::poly::test
