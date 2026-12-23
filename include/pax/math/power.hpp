//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <cmath>
#include <concepts>			// std::floating_point


namespace pax { 

	// Implements the power of N by clever repeated multiplication.
	template< typename T >
	constexpr T power( T v_, int p_ )				noexcept	{
		if( p_ < 0 )	{	v_ = T{1}/v_;			p_ = -p_;	}
		switch( p_ ) {
			case 0: 	return T{1};
			case 1: 	return v_;
			case 2: 	return v_*v_;
			case 3: 	return v_*v_*v_;
			default:
				T		v = ( p_ & 1 ) ? v_ : T{1};
				while( p_ > 1 ) {
					v_	 *= v_;
					if( ( p_ >>= 1 ) & 1 )			v *= v_;
				}
				return v;
		}
	}

	/// Calculates the power of [floaqting point] exponent p_.
	template< typename T, std::floating_point P > 
	constexpr auto power( const T & v_, P n_ )		noexcept	{	return std::pow( v_, n_ );						}

	/// Calculates the square: v_ * v_.
	template< typename T > 
	constexpr auto x2( const T & v_ ) 				noexcept	{	return v_ * v_;									}

	/// Calculates the cube: v_ * v_ * v_.
	template< typename T > 
	constexpr auto x3( const T & v_ ) 				noexcept	{	return v_ * v_ * v_;							}

	/// Calculates the absolute value of the power of N by clever repeated multiplication.
	template< typename T, typename P > 
	constexpr auto abs_power( const T & v_, P n_ )	noexcept	{	return power( ( ( v_ < 0 ) ? -v_ : v_ ), n_ );	}



	/// Returns the [integral] p_ root of v_.
	template< typename T > 
	constexpr T root( T v_, int p_ )				noexcept	{
		if( p_ < 0 )	{	v_ = T{1}/v_;			p_ = -p_;	}
		switch( p_ ) {
			case  0: 	return std::numeric_limits< T >::quiet_NaN();		// Undefined, actually...
			case  1: 	return v_;
			case  2: 	return std::sqrt( v_ );
			case  3: 	return std::cbrt( v_ );
			default: 	return ( ( v_<T{} ) && ( p_ & 1 ) )	? -std::pow( -v_, 1.0/p_ )
															:  std::pow(  v_, 1.0/p_ );
		}
	}

	/// Returns the [floating point] p_ root of v_.
	template< typename T, std::floating_point P > 
	constexpr auto root( const T & v_, P p_ )	noexcept	{	return std::pow( v_, 1/p_ );						}

	/// Returns the square root of v_.
	template< typename T > 
	constexpr auto root2( const T & v_ )		noexcept	{	return std::sqrt( v_ );								}

	/// Returns the cube root of v_.
	template< typename T > 
	constexpr auto root3( const T & v_ )		noexcept	{	return cbrt( v_ );									}

}	// namespace pax
