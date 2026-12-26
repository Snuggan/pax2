//	Copyright (c) 2014-2027, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <pax/concepts.hpp>		// traits:: stuff.
#include <utility>				// std::forward
#include <cmath>				// std::isfinite, std::isnan, ...


// For unit tests
#define PAX_CHECK_ABOUT_ZERO( __x__ )			DOCTEST_FAST_CHECK_EQ( pax::about_zero, __x__ )
#define PAX_CHECK_ABOUT_ZERO_FAIL( __x__ )		DOCTEST_FAST_CHECK_NE( pax::about_zero, __x__ )
#define PAX_CHECK_SIMILAR( __1__, __2__ )		DOCTEST_CHECK_MESSAGE( pax::similar( __1__, __2__ ), \
	"Not similar: ", __1__, " and ", __2__, "" )
#define PAX_CHECK_SIMILAR_FAIL( __1__, __2__ )	DOCTEST_CHECK_MESSAGE(!pax::similar( __1__, __2__ ), \
	"Are similar: ", __1__, " and ", __2__, "" )


namespace pax {

	/// Return true, iff all t_... are true.
	template< typename ...Ts >
	[[nodiscard]] constexpr bool all( Ts && ...ts_ )					noexcept	{
		return ( true && ... && static_cast< bool >( ts_ ) );
	}

	template< typename Pred, typename ...Ts >
		requires(( true && ... && std::is_invocable_r_v< bool, Pred, Ts > ))
	[[nodiscard]] constexpr bool all( Pred && pred_, Ts && ...ts_  )	noexcept	{
		return ( true && ... && pred_( ts_ ) );
	}

	/// Return true, iff at least one t_... is true.
	template< typename ...Ts >
	[[nodiscard]] constexpr bool any( Ts && ...ts_ )					noexcept	{
		return ( false || ... || static_cast< bool >( ts_ ) );
	}

	template< typename Pred, typename ...Ts >
		requires(( true && ... && std::is_invocable_r_v< bool, Pred, Ts > ))
	[[nodiscard]] constexpr bool any( Pred && pred_, Ts && ...ts_  )	noexcept	{
		return ( true || ... || pred_( ts_ ) );
	}

	/// Return true, iff no t_... is true.
	template< typename ...Ts >
	[[nodiscard]] constexpr bool none( Ts && ...ts_ )					noexcept	{
		return !( false || ... || static_cast< bool >( ts_ ) );
	}



	/// Return t_ < T{}.
	constexpr auto is_negative		  = []< typename T >( const T t_ )	noexcept	{
		if constexpr( std::is_unsigned_v< T > )					return false;
		else													return t_ < T{};
	};

	/// Return t_ >= T{}.
	constexpr auto is_non_negative  = []< typename T >( const T t_ )	noexcept	{
		if constexpr( std::is_unsigned_v< T > )					return true;
		else													return t_ >= T{};
	};

	/// Return t_ == T{}.
	constexpr auto is_zero			  = []< typename T >( const T t_ )	noexcept	{	return t_ == T{};	};

	/// Return t_ != T{}.
	constexpr auto is_non_zero		  = []< typename T >( const T t_ )	noexcept	{	return t_ != T{};	};

	/// Return t_ > T{}.
	constexpr auto is_positive		  = []< typename T >( const T t_ )	noexcept	{	return t_ >  T{};	};

	/// Return t_ <= T{}.
	constexpr auto is_non_positive	  = []< typename T >( const T t_ )	noexcept	{	return t_ <= T{};	};

	/// Return true iff t_ is finite.
	constexpr auto is_finite	  = []< typename T >( const T t_ )	noexcept	{
		if constexpr( std::numeric_limits< T >::has_infinity )	return std::isfinite( t_ );
		else													return true;
	};

	/// Return true iff t_ is a NaN.
	constexpr auto is_nan		  = []< typename T >( const T t_ )	noexcept	{
		if constexpr( std::numeric_limits< T >::has_quiet_NaN )	return std::isnan( t_ );
		else													return false;
	};



	struct Compare_impl {
		template< typename Cmp, typename A, typename B, typename ...Ts >
		static constexpr bool cmp0( A a_, B b_, Ts ...ts_ )			noexcept	{
			if constexpr( sizeof...( Ts ) == 0 )	return Cmp::cmp( a_, b_ );
			else									return Cmp::cmp( a_, b_ ) && cmp0< Cmp >( b_, std::forward< Ts >( ts_ )... );
		}

		template< typename A, typename B >
		static constexpr bool integral = std::is_integral_v< A > && std::is_integral_v< B >;

		struct eq {
			template< typename A, typename B >
			static constexpr bool cmp( A a_, B b_ )	noexcept	{
				if constexpr( integral< A, B > )	return std::cmp_equal( a_, b_ );
				else								return a_ == b_;
			}
		};
		struct ne {
			template< typename A, typename B >
			static constexpr bool cmp( A a_, B b_ )	noexcept	{
				if constexpr( integral< A, B > )	return std::cmp_not_equal( a_, b_ );
				else								return a_ != b_;
			}
			template< typename A, typename B, typename ...Ts >
			static constexpr bool cmp0( A a_, B b_, Ts ...ts_ )	noexcept	{
				if constexpr( sizeof...( Ts ) == 0 )	return cmp( a_, b_ );
				else									return cmp( a_, b_ ) || cmp0( b_, std::forward< Ts >( ts_ )... );
			}
		};
		struct lt {
			template< typename A, typename B >
			static constexpr bool cmp( A a_, B b_ )	noexcept	{
				if constexpr( integral< A, B > )	return std::cmp_less( a_, b_ );
				else								return a_ <  b_;
			}
		};
		struct le {
			template< typename A, typename B >
			static constexpr bool cmp( A a_, B b_ )	noexcept	{
				if constexpr( integral< A, B > )	return std::cmp_less_equal( a_, b_ );
				else								return a_ <= b_;
			}
		};
		struct ge {
			template< typename A, typename B >
			static constexpr bool cmp( A a_, B b_ )	noexcept	{
				if constexpr( integral< A, B > )	return std::cmp_greater_equal( a_, b_ );
				else								return a_ >= b_;
			}
		};
		struct gt {
			template< typename A, typename B >
			static constexpr bool cmp( A a_, B b_ )	noexcept	{
				if constexpr( integral< A, B > )	return std::cmp_greater( a_, b_ );
				else								return a_ >  b_;
			}
		};
	};

	/// Return true iff all arguments are sorted strictly ascending.
	constexpr auto lt = []< typename ...Ts >( Ts ...ts_ )	noexcept	{
		return Compare_impl::cmp0< Compare_impl::lt >( std::forward< Ts >( ts_ )... );
	};

	/// Return true iff all arguments are sorted weakly ascending.
	constexpr auto le = []< typename ...Ts >( Ts ...ts_ )	noexcept	{
		return Compare_impl::cmp0< Compare_impl::le >( std::forward< Ts >( ts_ )... );
	};

	/// Return true iff all arguments have equal value.
	constexpr auto eq = []< typename ...Ts >( Ts ...ts_ )	noexcept	{
		return Compare_impl::cmp0< Compare_impl::eq >( std::forward< Ts >( ts_ )... );
	};

	/// Return true iff any two arguments are unequal.
	constexpr auto ne = []< typename ...Ts >( Ts ...ts_ )	noexcept	{
		return Compare_impl::ne::cmp0( std::forward< Ts >( ts_ )... );
	};

	/// Return true iff all arguments are sorted weakly descending.
	constexpr auto ge = []< typename ...Ts >( Ts ...ts_ )	noexcept	{
		return Compare_impl::cmp0< Compare_impl::ge >( std::forward< Ts >( ts_ )... );
	};

	/// Return true iff all arguments are sorted strictly descending.
	constexpr auto gt = []< typename ...Ts >( Ts ...ts_ )	noexcept	{
		return Compare_impl::cmp0< Compare_impl::gt >( std::forward< Ts >( ts_ )... );
	};



	/// Always return a non-negative number.
	template< typename T >
	constexpr auto abs( const T t_ )						noexcept	{
		if constexpr( std::is_unsigned_v< T > )	return t_;
		else									return is_negative( t_ ) ? -t_ : t_;
	}

	/// Return the absolute difference of the arguments.
	template< typename A, typename B >
	constexpr auto abs_diff( A a_, B b_ )					noexcept	{
		return lt( a_, b_ ) ? ( b_ - a_ ) : ( a_ - b_ );
	}



	/// Return 0 <= a_ < b_, also with unsigned integers.
	template< typename A, typename B >
	constexpr bool in_range( A a_, B b_ )					noexcept	{
		return is_non_negative( a_ ) && lt( a_, b_ );
	}

	/// Return a_ <= b_ < c_, also with unsigned integers.
	template< typename A, typename B, typename C >
	constexpr bool in_range( A a_, B b_, C c_ )				noexcept	{
		return le( a_, b_ ) && lt( b_, c_ );
	}

	/// Can type To represent value from_?
	template< typename To, typename From >
	constexpr bool in_range( const From from_ ) 			noexcept	{
		return le( std::numeric_limits< To >::lowest(), from_, std::numeric_limits< To >::max() );
	}

	/// Can type From represent all values of type To?
	template< typename To, typename From >
	constexpr bool in_range() 								noexcept	{
		return le(	std::numeric_limits< From >::lowest(),	std::numeric_limits< To   >::lowest(),
					std::numeric_limits< To   >::max(),		std::numeric_limits< From >::max() 		);
	}



	/// Return the smallest of all t_.
	template< typename A, typename ...Ts >
	constexpr auto min( const A a_, Ts && ...ts_ ) 			noexcept	{
		if constexpr( sizeof...( Ts ) == 0u )				return a_;
		else {
			if constexpr( std::numeric_limits< A >::quiet_NaN() ) 
				if( is_nan( a_ ) )							return a_;
			const auto b = min( std::forward< Ts >( ts_ )... );
			return lt( a_, b ) ? a_ : b;
		}
	}

	/// Return the largest of all t_.
	template< typename A, typename ...Ts >
	constexpr auto max( const A a_, Ts && ...ts_ )			noexcept	{
		if constexpr( sizeof...( Ts ) == 0u )				return a_;
		else {
			if constexpr( std::numeric_limits< A >::quiet_NaN() ) 
				if( is_nan( a_ ) )							return a_;
			const auto b = max( std::forward< Ts >( ts_ )... );
			return gt( a_, b ) ? a_ : b;
		}
	}

	/// Returns the "middle" value of three arguments.
	template< typename T >
	constexpr T mid( T t0_, T t1_, T t2_ ) 					noexcept	{
		if constexpr( std::numeric_limits< T >::quiet_NaN() ) 
			if( is_nan( t0_ ) || is_nan( t1_ ) )			return std::numeric_limits< T >::quiet_NaN();

		return lt( t0_, t1_ )	? ( lt( t1_, t2_ ) ? t1_ : lt( t2_, t0_ ) ? t0_ : t2_ )
								: ( lt( t0_, t2_ ) ? t0_ : lt( t2_, t1_ ) ? t1_ : t2_ );
	}



	/// Keeps track of min/max values. Given prior values, one could be constructed by the function minmax( ... ).
	template< typename T >
	class Minmax {
		T	m_values[ 2 ];

	public:
		using value_type	  = T;

		constexpr Minmax()	noexcept
			: m_values{ std::numeric_limits< value_type >::max(), std::numeric_limits< value_type >::lowest() } {};

		constexpr Minmax( const T t_ )						noexcept	:	m_values{ t_, t_ } {}
		constexpr Minmax( const Minmax & ) 					noexcept	=	default;
		constexpr Minmax( Minmax && ) 						noexcept	=	default;
		constexpr Minmax & operator=( const Minmax & )		noexcept	=	default;
		constexpr Minmax & operator=( Minmax && )			noexcept	=	default;

		template< typename ...Ts >
		constexpr Minmax( const T a_, Ts && ...ts_ )		noexcept	:	Minmax( a_ ) {	( *this << ... << ts_ );	}


		/// Accumulate a value.
		template< typename U >
		constexpr Minmax & operator<<( const U u_ )			noexcept	{
			m_values[ 0 ] = pax::min( u_, min() );
			m_values[ 1 ] = pax::max( u_, max() );
			return *this;
		}

		/// Accumulate a value.
		constexpr Minmax & operator<<( const Minmax & u_ )	noexcept	{
			m_values[ 0 ] = pax::min( u_.min(), min() );
			m_values[ 1 ] = pax::max( u_.max(), max() );
			return *this;
		}

		/// Are we still in the default state?
		constexpr bool empty()							const noexcept	{	return min() > max();					}

		/// What is the smallest value?
		constexpr value_type min()						const noexcept	{	return m_values[ 0 ];					}

		/// What is the largest value?
		constexpr value_type max()						const noexcept	{	return m_values[ 1 ];					}
		
		template< std::size_t I >						requires( I < 2 )
		constexpr friend T get( const Minmax & mm_ )	noexcept		{	return mm_.m_values[ I ];				}
	};

	template< typename T > struct Serialize;
	template< typename T >
	struct Serialize< Minmax< T > > {
		template< typename J >
		static void assign(
			J								  & j_,
			const Minmax< T >				  & minmax_
		) {
			j_[ "min" ] = minmax_.min();
			j_[ "max" ] = minmax_.max();
		}
	};


	template< typename T, unsigned Digits = -1u > constexpr T Delta	  = T{};
	template< std::floating_point F, unsigned Digits = -1u >
	constexpr F Delta< F, Digits >									  = F{ 0.1 } * Delta< F, Digits - 1 >;
	template< std::floating_point F > constexpr F Delta< F,  0u >	  = F{ 1 };
	template< std::floating_point F > constexpr F Delta< F, -1u >	  = 100*std::numeric_limits< F >::epsilon();

	/// The special floating point case uses a small interval within wich it is equality.
	template< unsigned Digits = -1u >
	class About {
		template< typename T >
		static constexpr auto abs_( T t )				  noexcept	{	return ( t >= T{} ) ? t : -t;				}

		template< typename T, T delta >
		static constexpr bool comp( T t, T t_ )			  noexcept	{
							return ( ( t >= t_ ) ? t-t_ : t_-t ) < ( abs_( t ) + abs_( t_ ) )*delta;				}

	public:
		template< typename T >
		constexpr bool operator==( const T t )		const noexcept	{
			if constexpr( std::is_integral_v< T > )	return !t;
			else									return abs_( t ) <= Delta< T, Digits >;
		}

		template< typename T, typename T_ >
		constexpr bool operator()( T t, T_ t_ )		const noexcept	{
			using TT = std::common_type_t< T, T_ >;
			static constexpr auto d = ( Digits != -1u ) 			? Delta< TT, Digits > 
									: ( Delta< T > >= Delta< T_ > ) ? Delta< T > : Delta< T_ >;
			if constexpr( std::is_integral_v< TT > )
					return std::cmp_equal( t, t_ );
			else	return ( t == t_ ) ||	( t	? ( t_ ? comp< TT, d >( t, t_ )	: operator==( t ) )
												: ( t_ ? operator==( t_ )		: true    		) );
		}
	};

	constexpr auto about_zero								= About<>{};
	constexpr auto similar									= About<>{};
	template< unsigned Digits >	constexpr auto about_zeroN	= About< Digits >{};
	template< unsigned Digits >	constexpr auto similarN		= About< Digits >{};
	
	template< typename Out, unsigned D >
	Out & operator<<( Out & out_, About< D > )	{	return out_ << "~0";			}

}	// namespace pax
