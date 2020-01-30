 /*
    CS210 - Semester 2 - Simple Shell
    Authors: Shaun Greer, Callum Inglis, Mhari McGill, Niall Mcguire, Douglas Wheeler

    Assumptions:
        - Each command (line) is at most 512 characters long (As per the spec)
        - There is a maximum number of tokens that can be used in an input, as the array of tIndex commands is static in size. This is set to 50 tokens (As per the spec)

    Important Info:
        - Ctrl+D will invoke EOF, EOF will be interpreted as NULL when using fgets(). Therefore to detect Ctrl+D we must check if fgets() == NULL
            It is also worth noting that if Ctrl+D is pressed twice mid-line, then the input stream will be closed without a \n character at the end,
            so we must check for this case, and if required exit the program

    Stage 1 - Prompt user, and read and parse user input, exit shell and initialise the working directory (10 Marks)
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

#include <ctype.h> /* isDigit */

#include "main.h"

int main(int argc, char const *argv[]) {

    char command[MAX_COMMAND_LENGTH]; // Input Buffer, command as entered by the user
    int tIndex; // Token Index
    char *tokens[T_MAX]; // Array of input tokens (Individual commands)

    char history[MAX_HISTORY][MAX_COMMAND_LENGTH]; // Array to store last 20 commands
    int hIndex = 0; // Index of next command in history
    int cInHistory = 0; // Number of commands in history

    startShell(); // Initialise shell

    for (;;) {
        /* Display a prompt to the user, including the current working directory */
        char cwd[MAX_PATH];
        printf("%s%s", getcwd(cwd, MAX_PATH), PROMPT);

        // Read user input
        if (fgets(command, MAX_COMMAND_LENGTH, stdin) != NULL) {
            /*
             * Ensure the command entered does not exceed the maximum character length, as defined in MAX_COMMAND_LENGTH
             * Normally, fgets will append \n character at end of input, if this is missing, then the input was too long
             * so we alert the user then clear the input buffer and go around again.
             *
             * Also handle the Ctrl+D mid-line. If Ctrl+D is pressed mid line (Twice), then the input buffer will not
             * contain the \n at the end
             */
            if (command[strlen(command)-1] != '\n' && strlen(command) > MAX_COMMAND_LENGTH - 2) {
                printf("Input too long. The maximum command length is %i, please try again.\n\n", MAX_COMMAND_LENGTH - 2);
                clearBuffer(command); /* Clear the input buffer before we ask for the next input */
                continue; // Can't execute this command, so we will start again

            /* \n is missing, but the line is of a valid length, that means Ctrl+D has been pressed, exit */
            } else if (command[strlen(command)-1] != '\n') {
                printf("\n");
                closeShell();
            }

            /* Is this a history command, i.e. !<no>, !!, !-<no> ? */
            int r = isHistory(command, hIndex);

            /* isHistory returns >= 0 then history invocation, returns the index of the command to be re-run
             * this index relates to the history[] array.
             * copy whatever is in history[r] into command, and then carry on as normal, but instead of processing what
             * the user entered, run the history call instead.
             */
            if (r >= 0) {
                strcpy(command, history[r]);
                if (strtok(history[r], "\n") != NULL) {
                    printf("%s\n", strtok(history[r], "\n"));
                } else {
                    printf("[ERROR] Invalid history call. Please use \"history\" to view commands currently saved in shell history\n");
                    continue;
                }

            /* Invalid format, an error will have been displayed by isHistory function already */
            } else if (r == -2) {
                continue;

            /* Otherwise just treat it as a normal command
             * Add this command to the history.
             * Take a copy of the command as entered by the user so we have an un-edited/un-tampered version to store
             * and increment the number of commands stored
             */
            } else {
                /* Command empty, don't continue */
                if (strtok(command, "\n") == NULL) {
                    continue;
                }
                strcpy(history[hIndex], command);
                hIndex = (hIndex + 1) % (MAX_HISTORY); // Increment index for the next command
            }


            /* Parse user input */
            tIndex = parseInput(command, tIndex, tokens);

            /* Ensure at least one token entered, if not, loop around again */
            if (tIndex == 0)
                continue;

            /* Display each token */
            // displayTokens(tIndex, tokens); // Testing for stage 1

            /* Process each of the tokens entered by the user */
            processCommand(tIndex, tokens, history, hIndex);

        /* EOF, End program. Also handles Ctrl+D */
        } else {
            printf("\n");
            closeShell();
        }
    }
}

/*
 * Function clearBuffer
 * --------------------
 * Clears the input buffer so that on the next read the stream is clear
 * While there's still characters to read, indicated by command not containing \n as it's last character,
 * read the next chunk of input.
 * Only stop when we see a \n at the end of command, or fgets returns null on the input stream
 *
 * command[]: the users original input
 */
void clearBuffer(char command[]) {
    while (command[strlen(command)-1] != '\n')
        if (fgets(command,MAX_COMMAND_LENGTH,stdin) == NULL)
            break;
}

/*
 * Function parseInput
 * -------------------
 * Takes the command entered by the user and splits it up, based on DELIMITERS into individual commands, stored in
 * *tokens[].
 * We also perform a check to see if we've exceeded the size of the tokens array, if we have, then display a message to
 * the user and stop parsing any more commands. The program will continue, however it will only consider the first T_MAX
 * tokens that the user entered
 *
 * command[]: the users original input
 * tIndex: Number of tokens (commands) entered
 * *tokens[]: Array of tokens (commands) entered by the user, to be filled by this function
 *
 * returns: the number of tokens entered by the user
 *          *tokens[] is passed by reference so the array will be updated without having to pass anything back
 */
int parseInput(char command[], int tIndex, char *tokens[]) {

    tIndex = 0; // Initialise token index
    tokens[tIndex] = strtok(command, DELIMITERS); // Take the first token from input

    while(tokens[tIndex] != NULL) { // The last token will be NULL, keep reading tokens until we get to the last one
        tIndex++; // Increment number of tokens

        // There are now more tokens than we have space for
        if (tIndex > T_MAX) {
            printf("There are more tokens than there is space to store them. Considering the first %i tokens only.\n", T_MAX + 1);
            break;
        }

        tokens[tIndex] = strtok(NULL, DELIMITERS); // Take next token from the input and add to tokens array
    }
    return tIndex;
}

/*
 * Function displayTokens
 * ----------------------
 * Display each token, surrounded by "", as per "Stage 1: Testing" in the spec
 *
 * tIndex:Number of tokens (commands) entered
 * *tokens[]: Array of tokens (commands) entered by the user
 */
void displayTokens(int tIndex, char *tokens[]) {
    for (int i = 0; i < tIndex; i++)
        printf("  \"%s\"\n", tokens[i]);
}

/*
 * Function: processCommand
 * ------------------------
 * Loops though all tokens (commands) entered by the user
 * Decides what action is to be taken for each command, then performs that action. e.g. exit
 *
 * If command not defined by us here, then we will fork and execute it as a system command
 *
 * n: Number of tokens (commands) entered
 * *tokens[]: Array of tokens (commands) entered by the user
 */
 void processCommand(int n, char *tokens[], char history[][MAX_COMMAND_LENGTH], int hIndex) {

        if (strcmp(tokens[0], "exit") == 0) {
            closeShell();

        } else if (strcmp(tokens[0], "setPath") == 0) {
            setPath(tokens[1]);

        } else if (strcmp(tokens[0], "getPath") == 0) {
            printf("Current path is: %s\n", getPath());

        } else if (strcmp(tokens[0], "cd") == 0) {
            cd(tokens[1]);

        } else if (strcmp(tokens[0], "history") == 0) {
            dispHistory(hIndex, history);

        } else {
            /* Fork a child process, with help from Operating Systems and Concepts, 9th Edition, Page 118 */
            id_t pid = fork(); // Process ID

            if (pid < 0) { /* Something has went wrong with the new process */
                printf("[ERROR] Error spawning child process...");

            } else if (pid == 0) { /* Child process */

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
                if (execvp(tokens[0], tokens) == -1) { // Execute command, with arguments. Returns -1 on error
                    printf("[ERROR] That command was not found: %s\n", tokens[0]);
                }

                exit(0); /* Return to parent */

            } else { /* Parent Process */
                wait(NULL); /* Wait for child process to finish */
            }
        }
}

/*
 * Function: startShell
 * --------------------
 * Handles startup processes for the shell:
 *  - Stores the PATH variable at program startup
 *  - Stores the HOME variable
 *  - Navigate to users' home directory
 *  - Displays a welcome message
 */
 void startShell() {
     originalPATH = getPath();
     originalHOME = getenv("HOME");

     cd(NULL); // Navigate to users' home directory

     printf("Welcome to Simple Shell\n"
            "=======================\n");
 }

 /*
  * Function setPath
  * ----------------
  * Adds a directory to the system PATH
  * Checks that the directory does not already exist in path, if it does then the directory is not added
  *
  * *newPath: Char pointer for the new directory to be added to the path
  */
 void setPath(char *newPath){

     /* Check if path exists on system (and doesn't begin with "."), can we read from it? */
     if(access(newPath, R_OK) != 0 || newPath[0] == '.') {
         printf("[ERROR] Path \"%s\" doesn't exist, or you do not have read access.\n", newPath);
         return;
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
     char *pathCompare = malloc(strlen(getPath()) + 2);
     strcpy(pathCompare, ":");
     strcat(pathCompare, getPath());
     strcat(pathCompare, ":");

     /* Allocate memory for the new PATH variable plus space for two characters ":" */
     char *newPathCompare = malloc(strlen(newPath) + 2);
     strcpy(newPathCompare, ":");
     strcat(newPathCompare, newPath);
     strcat(newPathCompare, ":");

     /* Perform comparison, returns pointer if newPath found in PATH */
     if(strstr(pathCompare, newPathCompare) != NULL) {
         printf("[ERROR] %s already exists in PATH\n", newPath);
         return;
     }

     /* Append newPath to the current PATH, the result should be "PATH:newPath"
      * We need a buffer with enough space to store this, copy & concatenate the PATH, :, and newPath together
      * then set the new path using setenv.
      */
     char *buffer = malloc(strlen(getPath() + strlen(newPath) + 1));

     /* Concatenate the new path onto the PATH variable */
     strcpy(buffer, getPath());
     strcat(buffer, ":");
     strcat(buffer, newPath);

     /* Set the new PATH Variable */
     setenv("PATH", buffer, 1);

     /* Display the new PATH */
     printf("Path has been updated to: %s\n",  getPath()); // Debug
 }

 /* Function getPath
  * ----------------
  * Return the current environmental path
  */
 char *getPath() {
     return getenv("PATH");
 }

 /* Function cd
  * -----------
  * Change the current working directory to filepath
  *
  * If filepath empty, go to users home directory
  * Otherwise, check valid directory and go to that directory, otherwise display error message from errno
  *
  * *filepath: new directory (Note, this could also be ../ or ./)
  */
 void cd(char *filepath) {

     /* No filepath specified, go to users' home directory */
     if (filepath == NULL) {
         chdir(originalHOME);

     /* User has typed in a directory that is relative to their home directory, such as "cd ~/Documents"
      * Decide if we should go to their home directory (e.g. either "~" or "~/")
      * or if we should go to a directory in their home directory, such as "~/Documents"
      * Remove the leading tilda, then construct an absolute path for the new directory OriginalHOME/Documents (in this
      * example) and then return a recursive call to the cd function. This way we avoid repeating the same code to
      * actually change the directory!
      */
     } else if (filepath[0] == '~') {
         /* user has typed "cd ~/", go to their home directory */
         if (strcmp(filepath, "~/") == 0 || strcmp(filepath, "~") == 0) {
             return cd(NULL);
         }

         /* Remove the tilda (~) from the filepath by changing pointer */
         filepath = &filepath[1];

         /* We will concatenate the users' home dir and new filepath */
         char *home = malloc(sizeof(originalHOME) + sizeof(filepath));

         strcpy(home, originalHOME); // Copy the users' home directory
         strcat(home, filepath); // Concatenate the target directory relative to home directory

         return cd(home); // Return recursive call to go to this directory

     /* Handle the case of "cd .", which shouldn't do anything */
     } else if (filepath[0] == '.' && strlen(filepath) == 1) {
         return;

     /* Change to this directory */
     } else {
         /* Try to open the path passed in by the user */
         if (opendir(filepath) == NULL) { // Failed to open, display error from errno and return
             perror("Error");
             return;
         }

         /* Navigate to the path */
         chdir(filepath);
     }
 }

 /* Function printCwd
  * -----------------
  * Returns the current working directory
  * MAX_PATH defined as maximum length of filepath we can display
  */
 char *printCwd() {
     char cwd[MAX_PATH];
     return getcwd(cwd, MAX_PATH);
 }

/*
 * Function closeShell
 * ----------------------
 * Restore original PATH, this was stored in the startShell() function
 * Display closing message to user
 * Exit program
 */
void closeShell(){
    setenv("PATH", originalPATH, 1); /* Restore the original path */
    printf("Exiting shell...\n"); /* Closing message */
    exit(0); /* End program */
}

/* Function isHistory
 * ------------------
 * Is the command that was just entered a history command?
 *
 * Return:   -1 = Not a history invocation
 *           -2 = Invalid command
 *
 *           Otherwise returns the index of the command to be run, i.e. 0-19
 *
 */
int isHistory(char *command, int hIndex) {
    if (command[0] == '!') {
        int commandNum;

        if (command[1] == '!') { // !!
            commandNum = (hIndex - 1) % MAX_HISTORY;

        } else if (command[1] == '-' && strlen(command) > 3) { // !-<no>
            char *c = &command[2]; // Take off the first 2 characters of command (!-)
            int minus = 0; // Number of steps back to take

            /* Go through rest of !- command and store all of the numbers */
            while (*c) {
                if (isdigit(*c)) {
                    minus = minus * 10; // Move all digits left 1 place, i.e. make 1 into 10
                    minus += strtol(c, &c, 10); // Add on the most recent number found

                } else {
                    printf("[ERROR] That command was not found: %s"
                           "  It looks as though you've tried to enter an invalid number", command);
                    return -2;
                }

                c++; // Move onto next character
            }

            return (hIndex - minus) % MAX_HISTORY;

        } else if (strlen(command) > 2){ // !<no>
            char *c = &command[1]; // Take off the first 2 characters of command (!-)
            int minus = 0; // Number of steps back to take

            /* Go through rest of !- command and store all of the numbers */
            while (*c) {
                if (isdigit(*c)) {
                    minus = minus * 10; // Move all digits left 1 place, i.e. make 1 into 10
                    minus += strtol(c, &c, 10); // Add on the most recent number found

                } else {
                    printf("[ERROR] That command was not found: %s"
                           "  It looks as though you've tried to enter an invalid number\n", command);
                    return -2;
                }

                c++; // Move onto next character
            }

            if (minus >= 0 && minus <= MAX_HISTORY) {
                return minus;
            } else {
                printf("[ERROR] That command was not found: %s"
                       "  Please enter a number between 0 and %d\n", command, MAX_HISTORY);
                return -2;
            }

        } else { // Invalid
            printf("[ERROR] That command was not found: %s"
                   "  Perhaps you meant to pass in a history number? e.g. !<no>\n", command);
            return -2;
        }

        return commandNum; // Return the history command number

    } else {
        return -1;
    }
}

/* Function DisplayHistory
 * -----------------------
 * Display the last MAX_HISTORY commands that the user has entered, along with their reference number
 * The user can then enter !<num> where <num> in the reference number to re-run the command
 *
 * hIndex: The index of the next command in history array
 * history[][]: The array of previous commands entered by the user
 */
void dispHistory(int hIndex, char history[][MAX_COMMAND_LENGTH]) {
    printf(" = Command History =\n");

    int start = hIndex; // hIndex points to the next element in the array
    int c = 0; // Count the number of tokens that we have displayed

    while (c < MAX_HISTORY) { // Stop when we have displayed the max number of items that could be in history
        /* If there is a command, then display it */
        if (strtok(history[start], "\n") != NULL) {
            printf(" \\ [%i]: %s\n", start, strtok(history[start], "\n"));
        }

        /* Increment the index we are now looking at
         * Increment the number of commands checked
         */
        start = (start + 1) % MAX_HISTORY;
        c++;
    }
}