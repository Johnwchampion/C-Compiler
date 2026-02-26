#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "lexer.h"
#include "parser.h"
#include "symbols.h"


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

extern Token t;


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
    pi.er = none;

    if (strlen(currentMethod) > 0) {
        // Check only subroutine-level table
        if (exists(&subSymbolTable, name, currentMethod)) {
            const char* scope = Scopeof(&subSymbolTable, name);
            // Redeclared if already defined in this *same* subroutine (scope == currentMethod)
            if (scope && !strcmp(scope, currentMethod)) {
                pi.er = redecIdentifier;
                pi.tk = t;
                strcpy(pi.tk.lx, name);
                return pi; 
            }
        }
    }
    // Otherwise, we're still in class scope (including field/static)
    else {
        // Check only classSymbolTable
        if (exists(&classSymbolTable, name, currentClass)) {
            const char* scope = Scopeof(&classSymbolTable, name);
            // If scope == currentClass, it’s a redeclaration in the same class
            if (scope && !strcmp(scope, currentClass)) {
                pi.er = redecIdentifier;
                pi.tk = t;
                strcpy(pi.tk.lx, name);
                return pi;
            }
        }
    }

    return pi;
}



ParserInfo checkUndeclared(char* name) {
    pi.er = none; // Initialize error to none
    
    

    //check for all other cases
    if (t.tp == ID) {

        //method call: check if the ID is a method from the first pass
        if (strlen(currentClass) > 0) { // Only perform this check if we are within a class context
            for (int i = 0; i < classSymbolTable.size; i++) {
                if (strcmp(classSymbolTable.symbols[i].name, name) == 0 &&
                    strcmp(classSymbolTable.symbols[i].scope, currentClass) == 0) {
                    // Found 'name' within the scope of 'currentClass'. Now check its kind.
                    if (strcmp(classSymbolTable.symbols[i].kind, "method") == 0 ||
                        strcmp(classSymbolTable.symbols[i].kind, "function") == 0 ||
                        strcmp(classSymbolTable.symbols[i].kind, "constructor") == 0) {
                        // 'name' is a subroutine of the current class. It's declared.
                        // pi.er should be 'none' at this point.
                        return pi;
                    }
                    // If it's not a method, we can ignore it for the purpose of undeclared checks.
                    break;
                }
            }
        }



        //if its scope is currentMethod: check subSymbolTable
        if (strlen(currentMethod) > 0) {
            // Check only subroutine-level table
            if (exists(&subSymbolTable, name, currentMethod)) {
                
                //if it exist in subSymbolTable with the currentMethod's scope, its declared (var or arg)
                //printf("DEBUG checkUndeclared: ID %s found in subSymbolTable (scope '%s'). Returning no error.\n", name, currentMethod);
                return pi; // Valid reference
                
            }
        }
        //check if it exists in the class symbol table as a member
        if(exists(&classSymbolTable, name, currentClass)) {
            //printf("DEBUG checkUndeclared: ID %s exists in classSymbolTable with scope '%s'. Checking kind.\n", name, currentClass);
            const char* k = Kindof(&classSymbolTable, name);// Get the kind of the symbol
            if (k && (!strcmp(k, "field") || !strcmp(k, "static"))) {
               //printf("DEBUG checkUndeclared: ID %s is field/static in class '%s'. Returning no error.\n", name, currentClass);
                return pi; // Valid reference to a class member
            }
        }

        //check if it exists in the class symbol table as a globally recognized class name
        if (exists(&classSymbolTable, name, "global")) {
            //printf("DEBUG checkUndeclared: ID %s exists in classSymbolTable with scope 'global'. Checking kind.\n", name);
            const char* k = Kindof(&classSymbolTable, name);// Get the kind of the symbol
            if (k && (!strcmp(k, "class"))) {
                //printf("DEBUG checkUndeclared: ID %s is a global class name. Returning no error.\n", name);
                return pi; // Valid reference to a class name
            }
        }

        //if it is none of the above, it is an undeclared identifier
        pi.er = undecIdentifier; // Set error to undeclared identifier
        pi.tk = t; // Store the unexpected token for error reporting
        strcpy(pi.tk.lx, name); // Store the identifier name in the token
        return pi; // Return early on error
        
        
    }
    

return pi; // Return the ParserInfo struct if no errors were found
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
    pi.er = none; // Initialize error to none

    if (t.tp == INT) {
        t = GetNextToken(); // Consume integer
    } else if (t.tp == ID) {
        char baseName[100];
        strcpy(baseName, t.lx); // Capture current ID
        Token baseToken = t;    // Capture the full token for potential error reporting

        // Check the base identifier itself 
        // This call to checkUndeclared should verify if 'baseName' is a known var, arg, field, static, or class.
        ParserInfo baseCheckPi = checkUndeclared(baseName);
        if (baseCheckPi.er != none){
            return baseCheckPi; // Propagate error for the base identifier
        }
        
        t = GetNextToken(); // Consume baseName

        //check for '.', '[', or '('
        if (t.tp == SYMBOL && !strcmp(t.lx, ".")) { 
            t = GetNextToken(); // Consume '.'
            if (t.tp == ID) {
                char memberName[100];
                strcpy(memberName, t.lx);
                Token memberToken = t;

                // Determine context for memberName from baseName
                const char* kindOfBase = Kindof(&classSymbolTable, baseName); 
                                                                
                // Check if baseName is a class name or an object variable
                if (kindOfBase && strcmp(kindOfBase, "class") == 0) {
                    //baseName is a class name
                    int found = 0;
                    for (int i = 0; i < classSymbolTable.size; ++i) {
                        if (strcmp(classSymbolTable.symbols[i].name, memberName) == 0 &&
                            strcmp(classSymbolTable.symbols[i].scope, baseName) == 0 &&
                            (strcmp(classSymbolTable.symbols[i].kind, "function") == 0 ||
                            strcmp(classSymbolTable.symbols[i].kind, "constructor") == 0 ||
                            strcmp(classSymbolTable.symbols[i].kind, "method") == 0)) {
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        pi.er = undecIdentifier;
                        pi.tk = memberToken; // Error is on 'memberName'
                        return pi;
                    }
                } else {
                    //baseName is an object variable 
                    const char* typeOfBase = Typeof(&subSymbolTable, baseName); // Check local vars/args
                    if (!typeOfBase) {
                        typeOfBase = Typeof(&classSymbolTable, baseName); // Check fields/statics
                    }

                    if (typeOfBase) { // If 'baseName' has a known class type
                        // memberName ("run") must be a method in class "typeOfBase"
                        int found = 0;
                        for (int i = 0; i < classSymbolTable.size; ++i) {
                            if (strcmp(classSymbolTable.symbols[i].name, memberName) == 0 &&
                                strcmp(classSymbolTable.symbols[i].scope, typeOfBase) == 0 &&
                                strcmp(classSymbolTable.symbols[i].kind, "method") == 0) {
                                found = 1;
                                break;
                            }
                        }
                        if (!found) {
                            pi.er = undecIdentifier;
                            pi.tk = memberToken; // Error is on 'memberName'
                            return pi;
                        }
                    } else {
                        pi.er = undecIdentifier; // Or a more specific "cannot dereference" type error
                        pi.tk = baseToken; // Error is on 'baseName'
                        return pi;
                    }
                }
                t = GetNextToken(); // Consume memberName
            } else {
                pi.er = idExpected; // Identifier expected after '.'
                pi.tk = t;
                return pi;
            }
        }
    
        if (t.tp == SYMBOL && !strcmp(t.lx, "[")) { // Array access
            t = GetNextToken(); // Consume '['
            pi = Expression();
            if (pi.er != none) return pi;
            if (t.tp == SYMBOL && !strcmp(t.lx, "]")) {
                t = GetNextToken(); // Consume ']'
            } else {
                pi.er = closeBracketExpected;
                pi.tk = t;
                return pi;
            }
        } else if (t.tp == SYMBOL && !strcmp(t.lx, "(")) { // Subroutine call
            // This is for baseName() or baseName.memberName()
            t = GetNextToken(); // Consume (
            pi = ExpressionList();
            if (pi.er != none) return pi;
            // ExpressionList consumes ')'
        }
        
    } else if (t.tp == SYMBOL && !strcmp(t.lx, "(")) { // Parenthesized expression
        t = GetNextToken(); // Consume '('
        pi = Expression(); // Parse the expression inside parentheses
        if (pi.er != none) return pi; // Propagate error
        if (t.tp == SYMBOL && !strcmp(t.lx, ")")) { // Check for closing parenthesis
            t = GetNextToken(); // Consume ')'
        } else {
            pi.er = closeParenExpected; // Error: ')' expected
            pi.tk = t; // Store the unexpected token for error reporting
            return pi;
        }
    }else if (t.tp == STRING) {
        t = GetNextToken(); // Consume string literal
    }else if (t.tp == RESWORD && (!strcmp(t.lx, "true") || !strcmp(t.lx, "false") || !strcmp(t.lx, "null") || !strcmp(t.lx, "this"))) {
        t = GetNextToken(); // Consume keyword
    }
    return pi;
}

// Parse a factor (unary operator followed by operand)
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

// Parse a term (factor followed by '*' or '/' factors)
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

// Parse a Relational expression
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

// Check for empty expression (missing expression after equals sign, etc.)
if (t.tp == SYMBOL && !strcmp(t.lx, ";")) {
    pi.er = syntaxError;
    pi.tk = t;
    return pi;
}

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

	
    //printf("DEBUG: Parsing entering statement()\n"); // Debug print for statement parsing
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
        //printf("DEBUG: Parsing let statement, current token :[%s]\n", t.lx); // Debug print for let statement

        if (t.tp == ID) {
            // Check if the identifier is declared
            pi = checkUndeclared(t.lx); // Check if the identifier is undeclared
            if (pi.er != none) return pi;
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
                if (pi.er != none){
                    pi.tk = t; // Store the unexpected token for error reporting
                    return pi; // Propagate error
                }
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
		pi = Operand();
        if (pi.er != none) return pi; // Propagate error
        if (t.tp == SYMBOL && !strcmp(t.lx, ";")){
            t = GetNextToken(); // consume the semicolon
        }
        else{
            pi.er = semicolonExpected; // set the error type to semicolon expected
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
    //printf("DEBUG: Parsing exiting statement()\n"); // Debug print for statement parsing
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

            strcpy(currentMethod, t.lx); // Store the subroutine name in the currentMethod variable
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
                    strcpy(currentMethod, ""); // Clear the current method name after parsing
                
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
        if (!strcmp(t.lx, "int") || !strcmp(t.lx, "char") || !strcmp(t.lx, "boolean")) {
            strcpy(type, t.lx);
            t = GetNextToken(); // Consume type
        } else if (t.tp == ID) {
            pi = checkUndeclared(t.lx);
            if (pi.er != none) return pi;
            strcpy(type, t.lx);
            t = GetNextToken();
        } else {
            pi.er = illegalType;
            return pi;
        }
        while (t.tp == ID) {
            // Check for redeclaration
            pi = checkRedeclared(t.lx); // Check for redeclaration
            if (pi.er != none) return pi; // Propagate error
            addSymbol(&classSymbolTable, t.lx, type, kind, currentClass); // Store the identifier in the symbol table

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
            strcpy(currentMethod, ""); // Method should be empty at this point
            pi = checkRedeclared(t.lx); // Check for redeclaration
            if (pi.er != none) return pi; // Propagate error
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

// Check for lexer errors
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

#ifdef TEST_PARSER
int main()
{
    return 1;
}
#endif
