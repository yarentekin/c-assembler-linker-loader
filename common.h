 #ifndef COMMON_H
#define COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#define MAX_ST   200
#define MAX_FRT  500
#define MAX_DAT  2000
#define MAX_HDRM 500
#define MAX_LINE 256
#define MAX_MEM  5000 // tablolar için  maksimum boyutlar
typedef struct SymbolTable { // pass1-2 labelların adresini tutuyor, pass1 de dolduruluyor pass 2 de adres çözmek için kullanılır
    char symbol[10];
    int address;
} SymbolTable;
typedef struct ForwardRefTable {// “Henüz tanımlanmamış ama kullanılan semboller için Forward Reference Table kullanıyoruz.”
    int address;      
    char symbol[10];
} ForwardRefTable;
typedef struct DirectAdrTable { //Direct Address Table, relocation yapılacak adresleri tutuyor.
   // Loader bu tabloyu kullanarak load point ekliyor.”
    int address;      
} DirectAdrTable;
typedef struct HDRMTable { //HDRM tablosu H, D, R ve M kayıtlarını tutuyor.
    //Özellikle M kayıtları linker aşamasında external reference çözmek için kullanılıyor.”
    char code;        
    char symbol[10];
    int address;
} HDRMTable;
typedef struct Memory { //“Bu yapı loader aşamasında kullanılan bellek modeli.
    //Adres ve opcode byte byte tutuluyor.”
    int address;
    char symbol[2];   
} Memory;
typedef enum { AM_DIRECT, AM_IMM, AM_REL, AM_IMPL, AM_PSEUDO, AM_DATA } AddrMode; //Instruction’ların addressing mode’unu ayırt etmek için enum kullandık.
//Bu sayede instruction uzunluğunu ve davranışını doğru hesaplıyoruz.”
typedef struct { //“Opcode tablosu mnemonic, opcode değeri, instruction uzunluğu ve addressing mode bilgilerini tutuyor.”
    const char *mn;
    const char *op;   
    int bytes;
    AddrMode mode;
} OpcodeInfo;
extern const OpcodeInfo OPCODES[];
extern const int OPCODES_N;
void trim(char *s); //Assembler parsing işlemleri için yardımcı fonksiyonları burada tanımladık.
//Kod tekrarını önlemek için ortak fonksiyonlar common.h üzerinden kullanılıyor.”
void strip_comment(char *s);
int is_blank(const char *s);
int lookup_opcode(const char *mn, OpcodeInfo *out);
void addr_to_bytes_dec(int addr, char out_hi[3], char out_lo[3]);
int bytes_dec_to_addr(const char hi[3], const char lo[3]);
int parse_int(const char *s, int *ok);
void parse_asm_fields(const char *line, char label[10], char op[16], char operand[64]);
int split_csv(const char *s, char items[][10], int max_items);
#endif