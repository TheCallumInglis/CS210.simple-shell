#define PROMPT "$ " /* Prompt shown to the user */
#define MAX_COMMAND_LENGTH 514 /* Taken from the specification. Maximum length (in terms of characters) of any command. + 2 characters to account for \n and EOF when using fgets [514] */
#define T_MAX 50 /* Maximum number of tokens that can be stored per command, from the spec [50 when including 0] */
#define DELIMITERS " \t|><&;\n" /* Tokens as taken from the spec, addition of \n as well */
#define MAX_PATH 4096 /* Max size of the CWD - Standard max length for UNIX systems */
#define MAX_HISTORY 21 /* Max number of commands to store in the history. 21, such that we can start indexing at 1 */

#define MIN(a, b) (((a) < (b)) ? (a) : (b)) /* Return minimum of two numbers */