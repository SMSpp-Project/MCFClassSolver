/*--------------------------------------------------------------------------*/
/*------------------------ File MCFCplexSolver.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Header file for MCFSolver< MCFCplex >, the MCFSolver whose :MCFClass is
 * MCFCplex, which declares the members that MCFCplexSolver.cpp specializes:
 * whoever makes an MCFSolver< MCFCplex > by itself, rather than by the
 * factory, includes it, so that it uses those and not the generic ones of
 * MCFSolver.h. Its intMaxThread is CPXPARAM_Threads of CPLEX, with the
 * same meaning as in SMS++ (1 the calling thread only, k at most k threads
 * including it, 0 as many as CPLEX sees fit), and its default is that of
 * CPLEX.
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
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __MCFCplexSolver
 #define __MCFCplexSolver  /* self-identification: #endif at the end */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "MCFSolver.h"

#include "MCFCplex.h"

/*--------------------------------------------------------------------------*/
/*-------------------------- NAMESPACE & USING -----------------------------*/
/*--------------------------------------------------------------------------*/

namespace SMSpp_di_unipi_it
{

/*--------------------------------------------------------------------------*/
/*------------------- SPECIALIZED MEMBERS OF MCFSolver ---------------------*/
/*--------------------------------------------------------------------------*/

template<>
int MCFSolver< MCFClass_di_unipi_it::MCFCplex >::Solver_2_MCFClass_int(
						      idx_type par ) const;

template<>
int MCFSolver< MCFClass_di_unipi_it::MCFCplex >::Solver_2_MCFClass_dbl(
						      idx_type par ) const;

template<>
Solver::idx_type
MCFSolver< MCFClass_di_unipi_it::MCFCplex >::get_num_int_par( void ) const;

template<>
int MCFSolver< MCFClass_di_unipi_it::MCFCplex >::get_dflt_int_par(
						      idx_type par ) const;

template<>
int MCFSolver< MCFClass_di_unipi_it::MCFCplex >::get_int_par(
						      idx_type par ) const;

template<>
Solver::idx_type MCFSolver< MCFClass_di_unipi_it::MCFCplex >::int_par_str2idx(
					    const std::string & name ) const;

template<>
const std::string &
MCFSolver< MCFClass_di_unipi_it::MCFCplex >::int_par_idx2str( idx_type idx )
 const;

/*--------------------------------------------------------------------------*/

}  // end( namespace SMSpp_di_unipi_it )

/*--------------------------------------------------------------------------*/

#endif  /* MCFCplexSolver.h included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File MCFCplexSolver.h -------------------------*/
/*--------------------------------------------------------------------------*/
