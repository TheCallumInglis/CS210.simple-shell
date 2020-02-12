 /*
    CS210 - Semester 2 - Simple Shell
    Authors: Shaun Greer, Callum Inglis, Mhari McGill, Niall Mcguire, Douglas Wheeler

    Assumptions:
        - Each command (line) is at most 512 characters long (As per the spec)
        - There is a maximum number of tokens that can be used in an input, as the array of tIndex commands is static in size. This is set to 50 tokens (As per the spec)
        - We will store the last 20 commands in a history array

    Important Info:
        - Ctrl+D will invoke EOF, EOF will be interpreted as NULL when using fgets(). Therefore to detect Ctrl+D we must check if fgets() == NULL
            It is also worth noting that if Ctrl+D is pressed twice mid-line, then the input stream will be closed without a \n character at the end,
            so we must check for this case, and if required exit the program

    Stage 1 - Prompt user, and read and parse user input, exit shell and initialise the working directory
    Stage 2 - Executing external commands
    Stage 3 - Setting the current directory to Home, and getting and setting the path
    Stage 4 - Allow users to change directory
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <sys/types.h> /* Forking */
#include <sys/wait.h> /* Forking */
#include <unistd.h> /* Forking, change directory */
#include <dirent.h> /* CD Directory */
#include <errno.h> /* CD Directory */

#include "main.h" /* Function declarations */
#include "colours.h" /* Format the terminal output */

int main(int argc, char const *argv[]) {

    /* Initialise variables for reading user input */
    char command[MAX_COMMAND_LENGTH]; /* Input buffer to read command entered by the user */
    char *tokens[T_MAX+1]; /* Array of input tokens (Individual commands) */
    int tIndex; /* Number of tokens entered per command. Points to where next token should be placed in *tokens[] */

    /* Initialise Shell */
    startShell();

    /* Main Loop */
    for (;;) {

        /* Display Prompt */
        prompt();

        /* Read user input
         * Store the input in the input buffer "command", which has a size defined in MAX_COMMAND_LENGTH
         * If fgets returns null, there was nothing in the input stream, we treat this as Ctrl+D, so exit the program
         */
        if (fgets(command, MAX_COMMAND_LENGTH, stdin) != NULL) {
            /* Ensure the command entered does not exceed the maximum character length, as defined in MAX_COMMAND_LENGTH
             *
             * Normally, fgets will append \n character at end of input, if this is missing, then the input was too long
             * so we alert the user then clear the input buffer and go around again.
             *
             * MAX_COMMAND_LENGTH is the (maximum input + 2) to account for the extra new line character and EOF a
             * appended by fgets. When checking the input length, we have to remove 2 to discard the extra two chars
             *
             * Also handle the Ctrl+D mid-line. If Ctrl+D is pressed mid line (Twice), then the input buffer will not
             * contain the \n at the end, but the input will be of a valid length
             */
            if (command[strlen(command)-1] != '\n' && strlen(command) > MAX_COMMAND_LENGTH - 2) {
                red(); printf("[Error] "); colourReset();
                printf("Input too long. The maximum command length is %i, please try again.\n\n", MAX_COMMAND_LENGTH - 2);
                clearBuffer(command); /* Clear the input buffer before we ask for the next input */
                continue; /* Can't execute this command, so ask user for next input */

            /* "\n" is missing from the end of the input, but the line is of a valid length (Checked above)
             * This means Ctrl+D has been pressed twice mid-line
             * Exit the program
             */
            } else if (command[strlen(command)-1] != '\n') {
                printf("\n");
                closeShell();
            }

            /* Check for arrow keys */
            int arrows = 0;
            for (int i = 0; i < strlen(command); i++) // Check over the entire string
                if (command[i] == '\33') // Arrow Key
                    arrows++;

            if (arrows > 0) // We can't process arrow keys so prompt user for next input
                continue;

            /* Parse user input - Split up into tokens
             * Returns the number of tokens entered by the user
             */
            tIndex = parseInput(command, tIndex, tokens);

            /* Ensure at least one token entered, if not, prompt user for next command */
            if (tIndex == 0)
                continue;

            /* Process each of the tokens entered by the user */
            processCommand(tIndex, tokens);

        /* EOF, End program. Also handles Ctrl+D */
        } else {
            printf("\n");
            closeShell();
        }
    }
}

/**
 * Function prompt
 * ----------------
 * Display a prompt to the user, including the current working directory
 *
 * If we are in the users' home directory, then display ~/ instead
 */
void prompt() {
    char cwd[MAX_PATH];

    green();
    if (strcmp(getcwd(cwd, MAX_PATH), getHome()) == 0) {
        printf("~/");
    } else {
        printf("%s", getcwd(cwd, MAX_PATH));
    }

    blue();
    printf("%s", PROMPT);
    colourReset();
}

/**
 * Function clearBuffer
 * --------------------
 * Clears the input buffer so that on the next read the input stream is clear
 * While there's still characters to read, indicated by command not containing \n as it's last character,
 * read the next MAX_COMMAND_LENGTH's worth of characters of input.
 * Only stop when we see a \n at the end of command, or fgets returns null on the input stream (i.e. it's empty)
 *
 * @param command[]: the users original input, from fgets
 */
void clearBuffer(char command[]) {
    while (command[strlen(command)-1] != '\n')
        if (fgets(command,MAX_COMMAND_LENGTH,stdin) == NULL)
            break;
}

/**
 * Function parseInput
 * -------------------
 * Takes the command entered by the user and splits it up, based on DELIMITERS into individual commands, stored in
 * *tokens[].
 * We also perform a check to see if we've exceeded the size of the tokens array, if we have, then display a message to
 * the user and stop parsing any more commands. The program will continue, however it will only consider the first T_MAX
 * tokens that the user entered
 * We will check if there are any tokens that have been entered with spaces, such as a filename or directory. These
 * will be identifiable as they have a quote at both ends of the strings, e.g. "/home/username/Documents/Folder With Space"
 *
 * @param command[]: the users original input from fgets
 * @param tIndex: Number of tokens (commands) entered and index of where next token should be stored in tokens[]
 * @param *tokens[]: Pointer to array of tokens (commands) entered by the user, to be filled by this function
 *
 * @return the number of tokens entered by the user
 *         *tokens[] is passed by reference so the array will be updated without having to pass anything back
 */
 int parseInput(char command[], int tIndex, char *tokens[]) {

     tIndex = 0; /* Initialise token index */
     tokens[tIndex] = strtok(command, DELIMITERS); /* Take the first token from input */

     while(tokens[tIndex] != NULL) { /* The last token will be NULL, keep reading tokens until we get to the last one */

         /* There are now more tokens than we have space for */
         if (tIndex >= T_MAX) {
             yellow(); printf("[Warning] "); colourReset();
             printf("There are more tokens than there is space to store them. Considering the first %i tokens only.\n", T_MAX);
             return tIndex;
         }

         tIndex++; /* Increment number of tokens */

         tokens[tIndex] = strtok(NULL, DELIMITERS); /* Take next token from the input and add to tokens array */
     }

     /* Hold a command as we build it up whilst checking for quotes at either end
      * Count the number of tokens that we remove */
     char *commandQuotes = malloc(MAX_COMMAND_LENGTH);
     int numRemoved;

     for (int i = 0; i < tIndex; ++i) {
         /* Does this token begin with a quote? Check it's either 1 character long or doesn't end with a quote */
         if (tokens[i][0] == '"' && (tokens[i][strlen(tokens[i]) - 1] != '"' || strlen(tokens[i]) == 1)) {

             numRemoved = 0; // Keep track of the number of tokens we are removing
             strcpy(commandQuotes, tokens[i]); // We will build up a string with a full command surrounded by quotes
             commandQuotes++; // Removing the leading quote

             /* Compare every token after this one, concatenate it with the command we are building up
              * If the token ends with a quote then this is the end of the command, so exit the loop */
             for (int j = i+1; j < tIndex; ++j) {
                 numRemoved++;

                 /* This token ends with a quote, so concatenate and then exit the loop */
                 if (tokens[j][strlen(tokens[j]) - 1] == '"'){
                     strcat(commandQuotes, " ");
                     strcat(commandQuotes, tokens[j]);

                     j = tIndex; // Exit this for loop

                     /* This token does not end with a quote, just concatenate */
                 } else {
                     strcat(commandQuotes, " ");
                     strcat(commandQuotes, tokens[j]);
                 }
             }

             /* Remove trailing quote then copy this new longer token into the correct index of the tokens array */
             if (commandQuotes[strlen(commandQuotes)-1] == '"') { commandQuotes[strlen(commandQuotes)-1] = 0; }
             tokens[i] = malloc(MAX_COMMAND_LENGTH);
             strcpy(tokens[i], commandQuotes);

             /* Shift all elements in tokens array to the left, relative to the number of tokens we removed */
             for (int k = i + 1; k <= tIndex - numRemoved; ++k) {
                 tokens[k] = tokens[k+numRemoved];
             }

             /* Decrement the number of tokens in the array */
             tIndex -= numRemoved;

         } else {
             // Remove leading and trailing quotes
             if (tokens[i][0] == '"' && strlen(tokens[i]) > 1) { tokens[i]++; }
             if (tokens[i][strlen(tokens[i]) - 1] == '"') { tokens[i][strlen(tokens[i]) - 1] = 0; }
         }
     }

     return tIndex;
 }

/**
 * Function: processCommand
 * ------------------------
 * Based on the first token of the users' input, decide what action is to be performed
 * tokens[0] is the considered the command
 * tokens[1:] is considered the tokens
 *
 * If command not defined here, then we will fork and execute it as a system command. It may be the case that what the
 * user entered is also not a system command, in which case an error will be shown.
 *
 * @param n: Number of tokens (commands) entered
 * @param *tokens[]: Pointer to array of tokens (commands) entered by the user
 */
 void processCommand(int n, char *tokens[]) {

        /* Exit Program */
        if (strcmp(tokens[0], "exit") == 0) {
            closeShell();

        /* Set environmental PATH variable */
        } else
        if (strcmp(tokens[0], "setpath") == 0) {
            // Ensure only one argument entered
            if (n > 2) { red(); printf("[Error] "); colourReset(); printf("\"setpath\" only accepts one argument. Try calling \"setpath <new path>\"\n"); return;}
            setPath(tokens[1]);

            /* Append a directory to environmental PATH variable */
        } else if (strcmp(tokens[0], "addpath") == 0) {
            // Ensure only one argument entered
            if (n > 2) {red(); printf("[Error] "); colourReset(); printf("\"addpath\" only accepts one argument. Try calling \"addpath <new path>\"\n"); return;}
            addPath(tokens[1]);

            /* Display the current stage of environmental PATH variable */
        } else if (strcmp(tokens[0], "getpath") == 0) {
            // Ensure no arguments entered
            if (n > 1) {red(); printf("[Error] "); colourReset(); printf("\"getpath\" does not accept any arguments. Try calling \"getpath\" by itself\n"); return;}
            displayPath();

            /* Set the users' home directory */
        } else if (strcmp(tokens[0], "sethome") == 0) {
            // Ensure only one argument entered
            if (n > 2) {red(); printf("[Error] "); colourReset(); printf("\"sethome\" only accepts one argument. Try calling \"sethome <new home dir>\"\n"); return;}
            setHome(tokens[1]);

            /* Display the current users home directory */
        } else if (strcmp(tokens[0], "gethome") == 0) {
            // Ensure no arguments entered
            if (n > 1) {red(); printf("[Error] "); colourReset(); printf("\"gethome\" does not accept any arguments. Try calling \"gethome\" by itself\n"); return;}
            displayHome();

            /* Display the current working directory */
        } else if (strcmp(tokens[0], "getcwd") == 0) {
            displayCWD();

        /* Change directory */
        } else if (strcmp(tokens[0], "cd") == 0) {
            // Ensure max of 1 argument
            if (n > 2) {red(); printf("[Error] "); colourReset(); printf("\"cd\" only accepts zero or one arguments. Try calling \"cd\" or \"cd <dir>\"\n"); return;}
            cd(tokens[1]);

        /* Not a command that we have defined, try to execute it as a system command */
        } else {
            /* Fork a child process, with help from Operating Systems and Concepts, 9th Edition, Page 118 */
            id_t pid = fork(); /* Process ID */

            /* Something has went wrong with the new process */
            if (pid < 0) {
                red(); printf("[Error] "); colourReset();
                printf("Error spawning child process...\n");

            /* Child process */
            } else if (pid == 0) {

                /* Try to execute the external command. We pass in the command (The first token), then pass in the args
                 *
                 * execvp takes into account the $PATH environment variable and looks for the command
                 * there.
                 *
                 * If a command starts with a /, then the PATH is ignored and instead the file at the specified path
                 * is executed instead. e.g. /usr/lib/python3 myScript.py
                 *
                 * Returns -1 on error, in which case we can assume that the command was not found or there was an
                 * error with the command. execvp will set errno to indicate the error, but will not return the error
                 * that was encountered.
                 */
                if (execvp(tokens[0], tokens) == -1) { /* Execute command, with arguments. Returns -1 on error */
                    red(); printf("[Error] "); colourReset();
                    printf("That command was not found: %s\n", tokens[0]);
                }

                exit(0); /* Return to parent */

            } else { /* Parent Process */
                wait(NULL); /* Wait for child process to finish */
            }
        }
}

/**
 * Function: startShell
 * --------------------
 * Handles startup processes for the shell:
 *  - Stores the PATH & HOME environmental variables so we can restore when exiting program
 *  - Navigate to users' home directory
 *  - Displays a welcome message
 */
 void startShell() {
     originalPATH = getPath();
     originalHOME = getHome();

     system("clear"); // Clear terminal

     cd(NULL); /* Navigate to users' home directory, NULL specifies home dir */

     yellow();
     printf("=======================\n"
            "Welcome to Simple Shell\n"
            "=======================\n");
     colourReset();
 }

 /**
 * Function setPath
 * ----------------
 * Sets the enviromental variable PATH to newPath
 * @param newPath: String for the new directory to be added to path
 */
 void setPath(char *newPath) {
     if (newPath == NULL) {
         red(); printf("[Error] "); colourReset();
         printf("You must specify a directory!\n");
         return;
     }

     /* Check if path exists on system, can we read from it? */
     if(access(newPath, R_OK) != 0) {
         red(); printf("[Error] "); colourReset();
         printf("Directory \"%s\" doesn't exist, or you do not have read access.\n", newPath);
         return;
     }

     setenv("PATH", newPath, 1);
     blue(); printf("[Info] "); colourReset();
     printf("PATH has been updated to: %s\n", getPath());
 }

/**
  * Function addPath
  * ----------------
  * Appends a directory to the system PATH
  * Checks that the directory does not already exist in path, if it does then the directory is not added
  *
  * @param *newPath: String for the new directory to be added to the path
  */
 void addPath(char *newPath){
     /* Check a path has been passed in */
     if (newPath == NULL) {
         red(); printf("[Error] "); colourReset();
         printf("You must specify a path\n");

         return;
     }

     printf("Adding: %s to path\n", newPath);

     /* Check if path exists on system, can we read from it? */
     if(access(newPath, R_OK) != 0) {
         yellow(); printf("[Warning] "); colourReset();
         printf("Path \"%s\" doesn't exist, or you do not have read access - Adding anyway.\n", newPath);
     }

     /* Remove / from end of path if it exists */
     if (newPath[strlen(newPath)-1] == '/' && strlen(newPath) > 1) {
         newPath[strlen(newPath)-1] = 0;
     }

     /* Check if the new path already exists in path.
      * The idea here is to add a colon to either end of the PATH variable, i.e. :PATH:, and newPath, i.e. :newPath:
      * and then check if :newPath: exists in :PATH:
      * If it does exist, then tell user this is the case, otherwise add the new path
      */

     /* Allocate memory for the current PATH plus space for two characters ":" */
     char pathCompare[strlen(getPath()) + 2];
     strcpy(pathCompare, ":");
     strcpy(pathCompare, getPath());
     strcat(pathCompare, ":");

     /* Allocate memory for the new PATH variable plus space for two characters ":" */
     char newPathCompare[strlen(newPath) + 2];
     strcpy(newPathCompare, ":");
     strcpy(newPathCompare, newPath);
     strcat(newPathCompare, ":");

     /* Perform comparison, returns pointer if newPath found in PATH */
     if(strstr(pathCompare, newPathCompare) != NULL) {
         yellow(); printf("[Warning] "); colourReset();
         printf("%s already exists in PATH\n", newPath);
         return;
     }

     /* Append newPath to the current PATH, the result should be "PATH:newPath"
      * We need a buffer with enough space to store this, copy & concatenate the PATH, :, and newPath together
      * then set the new path using setenv.
      */
     char *buffer = malloc(strlen(getPath()) + strlen(newPath) + 1);

     /* Concatenate the new path onto the PATH variable */
     strcpy(buffer, getPath());
     strcat(buffer, ":");
     strcat(buffer, newPath);

     /* Set the new PATH Variable */
     setenv("PATH", buffer, 1);

     /* Display the new PATH */
     blue(); printf("[Info] "); colourReset();
     printf("Path has been updated to: %s\n",  getPath());
 }

 /**
  * Function getPath
  * ----------------
  * @return the current environmental path as a string (Char pointer)
  */
 char *getPath() {
     return getenv("PATH");
 }

 /**
  * Function displayPath
  * --------------------
  * Display the current path
  */
 void displayPath() {
     blue(); printf("[Info] "); colourReset();
     printf("Current path is: %s\n", getPath());
 }

 /**
  * Function sethome
  * ----------------
  * @param dir The new home directory
  */
 void setHome(char *dir) {
     if (dir == NULL) {
         red(); printf("[Error] "); colourReset();
         printf("You must specify a directory!\n");
         return;
     }

     /* Check if path exists on system, can we read from it? */
     if(access(dir, R_OK) != 0) {
         red(); printf("[Error] "); colourReset();
         printf("Directory \"%s\" doesn't exist, or you do not have read access.\n", dir);

         return;
     }

     setenv("HOME", dir, 1);
     blue(); printf("[Info] "); colourReset();
     printf("Home directory has been updated to: %s\n", getHome());
 }

 /**
  * Function getHome
  * ----------------
  * @return the current environmental home directory as a string (Char pointer)
  */
 char *getHome() {
     return getenv("HOME");
 }

 /**
 * Function displayHome
 * --------------------
 * Display the users home directory
 */
 void displayHome() {
     blue(); printf("[Info] "); colourReset();
     printf("Current home directory is: %s\n", getHome());
 }

 /**
 * Function printCwd
 * -----------------
 * @return the current working directory
 * MAX_PATH defined as maximum length of filepath we can display
 */
 char *printCwd() {
     char cwd[MAX_PATH];
     return getcwd(cwd, MAX_PATH);
 }

 /**
  * Function displayCWD
  * -------------------
  * @return Display the current working directory
  */
 void displayCWD() {
     blue(); printf("[Info] "); colourReset();
     printf("Current working directory is: %s\n", printCwd());
 }

 /**
  * Function cd
  * -----------
  * Change the current working directory to filepath
  *
  * If filepath empty, "~" or "~/", go to users' home directory
  * Otherwise, check valid directory and go to that directory, otherwise display error message from errno
  *
  * @param *filepath: new directory (Note, this could also be ../ or ./)
  */
 void cd(char *filepath) {

     /* No filepath specified, go to users' home directory */
     if (filepath == NULL) {
         chdir(getHome());

     /* User has typed in a directory that is relative to their home directory, such as "cd ~/Documents"
      * Decide if we should go to their home directory (e.g. either "~" or "~/")
      * or if we should go to a directory in their home directory, such as "~/Documents"
      * Remove the leading tilda, then construct an absolute path for the new directory getHome()/Documents (in this
      * example) and then return a recursive call to the cd function. This way we avoid repeating the same code to
      * actually change the directory!
      */
     } else if (filepath[0] == '~') {
         /* user has typed "cd ~/" or "~", go to their home directory */
         if (strcmp(filepath, "~/") == 0 || strcmp(filepath, "~") == 0) {
             return cd(NULL);
         }

         /* Remove the tilda (~) from the filepath by pointing filepath to second char in filepath */
         filepath = &filepath[1];

         /* We will concatenate the users' home dir and new filepath */
         char *home = malloc(MAX_PATH);

         strcpy(home, getHome()); /* Copy the users' home directory */
         strcat(home, filepath); /* Concatenate the target directory relative to home directory */

         return cd(home); /* Return recursive call to go to this directory */

     /* Handle the case of "cd .", which shouldn't do anything */
     } else if (filepath[0] == '.' && strlen(filepath) == 1) {
         return;

     /* Change to this directory */
     } else {
         /* Try to open the path passed in by the user */
         if (opendir(filepath) == NULL) { /* Failed to open, display error from errno and return */
             perror(filepath);
             red(); printf("[Error] "); colourReset();
             printf("Please check %s exists and you have access\n", filepath);
             return;
         }

         /* Navigate to the path */
         chdir(filepath);
     }
 }

/**
 * Function closeShell
 * ----------------------
 * Restore original PATH and HOME, this was stored in the startShell() function
 * Display closing message to user
 * Exit program
 */
void closeShell() {
     setenv("PATH", originalPATH, 1); /* Restore the original PATH */
     setenv("HOME", originalHOME, 1); /* Restore the original HOME */
     cd(NULL); /* Navigate home */

     blue(); printf("[Info] "); colourReset();
     printf("Exiting shell... Goodbye!\n"); /* Closing message */
     exit(0); /* End program */
 }