#define PROMPT "> " /* Prompt shown to the user */
#define MAX_COMMAND_LENGTH 514 /* Taken from the specification. Maximum length (in terms of characters) of any command. + 2 characters to account for \n and EOF when using fgets [514] */
#define T_MAX 50 /* Maximum number of tokens that can be stored per command, from the spec */
#define DELIMITERS " \t|><&;\n" /* Tokens as taken from the spec, addition of \n as well */

/* TEMPORARILY GLOBAL */
char* originalPATH; // PATH variable before the Simple Shell starts up
char* originalHOME; // Home directory before the Simple Shell starts up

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

/* Exit the program */
void closeShell ();

/* Change the environment variable path. Parameter - new path from user */
void setPath(char *newPath);

/* Return the current PATH */
char *getPath();

void cd(char *filepath);