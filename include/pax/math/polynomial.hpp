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
#include <span>
#include <array>
#include <vector>
#include <algorithm>	// std::ranges::equal, std::lexicographical_compare_three_way, etc.
#include <cmath>		// std::fma
#include <format>


namespace pax {
	namespace poly {
		template< typename ... F >	concept floating	= ( std::floating_point < std::decay_t< F > > && ... );
		template< typename ... A >	concept arithmetic	= ( std::is_arithmetic_v< std::decay_t< A > > && ... );
		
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

	template< poly::floating F >
	[[nodiscard]] constexpr F fma( const F m0_, const F m1_, const F a_ ) noexcept {
#		if defined( __cpp_lib_constexpr_cmath )	// Can use std::fma at compile time.
			return std::fma( m0_, m1_, a_ );
#		else									// Can't use std::fma at compile time.
#			warning( "std::fma is not constexpr in the std library used." )
			// Use std::fma during run-time and the naive implementation otherwise.
			if consteval	{	return			 m0_ * m1_ + a_;	}
			else			{	return std::fma( m0_,  m1_,  a_ );	}
#		endif
	}

	/// Horner's iterative method using std::fma. Specify if even or odd coeffs only – or both.
	template< bool even_coeffs, bool odd_coeffs >	requires( even_coeffs || odd_coeffs )
	class Horner {
		static  constexpr bool odd_coeffs_only	  = !even_coeffs &&  odd_coeffs;
		static  constexpr bool every_2nd_coeff	  = ( even_coeffs + odd_coeffs == 1 );

		template< std::size_t N, poly::floating F, std::size_t N0 >
		static constexpr F quick( const std::span< F, N0 > p_, const auto x_ ) noexcept {
			if constexpr( N <= 1+every_2nd_coeff+odd_coeffs_only )	return p_[ N0-1 ];
			else return fma( x_, quick< N-1-every_2nd_coeff >( p_, x_ ), p_[ N0-N+odd_coeffs_only ] );
		}

	public:
		template< poly::floating F, std::size_t N >
		[[nodiscard]] static constexpr F operator()(
			const std::span< F, N >			p_,
			const std::type_identity_t< F >	x_
		) noexcept {
			std::decay_t< F >		res;
			const auto xx		  = every_2nd_coeff ? x_*x_ : x_;	// Optimisation when enery 2nd coeff is zero.
			if 		constexpr( N <= 0+odd_coeffs_only )	return {};
			else if constexpr( N != std::dynamic_extent ) {
				constexpr auto NN = N - ( every_2nd_coeff && ( ( N & 1u ) == odd_coeffs_only ) );
				res				  = quick< NN >( std::span< F, NN >{ p_.data(), NN }, xx );
			} else {												// If every_2nd_coeff, p_.end() might be out of sync...
				auto	itr		  = p_.end() - ( every_2nd_coeff && ( ( p_.size() & 1u ) == odd_coeffs_only ) );
				res				  = ( p_.begin() == itr ) ? 0 : *( --itr );
				while( itr > p_.begin() + odd_coeffs_only ) {
					if constexpr( every_2nd_coeff )	 --itr;			// Optimisation when enery 2nd coeff is zero.
					res			  =	fma( xx, res, *( --itr ) );
				}
			}
			return odd_coeffs_only ? res*x_ : res;
		}
	};

	using horner_fma	  = Horner<  true,  true >;		///< Quick Horner algorithm using fma, if available.
	using horner_fma_even = Horner<  true, false >;		///< Quicker, use this when odd coeffs may be ignored.
	using horner_fma_odd  = Horner< false,  true >;		///< Quicker, use this when even coeffs may be ignored.
	using horner_default  = horner_fma;

	namespace poly {
		template< bool E, bool O >	struct what_all_coeffs	< Horner< E, O > >	{	using type = horner_fma;		};
		template< bool E, bool O >	struct what_even_coeffs < Horner< E, O > >	{	using type = horner_fma_even;	};
		template< bool E, bool O >	struct what_odd_coeffs	< Horner< E, O > >	{	using type = horner_fma_odd;	};
	}


	/// Implements a polynomial that uses Algo to calculate the polynomial for a given x.
	template< typename Algo = horner_default, poly::floating F = double, std::size_t N = std::dynamic_extent >
	class Polynomial : public std::conditional_t< N == std::dynamic_extent,
		std::vector< std::decay_t< F > >, std::array< std::decay_t< F >, N > >
	{
		template< bool Addition, typename Algo_, poly::floating F_, std::size_t N_ >
		[[nodiscard]] friend constexpr auto do_add_sub(
			const Polynomial					  & p0_,
			const Polynomial< Algo_, F_, N_ >	  & p1_
		) noexcept {
			// If Alg0 and Algo1 are the same, use it.
			using Algo2 = std::conditional_t< std::is_same_v< Algo, Algo_ >, Algo, typename poly::what_all_coeffs< Algo >::type >;
			Polynomial< Algo2, std::decay_t< std::common_type_t< F, F_ > >, std::max( N, N_ ) >	p{};
			if constexpr( !p.is_static )			p.resize( std::max( p0_.size(), p1_.size() ) );

			auto 									itr = p.begin();
			std::copy( p0_.begin(), p0_.end(), itr );
			if constexpr( Addition )				for( const auto x1 : p1_ )	*( itr++ ) += x1;
			else									for( const auto x1 : p1_ )	*( itr++ ) -= x1;
			return p;
		}

		template< bool, bool >		struct meta;
		template< typename Algo_ >	using metaA = meta< poly::is_even_coeffs< Algo_ >, poly::is_odd_coeffs< Algo_ > >;

		template< typename Algo_, poly::floating F_, std::size_t N_, std::size_t N0 >
		class mul_div_type { 
			template< typename Meta0, typename Meta1 >			struct mul_div	: poly::what_all_coeffs < Algo > {};
			template< bool A >	struct mul_div< meta< A, !A >, meta<  A, !A > >	: poly::what_even_coeffs< Algo > {};
			template< bool A >	struct mul_div< meta< A, !A >, meta< !A,  A > >	: poly::what_odd_coeffs < Algo > {};
			using mul_div_t   = mul_div< metaA< Algo >, metaA< Algo_ > >::type;
		public:
			using type		  = Polynomial<	mul_div_t, std::decay_t< std::common_type_t< F, F_ > >, 
				 						( N != std::dynamic_extent && N_ != std::dynamic_extent ) ? N0 : std::dynamic_extent >;	
		};

		template< typename Algo_, poly::floating F_, std::size_t N_ >
		class compose_type { 
			template< typename Meta0, typename Meta1 >			struct compose	: poly::what_all_coeffs < Algo > {};
			template< bool A >	struct compose< meta< true, false >, meta< A, !A > > : poly::what_even_coeffs< Algo > {};
			template< bool A >	struct compose< meta< false, true >, meta< A, !A > > : // gcc want at least one template argument. 
										std::conditional_t< A, poly::what_even_coeffs< Algo >, poly::what_odd_coeffs< Algo > > {};
			using compose_t   = compose< metaA< Algo >, metaA< Algo_ > >::type;
			static constexpr std::size_t R = !N ? 0 : !N_ ? 1 : ( N - 1 ) * ( N_ - 1 ) + 1;
		public:
			using type		  = Polynomial<	compose_t, std::decay_t< std::common_type_t< F, F_ > >, 
				 				( N != std::dynamic_extent && N_ != std::dynamic_extent ) ? R : std::dynamic_extent >;	
		};

	public:
		using value_type					  = std::decay_t< F >;
		static constexpr std::size_t extent	  = N;			///< Could be std::dynamic_extent.
		static constexpr bool is_static		  = extent != std::dynamic_extent;
		using algorithm						  = Algo;		///< Algorithm used to calculate a value at x.
		static constexpr bool every_2nd_coeff = poly::is_every_2nd_coeff_v< algorithm >;

		/// The polynomial's degree. Polynomials with zero or one item have degrre 0. 
		[[nodiscard]] constexpr std::size_t degree()										const noexcept	{
			auto	 itr  = this->end();
			while( ( itr != this->begin() ) && !*( --itr ) );
			return   itr -  this->begin();
		}

		/// Evaluate the polynomial at x_, using the algorithm Algo.
		[[nodiscard]] constexpr F operator()( const F x_ )									const noexcept	{
			return Algo::operator()( std::span< const F, N >( *this ), x_ );
		}

		/// Create a new polynomial f( g_( x ) ), where f is *this.
		template< typename Algo_, poly::floating F_, std::size_t N_ >
		[[nodiscard]] constexpr auto operator()( const Polynomial< Algo_, F_, N_ > & q_ )	const noexcept	{
			typename compose_type< Algo_, F_, N_ >::type	res{};
			const std::size_t R				  = degree()*q_.degree() + 1;
			if constexpr( !res.is_static )		res.resize( R );

			for( std::size_t i = this->size(); i-- > 0; ) {
				for( std::size_t k = R; k-- > 0; ) {
					F							sum{};
					for( std::size_t j = 0; ( j < q_.size() ) && ( j <= k ); ++j )
						sum					  = fma( res[ k - j ], q_[ j ], sum );
					res[ k ]				  = sum;
				}
				res.front()					 += this->operator[]( i );
			}
			return res;
		}

		/// Add another polynomial to this one.
		template< typename Algo_, poly::floating F_, std::size_t N_ >						requires( N >= N_ )
		constexpr auto & operator+=( const Polynomial< Algo_, F_, N_ > & p_ )				noexcept		{
			if constexpr( !is_static )	this->resize( std::max( this->size(), p_.size() ) );
			for( auto itr = this->begin(); const auto x : p_ )	*( itr++ ) += x;
			return *this;
		}

		/// Add a scalar to this polynomial.
		constexpr auto & operator+=( const F x_ )											noexcept		{
			for( auto & x : *this )					x += x_;
			return *this;
		}

		/// Add a polynomial to another.
		template< typename Algo_, poly::floating F_, std::size_t N_ >
		[[nodiscard]] friend constexpr auto operator+(
			const Polynomial					  & p0_,
			const Polynomial< Algo_, F_, N_ >	  & p1_
		) noexcept {	return do_add_sub< true >( p0_, p1_ );		}

		/// Add a polynomial and a scalar.
		[[nodiscard]] friend constexpr auto operator+(
			Polynomial								p_,
			const std::type_identity_t< F >			x_
		) noexcept {	return p_ += x_;							}

		/// Add a polynomial and a scalar.
		[[nodiscard]] friend constexpr auto operator+(
			const std::type_identity_t< F >			x_,
			const Polynomial					  & p_
		) noexcept {	return p_ + x_;								}

		/// Subtract another polynomial from this one.
		template< typename Algo_, poly::floating F_, std::size_t N_ >						requires( N >= N_ )
		constexpr auto & operator-=( const Polynomial< Algo_, F_, N_ > & p_ )				noexcept		{
			if constexpr( !is_static )	this->resize( std::max( this->size(), p_.size() ) );
			for( auto itr = this->begin(); const auto x : p_ )	*( itr++ ) -= x;
			return *this;
		}

		/// Subtract a scalar from this polynomial.
		constexpr auto & operator-=( const F x_ )											noexcept		{
			for( auto & x : *this )					x -= x_;
			return *this;
		}

		/// Subtract a polynomial from another.
		template< typename Algo_, poly::floating F_, std::size_t N_ >
		[[nodiscard]] friend constexpr auto operator-(
			const Polynomial					  & p0_,
			const Polynomial< Algo_, F_, N_ >	  & p1_
		) noexcept {	return do_add_sub< false >( p0_, p1_ );		}

		/// Subtract a polynomial and a scalar.
		[[nodiscard]] friend constexpr auto operator-(
			const Polynomial					  & p_,
			const std::type_identity_t< F >			x_
		) noexcept {	return p_ + -x_;							}

		/// Subtract a scalar and a polynomial.
		[[nodiscard]] friend constexpr auto operator-(
			const std::type_identity_t< F >			x_,
			Polynomial								p_
		) noexcept {
			for( auto & x : p_ )					x = x_ - x;
			return p_;
		}

		/// Multiply this polynomial by a scalar.
		constexpr auto & operator*=( const F x_ ) 											noexcept		{
			for( auto & x : *this )					x *= x_;
			return *this;
		}

		/// Multiply two polunomials.
		template< typename Algo_, poly::floating F_, std::size_t N_ >
		[[nodiscard]] friend constexpr auto operator*(
			const Polynomial					  & p0_,
			const Polynomial< Algo_, F_, N_ >	  & p1_
		) noexcept -> typename mul_div_type< Algo_, F_, N_, N + !N + N_ + !N_ - 1 >::type {
			if( poly::is_every_2nd_coeff_v< Algo_ > && ( !poly::is_every_2nd_coeff_v< Algo > || ( p1_.size() < p0_.size() ) ) )
				return p1_*p0_;						// It is more advantageous to do it in reverse order.
			else {
				typename mul_div_type< Algo_, F_, N_, N + !N + N_ + !N_ - 1 >::type		p{};
				if constexpr( !p.is_static )		p.resize( p0_.size() + p1_.size() - 1 );
				auto 								itr = p.begin();
				for( const auto c0 : p0_ ) {
					if( c0 ) {						// Skip zoro-valued coeffs.
						for( const auto c1 : p1_ ) {
							*itr = fma< std::common_type_t< F, F_ > >( c0, c1, *itr );
							++itr;
						}
						itr -= p1_.size() - 1;
					} else	++itr;
				}
				return p;
			}
		}

		/// Multiply a polynomial by a scalar.
		[[nodiscard]] friend constexpr auto operator*(
			Polynomial								p_,
			const std::type_identity_t< F >			x_
		) noexcept {	return p_ *= x_;							}

		/// Multiply a polynomial by a scalar.
		[[nodiscard]] friend constexpr auto operator*(
			const std::type_identity_t< F >			x_,
			const Polynomial					  & p_
		) noexcept {	return p_ * x_;								}

		/// Divide this polynomial by a scalar.
		constexpr auto & operator/=( const F x_ )											noexcept		{
			for( auto & x : *this )					x /= x_;
			return *this;
		}



		template< typename Algo_, poly::floating F_, std::size_t N_quotient, std::size_t N_remainder >
		struct DivisionResult {
			Polynomial< Algo_, F_, N_quotient >		quotient{};
			Polynomial< Algo,  F_, N_remainder >	remainder{};
		};

		/// Calculates both quotidient and remainder.
		template< typename Algo_, poly::floating F_, std::size_t N_divisor >
			requires( ( ( N >= N_divisor ) || ( N_divisor == std::dynamic_extent ) ) && ( N_divisor > 0 ) )
		constexpr auto divide( Polynomial< Algo_, F_, N_divisor > divisor ) const noexcept	{
			using q_type	= typename mul_div_type< Algo_, F_, N_divisor, N - N_divisor + 1 >::type;
			DivisionResult< typename q_type::algorithm, typename q_type::value_type, q_type::extent, 
				q_type::is_static ? N_divisor - 1 : std::dynamic_extent > res{ *this / divisor };
			const std::size_t			d0		  = this->degree();
			const std::size_t 			d1		  = divisor.degree();
			const std::size_t 			d_		  = d0 - d1 + 1;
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

		/// Division.
		/// "A Generalization of Synthetic Division and A General Theorem of Division of Polynomials", by Lianghuo Fan.
		template< typename Algo_, poly::floating F_, std::size_t N_ >
			requires( ( ( N >= N_ ) || ( N_ == std::dynamic_extent ) ) && ( N_ > 0 ) )
		[[nodiscard]] friend constexpr auto operator/(
			const Polynomial					  & p0_,
			const Polynomial< Algo_, F_, N_ >	  & p1_
		) noexcept {
			const std::size_t			d0		  = p0_.degree();
			const std::size_t			d1		  = p1_.degree();
			const std::size_t			d		  = d0 - d1;
			typename mul_div_type< Algo_, F_, N_, N - N_ + 1 >::type	q{};
			// Divisor's leading coefficient cannot be zero for statically sized polynoms:
			if constexpr( q.is_static ) {	if( d1 + !N_ != N_ ) 
				q[d] = bool( "Divisor's leading coefficient cannot be zero for statically sized polynoms." )/p1_[d1];
			} else									q.resize( d + 1 );

			q[ d ]								  = p0_[ d0 ] / p1_[ d1 ];
			for( std::size_t i=d; i>0; ) {
				--i;
				q[ i ]							  = p0_[ d1 + i ];
				const std::size_t 		stop	  = ( ( d < d1 ) || ( d0-i <= d1+d1 ) ) ? d-i : d1;
				for( std::size_t j=1; j<=stop; ++j ) 
					q[ i ]						  = fma< std::common_type_t< F, F_ > >( -q[ i + j ], p1_[ d1 - j ], q[ i ] );
				q[ i ] 							 /= p1_[ d1 ];
			}
			return q;
		}

		/// Divide a polynomial by a scalar.
		[[nodiscard]] friend constexpr auto operator/(
			Polynomial								p_,
			const std::type_identity_t< F >			x_
		) noexcept {	return p_ /= x_;							}

		/// Shift the polynomial. Same as (but quicker than) multiplying by x^n.
		template< int n >
		[[nodiscard]] constexpr auto shift()												const noexcept	{
			if constexpr( N == 0 )					return *this;
			else {
				static constexpr std::size_t 		N0 = !is_static ? N : std::max< int >( int( N ) + n, 0 );
				using Algo2						  = poly::flip_even_and_odd_t< ( n<0 ) ? -n : n, Algo >;
				Polynomial< Algo2, F, N0 >			res{};
				if constexpr( !res.is_static )		res.resize( std::max( this->size() + n, 0 ) );
				if constexpr( n >= 0 )				std::copy( this->begin(),	 this->end(), res.begin() + n );
				else if( this->size() > -n )		std::copy( this->begin() - n, this->end(), res.begin()	 );
				return res;
			}
		}

		/// Derivate a polynomial.
		[[nodiscard]] constexpr auto derivate()												const noexcept	{
			static constexpr std::size_t 			N0	  = !is_static ? std::dynamic_extent : N ? N - 1 : 0;
			auto									res	  = Polynomial< poly::flip_even_and_odd_t< 1, Algo >, F, N0 >{};
			if constexpr( !is_static )				if( this->size() )	res.resize( this->size() - 1 );

			std::size_t 							i	  = 0;
			auto									src	  = this->data();
			for( auto & x : res )					x	  = *( ++src ) * ++i;
			return res;
		}

		/// Integrate a polynomial.
		[[nodiscard]] constexpr auto integrate( const F x_ = 0 )							const noexcept	{
			if constexpr( N == 0 )					return *this;
			else {
				static constexpr std::size_t 		N0	  = !is_static ? std::dynamic_extent : N+1;
				auto								res	  = Polynomial< poly::flip_even_and_odd_t< 1, Algo >, F, N0 >{};
				if constexpr( !is_static )			res.resize( this->size() + 1 );

				res.front()								  = x_;
				std::size_t 						i	  = 0;
				auto								dest  = res.data();
				for( auto & x : *this )				*( ++dest ) = x/++i;
				return res;
			}
		}

		/// Compare two polynomials for equality.
		template< typename Algo1, poly::floating F1, std::size_t N1 >
		[[nodiscard]] constexpr bool operator==( const Polynomial< Algo1, F1, N1 > & o_ ) 	const noexcept	{
			const std::size_t 		deg0{ this->degree() }, deg1{ o_.degree() };
			return  ( deg0 || deg1 )
				?	std::ranges::equal(	this->begin(), this->begin() + deg0 + !this->empty(), 
										o_.   begin(), o_.   begin() + deg1 + !   o_.empty() )
				:	( this->empty() ? F{} : this->front() ) == ( o_.empty() ? F1{} : o_.front() );
		}

		/// Lexicographically compare two polynomials. The comparison starts with the highest degree items. 
		template< typename Algo1, poly::floating F1, std::size_t N1 >
		[[nodiscard]] constexpr auto operator<=>( const Polynomial< Algo1, F1, N1 > & o_ ) 	const noexcept	{
			const std::size_t 		deg0{ this->degree() }, deg1{ o_.degree() };
			return  ( deg0 || deg1 )
				?	std::lexicographical_compare_three_way(	this->begin(),	this->begin() + deg0 + !this->empty(), 
															o_.   begin(),	o_.   begin() + deg1 + !   o_.empty() )
				:	( this->empty() ? F{} : this->front() ) <=> ( o_.empty() ? F1{} : o_.front() );
		}
	};	

	/// An empty polynomial, same as all coefficients are zero.
	template< poly::floating X = double >
	constexpr auto polynull  = Polynomial< poly::what_even_coeffs< horner_default >::type, X, 0 >{};

	/// Returns a Polynomial< Algo, ... > of size sizeof...( Args ) from a bunch of arithmetic values.
	template< typename Algo = horner_default, poly::floating min_type = float, poly::arithmetic... Args >
	[[nodiscard]] constexpr auto polynomial( Args && ...args_ ) 							noexcept		{
		static constexpr std::size_t N = sizeof...( Args );
		using F = std::decay_t< std::common_type_t< min_type, Args... > >;
		using P = Polynomial< Algo, F, N ? N : std::dynamic_extent >;
		return P{{ static_cast< F >( std::forward< Args >( args_ ) )... }};
	}

	/// Returns a Polynomial< Algo, ... > of size sp_.size() with the contents of sp_.
	template< typename Algo = horner_default, poly::floating F, std::size_t N >
	[[nodiscard]] constexpr auto polynomial( const std::span< F, N > sp_ ) 					noexcept		{
		auto res = Polynomial< Algo, std::decay_t< F >, N >{};
		if constexpr( N == std::dynamic_extent )		res.resize( sp_.size() );
		std::ranges::copy_n( sp_.data(), sp_.size(), res.data() );
		return res;
	}

	/// Returns a Polynomial< Algo, ... > of statical size N with the contents of arr_.
	template< typename Algo = horner_default, std::size_t N, poly::floating F >
	[[nodiscard]] constexpr auto polynomial( F( & arr_ )[ N ] ) 							noexcept		{
		return polynomial< Algo >( std::span< const F, N >{ arr_, N } );
	}

	/// Create the polynomial with the given roots.
	template< typename Algo = horner_default, std::size_t N, poly::floating F >
	[[nodiscard]] constexpr auto roots2polynomial( const std::span< F, N > roots_ ) 		noexcept		{
		Polynomial< Algo, F, N + 1 >	res{};
		res.front()					  = 1.0;
		for( std::size_t i = 0; i < N; ++i ) {
			for( std::size_t j = i + 1; j > 0; --j )
				res[ j ]			  = fma( -roots_[ i ], res[ j ], res[ j - 1 ]  );
			res.front()				 *= -roots_[ i ];
		}
		return res;
	}


	/// Stream the elements of a polynomial to out_.
	template< typename Out, typename Algo, poly::floating F, std::size_t N >
	Out & operator<<(
		Out									  & out_, 
		const Polynomial< Algo, F, N >		  & poly_ 
	) {	return out_ << std::format( "{}", poly_ );							}

	/// Stream the elements of sp_ to out_ as id sp_ was a polynomial of x.
	template< typename Out, poly::floating F, std::size_t N >
	Out & as_polynomial(
		Out									  & out_, 
		const std::span< F, N >					sp_ 
	) {	return out_ << std::format( "{}", polynomial( sp_ ) );				}

} namespace std {
	template< typename Algo, pax::poly::floating F, std::size_t N >
	struct formatter< pax::Polynomial< Algo, F, N > > : formatter< string > {
		constexpr auto format( const pax::Polynomial< Algo, F, N > & sp_, format_context & ctx ) const {
			string					res{};
			res.reserve( sp_.size()*( pax::poly::is_every_2nd_coeff_v< Algo > ? 6 : 10 ) );
			size_t 					pow{};
			for( auto item : sp_ ) {
				if( item ) {
					if( res.size() ) {
						res		 += ( ( item > 0 ) ? " + " : " - " );
						item	  = abs( item );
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

namespace pax::poly::test {
#if !defined( NDEBUG )
	static constexpr const auto p  = polynomial( 1.0, 2, 3, 4, 5 );

	namespace poly::horner_ {
		static constexpr const auto sp = std::span{ p };
		static_assert( sp.first< 1 >().extent == 1 );
		static_assert( sp.first( 1 )  .extent == std::dynamic_extent );
	
		// Statically sized cases
		static_assert( horner_fma	 ()( sp.first< 1 >(), 2 ) ==	1 );
		static_assert( horner_fma	 ()( sp.first< 2 >(), 2 ) ==	1 + 4 );
		static_assert( horner_fma	 ()( sp.first< 3 >(), 2 ) ==	1 + 4 + 12 );
		static_assert( horner_fma	 ()( sp.first< 4 >(), 2 ) ==	1 + 4 + 12 + 32 );
		static_assert( horner_fma	 ()( sp.first< 5 >(), 2 ) ==	1 + 4 + 12 + 32 + 80 );

		static_assert( horner_fma_even()( sp.first< 1 >(), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first< 2 >(), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first< 3 >(), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first< 4 >(), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first< 5 >(), 2 ) ==	1 + 12 + 80 );

		static_assert( horner_fma_odd ()( sp.first< 1 >(), 2 ) ==	0 );
		static_assert( horner_fma_odd ()( sp.first< 2 >(), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first< 3 >(), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first< 4 >(), 2 ) ==	4 + 32 );
		static_assert( horner_fma_odd ()( sp.first< 5 >(), 2 ) ==	4 + 32 );

		// Dynamically sized cases
		static_assert( horner_fma	 ()( sp.first( 1 ), 2 ) ==	1 );
		static_assert( horner_fma	 ()( sp.first( 2 ), 2 ) ==	1 + 4 );
		static_assert( horner_fma	 ()( sp.first( 3 ), 2 ) ==	1 + 4 + 12 );
		static_assert( horner_fma	 ()( sp.first( 4 ), 2 ) ==	1 + 4 + 12 + 32 );
		static_assert( horner_fma	 ()( sp.first( 5 ), 2 ) ==	1 + 4 + 12 + 32 + 80 );

		static_assert( horner_fma_even()( sp.first( 1 ), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first( 2 ), 2 ) ==	1 );
		static_assert( horner_fma_even()( sp.first( 3 ), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first( 4 ), 2 ) ==	1 + 12 );
		static_assert( horner_fma_even()( sp.first( 5 ), 2 ) ==	1 + 12 + 80 );

		static_assert( horner_fma_odd ()( sp.first( 1 ), 2 ) ==	0 );
		static_assert( horner_fma_odd ()( sp.first( 2 ), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first( 3 ), 2 ) ==	4 );
		static_assert( horner_fma_odd ()( sp.first( 4 ), 2 ) ==	4 + 32 );
		static_assert( horner_fma_odd ()( sp.first( 5 ), 2 ) ==	4 + 32 );
	}
	namespace poly::comparison_ {
		using pax::polynull;

		static_assert( p.degree() == 4 );
		static_assert( polynomial( 4, 0 ).degree() == 0 );
		static_assert( polynomial( 4 ).degree() == 0 );
		static_assert( polynull<>.degree() == 0 );

		static_assert( p == polynomial( 1.0, 2, 3, 4, 5, 0, 0 ) );
		static_assert( p != polynomial( 1.0, 2, 3, 4, 6 ) );
		static_assert( p != polynomial( 2.0, 2, 3, 4, 5 ) );
		static_assert( p != polynull<> );
		static_assert( polynomial( 4 ) != polynull<> );//
		static_assert( polynomial( 0, 0, 0 ) == polynull<> );//
		static_assert( polynull<> == polynomial( 0 ) );

		static_assert( p <= polynomial( 1.0, 2, 3, 4, 5, 0, 0 ) );
		static_assert( p <= polynomial( 1.0, 2, 3, 4, 6, 0, 0 ) );
		static_assert( p <  polynomial( 1.0, 2, 3, 4, 6, 0, 0 ) );
		static_assert( p >= polynomial( 1.0, 2, 3, 4, 5, 0, 0 ) );
		static_assert( p >= polynomial( 1.0, 2, 3, 4, 4, 0, 0 ) );
		static_assert( p >  polynomial( 1.0, 2, 3, 4, 4, 0, 0 ) );
		static_assert( p >  polynull<> );
		static_assert( polynomial(	) <= polynull<> );
		static_assert( polynomial( -4 ) <  polynull<> );
		static_assert( polynull<> >= polynomial(	) );
		static_assert( polynull<> >  polynomial( -4 ) );
	}
	namespace poly::addition_ {
		static_assert( polynull<> + p == p );
		static_assert( p + polynull<> == p );
		static_assert( polynomial( 0 ) + p == p );
		static_assert( p + polynomial( 0 ) == p );
		static_assert( p + p == polynomial( 2, 4, 6, 8, 10 ) );
		static_assert( p + 1 == polynomial( 2, 3, 4, 5,  6 ) );
		static_assert( 1 + p == polynomial( 2, 3, 4, 5,  6 ) );
	}
	namespace poly::subtraction_ {
		static_assert( polynull<> - p == 0 - p );
		static_assert( p - polynull<> == p );
		static_assert( p - polynomial( 0.0 ) == p );
		static_assert( p - p + p == p );
		static_assert( p - 1 == polynomial( 0,  1,  2,  3,  4 ) );
		static_assert( 1 - p == polynomial( 0, -1, -2, -3, -4 ) );
	}
	namespace poly::shift_ {
		static_assert( p.shift<  3 >() == polynomial( 0.0, 0.0, 0.0, 1.0, 2.0, 3.0, 4.0, 5.0 ) );
		static_assert( p.shift<  3 >().extent == 8 );
		static_assert( p.shift<  0 >() == p );
		static_assert( p.shift<  0 >().extent == p.extent );
		static_assert( p.shift< -1 >() == polynomial( 2.0, 3.0, 4.0, 5.0 ) );
		static_assert( p.shift< -1 >().extent == 4 );
		static_assert( p.shift< -3 >() == polynomial( 4.0, 5.0 ) );
		static_assert( p.shift< -3 >().extent == 2 );
		static_assert( p.shift< -9 >() == pax::polynull<> );
		static_assert( p.shift< -9 >().extent == 0 );

		static_assert( polynull<>.shift<  3 >().extent == 0 );

		// Check handling of odd/even.
		constexpr auto even = polynomial< horner_fma_even >( 1.0, 0.0, 3.0, 0.0, 5.0 );
		static_assert( even( 1 ) == 9 );
		static_assert( even.shift< 1 >() == polynomial( 0.0, 1.0, 0.0, 3.0, 0.0, 5.0 ) );
		static_assert( even.shift< 1 >()( 1 ) == 9 );
		static_assert( even.shift< 2 >() == polynomial( 0.0, 0.0, 1.0, 0.0, 3.0, 0.0, 5.0 ) );
		static_assert( even.shift< 2 >()( 1 ) == 9 );
	}

	constexpr auto even3 = polynomial< horner_fma_even >( 1.0, 0, 3 );
	constexpr auto even5 = polynomial< horner_fma_even >( 1.0, 0, 3, 0, 5 );
	constexpr auto even6 = even5 * even3;
	constexpr auto odd4  = polynomial< horner_fma_odd  >( 0.0, 2, 0, 4 );
	constexpr auto odd6  = polynomial< horner_fma_odd  >( 0.0, 2, 0, 4, 0, 6 );
	constexpr auto odd7  = odd6 * even3;
	constexpr auto odd8  = odd4 *  odd6;
	namespace poly::compose_ {
		constexpr double x = 0.5;
		namespace all {
			constexpr auto all  = odd6 + even5;
			constexpr auto temp = all  ( all   );
			static_assert( temp( x )   == all  ( all  ( x ) ) );
			static_assert( temp.extent == 5*5 + 1 );
			static_assert(!temp.every_2nd_coeff );
		}
		namespace e_e {
			constexpr auto temp = even5 ( even3  );
			static_assert( temp( x )   == even5 ( even3 ( x ) ) );
			static_assert( temp.extent == 4*2 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		namespace e_o {
			constexpr auto temp = even5( odd4  );
			static_assert( temp( x )   == even5( odd4 ( x ) ) );
			static_assert( temp.extent == 4*3 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		namespace o_e {
			constexpr auto temp = odd6 ( even3 );
			static_assert( temp( x )   == odd6 ( even3( x ) ) );
			static_assert( temp.extent == 5*2 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		namespace o_o {
			constexpr auto temp = odd6 ( odd4  );
			static_assert( temp( x )   == odd6 ( odd4 ( x ) ) );
			static_assert( temp.extent == 5*3 + 1 );
			static_assert( temp.every_2nd_coeff );
		}
		static_assert( polynull<>( polynomial( 1.0, 2, 3 ) ) == polynull<> );
		static_assert( polynomial( 1.0, 2, 3 )( polynull<> ) == polynomial( 1.0 ) );
		static_assert( Polynomial{}( polynomial( 1.0, 2, 3 ) ) == polynull<> );
		static_assert( polynomial( 1.0, 2, 3 )( Polynomial{} ) == polynomial( 1.0 ) );
	}
	namespace poly::roots2polynomial_ {
		constexpr double	roots[ 4 ] = { 1.0, 2.0, 3.0, 4.0 };
		constexpr auto		p = roots2polynomial( std::span( roots ) );
		static_assert( p( 1 ) == 0 );
		static_assert( p( 2 ) == 0 );
		static_assert( p( 3 ) == 0 );
		static_assert( p( 4 ) == 0 );
	}
	namespace poly::multiplication_ {
		static_assert( p * polynull<> == polynull<> );
		static_assert( polynull<> * p == polynull<> );
		static_assert( p * polynomial( 1.0 ) == p );
		static_assert( p * polynomial( 1.0, 2 ) == polynomial( 1.0, 4, 7, 10, 13, 10 ) );
		static_assert( p * 2 == polynomial( 2, 4, 6, 8, 10 ) );
		static_assert( 2 * p == polynomial( 2, 4, 6, 8, 10 ) );

		namespace {	// Preservation of even/odd.
			constexpr auto even_mul = even5 * even5;
			static_assert( even_mul.every_2nd_coeff );
			static_assert( even_mul( 2 ) != 0 );

			constexpr auto odd_mul = odd6 * odd6;
			static_assert( odd_mul.every_2nd_coeff );
			static_assert( odd_mul( 2 ) != 0 );

			constexpr auto odd_even_mul = odd6 * even5;
			static_assert( odd_even_mul.every_2nd_coeff );
			static_assert( odd_even_mul( 2 ) != 0 );
		}
	}
	namespace poly::division_ {
		constexpr auto p2			  = polynomial( 1.0, 2, 5 );
		constexpr auto pp			  = p * p2;
		static_assert( pp / polynomial( 1.0 ) == pp );
		static_assert( pp / p2 == p );
		static_assert( p / 2 == polynomial( 0.5, 1, 1.5, 2, 2.5 ) );

		namespace {	// Preservation of even/odd.
			constexpr auto even_div = even6.divide( even3 );
			static_assert( even_div.quotient.every_2nd_coeff );
			static_assert( even_div.quotient( 2 ) != 0 );
			static_assert( even_div.quotient( 2 ) == even5( 2 ) );
			static_assert( even_div.quotient == even5 );
			static_assert( even_div.remainder == polynull<> );

			constexpr auto odd_div = odd8.divide( odd6 );
			static_assert( odd_div.quotient.every_2nd_coeff );
			static_assert( odd_div.quotient( 2 ) != 0 );
			static_assert( odd_div.quotient( 2 ) == odd4( 2 ) );
			static_assert( odd_div.quotient == odd4 );
			static_assert( odd_div.remainder == polynull<> );

			constexpr auto odd_even_div = odd7.divide( even3 );
			static_assert( odd_even_div.quotient.every_2nd_coeff );
			static_assert( odd_even_div.quotient( 2 ) != 0 );
			static_assert( odd_even_div.quotient( 2 ) == odd6( 2 ) );
			static_assert( odd_even_div.quotient == odd6 );
			static_assert( odd_even_div.remainder == polynull<> );
		}
		namespace divide_even_all {
			constexpr auto divisor  = polynomial(-1., 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 2, 4, 8 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
			static_assert( divrem.remainder.degree() == divisor.degree() - divrem.quotient.degree() - 1 );
		}
		namespace divide_even_even {
			constexpr auto divisor  = polynomial(-1., 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 0, 4, 0, 2 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		namespace divide_even_odd {
			constexpr auto divisor  = polynomial(-1., 0, 8, 0, 2, 0, -1 );
			static_assert( divisor.degree() == 6 );
			constexpr auto dividend = polynomial( 0, 1, 0, 4 );
			static_assert( dividend.degree() == 3 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		namespace divide_odd_all {
			constexpr auto divisor  = polynomial( 0.0, -1, 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 2, 4, 8 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		namespace divide_odd_even {
			constexpr auto divisor  = polynomial( 0.0, -1, 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 1, 0, 4, 0, 2 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
		namespace divide_odd_odd {
			constexpr auto divisor  = polynomial( 0.0, -1, 0, 8, 0, 2, 0, -1 );
			constexpr auto dividend = polynomial( 0, 1, 0, 4 );
			constexpr auto divrem = divisor.divide( dividend );
			static_assert( divrem.quotient*dividend + divrem.remainder == divisor );
			static_assert( divrem.quotient(2)*dividend(2) + divrem.remainder(2) == divisor(2) );
			static_assert( divrem.quotient.extent  == divisor.extent - dividend.extent + 1 );
			static_assert( divrem.remainder.extent == divisor.extent - divrem.quotient.extent );
			static_assert( divrem.quotient.degree()  == divisor.degree() - dividend.degree() );
		}
	}
	namespace poly::derivation {
		constexpr auto pp0	  = Polynomial< horner_fma, double, 0 >();
		static_assert( pp0 == pp0.derivate() );
		static_assert( polynull<>.derivate() == polynull<> );
		static_assert( polynull<>.derivate().extent == 0 );

		constexpr auto pp	  = p.derivate();
		static_assert( pp.extent == p.extent - 1 );
		static_assert( pp == polynomial( p[ 1 ]*1.0, p[ 2 ]*2.0, p[ 3 ]*3.0, p[ 4 ]*4.0 ) );
	}
	namespace poly::integration {
		static_assert( p.integrate( 1.5 ) == polynomial( 1.5, 1, 1, 1, 1, 1 ) );
		static_assert( p.integrate().derivate() == p );
		static_assert( polynull<>.integrate() == polynull<> );
		static_assert( polynull<>.integrate().extent == 0 );
	}
#endif
}	// namespace pax::poly::test
