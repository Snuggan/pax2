//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <cassert>		// assert
#include <format>


namespace pax {

	/// A class to handle rational-like numbers.
	/// - The numerator and denominator never have a common denominator (well, it is +-1).
	/// - The denominator is never negative.
	/// - There is no special handling of overflow. It just overflows.
	/// - The denominator is never zero unless constructing it with a zero denominator, doing invert() with a zero
	///	  numerator, or after division by zero. These cases are all ub.
	/// - Interface based upon http://wg21.link/P1438
	template< std::signed_integral I_ >
	class Rational_base {
		using I			  = std::decay_t< I_ >;
		using Rat		  = Rational_base;
		static constexpr auto abs_( auto t )			  noexcept	{	return ( t >= 0 ) ? t : -t;						}
		static constexpr Rat raw( I n_, I d_ )	 		  noexcept	{
			Rat				temp{};
			temp.n  = n_;	temp.d = d_;	// No gcd.
			assert( ( temp.d >= 0 )	&& "Rational: denumerator is negative (at raw)." );
			assert( ( temp.d != 0 )	&& "Rational: denumerator is zero (at raw)." );
			return temp;
		}
		I					n{}, d{ 1 };

	public:
		using value_type  = I;

		constexpr Rational_base()									=	default;
		constexpr Rational_base( const Rat & ) 						=	default;
		constexpr Rational_base( Rat && ) 							=	default;
		constexpr Rational_base & operator=( const Rat & )			=	default;
		constexpr Rational_base & operator=( Rat && )				=	default;

		/// Create a Rational removing any potential gcd. Ub if d_ == 0.
		constexpr Rational_base( I n_, I d_ ) 			  noexcept	:	n{ n_ }, d{ d_ } {
			while( d_ != 0 )	{ const I	t{ n_ % d_ };	n_ = d_;	d_ = t;	}	// Calculate gcd.
			n_				  = ( d >= 0 ) ? abs_( n_ ) : -abs_( n_ );				// Get correct sign.
			if( n_ != 1 )  		{ n/= n_;	d/= n_; }								// Remove gcd.
			assert( ( d >= 0 )	&& "Rational: denumerator is negative (at constructor)." );
			assert( ( d != 0 )	&& "Rational: denumerator is zero (at constructor)." );
		}

		constexpr Rational_base( I n_ )					  noexcept	:	n{ n_ } {}
		constexpr Rat & operator=( I n_ )				  noexcept	{	n = n_;		d = 1;			return *this;		}
		constexpr Rat & assign( I n_, I d_ )			  noexcept	{	return *this = { n_, d_ };						}
		constexpr void swap( Rat & r )					  noexcept	{	std::swap( n, r.n ); std::swap( d, r.d );		}
		constexpr friend void swap( Rat & a, Rat & b )	  noexcept	{	a.swap( b );									}

		template< std::floating_point F >
		explicit constexpr operator F()				const noexcept	{	return F( n )/F( d );							}
		explicit constexpr operator bool()			const noexcept	{	return n != 0;									}
		constexpr bool valid()						const noexcept	{	return d >  0;									}
		constexpr value_type num()					const noexcept	{	return n;										}
		constexpr value_type denom()				const noexcept	{	return d;										}
		constexpr Rat fraction()					const noexcept	{	return raw( abs_( n )%d, d );					}
		constexpr friend Rat abs( Rat r )				  noexcept	{	return raw( abs_( r.n ), r.d );					}
		constexpr friend I mod  ( Rat r )				  noexcept	{	return r.n % r.d;								}
		constexpr friend I trunc( Rat r )				  noexcept	{	return r.n / r.d;								}
		constexpr friend I floor( Rat r )				  noexcept	{	return trunc(r) - ( mod(r) && ( r.n<0 ) );		}
		constexpr friend I ceil ( Rat r )				  noexcept	{	return trunc(r) + ( mod(r) > 0 );				}
		constexpr friend I round( Rat r )				  noexcept	{	return trunc(r) +
															( ( 2*abs_( mod( r ) ) < r.d ) ? 0 : r.n < 0 ? -1 : 1 );	}

		template< std::floating_point F >
		constexpr bool operator==( F f )			const noexcept	{	return F( *this ) == f;							}
		constexpr bool operator==( I i )			const noexcept	{	return  ( n == i   ) && ( d == 1   );			}
		constexpr bool operator==( Rat r )			const noexcept	{	return  ( n == r.n ) && ( d == r.d );			}

		template< std::floating_point F >
		constexpr auto operator<=>( F f )			const noexcept	{	return F( *this ) <=> f;						}
		constexpr auto operator<=>( I i )			const noexcept	{	return  ( n     ) <=> ( d*i   );				}
		constexpr auto operator<=>( Rat r )			const noexcept	{	return  ( n*r.d ) <=> ( d*r.n );				}

		constexpr friend Rat min( Rat r0, Rat r1 )		  noexcept	{	return ( r0 <= r1 ) ? r0	: r1;				}
		constexpr friend Rat max( Rat r0, Rat r1 )		  noexcept	{	return ( r0 >= r1 ) ? r0	: r1;				}
		constexpr friend Rat dim( Rat r0, Rat r1 )		  noexcept	{	return ( r0 >= r1 ) ? r0-r1	: Rat{};			}

		constexpr Rat   operator!()					const noexcept	{	return !bool( *this );							}
		constexpr Rat   operator+()					const noexcept	{	return *this;									}
		constexpr Rat   operator-()					const noexcept	{	return raw( -n, d );							}
		constexpr Rat & negate()						  noexcept	{	n = -n;						return *this;		}

		/// Swap numerator and denominator. Ub if !*this.
		constexpr Rat & invert()						  noexcept	{
			assert( ( n != 0 )	&& "Rational: denumerator is zero (at invert)." );
			return *this = ( n >= 0 ) ? raw( d, n ) : raw( -d, -n );
		}

		constexpr Rat & operator++()					  noexcept	{	n += d;						return *this;		}
		constexpr Rat & operator--()					  noexcept	{	n -= d;						return *this;		}
		constexpr Rat   operator++( int )				  noexcept	{	auto t = *this;	++*this;	return t;			}
		constexpr Rat   operator--( int )				  noexcept	{	auto t = *this;	--*this;	return t;			}

		constexpr Rat & operator+=( Rat r )				  noexcept	{	return *this = { n*r.d + d*r.n, d*r.d };		}
		constexpr Rat & operator-=( Rat r )				  noexcept	{	return *this = { n*r.d - d*r.n, d*r.d };		}
		constexpr Rat & operator*=( Rat r )				  noexcept	{	return *this = { n*r.n,			d*r.d };		}
		constexpr Rat & operator/=( Rat r )				  noexcept	{	return *this = { n*r.d,			d*r.n };		}
		constexpr Rat & operator%=( Rat r )				  noexcept	{	return *this = ( *this/r ).fraction();			}
		constexpr friend Rat operator+( Rat r0, Rat r1 )  noexcept	{	return r0 += r1;								}
		constexpr friend Rat operator-( Rat r0, Rat r1 )  noexcept	{	return r0 -= r1;								}
		constexpr friend Rat operator*( Rat r0, Rat r1 )  noexcept	{	return r0 *= r1;								}
		constexpr friend Rat operator/( Rat r0, Rat r1 )  noexcept	{	return r0 /= r1;								}
		constexpr friend Rat operator%( Rat r0, Rat r1 )  noexcept	{	return r0 %= r1;								}

		constexpr Rat & operator+=( I i )				  noexcept	{	n += i*d;					return *this;		}
		constexpr Rat & operator-=( I i )				  noexcept	{	n -= i*d;					return *this;		}
		constexpr Rat & operator*=( I i )				  noexcept	{	return *this = { n*i, d };						}
		constexpr Rat & operator/=( I i )				  noexcept	{	return *this = { n, d*i };						}
		constexpr Rat & operator%=( I i )				  noexcept	{	return *this = ( *this/i ).fraction();			}
		constexpr friend Rat operator+( Rat r, I i )	  noexcept	{	return r += i;									}
		constexpr friend Rat operator-( Rat r, I i )	  noexcept	{	return r -= i;									}
		constexpr friend Rat operator*( Rat r, I i )	  noexcept	{	return r *= i;									}
		constexpr friend Rat operator/( Rat r, I i )	  noexcept	{	return r /= i;									}
		constexpr friend Rat operator%( Rat r, I i )	  noexcept	{	return r %= i;									}
		constexpr friend Rat operator+( I i, Rat r )	  noexcept	{	return r += i;									}
		constexpr friend Rat operator-( I i, Rat r )	  noexcept	{	return raw( i*r.d - r.n, r.d );					}
		constexpr friend Rat operator*( I i, Rat r )	  noexcept	{	return r *= i;									}
		constexpr friend Rat operator/( I i, Rat r )	  noexcept	{	return { i*r.d, r.n };							}
		constexpr friend Rat operator%( I i, Rat r )	  noexcept	{	return ( i/r ).fraction();						}

		// template< std::floating_point F > constexpr friend F operator+( Rat r, F f ) noexcept	{	return F( r ) + f;	}
		// template< std::floating_point F > constexpr friend F operator-( Rat r, F f ) noexcept	{	return F( r ) - f;	}
		// template< std::floating_point F > constexpr friend F operator*( Rat r, F f ) noexcept	{	return F( r ) * f;	}
		// template< std::floating_point F > constexpr friend F operator/( Rat r, F f ) noexcept	{	return F( r ) / f;	}
		// template< std::floating_point F > constexpr friend F operator%( Rat r, F f ) noexcept	{	return F( r ) % f;	}
		// template< std::floating_point F > constexpr friend F operator+( F f, Rat r ) noexcept	{	return f + F( r );	}
		// template< std::floating_point F > constexpr friend F operator-( F f, Rat r ) noexcept	{	return f - F( r );	}
		// template< std::floating_point F > constexpr friend F operator*( F f, Rat r ) noexcept	{	return f * F( r );	}
		// template< std::floating_point F > constexpr friend F operator/( F f, Rat r ) noexcept	{	return f / F( r );	}
		// template< std::floating_point F > constexpr friend F operator%( F f, Rat r ) noexcept	{	return f % F( r );	}

		constexpr friend Rat pow( Rat r, int p )		  noexcept	{
			if( p < 0 )		{	p	  = -p;			r.invert();		}
			Rat					rr	  = ( p & 1 ) ? r : Rat{ 1 };
			while( p > 1 )	{
				r.n	 *= r.n;	r.d	 *= r.d;
				if( ( p >>= 1 ) & 1 )	{	rr.n*= r.n;	rr.d*= r.d;	}
			}
			return rr;
		}

		constexpr friend Rat fma( Rat x, Rat y, Rat z )	  noexcept	{
			x.n *= y.n;			x.d *= y.d;
			return { x.n*z.d + z.n*x.d, x.d*z.d };
		}
	};

	using Rational		  = Rational_base< std::intmax_t >;
	using Rational16	  = Rational_base< std::int16_t >;
	using Rational32	  = Rational_base< std::int32_t >;
	using Rational64	  = Rational_base< std::int64_t >;
	namespace rational {
		using R			  = Rational;
		using R16		  = Rational16;
		using R32		  = Rational32;
		using R64		  = Rational64;
	}
	

	/// Create the approximate Rational of a floating point value.
	template< std::floating_point F >
	constexpr Rational float2rational( F x, std::intmax_t max_denom = 0 ) noexcept {
		using I = Rational::value_type;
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
