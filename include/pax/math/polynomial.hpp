// Implements a polynomial class with comparison, arithmetic operators, and various support functions.
// - For static sizes (`N != dynamic_extent`) it is all `constexpr`, so `Polynomial` can be used/initialised during compilation.
// - Everything is noexcept.
// - You can use the Horner template for evaluating polynomials, but other templates or structs may be used. 
// - The Horner template implements three variants. horner_fma_even and horner_fma_odd igonre every 2nd term for better 
//   efficiency. horner_fma use all coefficients. 
// - The template is simple and does not have other constructors than those in the base templates: std::vector for 
//   N == std::dynamic_extent and std::array otherwise. Use the ´polynomial(...)´ functions instead.
// - The full functionality of the base templates is available.
// - This file also implements a number of named polynomials, such as Bessel, Chebyshev, Hermite...
//
//	Copyright (c) 2026-2027, Peder Axensten, all rights reserved.
//	Contact: peder ( at ) axensten.se

#pragma once
#include <span>
#include <array>
#include <vector>
#include <algorithm>	// std::ranges::equal, std::lexicographical_compare_three_way, etc.
#include <cmath>		// std::fma
#include <format>

#include <numeric>		// std::gcd
#include <iostream>


namespace pax {
	namespace poly {
		template< typename A >
		concept algebraic_ = requires( std::decay_t< A > a, const A b, const int i ) {
			++a;		--a;		a++;		a--;
			a =  b;		-b;			b == b;		b != b;
			b <  b;		b <= b;		b >= b;		b >  b;
			a += b;		a -= b;		a *= b;		a /= b;
			a += i;		a -= i;		a *= i;		a /= i;
			b +  b;		b -	 b;		b *  b;		b /  b;
			i +  b;		i -	 b;		i *  b;		i /  b;
			b +  i;		b -	 i;		b *  i;		b /  i;
		};

		template< typename ... F >	concept floating	= ( std::floating_point < std::decay_t< F > > && ... );
		template< typename A >		concept algebraic   = floating< A > || algebraic_< A >;

		
		template< typename A >	struct what_all_coeffs;
		template< typename A >	struct what_even_coeffs;
		template< typename A >	struct what_odd_coeffs;

		template< typename A >	constexpr bool is_all_coeffs  =	std::is_same_v< A, typename  what_all_coeffs< A >::type >;
		template< typename A >	constexpr bool is_even_coeffs =	std::is_same_v< A, typename what_even_coeffs< A >::type > 
																|| is_all_coeffs< A >;
		template< typename A >	constexpr bool is_odd_coeffs  =	std::is_same_v< A, typename  what_odd_coeffs< A >::type > 
																|| is_all_coeffs< A >;
		template< typename A >	constexpr bool is_every_2nd_coeff_v	= ( is_even_coeffs< A > + is_odd_coeffs< A > == 1 );

		/// Change odd for even and vice versa.
		template< std::size_t n, typename Algo >
		class flip_even_and_odd {
			static_assert( n != std::dynamic_extent, "You need to rethink..." );
			template< bool, bool >	struct meta;
			template< typename Meta, int i >			struct flip		:	what_all_coeffs < Algo > {};
			template< int i >	struct flip< meta< true, false >, i >	:	what_even_coeffs< Algo > {};
			template< int i >	struct flip< meta< false, true >, i >	:	what_odd_coeffs < Algo > {};
		public:
			using type   = flip< std::conditional_t< n & 1,	meta< is_odd_coeffs< Algo >, is_even_coeffs< Algo > >, 
															meta< is_even_coeffs< Algo >, is_odd_coeffs< Algo > > >, 42 >::type;
		};
		template< std::size_t n, typename Algo >	using flip_even_and_odd_t = flip_even_and_odd< n, Algo >::type;
	}

	template< typename T >
	[[nodiscard]] inline constexpr auto fma( const T m0_, const T m1_, const T a_ ) noexcept {
		return m0_ * m1_ + a_;
	}

	template< poly::floating F >
	[[nodiscard]] inline constexpr F fma( const F m0_, const F m1_, const F a_ ) noexcept {
#		if defined( __cpp_lib_constexpr_cmath )	// Can use std::fma at compile time.
			return std::fma( m0_, m1_, a_ );
#		else									// Can't use std::fma at compile time.
#			warning( "std::fma is not constexpr in the std library used." )
			// Use std::fma during run-time and the naive implementation otherwise.
			if consteval	{	return			 m0_ * m1_ + a_;	}
			else			{	return std::fma( m0_,  m1_,  a_ );	}
#		endif
	}
	template< poly::algebraic F >
	[[nodiscard]] inline constexpr F fma( const F m0_, const F m1_, const F a_ ) noexcept {
		return m0_ * m1_ + a_;
	}

	/// Horner's iterative method using std::fma. Specify if even or odd coeffs only – or both.
	template< bool even_coeffs, bool odd_coeffs >	requires( even_coeffs || odd_coeffs )
	class Horner {
		static  constexpr bool odd_coeffs_only	= !even_coeffs &&  odd_coeffs;
		static  constexpr bool every_2nd_coeff	= ( even_coeffs + odd_coeffs == 1 );

		template< std::size_t N, poly::algebraic F, std::size_t N0 >
		static constexpr F quick( const std::span< F, N0 > p_, const auto x_ ) noexcept {
			if constexpr( N <= 1+every_2nd_coeff+odd_coeffs_only )	return p_[ N0-1 ];
			else return fma( x_, quick< N-1-every_2nd_coeff >( p_, x_ ), p_[ N0-N+odd_coeffs_only ] );
		}

	public:
		template< poly::algebraic F, std::size_t N >
		[[nodiscard]] static constexpr F operator()(
			const std::span< F, N >			p_,
			const std::type_identity_t< F >	x_
		) noexcept {
			std::decay_t< F >		res;
			const auto xx		= every_2nd_coeff ? x_*x_ : x_;		// Optimisation when enery 2nd coeff is zero.
			if 		constexpr( N <= 0+odd_coeffs_only )	return {};
			else if constexpr( N != std::dynamic_extent ) {
				static constexpr auto NN = N - ( every_2nd_coeff && ( ( N & 1u ) == odd_coeffs_only ) );
				res				= quick< NN >( std::span< F, NN >{ p_.data(), NN }, xx );
			} else {												// If every_2nd_coeff, p_.end() might be out of sync...
				auto	itr		= p_.end() - ( every_2nd_coeff && ( ( p_.size() & 1u ) == odd_coeffs_only ) );
				res				= ( p_.begin() == itr ) ? 0 : *( --itr );
				while( itr > p_.begin() + odd_coeffs_only ) {
					if constexpr( every_2nd_coeff )	--itr;			// Optimisation when enery 2nd coeff is zero.
					res			=	fma( xx, res, *( --itr ) );
				}
			}
			return odd_coeffs_only ? res*x_ : res;
		}
	};

	using horner_fma	  = Horner< true,  true  >;		///< Quick Horner algorithm using fma, if available.
	using horner_fma_even = Horner< true,  false >;		///< Quicker, use this when odd coeffs may be ignored.
	using horner_fma_odd  = Horner< false, true  >;		///< Quicker, use this when even coeffs may be ignored.
	using horner_default  = horner_fma;

	namespace poly {
		template< bool E, bool O >	struct what_all_coeffs	< Horner< E, O > >	{	using type = horner_fma;		};
		template< bool E, bool O >	struct what_even_coeffs < Horner< E, O > >	{	using type = horner_fma_even;	};
		template< bool E, bool O >	struct what_odd_coeffs	< Horner< E, O > >	{	using type = horner_fma_odd;	};
	}


	/// Implements a polynomial that uses Algo to calculate the polynomial for a given x.
	template< typename Algo = horner_default, poly::algebraic F = double, std::size_t N = std::dynamic_extent >
	class Polynomial : public std::conditional_t< N == std::dynamic_extent,	std::vector< std::decay_t< F > >, 
																			std::array < std::decay_t< F >, N > > {
		template< bool Addition, typename Algo_, poly::algebraic F_, std::size_t N_ >
		[[nodiscard]] constexpr auto do_add_sub( const Polynomial< Algo_, F_, N_ > & p_ )	const noexcept	{
			// If Algo and Algo_ are the same, use it.
			using A = std::conditional_t<std::is_same_v<Algo, Algo_>, Algo, typename poly::what_all_coeffs<Algo>::type >;
			Polynomial< A, std::decay_t< std::common_type_t< F, F_> >, std::max( N, N_ ) >	p{};
			if constexpr( !p.is_static )			p.resize( std::max( this->size(), p_.size() ) );

			auto 									itr = p.begin();
			std::copy( this->begin(), this->end(), itr );
			if constexpr( Addition )				for( const auto x1 : p_ )	*( itr++ ) += x1;
			else									for( const auto x1 : p_ )	*( itr++ ) -= x1;
			return p;
		}

		template< bool, bool >		struct meta;
		template< typename Algo_ >	using metaA = meta< poly::is_even_coeffs< Algo_ >, poly::is_odd_coeffs< Algo_ > >;

		template< typename Algo_, poly::algebraic F_, std::size_t N_, std::size_t N0 >
		class mul_div_type { 
			template< typename Meta0, typename Meta1 >			struct mul_div	: poly::what_all_coeffs < Algo > {};
			template< bool A >	struct mul_div< meta< A, !A >, meta<  A, !A > >	: poly::what_even_coeffs< Algo > {};
			template< bool A >	struct mul_div< meta< A, !A >, meta< !A,  A > >	: poly::what_odd_coeffs < Algo > {};
			using mul_div_t   = mul_div< metaA< Algo >, metaA< Algo_ > >::type;
		public:
			using type		= Polynomial<	mul_div_t, std::decay_t< std::common_type_t< F, F_ > >, 
										( N != std::dynamic_extent && N_ != std::dynamic_extent ) ? N0 : std::dynamic_extent >;	
		};

		template< typename Algo_, poly::algebraic F_, std::size_t N_ >
		class compose_type { 
			template< typename Meta0, typename Meta1 >			struct compose	: poly::what_all_coeffs < Algo > {};
			template< bool A >	struct compose< meta< true, false >, meta< A, !A > > : poly::what_even_coeffs< Algo > {};
			template< bool A >	struct compose< meta< false, true >, meta< A, !A > > : // gcc want at one template argument. 
									std::conditional_t< A, poly::what_even_coeffs< Algo >, poly::what_odd_coeffs< Algo > > {};
			using compose_t   = compose< metaA< Algo >, metaA< Algo_ > >::type;
			static constexpr std::size_t R = !N ? 0 : !N_ ? 1 : ( N - 1 ) * ( N_ - 1 ) + 1;
		public:
			using type		= Polynomial<	compose_t, std::decay_t< std::common_type_t< F, F_ > >, 
								( N != std::dynamic_extent && N_ != std::dynamic_extent ) ? R : std::dynamic_extent >;	
		};

		template< typename Algo_, poly::algebraic F_, std::size_t N_quotient, std::size_t N_remainder >
		struct DivisionResult {
			Polynomial< Algo_, F_, N_quotient >		quotient{};
			Polynomial< Algo,  F_, N_remainder >	remainder{};
		};

	public:
		using element_type					= F;
		using value_type					= std::decay_t< element_type >;
		static constexpr std::size_t extent	= N;			///< Could be std::dynamic_extent.
		static constexpr bool is_static		= extent != std::dynamic_extent;
		using algorithm						= Algo;		///< Algorithm used to calculate a value at x.
		static constexpr bool every_2nd_coeff = poly::is_every_2nd_coeff_v< algorithm >;

		/// Return a copy of *this, but with coefficient type FF. 
		template< poly::algebraic FF >
		[[nodiscard]] constexpr auto cast()											const noexcept	{
			Polynomial< Algo, FF, N >		res{};
			if constexpr( !is_static )		res.resize( this->size() );
			auto itr					  = res.begin();
			for( const auto c : *this )		*( itr++ ) = FF( c );
			return res;
		}

		/// The polynomial's degree. Polynomials with zero or one item have degrre 0. 
		[[nodiscard]] constexpr std::size_t degree()										const noexcept	{
			auto	itr  =  this->end();
			while( ( itr != this->begin() ) && !*( --itr ) );
			return   itr -  this->begin();
		}

		/// Evaluate the polynomial at x_, using the algorithm Algo.
		[[nodiscard]] constexpr value_type operator()( const F x_ )							const noexcept	{
			return Algo::operator()( std::span< const F, N >( *this ), x_ );
		}

		/// Compose a new polynomial f( g_( x ) ), where f is *this.
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >
		[[nodiscard]] constexpr auto operator()( const Polynomial< Algo_, F_, N_ > & q_ )	const noexcept	{
			typename compose_type< Algo_, F_, N_ >::type	res{};
			using FF						  = std::common_type_t< F, F_ >;
			const std::size_t R				  = degree()*q_.degree() + 1;
			if constexpr( !res.is_static )		res.resize( R );

			for( std::size_t i = this->size(); i-- > 0; ) {
				for( std::size_t k = R; k-- > 0; ) {
					FF							sum{};
					for( std::size_t j = 0; ( j < q_.size() ) && ( j <= k ); ++j )
						sum					  = fma( res[ k - j ], FF( q_[ j ] ), sum );
					res[ k ]				  = sum;
				}
				res.front()					 += this->operator[]( i );
			}
			return res;
		}

		/// Add a scalar to all coefficients of this polynomial.
		constexpr auto & operator+=( const F x_ )											noexcept		{
			for( auto & x : *this )			x += x_;
			return *this;
		}

		/// Add a scalar to all coefficients of a [copy of this] polynomial.
		[[nodiscard]] constexpr auto operator+( const F x_ )								const noexcept	{
			return Polynomial( *this ) += x_;
		}

		/// Add a scalar to all coefficients of a [copy of this] polynomial.
		[[nodiscard]] friend constexpr auto operator+(
			const std::type_identity_t< F >		x_,
			const Polynomial					& p_
		) noexcept {	return p_ + x_;				}

		/// Add a polynomial to this polynomial.
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >						requires( N >= N_ )
		constexpr auto & operator+=( const Polynomial< Algo_, F_, N_ > & p_ )				noexcept		{
			if constexpr( !is_static )	this->resize( std::max( this->size(), p_.size() ) );
			for( auto itr = this->begin(); const auto x : p_ )	*( itr++ ) += x;
			return *this;
		}

		/// Add a polynomial to a [copy of this] polynomial.
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >
		[[nodiscard]] constexpr auto operator+( const Polynomial< Algo_, F_, N_ > & p_ )	const noexcept	{
			return do_add_sub< true >( p_ );
		}

		/// Subtract a scalar from all coefficients of this polynomial.
		constexpr auto & operator-=( const F x_ )											noexcept		{
			for( auto & x : *this )					x -= x_;
			return *this;
		}

		/// Subtract a scalar from all coefficients of a [copy of this] polynomial.
		[[nodiscard]] constexpr auto operator-( const F x_ )								const noexcept	{
			return *this + -x_;
		}

		/// Subtract all coefficients of a [copy of this] polynomial from a scalar.
		[[nodiscard]] friend constexpr auto operator-(
			const std::type_identity_t< F >			x_,
			Polynomial								p_
		) noexcept {
			for( auto & x : p_ )					x = x_ - x;
			return p_;
		}

		/// Subtract a polynomial from this polynomial.
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >						requires( N >= N_ )
		constexpr auto & operator-=( const Polynomial< Algo_, F_, N_ > & p_ )				noexcept		{
			if constexpr( !is_static )	this->resize( std::max( this->size(), p_.size() ) );
			for( auto itr = this->begin(); const auto x : p_ )	*( itr++ ) -= x;
			return *this;
		}

		/// Subtract a polynomial from a [copy of this] polynomial.
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >
		[[nodiscard]] constexpr auto operator-( const Polynomial< Algo_, F_, N_ > & p_ )	const noexcept	{
			return do_add_sub< false >( p_ );
		}

		/// Multiply a scalar to all coefficients of this polynomial.
		constexpr auto & operator*=( const F x_ ) 											noexcept		{
			for( auto & x : *this )					x *= x_;
			return *this;
		}

		/// Multiply a scalar to all coefficients of a [copy of this] polynomial.
		[[nodiscard]] constexpr auto operator*( const F x_ )								const noexcept	{
			return Polynomial( *this ) *= x_;
		}

		/// Multiply a scalar to all coefficients of a [copy of this] polynomial.
		[[nodiscard]] friend constexpr auto operator*(
			const std::type_identity_t< F >			x_,
			const Polynomial					& p_
		) noexcept {	return p_ * x_;				}

		/// Multiply a polynomial to a [copy of this] polynomial.
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >
		[[nodiscard]] constexpr auto operator*( const Polynomial< Algo_, F_, N_ > & p_ )	const noexcept 
		->typename mul_div_type< Algo_, F_, N_, N + !N + N_ + !N_ - 1 >::type {
			if( poly::is_every_2nd_coeff_v< Algo_ > && ( !poly::is_every_2nd_coeff_v< Algo > || ( p_.size() < this->size() ) ) )
				return p_ * *this;					// It is more advantageous to do it in reverse order.
			else {
				typename mul_div_type< Algo_, F_, N_, N + !N + N_ + !N_ - 1 >::type		p{};
				if constexpr( !p.is_static )		p.resize( this->size() + p_.size() - 1 );
				auto 								itr = p.begin();
				for( const auto c0 : *this ) {
					if( c0 ) {						// Skip zoro-valued coeffs.
						for( const auto c1 : p_ ) {
							*itr = fma< std::common_type_t< F, F_ > >( c0, c1, *itr );
							++itr;
						}
						itr -= p_.size() - 1;
					} else	++itr;
				}
				return p;
			}
		}

		/// Divide all coefficients of this polynomial by a scalar.
		constexpr auto & operator/=( const F x_ )											noexcept		{
			for( auto & x : *this )					x /= x_;
			return *this;
		}

		/// Divide all coefficients of a [copy of this] polynomial by a scalar.
		[[nodiscard]] constexpr auto operator/( const F x_ )								const noexcept	{
			return Polynomial( *this ) /= x_;
		}

		/// Divide a [copy of this] polynomial by another polynomial.
		/// "A Generalization of Synthetic Division and A General Theorem of Division of Polynomials", by Lianghuo Fan.
		template< typename Algo_, poly::algebraic F_, std::size_t N_divisor >
			requires( ( ( N >= N_divisor ) || ( N_divisor == std::dynamic_extent ) ) && ( N_divisor > 0 ) )
		[[nodiscard]] constexpr auto operator/( const Polynomial< Algo_, F_, N_divisor > & divisor ) const noexcept {
			typename mul_div_type< Algo_, F_, N_divisor, N - N_divisor + 1 >::type	q{};
			const std::size_t			d0		  = this->degree();
			const std::size_t			d1		  = divisor.degree();
			if( d0 < d1 )							return q;
			const std::size_t			d		  = ( d0 > d1 ) ? d0 - d1 : 0;
			// Divisor's leading coefficient cannot be zero for statically sized polynoms:
			if constexpr( q.is_static ) {	if( d1 + !N_divisor != N_divisor ) 
				q[d] = bool( "Divisor's leading coefficient cannot be zero for statically sized polynoms." )/divisor[d1];
			} else									q.resize( d + 1 );

			q[ d ]								  = this->operator[]( d0 ) / divisor[ d1 ];
			for( std::size_t i=d; i>0; ) {
				--i;
				q[ i ]							  = this->operator[]( d1 + i );
				const std::size_t 		stop	  = ( ( d < d1 ) || ( d0-i <= d1+d1 ) ) ? d-i : d1;
				for( std::size_t j=1; j<=stop; ++j ) 
					q[ i ]						  = fma< std::common_type_t<F,F_> >( -q[ i + j ], divisor[ d1-j ], q[ i ] );
				q[ i ] 							 /= divisor[ d1 ];
			}
			return q;
		}

		/// The remainder of dividing this polynomial with another one.
		template< typename Algo_, poly::algebraic F_, std::size_t N_divisor >
			requires( ( ( N >= N_divisor ) || ( N_divisor == std::dynamic_extent ) ) && ( N_divisor > 0 ) )
		[[nodiscard]] constexpr auto operator%( const Polynomial< Algo_, F_, N_divisor > & divisor ) const noexcept {
			// return divide( divisor ).remainder;

			const std::size_t d0				  = degree();
			const std::size_t d1				  = divisor.degree();
			if( d0 < d1 )							return *this;

			using type	= typename mul_div_type< Algo_, F_, N_divisor, N - N_divisor + 1 >::type;
			Polynomial< typename type::algorithm, typename type::value_type >	res{};
			if( d1 == 0 )							return res;
			res.assign( this->begin(), this->begin() + d0 + !this->empty() );
			if( d0 < d1 )							return res;

			const auto leading					  = divisor[ d1 ];
			while( res.size() >= d1+1 ) {
				const std::size_t shift			  = res.size() - ( d1+1 );
				const auto factor				  = res.back()/leading;
				for( std::size_t j{}; j<=d1; ++j )
					res[ shift + j ]			 -= factor*divisor[ j ];
				while( !res.empty() && !res.back() ) res.pop_back();
			}
			return res;
		}

		/// Calculates both quotidient and remainder of a division of a [copy of this] polynomial by another polynomial.
		template< typename Algo_, poly::algebraic F_, std::size_t N_divisor >
			requires( ( ( N >= N_divisor ) || ( N_divisor == std::dynamic_extent ) ) && ( N_divisor > 0 ) )
		[[nodiscard]] constexpr auto divide( const Polynomial< Algo_, F_, N_divisor > & divisor ) const noexcept {
			using q_type	= typename mul_div_type< Algo_, F_, N_divisor, N - N_divisor + 1 >::type;
			DivisionResult< typename q_type::algorithm, typename q_type::value_type, q_type::extent, 
				q_type::is_static ? N_divisor - 1 : std::dynamic_extent > 		res{ *this / divisor };
			const std::size_t			d0		  = this->degree();
			const std::size_t 			d1		  = divisor.degree();
			if( d0 < d1 ) {
				const std::size_t 		count	  = d0 + !this->empty();
				if constexpr( !q_type::is_static )	res.remainder.resize( count );
				std::copy_n( this->begin(), count,  res.remainder.begin() );
				return res;
			}			const std::size_t 			d_		  = d0 + 1 - d1;
			if constexpr( !q_type::is_static )		res.remainder.resize( d1 );
			for( std::size_t d = 0; d < d1; ++d ) {
				res.remainder[ d ]				  = this->operator[]( d );
				for( std::size_t i = 0; i < d_; ++i )
					if( ( i <= d ) && ( d - i <= d1 ) )
						res.remainder[ d ]		  = fma< std::common_type_t< F, F_ > >( -res.quotient[ i ], 
																	  divisor[ d - i ], res.remainder[ d ] );
			}
			return res;
		}

		/// Shift the polynomial. Same as (but quicker than) multiplying by x^n.
		template< int n >
		[[nodiscard]] constexpr auto shift()												const noexcept	{
			static constexpr std::size_t N0	  =	!is_static ? N : std::max< int >( int( N ) + n, 0 );
			using A							  = poly::flip_even_and_odd_t< ( n<0 ) ? 0u-n : 0u+n, Algo >;
			Polynomial< A, value_type, N0 >		res{};
			if constexpr( n >= 0 ) {
				const auto offset			  = std::size_t( n );
				if constexpr (!res.is_static)	res.resize(this->size() + offset );
				std::copy(this->begin(), this->end(), res.begin() + offset );
			} else {
				constexpr auto offset		  = std::size_t( -( n + 1 ) ) + 1u; // safe even when n == INT_MIN
				if constexpr( !res.is_static )	res.resize( this->size() > offset ? this->size() - offset : 0 );
				if( this->size() > offset )		std::copy( this->begin() + offset, this->end(), res.begin() );
			}
			return res;
		}

		/// Derivate this polynomial.
		[[nodiscard]] constexpr auto derivate()												const noexcept	{
			static constexpr std::size_t N0	  = !is_static ? std::dynamic_extent : N ? N - 1 : 0;
			auto res						  = Polynomial< poly::flip_even_and_odd_t< 1, Algo >, value_type, N0 >{};
			if constexpr( !is_static )			if( this->size() )	res.resize( this->size() - 1 );

			std::size_t i					  = 0;
			auto src						  = this->data();
			for( auto & x : res )				x = *( ++src ) * ++i;
			return res;
		}

		/// Integrate this polynomial.
		[[nodiscard]] constexpr auto integrate( const F x_ = 0 )							const noexcept	{
			static constexpr std::size_t N0	  = !is_static ? std::dynamic_extent : N+1;
			if constexpr( N == 0 )				return *this;
			else {
				auto res					  = Polynomial< poly::flip_even_and_odd_t< 1, Algo >, value_type, N0 >{};
				if( this->empty() )				return res;
				if constexpr( !is_static )		res.resize( this->size() + 1 );

				res.front()					  = x_;
				std::size_t i				  = 0;
				auto dest					  = res.data();
				for( auto & x : *this )			*( ++dest ) = x/++i;
				return res;
			}
		}

		/// Compare two polynomials for equality. 
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >
		[[nodiscard]] constexpr bool operator==( const Polynomial< Algo_, F_, N_ > & o_ ) 	const noexcept	{
			const std::size_t 		deg0{ this->degree() }, deg1{ o_.degree() };
			return  ( deg0 || deg1 )
				?	std::ranges::equal(	this->begin(), this->begin() + deg0 + !this->empty(), 
										o_.   begin(), o_.   begin() + deg1 + !   o_.empty() )
				:	( this->empty() ? F{} : this->front() ) == ( o_.empty() ? F_{} : o_.front() );
		}

		/// Lexicographically compare two polynomials. The comparison starts with the highest degree items. 
		template< typename Algo_, poly::algebraic F_, std::size_t N_ >
		[[nodiscard]] constexpr auto operator<=>( const Polynomial< Algo_, F_, N_ > & o_ ) 	const noexcept	{
			const std::size_t 		deg0{ this->degree() }, deg1{ o_.degree() };
			return  ( deg0 || deg1 )
				?	std::lexicographical_compare_three_way(	this->begin(),	this->begin() + deg0 + !this->empty(), 
															o_.   begin(),	o_.   begin() + deg1 + !   o_.empty() )
				:	( this->empty() ? F{} : this->front() ) <=> ( o_.empty() ? F_{} : o_.front() );
		}
	};	

	/// An empty polynomial, same as all coefficients are zero.
	template< poly::algebraic X = double >
	constexpr auto polynull  = Polynomial< poly::what_even_coeffs< horner_default >::type, X, 0 >{};

	/// Returns a Polynomial< Algo, ... > of statical size sizeof...( Args ) from a bunch of algebraic values.
	template< typename Algo = horner_default, poly::algebraic min_type = float, poly::algebraic... Args >
	[[nodiscard]] constexpr auto polynomial( Args && ...args_ ) 							noexcept		{
		static constexpr std::size_t N = sizeof...( Args );
		using F = std::decay_t< std::common_type_t< min_type, Args... > >;
		using P = Polynomial< Algo, F, N ? N : std::dynamic_extent >;
		return P{{ static_cast< F >( std::forward< Args >( args_ ) )... }};
	}

	/// Returns a Polynomial< Algo, ... > of size sp_.size() with the contents of sp_.
	template< typename Algo = horner_default, poly::algebraic F, std::size_t N >
	[[nodiscard]] constexpr auto polynomial( const std::span< F, N > sp_ ) 					noexcept		{
		auto res = Polynomial< Algo, std::decay_t< F >, N >{};
		if constexpr( N == std::dynamic_extent )		res.resize( sp_.size() );
		std::ranges::copy_n( sp_.data(), sp_.size(), res.data() );
		return res;
	}

	/// Returns a Polynomial< Algo, ... > of statical size N with the contents of arr_.
	template< typename Algo = horner_default, std::size_t N, poly::algebraic F >
	[[nodiscard]] constexpr auto polynomial( F( & arr_ )[ N ] ) 							noexcept		{
		return polynomial< Algo >( std::span< const F, N >{ arr_, N } );
	}

	/// Returns a Polynomial< Algo, F, N + 1 > with the given roots.
	template< typename Algo = horner_default, std::size_t N, poly::algebraic F >
	[[nodiscard]] constexpr auto roots2polynomial( const std::span< F, N > roots_ ) 		noexcept		{
		Polynomial< Algo, F, N + 1 >	res{};
		res.front()					= 1.0;
		for( std::size_t i = 0; i < N; ++i ) {
			for( std::size_t j = i + 1; j > 0; --j )
				res[ j ]			= fma( -roots_[ i ], res[ j ], res[ j - 1 ]  );
			res.front()				*= -roots_[ i ];
		}
		return res;
	}

	/// Greatest common divisor of two polynomials.
	/// It kina works, but not. Rounding errors make it unusable.
	template< poly::algebraic F, typename Algo0, std::size_t N0, typename Algo1, std::size_t N1 >
	[[nodiscard]] constexpr Polynomial< Algo0, F > gcd(
		const Polynomial< Algo0, F, N0 >  & p0_,
		const Polynomial< Algo1, F, N1 >  & p1_
	) noexcept {
		const std::size_t 	sz0{ p0_.degree() + !p0_.empty() }, 
							sz1{ p1_.degree() + !p1_.empty() };
		if( sz0 < sz1 )		return gcd( p1_, p0_ );

		Polynomial< horner_default, F >		p0{}, p1{};	
		p0.assign( p0_.begin(), p0_.begin() + sz0 );
		p1.assign( p1_.begin(), p1_.begin() + sz1 );

		while( p1.size() ) {
			auto r		  = p0 % p1;
			std::cerr << r << " (r)\n";
			p0			  = std::move( p1 );
			p1			  = std::move( r );
		}
		return p0;
	}

	/// Stream poly_(x) to out_.
	template< typename Out, typename Algo, poly::algebraic F, std::size_t N >
	Out & operator<<(
		Out									& out_, 
		const Polynomial< Algo, F, N >		& poly_ 
	) {	return out_ << std::format( "{}", poly_ );							}

	/// Stream sp_ to out_ as if it was a polynomial of x.
	template< typename Out, poly::algebraic F, std::size_t N >
	Out & stream_as_polynomial(
		Out									& out_, 
		const std::span< F, N >					sp_ 
	) {	return out_ << std::format( "{}", polynomial( sp_ ) );				}

	namespace poly {
		template< std::size_t N, algebraic X > constexpr auto gegenbauer( const X alpha ) noexcept;

		/// c_*x^N, a polynomial with all coefficients equal to zero, except c_*x^N.
		template< std::size_t N, algebraic X >
		constexpr auto High_one( const X c_ = X( 1 ) ) {
			using even_or_odd = std::conditional_t< N & 1u,	what_odd_coeffs < horner_default >::type, 
															what_even_coeffs< horner_default >::type >;
			Polynomial< even_or_odd, std::decay_t< X >, N+1 >	res{};
			res.back() = c_;
			return res;
		};

		/// Abel polynomials: https://en.wikipedia.org/wiki/Abel_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto abel( std::size_t a ) {
			if constexpr( N == 0 )						return High_one< 0, X >();
			else {
				Polynomial< horner_default, X, N+1 >	res{};
				a									 *= N;
				res[ 1 ]							  = 1;
				for( std::size_t j=2; j<N+1; ++j )
					for( std::size_t i=j; i>0; --i )
						res[ i ]					  = res[ i - 1 ] - a*res[ i ];
				return res;
			}
		};

		/// A polynomial with all coefficients equal to c_.
		template< std::size_t N, algebraic F = double >
		struct All_one : Polynomial< horner_default, std::decay_t< F >, N > {
			constexpr All_one( const F c_ = 1 ) : 
				Polynomial< horner_default, std::decay_t< F >, N >{}	{	this->fill( c_ );	}
		};

		/// A polynomial with all coefficients equal to 1.
		template< std::size_t N, algebraic X = double >
		constexpr auto all_one		= All_one< N, X >( 1 );

		template< std::size_t N, algebraic X >
		constexpr auto Bernoulli() noexcept {
			using Prat = Polynomial< horner_default, X, N+1 >;
			if constexpr( N == 0 )						return Prat{{ 1 }};
			else {
				constexpr auto 							p0 = Bernoulli< N-1, X >();
				Prat									p{};
				for( std::size_t k = 1; k <= N; ++k )
					p[ 0 ] = p[ 0 ] - ( p[ k ] = ( p0[ k-1 ]*N )/k )/( k+1 );
				return p;
			}
		}

		/// Bernoulli polynomials: https://en.wikipedia.org/wiki/Bernoulli_polynomials
		/// For accuracy, the recommended value type is Rational, but any floating point type will do.
		template< std::size_t N, algebraic X >
		constexpr auto bernoulli	= Bernoulli< N, X >();

		/// Bernstein polynomials: https://en.wikipedia.org/wiki/Bernstein_polynomial
		/// The returned Bernstein polynomial has number N-1.
		template< std::size_t N, algebraic X = double >
		constexpr auto bernstein( const std::span< X, N > beta ) noexcept {
			static constexpr auto			N_ = N-1;
			auto							res = Polynomial< horner_default, std::decay_t< X >, N >{};
			std::copy_n( beta.rbegin(), N, res.begin() );	// Reverse the order.
			std::size_t binom			  = 1;
			for( std::size_t k{}; k<N_; ++k ) {
				const auto previous		  = binom * res.back();
				for( auto i=N_; i>k; --i )	res[ i ] = res[ i - 1 ] - res[ i ];
				res[ k ]				  = previous;
				binom					  = ( N_ - k )*binom/( k + 1 );
			}
			return res;
		}

		/// Bessel polynomials: https://en.wikipedia.org/wiki/Bessel_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto bessel		= ( ( (N<<1) - 1 )*bessel< N-1, X > ).template shift< 1 >() + bessel< N-2, X >;
		template< algebraic X >	constexpr auto bessel< 0, X > = all_one< 1, X >;
		template< algebraic X >	constexpr auto bessel< 1, X > = all_one< 2, X >;

		/// Bessel reversed polynomials: https://en.wikipedia.org/wiki/Bessel_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto bessel_reversed = ( (N<<1) - 1 )*bessel_reversed< N-1, X > 
																	+ bessel_reversed< N-2, X >.template shift< 2 >();
		template< algebraic X >	constexpr auto bessel_reversed< 0, X > = all_one< 1, X >;
		template< algebraic X >	constexpr auto bessel_reversed< 1, X > = all_one< 2, X >;

		/// Chebyshev polynomials of the first kind: https://en.wikipedia.org/wiki/Chebyshev_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto chebyshev1	= 2*chebyshev1< N-1, X >.template shift< 1 >() - chebyshev1< N-2, X >;
		template< algebraic X >	constexpr auto chebyshev1< 0, X > = High_one< 0, X >();
		template< algebraic X >	constexpr auto chebyshev1< 1, X > = High_one< 1, X >();

		/// Chebyshev polynomials of the second kind: https://en.wikipedia.org/wiki/Chebyshev_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto chebyshev2	= gegenbauer< N >( X( 1 ) );

		/// Dickson polynomials of the first kind: https://en.wikipedia.org/wiki/Dickson_polynomial
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto dickson1( const X a ) noexcept {
			if	constexpr( N == 0 )		return polynull< X >;
			else if constexpr( N == 1 )	return High_one< 1, X >();
			else if constexpr( N == 2 )	return polynomial< what_even_coeffs< horner_default >::type, X >( -2*a, 0, 1 );
			else						return dickson1< N-1, X >( a ).template shift< 1 >() - a*dickson1< N-2, X >( a );
		}

		/// Dickson polynomials of the seconnd kind: https://en.wikipedia.org/wiki/Dickson_polynomial
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto dickson2( const X a ) noexcept {
			if	constexpr( N == 0 )		return High_one< 0, X >();
			else if constexpr( N == 1 )	return High_one< 1, X >();
			else						return dickson2< N-1, X >( a ).template shift< 1 >() - a*dickson2< N-2, X >( a );
		}

		template< std::size_t N, algebraic X >
		constexpr auto Euler() noexcept {
			static constexpr auto		bern = Bernoulli< N+1, X >();
			static constexpr auto		pre  = X( 2 )/( N+1 );
			Polynomial< horner_default, X, N+1 >	res{};
			static_assert( N < 64, "Not yet implemented for N >= 64." );
			auto						twos =		pre;
			for( std::size_t i=N; i>0; i-- )		res[ i ] = bern[ i ]*( pre - ( twos *= 2 ) );
			return res;
		}

		/// Euler polynomials: https://en.wikipedia.org/wiki/Bernoulli_polynomials
		/// For accuracy, the recommended value type is Rational, but any floating point type will do.
		template< std::size_t N, algebraic X >
		constexpr auto euler		= Euler< N, X >();

		/// Fibonacci polynomials: https://en.wikipedia.org/wiki/Fibonacci_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto fibonacci	= fibonacci< N-1, X >.template shift< 1 >() + fibonacci< N-2, X >;
		template< algebraic X >	constexpr auto fibonacci< 0, X > = polynull< X >;
		template< algebraic X >	constexpr auto fibonacci< 1, X > = High_one< 0, X >();
		template< algebraic X >	constexpr auto fibonacci< 2, X > = High_one< 1, X >();

		template< std::size_t N, std::size_t K_, algebraic X_ >		requires( N >= K_ )
		constexpr auto Q_binomial() noexcept {
			using Size						  = std::size_t;
			using X							  = std::decay_t< X_ >;
			static constexpr auto K			  = ( K_ < N-K_ ) ? K_ : N-K_;	// Symmetry
			
			// Store each state j in a segment sized for its maximum degree.
			struct Offset : std::array< Size, K+2 > {
				constexpr Offset() {
					this->front()			  = 0u;
					for( Size j{}; j<=K; ++j )	(*this)[ j+1 ] = (*this)[ j ] + j*( N-j )+1;
				}
			};
			static constexpr auto offs		  = Offset{};
			auto dp							  = std::array< X, offs.back() >{};
			dp.front()						  = X( 1 );

			// [i choose j]_q = [i-1 choose j-1]_q + q^j [i-1 choose j]_q
			for( Size i=1; i<=N; ++i ) {
				const Size j0				  = (( i<K ) ? i : K );
				Size pre					  = j0*( N-j0 )+1;
				for( Size j = j0; j>0; --j ) {
					const Size len			  = pre;
					pre						 -= N+1 - ( j << 1 );
					for( Size p=len; p-- > 0; )	// Descending powers preserve the old values in segment j.
						dp[ offs[ j ] + p ]	  = ( ( p < pre ) ? dp[ offs[ j-1 ]+p ] : X{} )	 // previous
											  + ( ( p >= j )  ? dp[ offs[ j ]+p-j ] : X{} ); // shifted old
				}
			}
			static constexpr Size res_len	  = K*( N-K )+1;
			return polynomial( std::span< X, res_len >( dp.data() + offs[ K ], res_len ) );
		}

		/// q-Binomial Coefficient (Gaussian polynomials): https://en.wikipedia.org/wiki/Gaussian_binomial_coefficient
		template< std::size_t N, std::size_t K, algebraic X = std::size_t >
		constexpr auto q_binomial	= Q_binomial< N, K, X >();

		/// Gegenbauer polynomials: https://en.wikipedia.org/wiki/Gegenbauer_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X >
		constexpr auto gegenbauer( const X alpha ) noexcept {
			if	constexpr( N == 0 )		return High_one< 0, X >();
			else if constexpr( N == 1 )	return High_one< 1, X >( 2*alpha );
			else {
				const auto v = 2*alpha - 2;
				return (
					 gegenbauer< N-1, X >( alpha ).template shift< 1 >() * ( 2*N + v )
					-gegenbauer< N-2, X >( alpha ) * ( N + v )
				)/N;
			}
		}

		/// Probabilist's Hermite polynomials: https://en.wikipedia.org/wiki/Hermite_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto hermite1		= hermite1< N-1, X >.template shift< 1 >() - (N-1)*hermite1< N-2, X >;
		template< algebraic X >	constexpr auto hermite1< 0, X > = High_one< 0, X >();
		template< algebraic X >	constexpr auto hermite1< 1, X > = High_one< 1, X >();

		/// Physicist's Hermite polynomials: https://en.wikipedia.org/wiki/Hermite_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto hermite2		= 2*hermite2< N-1, X >.template shift< 1 >() - 2*(N-1)*hermite2< N-2, X >;
		template< algebraic X >	constexpr auto hermite2< 0, X > = High_one< 0, X >();
		template< algebraic X >	constexpr auto hermite2< 1, X > = High_one< 1, X >( 2 );

		/// x^N, a polynomial with all coefficients equal to zero, except x^N.
		template< std::size_t N, algebraic X = double >
		constexpr auto high_one		= High_one< N, X >( X( 1 ) );

		/// Jacobi polynomials: https://en.wikipedia.org/wiki/Jacobi_polynomials
		template< std::size_t N, algebraic X >
		constexpr auto jacobi( const X alpha, const X beta ) noexcept {
			if	constexpr( N == 0 )
				return high_one< 0, X >;
			else if constexpr( N == 1 )	
				return polynomial< horner_default >( ( alpha - beta )/2, ( 2 + alpha + beta )/2 );
			else {
				const X		a = N + alpha, b = N + beta, c = a + b;
				return	(	jacobi< N-1 >( alpha, beta )*( c-1 )
							*polynomial< horner_default >( X( ( alpha-beta )*( c-2*N ) ), X( c*( c-2 ) ) )
							-jacobi< N-2 >( alpha, beta )*2*( a-1 )*( b-1 )*c 
						)/( 2*( c-2 )*N*( c-N ) );
			}
		}

		/// Generalized Laguerre polynomials: https://en.wikipedia.org/wiki/Laguerre_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto laguerre_generalized( const X a ) noexcept {
			if constexpr( N == 0 )		return high_one< 0, X >;
			else if constexpr( N == 1 )	return polynomial< horner_default, X >( 1 + a, -1 );
			else {
				return (  laguerre_generalized< N-1, X >( a ) 
							* polynomial< horner_default, X >( ( N << 1 ) - 1 + a, -1 )
							- laguerre_generalized< N-2, X >( a ) * ( N - 1 + a ) 
					   )/N;
			}
		}

		/// Laguerre polynomials: https://en.wikipedia.org/wiki/Laguerre_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto laguerre		= laguerre_generalized< N, X >( X{} );

		/// Legendre polynomials: https://en.wikipedia.org/wiki/Legendre_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto legendre		= gegenbauer< N >( X( 1 )/2 );

		/// Lucas polynomials: https://en.wikipedia.org/wiki/Fibonacci_polynomials
		/// Uses quicker horner algorithm that ignores the zero valued coefficients.
		template< std::size_t N, algebraic X = double >
		constexpr auto lucas		= lucas< N-1, X >.template shift< 1 >() + lucas< N-2, X >;
		template< algebraic X >	constexpr auto lucas< 0, X > = High_one< 0, X >( 2 );
		template< algebraic X >	constexpr auto lucas< 1, X > = high_one< 1, X >;

		template< std::size_t N, algebraic X >
		constexpr auto shapiro( const int alternative_ ) noexcept {
			constexpr std::size_t 		Sz = std::size_t( 1u ) << N;
			if	constexpr( N == 0 )	return polynull< X >;
			else if constexpr( N == 1 )	return polynomial< horner_default, X >( 1, alternative_ );
			else {
				auto res			= Polynomial< horner_default, X, Sz >();
				res[ 0 ]			= res[ 1 ] = res[ 2 ] = 1;
				res[ 3 ]			= -1;
				std::size_t half	= 2u;
				while( ( half <<= 1 ) < Sz ) {
					std::copy( res.begin(), res.begin() + half/2u, res.begin() + half );
					auto ptr0		= res.begin()		+ ( half >> 1 );
					auto ptr2		= res.begin() + half + ( half >> 1 );
					while( ptr0 < res.begin() + half )	*( ptr2++ ) = -*( ptr0++ );
				}
				if( alternative_ < 0 )	for( auto ptr = res.begin() + Sz/2; ptr < res.end(); ++ptr )	*ptr = -*ptr;
				return res;
			}
		};

		/// Shapiro polynomials of the first kind: https://en.wikipedia.org/wiki/Shapiro_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto shapiro1		= shapiro< N, X >(  1 );

		/// Shapiro polynomials of the second kind: https://en.wikipedia.org/wiki/Shapiro_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto shapiro2		= shapiro< N, X >( -1 );

		template< std::size_t N, algebraic X >
		constexpr auto Touchard() noexcept {
			if	constexpr( N == 0 )		return polynull< X >;
			else if constexpr( N == 1 )	return high_one< 1, X >;
			else {
				constexpr auto temp		= Touchard< N-1, X >();
				return ( temp + temp.derivate() ).template shift< 1 >();
			}
		};

		/// Touchard polynomials: https://en.wikipedia.org/wiki/Touchard_polynomials
		template< std::size_t N, algebraic X = double >
		constexpr auto touchard		= Touchard< N, X >();

		/// Wilkinsons polynomial: https://en.wikipedia.org/wiki/Wilkinson%27s_polynomial
		constexpr auto wilkinsons	= polynomial< horner_default >( 
			  2'432'902'008'176'640'000.0L, -8752'948'036'761'600'000.0L, 13803'759'753'640'704'000.0L,
			-12'870'931'245'150'988'800.0L,  8037'811'822'645'051'776.0L, -3599'979'517'947'607'200.0L, 
			  1'206'647'803'780'373'360.0L,  -311'333'643'161'390'640.0L,	 63'030'812'099'294'896.0L, 
				-10'142'299'865'511'450.0L,		1'307'535'010'540'395.0L,	-   135'585'182'899'530.0L, 
					 11'310'276'995'381.0L,			 -756'111'184'500.0L,			 40'171'771'630.0L, 
						 -1'672'280'820.0L,				   53'327'946.0L,				 -1'256'850.0L, 
								 20'615.0L,						 -210.0L,						  1.0L
		);

 		namespace maclaurin {
 			template< std::size_t N, algebraic X >
 			constexpr auto Sin() noexcept {
 				auto				res	  = Polynomial< what_odd_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 1 ) {
 					res[ 1 ]			  = X( 1 );
 					for( std::size_t i=3; i<=N; i+=2 )
 						res[ i ]		  = -res[ i-2 ]/( i*( i-1 ) );
 				}
 				return res;
 			}

 			/// McLaurin expansion of sin(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto sin		= Sin< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Cos() noexcept {
 				auto				res	  = Polynomial< what_even_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 0 ) {
 					res.front()			  = X( 1 );
 					for( std::size_t i=2; i<=N; i+=2 )
 						res[ i ]		  = -res[ i-2 ]/( i*( i-1 ) );
 				}
 				return res;
 			}

 			/// McLaurin expansion of cos(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto cos		= Cos< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Asin() noexcept {
 				auto				res	  = Polynomial< horner_default, X, N+1 >{};
 				if constexpr( N > 1 ) {
 					res[ 1 ]			  = X( 1 );
 					for( std::size_t i=3; i<=N; i+=2 )
 						res[ i ]		  = res[ i-2 ]*( i-2 )*( i-2 )/( ( i-1 )*i );
 				}
 				return res;
 			}

 			/// McLaurin expansion of asin(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto asin		= Asin< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Atan() noexcept {
 				auto				res	  = Polynomial< what_odd_coeffs< horner_default >::type, X, N+1 >{};
				bool positive		  = false;
				for( std::size_t i=1; i<=N; i+=2 )
					res[ i ]		  = X( ( positive = !positive ) ? 1 : -1 )/i;
				return res;
 			}

 			/// McLaurin expansion of atan(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto atan		= Atan< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Sinh() noexcept {
 				auto				res	  = Polynomial< what_odd_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 1 ) {
 					res[ 1 ]			  = X( 1 );
 					for( std::size_t i=3; i<=N; i+=2 )
 						res[ i ]		  = res[ i-2 ]/( i*( i-1 ) );
 				}
 				return res;
 			}

 			/// McLaurin expansion of sinh(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto sinh		= Sinh< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Cosh() noexcept {
 				auto				res	  = Polynomial< what_even_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 0 ) {
 					res.front()			  = X( 1 );
 					for( std::size_t i=2; i<=N; i+=2 )
 						res[ i ]		  = res[ i-2 ]/( i*( i-1 ) );
 				}
 				return res;
 			}

 			/// McLaurin expansion of cosh(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto cosh		= Cosh< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Atanh() noexcept {
 				auto				res	  = Polynomial< what_odd_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 1 ) {
 					res[ 1 ]			  = X( 1 );
 					for( std::size_t i=1; i<=N; i+=2 )
 						res[ i ]		  = X( 1 )/( i );
 				}
 				return res;
 			}

 			/// McLaurin expansion of cosh(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto atanh	= Atanh< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Ln_1px() noexcept {
 				auto				res	  = Polynomial< what_even_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 1 ) {
 					res[ 1 ]			  = X( 1 );
					bool positive		  = true;
 					for( std::size_t i=2; i<=N; ++i )
 						res[ i ]		  = X( ( positive = ! positive ) ? 1 : -1 )/i;
 				}
 				return res;
 			}

 			/// McLaurin expansion of ln(1+x).
 			template< std::size_t N, algebraic X >
 			constexpr auto ln_1px	= Ln_1px< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Exp() noexcept {
 				auto				res	  = Polynomial< what_even_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 0 ) {
 					res[ 0 ]			  = X( 1 );
 					for( std::size_t i=1; i<=N; ++i )
 						res[ i ]		  = res[ i-1 ]/i;
 				}
 				return res;
 			}

 			/// McLaurin expansion of ln(x).
 			template< std::size_t N, algebraic X >
 			constexpr auto exp		= Exp< N, X >();

 			template< std::size_t N, algebraic X >
 			constexpr auto Err_sqrtpi() noexcept {
 				auto				res	  = Polynomial< what_odd_coeffs< horner_default >::type, X, N+1 >{};
 				if constexpr( N > 1 ) {
 					res[ 1 ]			  = X( 2 );
 					for( std::size_t i=3; i<=N; i+=2 )
 						res[ i ]		  = -res[ i-2 ]*( i - 2 )/( i*(i/2) );
 				}
 				return res;
 			}

 			/// McLaurin expansion of the error function times sqrt( pi ).
 			template< std::size_t N, algebraic X >
 			constexpr auto err_sqrtpi	= Err_sqrtpi< N, X >();
 
 			template< std::size_t N, algebraic X >
 			constexpr auto One_xN() noexcept {
 				auto				res	  = Polynomial< horner_default, X, N+1 >{};
 				if constexpr( N > 0 ) {
 					res[ 0 ]			  = X( 1 );
 					for( std::size_t i=1; i<=N; ++i )
 						res[ i ]		  = res[ i-1 ]*( N + 1 - i )/i;
 				}
 				return res;
 			}

 			/// McLaurin expansion of (1+x)^a.
 			template< std::size_t N, algebraic X >
 			constexpr auto one_xN	= One_xN< N, X >();
 		}	// namespace maclaurin
}	}	// namespace pax::poly

namespace std {
	template< typename Algo, pax::poly::algebraic F, std::size_t N >
	struct formatter< pax::Polynomial< Algo, F, N > > : formatter< string > {
		constexpr auto format( const pax::Polynomial< Algo, F, N > & sp_, format_context & ctx ) const {
			string					res{};
			res.reserve( sp_.size()*( pax::poly::is_every_2nd_coeff_v< Algo > ? 6 : 10 ) );
			size_t 					pow{};
			for( auto item : sp_ ) {
				if( item ) {
					if( res.size() ) {
						res		+= ( ( item >  0 ) ? " + " : " - " );
						item	 =   ( item >= 0 ) ? item  : -item;
					}
					if( pow == 0 || item != 1 )	res += std::format( "{}",   item );
					if( pow == 1 )				res += 'x';
					else if( pow > 1 )			res += std::format( "x^{}", pow );
				}
				++pow;
			}
			return formatter< string >::format( res.empty() ? std::format( "{}", F{} ) : res, ctx );
		}
	};
}	// namespace std
