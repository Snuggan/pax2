//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#include <pax/math/polynomial.hpp>
#include <pax/math/rational.hpp>
#include <pax/doctest.hpp>


namespace pax::test {
	
	template< typename Algo, poly::algebraic F, std::size_t N >
	auto dynamic( const Polynomial< Algo, F, N > & p_ ) {
		return polynomial( std::span( p_.data(), p_.degree() + !p_.empty() ) );
	}

	template< typename Algo, pax::poly::algebraic F, std::size_t N >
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

	template< typename Algo, poly::algebraic F, std::size_t N >
	void out( const Polynomial< Algo, F, N > & p_ ) {
		static constexpr const char* const coeffs[ 3 ] = { "only odd", "only even", "all" };
		std::cerr << p_ << "   (" << coeffs[ poly::is_odd_coeffs< Algo > + 2*poly::is_even_coeffs< Algo > - 1 ] << " coeffs"
						<< ", degree " << p_.degree()
						<< ", size " << p_.size()
						<< ")\n";
	}
	template< typename Algo, poly::algebraic F, std::size_t N >
	void out( const char * prefix, const Polynomial< Algo, F, N > & p_ ) {
		std::cerr << prefix;		out( p_ );;
	}

	static constexpr auto p		= polynomial( 1.0, 2, 3, 4, 5 );
	static constexpr auto prat  = polynomial( Rational( 1, 2 ), Rational( 3, 4 ), Rational( 5, 8 ) );
	static constexpr auto even3 = polynomial< horner_fma_even >( 1.0, 0, 3 );
	static constexpr auto even5 = polynomial< horner_fma_even >( 1.0, 0, 3, 0, 5 );
	static constexpr auto even6 = even5 * even3;
	static constexpr auto odd4  = polynomial< horner_fma_odd  >( 0.0, 2, 0, 4 );
	static constexpr auto odd6  = polynomial< horner_fma_odd  >( 0.0, 2, 0, 4, 0, 6 );
	static constexpr auto odd7  = odd6 * even3;
	static constexpr auto even8 = odd4 *  odd6;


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
			+	!check_output( prat,									"(1/2) + (3/4)x + (5/8)x^2" )
			+	!check_output( prat.cast< double >(),					"0.5 + 0.75x + 0.625x^2" )
		);
	}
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
	DOCTEST_TEST_CASE( "polynomial basic" ) {
		static_assert( poly::algebraic< int > );
		static_assert( poly::algebraic< unsigned > );
		static_assert( poly::algebraic< double > );
		static_assert( poly::algebraic< Rational > );

		static_assert( prat( Rational( 2 ) ) == Rational( 9, 2 ) );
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

		{	// Dynamic polynomial
			const auto dividend = dynamic( polynomial( 13, 2, 7, 11 ) );
			const auto divisor  = dynamic( p )*dividend;
			const auto divrem = divisor.divide( dividend );
			DOCTEST_FAST_CHECK_EQ( divrem.quotient,  p );
			DOCTEST_FAST_CHECK_EQ( divrem.remainder, polynull<> );
		}
		{	// Preservation of even/odd.
			constexpr auto even_div = even6.divide( even3 );
			static_assert( even_div.quotient.every_2nd_coeff );
			static_assert( even_div.quotient( 2 ) != 0 );
			static_assert( even_div.quotient( 2 ) == even5( 2 ) );
			static_assert( even_div.quotient == even5 );
			static_assert( even_div.remainder == polynull<> );

			constexpr auto odd_div = even8.divide( odd6 );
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
	DOCTEST_TEST_CASE( "polynomial gcd" ) {
		// const auto p0 = prat*polynomial( Rational( 1 ), Rational( 10 ), Rational( 5 ) );
		// const auto p1 = prat*polynomial( Rational( 4 ), Rational(  8 ) );
		// std::cerr << p		  << " (p)\n";
		// std::cerr << p0 / p1  << " (p0/p1)\n";
		// std::cerr << p0 % p1  << " (p0%p1)\n";
		// std::cerr << p0 << " (p0)\n";
		// std::cerr << p1 << " (p1)\n";
		// std::cerr << "##########################################################\n";
		// // DOCTEST_FAST_CHECK_EQ( gcd( p0, prat ), prat );
		// std::cerr << "##########################################################\n";
		// std::cerr << p0 / prat  << " (p0/p)\n";
		// std::cerr << p1 / prat  << " (p1/p)\n";
		// const auto g  = gcd( p0, p1 );
		// std::cerr << p0 / g     << " (p0/g)\n";
		// std::cerr << p1 / g     << " (p1/g)\n";
		// DOCTEST_FAST_CHECK_EQ( g, prat );
		// std::cerr << "##########################################################\n";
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
}	// namespace pax::test

namespace pax {
namespace poly::maclaurin {
	DOCTEST_TEST_CASE( "polynomial maclaurin" ) {
		static_assert( cos< 6, Rational > == 
			polynomial( 1, 0, Rational(-1, 2), 0, Rational(1, 24), 0, Rational(-1, 720) ) );
		static_assert( cos< 6, Rational >( { 1, 2 } ) == Rational{ 40439, 46080 } );

		static_assert( sin< 7, Rational > ==
			polynomial( 0, 1, 0, Rational(-1, 6), 0, Rational(1, 120), 0, Rational(-1, 5040) ) );
		static_assert( sin< 7, Rational >( { 1, 2 } ) == Rational{ 309287, 645120 } );

		static_assert( asin< 9, Rational > ==
			polynomial( 0, 1, 0, Rational(1, 6), 0, Rational(3, 40), 0, Rational(5, 112), 0, Rational(35, 1152) ) );
		static_assert( asin< 7, Rational >( { 1, 2 } ) == Rational{ 112579, 215040 } );

		static_assert( atan< 9, Rational > ==
			polynomial( 0, 1, 0, Rational(-1, 3), 0, Rational(1, 5), 0, Rational(-1, 7), 0, Rational(1, 9) ) );
		static_assert( atan< 7, Rational >( { 1, 2 } ) == Rational{ 6229, 13440 } );

		static_assert( cosh< 6, Rational > == 
			polynomial( 1, 0, Rational(1, 2), 0, Rational(1, 24), 0, Rational(1, 720) ) );
		static_assert( cosh< 6, Rational >( { 1, 2 } ) == Rational{ 51961, 46080 } );

		static_assert( sinh< 7, Rational > ==
			polynomial( 0, 1, 0, Rational(1, 6), 0, Rational(1, 120), 0, Rational(1, 5040) ) );
		static_assert( sinh< 7, Rational >( { 1, 2 } ) == Rational{ 336169, 645120 } );

		static_assert( atanh< 5, Rational > ==
		polynomial( 0, 1, 0, Rational(1, 3), 0, Rational(1, 5) ) );
		static_assert( atanh< 5, Rational >( { 1, 2 } ) == Rational{ 263, 480 } );

		static_assert( ln_1px< 4, Rational > ==
			polynomial( 0, 1, Rational(-1, 2), Rational(1, 3), Rational(-1, 4) ) );
		static_assert( ln_1px< 4, Rational >( { 1, 2 } ) == Rational{ -9, 64 } );

		static_assert( exp< 4, Rational > ==
			polynomial( 1, 1, Rational(1, 2), Rational(1, 6), Rational(1, 24) ) );
		static_assert( exp< 4, Rational >( { 1, 2 } ) == Rational{ 433, 384 } );

		static_assert( err_sqrtpi< 7, Rational > ==
			polynomial( 0, 2, 0, Rational(-2, 3), 0, Rational(1, 5), 0, Rational(-1, 21) ) );
		static_assert( err_sqrtpi< 7, Rational >( { 1, 2 } ) == Rational{ 4133, 4480 } );

		static_assert( one_xN< 5, Rational > ==
			polynomial( 1, 5, 10, 10, 5, 1 ) );
		static_assert( one_xN< 5, Rational >( { 1, 2 } ) == Rational{ 243, 32 } );
	} } }
namespace pax::poly::test {
	template< double a, unsigned k, unsigned N >	constexpr double mula = ( a + k )*mula< a, k+1, N >;
	template< double a, unsigned N >				constexpr double mula< a, N, N > = a + N;
		
	DOCTEST_TEST_CASE( "polynomial Rational" ) {
		static_assert( double(  Rational{} ) 			==  0 );
		static_assert( double(  Rational{  2 } ) 		==  2 );
		static_assert( double(  Rational{  2,  4 } ) 	==  0.5 );
		static_assert( double( +Rational{  2,  4 } ) 	==  0.5 );
		static_assert( double( -Rational{  2,  4 } ) 	== -0.5 );
		static_assert( double(  Rational{ -2,  4 } ) 	== -0.5 );
		static_assert( double(  Rational{ -2, -4 } ) 	==  0.5 );
		static_assert( double(  Rational{  2, -4 } ) 	== -0.5 );
		static_assert( double(  Rational{  6,  8 } ) 	==  6./8 );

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
	DOCTEST_TEST_CASE( "polynomial abel" ) {
		static_assert( !abel< 6 >( 1 ).every_2nd_coeff );
		static_assert( abel< 6 >( 2 ) == polynomial( 0.0, -248832, 103680, -17280, 1440, -60, 1 ) );
		static_assert( abel< 6 >( 2 )( 1 ) == -161051 );
		static_assert( abel< 6, Rational >( 2 )( 1 ) == -161051 );
	}
	DOCTEST_TEST_CASE( "polynomial bernoulli" ) {
		static_assert( !bernoulli< 6, double >.every_2nd_coeff );
		static_assert(  bernoulli< 6, Rational >		== polynomial( 1.0/42, 0, -1.0/2, 0, 5.0/2, -3, 1 ) );
		static_assert(  bernoulli< 6, Rational >( 1 )	== 1.0/42 );
		static_assert(  bernoulli< 6, Rational >.template cast< double >()
							== polynomial( 1.0/42, 0, -1.0/2, 0, 5.0/2, -3, 1 ) );
		static_assert(  bernoulli< 6, Rational >.template cast< double >()( 1 )	== 1.0/42 );
	}
	DOCTEST_TEST_CASE( "polynomial bernstein" ) {
		{
			static constexpr double beta[]	  = { 1.0, 2.0, 2.0, 3.0 };
			static_assert( bernstein( std::span( beta ) ) == polynomial( 1.0, 3, -3, 2 ) );
		} {
			static constexpr Rational beta[]  = { Rational{ 1 }, Rational{ 2 }, Rational{ 2 }, Rational{ 3 } };
			static_assert( bernstein( std::span( beta ) ) == polynomial( 1.0, 3, -3, 2 ) );
		}
	}
	DOCTEST_TEST_CASE( "polynomial bessel" ) {
		static_assert( !bessel< 5 >.every_2nd_coeff );
		static_assert(  bessel< 5 >					== polynomial(   1.0,  15, 105, 420, 945, 945 ) );
		static_assert(  bessel< 5 >( 1 )			== 1 +  15 + 105 + 420 + 945 + 945 );
		static_assert(  bessel< 5, Rational >( 1 )	== 1 +  15 + 105 + 420 + 945 + 945 );

		static_assert( !bessel_reversed< 5 >.every_2nd_coeff );
		static_assert(  bessel_reversed< 5 >		== polynomial( 945.0, 945, 420, 105,  15,   1 ) );
		static_assert(  bessel_reversed< 5 >( 1 )	== 945 + 945 + 420 + 105 +  15 +   1 );
		static_assert(  bessel_reversed< 5, Rational >( 1 )	== 945 + 945 + 420 + 105 +  15 +   1 );
	}
	DOCTEST_TEST_CASE( "polynomial chebyshev" ) {
		static_assert( chebyshev1< 6 >.every_2nd_coeff );
		static_assert( chebyshev1< 6 > == polynomial( -1.0,  0, 18,  0, -48,    0, 32      ) );
		static_assert( chebyshev1< 6 >( 1 ) == -1 +  0 + 18 +  0 + -48 +    0 + 32       );
		static_assert( chebyshev1< 6, Rational >( 1 ) == -1 +  0 + 18 +  0 + -48 +    0 + 32       );

		static_assert( chebyshev1< 7 >.every_2nd_coeff );
		static_assert( chebyshev1< 7 > == polynomial(  0.0, -7,  0, 56,   0, -112,  0, 64  ) );
		static_assert( chebyshev1< 7 >( 1 ) ==  0 + -7 +  0 + 56 +   0 + -112 +  0 +  64 );
		static_assert( chebyshev1< 7, Rational >( 1 ) ==  0 + -7 +  0 + 56 +   0 + -112 +  0 +  64 );

		static_assert( chebyshev2< 6 >.every_2nd_coeff );
		static_assert( chebyshev2< 6 > == polynomial( -1.0,  0, 24,  0, -80,    0, 64      ) );
		static_assert( chebyshev2< 6 >( 1 ) == -1 +  0 + 24 +  0 + -80 +    0 + 64       );
		static_assert( chebyshev2< 6, Rational >( 1 ) == -1 +  0 + 24 +  0 + -80 +    0 + 64       );

		static_assert( chebyshev2< 7 >.every_2nd_coeff );
		static_assert( chebyshev2< 7 > == polynomial(  0.0, -8,  0, 80,   0, -192,  0, 128 ) );
		static_assert( chebyshev2< 7 >( 1 ) ==  0 + -8 +  0 + 80 +   0 + -192 +  0 + 128 );
		static_assert( chebyshev2< 7, Rational >( 1 ) ==  0 + -8 +  0 + 80 +   0 + -192 +  0 + 128 );
	}
	DOCTEST_TEST_CASE( "polynomial dickson1" ) {
		constexpr double a = 1;
		constexpr Rational one{ 1 };

		static_assert( dickson1< 4 >( a ).every_2nd_coeff );
		static_assert( dickson1< 4 >( a ) == polynomial( 2*a*a, 0, -4*a, 0, 1 ) );
		static_assert( dickson1< 4 >( a )( 1 ) == 2*a*a + 0 + -4*a + 0 + 1 );
		static_assert( dickson1< 4 >( one )( 1 ) == 2*a*a + 0 + -4*a + 0 + 1 );

		static_assert( dickson1< 5 >( a ).every_2nd_coeff );
		static_assert( dickson1< 5 >( a ) == polynomial( 0, 5*a*a, 0, -5*a, 0, 1 ) );
		static_assert( dickson1< 5 >( a )( 1 ) == 0 + 5*a*a + 0 + -5*a + 0 + 1 );
		static_assert( dickson1< 5 >( one )( 1 ) == 0 + 5*a*a + 0 + -5*a + 0 + 1 );

		static_assert( dickson2< 3 >( a ).every_2nd_coeff );
		static_assert( dickson2< 3 >( a ) == polynomial( 0, -2*a, 0, 1 ) );
		static_assert( dickson2< 3 >( a )( 1 ) == 0 + -2*a + 0 + 1 );
		static_assert( dickson2< 3 >( one )( 1 ) == 0 + -2*a + 0 + 1 );

		static_assert( dickson2< 4 >( a ).every_2nd_coeff );
		static_assert( dickson2< 4 >( a ) == polynomial( a*a, 0, -3.0*a, 0, 1 ) );
		static_assert( dickson2< 4 >( a )( 1 ) == a*a + 0 + -3.0*a + 0 + 1 );
		static_assert( dickson2< 4 >( one )( 1 ) == a*a + 0 + -3.0*a + 0 + 1 );
	} 
	DOCTEST_TEST_CASE( "polynomial dickson2" ) {
		constexpr double a = 2;
		constexpr Rational two{ 2 };

		static_assert( dickson1< 4 >( a ).every_2nd_coeff );
		static_assert( dickson1< 4 >( a ) == polynomial( 2*a*a, 0, -4*a, 0, 1 ) );
		static_assert( dickson1< 4 >( a )( 1 ) == 2*a*a + 0 + -4*a + 0 + 1 );
		static_assert( dickson1< 4 >( two )( 1 ) == 2*a*a + 0 + -4*a + 0 + 1 );

		static_assert( dickson1< 5 >( a ).every_2nd_coeff );
		static_assert( dickson1< 5 >( a ) == polynomial( 0, 5*a*a, 0, -5*a, 0, 1 ) );
		static_assert( dickson1< 5 >( a )( 1 ) == 0 + 5*a*a + 0 + -5*a + 0 + 1 );
		static_assert( dickson1< 5 >( two )( 1 ) == 0 + 5*a*a + 0 + -5*a + 0 + 1 );

		static_assert( dickson2< 3 >( a ).every_2nd_coeff );
		static_assert( dickson2< 3 >( a ) == polynomial( 0, -2*a, 0, 1 ) );
		static_assert( dickson2< 3 >( a )( 1 ) == 0 + -2*a + 0 + 1 );
		static_assert( dickson2< 3 >( two )( 1 ) == 0 + -2*a + 0 + 1 );

		static_assert( dickson2< 4 >( a ).every_2nd_coeff );
		static_assert( dickson2< 4 >( a ) == polynomial( a*a, 0, -3.0*a, 0, 1 ) );
		static_assert( dickson2< 4 >( a )( 1 ) == a*a + 0 + -3.0*a + 0 + 1 );
		static_assert( dickson2< 4 >( two )( 1 ) == a*a + 0 + -3.0*a + 0 + 1 );
	}
	DOCTEST_TEST_CASE( "polynomial euler" ) {
		static_assert( !euler< 6, double >.every_2nd_coeff );
		static_assert(  euler< 6, Rational >		== polynomial( 0, -3, 0, 5, 0, -3, 1 ) );
		static_assert(  euler< 6, Rational >(  1 )	== 0 );
		static_assert(  euler< 6, Rational >( -1 )	== 2 );
	}
	DOCTEST_TEST_CASE( "polynomial fibonacci" ) {
		static_assert( fibonacci< 5 >.every_2nd_coeff );
		static_assert( fibonacci< 5 > == polynomial( 1.0, 0, 3, 0, 1 ) );
		static_assert( fibonacci< 5 >( 1 ) == 1 + 0 + 3 + 0 + 1     );
		static_assert( fibonacci< 5, Rational >( 1 ) == 1 + 0 + 3 + 0 + 1     );

		static_assert( fibonacci< 6 >.every_2nd_coeff );
		static_assert( fibonacci< 6 > == polynomial( 0.0, 3, 0, 4, 0, 1 ) );
		static_assert( fibonacci< 6 >( 1 ) == 0 + 3 + 0 + 4 + 0 + 1 );
		static_assert( fibonacci< 6, Rational >( 1 ) == 0 + 3 + 0 + 4 + 0 + 1 );
	}
	DOCTEST_TEST_CASE( "polynomial q_binomial" ) {
		static_assert( q_binomial< 7, 0 > == polynomial( 1u ) );
		static_assert( q_binomial< 7, 1 > == polynomial( 1, 1, 1, 1, 1, 1, 1 ) );
		static_assert( q_binomial< 7, 2 > == polynomial( 1, 1, 2, 2, 3, 3, 3, 2, 2, 1, 1 ) );
		static_assert( q_binomial< 7, 3 > == polynomial( 1, 1, 2, 3, 4, 4, 5, 4, 4, 3, 2, 1, 1 ) );
	}
	DOCTEST_TEST_CASE( "polynomial Gegenbauer" ) {
		static_assert( gegenbauer< 2 >( 0.5 ).every_2nd_coeff );
		static_assert( gegenbauer< 2 >( 0.5 ) == polynomial( -0.5, 0, 1.5 ) );
		static_assert( gegenbauer< 2 >( 0.5 )( 2.0 ) == 5.5 );

		static_assert( gegenbauer< 3 >( Rational{ 1, 2 } ).every_2nd_coeff );
		static_assert( gegenbauer< 3 >( Rational{ 1, 2 } ) == 
			polynomial( Rational{}, Rational{ -3, 2 }, Rational{}, Rational{ 5, 2 } ) );
		static_assert( gegenbauer< 3 >( Rational{ 1, 2 } )( Rational{ 2 } ) == 17 );
		
		static_assert( legendre< 6, Rational > == gegenbauer< 6 >( Rational{ 1, 2 } ) );
		static_assert( legendre< 7, Rational > == gegenbauer< 7 >( Rational{ 1, 2 } ) );
		
		static_assert( chebyshev2< 6, Rational > == gegenbauer< 6 >( 1.0 ) );
		static_assert( chebyshev2< 7, Rational > == gegenbauer< 7 >( 1.0 ) );
	}
	DOCTEST_TEST_CASE( "polynomial hermite" ) {
		static_assert( hermite1< 5 >.every_2nd_coeff );
		static_assert( hermite1< 5 > == polynomial(    0.0,  15,   0,  -10,    0,  1     ) );
		static_assert( hermite1< 5 >( 1 ) ==    0.0 +  15 +   0 +  -10 +    0 +  1     );
		static_assert( hermite1< 5, Rational >( 1 ) ==    0.0 +  15 +   0 +  -10 +    0 +  1     );

		static_assert( hermite1< 6 >.every_2nd_coeff );
		static_assert( hermite1< 6 > == polynomial(  -15.0,   0,  45,    0,  -15,  0,  1 ) );
		static_assert( hermite1< 6 >( 1 ) ==  -15.0 +   0 +  45 +    0 +  -15 +  0 +  1 );
		static_assert( hermite1< 6, Rational >( 1 ) ==  -15.0 +   0 +  45 +    0 +  -15 +  0 +  1 );

		static_assert( hermite2< 5 >.every_2nd_coeff );
		static_assert( hermite2< 5 > == polynomial(    0.0, 120,   0, -160,    0, 32     ) );
		static_assert( hermite2< 5 >( 1 ) ==    0.0 + 120 +   0 + -160 +    0 + 32     );
		static_assert( hermite2< 5, Rational >( 1 ) ==    0.0 + 120 +   0 + -160 +    0 + 32     );

		static_assert( hermite2< 6 >.every_2nd_coeff );
		static_assert( hermite2< 6 > == polynomial( -120.0,   0, 720,    0, -480,  0, 64 ) );
		static_assert( hermite2< 6 >( 1 ) == -120.0 +   0 + 720 +    0 + -480 +  0 + 64 );
		static_assert( hermite2< 6, Rational >( 1 ) == -120.0 +   0 + 720 +    0 + -480 +  0 + 64 );
	}
	DOCTEST_TEST_CASE( "polynomial jacobi" ) {
		{
			constexpr double a  = 2;
			constexpr double b  = 3;
			constexpr double c1 = (a+2)*(a+b+3)*0.5;
			constexpr double c2 = (a+b+3)*(a+b+4)/8;
			static_assert( !jacobi< 2 >( a, b ).every_2nd_coeff );
			static_assert(  jacobi< 2 >( a, b ) == polynomial( (a+1)*(a+2)*0.5 - c1 + c2,  c1 - c2*2,  c2 ) );
			static_assert(  jacobi< 2 >( a, b )( 1 ) == (a+1)*(a+2)*0.5 - c1 + c2 + c1 - c2*2 + c2 );
		} {
			constexpr Rational a  = 2;
			constexpr Rational b  = 3;
			constexpr Rational c1 = (a+2)*(a+b+3)  / 2;
			constexpr Rational c2 = (a+b+3)*(a+b+4)/ 8;
			static_assert( !jacobi< 2 >( a, b ).every_2nd_coeff );
			static_assert(  jacobi< 2 >( a, b ) == polynomial( (a+1)*(a+2)/2 - c1 + c2,  c1 - c2*2,  c2 ) );
			static_assert(  jacobi< 2 >( a, b )( 1 ) == (a+1)*(a+2)/2 - c1 + c2 + c1 - c2*2 + c2 );
		}
	}
	DOCTEST_TEST_CASE( "polynomial laguerre" ) {
		static constexpr Rational	half{ 1, 2 };
		static_assert( !laguerre< 5, Rational >.every_2nd_coeff );
		static_assert(  laguerre< 5, Rational > == laguerre_generalized< 5 >( Rational{} ) );
		static_assert(  laguerre< 5, Rational >( Rational{ 1 } ) == laguerre_generalized< 5 >( Rational{} )( Rational{ 1 } ) );

		static_assert( !laguerre< 5 >.every_2nd_coeff );
		static_assert(  laguerre< 5 > == laguerre_generalized< 5 >( 0.0 ) );
		static_assert(  laguerre< 5 >( 1 ) == laguerre_generalized< 5 >( 0.0 )( 1 ) );

		static_assert( !laguerre_generalized< 5 >( half ).every_2nd_coeff );
	 	static_assert(  laguerre_generalized< 5 >( half ) == polynomial( 1*mula< 0.5, 1, 5 >, -5*mula< 0.5, 2, 5 >, 
										  10*mula< 0.5, 3, 5 >,  -10*mula< 0.5, 4, 5 >,   5*mula< 0.5, 5, 5 >, -1 )/120 );
	 	static_assert( double( -laguerre_generalized< 5 >( half )( 1 ) ) + ( 1*mula< 0.5, 1, 5 > + -5*mula< 0.5, 2, 5 >
	 									+ 10*mula< 0.5, 3, 5 > + -10*mula< 0.5, 4, 5 > +  5*mula< 0.5, 5, 5 >  -1 )/120 < 1e-15 );

		static_assert( !laguerre_generalized< 5 >( 0.5 ).every_2nd_coeff );
	 	static_assert(  laguerre_generalized< 5 >( 0.5 ) == polynomial( 1*mula< 0.5, 1, 5 >, -5*mula< 0.5, 2, 5 >, 
										  10*mula< 0.5, 3, 5 >,  -10*mula< 0.5, 4, 5 >,  5*mula< 0.5, 5, 5 >, -1 )/120 );
	 	static_assert( -laguerre_generalized< 5 >( 0.5 )( 1 ) + ( 1*mula< 0.5, 1, 5 > + -5*mula< 0.5, 2, 5 >
	 									+ 10*mula< 0.5, 3, 5 > + -10*mula< 0.5, 4, 5 > + 5*mula< 0.5, 5, 5 >  -1 )/120 < 1e-15 );
	}
	DOCTEST_TEST_CASE( "polynomial legendre" ) {
		static_assert( legendre< 5 >.every_2nd_coeff );
		static_assert( legendre< 5 > == polynomial(  0.0, 15,   0, -70,    0, 63      )/ 8 );
		static_assert( legendre< 5 >( 3 ) == 1683 );
		static_assert( legendre< 5, Rational >( 3 ) == 1683 );

		static_assert( legendre< 6 >.every_2nd_coeff );
		static_assert( legendre< 6 > == polynomial( -5.0,  0, 105,   0, -315,  0, 231 )/16 );
		static_assert( legendre< 6 >( 3 ) == 8989 );
		static_assert( legendre< 6, Rational >( 3 ) == 8989 );
	}
	DOCTEST_TEST_CASE( "polynomial lucas" ) {
		static_assert( lucas< 5 >.every_2nd_coeff );
		static_assert( lucas< 5 > == polynomial( 0.0, 5, 0, 5, 0, 1 ) );
		static_assert( lucas< 5 >( 1 ) == 0 + 5 + 0 + 5 + 0 + 1 );
		static_assert( lucas< 5, Rational >( 1 ) == 0 + 5 + 0 + 5 + 0 + 1 );

		static_assert( lucas< 6 >.every_2nd_coeff );
		static_assert( lucas< 6 > == polynomial( 2.0, 0, 9, 0, 6, 0, 1 ) );
		static_assert( lucas< 6 >( 1 ) == 2 + 0 + 9 + 0 + 6 + 0 + 1 );
		static_assert( lucas< 6, Rational >( 1 ) == 2 + 0 + 9 + 0 + 6 + 0 + 1 );
	}
	DOCTEST_TEST_CASE( "polynomial shapiro" ) {
		static_assert( !shapiro1< 3 >.every_2nd_coeff );
		static_assert(  shapiro1< 0 > == polynomial( 0.0 ) );
		static_assert(  shapiro1< 3 > == polynomial( 1.0, 1, 1, -1, 1, 1, -1, 1 ) );
		static_assert(  shapiro1< 0 >( 1 ) == 0.0 );
		static_assert(  shapiro1< 3 >( 1 ) == 1 + 1 + 1 + -1 + 1 + 1 + -1 + 1 );
		static_assert(  shapiro1< 3, Rational >( 1 ) == 1 + 1 + 1 + -1 + 1 + 1 + -1 + 1 );

		static_assert( !shapiro2< 6 >.every_2nd_coeff );
		static_assert(  shapiro2< 0 > == polynomial( 0.0 ) );
		static_assert(  shapiro2< 3 > == polynomial( 1.0, 1, 1, -1, -1, -1, 1, -1 ) );
		static_assert(  shapiro2< 3 >( 1 ) == 1 + 1 + 1 + -1 + -1 + -1 + 1 + -1 );
		static_assert(  shapiro2< 3, Rational >( 1 ) == 1 + 1 + 1 + -1 + -1 + -1 + 1 + -1 );
	}
	DOCTEST_TEST_CASE( "polynomial touchard" ) {
		static_assert( !touchard< 5 >.every_2nd_coeff );
		static_assert(  touchard< 0 > == polynull<> );
		static_assert(  touchard< 5 > == polynomial( 0.0, 1, 15, 25, 10, 1 ) );
		static_assert(  touchard< 5 >( 1 ) == 0 + 1 + 15 + 25 + 10 + 1 );
		static_assert(  touchard< 5, Rational >( 1 ) == 0 + 1 + 15 + 25 + 10 + 1 );
	}
	DOCTEST_TEST_CASE( "polynomial wilkinsons" ) {
		static_assert( wilkinsons( 1.0 ) == 0.0 );
	}
}	// namespace pax::poly::test
