#ifndef SYMBOLS_H
#define SYMBOLS_H

#include "lexer.h"
#include "parser.h"

// define your own types and function prototypes for the symbol table(s) module below

typedef struct {
    char name[1000];
    char type[1000];
    char kind[1000];
    char scope[1000]; // Scope of the symbol (e.g., "class", "method", "var")
    char Index[10000]; // Index of the symbol in the symbol table
} Symbol;

typedef struct {
    Symbol *symbols;
    int size;
    int capacity;
} SymbolTable;


extern SymbolTable classSymbolTable; // Global symbol table for the compiler
extern SymbolTable subSymbolTable; // Global symbol table for the subroutine




// Function prototypes
void initSymbolTable(SymbolTable *table, int capacity); // Initialize the symbol table
void defSymbol(SymbolTable *table, Symbol symbol); // Define a symbol
int Varcount(SymbolTable *table); // Count the number of variables in the symbol table
const char* Kindof(SymbolTable *table, const char *name); // Get the kind of a symbol
const char* Typeof(SymbolTable *table, const char *name); // Get the type of a symbol
const char* Scopeof(SymbolTable *table, const char *name); // Get the scope of a symbol
int indexof(SymbolTable *table, const char *name); // Get the index of a symbol
int exists(SymbolTable *table, const char *name, const char *scope); // Check if a symbol exists in the table
void freeSymbolTable(SymbolTable *table); // Free the symbol table memory
void printSymbolTable(SymbolTable *table); // Print the symbol table for debugging
int addSymbol(SymbolTable *table, const char *name, const char *type, const char *kind, const char *scope); // Add a symbol to the symbol table
void freeExceptClass(SymbolTable *table); // Clear the symbol table except for class-level symbols
void initBuiltinClasses(SymbolTable *table); // Initialize built-in symbols (e.g., class names, methods, etc.)
void initBuiltinMethods(SymbolTable *table); // Initialize built-in methods (e.g., Math, String, etc.)
#endif // SYMBOLS_H