//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#include <pax/math/numbers.hpp>
#include <pax/doctest.hpp>


namespace pax::test {
	DOCTEST_TEST_CASE( "numbers" ) {
		DOCTEST_FAST_CHECK_EQ( binomial< 5, 2 >	, 10 );
		DOCTEST_FAST_CHECK_EQ( binomial< 5 >	, std::array< std::intmax_t, 6 >({ 1, 5, 10, 10, 5, 1 }) );
		DOCTEST_FAST_CHECK_EQ( bernoulli< 14 >	, std::array< Rational, 15 >
			({ 1, {-1,2}, {1,6}, 0, {-1,30}, 0, {1,42}, 0, {-1,30}, 0, {5,66}, 0, {-691,2730}, 0, {7,6} }) );
		DOCTEST_FAST_CHECK_EQ( euler< 14 >	, std::array< std::intmax_t, 15 >
			({ 1, 0, -1, 0, 5, 0, -61, 0, 1385, 0, -50521, 0, 2702765, 0, -199360981 }) );
	}
}	// namespace pax::poly::test
