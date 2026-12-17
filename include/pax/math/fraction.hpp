//	Copyright (c) 2014-2026, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <numeric>		// std::gcd
#include <format>


namespace pax {

	/// A class to handle rational-like numbers.
	/// Interface based upon http://wg21.link/P1438
	template< std::signed_integral I >
	class Rational_base {
		using LL		  = long long;
		using Frac		  = Rational_base;
		I					n{}, d{ 1 };

	public:
		using value_type  = std::decay_t< I >;

		constexpr Rational_base()									=	default;
		constexpr Rational_base( const Frac & ) 					=	default;
		constexpr Rational_base( Frac && ) 							=	default;
		constexpr Rational_base & operator=( const Frac & )			=	default;
		constexpr Rational_base & operator=( Frac && )				=	default;

		constexpr Rational_base( LL n_ ) : n{ n_ } {}
		constexpr Rational_base( LL n_, LL d_ ) {
			auto			g = std::gcd( n_, d_ );
			g				= ( d_ >= 0 ) ? g : -g;
			n				= n_ / g;
			d				= d_ / g;
		}
		constexpr Frac & operator=( LL n_ )				  noexcept	{	n = n_;	d = 1;				return *this;	}
		constexpr Frac & assign( LL n_, LL d_ )			  noexcept	{	*this = { n_, d_ };			return *this;	}
	    constexpr void swap( Frac & b )					  noexcept	{	std::swap( n, b.n ); std::swap( d, b.d );	}

		constexpr Frac normalize() 					const noexcept	{	return { n, d };							}

		template< std::floating_point F >
		explicit constexpr operator F()				const noexcept	{	return F( n )/d;							}
		constexpr value_type num()					const noexcept	{	return n;									}
		constexpr value_type denum()				const noexcept	{	return d;									}
		constexpr value_type integral()				const noexcept	{	return n/d;									}
		constexpr Frac fractional()					const noexcept	{	return { ( ( n>=0 ) ? n : -n )%d, d };		}
	    explicit operator bool()					const noexcept	{	return n != 0;								}

		constexpr Frac & negate()						  noexcept	{	n = -n;						return *this;	}
		constexpr Frac & invert()						  noexcept	{	std::swap( n, d );			return *this;	}

		constexpr friend LL trunc( Frac b )				  noexcept	{	return b.n / b.d;							}

		constexpr friend LL floor( Frac b )				  noexcept	{
			const auto	q = b.n / b.d;		// truncates toward zero
			const auto	r = b.n % b.d;
		    return ( r != 0 && ( ( b.n < 0 ) != ( b.d < 0 ) ) ) ? --q : q;
		}

		constexpr friend LL ceil ( Frac b )				  noexcept	{
			const auto	q = b.n / b.d;		// truncates toward zero
			const auto	r = b.n % b.d;
		    return q + ( r > 0 );
		}

		constexpr friend LL round( Frac b )				  noexcept	{
			const auto	q = b.n / b.d;		// truncates toward zero
			const auto	r = b.n % b.d;
		    return ( 2*std::abs( r ) < b.d ) ? q : q + ( b.n < 0 ? -1 : 1 );
		}

		constexpr bool operator== ( Frac b )		const noexcept	{	return n == b.n && d == b.d;				}
		template< std::floating_point F >
		constexpr auto operator== ( F a )			const noexcept	{	return F( *this ) ==  a;					}
		template< std::floating_point F >
		constexpr friend auto operator== ( F a, Frac b )  noexcept	{	return a == F( b );							}

		constexpr auto operator<=>( Frac b )		const noexcept	{	return double( *this ) <=> double( b );		}
		template< std::floating_point F >
		constexpr auto operator<=>( F a )			const noexcept	{	return F( *this ) <=> a;					}
		template< std::floating_point F >
		constexpr friend auto operator<=>( F a, Frac b )  noexcept	{	return a <=> F( b );						}

		constexpr Frac   operator+()				const noexcept	{	return *this;								}
		constexpr Frac   operator-()				const noexcept	{	return { -n, d };							}

		constexpr Frac & operator++()					  noexcept	{	n += d;						return *this;	}
		constexpr Frac & operator--()					  noexcept	{	n -= d;						return *this;	}
		constexpr Frac   operator++( int )			const noexcept	{	auto n_ = n;	n += d;		return {n_,d};	}
		constexpr Frac   operator--( int )			const noexcept	{	auto n_ = n;	n -= d;		return {n_,d};	}

		constexpr Frac & operator+=( Frac b )			  noexcept	{	n  = n*b.d + b.n*d; d*=b.d;	return *this;	}
		constexpr Frac & operator-=( Frac b )			  noexcept	{	n  = n*b.d - b.n*d; d*=b.d;	return *this;	}
		constexpr Frac & operator*=( Frac b )			  noexcept	{	n *= b.n;		d *= b.d;	return *this;	}
		constexpr Frac & operator/=( Frac b )			  noexcept	{	n *= b.d;		d *= b.n;	return *this;	}

		constexpr Frac & operator+=( LL i )				  noexcept	{	n += i*d;					return *this;	}
		constexpr Frac & operator-=( LL i )				  noexcept	{	n -= i*d;					return *this;	}
		constexpr Frac & operator*=( LL i )				  noexcept	{	n *= i;						return *this;	}
		constexpr Frac & operator/=( LL i )				  noexcept	{	d *= i;						return *this;	}

		constexpr Frac   operator+( Frac b )		const noexcept	{	return { n*b.d + b.n*d, d*b.d };			}
		constexpr Frac   operator-( Frac b )		const noexcept	{	return { n*b.d - b.n*d, d*b.d };			}
		constexpr Frac   operator*( Frac b )		const noexcept	{	return { n*b.n, d*b.d };					}
		constexpr Frac   operator/( Frac b )		const noexcept	{	return { n*b.d, d*b.n };					}

		constexpr Frac   operator+( LL i )			const noexcept	{	return { n + i*d, d };						}
		constexpr Frac   operator-( LL i )			const noexcept	{	return { n - i*d, d };						}
		constexpr Frac   operator*( LL i )			const noexcept	{	return { i*n, d };							}
		constexpr Frac   operator/( LL i )			const noexcept	{	return { n, i*d };							}

		constexpr friend Frac operator+( LL i, Frac f )	  noexcept	{	return { i*f.d + f.n, f.d };				}
		constexpr friend Frac operator-( LL i, Frac f )	  noexcept	{	return { i*f.d - f.n, f.d };				}
		constexpr friend Frac operator*( LL i, Frac f )	  noexcept	{	return { i*f.n, f.d };						}
		constexpr friend Frac operator/( LL i, Frac f )	  noexcept	{	return { i*f.d, f.n };						}

		constexpr friend Frac abs( Frac b )				  noexcept	{	return { ( b.n >= 0 ) ? b.n : -b.n, b.d };	}
		// constexpr friend Frac reciprocal( Frac b )		  noexcept;
		// constexpr friend Frac pow( Frac b , unsigned p )  noexcept;
		
		constexpr friend void swap( Frac & a, Frac & b )  noexcept	{
			std::swap( a.n, b.n );		std::swap( a.d, b.d );
		}
	};
	
	using Rational = Rational_base< long long >;

}	// namespace pax

namespace std {
	template< std::integral I >
	struct formatter< pax::Rational_base< I > > : formatter< string > {
		constexpr auto format( const pax::Rational_base< I > fr_, format_context & ctx ) const {
			string					res = ( fr_.den == 1 )	? std::format( "{}", fr_.num )
															: std::format( "({}/{})", fr_.num, fr_.den );
			return formatter< string >::format( res, ctx );
		}
	};

	template< typename Out, std::integral I >
	Out & operator<<(
		Out									  & out_, 
		const pax::Rational_base< I >			fr_
	) {	return out_ << std::format( "{}", fr_ );							}
}	// namespace std
