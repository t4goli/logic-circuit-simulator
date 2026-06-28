#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#define MXV 2048
#define MXN 17
#define MXPAR 128
#define MXG 4096
typedef enum { AND, OR, NAND, NOR, XOR, NOT, PASS, DECODER, MULTIPLEXER } kind_t;
typedef struct {
    kind_t k;
    int s;
    int pc;
    int pars[MXPAR];
    int outs[MXPAR];
    int oc;
} GTA;
char vn[MXV][MXN];
int vc = 0;
int gvid(char *n) {
    if (strcmp(n, "0") ==0) return -1;
    if (strcmp(n, "1") == 0) return -2;
    if (strcmp(n, "_") == 0) return -3;
    for (int i = 0; i < vc; i++) {
        if (strcmp(vn[i], n) == 0) return i;
    }
    strcpy(vn[vc], n);
    return vc++;
}
GTA gtas[MXG];
int gc= 0;
int iv[64], ov[256], ni = 0, nouts = 0;
int gd[MXG][MXG] = {0};
int ind[MXG] = {0};
int gv(int id, int *vs) {
    if (id == -1) return 0;
    if (id == -2) return 1;
    return vs[id];
}
void aGTA(kind_t k, int s, int pc, int *pars, int *outs, int oc) {
    GTA *g = &gtas[gc++];
    g->k = k;
    g->s =s;
    g->pc = pc;
    memcpy(g->pars, pars, sizeof(int) * pc);
    memcpy(g->outs, outs, sizeof(int) * oc);
    g->oc = oc;
}
void sGTA(GTA *g, int *vs) {
    int *p = g->pars;
    switch (g->k) {
        case AND: if (p[2]!= -3) vs[p[2]] = gv(p[0], vs) & gv(p[1], vs); break;
        case OR: if (p[2] != -3) vs[p[2]] = gv(p[0], vs) | gv(p[1], vs); break;
        case NAND: if (p[2] != -3) vs[p[2]] = !(gv(p[0], vs) & gv(p[1], vs)); break;
        case NOR: if (p[2] != -3) vs[p[2]] = !(gv(p[0], vs) | gv(p[1], vs)); break;
        case XOR: if (p[2] != -3) vs[p[2]] = gv(p[0], vs) ^ gv(p[1], vs); break;
        case NOT: if (p[1] != -3) vs[p[1]] = !gv(p[0], vs); break;
        case PASS: if (p[1] != -3) vs[p[1]] = gv(p[0], vs); break;
        case DECODER: {
            int idx = 0;
            for (int i= 0; i < g->s; i++) idx = (idx << 1) | gv(p[i], vs);
            for (int i = 0; i < (1 << g->s); i++) {
                int oid = p[g->s + i];
                if (oid != -3) vs[oid] = (i ==idx) ? 1 : 0;
            }
            break;
        }
        case MULTIPLEXER: {
            int idx =0;
            for (int i = 0; i < g->s; i++) idx = (idx << 1) | gv(p[(1 << g->s) + i], vs);
            int out = p[g->pc - 1];
            if (idx >= 0 && idx < (1 << g->s)) {
                int din = p[idx];
                if (out != -3) vs[out] = gv(din, vs);
            }
            break;
        }
    }
}

void top(int *sgtas) {
    int q[MXG];
    int f = 0;
    int b= 0;
    int idx = 0;
    for (int i = 0; i < gc; ++i) {
        if (ind[i] == 0) {
            q[b] = i;
            b++;
        }
    }
    while (f !=b) {
        int curry = q[f];
        f++;
        sgtas[idx] = curry;
        idx++;
        for (int i = 0; i < gc; ++i) {
            if (gd[i][curry] != 0) {
                --ind[i];
                if (ind[i] == 0) {
                    q[b] = i;
                    b++;
                }
            }
        }
    }
    if (idx == gc)
        return;

    fprintf(stderr, "Top failed:\n");
    exit(1);
}

int main(int argc, char *argv[]) {
    if (argc !=2) {
        fprintf(stderr, "wrong usage\n");
        return 1;
    }
    FILE *fp = fopen(argv[1], "r");
    if (!fp) {
        perror("file messed up");
        return 1;
    }
    char w[MXN];
    while (fscanf(fp, " %16s", w) == 1) {
        if (!strcmp(w, "INPUT")) {
            fscanf(fp, " %d", &ni);
            for (int i =0; i < ni; ++i) {
                fscanf(fp, " %16s", w);
                iv[i] = gvid(w);
            }
        } else if (!strcmp(w, "OUTPUT")) {
            fscanf(fp, " %d", &nouts);
            for (int i = 0; i < nouts; ++i) {
                fscanf(fp, " %16s", w);
                ov[i]= gvid(w);
            }
        } else {
            kind_t k;
            if (!strcmp(w, "AND")) k = AND;
            else if (!strcmp(w, "OR")) k = OR;
            else if (!strcmp(w, "NAND")) k = NAND;
            else if (!strcmp(w, "NOR")) k = NOR;
            else if (!strcmp(w, "XOR")) k = XOR;
            else if (!strcmp(w, "NOT")) k = NOT;
            else if (!strcmp(w, "PASS")) k =PASS;
            else if (!strcmp(w, "DECODER")) k = DECODER;
            else if (!strcmp(w, "MULTIPLEXER")) k = MULTIPLEXER;
            else {
                fprintf(stderr, "don't know gate: %s\n", w);
                exit(1);
            }
            int s = 0, pc = 0, oc =0;
            int *pars = malloc(sizeof(int) * MXPAR);
            int *outs = malloc(sizeof(int) * MXPAR);
            if (k == DECODER || k == MULTIPLEXER) {
                fscanf(fp, " %d", &s);
                if (k == DECODER) {
                    for (int i = 0; i < s; ++i) {
                        fscanf(fp, " %16s", w);
                        pars[pc++] = gvid(w);
                    }
                    for (int i = 0; i < (1 << s); ++i) {
                        fscanf(fp, " %16s", w);
                        int id = gvid(w);
                        pars[pc++] = id;
                        if (id != -3) outs[oc++] = id;
                    }
                } else {
                    int tot = (1 << s) + s + 1;
                    for (int i = 0; i < tot; ++i) {
                        fscanf(fp, " %16s", w);
                        int id = gvid(w);
                        pars[pc++] = id;
                        if (i == tot - 1 && id != -3) outs[oc++] = id;
                    }
                }
            } else {
                int e = (k == NOT || k ==PASS) ? 2 : 3;
                for (int i = 0; i < e; ++i) {
                    fscanf(fp, " %16s", w);
                    int id = gvid(w);
                    pars[pc++] = id;
                    if (i == e - 1 && id != -3) outs[oc++] = id;
                }
            }
            aGTA(k, s, pc, pars, outs, oc);
            free(pars);
            free(outs);
        }
    }
    for (int i = 0; i < gc; ++i) {
        for (int j = 0; j < gc; ++j) {
            if (i == j) continue;
            for (int x = 0; x < gtas[i].pc; ++x) {
                for (int y = 0; y < gtas[j].oc; ++y) {
                    if (gtas[i].pars[x]== gtas[j].outs[y] && !gd[i][j]) {
                        gd[i][j] = 1;
                        ind[i]++;
                    }
                }
            }
        }
    }
    int sortGTAS[MXG];
    top(sortGTAS);
    int tr = 1 << ni;
    int *vs = calloc(MXV, sizeof(int));
    for (int r = 0; r < tr; ++r) {
        memset(vs, 0, MXV * sizeof(int));
        for (int i = 0; i < ni; ++i) {
            vs[iv[i]] = (r >> (ni - i - 1)) & 1;
            printf("%d ", vs[iv[i]]);
        }
        for (int i = 0; i < gc; ++i) {
            sGTA(&gtas[sortGTAS[i]], vs);
        }
        printf("|");
        for (int i = 0; i < nouts; ++i) {
            printf(" %d", vs[ov[i]]);
        }
        printf("\n");
    }
    
    free(vs);
    fclose(fp);
    return 0;
}
