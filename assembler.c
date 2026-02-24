#include "common.h"
static SymbolTable ST[MAX_ST];       static int STN=0;
static ForwardRefTable FRT[MAX_FRT]; static int FRTN=0;
static DirectAdrTable DAT[MAX_DAT];  static int DATN=0;
static HDRMTable HDRMT[MAX_HDRM];    static int HDRMN=0; //pass1 dolduruyor pass2 kullanıp final çıktıları üretiyor
static int st_find(const char *sym) { //stable da verilen label var mı diye bakar
    for (int i=0;i<STN;i++) if (!strcmp(ST[i].symbol,sym)) return i;
    return -1;
}
static void st_add(const char *sym, int addr) { //stable e label ve address eklemek için kullanılır
    if (!sym || !sym[0]) return;
    int idx = st_find(sym);
    if (idx>=0) { ST[idx].address = addr; return; }
    if (STN<MAX_ST) {
        strncpy(ST[STN].symbol,sym,9); ST[STN].symbol[9]=0;
        ST[STN].address=addr;
        STN++;
    }
}
static void frt_add(int addr, const char *sym) { //forward reference table e address ve symbol eklemek için kullanılır
    if (FRTN<MAX_FRT) {
        FRT[FRTN].address=addr;
        strncpy(FRT[FRTN].symbol,sym,9); FRT[FRTN].symbol[9]=0;
        FRTN++;
    }
}
static void dat_add(int addr) { //direct address table e address eklemek için kullanılır relocation yapılcakların adresi
    if (DATN<MAX_DAT) { DAT[DATN].address=addr; DATN++; }
}
static void hdrm_add(char code, const char *sym, int addr) { //header table e code symbol ve address eklemek için kullanılır
    if (HDRMN<MAX_HDRM) {
        HDRMT[HDRMN].code=code;
        strncpy(HDRMT[HDRMN].symbol, sym? sym:"", 9);
        HDRMT[HDRMN].symbol[9]=0;
        HDRMT[HDRMN].address=addr;
        HDRMN++;
    }
}
static void write_s_line(FILE *fs, int lc, const char *b1, const char *b2, const char *b3, const char *symtag) { //.s dosyasına yazmak için kullanılır ?? ?? bırakarak sembol adını yorum olarak ekliyoruz .s formatını bozmadan ek bilgi taşımak amacı
    if (!b2) b2="";
    if (!b3) b3="";
    if (symtag && symtag[0]) {
        fprintf(fs, "%d %s", lc, b1);
        if (b2[0]) fprintf(fs, " %s", b2);
        if (b3[0]) fprintf(fs, " %s", b3);
        fprintf(fs, " ;sym=%s\n", symtag);
    } else {
        fprintf(fs, "%d %s", lc, b1);
        if (b2[0]) fprintf(fs, " %s", b2);
        if (b3[0]) fprintf(fs, " %s", b3);
        fprintf(fs, "\n");
    }
}
static int pass1(const char *asmfile, const char *sfile) {
    FILE *in = fopen(asmfile,"r"); // asm dosyası okunr .s dosyası yazmak üzere açılır
    if (!in) { perror("open asm"); return 0; }
    FILE *fs = fopen(sfile,"w");
    if (!fs) { perror("open s"); fclose(in); return 0; }
    int LC = 0; //loop counter sıfırlanır
    char progname[10]="";
    char line[MAX_LINE];
    while (fgets(line,sizeof(line),in)) { // asm dosyası okunur line by line her satır label opcode operand ayrıştırılır
        char label[10], op[16], operand[64];
        parse_asm_fields(line,label,op,operand);
        if (is_blank(op) && is_blank(label) && is_blank(operand)) continue; // opcode label operand boş ise skip edilir
        printf("LABEL='%s' OPCODE='%s' OPERAND='%s'\n", label, op, operand);
        if (!strcmp(op,"PROG")) {// program adı alınır H Header table e eklemek için kullanılır
            strncpy(progname, operand, 9); progname[9]=0;
            hdrm_add('H', progname, 0);
            continue;
        }
        if (!strcmp(op,"START")) {
            continue;
        }
        if (!strcmp(op,"END")) {
            break;
        }
        if (!strcmp(op,"ENTRY")) {// entry adı alınır ENTRY table e eklemek için kullanılır
            char items[20][10];
            int n = split_csv(operand, items, 20);
            for (int i=0;i<n;i++) {
                hdrm_add('D', items[i], -1);
            }
            continue;
        }
        if (!strcmp(op,"EXTREF")) {// extref adı alır EXTREF table e eklemek için kullanılır
            char items[20][10];
            int n = split_csv(operand, items, 20);
            for (int i=0;i<n;i++) {
                hdrm_add('R', items[i], 0);
            }
            continue;
        }
        if (label[0]) st_add(label, LC); // label varsa stable e eklemek için kullanılır
        if (!strcmp(op,"BYTE") || !strcmp(op,"WORD")) {// byte word alınır ve operand değerini alınır .s dosyasına yazılır
            int ok=0; int val = parse_int(operand,&ok);
            if (!ok) val = 0;
            char b[3]; snprintf(b,3,"%02d", (val<0?0:val)%100);
            write_s_line(fs, LC, b, NULL, NULL, NULL);
            LC += 1;
            continue;
        }
        OpcodeInfo oi;
        if (!lookup_opcode(op,&oi)) {// opcode bulunamadı ise hata mesajı yazılır
            fprintf(stderr,"Unknown opcode '%s'\n", op);
            continue;
        }
        int is_imm = (operand[0]=='#');// immediate mode kontrolü
        if (!strcmp(op,"LDA")) {
            if (is_imm) { oi.op="E2"; oi.bytes=2; oi.mode=AM_IMM; }
            else        { oi.op="E1"; oi.bytes=3; oi.mode=AM_DIRECT; }
        } else if (!strcmp(op,"ADD")) {
            if (is_imm) { oi.op="A2"; oi.bytes=2; oi.mode=AM_IMM; }
            else        { oi.op="A1"; oi.bytes=3; oi.mode=AM_DIRECT; }
        } else if (!strcmp(op,"SUB")) {
            if (is_imm) { oi.op="A4"; oi.bytes=2; oi.mode=AM_IMM; }
            else        { oi.op="A3"; oi.bytes=3; oi.mode=AM_DIRECT; }
        }
        if (oi.mode == AM_IMPL) {// implied mode kontrolü
            write_s_line(fs, LC, oi.op, NULL, NULL, NULL);
            LC += 1;
            continue;
        }
        if (oi.mode == AM_IMM) {// immediate mode kontrolü
            const char *num = operand;
            if (num[0]=='#') num++;
            int ok=0; int v = parse_int(num,&ok);
            if (!ok) v=0;
            char b2[3]; snprintf(b2,3,"%02d", (v<0?0:v)%100);
            write_s_line(fs, LC, oi.op, b2, NULL, NULL); 
            LC += 2;
            continue;
        }
        if (oi.mode == AM_REL) {// relative mode kontrolü offset hesaplanır ve direct address table e eklemek için kullanılır
            dat_add(LC+1);
            int ok=0; int target = parse_int(operand,&ok);
            if (ok) {
                int rel_addr = target - (LC + 3);
                char hi[3], lo[3]; addr_to_bytes_dec(rel_addr,hi,lo);
                write_s_line(fs, LC, oi.op, hi, lo, NULL);
            } else {
                int idx = st_find(operand);
                if (idx>=0) {
                    int rel_addr = ST[idx].address - (LC + 3);
                    char hi[3], lo[3]; addr_to_bytes_dec(rel_addr,hi,lo);
                    write_s_line(fs, LC, oi.op, hi, lo, NULL);
                } else {
                    write_s_line(fs, LC, oi.op, "??", "??", operand);
                    frt_add(LC+1, operand);
                    hdrm_add('M', operand, LC+1);
                }
            }
            LC += 3;
            continue;
        }
        dat_add(LC+1); // direct address table e eklemek için kullanılır relocation için
        int ok=0; int addr = parse_int(operand,&ok); // operand değerini alınır
        if (ok) {
            char hi[3], lo[3]; addr_to_bytes_dec(addr,hi,lo);
            write_s_line(fs, LC, oi.op, hi, lo, NULL);
        } else {
            int idx = st_find(operand);
            if (idx>=0) {
                char hi[3], lo[3]; addr_to_bytes_dec(ST[idx].address,hi,lo);
                write_s_line(fs, LC, oi.op, hi, lo, NULL);
            } else {
                write_s_line(fs, LC, oi.op, "??", "??", operand);
                frt_add(LC+1, operand);
                hdrm_add('M', operand, LC+1);
            }
        }
        LC += 3;
    }
    fclose(in); // asm dosyası kapatılır
    fclose(fs); // .s dosyası kapatılır
    return 1; // başarılı döner
}
static int pass2(const char *sfile, const char *ofile, const char *tfile) { //pass2 de sembol kontrolü yapılır yeni sembol üretilmez
    FILE *in = fopen(sfile,"r"); // .s dosyasını okuma modunda açıyoruz
    if (!in) { perror("open s"); return 0; } // açıklmazsa devam edemez pass2 pass1 çıktısına bağlıdır
    FILE *out = fopen(ofile,"w"); // .o dosyası yazmak modunda açıyoruz
    if (!out) { perror("open o"); fclose(in); return 0; } // açılmazsa  açık olan .s dosyasını kapatıp pass2 yi sonlandırıyoruz
    char line[MAX_LINE]; // .s dosyasından okunan her satırı geçici olarak tutmak için kullanıyoruz
    while (fgets(line,sizeof(line),in)) { // .s dosyasını satır satır okuyoruz
        trim(line); //boşluklar temizlenir 
        if (is_blank(line)) continue; // boş satırlar atlanır
        int lc=0; // location counter değerini almak için lc değişkenini kullanıyoruz
        char b1[8]={0}, b2[8]={0}, b3[8]={0}; // b1 opcode b2 operand b3 adres veya immediate bytelarını temsil ediyor, byte alanları tutuluyor
        char sym[16]={0}; // pass1 de çözülmemiş sembol adını tutar

        char *semi = strstr(line, ";sym="); // pass1 de forward referance olan satırlara sym etiketi eklenmişti o etiketi arıyoruz
        if (semi) {// sembol adını alır
            strncpy(sym, semi+5, 15); sym[15]=0; //etiket içindeki sembol adını alıp sym değişkenine kopyalıyoruz +5 olması ;sym=5 kısmını atlamak için
            *semi = 0; // yorum kısmını tamamen koparıyoruz sadece makine kodu kalıyor
            trim(line); // yorumlar temizleniyor
        }
        int n = sscanf(line, "%d %7s %7s %7s", &lc, b1, b2, b3); // linelar okunur location counter opcode ve varsa iki bitlik adres alanları ayrıştırılıyor
        if (sym[0]) {  // forward referance olarak işaretlenmiş mi diye bakıyoruz
            int idx = st_find(sym); // forward referance sembolünü sembol table de aranır
            if (idx>=0) { //sembol table da bulunduysa adresi alınır
                char hi[3], lo[3]; // hi lo byte'larını tutar 
                int is_rel = (!strcmp(b1,"B1") || !strcmp(b1,"B2") || !strcmp(b1,"B3")); // relative kontrolu (branch) offset hesaplama
                if (is_rel) {// branch ise yapılıcak hesaplama farklı
                    int rel_addr = ST[idx].address - (lc + 3); // relative adresi hesaplanır sembol adresinden bir sonraki instructionu çıkartarak buluyoruz
                    addr_to_bytes_dec(rel_addr, hi, lo); // hi lo byte'larına çevirilir
                } else {
                    addr_to_bytes_dec(ST[idx].address, hi, lo); // direct adressing olduğu için aynen yazıyoruz
                }
                strcpy(b2, hi); // çözülen adress bytelarını ?? olan yerlere koyuyoruz
                strcpy(b3, lo); // çözülen adress bytelarını ?? olan yerlere koyuyoruz
            } else {
                strcpy(b2,"??"); // eğer çözülemezse ?? olarak bırakıyoruz
                strcpy(b3,"??"); // eğer çözülemezse ?? olarak bırakıyoruz
            }
        }
        fprintf(out, "%d %s", lc, b1); // .o dosyasına location counter ve opcode yazılıyor
        if (n>=3 && b2[0]) fprintf(out, " %s", b2); // hi byte'ı yazılır
        if (n>=4 && b3[0]) fprintf(out, " %s", b3); // lo byte'ı yazılır
        fprintf(out, "\n"); //instruction tamamlandıktan sonra bir sonraki satıra geçiyoruz
    }
    fclose(in); // .s dosyası kapatılır
    fclose(out); // .o dosyası kapatılır
    for (int i=0;i<HDRMN;i++) { // hdrm table a baştan sona bakıyoruz
        if (HDRMT[i].code=='D') { // d kaydına yani entrylere bakıyoruz
            int idx = st_find(HDRMT[i].symbol); // sembol tableda tanımlı mı değil mi diye kontrol ediyoruz
            if (idx>=0) HDRMT[i].address = ST[idx].address; // bulunursa adresi alınır hdrmye yazılır
            else HDRMT[i].address = -1; // yoksa adresi -1 yapılır
        }
    }
    FILE *ft = fopen(tfile,"w"); // .t dosyası yazma moduna açılır
    if (!ft) { perror("open t"); return 0; } // açılamazsa assembler durur
    fprintf(ft, "DAT %d\n", DATN); // direct address table a kaç eleman girileceği yazılır
    for (int i=0;i<DATN;i++) fprintf(ft, "%d\n", DAT[i].address); //relocation yapılcak her adres alanını .t dosyasına yazıyoruz
    fprintf(ft, "HDRM %d\n", HDRMN);
    for (int i=0;i<HDRMN;i++) { // tüm kayıtları dosyaya aktarıyoruz
        fprintf(ft, "%c %s %d\n", HDRMT[i].code, HDRMT[i].symbol, HDRMT[i].address); // kayıt tipi sembol adı ve adress bilgisi içerir
    }
    fclose(ft); // t dosyasını kapatıyoruz
    return 1;
}
static void replace_ext(const char *in, const char *newext, char *out, size_t outsz) { // verilen dosya adının uzantısını değiştirerek yeni dosya adı üretmek için
    strncpy(out, in, outsz-1); out[outsz-1]=0; // giriş dosya adı taşma olmaması için uzunluk kontrolü yaparak out dizisine kopyalıyoruz
    char *dot = strrchr(out,'.'); //dosya adındaki son noktayı buluyoruz bu nokta dosya uzantısının başladığı yeri gösterir, birden fazla nokta varsa diye strrchr kullanıyoruz
    if (dot) *dot = 0; // uzantı varsa uzantıyı siliyoruz sadece dosya adı içeriyor string
    strncat(out, newext, outsz-1-strlen(out)); // son olarak yeni uzantıyı ekliyoruz ve dosya adını oluşturuyoruz
}
int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr,"Usage: %s file.asm\n", argv[0]); // kullanım şekli yazılır
        return 1;
    }
    const char *asmfile = argv[1]; // asm dosyasının adı alınır
    char sfile[256], ofile[256], tfile[256];
    replace_ext(asmfile, ".s", sfile, sizeof(sfile)); // .s dosyasının adı alınır
    replace_ext(asmfile, ".o", ofile, sizeof(ofile)); // .o dosyasının adı alınır
    replace_ext(asmfile, ".t", tfile, sizeof(tfile)); // .t dosyasının adı alınır
    STN=FRTN=DATN=HDRMN=0;
    if (!pass1(asmfile, sfile)) return 1; // pass1 çalıştırılır
    if (!pass2(sfile, ofile, tfile)) return 1; // pass2 çalıştırılır
    printf("Generated: %s %s %s\n", sfile, ofile, tfile); // oluşturulan dosyaların adı yazılır 
    return 0;
}