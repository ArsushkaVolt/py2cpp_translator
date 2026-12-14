CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
FLEX = flex
BISON = bison

TARGET = py2cpp

all: $(TARGET)

parser.tab.cpp parser.tab.hpp: parser.y
	$(BISON) -d -v -o parser.tab.cpp parser.y

lex.yy.cpp: scanner.l parser.tab.hpp
	$(FLEX) -o lex.yy.cpp scanner.l

$(TARGET): parser.tab.cpp lex.yy.cpp main.cpp ast.cpp sema.cpp diag.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) parser.tab.cpp lex.yy.cpp main.cpp ast.cpp sema.cpp diag.cpp

clean:
	rm -f $(TARGET) $(TARGET).exe parser.tab.cpp parser.tab.hpp parser.output lex.yy.cpp output.cpp
