# Object-level build of the ReGameDLL game library for the fuzz harnesses and the unit tests.
# Driven by mayhem/build.sh (which generates $(B)/srcs.txt and $(B)/gen/version/appversion.h).
#
# The game DLL is normally a 32-bit cmake target; the sources also compile as 64-bit with clang, which
# is what the sanitized fuzz build and the unit-test build use here.

SRC   ?= /mayhem
B     := $(SRC)/build/mayhem
R     := $(SRC)/regamedll
CC    ?= clang
CXX   ?= clang++
# SanCov on the library and the harness; without it the fuzzer sees 0 edges in the fuzzed code.
FUZZ_COV := -fsanitize=fuzzer-no-link

LSAN_OFF_SRC ?= $(SRC)/mayhem/lsan_off.cc

GAME_SRCS := $(shell cat $(B)/srcs.txt)
CPPUNIT_SRCS := $(wildcard $(SRC)/dep/cppunitlite/src/*.cpp)
TEST_SRCS := unittests/animation_tests.cpp unittests/shared_util_tests.cpp unittests/TestRunner.cpp

INC := -I$(B)/gen -I$(R) -I$(R)/engine -I$(R)/common -I$(R)/dlls -I$(R)/game_shared -I$(R)/pm_shared \
       -I$(R)/regamedll -I$(R)/unittests -I$(SRC)/dep/cppunitlite/include -I$(R)/public -I$(R)/public/regamedll \
       -I$(SRC)/mayhem
DEFS := -DREGAMEDLL_FIXES -DREGAMEDLL_API -DREGAMEDLL_ADD -DUNICODE_FIXES -DBUILD_LATEST -DCLIENT_WEAPONS \
        -DUSE_QSTRING -D_LINUX -DLINUX -DNDEBUG -D_GLIBCXX_USE_CXX11_ABI=0 -D_stricmp=strcasecmp \
        -D_strnicmp=strncasecmp -D_strdup=strdup -D_unlink=unlink -D_snprintf=snprintf \
        -D_vsnprintf=vsnprintf -D_write=write -D_close=close -D_access=access -D_vsnwprintf=vswprintf
LANGF := -std=gnu++14 -fno-exceptions -fno-builtin -fpermissive -fno-sized-deallocation -w -U_FORTIFY_SOURCE

obj = $(1)/$(subst /,_,$(2)).o

SAN_OBJS   := $(foreach s,$(GAME_SRCS),$(call obj,$(B)/san,$(s)))
PLAIN_OBJS := $(foreach s,$(GAME_SRCS),$(call obj,$(B)/plain,$(s)))
TEST_OBJS  := $(foreach s,$(TEST_SRCS),$(call obj,$(B)/plain,$(s))) $(B)/plain/mayhem_parser_tests.o \
              $(foreach s,$(CPPUNIT_SRCS),$(B)/plain/cppunit_$(notdir $(s)).o)

HARNESSES := $(basename $(notdir $(wildcard $(SRC)/mayhem/harnesses/*.cpp)))

all: $(addprefix /mayhem/,$(HARNESSES)) $(addsuffix -standalone,$(addprefix /mayhem/,$(HARNESSES))) \
     $(B)/unittests

# Game objects: sanitized for the fuzzers (DWARF 3), plain for the unit tests. Headers are tracked (-MMD)
# so a patch to a header rebuilds what includes it.
define SAN_RULE
$(call obj,$(B)/san,$(1)): $(R)/$(1)
	@mkdir -p $$(@D)
	cd $(R) && $(CXX) $(SANITIZER_FLAGS) $(DEBUG_FLAGS) $(FUZZ_COV) -O1 -fPIC -MMD $(LANGF) $(INC) $(DEFS) -c $(1) -o $$@
$(call obj,$(B)/plain,$(1)): $(R)/$(1)
	@mkdir -p $$(@D)
	cd $(R) && $(CXX) -O2 -fPIC -MMD $(COVERAGE_FLAGS) $(LANGF) $(INC) $(DEFS) -c $(1) -o $$@
endef
$(foreach s,$(GAME_SRCS) $(TEST_SRCS),$(eval $(call SAN_RULE,$(s))))

# cppunitlite uses exceptions, so it is built without -fno-exceptions.
$(B)/plain/cppunit_%.o: $(SRC)/dep/cppunitlite/src/%
	@mkdir -p $(@D)
	$(CXX) -O2 -fPIC -MMD $(COVERAGE_FLAGS) -std=gnu++14 -w $(INC) $(DEFS) -c $< -o $@

$(B)/plain/mayhem_parser_tests.o: $(SRC)/mayhem/parser_tests.cpp $(SRC)/mayhem/engine_mock.h
	@mkdir -p $(@D)
	cd $(R) && $(CXX) -O2 -fPIC -MMD $(COVERAGE_FLAGS) $(LANGF) $(INC) $(DEFS) -c $< -o $@

$(B)/unittests: $(PLAIN_OBJS) $(TEST_OBJS)
	$(CXX) $(COVERAGE_FLAGS) -no-pie $^ -ldl -o $@

$(B)/harness/%.o: $(SRC)/mayhem/harnesses/%.cpp $(SRC)/mayhem/engine_mock.h
	@mkdir -p $(@D)
	cd $(R) && $(CXX) $(SANITIZER_FLAGS) $(DEBUG_FLAGS) $(FUZZ_COV) -O1 -fPIC -MMD $(LANGF) $(INC) $(DEFS) -c $< -o $@

$(B)/lsan_off.o: $(LSAN_OFF_SRC)
	$(CXX) $(SANITIZER_FLAGS) $(DEBUG_FLAGS) -c $< -o $@

$(B)/standalone_main.o: $(STANDALONE_FUZZ_MAIN)
	$(CC) $(SANITIZER_FLAGS) $(DEBUG_FLAGS) -c $< -o $@

# Without a sanitizer runtime nothing defines the SanCov callbacks the instrumented objects call.
ifeq ($(strip $(SANITIZER_FLAGS)),)
SANCOV_STUBS := $(B)/sancov_stubs.o
endif

$(B)/sancov_stubs.o: $(SRC)/mayhem/sancov_stubs.c
	$(CC) $(DEBUG_FLAGS) -c $< -o $@

/mayhem/%-standalone: $(B)/harness/%.o $(SAN_OBJS) $(B)/lsan_off.o $(B)/standalone_main.o $(SANCOV_STUBS)
	$(CXX) $(SANITIZER_FLAGS) $(DEBUG_FLAGS) $^ -ldl -lm -o $@

/mayhem/%: $(B)/harness/%.o $(SAN_OBJS) $(B)/lsan_off.o
	$(CXX) $(SANITIZER_FLAGS) $(DEBUG_FLAGS) $(LIB_FUZZING_ENGINE) $^ -ldl -lm -o $@

.SECONDARY:
-include $(wildcard $(B)/san/*.d $(B)/plain/*.d $(B)/harness/*.d)
