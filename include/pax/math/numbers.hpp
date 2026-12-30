//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include "rational.hpp"		// assert
#include <array>


namespace pax {

	template< std::size_t N, std::size_t M >
	constexpr auto Binomial() noexcept {
		if constexpr( M == -1u ) {
			std::array< std::intmax_t, N+1 >	B{};
			B[ 0 ] = B[ N ]					  = 1;
			for( std::size_t i=1; i<=N/2; ++i )
				B[ i ] = B[ N-i ] 			  = B[ i-1 ]*( N+1-i )/i;
			return B;
		} else {
			std::intmax_t binom				  = 1;
			for( std::size_t i=1; i<=M; ++i )
				binom 						  = binom*( N+1-i )/i;
			return binom;
		}
	}
	
	/// Binomial number, https://en.wikipedia.org/wiki/Binomial_coefficient
	/// binomial< N, M > returns the scalar. 
	template< std::size_t N, std::size_t M = -1u >
		requires( ( N >= M) || ( M == -1u ) )
	constexpr auto binomial				  = Binomial< N, M >();

	/// Binomial numbers, https://en.wikipedia.org/wiki/Binomial_coefficient
	/// binomial< N > returns an array. 
	template< std::size_t N >
	constexpr auto binomial< N, -1u >	  = Binomial< N, -1u >();



	template< std::size_t N >
	constexpr auto Bernoulli() noexcept {
		std::array< Rational, N+1 >			B{};
		B[ 0 ]							  = 1;
		for( std::size_t m=1; m<=N; ++m ) {
			Rational::value_type			binom{ 1 };
			Rational 					  & sum = B[ m ];
			for( std::size_t k{}; k<m; ++k ) {
				sum						 += binom * B[ k ];
				binom					 *= m + 1 - k;
				binom					 /= k + 1;
			}
			sum							 /= -( m + 1 );
		}
		return B;
	}
	
	/// Bernoulli numbers, https://en.wikipedia.org/wiki/Bernoulli_number
	template< std::size_t N >
	constexpr auto bernoulli			  = Bernoulli< N >();


	template< std::size_t N >
	constexpr auto Euler() noexcept {
		std::array< std::intmax_t, N+1 >	E{};
		E[ 0 ]							  = 1;
		for( std::size_t i=1; i<=N; ++i ) {
			std::intmax_t c				  = 1;
			for( std::size_t j=2; j<=i; j+=2 ) {	// C(i, j) from C(i, j - 2)
				c						  = c*std::intmax_t( i-j+2 )*( i-j+1 )/( j*( j-1 ) );
				E[ i ]					 -= c * E[ i-j ];
			}
		}
		return E;
	}
	
	/// Euler numbers, https://en.wikipedia.org/wiki/Euler_number
	template< std::size_t N >
	constexpr auto euler				  = Euler< N >();

}	// namespace pax
