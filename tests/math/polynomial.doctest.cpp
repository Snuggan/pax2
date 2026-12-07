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

}	// namespace pax
