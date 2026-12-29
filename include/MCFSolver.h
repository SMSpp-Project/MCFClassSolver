/*--------------------------------------------------------------------------*/
/*-------------------------- File MCFSolver.h ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Header file for the MCFSolver class, implementing the Solver interface, in
 * particular in its CDASolver version, for Min-Cost Flow problems as set by
 * MCFBlock.
 *
 * This is only a relatively thin wrapper class around solvers under the
 * MCFClass interface. To avoid a pointer to an internal object, the class is
 * template over the underlying :MCFClass object, which implies that most of
 * the code is in the header file.
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Antonio Frangioni
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __MCFSolver
 #define __MCFSolver  /* self-identification: #endif at the end of the file */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <algorithm>

#include <cmath>

#include "CDASolver.h"

#include "MCFBlock.h"

#include "MCFClass.h"

/*--------------------------------------------------------------------------*/
/*-------------------------- NAMESPACE & USING -----------------------------*/
/*--------------------------------------------------------------------------*/

/// namespace for the Structured Modeling System++ (SMS++)
namespace SMSpp_di_unipi_it
{
 using namespace MCFClass_di_unipi_it;

 class MCFSolverState;  // forward declaration of MCFSolverState

/*--------------------------------------------------------------------------*/
/*------------------------------- CLASSES ----------------------------------*/
/*--------------------------------------------------------------------------*/
/** @defgroup MCFSolver_CLASSES Classes in MCFSolver.h
 *  @{ */

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS MCFSolver -------------------------------*/
/*--------------------------------------------------------------------------*/
/*--------------------------- GENERAL NOTES --------------------------------*/
/*--------------------------------------------------------------------------*/
/// CDASolver for MCFBlock
/** The MCFSolver implements the Solver interface for Min-Cost Flow problems
 * described by a MCFBlock. Because the linear MCF problem is a Linear Program
 * it has a(n exact) dual, and therefore MCFSolver implements the CDASolver
 * interface for also giving out dual information.
 *
 * This is only a relatively thin wrapper class around solvers under the
 * MCFClass interface. To avoid a pointer to an internal object, the class is
 * template over the underlying :MCFClass object, which implies that most of
 * the code is in the header file. The interface, and the reoptimization
 * after a change of the costs that kReopt asks for, are those of A.
 * Frangioni, A. Manca, "A computational study of cost reoptimization for
 * min-cost flow problems", INFORMS Journal on Computing 18(1), 61-70, 2006,
 * doi:10.1287/ijoc.1040.0081. The MCFSolver< MCFC > registered in the
 * factory, each if the module is built with its :MCFClass, are
 *
 * - MCFSolver< MCFSimplex >: the primal and dual network simplex methods,
 *   with the extra int parameters kAlgPrimal [MCFClass::kYes], kYes for
 *   the primal network simplex and kNo for the dual one, kAlgPricing
 *   [MCFSimplex::kCandidateListPivot], the pricing rule (kDantzig = 0, the
 *   most violated dual constraint, only with the primal simplex,
 *   kFirstEligibleArc = 1, the first eligible arc in round-robin, and
 *   kCandidateListPivot = 2, the candidate list rule), kNumCandList [0] and
 *   kHotListSize [0], the number of candidate lists and the size of the hot
 *   list of the latter, 0 meaning that MCFSimplex chooses them by the number
 *   of arcs for the primal simplex (below 10000, up to 100000, above) and
 *   by that of nodes for the dual one (below 10000 or not);
 *
 * - MCFSolver< RelaxIV >: the relaxation method of D.P. Bertsekas, P.
 *   Tseng, "Relaxation methods for minimum cost ordinary and generalized
 *   network flow problems", Operations Research 36(1), 93-114, 1988,
 *   doi:10.1287/opre.36.1.93, in the RELAX-IV code of D.P. Bertsekas, P.
 *   Tseng, MIT LIDS report P-2276, 1994, with the extra int parameter
 *   kAuction [MCFClass::kYes], kYes for the auction / shortest paths
 *   initialization and kNo for the one by single-node relaxation iterations;
 *   kYes is accepted only if RelaxIV is compiled with AUCTION == 1, as
 *   RelaxIV::SetPar() throws otherwise;
 *
 * - MCFSolver< CS2 >: the cost scaling push-relabel method of A.V.
 *   Goldberg, "An efficient implementation of a scaling minimum-cost flow
 *   algorithm", Journal of Algorithms 22(1), 1-29, 1997,
 *   doi:10.1006/jagm.1995.0805, with no extra parameter;
 *
 * - MCFSolver< MCFZIB >: the network simplex method of A. Löbel, "Solving
 *   large-scale real-world minimum-cost flow problems by a network simplex
 *   method", ZIB preprint SC-96-07, 1996, with no extra parameter;
 *
 * - MCFSolver< MCFCplex >: the network simplex method of CPLEX, with the
 *   extra int parameter kQPMethod [MCFClass::kYes, i.e., 1], the algorithm
 *   of CPLEX for a quadratic MCF (MCFCplex::QPMethod: 0 automatic, 1 primal
 *   simplex, 2 dual simplex, 3 network simplex, 4 barrier);
 *
 * - MCFSolver< SPTree >: the shortest path tree algorithms, for the
 *   uncapacitated MCF with one source node, with the extra int parameter
 *   kNegCycl
 *   [SPTree::kNoNegCst], what the costs may give: no negative cost
 *   (kNoNegCst), negative costs but no negative cycle (kNoNegCycl), or
 *   possibly a negative cycle (kMayNegCycl), the only value with which a
 *   negative cycle is found and reported as kUnbounded.
 *
 * All of them have the int parameter kReopt [MCFClass::kYes], kYes for
 * starting the next compute() from the last optimal solution and kNo for
 * starting from scratch; however, the value in force is that of the
 * :MCFClass until kReopt is set, by set_par() or by a ComputeConfig that
 * lists it or has f_diff == false, and MCFSimplex is constructed with kNo.
 * They also have the string parameter strDMXFile [""], the name of a file
 * to which compute() writes the instance in DIMACS format before solving
 * it (nothing if empty). The tolerances are described in "Other
 * initializations" below. */

template< typename MCFC >
class MCFSolver : public CDASolver , private MCFC {

/*--------------------------------------------------------------------------*/
/*----------------------- PUBLIC PART OF THE CLASS -------------------------*/
/*--------------------------------------------------------------------------*/

public:

/*--------------------------------------------------------------------------*/
/*---------------------------- PUBLIC TYPES --------------------------------*/
/*--------------------------------------------------------------------------*/
/** @name Public Types
 *  @{ */

 /*
 kUnEval = 0     compute() has not been called yet

 kUnbounded = kUnEval + 1     the model is provably unbounded

 kInfeasible                  the model is provably infeasible

 kBothInfeasible = kInfeasible + 1     both primal and dual infeasible

 kOK = 7         successful compute()
                 Any return value between kUnEval (excluded) and kOK
		 (included) means that the object ran smoothly

 kStopTime = kOK + 1          stopped because of time limit

 kStopIter                    stopped because of iteration limit

 kError = 15     compute() stopped because of unrecoverable error
                 Any return value >= kError means that the object was
		  forced to stop due to some error, e.g. of numerical nature

 kLowPrecision = kError + 1   a solution found but not provably optimal
 */

/*--------------------------------------------------------------------------*/

 /*
 intMaxIter = 0     maximum iterations for the next call to solve()

 intMaxSol          maximum number of different solutions to report

 intLogVerb         "verbosity" of the log

 intMaxDSol         maximum number of different dual solutions

 intLastParCDAS     first allowed parameter value for derived classes
 */

/*--------------------------------------------------------------------------*/

 /*
 dblMaxTime = 0    maximum time for the next call to solve()

 dblRelAcc         relative accuracy for declaring a solution optimal

 dblAbsAcc          absolute accuracy for declaring a solution optimal

 dblUpCutOff        upper cutoff for stopping the algorithm

 dblLwCutOff        lower cutoff for stopping the algorithm

 dblRAccSol          maximum relative error in any reported solution

 dblAAccSol          maximum absolute error in any reported solution

 dblFAccSol          maximum constraint violation in any reported solution

 dblRAccDSol         maximum relative error in any dual solution

 dblAAccDSol         maximum absolute error in any dual solution

 dblFAccDSol         maximum absolute error in any dual solution

 dblLastParCDAS      first allowed parameter value for derived classes
 */

/*--------------------------------------------------------------------------*/
 /// public enum "extending" int_par_type_CDAS to MCFSolver

 enum int_par_type_MCFS {
  kReopt = intLastParCDAS ,  ///< whether or not to reoptimize
  intLastParMCF    ///< first allowed parameter value for derived classes
                   /**< convenience value for easily allow derived classes
                    * to further extend the set of types of return codes */
  };             // end( int_par_type_MCFS )

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
 /// public enum "extending" dbl_par_type_CDAS to MCFSolver

 enum dbl_par_type_MCFS {
  dblLastParMCF = dblLastParCDAS
                   ///< first allowed parameter value for derived classes
                   /**< convenience value for easily allow derived classes
                    * to further extend the set of types of return codes */
  };             // end( dbl_par_type_MCFS )

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
 /// public enum "extending" str_par_type_CDAS to MCFSolver

 enum str_par_type_MCFS {
  strDMXFile = strLastParCDAS ,  ///< DMX filename to output the instance
  strLastParMCF    ///< first allowed parameter value for derived classes
                   /**< convenience value for easily allow derived classes
                    * to further extend the set of types of return codes */
  };             // end( dbl_par_type_MCFS )

/** @} ---------------------------------------------------------------------*/
/*----------------- CONSTRUCTING AND DESTRUCTING MCFSolver -----------------*/
/*--------------------------------------------------------------------------*/
/** @name Constructing and destructing MCFSolver
 *  @{ */

 /// constructor: does nothing special
 /** Void constructor: does nothing special, except verifying that the
  * template argument derives from MCFClass. */

 MCFSolver( void ) : CDASolver() , MCFC() {
  static_assert( std::is_base_of< MCFClass , MCFC >::value ,
                 "MCFSolver: MCFC must inherit from MCFClass" );
  }

/*--------------------------------------------------------------------------*/
 /// destructor: it has to release all the Modifications

 virtual ~MCFSolver() { }

/** @} ---------------------------------------------------------------------*/
/*-------------------------- OTHER INITIALIZATIONS -------------------------*/
/*--------------------------------------------------------------------------*/
/** @name Other initializations
 *
 * Parameter-wise, MCFSolver maps the parameters of [CDA]Solver
 *
 *  intMaxIter = 0    maximum iterations for the next call to solve()
 *  intMaxSol         maximum number of different solutions to report
 *  intLogVerb        "verbosity" of the log
 *  intMaxDSol        maximum number of different dual solutions
 *
 *  dblMaxTime = 0    maximum time for the next call to solve()
 *  dblRelAcc         relative accuracy for declaring a solution optimal
 *  dblAbsAcc         absolute accuracy for declaring a solution optimal
 *  dblUpCutOff       upper cutoff for stopping the algorithm
 *  dblLwCutOff       lower cutoff for stopping the algorithm
 *  dblRAccSol        maximum relative error in any reported solution
 *  dblAAccSol        maximum absolute error in any reported solution
 *  dblFAccSol        maximum constraint violation in any reported solution
 *  dblRAccDSol       maximum relative error in any dual solution
 *  dblAAccDSol       maximum absolute error in any dual solution
 *  dblFAccDSol       maximum absolute error in any dual solution
 *
 * into the parameter of MCFClass
 *
 * kMaxTime = 0       max time 
 * kMaxIter           max number of iteration
 * kEpsFlw            tolerance for flows
 * kEpsDfct           tolerance for deficits
 * kEpsCst            tolerance for costs
 *
 * It then "extends" them, using
 *
 *  intLastParCDAS    first allowed parameter value for derived classes
 *  dblLastParCDAS    first allowed parameter value for derived classes
 *
 * In particular, one now has
 *
 * intLastParCDAS ==> kReopt             whether or not to reoptimize
 *
 * and any other parameter of specific :MCFClass following. The default of
 * each of them, given by get_dflt_int_par(), is the value it has in the
 * :MCFClass as constructed, which MCFSolver does not change: kReopt is kYes
 * save for MCFSimplex, which is constructed with it kNo, its
 * reoptimization not being trusted yet, and kAuction of RelaxIV is kNo,
 * which is also the only value allowed if RelaxIV is compiled without the
 * auction initialization. This is done
 * via the two const static arrays Solver_2_MCFClass_int and
 * Solver_2_MCFClass_dbl, with a negative entry meaning "there is no such
 * parameter in MCFSolver".
 *
 * The tolerances of MCFClass are absolute, while how large they have to be
 * depends on the magnitude of the data: a reduced cost that is zero up to
 * the rounding of potentials of the order of the largest cost may be taken
 * for a negative one, and the algorithm may then pivot for ever. Hence,
 * dblRelAcc and dblFAccSol, if positive, are relative tolerances, which
 * compute() turns into absolute ones on the data of the current instance:
 * kEpsCst is dblRelAcc times the largest absolute value of a cost, and
 * kEpsFlw is dblFAccSol times the largest one among the finite capacities
 * and the absolute values of the deficits (1 when there is none), which
 * MCFClass scales by the number of nodes into kEpsDfct. They are computed
 * again only after a change of the data, and
 * they take the place of any absolute value given to kEpsCst (dblAAccDSol)
 * and kEpsFlw (dblAbsAcc). By default dblRelAcc is 0, i.e., kEpsCst is the
 * absolute one of MCFClass, while dblFAccSol is 1e-12: the default kEpsFlw
 * of MCFClass, 100 times the machine epsilon, is below the rounding of
 * flows larger than about 100, so that the flow left on the artificial
 * arcs by the rounding of fractional data made a feasible instance look
 * infeasible; the default dblFAccSol gives way to a dblAbsAcc that is set,
 * while a dblFAccSol that is set takes the place of it as above.
 *
 *  @{ */

 /// set the (pointer to the) Block that the Solver has to solve

 void set_Block( Block * block ) override
 {
  if( block == f_Block )  // actually doing nothing
   return;                // cowardly and silently return

  Solver::set_Block( block );  // attach to the new Block

  if( block ) {  // this is not just resetting everything
   auto MCFB = dynamic_cast< MCFBlock * >( block );
   if( ! MCFB )
    throw( std::invalid_argument(
		         "MCFSolver:set_Block: block must be a MCFBlock" ) );

   bool owned = MCFB->is_owned_by( f_id );
   if( ( ! owned ) && ( ! MCFB->read_lock() ) )
    throw( std::logic_error( "cannot acquire read_lock on MCFBlock" ) );

   // load the new MCFBlock into the :MCFClass object; if this throws
   // (say, a std::bad_alloc), give the read_lock back and detach, so that
   // the next set_Block() on the same MCFBlock loads it from scratch
   // rather than finding it already set and returning
   f_eps_stale = true;  // [see scale_eps()]
   try {
    load_net( MCFB );
    }
   catch( ... ) {
    if( ! owned )
     MCFB->read_unlock();
    try {
     Solver::set_Block( nullptr );
     }
    catch( ... ) {}
    throw;
    }
   // TODO: PreProcess() changes the internal data of the MCFSolver using
   //       information about how the data of the MCF is *now*. If the data
   //       changes, some of the deductions (say, reducing the capacity but
   //       of some arcs) may no longer be correct and they should be undone,
   //       there isn't any proper way to handle this. Thus, PreProcess() has
   //       to be disabled for now; maybe later on someone will take care to
   //       make this work (or maybe not).
   // MCFC::PreProcess();

   // once done, read_unlock the MCFBlock (if it was read-lock()-ed)
   if( ! owned )
    MCFB->read_unlock();

   // TODO: maybe log it
   }
  }  // end( set_Block )

/*--------------------------------------------------------------------------*/
 // set the ostream for the Solver log
 // not really, MCFClass objects are remarkably silent
 //
 // virtual void set_log( std::ostream *log_stream = nullptr ) override;

/*--------------------------------------------------------------------------*/

 using CDASolver::set_par;  // restore the hidden overloaded methods
 using CDASolver::get_int_par;
 using CDASolver::get_dbl_par;
 using CDASolver::get_str_par;

 void set_par( idx_type par , int value ) override {
  auto idx = Solver_2_MCFClass_int( par );
  if( idx  >= 0 )
   MCFC::SetPar( idx , int( value ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 void set_par( idx_type par , double value ) override {
  if( par == dblRelAcc ) {  // a relative tolerance of the costs
   f_rel_cst = value;
   f_eps_stale = true;
   return;
   }
  if( par == dblFAccSol ) {  // a relative tolerance of flows and deficits
   f_rel_flw = value;
   f_rel_flw_set = true;
   f_eps_stale = true;
   return;
   }
  if( par == dblAbsAcc )  // an absolute one, before the default relative
   f_abs_flw_set = true;
  auto idx = Solver_2_MCFClass_dbl( par );
  if( idx >= 0 )
   MCFC::SetPar( idx , double( value ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 void set_par( idx_type par , const std::string & value ) override {
  if( par == strDMXFile )
   f_dmx_file = value;
  }

/** @} ---------------------------------------------------------------------*/
/*--------------------- METHODS FOR SOLVING THE Block ----------------------*/
/*--------------------------------------------------------------------------*/
/** @name Solving the MCF encoded by the current MCFBlock
 *  @{ */

 /// (try to) solve the MCF encoded in the MCFBlock

 int compute( bool changedvars = true ) override
 {
  const static std::array< int , 6 > MCFstatus_2_sol_type = {
   kUnEval , Solver::kOK , kStopTime , kInfeasible , Solver::kUnbounded ,
   Solver::kError };

  lock();  // first of all, acquire self-lock
  
  if( ! f_Block ) {         // there is no [MCFBlock] to solve
   unlock();                // release self-lock
   return( kBlockLocked );  // return error
   }

  // read_lock the [MCF]Block, if not owned already
  BlockLock lck( f_Block , f_id , true );
  if( ! lck ) {             // on failure
   unlock();                // release self-lock
   return( kBlockLocked );  // return error
   }

  // the read_lock and the self-lock are given back, in this order, also if
  // an exception comes first
  try {
   // while [read_]locked, process any outstanding Modification
   process_outstanding_Modification();

   // and give MCFClass the tolerances of the data of now
   scale_eps();

   if( ! f_dmx_file.empty() ) {  // if so required
    // output the current instance (after the changes) to a DMX file
    std::ofstream ProbFile( f_dmx_file , ios_base::out | ios_base::trunc );
    if( ! ProbFile.is_open() )
     throw( std::logic_error( "cannot open DMX file " + f_dmx_file ) );

    WriteMCF( ProbFile );
    ProbFile.close();
    }
   }
  catch( ... ) {
   lck.unlock();
   unlock();
   throw;
   }

  lck.unlock();  // read_unlock the [MCF]Block, if it was actually locked

  // ensure the timer exists (or reset it)
  this->MCFC::SetMCFTime();

  // then (try to) solve the MCF
  this->MCFC::SolveMCF();

  unlock();  // release self-lock
  
  // now give out the result: note that the vector MCFstatus_2_sol_type[]
  // starts from 0 whereas the first value of MCFStatus is -1 (= kUnSolved),
  // hence the returned status has to be shifted by + 1
  return( MCFstatus_2_sol_type[ this->MCFC::MCFGetStatus() + 1 ] );
  }

/** @} ---------------------------------------------------------------------*/
/*---------------------- METHODS FOR READING RESULTS -----------------------*/
/*--------------------------------------------------------------------------*/
/** @name Accessing the found solutions (if any)
 *  @{ */

 double get_elapsed_time( void ) const override {
  return( this->MCFC::TimeMCF() );
  }
 
/*--------------------------------------------------------------------------*/

 OFValue get_lb( void ) override { return( this->MCFC::MCFGetDFO() ); }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 OFValue get_ub( void )  override { return( this->MCFC::MCFGetFO() ); }

/*--------------------------------------------------------------------------*/

 bool has_var_solution( void ) override {
  switch( this->MCFC::MCFGetStatus() ) {
   case( MCFClass::kOK ):
   case( MCFClass::kUnbounded ): return( true );
   default:                      return( false );
   }
  }

 /*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 bool has_dual_solution( void ) override {
  switch( this->MCFGetStatus() ) {
   case( MCFClass::kOK ):
   case( MCFClass::kUnfeasible ): return( true );
   default:                       return( false );
   }
  }

/*--------------------------------------------------------------------------*/
/*
 virtual bool is_var_feasible( void ) override { return( true ); }

 virtual bool is_dual_feasible( void ) override { return( true ); }
*/
/*--------------------------------------------------------------------------*/
 /// write the "current" flow in the x ColVariable of the MCFBlock
 /** Write the "current" flow in the x ColVariable of the MCFBlock. To keep
  * the same format as MCFBlock::get_Solution() and
  * MCFBlock::map[forward/back]_Modification(), the Configuration *solc can
  * be used to "partly" save it. In particular, if solc != nullptr, it is
  * a SimpleConfiguration< int >, and solc->f_value == 2, then *nothing is
  * done*, since the Configuration is meant to say "only save/map the dual
  * solution". In all other cases, the flow solution is saved. */

 void get_var_solution( Configuration * solc = nullptr ) override
 {
  if( ! f_Block )  // no [MCF]Block to write to
   return;         // cowardly and silently return

  auto tsolc = dynamic_cast< SimpleConfiguration< int > * >( solc );
  if( tsolc && ( tsolc->f_value == 2 ) )
   return;

  auto MCFB = static_cast< MCFBlock * >( f_Block );

  if( MCFB->is_restricted() ) {  // only the arcs that carry flow
   MCFBlock::Vec_FNumber X( MCFB->get_NArcs() );
   std::vector< MCFClass::Index > nms( MCFB->get_NArcs() + 1 );
   this->MCFGetX( X.data() , nms.data() );
   std::vector< std::pair< MCFBlock::Index , MCFBlock::FNumber > > sol;
   for( MCFClass::Index k = 0 ; nms[ k ] < Inf< MCFClass::Index >() ; ++k )
    if( X[ k ] != 0 )
     sol.emplace_back( nms[ k ] , X[ k ] );
   std::sort( sol.begin() , sol.end() );
   MCFB->set_x_sparse( std::move( sol ) );
   return;
   }

  MCFBlock::Vec_FNumber X( MCFB->get_NArcs() );
  this->MCFGetX( X.data() );
  MCFB->set_x( X.begin() );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
 /// write the "current" dual solution in the Constraint of the MCFBlock
 /** Write the "current" dual solution, i.e., node potentials and flow
  * reduced costs, in the dual variables of the Constraint (respectively,
  * the flow conservation constraints and bound ones) of the MCFBlock. To
  * keep the same format as MCFBlock::get_Solution() and
  * MCFBlock::map[forward/back]_Modification(), the Configuration *solc can
  * be used to "partly" save it. In particular, if solc != nullptr, it is
  * a SimpleConfiguration< int >, and solc->f_value == 1, then *nothing is
  * done*, since the Configuration is meant to say "only save/map the primal
  * solution". In all other cases, the flow solution is saved. */

 void get_dual_solution( Configuration * solc = nullptr ) override
 {
  if( ! f_Block )  // no [MCF]Block to write to
   return;         // cowardly and silently return

  auto tsolc = dynamic_cast< SimpleConfiguration< int > * >( solc );
  if( tsolc && ( tsolc->f_value == 1 ) )
   return;

  auto MCFB = static_cast< MCFBlock * >( f_Block );
  MCFBlock::Vec_CNumber Pi( MCFB->get_NNodes() );
  this->MCFGetPi( Pi.data() );
  MCFB->set_pi( Pi.begin() );
  
  MCFBlock::Vec_FNumber RC( MCFB->get_NArcs() );
  this->MCFGetRC( RC.data() );
  MCFB->set_rc( RC.begin() );
  }

/*--------------------------------------------------------------------------*/
 /// returns the current solution as a MCFSolution, out of the Solver's data
 /** Returns the current solution as a MCFSolution [see MCFBlock.h], built
  * out of the data structures of the MCFClass rather than by writing it in
  * the Variable and the Constraint of the MCFBlock and having it read back
  * from there: no abstract representation is therefore required to exist,
  * and the MCFBlock is not written into at all, hence it is not lock()-ed
  * and any number of Solver attached to it can produce their own Solution at
  * the same time.
  *
  * Which parts of the solution are saved, i.e., the flows, the potentials or
  * both, is not decided here: the MCFBlock is asked for an empty MCFSolution
  * with the very same Configuration it would be asked for the full one, and
  * the shape of what it returns is what says it [see
  * MCFBlock::get_Solution()].
  *
  * nullptr is returned if no solution is available; a direction, which this
  * Solver does not produce anyway [see get_var_direction()], is not looked
  * for. */

 [[nodiscard]] Solution * get_Solution( Configuration * solc = nullptr )
  override
 {
  if( ! f_Block )
   return( nullptr );

  if( ! this->has_var_solution() )  // there is no solution to give
   return( nullptr );

  auto MCFB = static_cast< MCFBlock * >( f_Block );
  auto sol = static_cast< MCFSolution * >( MCFB->get_Solution( solc , true ) );

  // an unbounded instance has a direction to give rather than a solution,
  // and the Solution says which of the two it holds [see unb_cycle()]
  const bool unb =
   this->MCFC::MCFGetStatus() == MCFClass::kUnbounded;

  if( ! sol->get_x().empty() ) {
   MCFBlock::Vec_FNumber X( MCFB->get_NArcs() , 0 );
   if( unb ) {
    if( ! unb_cycle( X ) ) {  // no certificate: nothing to give
     delete sol;
     return( nullptr );
     }
    sol->is_direction( true );
    }
   else
    this->MCFGetX( X.data() );

   sol->set_x( std::move( X ) );
   }

  if( ! sol->get_pi().empty() ) {
   MCFBlock::Vec_CNumber Pi( MCFB->get_NNodes() );
   this->MCFGetPi( Pi.data() );
   sol->set_pi( std::move( Pi ) );
   }

  return( sol );
  }

/*--------------------------------------------------------------------------*/
 /// the Solution is filled from the data of the MCFClass, not from the
 /// Variable

 [[nodiscard]] bool is_get_Solution_physical( void ) const override {
  return( true );
  }


 bool new_var_solution( void ) override { return( this->HaveNewX() ); }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 bool new_dual_solution( void )  override { return( this->HaveNewPi() ); }

/*--------------------------------------------------------------------------*/
/*
 virtual void set_unbounded_threshold( const OFValue thr ) override { }
*/

/*--------------------------------------------------------------------------*/

 /// a direction exists only if the MCF is unbounded, not if it is unfeasible

 bool has_var_direction( void ) override {
  return( this->MCFC::MCFGetStatus() == MCFClass::kUnbounded );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 /// no dual direction is provided [see get_dual_direction()]

 bool has_dual_direction( void ) override { return( false ); }

/*--------------------------------------------------------------------------*/
 /// write the current direction in the x ColVariable of the MCFBlock
 /** Write the unbounded primal direction, i.e., augmenting cycle with
  * negative cost and unbounded capacity, in the x ColVariable of the
  * MCFBlock. To keep the same format as MCFBlock::get_Solution() and
  * MCFBlock::map[forward/back]_Modification(), the Configuration *solc can
  * be used to "partly" save it. In particular, if solc != nullptr, it is
  * a SimpleConfiguration< int >, and solc->f_value == 2, then *nothing is
  * done*, since the Configuration is meant to say "only save/map the dual
  * information". In all other cases, the direction (cycle) is saved.
  *
  * The direction is one unit of flow along the cycle the :MCFClass gives as
  * the certificate of unboundedness [see MCFClass::MCFGetUnbCycl()], and the
  * MCFBlock is told that what its flow Variable hold is a direction rather
  * than a solution [see MCFBlock::is_direction()]. Not every :MCFClass
  * produces the cycle; the ones that do not make this method throw. */

 void get_var_direction( Configuration * dirc = nullptr ) override
 {
  if( ! f_Block )  // no [MCF]Block to write to
   return;         // cowardly and silently return

  auto tsolc = dynamic_cast< SimpleConfiguration< int > * >( dirc );
  if( tsolc && ( tsolc->f_value == 2 ) )
   return;

  auto MCFB = static_cast< MCFBlock * >( f_Block );
  MCFBlock::Vec_FNumber X( MCFB->get_NArcs() , 0 );
  if( ! unb_cycle( X ) )
   throw( std::logic_error( "MCFSolver::get_var_direction: this :MCFClass "
			    "gives no certificate of unboundedness" ) );

  MCFB->is_direction( true );  // what the Variable hold is a direction
  MCFB->set_x( X.begin() );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
 /// write the current dual direction in the Constraint of the MCFBlock
 /** Write the current unbounded dual direction, i.e., a cut separating two
  * shores to that the residual demand in one is greater than the capacity
  * across them, in the Constraint of the Block, in particular in the dual
  * variables of the flow conservation ones. To keep the same format as
  * MCFBlock::get_Solution() and MCFBlock::map[forward/back]_Modification(),
  * the Configuration *solc can be used to "partly" save it. In particular, if
  * solc != nullptr, it is a SimpleConfiguration< int >, and
  * solc->f_value == 1, then *nothing is done*, since the Configuration is
  * meant to say "only save/map the primal information". In all other cases,
  * the direction (cut) is saved.
  *
  * Or, rather, THIS SHOULD BE DONE, BUT THE METHOD IS NOT IMPLEMENTED yet:
  * it throws, and has_dual_direction() returns false. */

 void get_dual_direction( Configuration * dirc = nullptr ) override
 {
  auto tsolc = dynamic_cast< SimpleConfiguration< int > * >( dirc );
  if( tsolc && ( tsolc->f_value == 1 ) )
   return;

  throw( std::logic_error(
		   "MCFSolver::get_dual_direction: not implemented yet" ) );

  // TODO: implement using MCFC::MCFGetUnfCut()
  // anyway, unsure if any current :MCFClass properly implemente the latter
  }

/*--------------------------------------------------------------------------*/
/*
 virtual bool new_var_direction( void ) override { return( false ); }

 virtual bool new_dual_direction( void ) override{ return( false ); }
*/
/** @} ---------------------------------------------------------------------*/
/*-------------- METHODS FOR READING THE DATA OF THE Solver ----------------*/
/*--------------------------------------------------------------------------*/

/*
 virtual bool is_dual_exact( void ) const override { return( true ); }
*/

/*--------------------------------------------------------------------------*/
 /// "publicize" MCFClass::WriteMCF
 /** Make the method
  *
  *      void WriteMCF( ostream &oStrm , int frmt = 0 )
  *
  * of the base (private) MCFClass public, so that it can be freely used. */

 using MCFC::WriteMCF;

/*--------------------------------------------------------------------------*/
/*------------------- METHODS FOR HANDLING THE PARAMETERS ------------------*/
/*--------------------------------------------------------------------------*/
/** @name Handling the parameters of the MCFSolver
 *
 * Each MCFSolver< MCFC > may have its own extra int / double parameters. If
 * this is the case, it will have to specialize the following methods to
 * handle them. The general definition just handles the case of the
 *
 * intLastParCDAS ==> kReopt             whether or not to reoptimize
 *
 * extra (int) parameter and otherwise issues the method of the base
 * CDASolver class, which is OK for each MCFC that does *not* have any extra
 * parameter of the corresponding type (apart from that). The get_*_par()
 * methods exploit the same two const static arrays Solver_2_MCFClass_int and
 * Solver_2_MCFClass_dbl as the set_*_par(), with a negative entry meaning
 * "there is no such parameter in MCFSolver".
 *  @{ */

 [[nodiscard]] idx_type get_num_int_par( void ) const override {
  return( CDASolver::get_num_int_par() + 1 );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 [[nodiscard]] idx_type get_num_dbl_par( void ) const override {
  return( CDASolver::get_num_dbl_par() );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 [[nodiscard]] idx_type get_num_str_par( void ) const override {
  return( CDASolver::get_num_str_par() + 1 );
  }

/*--------------------------------------------------------------------------*/
 
 [[nodiscard]] int get_dflt_int_par( idx_type par ) const override {
  if( par == intLastParCDAS )  // as MCFClass is constructed
   return( MCFClass::kYes );

  return( CDASolver::get_dflt_int_par( par ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
 
 [[nodiscard]] double get_dflt_dbl_par( idx_type par ) const override {
  if( par == dblRelAcc )
   return( 0 );  // no relative tolerance [see scale_eps()]
  if( par == dblFAccSol )
   return( 1e-12 );  // a relative tolerance [see scale_eps()]
  return( CDASolver::get_dflt_dbl_par( par ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 [[nodiscard]] const std::string & get_dflt_str_par( idx_type par )
  const override {
  static const std::string _empty;
  if( par == strLastParCDAS )
   return( _empty );

  return( CDASolver::get_dflt_str_par( par ) );
  }

/*--------------------------------------------------------------------------*/
 
 [[nodiscard]] int get_int_par( idx_type par ) const override {
  auto idx = Solver_2_MCFClass_int( par );
  if( idx >= 0 ) {
   int val;
   this->GetPar( idx , val );
   return( val );
   }

  return( get_dflt_int_par( par ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
 
 [[nodiscard]] double get_dbl_par( idx_type par ) const override {
  if( par == dblRelAcc )
   return( f_rel_cst );
  if( par == dblFAccSol )
   return( f_rel_flw );
  auto idx = Solver_2_MCFClass_dbl( par );
  if( idx >= 0 ) {
   double val;
   this->GetPar( idx , val );
   return( val );
   }

  return( get_dflt_dbl_par( par ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
 
 [[nodiscard]] const std::string & get_str_par( idx_type par )
  const override {
  if( par == strDMXFile )
   return( f_dmx_file );

  return( get_dflt_str_par( par ) );
  }

/*--------------------------------------------------------------------------*/

 [[nodiscard]] idx_type int_par_str2idx( const std::string & name )
  const override {
  if( name == "kReopt" )
   return( kReopt );

  return( CDASolver::int_par_str2idx( name ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 [[nodiscard]] idx_type dbl_par_str2idx( const std::string & name )
  const override {
  return( CDASolver::dbl_par_str2idx( name ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 [[nodiscard]] idx_type str_par_str2idx( const std::string & name )
  const override {
  if( name == "strDMXFile" )
   return( strDMXFile );

  return( CDASolver::str_par_str2idx( name ) );
  }

/*--------------------------------------------------------------------------*/

 [[nodiscard]] const std::string & int_par_idx2str( idx_type idx )
  const override {
  static const std::string my_name = "kReopt";

  if( idx == intLastParCDAS )
   return( my_name );

  return( CDASolver::int_par_idx2str( idx ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 [[nodiscard]] const std::string & dbl_par_idx2str( idx_type idx )
  const override {
  return( CDASolver::dbl_par_idx2str( idx ) );
  }

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/

 [[nodiscard]] const std::string & str_par_idx2str( idx_type idx )
  const override {
  static const std::string my_name = "strDMXFile";

  if( idx == strDMXFile )
   return( my_name );

  return( CDASolver::str_par_idx2str( idx ) );
  }

/** @} ---------------------------------------------------------------------*/
/*------------ METHODS FOR HANDLING THE State OF THE MCFSolver -------------*/
/*--------------------------------------------------------------------------*/
/** @name Handling the State of the MCFSolver
 *  @{ */

 [[nodiscard]] State * get_State( void ) const override;

/*--------------------------------------------------------------------------*/

 void put_State( const State & state ) override;

/*--------------------------------------------------------------------------*/

 void put_State( State && state ) override;

/** @} ---------------------------------------------------------------------*/
/*------------- METHODS FOR ADDING / REMOVING / CHANGING DATA --------------*/
/*--------------------------------------------------------------------------*/
/** @name Changing the data of the model
 *  @{ */

 /** The only reason why MCFSolver::add_Modification() needs be defined is to
  * properly react to NBModification. Indeed, the correct reaction is to
  * *immediately* reload the MCFBlock, besides clearing the list of
  * Modification as Solver::add_Modification() already does. The issue is
  * that if arcs/nodes are added/deleted after the NBModification is issued
  * but before it is processed, then the number of nodes/arcs at the moment
  * in which the NBModification is processed is different from that at the
  * moment in which is issued, which may break the "naming convention"
  * (because the name of, say, a newly created arc depends on the current
  * state and/or number of the arcs).
  *
  * The closed and deleted arcs of the MCFBlock are closed and deleted in
  * the :MCFClass object too [see load_net()]. */

 void add_Modification( sp_Mod &mod ) override {
  if( std::dynamic_pointer_cast< const NBModification >( mod ) ) {
   // this is the "nuclear option": the MCFBlock has been re-loaded, so
   // the MCFClass solver also has to (immediately)
   auto MCFB = static_cast< MCFBlock * >( f_Block );
   f_eps_stale = true;  // [see scale_eps()]
   load_net( MCFB );
   // TODO: PreProcess() changes the internal data of the MCFSolver using
   //       information about how the data of the MCF is *now*. If the
   //       data changes, some of the deductions (say, reducing the capacity
   //       of some arcs) may no longer be correct and they should be undone,
   //       but there isn't any proper way to handle this. Thus, PreProcess()
   //       has to be disabled for now; maybe later on someone will take
   //       care to make this work (or maybe not).
   // MCFC::PreProcess();
   // besides, any outstanding modification makes no sense any longer
   mod_clear();
   }
  else
   push_back( mod );
  }

/*--------------------------------------------------------------------------*/
/*-------------------------------- FRIENDS ---------------------------------*/
/*--------------------------------------------------------------------------*/

 friend class MCFSolverState;  // make MCFSolverState friend

/** @} ---------------------------------------------------------------------*/
/*--------------------- PROTECTED PART OF THE CLASS ------------------------*/
/*--------------------------------------------------------------------------*/

protected:

/*--------------------------------------------------------------------------*/
 /// loads the MCFBlock into the :MCFClass object
 /** Loads the MCFBlock into the :MCFClass object, its closed and deleted
  * arcs comprised: neither U nor C says them, since a closed arc is a fixed
  * Variable and a deleted one has a NaN cost. LoadNet() takes finite costs
  * only (a solver may not end on a NaN one, as CPLEX does not), hence a
  * deleted arc is given cost 0 before it is deleted. */

 void load_net( MCFBlock * MCFB ) {
  const auto & C = MCFB->get_C();
  MCFBlock::Vec_CNumber C0;
  if( std::any_of( C.begin() , C.end() ,
		   []( auto c ) { return( std::isnan( c ) ); } ) ) {
   C0 = C;
   for( auto & c : C0 )
    if( std::isnan( c ) )
     c = 0;
   }
  const auto & CL = C0.empty() ? C : C0;

  MCFC::LoadNet( MCFB->get_MaxNNodes() , MCFB->get_MaxNArcs() ,
		 MCFB->get_NNodes() , MCFB->get_NArcs() ,
		 MCFB->get_U().empty() ? nullptr : MCFB->get_U().data() ,
		 CL.empty() ? nullptr : CL.data() ,
		 MCFB->get_B().empty() ? nullptr : MCFB->get_B().data() ,
		 MCFB->get_SN().data() , MCFB->get_EN().data() );
  for( MCFBlock::Index i = 0 ; i < MCFB->get_NArcs() ; ++i )
   if( MCFB->is_deleted( i ) )
    MCFC::DelArc( i );
   else
    if( MCFB->is_closed( i ) )
     MCFC::CloseArc( i );
  }

/*--------------------------------------------------------------------------*/
/*-------------------------- PROTECTED METHODS -----------------------------*/
/*--------------------------------------------------------------------------*/

 void process_outstanding_Modification( void );

 void guts_of_poM( c_p_Mod mod );

/*--------------------------------------------------------------------------*/
 /// one unit of flow along the cycle that proves the instance unbounded
 /** Writes in X one unit of flow along the directed cycle of negative cost
  * and infinite capacity that the :MCFClass gives as the certificate of
  * unboundedness, which is a direction of the MCFBlock [see
  * MCFBlock::is_direction()], and returns true; returns false, leaving X
  * alone, if the :MCFClass does not give the cycle, which not all of them
  * do [see MCFClass::MCFGetUnbCycl()]. */

 bool unb_cycle( MCFBlock::Vec_FNumber & X ) {
  auto MCFB = static_cast< MCFBlock * >( f_Block );
  MCFBlock::Subset Pred( MCFB->get_NNodes() + 1 );
  MCFBlock::Subset ArcPred( MCFB->get_NNodes() + 1 );

  auto strt = this->MCFC::MCFGetUnbCycl( Pred.data() , ArcPred.data() );
  if( strt == Inf< MCFBlock::Index >() )
   return( false );

  for( auto nd = strt ; ; ) {
   X[ ArcPred[ nd ] ] = 1;
   if( ( nd = Pred[ nd ] ) == strt )
    break;
   }

  return( true );
  }

/*--------------------------------------------------------------------------*/

 int Solver_2_MCFClass_int( idx_type par ) const;

 int Solver_2_MCFClass_dbl( idx_type par ) const;

/*--------------------------------------------------------------------------*/
/*---------------------------- PROTECTED FIELDS  ---------------------------*/
/*--------------------------------------------------------------------------*/

 std::string f_dmx_file;  // string for DMX file output

 double f_rel_cst = 0;      // dblRelAcc, the relative tolerance of the costs
 double f_rel_flw = 1e-12;  // dblFAccSol, the one of flows and deficits
 bool f_rel_flw_set = false;  // whether dblFAccSol was set
 bool f_abs_flw_set = false;  // whether dblAbsAcc was set
 bool f_eps_stale = true;   // whether the data changed since scale_eps()

/*--------------------------------------------------------------------------*/
 /// gives MCFClass the absolute tolerances of the relative ones
 /** If dblRelAcc (dblFAccSol) is positive and the data have changed since
  * the last call, sets kEpsCst (kEpsFlw, hence kEpsDfct) to it times the
  * largest absolute value of a cost (of a finite capacity or a deficit), or
  * 1 if there is none. The f_Block must be [read_]locked. */

 void scale_eps( void ) {
  if( ( ! f_eps_stale ) || ( ( f_rel_cst <= 0 ) && ( f_rel_flw <= 0 ) ) )
   return;

  auto MCFB = static_cast< MCFBlock * >( f_Block );
  if( f_rel_cst > 0 ) {
   double cmax = 0;
   for( auto c : MCFB->get_C() )
    cmax = std::max( cmax , std::abs( double( c ) ) );
   MCFC::SetPar( MCFClass::kEpsCst , f_rel_cst * ( cmax > 0 ? cmax : 1 ) );
   }
  if( ( f_rel_flw > 0 ) && ( f_rel_flw_set || ( ! f_abs_flw_set ) ) ) {
   double fmax = 0;
   for( auto u : MCFB->get_U() )
    if( u < Inf< double >() )
     fmax = std::max( fmax , double( u ) );
   for( auto b : MCFB->get_B() )
    fmax = std::max( fmax , std::abs( double( b ) ) );
   MCFC::SetPar( MCFClass::kEpsFlw , f_rel_flw * ( fmax > 0 ? fmax : 1 ) );
   }
  f_eps_stale = false;
  }

/*--------------------------------------------------------------------------*/
/*--------------------- PRIVATE PART OF THE CLASS --------------------------*/
/*--------------------------------------------------------------------------*/

 private:

/*--------------------------------------------------------------------------*/
/*-------------------------- PRIVATE METHODS -------------------------------*/
/*--------------------------------------------------------------------------*/

 SMSpp_insert_in_factory_h;

/*--------------------------------------------------------------------------*/

 };  // end( class MCFSolver )

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS MCFSolverState ---------------------------*/
/*--------------------------------------------------------------------------*/
/// class to describe the "internal state" of a MCFSolver
/** Derived class from State to describe the "internal state" of a MCFSolver,
 *  i.e., a MCFClass::MCFState (*). Since MCFClass::MCFState does not allow
 *  serialization, all that part does not work.  */

class MCFSolverState : public State
{
/*----------------------- PUBLIC PART OF THE CLASS -------------------------*/

 public:

/*------------- CONSTRUCTING AND DESTRUCTING MCFSolverState ----------------*/

 /// constructor, doing everything or nothing.
 /** Constructor of MCFSolverState. If provided with a pointer to a MCFSolver
  * it immediately copies its "internal state", which is the only way in which
  * the MCFSolverState can be initialised out of an existing MCFSolver. If
  * nullptr is passed (as by default), then an "empty" MCFSolverState is
  * constructed that can only be filled by calling deserialize().
  *
  * Note: to avoid having to duplicate the SMSpp_insert_in_factory_cpp call
  *       for every MCFClass, the pointer is directly that of a MCFClass,
  *       since every MCFSolver derives from a :MCFClass and we only need
  *       access to MCFGetState(). */

 MCFSolverState( MCFClass * mcfc = nullptr ) : State() {
  f_state = mcfc ? mcfc->MCFGetState() : nullptr;
  }

/*--------------------------------------------------------------------------*/
 /// de-serialize a MCFSolverState out of netCDF::NcGroup
 /** Should de-serialize a MCFSolverState out of netCDF::NcGroup, but in
  * fact it does not work. */

 void deserialize( const netCDF::NcGroup & group ) override {
  f_state = nullptr;
  }

/*--------------------------------------------------------------------------*/
 /// destructor

 virtual ~MCFSolverState() { delete f_state; }

/*---------- METHODS DESCRIBING THE BEHAVIOR OF A MCFSolverState -----------*/

 /// serialize a MCFSolverState into a netCDF::NcGroup
 /** The method should serialize the MCFSolverState into the provided
  * netCDF::NcGroup, so that it can later be read back by deserialize(), but
  * in fact it does not work. */

 void serialize( netCDF::NcGroup & group ) const override {}

/*-------------------------------- FRIENDS ---------------------------------*/

 template< class MCFC >
 friend class MCFSolver;  // make MCFSolver friend

/*-------------------- PROTECTED PART OF THE CLASS -------------------------*/

 protected:

/*-------------------------- PROTECTED METHODS -----------------------------*/

 void print( std::ostream &output ) const override {
  output << "MCFSolverState [" << this << "]";
  }

/*--------------------------- PROTECTED FIELDS -----------------------------*/

 MCFClass::MCFStatePtr f_state;   ///< the (pointer to) MCFState

/*---------------------- PRIVATE PART OF THE CLASS -------------------------*/

 private:

/*---------------------------- PRIVATE FIELDS ------------------------------*/

 SMSpp_insert_in_factory_h;

/*--------------------------------------------------------------------------*/

 };  // end( class( MCFSolverState ) )

/** @} end( group( MCFSolver_CLASSES ) ) */
/*--------------------------------------------------------------------------*/
/*------------------- inline methods implementation ------------------------*/
/*--------------------------------------------------------------------------*/

template< class MCFC >
State * MCFSolver< MCFC >::get_State( void ) const {
 return( new MCFSolverState( const_cast< MCFSolver< MCFC > * >( this ) ) );
 }

/*--------------------------------------------------------------------------*/

template< class MCFC >
void MCFSolver< MCFC >::put_State( const State & state ) {
 // if state is not a const MCFSolverState &, exception will be thrown
 auto s = dynamic_cast< const MCFSolverState & >( state );

 this->MCFPutState( s.f_state );
 }

/*--------------------------------------------------------------------------*/

template< class MCFC >
void MCFSolver< MCFC >::put_State( State && state ) {
 // if state is not a MCFSolverState &&, exception will be thrown
 auto s = dynamic_cast< MCFSolverState && >( state );

 this->MCFPutState( s.f_state );
 }

/*--------------------------------------------------------------------------*/

template< class MCFC >
void MCFSolver< MCFC >::process_outstanding_Modification( void )
{
 // no-frills loop: do them in order, with no attempt at optimizing
 // note that NBModification have already been dealt with and therefore need
 // not be considered here

 for( ; ; ) {
  auto mod = pop();
  if( ! mod )
   break;

  guts_of_poM( mod.get() );
  }
 }  // end( MCFSolver::process_outstanding_Modification )

/*--------------------------------------------------------------------------*/

template< class MCFC >
void MCFSolver< MCFC >::guts_of_poM( c_p_Mod mod )
{
 auto MCFB = static_cast< MCFBlock * >( f_Block );
 f_eps_stale = true;  // the data may change [see scale_eps()]

 // process Modification - - - - - - - - - - - - - - - - - - - - - - - - - - -
 //- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 /* This requires to patiently sift through the possible Modification types
  * to find what this Modification exactly is, and call the appropriate
  * method of MCFClass. */

 // GroupModification- - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 if( auto tmod = dynamic_cast< const GroupModification * >( mod ) ) {
  for( const auto & submod : tmod->sub_Modifications() )
   guts_of_poM( submod.get() );

  return;
  }

 // MCFBlockRngdMod- - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 /* Note: in the following we can assume that C, B and U are nonempty. This
  * is because they can be empty only if they are so when the object is
  * loaded. But if a Modification has been issued they are no longer empty (a
  * Modification changin nothing from the "empty" state is not issued). */

 if( auto tmod = dynamic_cast< const MCFBlockRngdMod * >( mod ) ) {
  auto rng = tmod->rng();

  switch( tmod->type() ) {
   case( MCFBlockMod::eChgCost ):
    if( rng.second == rng.first + 1 ) {
     if( ! MCFB->is_deleted( rng.first ) )
      MCFC::ChgCost( rng.first , MCFB->get_C( rng.first ) );
     }
    else {
     if( std::any_of( MCFB->get_C().data() + rng.first ,
		      MCFB->get_C().data() + rng.second ,
		      []( auto ci ) { return( std::isnan( ci ) ); } ) ) {
      MCFBlock::Vec_CNumber NCost( MCFB->get_C().data() + rng.first ,
				   MCFB->get_C().data() + rng.second );
      for( auto & ci : NCost )
       if( std::isnan( ci ) )
	ci = 0;

      MCFC::ChgCosts( NCost.data() , nullptr , rng.first , rng.second );
      }
     else
      MCFC::ChgCosts( MCFB->get_C().data() + rng.first , nullptr ,
		      rng.first , rng.second );
     }
    return;

   case( MCFBlockMod::eChgCaps ):
    if( rng.second == rng.first + 1 ) {
     if( ! MCFB->is_deleted( rng.first ) )
      MCFC::ChgUCap( rng.first , MCFB->get_U( rng.first ) );
     }
    else
     MCFC::ChgUCaps( MCFB->get_U().data() + rng.first , nullptr ,
		     rng.first , rng.second );
    return;

   case( MCFBlockMod::eChgDfct ):
    if( rng.second == rng.first + 1 )
     MCFC::ChgDfct( rng.first , MCFB->get_B( rng.first ) );
    else
     MCFC::ChgDfcts( MCFB->get_B().data() + rng.first , nullptr ,
		     rng.first , rng.second );
    return;

   case( MCFBlockMod::eOpenArc ):
    for( ; rng.first < rng.second ; ++rng.first )
     if( ( ! MCFB->is_deleted( rng.first ) ) &&
	 ( ! MCFC::IsDeletedArc( rng.first ) ) )
      MCFC::OpenArc( rng.first );
    return;

   case( MCFBlockMod::eCloseArc ):
    for( ; rng.first < rng.second ; ++rng.first )
     if( ( ! MCFB->is_deleted( rng.first ) ) &&
	 ( ! MCFC::IsDeletedArc( rng.first ) ) )
      MCFC::CloseArc( rng.first );
    return;

   case( MCFBlockMod::eAddArc ): {
    auto ca = MCFB->get_C( rng.first );
    auto arc = MCFC::AddArc( MCFB->get_SN( rng.first ) ,
			     MCFB->get_EN( rng.first ) ,
			     MCFB->get_U( rng.first ) ,
			     std::isnan( ca ) ? 0 : ca );
    if( arc != rng.first )
     throw( std::logic_error( "name mismatch in AddArc()" ) );
    return;
    }

   case( MCFBlockMod::eRmvArc ):
    MCFC::DelArc( rng.second - 1 );
    return;

   default: throw( std::invalid_argument( "unknown MCFBlockRngdMod type" ) );
   }
  }

 // MCFBlockSbstMod- - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 if( auto tmod = dynamic_cast< const MCFBlockSbstMod * >( mod ) ) {
  switch( tmod->type() ) {
   case( MCFBlockMod::eOpenArc ):
    for( auto arc : tmod->nms() )
     if( ( ! MCFB->is_deleted( arc ) ) &&
	 ( ! MCFC::IsDeletedArc( arc ) ) )
      MCFC::OpenArc( arc );
    return;

   case( MCFBlockMod::eCloseArc ):
    for( auto arc : tmod->nms() )
     if( ( ! MCFB->is_deleted( arc ) ) &&
	 ( ! MCFC::IsDeletedArc( arc ) ) )
      MCFC::CloseArc( arc );
    return;
    }

  // have to InINF-terminate the vector of indices (damn!)
  // meanwhile, when appropriate remove the indices of deleted
  // arcs for which the operations make no sense;
                                                     ;
  switch( tmod->type() ) {
   case( MCFBlockMod::eChgCost ): {
    MCFBlock::Subset nmsI;
    nmsI.reserve( tmod->nms().size() + 1 );
    MCFBlock::Vec_CNumber NCost;
    NCost.reserve( tmod->nms().size() );
    auto & C = MCFB->get_C();
    for( auto i : tmod->nms() )
     if( auto ci = C[ i ] ; ! std::isnan( ci ) ) {
      NCost.push_back( ci );
      nmsI.push_back( i );
      }
    nmsI.push_back( Inf< MCFBlock::Index >() );

    MCFC::ChgCosts( NCost.data() , nmsI.data() );
    return;
    }

   case( MCFBlockMod::eChgCaps ): {
    MCFBlock::Subset nmsI;
    nmsI.reserve( tmod->nms().size() + 1 );
    MCFBlock::Vec_FNumber NCap;
    NCap.reserve( tmod->nms().size() );
    auto & C = MCFB->get_C();
    auto & U = MCFB->get_U();
    for( auto i : tmod->nms() )
     if( ! std::isnan( C[ i ] ) ) {
      NCap.push_back( U[ i ] );
      nmsI.push_back( i );
      }
    nmsI.push_back( Inf< MCFBlock::Index >() );

    MCFC::ChgUCaps( NCap.data() , nmsI.data() );
    return;
    }

   case( MCFBlockMod::eChgDfct ): {
    MCFBlock::Vec_FNumber NDfct( tmod->nms().size() );
    MCFBlock::Subset nmsI( tmod->nms().size() + 1 );
    *copy( tmod->nms().begin() , tmod->nms().end() , nmsI.begin() ) =
                                                   Inf< MCFBlock::Index >();
    auto B = MCFB->get_B();
    for( MCFBlock::Index i = 0 ; i < NDfct.size() ; i++ )
     NDfct[ i ] = B[ nmsI[ i ] ];

    MCFC::ChgDfcts( NDfct.data() , nmsI.data() );
    return;
    }

   default: throw( std::invalid_argument( "unknown MCFBlockSbstMod type" ) );
   }
  }

 // any remaining Modification is plainly ignored, since it must be an
 // "abstract" Modification, which this Solver does not need to look at

 }  // end( guts_of_poM )

/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/

}  // end( namespace SMSpp_di_unipi_it )

/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/

#endif  /* MCFSolver.h included */

/*--------------------------------------------------------------------------*/
/*------------------------- End File MCFSolver.h ---------------------------*/
/*--------------------------------------------------------------------------*/





