// Implements a polynomial class with comparison, arithmetic operators, and various support functions.
// - For static sizes (`N != dynamic_extent`) it is all `constexpr`, so `Polynomial` can be used/initialised during compilation.
// - Everything is noexcept.
// - You can use the Horner template for evaluating polynomials, but other templates or structs may be used. 
// - The Horner template implements three variants. horner_fma_even and horner_fma_odd igonre every 2nd term for better 
//   efficiency. horner_fma use all coefficients. 
// - The template is simple and does not have other constructors than those in the base templates: std::vector for 
//   N == std::dynamic_extent and std::array otherwise. Use the ´polynomial(...)´ functions instead.
// - The full functionality of the base templates is available.
// - This file polynomials-named.hpp implements a number of named polynomials, such as Bessel, Chebyshev, Hermite...
//
//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <numeric>		// std::gcd
#include <format>


namespace pax {

	template< std::signed_integral I >
	struct Fraction_base {
		using LL		  = long long;
		using Frac		  = Fraction_base;
		I					num, den;

		constexpr Fraction_base( const LL n = 0 ) : num{ n }, den{ 1 } {}
		constexpr Fraction_base( const LL n, const LL d ) {
			auto			g = std::gcd( n, d );
			g				= ( d >= 0 ) ? g : -g;
			num				= n / g;
			den				= d / g;
		}

		template< std::floating_point F >
		explicit constexpr operator F()				const noexcept	{	return F( num )/den;							}
		constexpr Frac operator+()					const noexcept	{	return	*this;									}
		constexpr Frac operator-()					const noexcept	{	return	{ -num, den };							}

		constexpr Frac operator+( Frac b )			const noexcept	{	return	{ num*b.den + b.num*den, den*b.den };	}
		constexpr Frac operator-( Frac b )			const noexcept	{	return	{ num*b.den - b.num*den, den*b.den };	}
		constexpr Frac operator*( Frac b )			const noexcept	{	return	{ num*b.num, den*b.den };				}
		constexpr Frac operator/( Frac b )			const noexcept	{	return	{ num*b.den, den*b.num };				}

		constexpr Frac operator+( I a )				const noexcept	{	return	{ num + a*den, den };					}
		constexpr Frac operator-( I a )				const noexcept	{	return	{ num - a*den, den };					}
		constexpr Frac operator*( I a )				const noexcept	{	return	{ a*num, den };							}
		constexpr Frac operator/( I a )				const noexcept	{	return	{ num, a*den };							}

		constexpr friend Frac operator+( I a, Frac b )	  noexcept	{	return	{ a*b.den + b.num, b.den };				}
		constexpr friend Frac operator-( I a, Frac b )	  noexcept	{	return	{ a*b.den - b.num, b.den };				}
		constexpr friend Frac operator*( I a, Frac b )	  noexcept	{	return	{ a*b.num, b.den };						}
		constexpr friend Frac operator/( I a, Frac b )	  noexcept	{	return	{ a*b.den, b.num };						}
	};
	
	using Fraction = Fraction_base< long long >;

}	// namespace pax

namespace std {
	template< std::integral I >
	struct formatter< pax::Fraction_base< I > > : formatter< string > {
		constexpr auto format( const pax::Fraction_base< I > fr_, format_context & ctx ) const {
			string					res = ( fr_.den == 1 )	? std::format( "{}", fr_.num )
															: std::format( "({}/{})", fr_.num, fr_.den );
			return formatter< string >::format( res, ctx );
		}
	};

	template< typename Out, std::integral I >
	Out & operator<<(
		Out									  & out_, 
		const pax::Fraction_base< I >			fr_
	) {	return out_ << std::format( "{}", fr_ );							}
}	// namespace std
