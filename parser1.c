#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "lexer.h"
#include "parser.h"
#include "symbols.h" // Ensure this header defines SymbolTable

// Declare helper functions
int isMethodDeclaredInClass(const char* className, const char* methodName);
Symbol* findSymbol(SymbolTable* table, const char* name);


// you can declare prototypes of parser functions below
ParserInfo Expression();
ParserInfo Operand();
ParserInfo Factor();
ParserInfo Term();
ParserInfo ArithmeticExpression();
ParserInfo RelationalExpression();
ParserInfo ExpressionList();
ParserInfo Statement();
ParserInfo ParamList();
ParserInfo SubroutineBody();
ParserInfo SubroutineDeclar();
ParserInfo ParseClassVar();
ParserInfo ClassDeclar();
ParserInfo Parse();
ParserInfo checkRedeclared(char* name);
ParserInfo checkUndeclared(char* name);
ParserInfo isValidType(const char* name);

extern Token t; // the current token being processed by the parser
extern SymbolTable classSymbolTable; // Global symbol table for the compiler
extern SymbolTable subSymbolTable; // Global symbol table for the subroutine

ParserInfo pi; // ParserInfo struct to hold error and token information
char type[20]; // Variable to store the type of the identifier
char kind[20];
char currentClass[20]; // Variable to store the current class name
char currentMethod[20]; // Variable to store the current method name

int InitParser(char* file_name) {
    if (!InitLexer(file_name)) {
        fprintf(stderr, "ERROR: Failed to initialize lexer for file: %s\n", file_name);
        return 0; // Return failure if the lexer fails to initialize
    }
    printf("DEBUG: Parser initialized for file: %s\n", file_name);
    return 1; // Return success
}

ParserInfo checkRedeclared(char* name) {
    pi.er = none; // Initialize error to none

    // Check in the subroutine-level symbol table
    if (exists(&subSymbolTable, name)) {
        const char* scope = Scopeof(&subSymbolTable, name);
        if (scope && !strcmp(scope, currentMethod)) { // Check if the scope matches the current method
            pi.er = redecIdentifier; // Set error to redeclared identifier
            pi.tk = t; // Store the unexpected token for error reporting
            strcpy(pi.tk.lx, name); // Store the identifier name in the token
            return pi; // Return early if redeclared in the same subroutine scope
        }
    }
    // Check in the class-level symbol table
    if (exists(&classSymbolTable, name)) {
        const char* scope = Scopeof(&classSymbolTable, name);
        if (scope && !strcmp(scope, currentClass)) { // Check if the scope matches the current class
            pi.er = redecIdentifier; // Set error to redeclared identifier
            pi.tk = t; // Store the unexpected token for error reporting
            strcpy(pi.tk.lx, name); // Store the identifier name in the token
            return pi; // Return early if redeclared in the same class scope
        }
    }

    return pi; // Return the ParserInfo struct with no error if not redeclared
}

// Function to check if an identifier is undeclared
ParserInfo checkUndeclared(char* name) {
    pi.er = none; // Initialize error to none

    // Check if the identifier exists in the subroutine-level or class-level symbol table
    if (!exists(&subSymbolTable, name) && !exists(&classSymbolTable, name)) {
        // Check if the identifier is a method declared in the current class
        if (!isMethodDeclaredInClass(currentClass, name)) { // Helper function to check method declarations
            pi.er = undecIdentifier; // Set error to undeclared identifier
            pi.tk = t; // Store the unexpected token for error reporting
            strcpy(pi.tk.lx, name); // Store the identifier name in the token
        }
    }

    return pi; // Return the ParserInfo struct
}

// Helper function to check if a method is declared in the current class
int isMethodDeclaredInClass(const char* className, const char* methodName) {
    Symbol* methodSymbol = findSymbol(&classSymbolTable, methodName);
    return methodSymbol != NULL && !strcmp(methodSymbol->kind, "method") && !strcmp(methodSymbol->scope, className);
}

ParserInfo isValidType(const char* name) {
    pi.er = none; // Initialize error to none

    // Check for primitive types or void
    if (!strcmp(t.lx, "int") || !strcmp(t.lx, "char") || !strcmp(t.lx, "boolean") || !strcmp(t.lx, "void")) {
        strcpy(type, t.lx); // Store the type in the type variable
        t = GetNextToken(); // Consume the type token
    }
    // Check for class-level identifiers (custom types)
    else if (t.tp == ID) {
        pi = checkUndeclared(t.lx); // Check if the identifier is undeclared
        if (pi.er != none) return pi; // Propagate error
        strcpy(type, t.lx); // Store the type in the type variable
        t = GetNextToken(); // Consume the identifier
    }

    // Invalid type
    else {
        pi.er = illegalType; // Set error to illegal type
        pi.tk = t; // Store the unexpected token for error reporting
        return pi; // Return early on error
    }

    return pi; // Return the ParserInfo struct
}

// Parse an operand
ParserInfo Operand() {
    if (t.tp == INT) {
        t = GetNextToken(); // Consume integer
    } else if (t.tp == ID) {
        // Special case for Math lib
        if(strcmp(t.lx, "Math") != 0){
            pi = checkUndeclared(t.lx); // Check if the identifier is undeclared
            if (pi.er != none) return pi; // Propagate error
        }
        t = GetNextToken(); // Consume identifier
        // Parse optional '.identifier' followed by optional '[expression]' or '(expression list)'
        if (t.tp == SYMBOL && !strcmp(t.lx, ".")) { // Method call or field access
            t = GetNextToken(); // Consume '.'
            if (t.tp == ID) {
                if(strcmp(t.lx, "multiply") != 0 && strcmp(t.lx, "divide") != 0 && strcmp(t.lx, "add") != 0 && strcmp(t.lx, "subtract") != 0){
                    pi = checkUndeclared(t.lx); // Check if the identifier is undeclared
                    if (pi.er != none) return pi; // Propagate error
                }
                t = GetNextToken(); // Consume identifier
            } else {
                pi.er = idExpected; // Identifier expected after '.'
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
            }
        }
        if (t.tp == SYMBOL && !strcmp(t.lx, "[")) { // Array access
            t = GetNextToken(); // Consume '['
            pi = Expression(); // Parse the expression inside brackets
            if (pi.er != none) return pi; // Propagate error

            if (t.tp == SYMBOL && !strcmp(t.lx, "]")) { // Check for closing bracket
                t = GetNextToken(); // Consume ']'
            } else {
                pi.er = closeBracketExpected; // Error: ']' expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi;
            }
        } if (t.tp == SYMBOL && !strcmp(t.lx, "(")) { // Subroutine call
            t = GetNextToken(); // Consume '('
            pi = ExpressionList(); // Parse the expression list inside parentheses
            if (pi.er != none) return pi; // Propagate error

        }
        
    }else if (t.tp == SYMBOL && !strcmp(t.lx, "(")) { // Parenthesized expression
        t = GetNextToken(); // Consume '('
        pi = Expression(); // Parse the expression inside parentheses
        if (pi.er != none) return pi; // Propagate error
        if (t.tp == SYMBOL && !strcmp(t.lx, ")")) { // Check for closing parenthesis
            t = GetNextToken(); // Consume ')'
        } else {
            pi.er = closeParenExpected; // Error: ')' expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi;}
    
    }else if (t.tp == STRING) {
        t = GetNextToken(); // Consume string literal
    }else if (t.tp == RESWORD && (!strcmp(t.lx, "true") || !strcmp(t.lx, "false") || !strcmp(t.lx, "null") || !strcmp(t.lx, "this"))) {
        t = GetNextToken(); // Consume keyword
    }
    return pi; // Return the ParserInfo struct
}

ParserInfo Factor() {


    // Parse optional '-' or '~'
    if (t.tp == SYMBOL && (!strcmp(t.lx, "-") || !strcmp(t.lx, "~"))) {
        t = GetNextToken(); // Consume '-' or '~'
    }

    // Parse the operand
    pi = Operand();
    if (pi.er != none) return pi; // Propagate error

    return pi; // Return the ParserInfo struct
}

ParserInfo Term() {

    pi = Factor(); // Parse the first factor
    if (pi.er != none) return pi; // Propagate error
    

    // Parse zero or more '*' or '/' factors
    while (t.tp == SYMBOL && (!strcmp(t.lx, "*") || !strcmp(t.lx, "/"))) {
        t = GetNextToken(); // Consume '*' or '/'
        pi = Factor(); // Parse the next factor
        if (pi.er != none) return pi; // Propagate error
        
    }
    return pi; // Return the ParserInfo struct
}
// Parse an arithmetic expression
ParserInfo ArithmeticExpression() {

    pi = Term(); // Parse the first term
    if (pi.er != none) return pi; // Propagate error

    // Parse zero or more '+' or '-' terms
    while (t.tp == SYMBOL && (!strcmp(t.lx, "+") || !strcmp(t.lx, "-"))) {
        t = GetNextToken(); // Consume '+' or '-'
        pi = Term(); // Parse the next term
        if (pi.er != none) return pi; // Propagate error

    }
    return pi; // Return the ParserInfo struct
}

// Parse a relational expression
ParserInfo RelationalExpression() {
    pi = ArithmeticExpression(); // Parse the first arithmetic expression
    if (pi.er != none) return pi; // Propagate error

    // Parse zero or more relational operators (=, <, >) followed by arithmetic expressions
    while (t.tp == SYMBOL && (!strcmp(t.lx, "=") || !strcmp(t.lx, "<") || !strcmp(t.lx, ">"))) {
        t = GetNextToken(); // Consume relational operator
        pi = ArithmeticExpression(); // Parse the next arithmetic expression
        if (pi.er != none) return pi; // Propagate error
    }
    return pi; // Return the ParserInfo struct
}

// Parse an expression
ParserInfo Expression() {
    pi = RelationalExpression(); // Parse the first relational expression
    if (pi.er != none) return pi; // Propagate error

    // Parse zero or more "&" or "|" relational expressions
    while (t.tp == SYMBOL && (!strcmp(t.lx, "&") || !strcmp(t.lx, "|"))) {
        t = GetNextToken(); // Consume '&' or '|'
        pi = RelationalExpression(); // Parse the next relational expression
        if (pi.er != none) return pi; // Propagate error
    }
    return pi; // Return the ParserInfo struct
}

// Parse an expression list
ParserInfo ExpressionList() {

    if (t.tp == SYMBOL && !strcmp(t.lx, ")")) { // Check for empty list
        t = GetNextToken(); // Consume ')'
        return pi; // Return early for an empty list
    }

    // Parse the first expression
    pi = Expression();
    if (pi.er != none) return pi; // Propagate error

    // Parse additional expressions separated by commas
    while (t.tp == SYMBOL && !strcmp(t.lx, ",")) {
        t = GetNextToken(); // Consume ','
        pi = Expression(); // Parse the next expression
        if (pi.er != none) return pi; // Propagate error
    }

    if (t.tp == SYMBOL && !strcmp(t.lx, ")")) { // Check for closing parenthesis
        t = GetNextToken(); // Consume ')'
    } else {
        pi.er = closeParenExpected; // Error: ')' expected
        pi.tk = t;
        return pi; // Propagate error
    }

    return pi;

}

//Parse statements in the subroutine body
ParserInfo Statement(){

	// varDeclarStatement
	if (t.tp == RESWORD && !strcmp(t.lx, "var")) {
        strcpy(kind, t.lx); // Set kind to "var"
		t = GetNextToken();
		pi = isValidType(t.lx); // Validate type
        if (pi.er != none) return pi; // Propagate error
        if (t.tp == ID) {
            pi = checkRedeclared(t.lx); // Check for redeclaration
            if (pi.er != none) return pi; // Propagate error
            addSymbol(&subSymbolTable, t.lx, type, kind, currentMethod); // Store the identifier in the symbol table
            t = GetNextToken(); // Consume identifier
            while (t.tp == SYMBOL && !strcmp(t.lx, ",")) {
                t = GetNextToken(); // Consume ','
                if (t.tp == ID) {
                    pi = checkRedeclared(t.lx); // Check for redeclaration
                    if (pi.er != none) return pi; // Propagate error
                    addSymbol(&subSymbolTable, t.lx, type, kind, currentMethod); // Store the identifier in the symbol table
                    t = GetNextToken(); // Consume identifier
                } else {
                    pi.er = idExpected; // Error: Identifier expected
                    pi.tk = t;
                    return pi; // Propagate error
                }
            }
            if (t.tp == SYMBOL && !strcmp(t.lx, ";")) {
                t = GetNextToken(); // Consume ';'
            } else {
                pi.er = semicolonExpected; // Error: ';' expected
                pi.tk = t;
                return pi; // Propagate error
            }
        } else {
            pi.er = idExpected; // Error: Identifier expected
            pi.tk = t;
            return pi; // Propagate error
        }
	}

    //letStatement
	else if (t.tp == RESWORD && !strcmp(t.lx, "let")) {
        t = GetNextToken(); // Consume 'let'
        if (t.tp == ID) {
            // Check if the identifier is declared
            pi = checkUndeclared(t.lx); // Check if the identifier is already declared
            if (pi.er != none) return pi; // Propagate error
            t = GetNextToken(); // Consume variable name
            
            // Check for array access
            if (t.tp == SYMBOL && !strcmp(t.lx, "[")) {
                t = GetNextToken(); // Consume '['
                pi = Expression(); // Parse the expression inside brackets
                if (pi.er != none) return pi; // Propagate error
    
                if (t.tp == SYMBOL && !strcmp(t.lx, "]")) {
                    t = GetNextToken(); // Consume ']'
                } else {
                    pi.er = closeBracketExpected; // Error: ']' expected
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Return early on error
                }
            }
    
            // Check for '=' symbol
            if (t.tp == SYMBOL && !strcmp(t.lx, "=")) { 
                t = GetNextToken(); // Consume '='
                pi = Expression(); // Parse the expression
                if (pi.er != none) return pi; // Propagate error
                // Check for semicolon at the end
                if (t.tp == SYMBOL && !strcmp(t.lx, ";")) {
                    t = GetNextToken(); // Consume ';'
                } else {
                    pi.er = semicolonExpected; // Error: ';' expected
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Return early on error
                }
            } else {
                pi.er = equalExpected; // Error: '=' expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
            }
        } else {
            pi.er = idExpected; // Error: Identifier expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi; // Return early on error
        }
    }
	
	//ifStatement
	else if(t.tp == RESWORD && !strcmp(t.lx, "if")){
		t = GetNextToken();
		if (t.tp == SYMBOL && !strcmp(t.lx, "(")){
			t = GetNextToken();
			pi = Expression(); // parse expression here
            if (pi.er != none) return pi; // Propagate error
			if (t.tp == SYMBOL && !strcmp(t.lx, ")")){
				t = GetNextToken();
				if (t.tp == SYMBOL && !strcmp(t.lx, "{")){
					t = GetNextToken();
					while (!(t.tp == SYMBOL && !strcmp(t.lx, "}"))) {
						pi = Statement(); // parse statement recursively
                        if (pi.er != none) return pi; // Propagate error
					}
					if (t.tp == SYMBOL && !strcmp(t.lx, "}")) {
                        t = GetNextToken(); // Consume '}'
                    }
                    else{
                        pi.er = closeBraceExpected; // set the error type to close brace expected
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi; // Return early on error
                    }
                    }else{
                        pi.er = openBraceExpected; // set the error type to open brace expected
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi;
                    }
                    //Optional else statement
                    if(t.tp == RESWORD && !strcmp(t.lx, "else")){
                        t = GetNextToken();
                        if (t.tp == SYMBOL && !strcmp(t.lx, "{")){
                            t = GetNextToken();
                            while (!(t.tp == SYMBOL && !strcmp(t.lx, "}"))) {
                                pi = Statement(); // parse statement recursively
                                if (pi.er != none) return pi; // Propagate error
                            }
                            if (t.tp == SYMBOL && !strcmp(t.lx, "}")) {
                                t = GetNextToken(); // Consume '}'
                            } else {
                                pi.er = closeBraceExpected; // set the error type to close brace expected
                                pi.tk = t; // Store the unexpected token for error reporting
                                return pi; // Return early on error
                            }
                        }else{
                            pi.er = openBraceExpected; // set the error type to open brace expected
                            pi.tk = t; // Store the unexpected token for error reporting
                            return pi; // Return early on error
                        }
                    }
                }else{
                    pi.er = closeParenExpected; // set the error type to open brace expected
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Return early on error
                }
            }else{
                pi.er = openParenExpected; // set the error type to close parenthesis expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
            }
        }
    
	//whileStatement
	else if(t.tp == RESWORD && !strcmp(t.lx, "while")){
		t = GetNextToken();
		if (t.tp == SYMBOL && !strcmp(t.lx, "(")){
			t = GetNextToken();
			pi = Expression(); // parse expression here
            if (pi.er != none) return pi; // Propagate error
			if (t.tp == SYMBOL && !strcmp(t.lx, ")")){
				t = GetNextToken();
				if (t.tp == SYMBOL && !strcmp(t.lx, "{")){
					t = GetNextToken();
					while (!(t.tp == SYMBOL && !strcmp(t.lx, "}"))) {
						pi = Statement(); // parse statement recursively
                        if (pi.er != none) return pi; // Propagate error
				}
                    if (t.tp == SYMBOL && !strcmp(t.lx, "}")) {
                        t = GetNextToken(); // Consume '}'
                    } else {
                        pi.er = closeBraceExpected; // set the error type to close brace expected
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi; // Return early on error
                    }
            }
				else{
					pi.er = openBraceExpected; // set the error type to close brace expected
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Return early on error
				}
			}
			else{
				pi.er = closeParenExpected; // set the error type to close parenthesis expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
			}

		}
		else{
			pi.er = openParenExpected; // set the error type to open parenthesis expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi; // Return early on error
		}
	}

	//doStatement
	else if(t.tp == RESWORD && !strcmp(t.lx, "do")){
		t = GetNextToken();
		if(t.tp == ID){ 
            
            pi = checkUndeclared(t.lx); // Check if the identifier is already declared
            if (pi.er != none) return pi; // Propagate error
			t = GetNextToken();
			if(t.tp == SYMBOL && !strcmp(t.lx, ".")){
				t = GetNextToken();
				if(t.tp == ID){
					pi = checkUndeclared(t.lx);
					if (pi.er != none){
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi; // Propagate error
                    }
					t = GetNextToken();
					if(t.tp == SYMBOL && !strcmp(t.lx, "(")){
						t = GetNextToken();
                        pi = ExpressionList(); // parse expression list here
                        if (pi.er != none) return pi; // Propagate error
                        // closing parenthesis dealt with in ExpressionList
						
					}
					else{
						pi.er = openParenExpected; // set the error type to open parenthesis expected
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi; // Return early on error
					}
				}else{
                    pi.er = idExpected; // set the error type to identifier expected
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Return early on error
                }

			}
	
			
			else if (t.tp == SYMBOL && !strcmp(t.lx, "(")){
				t = GetNextToken();
                pi = ExpressionList(); // parse expression list here
                if (pi.er != none) return pi; // Propagate error
                //closing parenthesis dealt with in ExpressionList
            }else{
                pi.er = openParenExpected; // set the error type to open parenthesis expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
            }
					if(t.tp == SYMBOL && !strcmp(t.lx, ";")){
						t = GetNextToken();
					}
					else{
						pi.er = semicolonExpected; // set the error type to semicolon expected
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi; // Return early on error
					}
                    }else{
                        pi.er = idExpected; // set the error type to identifier expected
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi; // Return early on error
                    }
                }
            
	

	//returnStatement
	else if(t.tp == RESWORD && !strcmp(t.lx, "return")){
		t = GetNextToken();
        //Two cases: return; or return expression;
		if(t.tp == SYMBOL && !strcmp(t.lx, ";")){
            t = GetNextToken(); // consume the semicolon
			//end of line
		}
		else{
            // Parse the expression
			pi = Expression(); // parse expression here
            if (pi.er != none) return pi; // Propagate error

			if(t.tp == SYMBOL && !strcmp(t.lx, ";")){
				t = GetNextToken(); // consume the semicolon
			}
			else{
				pi.er = semicolonExpected; // set the error type to semicolon expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
			}
        }
    }
    return pi; // Return the ParserInfo struct
}

// Parse a parameter list

ParserInfo ParamList() {
    if (t.tp == ID || !strcmp(t.lx, "int") || !strcmp(t.lx, "char") || !strcmp(t.lx, "boolean")) {
        strcpy(kind, "Arg"); // Set kind to "Arg"
        strcpy(type, t.lx); // Store the type in the type variable
        t = GetNextToken(); // Consume type
        if (t.tp == ID) {
            addSymbol(&subSymbolTable, t.lx, type, kind, currentMethod); // Store the identifier in the symbol table
            t = GetNextToken(); // Consume identifier
            while (t.tp == SYMBOL && !strcmp(t.lx, ",")) {
                t = GetNextToken(); // Consume ','
                if (t.tp == ID || !strcmp(t.lx, "int") || !strcmp(t.lx, "char") || !strcmp(t.lx, "boolean")) {
                    strcpy(kind, "Arg"); // Set kind to "Arg"
                    strcpy(type, t.lx); // Store the type in the type variable
                    t = GetNextToken(); // Consume type
                    if (t.tp == ID) {
                        addSymbol(&subSymbolTable, t.lx, type, kind, currentMethod); // Store the identifier in the symbol table
                        t = GetNextToken(); // Consume identifier
                    } else {
                        pi.er = idExpected; // Error: Identifier expected
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi;
                    }
                } else {
                    pi.er = illegalType; // Error: Illegal type
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi;
                }
            }
        } else {
            pi.er = idExpected; // Error: Identifier expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi;
        }

    }
    return pi; // Return the ParserInfo struct
}

// Parse a subroutine body
ParserInfo SubroutineBody() {
    
    if (t.tp == SYMBOL && !strcmp(t.lx, "{")) { // Open brace
        t = GetNextToken(); // Consume '{'
        while(t.tp != SYMBOL || strcmp(t.lx, "}")) { // Loop until we see the closing '}'
            pi = Statement(); // Parse statement
            if (pi.er != none) return pi; // Propagate error
        }
        if (t.tp == SYMBOL && !strcmp(t.lx, "}")) { // Check for closing brace
            t = GetNextToken(); // Consume '}'
        } else {
            pi.er = closeBraceExpected; // Error: '}' expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi; // Return early on error
        }
    } else {
        pi.er = openBraceExpected; // Error: '{' expected
        pi.tk = t; // Store the unexpected token for error reporting
        return pi; // Return early on error
    }
    return pi;
}

ParserInfo SubroutineDeclar() {
    pi.er = none; // Initialize error to none

    // Check for constructor, function, or method keyword
    if (t.tp == RESWORD && (!strcmp(t.lx, "constructor") || !strcmp(t.lx, "function") || !strcmp(t.lx, "method"))) {
        strcpy(kind, t.lx); // Store the kind (constructor/function/method)
        t = GetNextToken(); // Consume 'constructor', 'function', or 'method'
    
        // Validate the return type
        pi = isValidType(t.lx); // Check if the type is valid
        if (pi.er != none) return pi; // Propagate error
        
        // Expect the subroutine name
        if (t.tp == ID) {
            
            pi = checkRedeclared(t.lx); // Check for redeclaration
            if (pi.er != none) return pi; // Propagate error
            addSymbol(&classSymbolTable, t.lx, type, kind, currentClass); // Add the subroutine to the class symbol table
            strcpy(currentMethod, t.lx); // Store the current method name
            t = GetNextToken(); // Consume the subroutine name
    
        } else {
            pi.er = idExpected; // Error: Identifier expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi; // Return early on error
        }

            // Expect the opening parenthesis '('
            if (t.tp == SYMBOL && !strcmp(t.lx, "(")) {
                t = GetNextToken(); // Consume '('
                
                // Parse the parameter list
                pi = ParamList();
                if (pi.er != none) return pi; // Propagate error
                

                // Expect the closing parenthesis ')'
                if (t.tp == SYMBOL && !strcmp(t.lx, ")")) {
                    t = GetNextToken(); // Consume ')'
                    // Parse the subroutine body
                    pi = SubroutineBody();
                    if (pi.er != none) return pi; // Propagate error
                
                } else {
                    pi.er = closeParenExpected; // Error: ')' expected
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Return early on error
                }
            } else {
                pi.er = openParenExpected; // Error: '(' expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
            }
    } else {
        pi.er = subroutineDeclarErr; // Error: Subroutine declaration must begin with constructor, function, or method
        pi.tk = t; // Store the unexpected token for error reporting
        return pi; // Return early on error
    }

    return pi; // Return the ParserInfo struct
}




ParserInfo ParseClassVar() {
    if (t.tp == RESWORD && (!strcmp(t.lx, "static") || !strcmp(t.lx, "field"))) {
        strcpy(kind, t.lx); // Store kind (static/field)
        t = GetNextToken(); // Consume 'static' or 'field'
        if (!strcmp(t.lx, "int") || !strcmp(t.lx, "char") || !strcmp(t.lx, "boolean") || t.tp == ID) {
            pi = checkUndeclared(t.lx); // If the type is a class, check if it is declared
            if (pi.er != none) return pi; // Propagate error
            if (pi.er != none){
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Propagate error
            }
            strcpy(type, t.lx); // Store type
            t = GetNextToken(); // Consume type
            while (t.tp == ID) {
                // Check for redeclaration
                pi = checkRedeclared(t.lx); // Check for redeclaration
                if (pi.er == none) { // If not redeclared, store the identifier in the symbol table
                    addSymbol(&classSymbolTable, t.lx, type, kind, currentClass); // Store the identifier in the symbol table
                }
                t = GetNextToken(); // Consume identifier
                if (t.tp == SYMBOL && !strcmp(t.lx, ",")) {
                    t = GetNextToken(); // Consume ','
                } else {
                    break;
                }
            }
            if (t.tp == SYMBOL && !strcmp(t.lx, ";")) {
                t = GetNextToken(); // Consume ';'
            } else {
                pi.er = semicolonExpected;
                return pi;
            }
        } else {
            pi.er = illegalType;
            return pi;
        }
    } else {
        pi.er = classVarErr;
        return pi;
    }
    return pi;
}


ParserInfo ClassDeclar() {
    pi.er = none; // Initialize error to none

    // Expect the 'class' keyword
    if (t.tp == RESWORD && !strcmp(t.lx, "class")) {
        t = GetNextToken(); // Consume 'class'

        // Expect the class name (identifier)
        if (t.tp == ID) {
            strcpy(currentClass, t.lx); // Store the class name in the currentClass variable
            pi = checkRedeclared(t.lx); // Check for redeclaration
            if (pi.er != none) return pi; // Propagate error
            addSymbol(&classSymbolTable, t.lx, "class", "class", "global"); // Add the class to the class symbol table
            t = GetNextToken(); // Consume class name

            // Expect the opening brace '{'
            if (t.tp == SYMBOL && !strcmp(t.lx, "{")) {
                t = GetNextToken(); // Consume '{'

                // Parse class body
                while (t.tp != SYMBOL || strcmp(t.lx, "}")) { // Loop until we see the closing '}'
                    // Check for class variable declarations
                    if (t.tp == RESWORD && (!strcmp(t.lx, "static") || !strcmp(t.lx, "field"))) {
                        pi = ParseClassVar(); // Parse class variable declarations
                        if (pi.er != none) return pi; // Propagate error
                    }
                    // Check for subroutine declarations
                    else if (t.tp == RESWORD && (!strcmp(t.lx, "constructor") || !strcmp(t.lx, "function") || !strcmp(t.lx, "method"))) {
                        pi = SubroutineDeclar(); // Parse subroutine declarations
                        if (pi.er != none) return pi; // Propagate error
                    }
                    // Unexpected token in the class body
                    else {
                        pi.er = memberDeclarErr; // Error: Unexpected token in class body
                        pi.tk = t; // Store the unexpected token for error reporting
                        return pi; // Return early on error
                    }
                }

                // Expect the closing brace '}'
                if (t.tp == SYMBOL && !strcmp(t.lx, "}")) {
                    t = GetNextToken(); // Consume '}'
                } else {
                    pi.er = closeBraceExpected; // Error: '}' expected
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Return early on error
                }
            } else {
                pi.er = openBraceExpected; // Error: '{' expected
                pi.tk = t; // Store the unexpected token for error reporting
                return pi; // Return early on error
            }
        } else {
            pi.er = idExpected; // Error: Identifier expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi; // Return early on error
        }
    } else {
        pi.er = classExpected; // Error: 'class' expected
        pi.tk = t; // Store the unexpected token for error reporting
        return pi; // Return early on error
    }

    return pi; // Return the ParserInfo struct
}



// This function is the entry point for parsing the input file
ParserInfo Parse()
{

pi.er = none; // Set the error type to none
t = GetNextToken(); // Get the first token from the lexer

//Check for lexer erros
if (t.tp == ERR) {
    pi.er = lexerErr; // Set the error type to the lexer error type
    pi.tk = t; // Store the unexpected token for error reporting
    return pi; // Return early on error
}
pi = ClassDeclar(); // Call ClassDeclar and store it in pi
if (pi.er != none) return pi; // Propagate error if any

return pi;

}

int StopParser()
{
    StopLexer(); // Stop the lexer
    return 0;
}

/*#ifndef TEST_PARSER
int main()
{
    return 1;
}
#endif*/

