/*--------------------------------------------------------------------------*/
/*------------------------ File MCFCplexSolver.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Implementation of MCFSolver< MCFCplex >, the MCFSolver whose :MCFClass is
 * MCFCplex, in a library of its own, the only one of the module that links
 * CPLEX [see MCFSolver.cpp].
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Antonio Frangioni, Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*---------------------------- IMPLEMENTATION ------------------------------*/
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "MCFCplexSolver.h"

/*--------------------------------------------------------------------------*/
/*------------------------- NAMESPACE AND USING ----------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*----------------------------- STATIC MEMBERS -----------------------------*/
/*--------------------------------------------------------------------------*/

// register MCFSolver< MCFCplex > to the Solver factory

SMSpp_insert_in_factory_cpp_0_t( MCFSolver< MCFCplex > );

/*--------------------------------------------------------------------------*/
/* Managing parameters for CPLEX -------------------------------------------*/
/*--------------------------------------------------------------------------*/

template<>
int MCFSolver< MCFCplex >::Solver_2_MCFClass_int( idx_type par ) const
{
 static const std::array< int , 8 > _val = {
  MCFClass::kMaxIter ,        // intMaxIter
  CPXPARAM_Threads ,          // intMaxThread
  -1 ,                        // intEverykIt
  -1 ,                        // intMaxSol
  -1 ,                        // intLogVerb
  -1 ,                        // intMaxDSol
  MCFClass::kReopt ,          // intLastParCDAS
  MCFCplex::kQPMethod
  };

 return( _val[ par ] );
 }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

template<>
int MCFSolver< MCFCplex >::Solver_2_MCFClass_dbl( idx_type par ) const
{
 static const std::array< int , 12 > _val = {
  MCFClass::kMaxTime ,       // dblMaxTime
  -1 ,                       // dblEveryTTm
  -1 ,                       // dblRelAcc
  MCFClass::kEpsFlw ,        // dblAbsAcc
  -1 ,                       // dblUpCutOff
  -1 ,                       // dblLwCutOff
  -1 ,                       // dblRAccSol
  -1 ,                       // dblAAccSol
  -1 ,                       // dblFAccSol
  -1 ,                       // dblRAccDSol
  MCFClass::kEpsCst ,        // dblAAccDSol
  -1                         // dblFAccDSol
  };

 return( _val[ par ] );
 }

/*--------------------------------------------------------------------------*/

template<>
Solver::idx_type MCFSolver< MCFCplex >::get_num_int_par( void ) const {
 return( CDASolver::get_num_int_par() + 2 );
 }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

template<>
Solver::idx_type MCFSolver< MCFCplex >::get_num_dbl_par( void ) const { }

----------------------------------------------------------------------------*/

template<>
int MCFSolver< MCFCplex >::get_dflt_int_par( idx_type par ) const {
 if( par == intMaxThread ) {  // the default of CPLEX
  int val = 0;
  CPXinfointparam( GetCplexEnv() , CPXPARAM_Threads , & val , nullptr ,
		   nullptr );
  return( val );
  }

 static const std::array< int , 2 > my_dflt_int_par = { MCFClass::kYes ,
                                                        MCFClass::kYes };
 return( par >= intLastParCDAS ?
         my_dflt_int_par[ par - intLastParCDAS ] :
         CDASolver::get_dflt_int_par( par ) );
 }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

template<>
int MCFSolver< MCFCplex >::get_int_par( idx_type par ) const {
 // MCFCplex::SetPar() passes CPXPARAM_Threads to CPLEX, which
 // MCFCplex::GetPar() does not know, hence it is read from CPLEX
 if( par == intMaxThread ) {
  int val = 0;
  CPXgetintparam( GetCplexEnv() , CPXPARAM_Threads , & val );
  return( val );
  }

 auto idx = Solver_2_MCFClass_int( par );
 if( idx >= 0 ) {
  int val;
  GetPar( idx , val );
  return( val );
  }

 return( get_dflt_int_par( par ) );
 }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 template<>
 double MCFSolver< MCFCplex >::get_dflt_dbl_par( idx_type par ) const { }

----------------------------------------------------------------------------*/

template<>
Solver::idx_type MCFSolver< MCFCplex >::int_par_str2idx(
					   const std::string & name ) const {
 if( name == "kReopt" )
  return( intLastParCDAS );
 if( name == "kQPMethod" )
  return( intLastParCDAS + 1 );

 return( CDASolver::int_par_str2idx( name ) );
 }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

template<>
Solver::idx_type MCFSolver< MCFCplex >::dbl_par_str2idx(
                                         const std::string & name ) const { }

----------------------------------------------------------------------------*/

template<>
const std::string & MCFSolver< MCFCplex >::int_par_idx2str( idx_type idx )
 const {
 static const std::array< std::string , 2 > my_int_pars_str = { "kReopt" ,
                                                                "kQPMethod" };
 return( idx >= intLastParCDAS ?
         my_int_pars_str[ idx - intLastParCDAS ] :
         CDASolver::int_par_idx2str( idx ) );
 }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

template<>
const std::string & MCFSolver< MCFCplex >::dbl_par_idx2str( idx_type idx )
 const { }
*/

/*--------------------------------------------------------------------------*/
/*--------------------- End File MCFCplexSolver.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
