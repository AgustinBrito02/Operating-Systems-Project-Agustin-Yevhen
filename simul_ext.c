#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "headers.h"

#define COMMAND_LENGTH 100

/// Outputs the inode bitmap and the first 25 elements of the block bitmap
void PrintBytemaps( EXT_BYTE_MAPS *bytemaps ) {
    // Output the header and all elements of the inode bitmap
    printf("Inodes:");
    for (int i = 0; i < MAX_INODES; i++) {
        // Here I print the value of each byte (1 - occupied, 0 - free)
        printf(" %u", (unsigned int)bytemaps->bmap_inodes[i]);
    }
    printf("\n");

    // Output the header for the first 25 elements of the block bitmap
    printf("Blocks [0-25]:");
    for (int i = 0; i <= 25 && i < MAX_PARTITION_BLOCKS; i++) {
        // here print the state of each block from 0 to 25
        printf(" %u", (unsigned int)bytemaps->bmap_blocks[i]);
    }
    printf("\n");
}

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

/// Lists the files in a directory (excluding the special '.' entry), along with their size, inode, and blocks
void ListDirectory(EXT_DIRECTORY_ENTRY *directory,
                   EXT_INODE_BLOCK *inode_block) {
    // iterate through all entries in the catalog
    for (int i = 0; i < MAX_FILES; i++) {
        unsigned short int inode_num = directory[i].inode_number;

        // Skip empty entries, the root directory '.', and the directory's inode (2)
        if (inode_num == NULL_INODE ||
            directory[i].filename[0] == '\0' ||
            strcmp(directory[i].filename, ".") == 0 ||
            inode_num == 2) {
            continue;
        }

        // We verify that the node number is within the permissible range
        if (inode_num >= MAX_INODES) {
            continue;
        }

        // Here obtain a pointer to the corresponding file inode
        EXT_SIMPLE_INODE *inode = &inode_block->inode_list[inode_num];

        // Display the filename, size in bytes, and inode number
        printf("%s\n", directory[i].filename);
        printf("\tsize: %u\n", inode->file_size);
        printf("\tinode: %u\n", (unsigned int)inode_num);
        printf("\tblocks:");

        // retrieve the numbers of all data blocks occupied by this file (up to NULL_BLOCK)
        for (int j = 0; j < MAX_INODE_BLOCKS; j++) {
            unsigned short int block_num = inode->i_block[j];

            if (block_num == NULL_BLOCK) {
                break;
            }

            printf(" %u", (unsigned int)block_num);
        }
        printf("\n");
    }
}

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

/// Copies an existing file to a new file, allocating a free inode, data blocks, and a directory entry
int CopyFile(EXT_DIRECTORY_ENTRY *directory,
             EXT_INODE_BLOCK *inodes,
             EXT_BYTE_MAPS *bytemaps,
             EXT_SIMPLE_SUPERBLOCK *superblock,
             EXT_DATA_BLOCK *memory_data,
             char *source_filename,
             char *destination_filename,
             FILE *partition_file) {
    // Check whether the source file exists
    int src_inode_num = FindFile(directory, inodes, source_filename);
    if (src_inode_num == -1) {
        printf("Error: Source file doesn't exist\n");
        return -1;
    }

    // We check whether a file with the destination name already exists
    if (FindFile(directory, inodes, destination_filename) != -1) {
        printf("Error: Destination file already exists\n");
        return -1;
    }

    // here I check the length of the destination filename to ensure it fits into the directory buffer
    if (strlen(destination_filename) >= MAX_FILENAME_LENGTH) {
        printf("Error: Destination filename is too long\n");
        return -1;
    }

    // look for the first available slot in the inode bitmap (starting from 3, since 0 and 1 are reserved, and 2 is a directory)
    int dst_inode_num = -1;
    for (int i = 3; i < MAX_INODES; i++) {
        if (bytemaps->bmap_inodes[i] == 0) {
            dst_inode_num = i;
            break;
        }
    }
    if (dst_inode_num == -1) {
        printf("Error: No free inodes available\n");
        return -1;
    }

    // Look for the first available slot in the directory
    int dir_slot = -1;
    for (int i = 0; i < MAX_FILES; i++) {
        if (directory[i].inode_number == NULL_INODE ||
            directory[i].filename[0] == '\0') {
            dir_slot = i;
            break;
        }
    }
    if (dir_slot == -1) {
        printf("Error: Directory is full\n");
        return -1;
    }

    EXT_SIMPLE_INODE *src_inode = &inodes->inode_list[src_inode_num];
    EXT_SIMPLE_INODE *dst_inode = &inodes->inode_list[dst_inode_num];

    // calculate how many data blocks the source file occupies
    int needed_blocks = 0;
    for (int i = 0; i < MAX_INODE_BLOCKS; i++) {
        if (src_inode->i_block[i] != NULL_BLOCK) {
            needed_blocks++;
        } 
        else break;
    }

    // Check whether there are enough free blocks in the block bitmap for the copy.
    int free_blocks_found = 0;
    for (int b = FIRST_DATA_BLOCK; b < MAX_PARTITION_BLOCKS; b++) {
        if (bytemaps->bmap_blocks[b] == 0) {
            free_blocks_found++;
            if (free_blocks_found == needed_blocks) break;
        }
    }
    if (free_blocks_found < needed_blocks) {
        printf("Error: Not enough free blocks\n");
        return -1;
    }

    // Mark the found inode as occupied and copy the file size
    bytemaps->bmap_inodes[dst_inode_num] = 1;
    if (superblock->s_free_inodes_count > 0) {
        superblock->s_free_inodes_count--;
    }
    dst_inode->file_size = src_inode->file_size;

    // Initialize the block pointers of the new inode with the value NULL_BLOCK.
    for (int i = 0; i < MAX_INODE_BLOCKS; i++) {
        dst_inode->i_block[i] = NULL_BLOCK;
    }

    // For each block of the source file, we find the first available block and copy the data
    int search_start = FIRST_DATA_BLOCK;
    for (int i = 0; i < needed_blocks; i++) {
        unsigned short int src_block = src_inode->i_block[i];
        int dst_block = -1;

        // Searching for the first free block in the block bitmap
        for (int b = search_start; b < MAX_PARTITION_BLOCKS; b++) {
            if (bytemaps->bmap_blocks[b] == 0) {
                dst_block = b;
                search_start = b + 1;
                break;
            }
        }

        // Mark the selected block as occupied and update the free block counter
        bytemaps->bmap_blocks[dst_block] = 1;
        if (superblock->s_free_blocks_count > 0) {
            superblock->s_free_blocks_count--;
        }
        dst_inode->i_block[i] = (unsigned short int)dst_block;

        // copy the contents
        memcpy(memory_data[dst_block - FIRST_DATA_BLOCK].data,
               memory_data[src_block - FIRST_DATA_BLOCK].data,
               BLOCK_SIZE);
    }

    // Creating an entry for a new file
    strcpy(directory[dir_slot].filename, destination_filename);
    directory[dir_slot].inode_number = (unsigned short int)dst_inode_num;

    printf("file copied successfully\n");
    return 0;
}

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

        // bytemaps command: display inode and block byte maps
        if (strcmp(operation, "bytemaps") == 0) {
            PrintBytemaps(&bytemaps);
            continue;
        }

        // dir command
        if (strcmp(operation, "dir") == 0) {
            ListDirectory(directory, &inode_block);
            continue;
        }

        // copy command - copying a file and setting a flag to preserve data blocks
        if (strcmp(operation, "copy") == 0) {
            if (CopyFile(directory, &inode_block, &bytemaps, &superblock,
                         memory_data, argument1, argument2, partition_file) == 0) {
                save_data = 1;
            }
        }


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
