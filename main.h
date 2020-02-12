#include "constants.h"

/* TEMPORARILY GLOBAL */
char* originalPATH; // PATH variable before the Simple Shell starts up
char* originalHOME; // Home directory before the Simple Shell starts up

/* Display prompt to the user */
void prompt();

/* Clear the input buffer */
void clearBuffer(char command[]);

/* Parse user input, returning number of tokens generated */
int parseInput(char command[], int tIndex, char *tokens[]);

/* Handle each of the tokens (Commands) entered by the user */
void processCommand(int n, char *tokens[]);

/* Handles startup processes for the shell */
void startShell();

/* Set a new PATH variable */
void setPath(char *newPath);

/* Append new directory to the environmental variable PATH*/
void addPath(char *newPath);

/* Return the current PATH */
char *getPath();

/* Display the current path */
void displayPath();

/* Returns the current working directory */
char *printCwd();

/* Change the working directory */
void cd(char *filepath);

/* Close the Simple Shell, restore path */
void closeShell();

/* Set the users home directory and navigate there */
void setHome(char *dir);

/* Return the users home directory */
char *getHome();

/* Display the users' home directory */
void displayHome();

/* Display the users Current Working Directory */
void displayCWD();
