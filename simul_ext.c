#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "headers.h"

#define COMMAND_LENGTH 100

void PrintBytemaps(EXT_BYTE_MAPS *bytemaps);

//Function that separates operation and arguments
int CheckCommand(char *command, char *operation,
    char *argument1, char *argument2){
    char *token;

    operation[0] = '\0';
    argument1[0] = '\0';
    argument2[0] = '\0';

    token = strtok(command, " \t\n");

    if (token == NULL) {
        return 1;
    }

    strcpy(operation, token);

    token = strtok(NULL, " \t\n");

    if (token != NULL) {
        strcpy(argument1, token);

        token = strtok(NULL, " \t\n");

        if (token != NULL) {
            strcpy(argument2, token);

            token = strtok(NULL, " \t\n");

            if (token != NULL) {
                return 1;
            }
        }
    }

    return 0;
    };

//Function to display superblock information connected to info
void ReadSuperblock(EXT_SIMPLE_SUPERBLOCK *superblock){

    printf("Block size: %u bytes\n", superblock->s_block_size);
    printf("Total inodes: %u\n", superblock->s_inodes_count);
    printf("Free inodes: %u\n", superblock->s_free_inodes_count);
    printf("Total blocks: %u\n", superblock->s_blocks_count);
    printf("Free blocks: %u\n", superblock->s_free_blocks_count);
    printf("First data block: %u\n", superblock->s_first_data_block);

};
//Function to find file in directory and returns inode number
int FindFile(EXT_DIRECTORY_ENTRY *directory,
    EXT_INODE_BLOCK *inode_block,
    char *filename){

    for (int i = 0; i < MAX_FILES; i++) {

        if (directory[i].inode_number != NULL_INODE &&
            strcmp(directory[i].filename, filename) == 0) {

            return directory[i].inode_number;
        }
    }

    return -1;
    }

void ListDirectory(EXT_DIRECTORY_ENTRY *directory,
                   EXT_INODE_BLOCK *inode_block);

//Function to rename file connected to rename
int RenameFile(EXT_DIRECTORY_ENTRY *directory,
    EXT_INODE_BLOCK *inode_block,
    char *old_filename,
    char *new_filename){

    //Check that the original file exists
    if (FindFile(directory, inode_block, old_filename) == -1) {
        printf("Error: File doesn't exists.\n");
        return -1;
    }

    //Check that the new filename isn't taken
    if (FindFile(directory, inode_block, new_filename) != -1) {
        printf("Error: Filename already exists\n");
        return -1;
    }

    //Check that the filename fits
    if (strlen(new_filename) >= MAX_FILENAME_LENGTH) {
        printf("Error: Filename is too long\n");
        return -1;
    }

    //Rename
    for (int i = 0; i < MAX_FILES; i++) {

        if (strcmp(directory[i].filename, old_filename) == 0) {

            strcpy(directory[i].filename, new_filename);

            printf("File renamed successfully\n");
            return 0;
        }
    }

    return -1;

    };


int PrintFile(EXT_DIRECTORY_ENTRY *directory,
    EXT_INODE_BLOCK *inode_block,
    EXT_DATA_BLOCK *memory_data,
    char *filename){
    
    int inode_number = FindFile(directory, inode_block, filename);

    //Check that file exists
    if (inode_number == -1) {
        printf("Error: file doesn't exist\n");
        return -1;
    }

    //Getting inode
    EXT_SIMPLE_INODE *inode =
        &inode_block->inode_list[inode_number];

    unsigned int remaining = inode->file_size;

    //Using file size to display the bytes
    for (int i = 0; i < MAX_INODE_BLOCKS && remaining > 0; i++) {

        unsigned short int block_number = inode->i_block[i];

        if (block_number == NULL_BLOCK) {
            break;
        }

        if (block_number < FIRST_DATA_BLOCK ||
            block_number >= MAX_PARTITION_BLOCKS) {
            printf("Error: invalid data block\n");
            return -1;
        }

        unsigned int bytes_to_print = remaining;

        if (bytes_to_print > BLOCK_SIZE) {
            bytes_to_print = BLOCK_SIZE;
        }

        //fwrite to specify the number of bytes to print
        fwrite(
            memory_data[block_number - FIRST_DATA_BLOCK].data,
            1,
            bytes_to_print,
            stdout
        );

        remaining -= bytes_to_print;
    }

    if (remaining > 0) {
        printf("\nError: File data is incoplete\n");
        return -1;
    }

    printf("\n");
    return 0;

    };

int RemoveFile(EXT_DIRECTORY_ENTRY *directory,
    EXT_INODE_BLOCK *inode_block,
    EXT_BYTE_MAPS *bytemaps,
    EXT_SIMPLE_SUPERBLOCK *superblock,
    char *filename,
    FILE *partition_file){
    
    int inode_number = FindFile(directory, inode_block, filename);
    //Check files exists
    if (inode_number == -1) {
        printf("Error: File doesn't exist\n");
        return -1;
    }

    int directory_position = -1;
    //Directory position
    for (int i = 0; i < MAX_FILES; i++) {

        if (strcmp(directory[i].filename, filename) == 0) {
            directory_position = i;
            break;
        }
    }

    if (directory_position == -1) {
        printf("Error: Directory doesn't exist\n");
        return -1;
    }
    
    //Getting inode
    EXT_SIMPLE_INODE *inode =
        &inode_block->inode_list[inode_number];

    for (int i = 0; i < MAX_INODE_BLOCKS; i++) {

        unsigned short int block_number = inode->i_block[i];

        //Checking for blocks that aren't NULL_BLOCK
        if (block_number != NULL_BLOCK) {

            if (block_number < FIRST_DATA_BLOCK ||
                block_number >= MAX_PARTITION_BLOCKS) {
                printf("Error: Invalid data block\n");
                return -1;
            }

            //Marking as free
            bytemaps->bmap_blocks[block_number] = 0;

            superblock->s_free_blocks_count++;
            //Marking as FFFFH
            inode->i_block[i] = NULL_BLOCK;
        }
    }

    //Updating inode bytemap
    bytemaps->bmap_inodes[inode_number] = 0;

    superblock->s_free_inodes_count++;

    inode->file_size = 0;
    //Empty string for filename
    directory[directory_position].filename[0] = '\0';
    //Marking as FFFFH
    directory[directory_position].inode_number = NULL_INODE;

    printf("File removed successfully\n");

    return 0;
    
    };

int CopyFile(EXT_DIRECTORY_ENTRY *directory,
             EXT_INODE_BLOCK *inodes,
             EXT_BYTE_MAPS *bytemaps,
             EXT_SIMPLE_SUPERBLOCK *superblock,
             EXT_DATA_BLOCK *memory_data,
             char *source_filename,
             char *destination_filename,
             FILE *partition_file);

void SaveInodesAndDirectory(EXT_DIRECTORY_ENTRY *directory,
    EXT_INODE_BLOCK *inode_block,
    FILE *partition_file){

    //inode information in block 2
    fseek(partition_file, 2 * BLOCK_SIZE, SEEK_SET);
    fwrite(inode_block, sizeof(EXT_INODE_BLOCK), 1, partition_file);

    //Directory information in block 3
    fseek(partition_file, 3 * BLOCK_SIZE, SEEK_SET);
    fwrite(directory, sizeof(EXT_DIRECTORY_ENTRY), MAX_FILES,
           partition_file);
    };

void SaveBytemaps(EXT_BYTE_MAPS *bytemaps,
    FILE *partition_file){
    //Allocation info in block 1
    fseek(partition_file, BLOCK_SIZE, SEEK_SET);
    fwrite(bytemaps, sizeof(EXT_BYTE_MAPS), 1, partition_file);
    };

void SaveSuperblock(EXT_SIMPLE_SUPERBLOCK *superblock,
    FILE *partition_file){
    //Superblock in block 0
    fseek(partition_file, 0, SEEK_SET);
    fwrite(superblock, sizeof(EXT_SIMPLE_SUPERBLOCK), 1,
        partition_file);
    };
                    
void SaveData(EXT_DATA_BLOCK *memory_data,
    FILE *partition_file){
    //Data blocks in rest of blocks
    fseek(partition_file, FIRST_DATA_BLOCK * BLOCK_SIZE, SEEK_SET);
    fwrite(memory_data, sizeof(EXT_DATA_BLOCK), MAX_DATA_BLOCKS,
           partition_file);
    };


int main()
{
    char command[COMMAND_LENGTH];
    char operation[COMMAND_LENGTH];
    char argument1[COMMAND_LENGTH];
    char argument2[COMMAND_LENGTH];

    int i, j;
    unsigned long int m;

    EXT_SIMPLE_SUPERBLOCK superblock;
    EXT_BYTE_MAPS bytemaps;
    EXT_INODE_BLOCK inode_block;

    EXT_DIRECTORY_ENTRY directory[MAX_FILES];

    EXT_DATA_BLOCK memory_data[MAX_DATA_BLOCKS];
    EXT_DATA_BLOCK partition_data[MAX_PARTITION_BLOCKS];

    int directory_entry;
    int save_data = 0;

    FILE *partition_file;


    // Read the entire partition file at once
    partition_file = fopen("particion.bin", "r+b");

    // Check if file is being opened correctly (debugging)
    if (partition_file == NULL) {
        printf("Error opening partition.bin\n");
        return 1;
    }

    fread(partition_data, BLOCK_SIZE,
          MAX_PARTITION_BLOCKS, partition_file);


    // Load the structures from the partition
    memcpy(&superblock, &partition_data[0], BLOCK_SIZE);

    memcpy(&directory, &partition_data[3], sizeof(directory));

    memcpy(&bytemaps, &partition_data[1], BLOCK_SIZE);

    memcpy(&inode_block, &partition_data[2], BLOCK_SIZE);

    memcpy(&memory_data, &partition_data[4],
           MAX_DATA_BLOCKS * BLOCK_SIZE);


    // Command processing loop
    for (;;) {

        do {
            printf(">> ");
            fgets(command, COMMAND_LENGTH, stdin);

        } while (CheckCommand(command, operation,
                              argument1, argument2) != 0);

        /*Dir command
        if (strcmp(operation, "dir") == 0) {

            ListDirectory(directory, &inode_block);
            continue;
        }*/

        //Info command
        if (strcmp(operation, "info") == 0) {

            ReadSuperblock(&superblock);
            continue;
        }
        //Rename command
        if (strcmp(operation, "rename") == 0) {

            RenameFile(directory, &inode_block, argument1, argument2);
        }
        //Print command
        if (strcmp(operation, "print") == 0) {

            PrintFile(directory, &inode_block, memory_data, argument1);
            continue;
        }
        // Remove command
        if (strcmp(operation, "remove") == 0) {

        RemoveFile(directory, &inode_block, &bytemaps, &superblock,
            argument1, partition_file);
        }
        //Keep adding commands here:


        // Save metadata after rename, remove and copy commands
        SaveInodesAndDirectory(directory, &inode_block, partition_file);

        SaveBytemaps(&bytemaps, partition_file);

        SaveSuperblock(&superblock, partition_file);

        if (save_data) {
            SaveData(memory_data, partition_file);
        }

        save_data = 0;


        // If the command is exit, all metadata has been saved
        // Data still needs to be saved and the file closed
        if (strcmp(operation, "exit") == 0) {

            SaveData(memory_data, partition_file);

            fclose(partition_file);

            return 0;
        }
    }
}
