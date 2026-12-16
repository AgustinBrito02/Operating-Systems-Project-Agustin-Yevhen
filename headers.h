#define BLOCK_SIZE 512
#define MAX_INODES 24
#define MAX_FILES 20
#define MAX_DATA_BLOCKS 96
#define FIRST_DATA_BLOCK 4
#define MAX_PARTITION_BLOCKS (MAX_DATA_BLOCKS + FIRST_DATA_BLOCK)

#define MAX_INODE_BLOCKS 7
#define MAX_FILENAME_LENGTH 17

#define NULL_INODE 0xFFFF
#define NULL_BLOCK 0xFFFF

/* Superblock structure */
typedef struct {
    unsigned int s_inodes_count;       
    unsigned int s_blocks_count;       
    unsigned int s_free_blocks_count;  
    unsigned int s_free_inodes_count;  
    unsigned int s_first_data_block;   
    unsigned int s_block_size;         

    unsigned char s_padding[
        BLOCK_SIZE - 6 * sizeof(unsigned int)
    ];
} EXT_SIMPLE_SUPERBLOCK;


/* Bytemaps: inode and block allocation maps */
typedef struct {
    unsigned char bmap_blocks[MAX_PARTITION_BLOCKS];

    /* Inodes 0 and 1 are reserved, inode 2 is the directory */
    unsigned char bmap_inodes[MAX_INODES];

    unsigned char bmap_padding[
        BLOCK_SIZE - (MAX_PARTITION_BLOCKS + MAX_INODES) * sizeof(char)
    ];
} EXT_BYTE_MAPS;


/* Inode structure */
typedef struct {
    unsigned int file_size;
    unsigned short int i_block[MAX_INODE_BLOCKS];
} EXT_SIMPLE_INODE;


/* Inode list: fits into one block */
typedef struct {
    EXT_SIMPLE_INODE inode_list[MAX_INODES];

    unsigned char inode_padding[
        BLOCK_SIZE - MAX_INODES * sizeof(EXT_SIMPLE_INODE)
    ];
} EXT_INODE_BLOCK;


/* Individual directory entry */
typedef struct {
    char filename[MAX_FILENAME_LENGTH];
    unsigned short int inode_number;
} EXT_DIRECTORY_ENTRY;


/* Data block */
typedef struct {
    unsigned char data[BLOCK_SIZE];
} EXT_DATA_BLOCK;