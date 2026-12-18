##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for MCFClassSolver)                                    #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name, and the testers of the tolerances and of the defaults
NAME = MCFClassSolver_test
TOLN = MCFClassSolver_tolerance_test
DFLN = MCFClassSolver_defaults_test

# basic directory
DIR = .

# common flags
COMMON_SW = -std=c++20 $(SMSppSWERR)

# debug switches
SW_DEBUG = -g $(SMSppSWDBG) -fno-inline $(COMMON_SW)
# debug switches with address sanitizer and extra pedantic warning
SW_DEBUG_ASAN = -g3 $(SMSppSWDBG) -fno-inline $(COMMON_SW) \
                -fsanitize=undefined -fsanitize=address \
                -fno-omit-frame-pointer -Wpedantic -Wextra \
                -Wno-unused-parameter
# production switches
SW_RELEASE = -O3 $(COMMON_SW) -DNDEBUG

# compiler
CC = clang++

# default target- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

default: release

# debug target- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

debug: SW = $(SW_DEBUG)
debug: $(DIR)/$(NAME) $(DIR)/$(TOLN) $(DIR)/$(DFLN)

# debug_asan target - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

debug_asan: SW = $(SW_DEBUG_ASAN)
debug_asan: $(DIR)/$(NAME) $(DIR)/$(TOLN) $(DIR)/$(DFLN)

# release target- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

release: SW = $(SW_RELEASE)
release: $(DIR)/$(NAME) $(DIR)/$(TOLN) $(DIR)/$(DFLN)

# clean target- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

clean::
	rm -f $(DIR)/*.o $(DIR)/*~ $(DIR)/$(NAME) $(DIR)/$(TOLN) $(DIR)/$(DFLN)

# define & include the necessary modules- - - - - - - - - - - - - - - - - - -
# if a module is not used in the current configuration, just comment out the
# corresponding include line
# each module outputs some macros to be used here:
# *OBJ is the final object(s) / library
# *LIB is the external libraries + -L< libdirs >
# *H   is the list of all include files
# *INC is the -I< include directories >

# MCFClassSolver
MCFCSSDR = ..
include $(MCFCSSDR)/makefile-c

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(MCFCSOBJ)

# libraries
MLIB =  $(MCFCSLIB)

# test.cpp makes MCFSolver< MCFCplex > by itself, hence it links its plugin,
# where there is one [see makefile of MCFClassSolver]
MCFCSTPLG = $(if $(MCFCxOBJ),$(MCFCSPLG_MCFCplexSolver))

$(DIR)/$(NAME): $(MOBJ) $(MCFCSTPLG) $(DIR)/test.o
	$(CC) -o $(DIR)/$(NAME) $(DIR)/test.o $(MCFCSTPLG) $(MOBJ) $(MLIB) $(SW)

$(DIR)/$(TOLN): $(MOBJ) $(DIR)/test_tolerance.o
	$(CC) -o $(DIR)/$(TOLN) $(DIR)/test_tolerance.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/$(DFLN): $(MOBJ) $(DIR)/test_defaults.o
	$(CC) -o $(DIR)/$(DFLN) $(DIR)/test_defaults.o $(MOBJ) $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(MCFCSINC)

# includes
MH =    $(MCFCSH)

# compile command

# the MCF solver of test.cpp is MCFCplex, or MCFSimplex if MCFCplex is not
# there, as with CMake
$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $*.cpp -o $@ $(MINC) $(if $(MCFCxOBJ),,-DWHICH_MCF=2) $(SW)

$(DIR)/test_tolerance.o: $(DIR)/test_tolerance.cpp $(MH)
	$(CC) -c $*.cpp -o $@ $(MINC) $(SW)

$(DIR)/test_defaults.o: $(DIR)/test_defaults.cpp $(MH)
	$(CC) -c $*.cpp -o $@ $(MINC) $(SW)

# distclean target- - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

distclean: clean

# phony targets - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

.PHONY: debug debug_asan release clean distclean

############################ End of makefile #################################
