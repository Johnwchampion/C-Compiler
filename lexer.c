/************************************************************************
University of Leeds
School of Computing
COMP2932- Compiler Design and Construction
Lexer Module

I confirm that the following code has been developed and written by me and it is entirely the result of my own work.
I also confirm that I have not copied any parts of this program from another person or any other source or facilitated someone to copy this program from me.
I confirm that I will not publish the program online or share it with anyone without permission of the module leader.

Student Name: John Champion
Student ID: 201745827
Email: sc23jc3@leeds.ac.uk
Date Work Commenced: February 10th 2025 
*************************************************************************/


#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"



// YOU CAN ADD YOUR OWN FUNCTIONS, DECLARATIONS AND VARIABLES HERE

const char* keywords[21] = {"class", "constructor", "method", "function", "int", "boolean", "char", "void", "var", "static", "field", "let", "do", "if", "else", "while", "return", "true", "false", "null", "this"};
const char* symbols[20] = { "{", "}", "(", ")", "[", "]", ".", ",", ";", "+", "-", "*", "=", "/", "|", "<",">", "~","&", "'"};
FILE* f;
int TokenReady;
Token t;
int LineCount;


// IMPLEMENT THE FOLLOWING functions
//***********************************

// Initialise the lexer to read from source file
// file_name is the name of the source file
// This requires opening the file and making any necessary initialisations of the lexer
// If an error occurs, the function should return 0
// if everything goes well the function should return 1
int InitLexer (char* file_name){
    f = fopen(file_name, "r"); //Open the file
    if (f == NULL){
        printf("ERROR: Could not open file %s\n", file_name);
        return 0; //Failed to open file
    }
printf("DEBUG: File %s opened successfully\n", file_name);
strcpy(t.fl, file_name); //Copy the filename to the current file
TokenReady = 0;
LineCount = 1; //Initialise LineCount to 1
return 1;
}
int IsKeyWord (char *str) { 
    for (int i = 0; i < 21; i++) { 
        if (!strcmp(keywords[i], str)) {  // Exact match check
            return 1;
        }
    }
    return 0;
}

int isSymbol (char c){ //Check if the string is a symbol
    //Put into a string
    char str[2] = {c, '\0'};
    for(int i = 0; i < 20; i++){
        if(!strcmp(symbols[i], str)){
            return 1;
        }
    }
    return 0;
}

//This function reads the source file and skips over whitespace and comments
int EatWC (){

int c = getc(f); //Get the next character

// Handle whitespace
while(c != EOF && isspace(c)){

    if (c == '\n') LineCount++; //Increment LineCount if new line
    c = getc(f); //Continue reading characters
}

   // Handle comments
    if (c == '/') {
        int next = getc(f);
        if (next == '/') { // Single-line comment
            while (c != '\n' && c != EOF) {
                c = getc(f);
            }
        if (c == '\n') LineCount++; //Increment LineCount if new line
        return EatWC();
        }
        else if (next == '*') { // Multi-line comment
            while (c != EOF) {
                c = getc(f);
                if (c == '\n') LineCount++;  // Ensure LineCount updates
                if (c == '*') { // Check for end of comment
                    int next2 = getc(f);
                    if (next2 == '/') {
                        return EatWC(); //End of comment
                    }
                ungetc(next2, f);
            }
        }
        // Handle EOF in comment
        t.tp = ERR; 
        t.ec = EofInCom;
        strcpy(t.lx, "Error: unexpected eof in comment");
        t.ln = LineCount;
        return EOF;
                
    }
    else ungetc(next, f);
}

return c;
}

// This function identifies the various types of tokens in the source file
Token CurrentToken() { 
    int c = EatWC();
    int i = 0;

    // Handle EOF
    if (c == EOF) { 
        if (t.tp == ERR && t.ec == EofInCom) {
            return t; //Return the error token
        }
        t.tp = EOFile; 
        t.ln = LineCount;
        strcpy(t.lx, "End of File");
        return t;
    }
    
    char temp[128];

    // Handle Strings
    if (c == '"') { 
        c = getc(f);
        while (c != EOF && c != '"') {
            // Handle new line in string
            if (c == '\n') {
                t.tp = ERR;
                t.ec = NewLnInStr;
                strcpy(t.lx, "Error: new line in string constant");
                t.ln = LineCount;
                return t;
            }
            temp[i++] = c;
            c = getc(f);
        }// Handle EOF in string
        if (c == EOF) {
            t.tp = ERR;
            t.ec = EofInStr;
            strcpy(t.lx, "Error: unexpected eof in string constant");
            t.ln = LineCount;
            return t;
        }
        // Store the string in a temporary array
        temp[i] = '\0';
        strcpy(t.lx, temp);
        t.tp = STRING;
        t.ln = LineCount;
        return t;
    }

    // Handle Symbols
    else if (isSymbol(c)) {
        t.tp = SYMBOL;
        char temparr[2] = {c, '\0'};
        strcpy(t.lx, temparr);
        t.ln = LineCount;
    
    }
     // Handle Identifiers
    else if (isalpha(c) || c == '_') { 
        while (c!= EOF && (isalnum(c) || c == '_')) {
            temp[i++] = c;
            c = getc(f);
        }
        temp[i] = '\0';
        ungetc(c, f);
        strcpy(t.lx, temp);
        t.ln = LineCount;
        if (IsKeyWord(temp)) {
        t.tp = RESWORD;

        }
        else {
            t.tp = ID;
        }
    }
    
    // Handle Integers
    else if (isdigit(c)) {
        while (isdigit(c) && c != EOF) {
            temp[i++] = c;
            c = getc(f);
        }
        t.tp = INT;
        temp[i] = '\0';
        ungetc(c, f);
        strcpy(t.lx, temp);
        t.ln = LineCount;
    }

    // Handle Illegal Symbols
    else {
        t.tp = ERR;
        t.ec = IllSym;
        char temparr[2] = {c, '\0'};
        strcpy(t.lx, "Error: illegal symbol in source file");
        t.ln = LineCount;
    }
    

    return t;

}



// Get the next token from the source file
Token GetNextToken ()
{
  if (TokenReady){ //If token is ready, return it
    TokenReady = 0; //Set token to not ready
    return t;
}
  t = CurrentToken(); //Get the next token
  TokenReady = 0; //Set token to not ready
return t;
}

// peek (look) at the next token in the source file without removing it from the stream
Token PeekNextToken (){
if (TokenReady){ //If token is not ready, get the next token
    return t;
}
t = CurrentToken(); //Get the next token
TokenReady = 1; //Set token to ready
return t;
}

// clean out at end, e.g. close files, free memory, ... etc
int StopLexer ()
{
fclose(f);
return 0;
}

// do not remove the next line
#ifdef TEST
int main ()
{

	// implement your main function here
   // NOTE: the autograder will not use your main function
	return 0;
}
// do not remove the next line
#endif



