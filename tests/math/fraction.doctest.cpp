//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#include <pax/math/fraction.hpp>
#include <pax/doctest.hpp>


namespace pax::test {

	DOCTEST_TEST_CASE( "Rational" ) {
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

		static_assert( double(  Rational{  2,  4 } + 1 ) 	==  1.5 );
		static_assert( double(  Rational{  2,  4 } - 1 ) 	== -0.5 );
		static_assert( double(  Rational{  2,  4 } * 2 ) 	==  1   );
		static_assert( double(  Rational{  2,  4 } / 2 ) 	==  0.25 );

		static_assert( double(  1 + Rational{  2,  4 } ) 	==  1.5 );
		static_assert( double(  1 - Rational{  2,  4 } ) 	==  0.5 );
		static_assert( double(  2 * Rational{  2,  4 } ) 	==  1   );
		static_assert( double(  2 / Rational{  2,  4 } ) 	==  4   );

		static_assert( 			Rational{  15,  4 }.integral  ()	 		==  3 );
		static_assert( double(  Rational{  15,  4 }.fractional() ) 			==  0.75 );
		static_assert(			Rational{ -15,  4 }.integral  ()	 		== -3 );
		static_assert( double(  Rational{ -15,  4 }.fractional() ) 			==  0.75 );
		static_assert(			Rational{  15, -4 }.integral  ()	 		== -3 );
		static_assert( double(  Rational{  15, -4 }.fractional() ) 			==  0.75 );
		static_assert(			Rational{ -15, -4 }.integral  ()	 		==  3 );
		static_assert( double(  Rational{ -15, -4 }.fractional() ) 			==  0.75 );

		static_assert( double(  Rational{  2,  4 } + Rational{  3,  2 } ) 	==  2 );
		static_assert( double(  Rational{  2,  4 } - Rational{  3,  2 } ) 	== -1 );
		static_assert( double(  Rational{  2,  4 } + Rational{  3, -2 } ) 	== -1 );
		static_assert( double(  Rational{  2,  4 } - Rational{ -3,  2 } ) 	==  2 );

		static_assert( double(  Rational{  2,  4 } * Rational{  3,  2 } ) 	==  0.75 );
		static_assert( double(  Rational{  2,  4 } / Rational{  3,  2 } ) 	==  1./3 );
		static_assert( double(  Rational{  2,  4 } * Rational{  3, -2 } ) 	== -0.75 );
		static_assert( double(  Rational{  2,  4 } / Rational{ -3,  2 } ) 	== -1./3 );
	}

}	// namespace pax::poly::test
