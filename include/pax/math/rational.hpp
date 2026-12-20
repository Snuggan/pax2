//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <numeric>		// std::gcd
#include <cassert>		// assert
#include <format>

#define assert_rational( _r_ )	assert( ( ( _r_ ).valid() ) && "Denumerator is non-positive." )


namespace pax {

	/// A class to handle rational-like numbers.
	/// - The numerator and denumerator never have a common denominator != +-1.
	/// - The denumerator is always positive unless constructing it with a zero denumerator, doing invert() with a zero 
	///	  numerator, or after division by zero. All these are ub.
	/// - Interface based upon http://wg21.link/P1438
	template< std::signed_integral I_ >
	class Rational_base {
		using I			  = std::decay_t< I_ >;
		using Rat		  = Rational_base;
		I					n{}, d{ 1 };
		static constexpr I abs_( I i )					  noexcept	{	return ( i >= 0 ) ? i : -i;						}

	public:
		using value_type  = I;

		constexpr Rational_base()									=	default;
		constexpr Rational_base( const Rat & ) 						=	default;
		constexpr Rational_base( Rat && ) 							=	default;
		constexpr Rational_base & operator=( const Rat & )			=	default;
		constexpr Rational_base & operator=( Rat && )				=	default;

		/// Create a Rational without doing any gcd. Use when you know there is no gcd. Ub if d_ <= 0.
		static constexpr Rat raw( I n_, I d_ )	 		  noexcept	{
			Rat				temp{};						  // No gcd.
			temp.n		  = n_;
			temp.d		  = d_;
			assert_rational( temp );
			return temp;
		}

		constexpr Rational_base( I n_ ) : n{ n_ } {}

		/// Create a Rational removing any potential gcd. Ub if d_ == 0.
		constexpr Rational_base( I n_, I d_ ) 			  noexcept	:	n{ n_ }, d{ d_ } {
			auto g		  = std::gcd( n, d );			  // With gcd.
			g			  = ( d >= 0 ) ? g : -g;
			n			 /= g;
			d			 /= g;
			assert_rational( *this );
		}
		constexpr Rat & assign( I n_, I d_ )			  noexcept	{	return *this = { n_, d_ };						}
		constexpr Rat & operator=( I n_ )				  noexcept	{	n = n_;		d = 1;			return *this;		}
		constexpr void swap( Rat & r )					  noexcept	{	std::swap( n, r.n ); std::swap( d, r.d );		}

		template< std::floating_point F >
		explicit constexpr operator F()				const noexcept	{	return F( n )/F( d );							}
		explicit constexpr operator bool()			const noexcept	{	return n != 0;									}
		constexpr bool valid()						const noexcept	{	return d >  0;									}
		constexpr value_type num()					const noexcept	{	return n;										}
		constexpr value_type denum()				const noexcept	{	return d;										}
		constexpr Rat fraction()					const noexcept	{	return raw( abs_( n )%d, d );					}
		constexpr friend I trunc( Rat r )				  noexcept	{	return r.n / r.d;								}
		constexpr friend I mod  ( Rat r )				  noexcept	{	return r.n % r.d;								}
		constexpr friend I ceil ( Rat r )				  noexcept	{	return trunc(r) + ( mod(r) > 0 );				}
		constexpr friend I floor( Rat r )				  noexcept	{	return trunc(r) - ( mod(r) && ( r.n<0 ) );		}
		constexpr friend I round( Rat r )				  noexcept	{
										return trunc(r) + ( ( 2*abs_(mod(r)) >= r.d ) ? ( r.n<0 ? -1 : 1 ) : 0 );		}

		template< std::floating_point F >
		constexpr auto operator== ( F f )			const noexcept	{	return F( *this ) == f;							}
		constexpr bool operator== ( Rat r )			const noexcept	{	return ( n == r.n ) && ( d == r.d );			}

		template< std::floating_point F >
		constexpr auto operator<=>( F f )			const noexcept	{	return F( *this ) <=> f;						}
		constexpr auto operator<=>( Rat r )			const noexcept	{	return  ( n*r.d ) <=> ( d*r.n );				}

		constexpr friend Rat max( Rat r0, Rat r1 )		  noexcept	{	return ( r0 >= r1 ) ? r0 : r1;					}
		constexpr friend Rat min( Rat r0, Rat r1 )		  noexcept	{	return ( r0 <= r1 ) ? r0 : r1;					}

		constexpr Rat   operator+()					const noexcept	{	return *this;									}
		constexpr Rat   operator-()					const noexcept	{	return raw( -n, d );							}
		constexpr Rat & negate()						  noexcept	{	n = -n;						return *this;		}

		/// Swap numerator and denumerator. Ub if !b.
		constexpr Rat & invert()						  noexcept	{
													std::swap( n, d );	assert_rational( *this );	return *this;		}

		constexpr Rat & operator++()					  noexcept	{	n += d;						return *this;		}
		constexpr Rat & operator--()					  noexcept	{	n -= d;						return *this;		}
		constexpr Rat   operator++( int )				  noexcept	{	auto t = *this;	++*this;	return t;			}
		constexpr Rat   operator--( int )				  noexcept	{	auto t = *this;	--*this;	return t;			}

		constexpr Rat & operator+=( Rat r )				  noexcept	{	return *this = { n*r.d + d*r.n, d*r.d };		}
		constexpr Rat & operator-=( Rat r )				  noexcept	{	return *this = { n*r.d - d*r.n, d*r.d };		}
		constexpr Rat & operator*=( Rat r )				  noexcept	{	return *this = { n*r.n,			d*r.d };		}
		constexpr Rat & operator/=( Rat r )				  noexcept	{	return *this = { n*r.d,			d*r.n };		}

		constexpr friend Rat operator+( Rat r0, Rat r1 )  noexcept	{	return r0 += r1;								}
		constexpr friend Rat operator-( Rat r0, Rat r1 )  noexcept	{	return r0 -= r1;								}
		constexpr friend Rat operator*( Rat r0, Rat r1 )  noexcept	{	return r0 *= r1;								}
		constexpr friend Rat operator/( Rat r0, Rat r1 )  noexcept	{	return r0 /= r1;								}

		constexpr Rat & operator+=( I i )				  noexcept	{	n += i*d;					return *this;		}
		constexpr Rat & operator-=( I i )				  noexcept	{	n -= i*d;					return *this;		}
		constexpr Rat & operator*=( I i )				  noexcept	{	return *this = { n*i, d };						}
		constexpr Rat & operator/=( I i )				  noexcept	{	return *this = { n, d*i };						}

		constexpr friend Rat operator+( Rat r, I i )	  noexcept	{	return r += i;									}
		constexpr friend Rat operator-( Rat r, I i )	  noexcept	{	return r -= i;									}
		constexpr friend Rat operator*( Rat r, I i )	  noexcept	{	return r *= i;									}
		constexpr friend Rat operator/( Rat r, I i )	  noexcept	{	return r /= i;									}

		constexpr friend Rat operator+( I i, Rat r )	  noexcept	{	return r += i;									}
		constexpr friend Rat operator-( I i, Rat r )	  noexcept	{	return raw( i*r.d - r.n, r.d );					}
		constexpr friend Rat operator*( I i, Rat r )	  noexcept	{	return r *= i;									}
		constexpr friend Rat operator/( I i, Rat r )	  noexcept	{	return { i*r.d, r.n };							}

		constexpr friend Rat abs( Rat r )				  noexcept	{	return raw( abs_( r.n ), r.d );					}

		constexpr friend Rat pow( const Rat r, int p )	  noexcept	{
			if( p > 0 ) {
				Rat				temp{ r };
				while( --p ) {	temp.n *= r.n;	temp.d *= r.d;	}
				return temp;
			} else if( p == 0 )	return Rat{ 1 };
			  else				return pow( r, -p ).invert();
		}

		constexpr friend void swap( Rat & a, Rat & b )	  noexcept	{	a.swap( b );									}
	};

	using Rational		  = Rational_base< std::intmax_t >;
	using Rational16	  = Rational_base< std::int16_t >;
	using Rational32	  = Rational_base< std::int32_t >;
	using Rational64	  = Rational_base< std::int64_t >;

}	// namespace pax

namespace std {
	template< std::integral I >
	struct formatter< pax::Rational_base< I > > : formatter< string > {
		constexpr auto format( const pax::Rational_base< I > fr_, format_context & ctx ) const {
			string res	  = ( fr_.denum() == 1 )	? std::format( "{}", fr_.num() )
													: std::format( "({}/{})", fr_.num(), fr_.denum() );
			return formatter< string >::format( res, ctx );
		}
	};

	template< typename Out, std::integral I >
	Out & operator<<(
		Out									  & out_,
		const pax::Rational_base< I >			fr_
	) {	return out_ << std::format( "{}", fr_ );							}
}	// namespace std

#undef assert_rational
