/************************************************************************
University of Leeds
School of Computing
COMP2932- Compiler Design and Construction
The Compiler Module

I confirm that the following code has been developed and written by me and it is entirely the result of my own work.
I also confirm that I have not copied any parts of this program from another person or any other source or facilitated someone to copy this program from me.
I confirm that I will not publish the program online or share it with anyone without permission of the module leader.

Student Name: John Champion
Student ID: 201745827
Email: sc23jc3@leeds.ac.uk
Date Work Commenced: 16/04/2025
*************************************************************************/

#include "compiler.h"
#include <stdio.h>
#include <dirent.h>
#include <string.h>

extern char currentClass[]; // Variable to store the current class name
extern char currentMethod[]; // Variable to store the current method name

int InitCompiler() {
    // Initialize the symbol table
    initSymbolTable(&classSymbolTable, 10000);
    initSymbolTable(&subSymbolTable, 10000); // Initialize the subroutine symbol table

    // Initialize built-in classes and methods
    initBuiltinClasses(&classSymbolTable);
    initBuiltinMethods(&classSymbolTable);
    
    return 1;
}


const char* getError(SyntaxErrors er) {
    switch (er) {
        case none: return "No error";
        case lexerErr: return "Lexer error";
        case classExpected: return "Class keyword expected";
        case idExpected: return "Identifier expected";
        case openBraceExpected: return "{ expected";
        case closeBraceExpected: return "} expected";
        case memberDeclarErr: return "Class member declaration must begin with static, field, constructor, function, or method";
        case classVarErr: return "Class variables must begin with field or static";
        case illegalType: return "Illegal type";
        case semicolonExpected: return "; expected";
        case subroutineDeclarErr: return "Subroutine declaration must begin with constructor, function, or method";
        case openParenExpected: return "( expected";
        case closeParenExpected: return ") expected";
        case closeBracketExpected: return "] expected";
        case equalExpected: return "= expected";
        case syntaxError: return "Syntax error";
        case undecIdentifier: return "Undeclared identifier";
        case redecIdentifier: return "Redeclaration of identifier in the same scope";
        default: return "Unknown error";
    }
}



#include <dirent.h>
#include <sys/types.h>
#include <string.h>




ParserInfo compile(char* folder_name) {
    ParserInfo p;
    p.er = none;

    // First pass: collect all class names
    DIR* dir = opendir(folder_name);
    if (!dir) {
        fprintf(stderr, "ERROR: Could not open directory: %s\n", folder_name);
        p.er = lexerErr;
        return p;
    }

    // First pass
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".jack")) {
            char full_file_path[100000];
            snprintf(full_file_path, sizeof(full_file_path), "%s/%s", folder_name, entry->d_name);
            
            // Get just the class name (filename without .jack)
            char className[256];
            strncpy(className, entry->d_name, sizeof(className));
            char* dot = strstr(className, ".jack");
            if (dot) *dot = '\0';
            
            // Add class to symbol table
            addSymbol(&classSymbolTable, className, "class", "class", "global");
            
            //Now, open and partially parse the file for subroutine
            if (!InitLexer(full_file_path)) {
                fprintf(stderr, "ERROR: Could not initialize lexer for file: %s\n", full_file_path);
                p.er = lexerErr;
                closedir(dir);
                return p;
            }
            Token fp; //Token for firt pass parsing

            fp = GetNextToken(); // Get the first token
            if(fp.tp != RESWORD || strcmp(fp.lx, "class") != 0){
                fprintf(stderr, "ERROR: Expected class keyword in file: %s\n, Skipping symbols\n", full_file_path);
                StopLexer(); // Close the lexer
                continue; // Skip to the next file
            }

            
            // Expect class name (should match filename)
            fp = GetNextToken();
            if (fp.tp != ID || strcmp(fp.lx, className) != 0) {
                fprintf(stderr, "ERROR: First Pass - Mismatched class name in %s :expected '%s', got '%s'. Skipping symbols.\n", full_file_path, className, fp.lx);
                StopLexer();
                continue;
            }
            fp = GetNextToken(); // Consume the class name token
            if (fp.tp != SYMBOL || strcmp(fp.lx, "{") != 0) {
                fprintf(stderr, "ERROR: First Pass - Expected '{' after class name in %s. Skipping symbols.\n", full_file_path);
                StopLexer();
                continue;
            }
            fp = GetNextToken(); // Consume '{' token
            while(!(fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0) && fp.tp != EOFile){
                char sub_kind[256] = ""; 
                char sub_type[256] = "";
                char sub_name[256] = "";


                // Check for subroutine declarations
                if(fp.tp == RESWORD && (strcmp(fp.lx, "constructor") == 0 || strcmp(fp.lx, "function") == 0 || strcmp(fp.lx, "method") == 0)){
                    strcpy(sub_kind, fp.lx);
                    fp = GetNextToken(); // Consume 'constructor', 'function', or 'method'

                    // Get return type
                    if ((fp.tp == RESWORD && (strcmp(fp.lx, "void") == 0 || strcmp(fp.lx, "int") == 0 || strcmp(fp.lx, "char") == 0 || strcmp(fp.lx, "boolean") == 0)) || fp.tp == ID) {
                        strcpy(sub_type, fp.lx);
                        fp = GetNextToken(); // Consume type
                    }else {
                            fprintf(stderr, "ERROR: First Pass - Expected subroutine return type in %s for %s. Skipping.\n", full_file_path, sub_kind);
                            // Skip until a potential start of a new declaration or end of class
                            while(fp.tp != EOFile && fp.tp != RESWORD && !(fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0)) fp = GetNextToken();
                            continue;
                    }
                    // Get subroutine name
                    if(fp.tp == ID){
                        strcpy(sub_name, fp.lx);
                        fp = GetNextToken(); // Consume subroutine name
                    } else {
                        fprintf(stderr, "ERROR: First Pass - Expected subroutine name in %s for %s %s. Skipping.\n", full_file_path, sub_kind, sub_type);
                        while(fp.tp != EOFile && fp.tp != RESWORD && !(fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0)) fp = GetNextToken();
                        continue;
                    }
                        
                    // Add symbol if we have all parts
                    if (strlen(sub_kind) > 0 && strlen(sub_type) > 0 && strlen(sub_name) > 0) {
                        addSymbol(&classSymbolTable, sub_name, sub_type, sub_kind, className); // Use `className` for scope
                        // printf("DEBUG First Pass: Added Sub: %s %s %s (Class: %s)\n", sub_kind, sub_type, sub_name, className);
                    }

                    //Skip parameter list '(...)'
                    if (!(fp.tp == SYMBOL && strcmp(fp.lx, "(") == 0)) {
                        fprintf(stderr, "WARNING: First Pass - Expected '(' for parameters in %s for %s. Trying to find body.\n", full_file_path, sub_name);
                        // Try to find '{' or next declaration
                        while(fp.tp != EOFile && !(fp.tp == SYMBOL && strcmp(fp.lx, "{") == 0) && fp.tp != RESWORD && !(fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0)) fp = GetNextToken();
                        if (fp.tp == EOFile || (fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0) || fp.tp == RESWORD) continue; // EOF, end of class, or new declaration
                        // If not '{', something is wrong, but we must get a new token for the body skip
                    } else {
                        int paren_level = 1;
                        fp = GetNextToken(); // Consume '('
                        while(fp.tp != EOFile && paren_level > 0) {
                            if (fp.tp == SYMBOL && strcmp(fp.lx, "(") == 0) paren_level++;
                            else if (fp.tp == SYMBOL && strcmp(fp.lx, ")") == 0) paren_level--;
                            if (paren_level == 0) break; // Found matching ')'
                            fp = GetNextToken();
                        }
                        if (paren_level != 0) fprintf(stderr, "WARNING: First Pass - Mismatched parentheses in params for %s in %s.\n", sub_name, full_file_path);
                        fp = GetNextToken(); // Consume ')' or last token if mismatched
                    }

                    // Skip subroutine body '{' ... '}'
                    if (!(fp.tp == SYMBOL && strcmp(fp.lx, "{") == 0)) {
                        fprintf(stderr, "WARNING: First Pass - Expected '{' for body of %s in %s (found '%s').\n", sub_name, full_file_path, fp.lx);
                        // Try to advance to next sensible point if possible, or let outer loop advance
                        if (fp.tp != RESWORD && !(fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0) && fp.tp != EOFile) {
                           // fp = GetNextToken(); // Already advanced if ')' was consumed, or if no '('
                        }
                        // Let the main loop's GetNextToken handle advancing if we are misaligned.
                    } else {
                        int brace_level = 1;
                        fp = GetNextToken(); // Consume '{'
                        while(fp.tp != EOFile && brace_level > 0) {
                            if (fp.tp == SYMBOL && strcmp(fp.lx, "{") == 0) brace_level++;
                            else if (fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0) brace_level--;
                            if (brace_level == 0) break; // Found matching '}'
                            fp = GetNextToken();
                        }
                        if (brace_level != 0) fprintf(stderr, "ERROR: First Pass - Mismatched braces in body for %s in %s.\n", sub_name, full_file_path);
                        fp = GetNextToken(); // Consume '}' or last token if mismatched
                    }
                    
            }
                // Skip static/field declarations or other tokens not handled above
                else if (fp.tp == RESWORD && (strcmp(fp.lx, "static") == 0 || strcmp(fp.lx, "field") == 0)) {
                    // Skip to semicolon for class variable declarations
                    while(fp.tp != EOFile && !(fp.tp == SYMBOL && strcmp(fp.lx, ";") == 0)) {
                        fp = GetNextToken();
                    }
                    if (fp.tp == SYMBOL && strcmp(fp.lx, ";") == 0) {
                        fp = GetNextToken(); // Consume ';'
                    }
                }
                else { // Unrecognized token for class member start, or already advanced past body
                    if (fp.tp != EOFile && !(fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0)) {
                         fp = GetNextToken(); // Advance if not handled by subroutine/field logic
                         // This GetNextToken is now at the end of the loop, so it will always advance.
                    }
                }
                if (fp.tp == EOFile || (fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0)) {
                    break; // Exit if we hit EOF or the closing brace of the class
                }

                if (fp.tp == SYMBOL && strcmp(fp.lx, "}") == 0) {
                    // Successfully found class closing brace
                } else if (fp.tp == EOFile) {
                    fprintf(stderr, "ERROR: First Pass - Reached EOF before finding closing '}' for class %s\n", className);
                }
                
                
            }

            StopLexer(); // Close the lexer for this file
            
        }
    }
    
    closedir(dir);

    // Second pass: parse files with class names already known
    dir = opendir(folder_name);
    if (!dir) {
        fprintf(stderr, "ERROR: Could not reopen directory: %s\n", folder_name);
        p.er = lexerErr;
        return p;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".jack")) {
            char full_file_path[100000];
            snprintf(full_file_path, sizeof(full_file_path), "%s/%s", folder_name, entry->d_name);
            
            printf("DEBUG: Compiling file: %s\n", full_file_path);
            
            // Reset subroutine table but keep classes
            freeSymbolTable(&subSymbolTable);
            initSymbolTable(&subSymbolTable, 10000);

            
            if (!InitParser(full_file_path)) {
                fprintf(stderr, "ERROR: Could not initialize parser for file: %s\n", full_file_path);
                p.er = lexerErr;
                closedir(dir);
                return p;
            }
            
            p = Parse();
            if (p.er != none) {
                fprintf(stderr, "ERROR: Compilation failed with error: %s\n", getError(p.er));
                closedir(dir);
                return p;
            }
        }
    }

    closedir(dir);
    return p;
}

int StopCompiler() {
    // Free the global symbol table
    freeSymbolTable(&classSymbolTable);
    freeSymbolTable(&subSymbolTable); // Free the subroutine symbol table
    


    return 1;
}

#ifndef TEST_COMPILER
int main() {

    InitCompiler();
    StopCompiler();
    return 0;
}
#endif

