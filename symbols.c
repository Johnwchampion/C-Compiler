/************************************************************************
University of Leeds
School of Computing
COMP2932- Compiler Design and Construction
The Symbol Tables Module

I confirm that the following code has been developed and written by me and it is entirely the result of my own work.
I also confirm that I have not copied any parts of this program from another person or any other source or facilitated someone to copy this program from me.
I confirm that I will not publish the program online or share it with anyone without permission of the module leader.

Student Name: John Champion
Student ID: 201745827
Email: sc23jc3@leeds.ac.uk
Date Work Commenced: 14/04/2025
*************************************************************************/

#include "symbols.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

SymbolTable classSymbolTable;
SymbolTable subSymbolTable;

//Initialise the symbol table
void initSymbolTable(SymbolTable *table, int capacity) {
    table->symbols = (Symbol *)malloc(capacity * sizeof(Symbol)); //Allocate memory for the symbols
    table->size = 0; //Set size to 0
    table->capacity = capacity; //Set capacity
}

int addSymbol(SymbolTable *table, const char *name, const char *type, const char *kind, const char *scope) {
    if (table->size >= table->capacity) { //Check if the table is full
        return 0; //Return 0 if full
    }
    strcpy(table->symbols[table->size].name, name); //Copy the name to the symbol
    strcpy(table->symbols[table->size].type, type); //Copy the type to the symbol
    strcpy(table->symbols[table->size].kind, kind); //Copy the kind to the symbol
    strcpy(table->symbols[table->size].scope, scope); //Copy the scope to the symbol
    // strcpy(table->symbols[table->size].Index, Index); //Copy the index to the symbol
    table->size++; //Increment size
    return 1; //Return 1 on success
}

//Count the number of variables in the symbol table
int Varcount(SymbolTable *table) {
    return table->size; //Return the size of the table
}

//Get the kind of a symbol
const char* Kindof(SymbolTable *table, const char *name) {
    for (int i = 0; i < table->size; i++) { //Loop through the symbols
        if (strcmp(table->symbols[i].name, name) == 0) { //If the name matches
            return table->symbols[i].kind; //Return the kind of the symbol
        }
    }
    return NULL; //If not found, return NULL
}

//Get the type of a symbol
const char* Typeof(SymbolTable *table, const char *name) {
    for (int i = 0; i < table->size; i++) { //Loop through the symbols
        if (strcmp(table->symbols[i].name, name) == 0) { //If the name matches
            return table->symbols[i].type; //Return the type of the symbol
        }
    }
    return NULL; //If not found, return NULL
}

//Get the index of a symbol
int indexof(SymbolTable *table, const char *name) {
    for (int i = 0; i < table->size; i++) { //Loop through the symbols
        if (strcmp(table->symbols[i].name, name) == 0) { //If the name matches
            return atoi(table->symbols[i].Index); //Return the index of the symbol
        }
    }
    return -1; //If not found, return -1
}

//Get the scope of a symbol
const char* Scopeof(SymbolTable *table, const char *name) {
    for (int i = 0; i < table->size; i++) { //Loop through the symbols
        if (strcmp(table->symbols[i].name, name) == 0) { //If the name matches
            return table->symbols[i].scope; //Return the scope of the symbol
        }
    }
    return NULL; //If not found, return NULL
}


int exists(SymbolTable *table, const char *name, const char *scope) {
    for (int i = 0; i < table->size; i++) { //Loop through the symbols
        if (strcmp(table->symbols[i].name, name) == 0 && strcmp(table->symbols[i].scope, scope) == 0) { //If the name and scope match
            return 1; //Return 1 if the symbol exists
        }
    }
    return 0; //Return 0 if the symbol does not exist
}


// Free the symbol table memory
void freeSymbolTable(SymbolTable *table) {
    free(table->symbols); //Free the symbols
    table->size = 0; //Set size to 0
    table->capacity = 0; //Set capacity to 0
}

void freeExceptClass(SymbolTable *table) {
    int newSize = 0; // New size for the filtered table

    for (int i = 0; i < table->size; i++) {
        // Retain symbols with kind "class", "function", or "method"
        if ((strcmp(table->symbols[i].kind, "class") == 0) ||
            (strcmp(table->symbols[i].kind, "function") == 0) ||
            (strcmp(table->symbols[i].kind, "method") == 0)) {
            // Retain this symbol by moving it to the new position
            table->symbols[newSize++] = table->symbols[i];
        }
    }

    // Update the size of the table to reflect the filtered entries
    table->size = newSize;
}




void printSymbolTable(SymbolTable *table) {
    for (int i = 0; i < table->size; i++) { // Loop through the symbols
        printf("Name: %s, Type: %s, Kind: %s, Scope: %s, Index: %s\n",
        table->symbols[i].name,
        table->symbols[i].type,
        table->symbols[i].kind,
        table->symbols[i].scope,
        table->symbols[i].Index); // Print the symbol
    }
}


//Now for built-in JACK libraries
void initBuiltinClasses(SymbolTable *table) {
    // Add built-in classes and methods to the symbol table
    addSymbol(&classSymbolTable, "Math", "class", "class", "global");
    addSymbol(&classSymbolTable, "String", "class", "class", "global");
    addSymbol(&classSymbolTable, "Array", "class", "class", "global");
    addSymbol(&classSymbolTable, "Output",  "class", "class", "global");
    addSymbol(&classSymbolTable, "Screen",  "class", "class", "global");
    addSymbol(&classSymbolTable, "Keyboard","class", "class", "global");
    addSymbol(&classSymbolTable, "Memory",  "class", "class", "global");
    addSymbol(&classSymbolTable, "Sys",     "class", "class", "global");
    // Add other built-in symbols as needed
}

void initBuiltinMethods(SymbolTable *table){
    //Add built-in Math methods to the symbol table
    addSymbol(&classSymbolTable, "multiply", "int",         "method",      "Math");
    addSymbol(&classSymbolTable, "divide",   "int",         "method",      "Math");
    addSymbol(&classSymbolTable, "abs",      "int",         "method",      "Math");
    addSymbol(&classSymbolTable, "min",      "int",         "method",      "Math");
    addSymbol(&classSymbolTable, "max",      "int",         "method",      "Math");
    addSymbol(&classSymbolTable, "sqrt",     "int",         "method",      "Math");

    //Add built-in String methods to the symbol table
    addSymbol(&classSymbolTable, "new",        "String",   "constructor", "String");
    addSymbol(&classSymbolTable, "dispose",    "void",     "method",      "String");
    addSymbol(&classSymbolTable, "length",     "int",      "method",      "String");
    addSymbol(&classSymbolTable, "charAt",     "char",     "method",      "String");
    addSymbol(&classSymbolTable, "setCharAt",  "void",     "method",      "String");
    addSymbol(&classSymbolTable, "appendChar",   "void",   "method",      "String");
    addSymbol(&classSymbolTable, "eraseLastChar","void",   "method",      "String");
    addSymbol(&classSymbolTable , "intValue",    "int",    "method",      "String");
    addSymbol(&classSymbolTable, "setInt", "void",    "method",      "String");
    addSymbol(&classSymbolTable, "newLine",      "char",   "function",    "String");
    addSymbol(&classSymbolTable, "backSpace",    "char",   "function",    "String");
    addSymbol(&classSymbolTable, "doubleQuote", "char",    "function",    "String");

    //Add built-in Array methods to the symbol table
    addSymbol(&classSymbolTable, "new",        "Array",     "constructor", "Array");
    addSymbol(&classSymbolTable, "dispose",    "void",      "method",      "Array");
    
    //Add built-in Output methods to the symbol table
    addSymbol(&classSymbolTable, "moveCursor", "void", "function", "Output");
    addSymbol(&classSymbolTable, "printString", "void", "function", "Output");
    addSymbol(&classSymbolTable, "printInt",   "void", "function", "Output");
    addSymbol(&classSymbolTable, "printChar",  "void", "function", "Output");
    addSymbol(&classSymbolTable, "println",    "void", "function", "Output");
    addSymbol(&classSymbolTable, "backspace", "void", "function", "Output");

    //Add built-in Screen methods to the symbol table
    addSymbol(&classSymbolTable, "clearScreen", "void", "function", "Screen");
    addSymbol(&classSymbolTable, "setColor",    "void", "function", "Screen");
    addSymbol(&classSymbolTable, "drawPixel", "void", "function", "Screen");
    addSymbol(&classSymbolTable, "drawLine",  "void", "function", "Screen");
    addSymbol(&classSymbolTable, "drawRectangle",  "void", "function", "Screen");
    addSymbol(&classSymbolTable, "drawCircle",  "void", "function", "Screen");

    //Add built-in Keyboard methods to the symbol table
    addSymbol(&classSymbolTable, "readChar",   "char", "function", "Keyboard");
    addSymbol(&classSymbolTable, "readLine",   "String", "function", "Keyboard");
    addSymbol(&classSymbolTable, "readInt",    "int", "function", "Keyboard");
    addSymbol(&classSymbolTable, "keyPressed", "char", "function", "Keyboard");

    //Add built-in Memory methods to the symbol table
    addSymbol(&classSymbolTable, "alloc",      "int", "function", "Memory");
    addSymbol(&classSymbolTable, "deAlloc",    "void", "function", "Memory");
    addSymbol(&classSymbolTable, "peek",        "int", "function", "Memory");
    addSymbol(&classSymbolTable, "poke",        "void", "function", "Memory");

    //Add built-in Sys methods to the symbol table
    addSymbol(&classSymbolTable, "halt",       "void", "function", "Sys");
    addSymbol(&classSymbolTable, "wait",       "void", "function", "Sys");
    addSymbol(&classSymbolTable, "error",   "void", "function", "Sys");


}

