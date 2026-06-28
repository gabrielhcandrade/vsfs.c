#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define BLOCK_SIZE 4096
#define DISK_NAME "disco.img"
#define MAGIC_NUMBER 0xEF53 
#define NUM_INODES 32
#define NUM_DATA_BLOCKS 64

struct superblock {
    int magic;
    int num_inodes;
    int num_data_blocks;
    int inode_bitmap_start;
    int data_bitmap_start;
    int inode_table_start;
    int data_blocks_start;
} __attribute__((packed));

struct inode {
    int size;       
    int type;       
    int direct[5];  // Array pequeno para suportar testes práticos
    int indirect;   
} __attribute__((packed));

uint8_t inode_bitmap[NUM_INODES / 8 + 1];
uint8_t data_bitmap[NUM_DATA_BLOCKS / 8 + 1];
struct superblock sb;

// Gerenciamento de Espaço
int bm_get(uint8_t *bm, int bit) {
    return (bm[bit / 8] >> (bit % 8)) & 1;
}

void bm_set(uint8_t *bm, int bit) {
    bm[bit / 8] |= (1 << (bit % 8));
}

int allocate_inode() {
    for (int i = 0; i < NUM_INODES; i++) {
        if (!bm_get(inode_bitmap, i)) {
            bm_set(inode_bitmap, i);
            return i;
        }
    }
    return -1;
}

int allocate_data_block() {
    for (int i = 0; i < NUM_DATA_BLOCKS; i++) {
        if (!bm_get(data_bitmap, i)) {
            bm_set(data_bitmap, i);
            return i;
        }
    }
    return -1;
}

// Operações de Inode (Leitura e Escrita Básica no Disco)
void write_inode_to_disk(FILE *disk, int inum, struct inode *in) {
    long offset = sb.inode_table_start + (inum * sizeof(struct inode));
    fseek(disk, offset, SEEK_SET);
    fwrite(in, sizeof(struct inode), 1, disk);
}

// Formatação (mkfs)
void format_disk() {
    FILE *disk = fopen(DISK_NAME, "wb");
    if (!disk) {
        perror("Erro ao criar disco");
        exit(1);
    }

    sb.magic = MAGIC_NUMBER;
    sb.num_inodes = NUM_INODES;
    sb.num_data_blocks = NUM_DATA_BLOCKS;
    
    sb.inode_bitmap_start = sizeof(struct superblock);
    sb.data_bitmap_start = sb.inode_bitmap_start + sizeof(inode_bitmap);
    sb.inode_table_start = sb.data_bitmap_start + sizeof(data_bitmap);
    sb.data_blocks_start = sb.inode_table_start + (NUM_INODES * sizeof(struct inode));

    memset(inode_bitmap, 0, sizeof(inode_bitmap));
    memset(data_bitmap, 0, sizeof(data_bitmap));

    fwrite(&sb, sizeof(struct superblock), 1, disk);
    fwrite(inode_bitmap, sizeof(inode_bitmap), 1, disk);
    fwrite(data_bitmap, sizeof(data_bitmap), 1, disk);

    struct inode empty_inode = {0};
    for (int i = 0; i < NUM_INODES; i++) fwrite(&empty_inode, sizeof(struct inode), 1, disk);

    char empty_block[BLOCK_SIZE] = {0};
    for (int i = 0; i < NUM_DATA_BLOCKS; i++) fwrite(empty_block, BLOCK_SIZE, 1, disk);

    printf("[MKFS] Disco formatado.\n");
    fclose(disk);
}

// Acesso a Arquivos
void write_file(const char *content) {
    FILE *disk = fopen(DISK_NAME, "r+b");
    if (!disk) return;

    int file_size = strlen(content);
    int blocks_needed = (file_size + BLOCK_SIZE - 1) / BLOCK_SIZE;

    int inum = allocate_inode();
    if (inum == -1) {
        printf("Erro: Sem inodes livres.\n");
        fclose(disk);
        return;
    }

    struct inode new_file = {0};
    new_file.size = file_size;
    new_file.type = 1; 

    int bytes_written = 0;
    for (int i = 0; i < blocks_needed && i < 5; i++) {
        int dblock = allocate_data_block();
        if (dblock == -1) break;
        
        new_file.direct[i] = dblock;

        long block_offset = sb.data_blocks_start + (dblock * BLOCK_SIZE);
        fseek(disk, block_offset, SEEK_SET);

        int chunk_size = (file_size - bytes_written < BLOCK_SIZE) ? (file_size - bytes_written) : BLOCK_SIZE;
        fwrite(content + bytes_written, 1, chunk_size, disk);
        bytes_written += chunk_size;
    }

    // Salva o Inode configurado no disco
    write_inode_to_disk(disk, inum, &new_file);

    // Atualiza os bitmaps modificados no disco
    fseek(disk, sb.inode_bitmap_start, SEEK_SET);
    fwrite(inode_bitmap, sizeof(inode_bitmap), 1, disk);
    
    fseek(disk, sb.data_bitmap_start, SEEK_SET);
    fwrite(data_bitmap, sizeof(data_bitmap), 1, disk);

    printf("[WRITE] Arquivo gravado no Inode %d (%d bytes).\n", inum, file_size);
    fclose(disk);
}

void read_inode_from_disk(FILE *disk, int inum, struct inode *in) {

    long offset = sb.inode_table_start + (inum * sizeof(struct inode));

    fseek(disk, offset, SEEK_SET);

    if (fread(in, sizeof(struct inode), 1, disk) != 1) {
        printf("Erro ao ler inode %d.\n", inum);
    }
}

void load_superblock(FILE *disk) {
    fseek(disk, 0, SEEK_SET);

    if (fread(&sb, sizeof(struct superblock), 1, disk) != 1) {
        printf("Erro ao ler o superbloco.\n");
        exit(1);
    }
}

void load_bitmaps(FILE *disk) {

    fseek(disk, sb.inode_bitmap_start, SEEK_SET);

    if (fread(inode_bitmap, sizeof(inode_bitmap), 1, disk) != 1) {
        printf("Erro ao ler bitmap de inodes.\n");
        exit(1);
    }
    fseek(disk, sb.data_bitmap_start, SEEK_SET);
    if (fread(data_bitmap, sizeof(data_bitmap), 1, disk) != 1) {
        printf("Erro ao ler bitmap de dados.\n");
        exit(1);
    }
}

void read_file(int inum) {

    FILE *disk = fopen(DISK_NAME, "rb");

    if (!disk) {
        printf("Erro ao abrir o disco.\n");
        return;
    }

    load_superblock(disk);
    struct inode file;
    read_inode_from_disk(disk, inum, &file);

    if (file.type != 1) {
        printf("Inode %d nao contem um arquivo.\n", inum);
        fclose(disk);
        return;
    }

    int bytes_remaining = file.size;
    char buffer[BLOCK_SIZE + 1];

    printf("\n[READ] Conteudo do arquivo:\n");

    for (int i = 0; i < 5 && bytes_remaining > 0; i++) {
        long offset = sb.data_blocks_start + (file.direct[i] * BLOCK_SIZE);
        fseek(disk, offset, SEEK_SET);
        int bytes_to_read = (bytes_remaining < BLOCK_SIZE) ? bytes_remaining : BLOCK_SIZE;
        fread(buffer, 1, bytes_to_read, disk);
        buffer[bytes_to_read] = '\0';
        printf("%s", buffer);
        bytes_remaining -= bytes_to_read;
    }

    printf("\n");
    fclose(disk);
}

// Main
int main() {
    format_disk();
    write_file("Testando a persistencia de um bloco de dados no nosso vsfs!");
    read_file(0); //le Inode 0 e imprimi
    return 0;
}