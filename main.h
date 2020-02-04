#include "constants.h"

/* Display prompt to the user */
void prompt();

/* Clear the input buffer */
void clearBuffer(char command[]);

/* Parse user input, returning number of tokens generated */
int parseInput(char command[], int tIndex, char *tokens[]);

/* Display each of the tokens entered by the user */
void displayTokens(int tIndex, char *tokens[]);

/* Handle each of the tokens (Commands) entered by the user */
void processCommand(int n, char *tokens[]);

/* Handles startup processes for the shell */
void startShell();

/* Close the Simple Shell, restore path */
void closeShell();
