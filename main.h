#define PROMPT "> " /* Prompt shown to the user */
#define MAX_COMMAND_LENGTH 514 /* Taken from the specification. Maximum length (in terms of characters) of any command. + 2 characters to account for \n and EOF when using fgets [514] */
#define T_MAX 50 /* Maximum number of tokens that can be stored per command, from the spec */
#define DELIMITERS " \t|><&;\n" /* Tokens as taken from the spec, addition of \n as well */
#define MAX_PATH 255 /* Max size of the CWD */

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

/* Add new directory to the environmental variable PATH*/
void setPath(char *newPath);

/* Return the current PATH */
char *getPath();

/* Change the working directory */
void cd(char *filepath);

/* Close the Simple Shell and restore path */
void closeShell();

/* Returns the current working directory */
char *printCwd();