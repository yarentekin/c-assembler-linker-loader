#include "common.h"
static Memory M[MAX_MEM];
static int MN=0;
static int DAT[MAX_DAT];
static int DATN=0;
static void mem_write(int address, const char *sym2) {
    if (MN < MAX_MEM) {
        M[MN].address = address;
        strncpy(M[MN].symbol, sym2, 2);
        MN++;
    }
}
static int read_dat_t(const char *tfile) {
    FILE *f = fopen(tfile,"r");
    if (!f) { perror("open .t"); return 0; }
    char tag[16]; int n;
    if (fscanf(f, "%15s %d", tag, &n) != 2 || strcmp(tag,"DAT")) { fclose(f); return 0; }
    DATN=0;
    for (int i=0;i<n && DATN<MAX_DAT;i++) {
        int a;
        if (fscanf(f, "%d", &a) != 1) break;
        DAT[DATN++] = a;
    }
    fclose(f);
    return 1;
}
int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr,"Usage: %s file.exe file.t\n", argv[0]);
        return 1;
    }
    const char *exefile = argv[1];
    const char *tfile = argv[2];
    if (!read_dat_t(tfile)) {
        fprintf(stderr,"Failed to read DAT from %s\n", tfile);
        return 1;
    }
    int loadpoint;
    printf("Enter load point: ");
    if (scanf("%d", &loadpoint) != 1) return 1;
    FILE *f = fopen(exefile,"r");
    if (!f) { perror("open exe"); return 1; }
    MN=0;
    char line[MAX_LINE];
    while (fgets(line,sizeof(line),f)) {
        trim(line);
        if (is_blank(line)) continue;
        int lc; char b1[8]={0}, b2[8]={0}, b3[8]={0};
        int n = sscanf(line, "%d %7s %7s %7s", &lc, b1, b2, b3);
        int memAddr = loadpoint + lc;
        if (n==2) {
            mem_write(memAddr, b1);
        } else if (n==3) {
            mem_write(memAddr, b1);
            mem_write(memAddr+1, b2);
        } else if (n==4) {
            mem_write(memAddr, b1);
            mem_write(memAddr+1, b2);
            mem_write(memAddr+2, b3);
        }
    }
    fclose(f);
    for (int i=0;i<DATN;i++) {
        int opStartExe = DAT[i];
        int addr1 = loadpoint + opStartExe;
        int addr2 = loadpoint + opStartExe + 1;
        char hi[3]="00", lo[3]="00";
        int found1=0, found2=0;
        for (int k=0;k<MN;k++) {
            if (M[k].address==addr1) { strncpy(hi, M[k].symbol, 2); hi[2]=0; found1=1; }
            if (M[k].address==addr2) { strncpy(lo, M[k].symbol, 2); lo[2]=0; found2=1; }
        }
        if (!found1 || !found2) continue;
        if (!isdigit((unsigned char)hi[0]) || !isdigit((unsigned char)hi[1]) ||
            !isdigit((unsigned char)lo[0]) || !isdigit((unsigned char)lo[1])) {
            continue; 
        }
        int oldAddr = bytes_dec_to_addr(hi, lo);
        int newAddr = oldAddr + loadpoint;
        char newHi[3], newLo[3];
        addr_to_bytes_dec(newAddr, newHi, newLo);
        for (int k=0;k<MN;k++) {
            if (M[k].address==addr1) { strncpy(M[k].symbol, newHi, 2); }
            if (M[k].address==addr2) { strncpy(M[k].symbol, newLo, 2); }
        }
    }
    for (int i=0;i<MN-1;i++) {
        for (int j=i+1;j<MN;j++) {
            if (M[j].address < M[i].address) {
                Memory tmp=M[i]; M[i]=M[j]; M[j]=tmp;
            }
        }
    }
    printf("\nExecutable code in memory array for loadpoint=%d\n", loadpoint);
    printf("address  M[]\n");
    for (int i=0;i<MN;i++) {
        printf("%d  %c%c\n", M[i].address, M[i].symbol[0], M[i].symbol[1]);
    }
    return 0;
}