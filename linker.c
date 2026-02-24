#include "common.h"
typedef struct {
    char name[64];      
    char ofile[128];
    char tfile[128];
    int base;
    int length;
    HDRMTable hdrm[MAX_HDRM];
    int hdrn;
    DirectAdrTable dat[MAX_DAT];
    int datn;
} Module;
typedef struct {
    char symbol[10];
    int address; 
} EstabEnt;
static EstabEnt ESTAB[2000];
static int ESTN=0;
static void replace_ext(const char *in, const char *newext, char *out, size_t outsz) {
    strncpy(out, in, outsz-1); out[outsz-1]=0;
    char *dot = strrchr(out,'.');
    if (dot) *dot = 0;
    strncat(out, newext, outsz-1-strlen(out));
}
static int estab_find(const char *sym) {
    for (int i=0;i<ESTN;i++) if (!strcmp(ESTAB[i].symbol,sym)) return i;
    return -1;
}
static void estab_add(const char *sym, int addr) {
    if (!sym || !sym[0]) return;
    int idx = estab_find(sym);
    if (idx>=0) { ESTAB[idx].address = addr; return; }
    if (ESTN < (int)(sizeof(ESTAB)/sizeof(ESTAB[0]))) {
        strncpy(ESTAB[ESTN].symbol, sym, 9); ESTAB[ESTN].symbol[9]=0;
        ESTAB[ESTN].address = addr;
        ESTN++;
    }
}
static int read_tfile(Module *m) {
    FILE *f = fopen(m->tfile,"r");
    if (!f) { perror("open module .t"); return 0; }
    char tag[16];
    int n=0;
    if (fscanf(f, "%15s %d", tag, &n) != 2 || strcmp(tag,"DAT")) { fclose(f); return 0; }
    m->datn = 0;
    for (int i=0;i<n && m->datn<MAX_DAT;i++) {
        int addr;
        if (fscanf(f, "%d", &addr) != 1) break;
        m->dat[m->datn++].address = addr;
    }
    if (fscanf(f, "%15s %d", tag, &n) != 2 || strcmp(tag,"HDRM")) { fclose(f); return 0; }
    m->hdrn = 0;
    for (int i=0;i<n && m->hdrn<MAX_HDRM;i++) {
        char c; char sym[16]; int addr;
        if (fscanf(f, " %c %15s %d", &c, sym, &addr) != 3) break;
        m->hdrm[m->hdrn].code = c;
        strncpy(m->hdrm[m->hdrn].symbol, sym, 9); m->hdrm[m->hdrn].symbol[9]=0;
        m->hdrm[m->hdrn].address = addr;
        m->hdrn++;
    }
    fclose(f);
    return 1;
}
static int module_length_from_o(const char *ofile) {
    FILE *f = fopen(ofile,"r");
    if (!f) return 0;
    int lastLC=0;
    int lastBytes=0;
    char line[MAX_LINE];
    while (fgets(line,sizeof(line),f)) {
        trim(line);
        if (is_blank(line)) continue;
        int lc; char b1[8]={0}, b2[8]={0}, b3[8]={0};
        int n = sscanf(line, "%d %7s %7s %7s", &lc, b1, b2, b3);
        if (n >= 2) {
            lastLC = lc;
            if (n==2) lastBytes=1;
            else if (n==3) lastBytes=2;
            else lastBytes=3;
        }
    }
    fclose(f);
    return lastLC + lastBytes;
}
static int hdrm_has_M_at(Module *m, int addr_operand_start, char out_sym[10]) {
    for (int i=0;i<m->hdrn;i++) {
        if (m->hdrm[i].code=='M' && m->hdrm[i].address==addr_operand_start) {
            if (out_sym) { strncpy(out_sym, m->hdrm[i].symbol, 9); out_sym[9]=0; }
            return 1;
        }
    }
    return 0;
}
static int dat_contains(Module *m, int addr_operand_start) {
    for (int i=0;i<m->datn;i++) if (m->dat[i].address==addr_operand_start) return 1;
    return 0;
}
int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr,"Usage: %s outbase mainbase mod2base ...\n", argv[0]);
        fprintf(stderr,"Example: %s prog MAIN SBR1 DT\n", argv[0]);
        return 1;
    }
    const char *outbase = argv[1];
    int modCount = argc - 2;
    Module *mods = (Module*)calloc(modCount, sizeof(Module));
    if (!mods) return 1;
    for (int i=0;i<modCount;i++) {
        strncpy(mods[i].name, argv[i+2], sizeof(mods[i].name)-1);
        replace_ext(mods[i].name, ".o", mods[i].ofile, sizeof(mods[i].ofile));
        replace_ext(mods[i].name, ".t", mods[i].tfile, sizeof(mods[i].tfile));
        if (!read_tfile(&mods[i])) {
            fprintf(stderr,"Failed reading %s\n", mods[i].tfile);
            free(mods);
            return 1;
        }
        mods[i].length = module_length_from_o(mods[i].ofile);
        if (mods[i].length <= 0) {
            fprintf(stderr,"Failed length from %s\n", mods[i].ofile);
            free(mods);
            return 1;
        }
    }
    int curBase=0;
    for (int i=0;i<modCount;i++) {
        mods[i].base = curBase;
        curBase += mods[i].length;
    }
    ESTN=0;
    for (int i=0;i<modCount;i++) {
        for (int j=0;j<mods[i].hdrn;j++) {
            if (mods[i].hdrm[j].code=='D') {
                if (mods[i].hdrm[j].address >= 0) {
                    estab_add(mods[i].hdrm[j].symbol, mods[i].base + mods[i].hdrm[j].address);
                }
            }
        }
    }
    char exefile[256], tfile[256];
    snprintf(exefile,sizeof(exefile), "%s.exe", outbase);
    snprintf(tfile,sizeof(tfile), "%s.t", outbase);
    FILE *fexe = fopen(exefile,"w");
    if (!fexe) { perror("open exe"); free(mods); return 1; }
    DirectAdrTable GDAT[MAX_DAT]; int GDATN=0;
    #define GDAT_ADD(a) do{ if(GDATN<MAX_DAT){ GDAT[GDATN++].address=(a);} }while(0)
    for (int i=0;i<modCount;i++) {
        FILE *fo = fopen(mods[i].ofile,"r");
        if (!fo) { perror("open module o"); fclose(fexe); free(mods); return 1; }
        char line[MAX_LINE];
        while (fgets(line,sizeof(line),fo)) {
            trim(line);
            if (is_blank(line)) continue;
            int lc; char b1[8]={0}, b2[8]={0}, b3[8]={0};
            int n = sscanf(line, "%d %7s %7s %7s", &lc, b1, b2, b3);
            int outLC = mods[i].base + lc;
            if (n==2) {
                fprintf(fexe, "%d %s\n", outLC, b1);
                continue;
            }
            if (n==3) {
                fprintf(fexe, "%d %s %s\n", outLC, b1, b2);
                continue;
            }
            int operandStart = lc + 1;
            char msym[10]={0};
            if (hdrm_has_M_at(&mods[i], operandStart, msym)) {
                int idx = estab_find(msym);
                if (idx<0) {
                    fprintf(fexe, "%d %s %s %s\n", outLC, b1, b2, b3);
                } else {
                    char hi[3], lo[3];
                    addr_to_bytes_dec(ESTAB[idx].address, hi, lo);
                    fprintf(fexe, "%d %s %s %s\n", outLC, b1, hi, lo);
                    GDAT_ADD((mods[i].base + operandStart));
                }
            } else {
                fprintf(fexe, "%d %s %s %s\n", outLC, b1, b2, b3);
                if (dat_contains(&mods[i], operandStart)) {
                    GDAT_ADD(mods[i].base + operandStart);
                }
            }
        }
        fclose(fo);
    }
    fclose(fexe);
    FILE *ft = fopen(tfile,"w");
    if (!ft) { perror("open out t"); free(mods); return 1; }
    fprintf(ft, "DAT %d\n", GDATN);
    for (int i=0;i<GDATN;i++) fprintf(ft, "%d\n", GDAT[i].address);
    fclose(ft);
    printf("Linked: %s and %s\n", exefile, tfile);
    free(mods);
    return 0;
}