/*--------------------------------------------------------------------------*/
/*------------------------ File test_defaults.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Checks that each MCFSolver< MCFC > in the factory declares, by
 * get_dflt_int_par(), the values that its own parameters have in a fresh
 * object, which are those of the :MCFClass, and that resetting it to its
 * factory defaults, i.e., set_ComputeConfig( nullptr ), neither throws nor
 * changes them. The parameters checked are the flags kReopt and kAuction,
 * where the MCFSolver has them.
 *
 * The exit code is the number of failed checks.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "MCFSolver.h"

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 int failures = 0;
 const auto check = [ & ]( bool ok , const std::string & what ) {
  if( ! ok ) {
   ++failures;
   std::cout << "FAILED: " << what << std::endl;
   }
  };

 const std::vector< std::string > names = { "MCFSolver<MCFSimplex>" ,
					    "MCFSolver<RelaxIV>" ,
					    "MCFSolver<MCFCplex>" ,
					    "MCFSolver<SPTree>" };
 int tested = 0;
 for( const auto & name : names ) {
  if( ! Solver::has_Solver( name ) )
   continue;
  ++tested;
  std::unique_ptr< Solver > s( Solver::new_Solver( name ) );
  // the parameters of MCFSolver that are a flag of the :MCFClass
  std::vector< Solver::idx_type > pars;
  for( const auto pn : { "kReopt" , "kAuction" } ) {
   const auto p = s->int_par_str2idx( pn );
   if( ( p >= Solver::idx_type( CDASolver::intLastParCDAS ) ) &&
       ( p < s->get_num_int_par() ) )
    pars.push_back( p );
   }

  for( auto p : pars )
   check( s->get_int_par( p ) == s->get_dflt_int_par( p ) ,
	  name + ": " + s->int_par_idx2str( p ) + " is " +
	  std::to_string( s->get_int_par( p ) ) + ", declared " +
	  std::to_string( s->get_dflt_int_par( p ) ) );

  try {
   s->set_ComputeConfig( nullptr );
   for( auto p : pars )
    check( s->get_int_par( p ) == s->get_dflt_int_par( p ) ,
	   name + ": after the reset, " + s->int_par_idx2str( p ) + " is " +
	   std::to_string( s->get_int_par( p ) ) );
   }
  catch( std::exception & e ) {
   check( false , name + ": the reset throws " + e.what() );
   }
  }

 check( tested > 0 , "no MCFSolver in the factory" );

 if( failures )
  std::cout << failures << " checks failed" << std::endl;
 else
  std::cout << "All tests passed!!" << std::endl;

 return( failures );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File test_defaults.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
