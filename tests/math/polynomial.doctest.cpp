//	Copyright (c) 2014-2016, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#include <pax/math/polynomial-named.hpp>
#include <pax/doctest.hpp>


namespace pax::test {
	
	template< typename Algo, pax::poly::floating F, std::size_t N >
	bool check_output(
		const Polynomial< Algo, F, N >	  & p_,
		const auto							str_
	) {
		if( std::format( "{}", p_ ) != str_ ) {
			std::cerr 	<< "Error with polynomial output: \"" << std::format( "{}", p_ ) << "\" shoud be \"" << str_ << "\"\n";
			return false;
		}
		return true;
	}

	template< typename Algo, poly::floating F, std::size_t N >
	void out( const Polynomial< Algo, F, N > & p_ ) {
		std::cerr << p_ << ( poly:: is_odd_coeffs< Algo > ? " odd"  : "" )
						<< ( poly::is_even_coeffs< Algo > ? " even" : "" ) 
						<< ", extent " << p_.extent
						<< ". degree " << p_.degree()
						<< '\n';
	}




	DOCTEST_TEST_CASE( "polynomial output" ) {
		DOCTEST_FAST_CHECK_EQ( 0, 0
			+	!check_output( pax::polynull<>,							"0" )
			+	!check_output( polynomial( 0. ),						"0" )
			+	!check_output( polynomial( 1. ),						"1" )
			+	!check_output( polynomial( 0., 1 ),						"x" )
			+	!check_output( polynomial( 0., 1, 0 ),					"x" )
			+	!check_output( polynomial( 0., 1, 0, 3 ),				"x + 3x^3" )
			+	!check_output( polynomial( 1., 0 ),						"1" )
			+	!check_output( polynomial(-1., 2, 3, -4, 5, 1, -1 ),	"-1 + 2x + 3x^2 - 4x^3 + 5x^4 + x^5 - x^6" )
		);

		constexpr auto divisor  = polynomial(-1., 0, 8, 0, 2, 0, -1 );
		static_assert( divisor.degree() == 6 );
		constexpr auto dividend = polynomial( 0, 1, 0, 4 );	// <<<<<<<<<<<<<<<<<<<<<<<<
		static_assert( dividend.degree() == 3 );
		constexpr auto divrem = divisor.divide( dividend );
		DOCTEST_FAST_CHECK_EQ( divrem.quotient*dividend + divrem.remainder, divisor );
		DOCTEST_FAST_CHECK_EQ( divrem.quotient(2)*dividend(2) + divrem.remainder(2), divisor(2) );
		static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
		static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
		// static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
	}

	static constexpr const auto p  = polynomial( 1.0, 2, 3, 4, 5 );

	DOCTEST_TEST_CASE( "polynomial horner" ) {
		static constexpr const auto sp = std::span{ p };
		static_assert( sp.first< 1 >().extent == 1 );
		static_assert( sp.first( 1 )  .extent == std::dynamic_extent );
	
		// Statically sized cases
		static_assert( horner_fma	 ()( sp.first< 1 >(), 2 ) ==	1 );
		static_assert( horner_fma	 ()( sp.first< 2 >(), 2 ) ==	1 + 4 );
		static_assert( horner_fma	 ()( sp.first< 3 >(), 2 ) ==	1 + 4 + 12 );
		static_assert( horner_fma	 ()( sp.first< 4 >(), 2 ) ==	1 + 4 + 12 + 32 );
		static_assert( horner_fma	 ()( sp.first< 5 >(), 2 ) ==	1 + 4 + 12 + 32 + 80 );

		static_assert( horner_fma_even()( sp.first< 1 >(), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first< 2 >(), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first< 3 >(), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first< 4 >(), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first< 5 >(), 2 ) ==	1 + 12 + 80 );

		static_assert( horner_fma_odd ()( sp.first< 1 >(), 2 ) ==	0 );
		static_assert( horner_fma_odd ()( sp.first< 2 >(), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first< 3 >(), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first< 4 >(), 2 ) ==	4 + 32 );
		static_assert( horner_fma_odd ()( sp.first< 5 >(), 2 ) ==	4 + 32 );

		// Dynamically sized cases
		static_assert( horner_fma	 ()( sp.first( 1 ), 2 ) ==	1 );
		static_assert( horner_fma	 ()( sp.first( 2 ), 2 ) ==	1 + 4 );
		static_assert( horner_fma	 ()( sp.first( 3 ), 2 ) ==	1 + 4 + 12 );
		static_assert( horner_fma	 ()( sp.first( 4 ), 2 ) ==	1 + 4 + 12 + 32 );
		static_assert( horner_fma	 ()( sp.first( 5 ), 2 ) ==	1 + 4 + 12 + 32 + 80 );

		static_assert( horner_fma_even()( sp.first( 1 ), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first( 2 ), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first( 3 ), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first( 4 ), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first( 5 ), 2 ) ==	1 + 12 + 80 );

		static_assert( horner_fma_odd ()( sp.first( 1 ), 2 ) ==	0 );
		static_assert( horner_fma_odd ()( sp.first( 2 ), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first( 3 ), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first( 4 ), 2 ) ==	4 + 32 );
		static_assert( horner_fma_odd ()( sp.first( 5 ), 2 ) ==	4 + 32 );
	}
	DOCTEST_TEST_CASE( "polynomial comparison" ) {
		using pax::polynull;

		static_assert( p.degree() == 4 );
		static_assert( polynomial( 4, 0 ).degree() == 0 );
		static_assert( polynomial( 4 ).degree() == 0 );
		static_assert( polynull<>.degree() == 0 );

		static_assert( p == polynomial( 1.0, 2, 3, 4, 5, 0, 0 ) );
		static_assert( p != polynomial( 1.0, 2, 3, 4, 6 ) );
		static_assert( p != polynomial( 2.0, 2, 3, 4, 5 ) );
		static_assert( p != polynull<> );
		static_assert( polynomial( 4 ) != polynull<> );//
		static_assert( polynomial( 0, 0, 0 ) == polynull<> );//
		static_assert( polynull<> == polynomial( 0 ) );

		static_assert( p <= polynomial( 1.0, 2, 3, 4, 5, 0, 0 ) );
		static_assert( p <= polynomial( 1.0, 2, 3, 4, 6, 0, 0 ) );
		static_assert( p <  polynomial( 1.0, 2, 3, 4, 6, 0, 0 ) );
		static_assert( p >= polynomial( 1.0, 2, 3, 4, 5, 0, 0 ) );
		static_assert( p >= polynomial( 1.0, 2, 3, 4, 4, 0, 0 ) );
		static_assert( p >  polynomial( 1.0, 2, 3, 4, 4, 0, 0 ) );
		static_assert( p >  polynull<> );
		static_assert( polynomial(	) <= polynull<> );
		static_assert( polynomial( -4 ) <  polynull<> );
		static_assert( polynull<> >= polynomial(	) );
		static_assert( polynull<> >  polynomial( -4 ) );
	}
	DOCTEST_TEST_CASE( "polynomial addition" ) {
		static_assert( polynull<> + p == p );
		static_assert( p + polynull<> == p );
		static_assert( polynomial( 0 ) + p == p );
		static_assert( p + polynomial( 0 ) == p );
		static_assert( p + p == polynomial( 2, 4, 6, 8, 10 ) );
		static_assert( p + 1 == polynomial( 2, 3, 4, 5,  6 ) );
		static_assert( 1 + p == polynomial( 2, 3, 4, 5,  6 ) );
	}
	DOCTEST_TEST_CASE( "polynomial subtraction" ) {
		static_assert( polynull<> - p == 0 - p );
		static_assert( p - polynull<> == p );
		static_assert( p - polynomial( 0.0 ) == p );
		static_assert( p - p + p == p );
		static_assert( p - 1 == polynomial( 0,  1,  2,  3,  4 ) );
		static_assert( 1 - p == polynomial( 0, -1, -2, -3, -4 ) );
	}
	DOCTEST_TEST_CASE( "polynomial shift" ) {
		static_assert( p.shift<  3 >() == polynomial( 0.0, 0.0, 0.0, 1.0, 2.0, 3.0, 4.0, 5.0 ) );
		static_assert( p.shift<  3 >().extent == 8 );
		static_assert( p.shift<  0 >() == p );
		static_assert( p.shift<  0 >().extent == p.extent );
		static_assert( p.shift< -1 >() == polynomial( 2.0, 3.0, 4.0, 5.0 ) );
		static_assert( p.shift< -1 >().extent == 4 );
		static_assert( p.shift< -3 >() == polynomial( 4.0, 5.0 ) );
		static_assert( p.shift< -3 >().extent == 2 );
		static_assert( p.shift< -9 >() == pax::polynull<> );
		static_assert( p.shift< -9 >().extent == 0 );

		static_assert( polynull<>.shift<  3 >().extent == 0 );

		// Check handling of odd/even.
		constexpr auto even = polynomial< horner_fma_even >( 1.0, 0.0, 3.0, 0.0, 5.0 );
		static_assert( even( 1 ) == 9 );
		static_assert( even.shift< 1 >() == polynomial( 0.0, 1.0, 0.0, 3.0, 0.0, 5.0 ) );
		static_assert( even.shift< 1 >()( 1 ) == 9 );
		static_assert( even.shift< 2 >() == polynomial( 0.0, 0.0, 1.0, 0.0, 3.0, 0.0, 5.0 ) );
		static_assert( even.shift< 2 >()( 1 ) == 9 );
	}

	constexpr auto even3 = polynomial< horner_fma_even >( 1.0, 0, 3 );
	constexpr auto even5 = polynomial< horner_fma_even >( 1.0, 0, 3, 0, 5 );
	constexpr auto even6 = even5 * even3;
	constexpr auto odd4  = polynomial< horner_fma_odd  >( 0.0, 2, 0, 4 );
	constexpr auto odd6  = polynomial< horner_fma_odd  >( 0.0, 2, 0, 4, 0, 6 );
	constexpr auto odd7  = odd6 * even3;
	constexpr auto odd8  = odd4 *  odd6;
	DOCTEST_TEST_CASE( "polynomial compose" ) {
		constexpr double x = 0.5;
		{	// all
			constexpr auto all  = odd6 + even5;
			constexpr auto temp = all  ( all   );
			static_assert( temp( x )   == all  ( all  ( x ) ) );
			static_assert( temp.extent == 5*5 + 1 );
			static_assert(!temp.every_2nd_coeff );
		}
		{	// e_e
			constexpr auto temp = even5 ( even3  );
			static_assert( temp( x )   == even5 ( even3 ( x ) ) );
			static_assert( temp.extent == 4*2 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		{	// e_o
			constexpr auto temp = even5( odd4  );
			static_assert( temp( x )   == even5( odd4 ( x ) ) );
			static_assert( temp.extent == 4*3 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		{	// o_e
			constexpr auto temp = odd6 ( even3 );
			static_assert( temp( x )   == odd6 ( even3( x ) ) );
			static_assert( temp.extent == 5*2 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		{	// o_o
			constexpr auto temp = odd6 ( odd4  );
			static_assert( temp( x )   == odd6 ( odd4 ( x ) ) );
			static_assert( temp.extent == 5*3 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		static_assert( polynull<>( polynomial( 1.0, 2, 3 ) ) == polynull<> );
		static_assert( polynomial( 1.0, 2, 3 )( polynull<> ) == polynomial( 1.0 ) );
		static_assert( Polynomial{}( polynomial( 1.0, 2, 3 ) ) == polynull<> );
		static_assert( polynomial( 1.0, 2, 3 )( Polynomial{} ) == polynomial( 1.0 ) );
	}
	DOCTEST_TEST_CASE( "polynomial roots2polynomial" ) {
		constexpr double	roots[ 4 ] = { 1.0, 2.0, 3.0, 4.0 };
		constexpr auto		p = roots2polynomial( std::span( roots ) );
		static_assert( p( 1 ) == 0 );
		static_assert( p( 2 ) == 0 );
		static_assert( p( 3 ) == 0 );
		static_assert( p( 4 ) == 0 );
	}
	DOCTEST_TEST_CASE( "polynomial multiplication" ) {
		static_assert( p * polynull<> == polynull<> );
		static_assert( polynull<> * p == polynull<> );
		static_assert( p * polynomial( 1.0 ) == p );
		static_assert( p * polynomial( 1.0, 2 ) == polynomial( 1.0, 4, 7, 10, 13, 10 ) );
		static_assert( p * 2 == polynomial( 2, 4, 6, 8, 10 ) );
		static_assert( 2 * p == polynomial( 2, 4, 6, 8, 10 ) );

		{	// Preservation of even/odd.
			constexpr auto even_mul = even5 * even5;
			static_assert( even_mul.every_2nd_coeff );
			static_assert( even_mul( 2 ) != 0 );

			constexpr auto odd_mul = odd6 * odd6;
			static_assert( odd_mul.every_2nd_coeff );
			static_assert( odd_mul( 2 ) != 0 );

			constexpr auto odd_even_mul = odd6 * even5;
			static_assert( odd_even_mul.every_2nd_coeff );
			static_assert( odd_even_mul( 2 ) != 0 );
		}
	}
	DOCTEST_TEST_CASE( "polynomial division" ) {
		constexpr auto p2			  = polynomial( 1.0, 2, 5 );
		constexpr auto pp			  = p * p2;
		static_assert( pp / polynomial( 1.0 ) == pp );
		static_assert( pp / p2 == p );
		static_assert( p / 2 == polynomial( 0.5, 1, 1.5, 2, 2.5 ) );

		{	// Preservation of even/odd.
			constexpr auto even_div = even6.divide( even3 );
			static_assert( even_div.quotient.every_2nd_coeff );
			static_assert( even_div.quotient( 2 ) != 0 );
			static_assert( even_div.quotient( 2 ) == even5( 2 ) );
			static_assert( even_div.quotient == even5 );
			static_assert( even_div.remainder == polynull<> );

			constexpr auto odd_div = odd8.divide( odd6 );
			static_assert( odd_div.quotient.every_2nd_coeff );
			static_assert( odd_div.quotient( 2 ) != 0 );
			static_assert( odd_div.quotient( 2 ) == odd4( 2 ) );
			static_assert( odd_div.quotient == odd4 );
			static_assert( odd_div.remainder == polynull<> );

			constexpr auto odd_even_div = odd7.divide( even3 );
			static_assert( odd_even_div.quotient.every_2nd_coeff );
			static_assert( odd_even_div.quotient( 2 ) != 0 );
			static_assert( odd_even_div.quotient( 2 ) == odd6( 2 ) );
			static_assert( odd_even_div.quotient == odd6 );
			static_assert( odd_even_div.remainder == polynull<> );
		}
		{	// divide_even_all
			constexpr auto divisor  = polynomial(-1., 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 2, 4, 8 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
			static_assert( divrem.remainder.degree() == divisor.degree() - divrem.quotient.degree() - 1 );
		}
		{	// divide_even_even
			constexpr auto divisor  = polynomial(-1., 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 0, 4, 0, 2 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		{	// divide_even_odd
			constexpr auto divisor  = polynomial(-1., 0, 8, 0, 2, 0, -1 );
			static_assert( divisor.degree() == 6 );
			constexpr auto dividend = polynomial( 0, 1, 0, 4 );
			static_assert( dividend.degree() == 3 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		{	// divide_odd_all
			constexpr auto divisor  = polynomial( 0.0, -1, 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 2, 4, 8 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		{	// divide_odd_even
			constexpr auto divisor  = polynomial( 0.0, -1, 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 0, 4, 0, 2 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		{	// divide_odd_odd
			constexpr auto divisor  = polynomial( 0.0, -1, 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 0, 1, 0, 4 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
	}
	DOCTEST_TEST_CASE( "polynomial derivation" ) {
		constexpr auto pp0	  = Polynomial< horner_fma, double, 0 >();
		static_assert( pp0 == pp0.derivate() );
		static_assert( polynull<>.derivate() == polynull<> );
		static_assert( polynull<>.derivate().extent == 0 );

		constexpr auto pp	  = p.derivate();
		static_assert( pp.extent == p.extent - 1 );
		static_assert( pp == polynomial( p[ 1 ]*1.0, p[ 2 ]*2.0, p[ 3 ]*3.0, p[ 4 ]*4.0 ) );
	}
	DOCTEST_TEST_CASE( "polynomial integration" ) {
		static_assert( p.integrate( 1.5 ) == polynomial( 1.5, 1, 1, 1, 1, 1 ) );
		static_assert( p.integrate().derivate() == p );
		static_assert( polynull<>.integrate() == polynull<> );
		static_assert( polynull<>.integrate().extent == 0 );
	}

}	// namespace pax
