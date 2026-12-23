CXX := g++
LLVM_CONFIG ?= llvm-config
LLVM_INCLUDE := $(shell $(LLVM_CONFIG) --includedir 2>/dev/null)
CXXFLAGS := -std=c++23 -Wall -Wextra -pedantic -MMD -MP
ifneq ($(LLVM_INCLUDE),)
CXXFLAGS += -idirafter $(LLVM_INCLUDE)

LLVM_LIBS := $(shell $(LLVM_CONFIG) --ldflags --libs core --system-libs 2>/dev/null)
endif
TARGET := CMinus
SOURCES := CMinus.cc CodeGenVisitor.cc Parser.cc PrintVisitor.cc Scanner.cc Token.cc SymbolTableVisitor.cc
OBJECTS := $(SOURCES:.cc=.o)
DEPENDS := $(SOURCES:.cc=.d)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) $(LLVM_LIBS) -o $@

%.o: %.cc
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJECTS) $(DEPENDS) *.ll *.ast Default $(basename $(wildcard *.cm))

-include $(DEPENDS)