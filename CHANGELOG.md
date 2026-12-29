# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- `MCFSolver` writes in a restricted `MCFBlock` [see
  `MCFBlock::is_restricted()`] the sparse solution of the arcs that carry
  flow

### Changed

- the makefiles declare `MCFSolver< MCFCplex >` by `SMSppSOplugin` of the
  core: wherever the objects of the module go in its shared library it is
  the plugin `MCFCplexSolver`, the only binary that links CPLEX [see
  `lib/makefile-shared` of SMS++]

- with the shared libraries `MCFSolver< MCFCplex >` is in a plugin of its
  own, `MCFCplexSolver` [see `smspp_backend()` in `SMSppModule.cmake` of
  SMS++], the only binary that links CPLEX, through the library
  `MCFClass::MCFCplex` that MCFClass now builds apart, which a program
  loads when it asks the factory for it: the library of the module and the
  programs that link it no longer need CPLEX; its code moved from
  `src/MCFSolver.cpp` to `src/MCFCplexSolver.cpp`

- the makefiles give the shared library of the module by default, a DLL on
  Windows, as CMake does, and its objects with `SMSppSTATIC` [see
  `lib/makefile-shared` of SMS++]

- the library is kept in whoever links it by a source that calls its
  `SMSpp_force_load_` function, the tests and the tools take the static
  libraries whole by the `WHOLE_ARCHIVE` feature of CMake and copy the DLLs
  next to them only where there are any, and the installed run-time path is
  the one of `smspp_install_rpath()`, with no test on the system or on the
  compiler [see `SMSppModule.cmake` of SMS++]; CMake 3.24 or later is needed

- the batteries and the scripts that write the data are run by the `bash`
  that `SMSpp_BASH` finds, with the testers named by `$<TARGET_FILE>`, on
  every system

- the Doxygen of `MCFSolver` lists the registered `MCFSolver< MCFC >` with
  the source of each algorithm, their extra parameters with values and
  defaults (`kAlgPrimal`, `kAlgPricing`, `kNumCandList`, `kHotListSize`,
  `kAuction`, `kQPMethod`, `kNegCycl`), `kReopt` and `strDMXFile`

### Fixed

- MCFClass at the fix of `MCFSimplex` on the platforms where `char` is
  unsigned (arm64 Linux): the states of the arcs, negative, are kept in a
  `signed char`, so that the arcs are no longer taken for basic or at a
  bound they are not at

- `MCFSolver< MCFCplex >` passes `intMaxThread` to CPLEX as
  `CPXPARAM_Threads`, whose default (0, as many threads as CPLEX sees fit)
  it takes, as `CPXMILPSolver` does; before, it ignored it, and CPLEX
  always ran with its default

- `MCFSolver::compute()` gives back its own lock when there is no `Block`
  or it cannot be read-locked, which it kept, and the read-lock of the
  `MCFBlock` and its own lock also when processing the `Modification` or
  writing the DMX file throws (by the `BlockLock` of SMS++);
  `defaults_test` checks `compute()` with no `Block`

- `MCFSolver` keeps in view all the `set_par()` and `get_*_par()` of its
  base, by index and by name, which those it redefines hid when it is the
  static type of the call (e.g., `set_par( "intMaxIter" , 5 )` did not
  compile)

- `MCFSolver::set_Block()` gives back the read lock of the `MCFBlock` and
  detaches when loading it throws (e.g., a `std::bad_alloc`), so that the
  next `set_Block()` on the same `MCFBlock` loads it from scratch rather
  than returning with the network loaded half-way

- the interface of the C++20 module (`src/MCFClassSolver.cppm`) leaves out
  `MCFCplexSolver.h`, which needs CPLEX, so that its check no longer fails
  in a build without it

- the Doxygen of `MCFSolver` says how `kNumCandList` and `kHotListSize`
  at 0 are chosen, and that the value of `kReopt` in force is that of the
  `:MCFClass` until it is set (`MCFSimplex` is constructed with `kNo`)

- `MCFSolver< MCFCplex >::int_par_str2idx( "kQPMethod" )` returns
  `intLastParCDAS + 1`, the index that `int_par_idx2str()` and
  `get_dflt_int_par()` give to `kQPMethod`, as the other `MCFSolver` do: it
  returned `MCFCplex::kQPMethod + 1`, a parameter of `MCFClass` that is the
  same number only because `MCFClass` and `CDASolver` have 6 `int`
  parameters each before their first free value
- `get_dflt_int_par()` of `MCFSolver< MCFSimplex >` gives `kReopt` as
  `kNo`, the value of `MCFSimplex` as constructed, instead of `kYes`, which
  turned the reoptimization on only when the parameters were reset to the
  defaults; that of `MCFSolver< RelaxIV >` gives `kAuction` as `kNo`, as
  `RelaxIV` is constructed, instead of `kYes`, which made a reset to the
  defaults throw where `RelaxIV` has no auction initialization
- `MCFClassSolver_test` of the CMake build makes `MCFSolver< MCFCplex >`
  where MCFClass has `MCFCplex`, as the makefile build does: the test of
  `HAVE_CPLEX`, a macro that is no variable of CMake, always gave
  `MCFSolver< MCFSimplex >`; the tester includes the new
  `MCFCplexSolver.h`, which declares the members that
  `MCFSolver< MCFCplex >` specializes, so that it uses them and not the
  generic ones

- `MCFSolver` loads a deleted arc with cost 0, and then deletes it: the
  NaN cost that `MCFBlock` gives it is no cost that `LoadNet()` takes, and
  the network simplex of CPLEX did not end on it, so that an
  `MCFSolver< MCFCplex >` attached to an `MCFBlock` with deleted arcs ran
  forever

- `MCFSolver::has_dual_direction()` returns `false`, as
  `get_dual_direction()` is not implemented and throws

- `MCFSolver::has_var_direction()` is true only if the MCF is unbounded: it
  was always true, so that a `LagBFunction` whose MCF was unfeasible asked
  for a direction and `get_var_direction()` threw, there being no cycle

## [0.5.0] - 2026-11-16

### Fixed

- the tester uses `smspp_terminate()` of the core, with which it aborts with
  a message when `std::terminate()` is called with no exception, e.g., by the
  destructor of a `std::thread` that can still be joined, where rethrowing
  the null exception crashed

- the installed module `smspp.mcfclasssolver` could not be imported, since
  its package gave the interface of the module the target of the library by
  its name in the build tree, which an installed package does not have

- `MCFClass::LoadDMX` could not read a DIMACS file with an infinite
  capacity, written as `inf` by `WriteMCF` and as `+Inf` by
  `MCFBlock::print`; it now reads them as `Inf< FNumber >()`

- `MCFSolver` left `kEpsFlw` to the absolute default of `MCFClass`, 100
  times the machine epsilon, which is below the rounding of flows larger
  than about 100: with fractional deficits the flow left on the artificial
  arcs by the rounding made `MCFSimplex` and `RelaxIV` declare a feasible
  instance infeasible; `dblFAccSol` is now 1e-12 by default, a relative
  tolerance, which gives way to a `dblAbsAcc` that is set

- `MCFSolver` loaded an `MCFBlock` with its closed and deleted arcs open,
  when attached and when reloading it after an `NBModification`, since
  neither the capacities nor the costs say them: it now closes and deletes
  them in the `:MCFClass` object too, so that, e.g., the `MCFSolver` of a
  copy made after some arcs were closed no longer puts flow on them

- the tester returned 0 also when a check failed, so that neither the
  `batch` files nor CTest saw the failure; it also checks that an
  `MCFSolver` attached after the changes finds the same optimum

## [0.4.0] - 2026-11-03

### Added

- the makefiles build the C++20 module `smspp.mcfclasssolver` when
  `SMSppMOD` is not empty (e.g., `make SMSppMOD=1`), with clang++ 16 or
  later [see `lib/makefile-mod` of SMS++]

- `MCFClassSolver_tolerance_test` checks that each `MCFSolver` of
  `test/MCFBSCfg-tol.txt` says infeasible on the infeasible instances with
  fractional costs `test/data/infeas-frac-*.dmx`, with a limit on the
  iterations so that one which pivots for ever fails instead of hanging,
  and so does `MCFSimplex` once `test/MCFBSCfg-tol-dual.txt` turns it to
  the dual simplex

- the C++20 module `smspp.mcfclasssolver` (`src/MCFClassSolver.cppm`), which
  exports every name that the headers declare at namespace scope and
  re-exports `smspp.mcfblock`, so that a source file can write `import
  smspp.mcfclasssolver;` in place of the `#include` of the headers; it is
  built with the CMake option `SMSpp_BUILD_MODULE`, as the target
  `SMS++::MCFClassSolver_module`

### Changed

- the tester passes the costs and the capacities to `MCFBlock` as spans

- the README leaves the channels that distribute SMS++ to the
  installation guide of the wiki (Installing-SMS++), keeping the names
  of the packages of the module

- the pipeline builds the module also with its makefiles, after CMake, and
  runs on a change of the makefiles too [see `ci/makefile` of the umbrella]

- `SMSpp_BUILD_MODULE` no longer stops the configuration when the C++20
  module cannot be built, i.e., with a CMake older than 3.28, a generator
  other than Ninja or Visual Studio, a compiler other than Clang 16 (with
  `clang-scan-deps`) or MSVC 19.34, or a module it imports that is not
  there: the option is turned off with a warning that says why, and the
  build goes on with the headers [see `cmake/CheckModule.cmake` of SMS++]

- the test `MCFClassSolver_run_dmx2nc4` sets up the fixture
  `dmx2nc4_generated` of the MCFBlock suite and shares its lock `mcf_data`

### Fixed

- on Windows, the executables that copy their DLLs next to themselves
  are linked one at a time (a job pool of Ninja), since two copies of the
  same DLL into one directory collided (e.g., with the clang++ of MSYS2)

- `MCFClass` at the commit whose `cmake/FindCPLEX.cmake` searches CPLEX
  again when one of its cached paths no longer exists (e.g., in a build
  directory configured once outside and once inside a container), rather
  than stopping the configuration on reading the version from a header
  that is not there

- with the compilers of MinGW (MSYS2) the target asks whoever links it
  for the symbol that forces the module in, as with MSVC and on macOS:
  the linker imports a DLL only for the symbols asked for, so that a
  program that used none had the module left out and its classes
  missing from the factory

- `test/makefile` compiles `test.cpp` with MCFSimplex when MCFCplex is
  not there, as CMake does (`WHICH_MCF=2`), and so builds without CPLEX

- MCFClass compiles MCFCplex with its makefiles only if CPLEX is there, so
  that the makefiles build without CPLEX

- the makefile defines `HAVE_CPLEX` only if MCFClass compiles `MCFCplex`,
  which it does only if CPLEX is there

- the makefiles of the tests and of the tools build also with g++: they
  take the option that stops at the first error and the one of the
  debugging information, which clang++ and g++ spell differently
  (`-ferror-limit=1` and `-glldb` against `-fmax-errors=1` and `-ggdb`),
  from `SMSppSWERR` and `SMSppSWDBG` of `lib/makefile-OS` of SMS++

- `MCFSimplex` of the MCFClass submodule solves with a tolerance of the
  reduced costs not below the rounding of its potentials, which are of the
  order of the cost of its artificial arcs: with a smaller `kEpsCst` it
  pivoted for ever on an infeasible instance with fractional costs, e.g.,
  the MCF R3Block of a CapacitatedFacilityLocationBlock after closing
  facilities

- `MCFSimplex` of the MCFClass submodule keeps its candidate lists when it
  is switched between primal and dual simplex (`kAlgPrimal`) on an instance
  already loaded: they were deleted with the structures of the old algorithm
  and the first pivot dereferenced a null pointer

## [0.3.0] - 2026-10-09

### Added

- `SPTree` of the MCFClass submodule has the parameter `kNegCycl`, which
  `MCFSolver< SPTree >` gives as its own: with the default `kNoNegCst` the
  costs are taken as nonnegative, with `kNoNegCycl` as giving no cycle of
  negative cost, and in both cases the bound of the check of a negative
  cycle is not computed; `kMayNegCycl` computes it again after each change
  of the costs, and it is the value to give when a negative cycle has to be
  found and reported as unbounded

- `dblRelAcc` and `dblFAccSol` of `MCFSolver` are relative tolerances: if
  positive, `compute()` sets `kEpsCst` to `dblRelAcc` times the largest
  absolute value of a cost, and `kEpsFlw` to `dblFAccSol` times the largest
  among the finite capacities and the absolute deficits, computing them
  again only after a change of the data; the default 0 leaves the absolute
  tolerances of MCFClass

- the tests of this directory carry the label of the module, so that the
  pipeline, which selects with `ctest -L <module>`, runs them: they were built
  and never run

- `MCFSolver::get_var_direction()`, which threw "not implemented yet": it
  writes one unit of flow along the cycle of negative cost and infinite
  capacity that the :MCFClass gives as the certificate of unboundedness [see
  `MCFClass::MCFGetUnbCycl()`] and tells the MCFBlock that its flow Variable
  hold a direction; `get_Solution()` on an unbounded instance gives a
  `MCFSolution` that says it holds a direction rather than the flow of a
  solution that there is not. A :MCFClass that gives no certificate, which
  the base class allows, makes the former throw and the latter give nothing

- the certificate itself in two of the solvers of the MCFClass submodule:
  `MCFSimplex` keeps the cycle of the pivot whose step is infinite, while
  `SPTree` reads it off its predecessor function

### Changed

- `SPTree` of the MCFClass submodule computes the bound of its check of a
  negative cycle (the sum of the n - 1 most negative costs) again only after
  a change of the costs or of the arcs, rather than at each solve

- `batch-l` runs one seed of its three when `$CI` is set: the three are the
  same sweep with another random stream, while the whole of it takes 41
  minutes on a machine of ours, which is more than a shared runner has to
  give a single test

- whoever links the module keeps it: the classes of a module register
  themselves in the factory from a static initialiser, and a linker that
  drops what looks unused takes the registration away with it, so the target
  now tells whoever links it to keep the symbol that forces the module in,
  and on ELF, where naming the symbol is not enough, the library as a whole

- the makefile of the test asks for `-O3 -DNDEBUG` and nothing else, the
  macro of the patch for `boost::any` on macOS having no reason to be there
  since there is no `boost::any` left in the core

### Fixed

- `MCFClassSolver_run_dmx2nc4` and the test `run_dmx2nc4` of the MCFBlock
  suite of tests share a `RESOURCE_LOCK`: they build the same target, and
  under `ctest -j` they ran at the same time and wrote the same instances,
  leaving one of them empty, so that `batch-l` failed on it

- the tables that map the parameters of `MCFSolver< SPTree >` to those of
  `SPTree` lacked `intMaxThread`, `intEverykIt` and `dblEveryTTm`, so that
  the parameters after them went to the wrong `SPTree` parameter (e.g.,
  `dblAbsAcc` to none and `kReopt` read past the end of the table)

- `MCFSolver<MCFSimplex>` re-optimizing balanced the flow of the whole tree
  at each change of a single capacity or deficit and at each closed arc,
  rather than once before the next solve: after closing 1% of the arcs of
  an instance with 2^12 nodes, re-optimizing took about 8 times the
  instructions of a solve from scratch, and it now takes about 0.6 times

- `MCFSolver<MCFSimplex>` with the Dual Simplex re-optimizing after a change
  of the costs put the arcs out of the tree at the bound that their reduced
  cost under the potentials of before the change says, the potentials not
  being recomputed; and switching from the Primal to the Dual Simplex (or
  back) with an instance loaded deleted the modified balances that both use

- `MCFSimplex::ChgDfcts()` (MCFClass) bounded the range of the nodes by the
  number of arcs, and hence with the default range it wrote past the vector
  of the nodes (a caller of `MCFSolver` is not affected, since it always
  passes the range)

- `MCFSolver<*>::int_par_str2idx()` looked a name that is not a parameter of
  the :MCFClass up among the double parameters of the `CDASolver`, so that
  an int parameter such as `intMaxIter` given by name in a `ComputeConfig`
  was not found

- `MCFSolver<MCFCplex>` ignored `kReopt`, the network simplex of CPLEX
  starting from the basis of the last solve in any case: with `kReopt` off
  it now starts from the initial basis

- `MCFSolver<SPTree>` with a label-setting queue (Dijkstra or the heap, the
  default) stopped at the destinations also when there are negative costs,
  whose labels are not final then, giving wrong ones and missing negative
  cycles; with negative costs it now goes on until the queue is empty, as a
  label-correcting algorithm does, and stops as before otherwise

- `MCFSolver<SPTree>` found a directed cycle of negative cost only if the
  queue of SPTree is a FIFO one: a node scanned more than n times is the
  hint of a cycle, but with any other queue the predecessors need not close
  one then; a label below the sum of the n - 1 most negative arc costs, the
  cost of the most negative simple path, now proves one whatever the queue,
  the count of the scans staying as the early hint

- `MCFSolver<MCFSimplex>` with `kReopt` could give a flow outside the
  bounds after a change of the capacities or of the deficits: the primal
  simplex of MCFClass, balancing the tree before re-optimizing, followed the
  thread while moving subtrees under its dummy root, and skipped the nodes
  the move took away; MCFClass now collects the sons of a node first, and on
  5 instances times 5 seeds of 40 rounds of changes the runs that failed go
  from up to 11 in 25 to none

- on macOS a program linking the module lost the classes the module
  registers in the factories when the linker dropped the library, as it
  does under `-dead_strip_dylibs`, which conda sets: the target now asks the
  linker for the symbol that forces the module in (`-u`), which ld64,
  unlike the ELF linker, counts as a use of the library

- `SPTree` of the MCFClass submodule cycled for ever on a directed cycle of
  negative cost, which is what makes the instance unbounded: it stops on it
  and gives it as the certificate

- `RelaxIV` of the MCFClass submodule raised its finite stand-in for an
  infinite capacity only at `LoadNet()`, so a later `ChgDfcts()` asking for
  more flow than that could make it declare a feasible instance unfeasible,
  and `ChgDfcts()` on a range of nodes wrote the node before the range

- `SPTree::MCFArcs()` of the same submodule gave the arcs of the graph
  mismatched with their names, reading the dictionary of the Forward Star
  the wrong way round

## [0.2.0] - 2026-09-12

### Added

- `MCFSolver::get_Solution()`, which builds the MCFSolution out of the data
  structures of the MCFClass solver, without writing anything into the
  MCFBlock and therefore without requiring any Variable to exist

### Changed

- the version of the module is the git tag of its repository, or the
  VERSION.txt of a release tarball, and the shared library carries it: its
  SONAME is major.minor while the major is 0, and it is installed with an
  RPATH relative to itself, so that an installed tree keeps working wherever
  it is moved

[Unreleased]: https://gitlab.com/smspp/mcfclasssolver/-/compare/0.5.0...develop
[0.5.0]: https://gitlab.com/smspp/mcfclasssolver/-/compare/0.4.0...0.5.0
[0.4.0]: https://gitlab.com/smspp/mcfclasssolver/-/compare/0.3.0...0.4.0
[0.3.0]: https://gitlab.com/smspp/mcfclasssolver/-/compare/0.2.0...0.3.0
[0.2.0]: https://gitlab.com/smspp/mcfclasssolver/-/compare/0.1.0...0.2.0
