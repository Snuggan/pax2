//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <cassert>		// assert
#include <cmath>		// std::isfinite
#include <format>

#if defined( PAX_RATIONAL_FLOATING_POINT_ARITHMETICS )
#	define what( _expr_ )	_expr_
#else
#	define what( _expr_ )	= delete;
#endif


namespace pax {

	/// A class to handle rational-like numbers.
	/// - The numerator and denominator never have a common denominator. The denominator is never negative.
	/// - Using numeric_limits< value_type >::lowest() as numerator or denominator is risky, as it overflows if negated.
	/// - A zero denominator is naturally UB. There is no warning of overflow, it is UB.
	/// - The denominator is not zero unless constructing it so or after an operation such as division by zero etc.
	/// - The interface is heavily based upon http://wg21.link/P1438.
	template< std::signed_integral I_ >
	class Rational_base {
		using I			  = std::decay_t< I_ >;
		using U			  = std::make_unsigned_t< I >;
		using R			  = Rational_base;
		static constexpr U	abs( I i )					  noexcept	{   return ( i < 0 ) ? U{} - U( i ) : U( i );		}
		static constexpr R	raw( I n_, I d_ )	 		  noexcept	{
			R				temp{};
			temp.n  = n_;	temp.d = d_;	// No gcd, so quicker when gcd is not necessary.
			assert( ( temp.d >= 0 )	&& "Rational: denumerator is negative (at raw)." );
			assert( ( temp.d != 0 )	&& "Rational: denumerator is zero (at raw)." );
			return temp;
		}
		I					n{}, d{ 1 };

	public:
		using value_type  = I;

		constexpr Rational_base()									=	default;
		constexpr Rational_base( const R & ) 						=	default;
		constexpr Rational_base( R && ) 							=	default;
		constexpr Rational_base & operator=( const R & )			=	default;
		constexpr Rational_base & operator=( R && )					=	default;

		/// Create a Rational without a gcd. UB if d_ is zero.
		/// Possibly UB, if n_ or d_ is std::numeric_limits< value_type >::lowest(). 
		/// That value, when negated, is outside the range of signed. Some cases are handled well, but not all.
		constexpr Rational_base( I n_, I d_ ) 			  noexcept	{
			// std::gcd does not handle the extreme negative values well, so I implement it here.
			U					n0 = abs( n_ ),	d0 = abs( d_ );
			while( d0 != 0 )	{ const U	t{ n0 % d0 };	n0 = d0;	d0 = t;	}	// Calculate gcd.
			n				  = ( ( n_ > 0 ) == ( d_ > 0 ) ) ? abs( n_ )/n0 : I{} - ( abs( n_ )/n0 );
			d				  = abs( d_ )/n0;	// If d_ is LLONG_MIN etc., abs( d_ ) becomes negative when as signed.
			assert( ( d >= 0 )	&& "Rational: can't handle abs(LLONG_MIN etc.) as signed. (at constructor)." );
			assert( ( d != 0 )	&& "Rational: denumerator is zero (at constructor)." );
		}

		constexpr Rational_base( I n_ )					  noexcept	:	n{ n_ } {}
		constexpr R & operator=( I n_ )					  noexcept	{	n = n_;		d = 1;			return *this;		}
		constexpr R & assign( I n_, I d_ )				  noexcept	{	return *this = { n_, d_ };						}
		constexpr void swap( R & r )					  noexcept	{	std::swap( n, r.n ); std::swap( d, r.d );		}
		constexpr friend void swap( R & a, R & b )		  noexcept	{	a.swap( b );									}

		template< std::floating_point F >
		explicit constexpr operator F()				const noexcept	{	return F( n )/F( d );							}
		explicit constexpr operator bool()			const noexcept	{	return n != 0;									}
		constexpr bool valid()						const noexcept	{	return d >  0;									}
		constexpr I num()							const noexcept	{	return n;										}
		constexpr I denom()							const noexcept	{	return d;										}
		constexpr R fraction()						const noexcept	{	return raw( abs( n )%d, d );					}
		constexpr friend R abs( R r )					  noexcept	{	return raw( abs( r.n ), r.d );					}
		constexpr friend I mod( R r )					  noexcept	{	return r.n % r.d;								}
		constexpr friend I trunc( R r )					  noexcept	{	return r.n / r.d;								}
		constexpr friend I floor( R r )					  noexcept	{	return trunc( r ) - ( mod(r) && ( r.n<0 ) );	}
		constexpr friend I ceil ( R r )					  noexcept	{	return trunc( r ) + ( mod(r) > 0 );				}
		constexpr friend I round( R r )					  noexcept	{	return trunc( r ) +
														( ( 2*abs( mod( r ) ) < U( r.d ) ) ? 0 : r.n < 0 ? -1 : 1 );	}

		template< std::floating_point F >
		constexpr bool operator==( F f )			const noexcept	{	return F( *this ) == f;							}
		constexpr bool operator==( I i )			const noexcept	{	return  ( n == i   ) && ( d == 1   );			}
		constexpr bool operator==( R r )			const noexcept	{	return  ( n == r.n ) && ( d == r.d );			}

		template< std::floating_point F >
		constexpr auto operator<=>( F f )			const noexcept	{	return F( *this ) <=> f;						}
		constexpr auto operator<=>( I i )			const noexcept	{	return  ( n     ) <=> ( d*i   );				}
		constexpr auto operator<=>( R r )			const noexcept	{	return  ( n*r.d ) <=> ( d*r.n );				}

		constexpr friend R min( R r0, R r1 )			  noexcept	{	return ( r0 <= r1 ) ? r0	: r1;				}
		constexpr friend R max( R r0, R r1 )			  noexcept	{	return ( r0 >= r1 ) ? r0	: r1;				}
		constexpr friend R dim( R r0, R r1 )			  noexcept	{	return ( r0 >= r1 ) ? r0-r1	: R{};				}

		constexpr R   operator!()					const noexcept	{	return !bool( *this );							}
		constexpr R   operator+()					const noexcept	{	return *this;									}
		constexpr R   operator-()					const noexcept	{	return raw( -n, d );							}
		constexpr R & negate()							  noexcept	{	n = -n;						return *this;		}

		/// Swap numerator and denominator. Ub if !*this.
		constexpr R & invert()							  noexcept	{
			assert( ( n != 0 )	&& "Rational: denumerator is zero (at invert)." );
			return *this = ( n >= 0 ) ? raw( d, n ) : raw( -d, -n );
		}

		constexpr R & operator++()						  noexcept	{	n += d;						return *this;		}
		constexpr R & operator--()						  noexcept	{	n -= d;						return *this;		}
		constexpr R   operator++( int )					  noexcept	{	auto t = *this;	++*this;	return t;			}
		constexpr R   operator--( int )					  noexcept	{	auto t = *this;	--*this;	return t;			}
                                                	
		constexpr R & operator+=( R r )					  noexcept	{	return *this = { n*r.d + d*r.n, d*r.d };		}
		constexpr R & operator-=( R r )					  noexcept	{	return *this = { n*r.d - d*r.n, d*r.d };		}
		constexpr R & operator*=( R r )					  noexcept	{	return *this = { n*r.n,			d*r.d };		}
		constexpr R & operator/=( R r )					  noexcept	{	return *this = { n*r.d,			d*r.n };		}
		constexpr R & operator%=( R r )					  noexcept	{	return *this = ( *this/r ).fraction();			}
		constexpr friend R operator+( R r0, R r1 )		  noexcept	{	return r0 += r1;								}
		constexpr friend R operator-( R r0, R r1 )		  noexcept	{	return r0 -= r1;								}
		constexpr friend R operator*( R r0, R r1 )		  noexcept	{	return r0 *= r1;								}
		constexpr friend R operator/( R r0, R r1 )		  noexcept	{	return r0 /= r1;								}
		constexpr friend R operator%( R r0, R r1 )		  noexcept	{	return r0 %= r1;								}

		constexpr R & operator+=( I i )					  noexcept	{	n += i*d;					return *this;		}
		constexpr R & operator-=( I i )					  noexcept	{	n -= i*d;					return *this;		}
		constexpr R & operator*=( I i )					  noexcept	{	return *this = { n*i, d };						}
		constexpr R & operator/=( I i )					  noexcept	{	return *this = { n, d*i };						}
		constexpr R & operator%=( I i )					  noexcept	{	return *this = ( *this/i ).fraction();			}
		constexpr friend R operator+( R r, I i )		  noexcept	{	return r += i;									}
		constexpr friend R operator-( R r, I i )		  noexcept	{	return r -= i;									}
		constexpr friend R operator*( R r, I i )		  noexcept	{	return r *= i;									}
		constexpr friend R operator/( R r, I i )		  noexcept	{	return r /= i;									}
		constexpr friend R operator%( R r, I i )		  noexcept	{	return r %= i;									}
		constexpr friend R operator+( I i, R r )		  noexcept	{	return r += i;									}
		constexpr friend R operator-( I i, R r )		  noexcept	{	return raw( i*r.d - r.n, r.d );					}
		constexpr friend R operator*( I i, R r )		  noexcept	{	return r *= i;									}
		constexpr friend R operator/( I i, R r )		  noexcept	{	return { i*r.d, r.n };							}
		constexpr friend R operator%( I i, R r )		  noexcept	{	return ( i/r ).fraction();						}

		template< std::floating_point F > constexpr friend F operator+( R r, F f ) noexcept what( { return F( r ) + f; } )
		template< std::floating_point F > constexpr friend F operator-( R r, F f ) noexcept what( { return F( r ) - f; } )
		template< std::floating_point F > constexpr friend F operator*( R r, F f ) noexcept what( { return F( r ) * f; } )
		template< std::floating_point F > constexpr friend F operator/( R r, F f ) noexcept what( { return F( r ) / f; } )
		template< std::floating_point F > constexpr friend F operator+( F f, R r ) noexcept what( { return f + F( r ); } )
		template< std::floating_point F > constexpr friend F operator-( F f, R r ) noexcept what( { return f - F( r ); } )
		template< std::floating_point F > constexpr friend F operator*( F f, R r ) noexcept what( { return f * F( r ); } )
		template< std::floating_point F > constexpr friend F operator/( F f, R r ) noexcept what( { return f / F( r ); } )

		constexpr friend R pow( R r, int p0 )			  noexcept	{
			unsigned int		p	  = p0;
			if( p0 < 0 )	{	p	  = 0u - p0;		r.invert();	}
			R					rr	  = ( p & 1 ) ? r : R{ 1 };
			while( p > 1 )	{
				r.n	 *= r.n;	r.d	 *= r.d;
				if( ( p >>= 1 ) & 1 )	{	rr.n*= r.n;	rr.d*= r.d;	}
			}
			return rr;
		}

		constexpr friend R fma( R x, R y, R z )			  noexcept	{
			x.d *= y.d;
			return { x.n*y.n*z.d + z.n*x.d, x.d*z.d };
		}
	};

	using Rational		  = Rational_base< std::intmax_t >;
	using Rational16	  = Rational_base< std::int16_t >;
	using Rational32	  = Rational_base< std::int32_t >;
	using Rational64	  = Rational_base< std::int64_t >;
	

	/// Create the approximate Rational of a floating point value.
	/// This implementation can surely be improved...
	template< std::floating_point F >
	constexpr Rational float2rational( F x, std::intmax_t max_denom = 0 ) {
		using I = Rational::value_type;
		if(		( x < F( std::numeric_limits< I >::lowest() + 1 ) ) 
			||	( x > F( std::numeric_limits< I >::max() - 1 ) ) || !std::isfinite( x ) )
			throw( "Floating point value x is outside range of the value type of this Rational_base." );
		I							n{ 1 }, d{};
		constexpr F eps			  = std::numeric_limits< F >::epsilon()*1e3;
		max_denom				  = ( max_denom < 10'000 ) ? 10'000 : max_denom;
		const bool negative		  = x < 0;
		x						  = negative ? -x : x;
		I			 				n0{}, d0{ 1 };
		while( true ) {
			const auto y		  = I( x );
			if( ( y != 0 ) && ( d > ( max_denom - d0 )/y ) )				break;
			const I n2			  = y*n + n0;	n0 = n; n = n2;
			const I d2			  = y*d + d0;	d0 = d; d = d2;
			x					 -= y;
			if( ( ( ( x >= 0 ) ? x : -x ) < eps ) || ( d >= max_denom ) )	break;
			x					  = 1.0/x;
		}
		return { negative ? -n : n, d };
	}

	template< typename Out, std::integral I >
	Out & operator<<(
		Out							  & out_,
		const Rational_base< I >		fr_
	) {	return out_ << std::format( "{}", fr_ );	}

}	// namespace pax

namespace std {
	template< std::integral I >
	struct formatter< pax::Rational_base< I > > : formatter< string > {
		constexpr auto format( const pax::Rational_base< I > fr_, format_context & ctx ) const {
			string res	  = ( fr_.denom() == 1 )	? std::format( "{}", fr_.num() )
													: std::format( "({}/{})", fr_.num(), fr_.denom() );
			return formatter< string >::format( res, ctx );
		}
	};
}	// namespace std

#undef what
