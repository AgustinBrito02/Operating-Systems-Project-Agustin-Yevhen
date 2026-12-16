#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "headers.h"

#define COMMAND_LENGTH 100

void PrintBytemaps(EXT_BYTE_MAPS *bytemaps);

int CheckCommand(char *command, char *operation,
                 char *argument1, char *argument2);

//Function to display superblock information connected to info
void ReadSuperblock(EXT_SIMPLE_SUPERBLOCK *superblock){
    printf("Block size: %u bytes\n", superblock->s_block_size);
    printf("Total inodes: %u\n", superblock->s_inodes_count);
    printf("Free inodes: %u\n", superblock->s_free_inodes_count);
    printf("Total blocks: %u\n", superblock->s_blocks_count);
    printf("Free blocks: %u\n", superblock->s_free_blocks_count);
    printf("First data block: %u\n", superblock->s_first_data_block);
};

int FindFile(EXT_DIRECTORY_ENTRY *directory,
             EXT_INODE_BLOCK *inodes,
             char *filename);

void ListDirectory(EXT_DIRECTORY_ENTRY *directory,
                   EXT_INODE_BLOCK *inodes);

//Function to rename file connected to rename
int RenameFile(EXT_DIRECTORY_ENTRY *directory,
    EXT_INODE_BLOCK *inodes,
    char *old_filename,
    char *new_filename){

    //Check that the original file exists
    if (FindFile(directory, inode_block, old_filename) == -1) {
        printf("Error: File doesn't exist.\n");
        return -1;
    }

    //Check that the new filename isn't taken
    if (FindFile(directory, inode_block, new_filename) != -1) {
        printf("Error: filename already exists\n");
        return -1;
    }

    //Check that the filename fits
    if (strlen(new_filename) >= MAX_FILENAME_LENGTH) {
        printf("Error: filename is too long\n");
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
              EXT_INODE_BLOCK *inodes,
              EXT_DATA_BLOCK *memory_data,
              char *filename);

int RemoveFile(EXT_DIRECTORY_ENTRY *directory,
               EXT_INODE_BLOCK *inodes,
               EXT_BYTE_MAPS *bytemaps,
               EXT_SIMPLE_SUPERBLOCK *superblock,
               char *filename,
               FILE *partition_file);

int CopyFile(EXT_DIRECTORY_ENTRY *directory,
             EXT_INODE_BLOCK *inodes,
             EXT_BYTE_MAPS *bytemaps,
             EXT_SIMPLE_SUPERBLOCK *superblock,
             EXT_DATA_BLOCK *memory_data,
             char *source_filename,
             char *destination_filename,
             FILE *partition_file);

void SaveInodesAndDirectory(EXT_DIRECTORY_ENTRY *directory,
                            EXT_INODE_BLOCK *inodes,
                            FILE *partition_file);

void SaveBytemaps(EXT_BYTE_MAPS *bytemaps,
                  FILE *partition_file);

void SaveSuperblock(EXT_SIMPLE_SUPERBLOCK *superblock,
                    FILE *partition_file);
                    
void SaveData(EXT_DATA_BLOCK *memory_data,
              FILE *partition_file);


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
    int save_data;

    FILE *partition_file;


    // Read the entire partition file at once
    partition_file = fopen("particion.bin", "r+b");

    // Check if file is being opened correctly (debugging)
    if (partition_file == NULL) {
        printf("Error opening partition.bin\n")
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

        //Dir command
        if (strcmp(operation, "dir") == 0) {

            ListDirectory(directory, &inode_block);
            continue;
        }
        //Info command
        if (strcmp(operation, "info") == 0) {

            ReadSuperblock(&superblock);
            continue;
        }
        //Rename command
        if (strcmp(operation, "rename") == 0) {

            RenameFile(directory, &inode_block, argument1, argument2);
            continue;
        }
        

        //Add more commands here:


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
