//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once

#include <cmath>
#include <concepts>			// std::floating_point


namespace pax { 

	// Implements the power of N by clever repeated multiplication.
	template< typename T >
	constexpr T power( T v_, int p_ )				noexcept	{
		if( p_ < 0 )	{	v_ = T{1}/v_;		p_ = -p_;		}
		T					v  = ( p_ & 1 ) ? v_ : T{1};
		while( p_ > 1 ) {
			v_ *= v_;
			if( ( p_ >>= 1 ) & 1 )	v *= v_;
		}
		return v;
	}

	template< typename T, int p_ >
	struct power_detail			{	static constexpr T p( T v_ )	noexcept	{
		return ( p_ > 0 ) ? power( v_, p_ ) : T{1}/power_detail< T, -p_ >::p( v_ );
	} };

	template< typename T >
	struct power_detail< T, 0 >	{	static constexpr T p( T )		noexcept	{	return T{1};				}	};

	template< typename T >
	struct power_detail< T, 1 >	{	static constexpr T p( T v_ )	noexcept	{	return v_;					}	};

	template< typename T >
	struct power_detail< T, 2 >	{	static constexpr T p( T v_ )	noexcept	{	return v_*v_;				}	};

	template< typename T >
	struct power_detail< T, 3 >	{	static constexpr T p( T v_ )	noexcept	{	return v_*v_*v_;			}	};

	template< typename T, int p_ >
	constexpr T power( T v_ )						noexcept	{	return power_detail< T, p_ >::p( v_ );			}

	/// Calculates the power of N by clever repeated multiplication.
	/** - If T is complex and n_ is a non-integer value, you need to include <complex> before including this file.	**/
	template< typename T, std::floating_point P > 
	constexpr auto power( const T & v_, P n_ )		noexcept	{	return std::pow( v_, n_ );						}

	/// Calculates the square: v_ * v_.
	template< typename T > 
	constexpr auto square( const T & v_ ) 			noexcept	{	return v_ * v_;									}

	/// Calculates the cube: v_ * v_ * v_.
	template< typename T > 
	constexpr auto cube( const T & v_ ) 			noexcept	{	return v_ * v_ * v_;							}

	/// Calculates the absolute value of the power of N by clever repeated multiplication.
	template< typename T, typename P > 
	constexpr auto abs_power( const T & v_, P n_ )	noexcept	{	return power( ( ( v_ < 0 ) ? -v_ : v_ ), n_ );	}



	/// Returns the [integral] p_ root of v_.
	template< typename T > 
	constexpr T root( const T & v_, int p_ )				noexcept	{
		switch( p_ ) {
			case  0: 	return std::numeric_limits< T >::quiet_NaN();		// Undefined, actually...
			case  1: 	return v_;
			case  2: 	return std::sqrt( v_ );
			case  3: 	return std::cbrt( v_ );
			default: 	return ( p_ < 0 )	? root( T( 1 )/v_, -p_ )
											: ( ( v_ < T{} ) && ( p_ & 1 ) )	
												? -std::pow( -v_, 1.0/p_ )
												:  std::pow(  v_, 1.0/p_ );
		}
	}

	/// Returns the [floating point] p_ root of v_.
	template< typename T, std::floating_point P > 
	constexpr auto root( const T & v_, P p_ )	noexcept	{	return std::pow( v_, 1/p_ );						}

	/// Returns the square root of v_.
	template< typename T > 
	constexpr auto square_root( const T & v_ )	noexcept	{	return std::sqrt( v_ );								}

	/// Returns the cube root of v_.
	template< typename T > 
	constexpr auto cube_root( const T & v_ )	noexcept	{	return cbrt( v_ );									}

}	// namespace pax
