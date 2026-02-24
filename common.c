#include "common.h"
const OpcodeInfo OPCODES[] = {
    {"ADD", "A1", 3, AM_DIRECT},
    {"ADD", "A2", 2, AM_IMM},
    {"BEQ", "B1", 3, AM_REL},
    {"BGT", "B2", 3, AM_REL},
    {"BLT", "B3", 3, AM_REL},
    {"CLL", "C1", 3, AM_DIRECT},
    {"DEC", "D1", 1, AM_IMPL},
    {"INC", "D2", 1, AM_IMPL},
    {"JMP", "B4", 3, AM_DIRECT},
    {"LDA", "E1", 3, AM_DIRECT},
    {"LDA", "E2", 2, AM_IMM},
    {"RET", "C2", 1, AM_IMPL},
    {"STA", "F1", 3, AM_DIRECT},
    {"SUB", "A3", 3, AM_DIRECT},
    {"SUB", "A4", 2, AM_IMM},
    {"HLT", "FE", 1, AM_IMPL},
};
const int OPCODES_N = (int)(sizeof(OPCODES)/sizeof(OPCODES[0]));
void trim(char *s) {
    if (!s) return;
    int n = (int)strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' || isspace((unsigned char)s[n-1]))) s[--n] = 0;
    int i = 0;
    while (s[i] && isspace((unsigned char)s[i])) i++;
    if (i > 0) memmove(s, s+i, strlen(s+i)+1);
}
void strip_comment(char *s) {
    if (!s) return;
    for (int i = 0; s[i]; i++) {
        if (s[i] == ';') { s[i] = 0; break; }
    }
}
int is_blank(const char *s) {
    if (!s) return 1;
    while (*s) {
        if (!isspace((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}
int lookup_opcode(const char *mn, OpcodeInfo *out) {
    for (int i = 0; i < OPCODES_N; i++) {
        if (strcmp(OPCODES[i].mn, mn) == 0) {
            if (out) *out = OPCODES[i];
            return 1;
        }
    }
    return 0;
}
void addr_to_bytes_dec(int addr, char out_hi[3], char out_lo[3]) {
    if (addr < 0) addr = 0;
    int hi = addr / 100;
    int lo = addr % 100;
    snprintf(out_hi, 3, "%02d", hi % 100); 
    snprintf(out_lo, 3, "%02d", lo);
}
int bytes_dec_to_addr(const char hi[3], const char lo[3]) {
    int h = 0, l = 0;
    if (hi && isdigit((unsigned char)hi[0]) && isdigit((unsigned char)hi[1])) h = (hi[0]-'0')*10 + (hi[1]-'0');
    if (lo && isdigit((unsigned char)lo[0]) && isdigit((unsigned char)lo[1])) l = (lo[0]-'0')*10 + (lo[1]-'0');
    return h*100 + l;
}
int parse_int(const char *s, int *ok) {
    if (ok) *ok = 0;
    if (!s) return 0;
    while (isspace((unsigned char)*s)) s++;
    int sign = 1;
    if (*s == '-') { sign = -1; s++; }
    if (!isdigit((unsigned char)*s)) return 0;
    long v = 0;
    while (isdigit((unsigned char)*s)) { v = v*10 + (*s - '0'); s++; }
    if (ok) *ok = 1;
    return (int)(sign * v);
}
void parse_asm_fields(const char *line_in, char label[10], char op[16], char operand[64]) {
    label[0] = op[0] = operand[0] = 0;
    char line[MAX_LINE];
    strncpy(line, line_in, MAX_LINE-1);
    line[MAX_LINE-1] = 0;
    strip_comment(line);
    trim(line);
    if (is_blank(line)) return;
    char *p = line;
    char t1[64]={0}, t2[64]={0}, t3[128]={0};
    int idx=0;
    while (*p && isspace((unsigned char)*p)) p++;
    while (*p && !isspace((unsigned char)*p) && idx < 63) t1[idx++] = *p++;
    t1[idx]=0;
    while (*p && isspace((unsigned char)*p)) p++;
    idx=0;
    while (*p && !isspace((unsigned char)*p) && idx < 63) t2[idx++] = *p++;
    t2[idx]=0;
    while (*p && isspace((unsigned char)*p)) p++;
    strncpy(t3, p, sizeof(t3)-1);
    trim(t3);
    if (t1[0]==0) return;
    if (strchr(t1, ':')) {
        char *c = strchr(t1, ':');
        *c = 0;
        strncpy(label, t1, 9); label[9]=0;
        strncpy(op, t2, 15); op[15]=0;
        strncpy(operand, t3, 63); operand[63]=0;
        return;
    }
    OpcodeInfo tmp;
    int t1_is_opcode = lookup_opcode(t1, &tmp);
    int t2_is_opcode = (t2[0] && lookup_opcode(t2, &tmp));
    int t1_is_pseudo = (!strcmp(t1,"PROG")||!strcmp(t1,"START")||!strcmp(t1,"END")||!strcmp(t1,"ENTRY")||!strcmp(t1,"EXTREF")||!strcmp(t1,"BYTE")||!strcmp(t1,"WORD"));
    int t2_is_pseudo = (!strcmp(t2,"PROG")||!strcmp(t2,"START")||!strcmp(t2,"END")||!strcmp(t2,"ENTRY")||!strcmp(t2,"EXTREF")||!strcmp(t2,"BYTE")||!strcmp(t2,"WORD"));
    if (!t1_is_opcode && !t1_is_pseudo && (t2_is_opcode || t2_is_pseudo)) {
        strncpy(label, t1, 9); label[9]=0;
        strncpy(op, t2, 15); op[15]=0;
        strncpy(operand, t3, 63); operand[63]=0;
    } else {
        strncpy(op, t1, 15); op[15]=0;
        strncpy(operand, t2, 63); operand[63]=0;
        if (t3[0]) {
            char comb[64]={0};
            snprintf(comb, sizeof(comb), "%s %s", t2, t3);
            strncpy(operand, comb, 63); operand[63]=0;
        }
    }
}
int split_csv(const char *s, char items[][10], int max_items) {
    int count = 0;
    if (!s) return 0;
    char buf[128];
    strncpy(buf, s, sizeof(buf)-1);
    buf[sizeof(buf)-1]=0;
    trim(buf);
    if (buf[0]==0) return 0;
    char *p = buf;
    while (*p && count < max_items) {
        while (*p && (isspace((unsigned char)*p) || *p==',')) p++;
        if (!*p) break;
        char tok[16]={0};
        int i=0;
        while (*p && *p!=',' && !isspace((unsigned char)*p) && i < 9) tok[i++] = *p++;
        tok[i]=0;
        if (tok[0]) {
            strncpy(items[count], tok, 9);
            items[count][9]=0;
            count++;
        }
        while (*p && *p!=',') p++;
    }
    return count;
}