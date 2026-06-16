#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <unistd.h> 
#include <sys/stat.h>

#include "shellmemory.h"
#include "shell.h"
#include "log.h"

#define MAX_FILE_NAME 100
#define MAX_NBR_ENTRIES_IN_DIR 1000


int MAX_ARGS_SIZE = 3;

int badcommand() {
    printf("Unknown Command\n");
    return 1; 
}

// For source command only
int badcommandFileDoesNotExist() {
    printf("Bad command: File not found\n");
    return 3;
}

int help();
int quit();
int set(char *var, char *value);
int print(char *var);
int source(char *script);
int badcommandFileDoesNotExist();
int echo(char *string);
int touch(char *fileName);
int ls();
int cd(char *dir);
int my_mkdir(char *dir);


// Interpret commands and their arguments
int interpreter(char *command_args[], int args_size) { 
    int i;

    // no command or too many arguments
    if (args_size < 1 || args_size > MAX_ARGS_SIZE) {
        return badcommand();
    }

    for (i = 0; i < args_size; i++) {   // terminate args at newlines
        command_args[i][strcspn(command_args[i], "\r\n")] = 0; 
    }

    if (strcmp(command_args[0], "help") == 0) {
        //help
        if (args_size != 1)
            return badcommand();
        return help();

    } else if (strcmp(command_args[0], "quit") == 0) {
        //quit
        if (args_size != 1)
            return badcommand();
        return quit();

    } else if (strcmp(command_args[0], "set") == 0) {
        //set
        if (args_size != 3)
            return badcommand();
        return set(command_args[1], command_args[2]);

    } else if (strcmp(command_args[0], "print") == 0) {
        if (args_size != 2)
            return badcommand();
        return print(command_args[1]);

    } else if (strcmp(command_args[0], "source") == 0) {
        if (args_size != 2)
            return badcommand();
        return source(command_args[1]);
 
    } else if (strcmp(command_args[0], "echo") == 0) {
        if (args_size != 2) {
            return badcommand();
        }
        return echo(command_args[1]);

    } else if (strcmp(command_args[0], "touch") == 0) {
        if (args_size != 2) { // touch just needs 1 arg
            return badcommand();
        }
        return touch(command_args[1]);
    }
    else if (strcmp(command_args[0], "ls") == 0) {
        if (args_size != 1) { //ls has no arguments 
            return badcommand();
        }
        return ls();
    }
    else if (strcmp(command_args[0], "cd") == 0) {
        if (args_size != 2) { // cd just needs 1 arg
            return badcommand();
        }
        return cd(command_args[1]);
    }

    else if (strcmp(command_args[0], "my_mkdir") == 0) {
        if (args_size != 2) { // mkdir just needs 1 arg
            return badcommand();
        }
        return my_mkdir(command_args[1]);
    }

    else
        return badcommand();
}

/**
 * Takes string as input. If string starts with '$', treat it as a variable
 * and print its value from memory. Otherwise, print the string as is.
 * Returns 0 on success.
 */
int echo(char *string) {
    if (string[0] == '$') { // check if input is a variable
      char *varName = string + 1; // strip starting $
      if (mem_get_value(varName).exists) { 
            printf("%s\n", mem_get_value(varName).value);
            return 0;
        } else {
            printf("\n");
            return 1; // indicate error if variable not found
      }
    }
    printf("%s\n", string);
    return 0;
}

/**
 * Takes a single filename as input and creates an empty file with that name if it doesn't already exist. 
 * Else, it updates the file's last modified timestamp and does not delete its contents.
 * Returns 0 on success, 1 on failure 
 */

int touch(char *fileName){

    if (fileName == NULL ) { // check for null pointer
        return 1;
    }

    if( ((strlen(fileName) > MAX_FILE_NAME)) || (strlen(fileName) == 0)){ // check for fileName with valid length
        return 1;
    }

    FILE *fp = fopen(fileName, "a");
    if (fp == NULL ) { // check if file was opened successfully
        return 1;
    }

    fclose(fp); //always fclose after fope
    return 0;
}

/**
 * Sorting algorithm for ls command
 * Returns -1 if name1 should come before name2, 1 if name2 should come before name1 and 0 if they are equal
 */
int rulesForSorting( char *name1,  char *name2) {
    unsigned char firstCharName1 = (unsigned char) name1[0];
    unsigned char firstCharName2 = (unsigned char) name2[0];

    int categoryName1, categoryName2;

//Categorize first character of both names
    if(isdigit(firstCharName1)) {
        categoryName1 = 1; 
    } else if (isalpha(firstCharName1)) {
        categoryName1 = 2; 
    } else {
        categoryName1 = 3; 
    }
    
    if(isdigit(firstCharName2)) {
        categoryName2 = 1; 
    } else if (isalpha(firstCharName2)) {
        categoryName2 = 2; 
    } else {
        categoryName2 = 3; 
    }

    //Smaller category number comes first
    if (categoryName1 != categoryName2) {
        if (categoryName1 < categoryName2) {
            return -1; 
        } else {
            return 1; 
        }
    }

        //If both names start with letter so check upper or lower sorting
    if (categoryName1 == 1) { 
        char upperName1 = toupper(firstCharName1);
        char upperName2 = toupper(firstCharName2);
            
        //Different first letter 
        if (upperName1 != upperName2) {
            if (upperName1 < upperName2) {
                 return -1; 
            } else {
                return 1; 
            }
        }

         if(firstCharName1 != firstCharName2) { //Same letter but different case
            if (isupper(firstCharName1) && islower(firstCharName2)){
                return -1; 
            }
            if (isupper(firstCharName2) && islower(firstCharName1)){
               return 1; 
             }
         } 
    }

    return strcmp(name1, name2); 
    
}
/**
 * ls does not take any arguments. Else will return "Unknown Command" by default 
 * Each file or follder name is copied with malloc to a list of strings
 * The list is sorted according to the rulesForSorting function + bubble sort
 * Returns 0 on success, 1 on failure
 */
int ls(){
    DIR *directory;
    struct dirent *fileOrFolderEntry;
    int countFiles = 0;
    char *entryNames[MAX_NBR_ENTRIES_IN_DIR];

    directory = opendir(".");
    if (directory == NULL) {
        return 1;
    }

    while( (fileOrFolderEntry = readdir(directory))!= NULL) {

        if (countFiles >= MAX_NBR_ENTRIES_IN_DIR) { //limit current directory to 1000 entries
            break; 
        }


        entryNames[countFiles] = malloc(strlen((*fileOrFolderEntry).d_name) + 1);
        if( entryNames[countFiles] == NULL) { //check if malloc worked 
            closedir(directory);
            return 1;
        }

        strcpy(entryNames[countFiles], (*fileOrFolderEntry).d_name);
        countFiles++;
    }
    closedir(directory);

    
    for (int i = 0; i < countFiles - 1; i++) {
        for (int j = 0; j < countFiles - i - 1; j++) {
            if ( rulesForSorting(entryNames[j], entryNames[j + 1]) > 0) {
                char *temp = entryNames[j];
                entryNames[j] = entryNames[j + 1];
                entryNames[j + 1] = temp;
            }
            
    }
}


    for (int i = 0; i < countFiles; i++) {
        printf("%s\n", entryNames[i]);
    }


    return 0;
}

/**
 * cd takes 1 argument. Checks if directory name is non-null, empty string, is alphameric and exists in current directory
 * Prints "Bad command: my_cd" only if directory does not exist in current directory (ambiguous in instructions if it should print that sentence in every failure case or just if directory does not exist in curr dir)
 * Returns 0 on success, 1 on failure
 */
int cd(char *directory){
    if (directory == NULL || directory[0] == '\0'){ // fail on pointer or empty string
        return 1;
    }

    // Check if directory is only letters and/or nbrs (aka alphanumeric)
    for (int i = 0; directory[i] != '\0'; i++){
        if (!isalnum((unsigned char)directory[i])){
            return 1;
        }
    }

    //Printing 'Bad command: my_cd' if directiory does not exist in curr directory
    if (chdir(directory) != 0){
        printf("Bad command: my_cd\n");
        return 1;
    }

    return 0;
}

/**
 * my_mkdir takes 1 argument. 
 * Case 1: argument starts with a '$' (is a variable). Check if variable exists in memory and if its value is a single alphanumeric token (no spaces). If so, create directory with that name
 * Case 2: argument is a directory name. Check if its a single alphanumeric token (no spaces). If so, create directory with that name
 * Note for Case 2: not including "Bad command: my_mkdir" print statement in failure cases since instructions do not specify it for this case 
 * In all other failure cases, return 1 (mkdir f)
 * Returns 0 on success, 1 on failure
 */
int my_mkdir(char *directory){
    if (directory == NULL || directory[0] == '\0'){ // fail on pointer or empty string
        return 1;
    }

    //Case 1: my_mkdir $var
    if (directory[0] == '$') { // check if input is a variable
      char *varName = directory + 1; // strip starting $
      if (mem_get_value(varName).exists) { 
        //Check if its single alphanumeric token (no spaces)
            char *value = mem_get_value(varName).value;
            int strlength = strlen(value);
            if (strlength == 0) { 
                printf("Bad command: my_mkdir\n");
                return 1;
            } 
            for (int i = 0; value[i] != '\0'; i++){
                if (!isalnum((unsigned char)value[i])){
                    printf("Bad command: my_mkdir\n");
                    return 1;
                }
            }

            //Create directory since var exists and single alphanumeric token

            if (mkdir(value, 0777) != 0) { //mkdir failed 
                return 1; 
            }
            
            return 0; //Directory created successfully
         }

         //Var does not exist in memory
         else {
            printf("Bad command: my_mkdir\n");
            return 1; 
         }

    }

    //Case 2: my_mkdir dirname
    int strlength = strlen(directory);
    if (strlength == 0) { 
        return 1;
    }
    for (int i = 0; directory[i] != '\0'; i++){
         if (!isalnum((unsigned char)directory[i])){
            return 1;
        }
    }

    if (mkdir(directory, 0777) != 0) { //mkdir failed 
        return 1; 
    }
    return 0; //Directory created successfully

}

int help() {

    // note the literal tab characters here for alignment
    char help_string[] = "COMMAND			DESCRIPTION\n \
help			Displays all the commands\n \
quit			Exits / terminates the shell with “Bye!”\n \
set VAR STRING		Assigns a value to shell memory\n \
print VAR		Displays the STRING assigned to VAR\n \
source SCRIPT.TXT	Executes the file SCRIPT.TXT\n ";
    printf("%s\n", help_string);
    return 0;
}

int quit() {
    printf("Bye!\n");
    exit(0);
}

int set(char *var, char *value) {
    // Challenge: allow setting VAR to the rest of the input line,
    // possibly including spaces.

    // Hint: Since "value" might contain multiple tokens, you'll need to loop
    // through them, concatenate each token to the buffer, and handle spacing
    // appropriately. Investigate how `strcat` works and how you can use it
    // effectively here.

    mem_set_value(var, value);
    return 0;
}


int print(char *var) {
    printf("%s\n", mem_get_value(var).value);
    return 0;
}

int source(char *script) {
    int errCode = 0;
    char line[MAX_USER_INPUT];
    FILE *p = fopen(script, "rt");      // the program is in a file

    if (p == NULL) {
        return badcommandFileDoesNotExist();
    }

    fgets(line, MAX_USER_INPUT - 1, p);
    while (1) {
        errCode = parseInput(line);     // which calls interpreter()
        memset(line, 0, sizeof(line));

        if (feof(p)) {
            break;
        }
        fgets(line, MAX_USER_INPUT - 1, p);
    }

    fclose(p);

    return errCode;
}
