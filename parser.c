#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAXSTACK 200
#define MAXTOK   200
#define MAXSYM   50
#define TOK_FILE "tokens.txt"

/* ================= NON-TERMINALS & TERMINALS ================= */
#define NNT 8  /* number of non-terminals */
#define NT  10 /* number of terminals */

const char *NON_TERMINALS[NNT] = {
    "P",            // 0
    "HDR",          // 1
    "STMT_LIST",    // 2
    "STMT",         // 3
    "LOOP_STMT",    // 4
    "PRINT_STMT",   // 5
    "DECL_STMT",    // 6
    "COMMENT_STMT"  // 7
};

const char *TERMINALS[NT] = {
    "INCLUDE_DIRECTIVE", // 0
    "VARIABLE",          // 1
    "FUNCTION",          // 2
    "LOOP_LABEL",        // 3
    "WHILE_CONDITION",   // 4
    "PRINTF_CALL",       // 5
    "STATEMENT_END",     // 6
    "COMMENT",           // 7
    "IDENTIFIER",        // 8
    "$"                  // 9 (end marker)
};

/*
Grammar (same as আগে):

1.  P            → HDR STMT_LIST
2.  HDR          → INCLUDE_DIRECTIVE
3.  STMT_LIST    → STMT STMT_LIST
4.  STMT_LIST    → e
5.  STMT         → LOOP_STMT
6.  STMT         → PRINT_STMT
7.  STMT         → DECL_STMT
8.  STMT         → COMMENT_STMT
9.  STMT         → STATEMENT_END
10. LOOP_STMT    → LOOP_LABEL WHILE_CONDITION STATEMENT_END
11. PRINT_STMT   → PRINTF_CALL STATEMENT_END
12. DECL_STMT    → VARIABLE STATEMENT_END
13. DECL_STMT    → FUNCTION STATEMENT_END
14. DECL_STMT    → IDENTIFIER STATEMENT_END
15. COMMENT_STMT → COMMENT
*/

/* =============== PARSING TABLE: parseTable[NonTerm][Term] =============== */
/* RHS as space-separated string. "e" = epsilon, "" = error. */
char *parseTable[NNT][NT] = {
    /* Row 0: P */
    {
        "HDR STMT_LIST", /* INCLUDE_DIRECTIVE */
        "",              /* VARIABLE */
        "",              /* FUNCTION */
        "",              /* LOOP_LABEL */
        "",              /* WHILE_CONDITION */
        "",              /* PRINTF_CALL */
        "",              /* STATEMENT_END */
        "",              /* COMMENT */
        "",              /* IDENTIFIER */
        ""               /* $ */
    },

    /* Row 1: HDR */
    {
        "INCLUDE_DIRECTIVE", /* INCLUDE_DIRECTIVE */
        "",                  /* VARIABLE */
        "",                  /* FUNCTION */
        "",                  /* LOOP_LABEL */
        "",                  /* WHILE_CONDITION */
        "",                  /* PRINTF_CALL */
        "",                  /* STATEMENT_END */
        "",                  /* COMMENT */
        "",                  /* IDENTIFIER */
        ""                   /* $ */
    },

    /* Row 2: STMT_LIST */
    {
        "",               /* INCLUDE_DIRECTIVE */
        "STMT STMT_LIST", /* VARIABLE */
        "STMT STMT_LIST", /* FUNCTION */
        "STMT STMT_LIST", /* LOOP_LABEL */
        "",               /* WHILE_CONDITION */
        "STMT STMT_LIST", /* PRINTF_CALL */
        "STMT STMT_LIST", /* STATEMENT_END */
        "STMT STMT_LIST", /* COMMENT */
        "STMT STMT_LIST", /* IDENTIFIER */
        "e"               /* $ (epsilon) */
    },

    /* Row 3: STMT */
    {
        "",               /* INCLUDE_DIRECTIVE */
        "DECL_STMT",      /* VARIABLE */
        "DECL_STMT",      /* FUNCTION */
        "LOOP_STMT",      /* LOOP_LABEL */
        "",               /* WHILE_CONDITION */
        "PRINT_STMT",     /* PRINTF_CALL */
        "STATEMENT_END",  /* STATEMENT_END */
        "COMMENT_STMT",   /* COMMENT */
        "DECL_STMT",      /* IDENTIFIER */
        ""                /* $ */
    },

    /* Row 4: LOOP_STMT */
    {
        "",                                        /* INCLUDE_DIRECTIVE */
        "",                                        /* VARIABLE */
        "",                                        /* FUNCTION */
        "LOOP_LABEL WHILE_CONDITION STATEMENT_END",/* LOOP_LABEL */
        "",                                        /* WHILE_CONDITION */
        "",                                        /* PRINTF_CALL */
        "",                                        /* STATEMENT_END */
        "",                                        /* COMMENT */
        "",                                        /* IDENTIFIER */
        ""                                         /* $ */
    },

    /* Row 5: PRINT_STMT */
    {
        "",                          /* INCLUDE_DIRECTIVE */
        "",                          /* VARIABLE */
        "",                          /* FUNCTION */
        "",                          /* LOOP_LABEL */
        "",                          /* WHILE_CONDITION */
        "PRINTF_CALL STATEMENT_END", /* PRINTF_CALL */
        "",                          /* STATEMENT_END */
        "",                          /* COMMENT */
        "",                          /* IDENTIFIER */
        ""                           /* $ */
    },

    /* Row 6: DECL_STMT */
    {
        "",                         /* INCLUDE_DIRECTIVE */
        "VARIABLE STATEMENT_END",   /* VARIABLE */
        "FUNCTION STATEMENT_END",   /* FUNCTION */
        "",                         /* LOOP_LABEL */
        "",                         /* WHILE_CONDITION */
        "",                         /* PRINTF_CALL */
        "",                         /* STATEMENT_END */
        "",                         /* COMMENT */
        "IDENTIFIER STATEMENT_END", /* IDENTIFIER */
        ""                          /* $ */
    },

    /* Row 7: COMMENT_STMT */
    {
        "",        /* INCLUDE_DIRECTIVE */
        "",        /* VARIABLE */
        "",        /* FUNCTION */
        "",        /* LOOP_LABEL */
        "",        /* WHILE_CONDITION */
        "",        /* PRINTF_CALL */
        "",        /* STATEMENT_END */
        "COMMENT", /* COMMENT */
        "",        /* IDENTIFIER */
        ""         /* $ */
    }
};

/* ==================== STACK ==================== */
char stack[MAXSTACK][MAXSYM];
int  top = -1;

void push(const char *sym) {
    if (top >= MAXSTACK - 1) {
        printf("Stack overflow!\n");
        return;
    }
    ++top;
    strcpy(stack[top], sym);
}

void pop() {
    if (top < 0) return;
    top--;
}

int isEmpty() {
    return (top < 0);
}

void print_stack() {
    int i;
    printf("STACK: ");
    for (i = 0; i <= top; i++) {
        printf("%s ", stack[i]);
    }
    printf("\n");
}

/* =================== HELPERS =================== */
int isNonTerminal(const char *sym) {
    int i;
    for (i = 0; i < NNT; i++) {
        if (strcmp(sym, NON_TERMINALS[i]) == 0)
            return 1;
    }
    return 0;
}

int getNTIndex(const char *nt) {
    int i;
    for (i = 0; i < NNT; i++) {
        if (strcmp(nt, NON_TERMINALS[i]) == 0)
            return i;
    }
    return -1;
}

int getTIndex(const char *t) {
    int i;
    for (i = 0; i < NT; i++) {
        if (strcmp(t, TERMINALS[i]) == 0)
            return i;
    }
    return -1;
}

/* split RHS string into symbols, return count */
int splitRHS(const char *rhs, char parts[][MAXSYM]) {
    int  count = 0;
    int  i = 0, j = 0;
    char temp[MAXSYM];

    if (rhs[0] == '\0')
        return 0;

    while (rhs[i] != '\0') {
        if (rhs[i] == ' ') {
            if (j > 0) {
                temp[j] = '\0';
                strcpy(parts[count++], temp);
                j = 0;
            }
        } else {
            temp[j++] = rhs[i];
        }
        i++;
    }
    if (j > 0) {
        temp[j] = '\0';
        strcpy(parts[count++], temp);
    }
    return count;
}

/* ============ TOKEN NORMALIZATION (lexer → parser tokens) ============ */
/* raw token নামকে grammar-er terminal এ map করি; use "" to skip */
void normalize_token(const char *raw, char *out) {
    /* header */
    if (strcmp(raw, "HEADER") == 0) {
        strcpy(out, "INCLUDE_DIRECTIVE");
        return;
    }

    /* built-in printf */
    if (strcmp(raw, "BUILTIN_PRINTF") == 0) {
        strcpy(out, "PRINTF_CALL");
        return;
    }

    /* statement terminator ".." */
    if (strcmp(raw, "SEMI_DOTS") == 0) {
        strcpy(out, "STATEMENT_END");
        return;
    }

    /* high-level tokens already matching grammar */
    if (strcmp(raw, "VARIABLE") == 0) {
        strcpy(out, "VARIABLE");
        return;
    }
    if (strcmp(raw, "FUNCTION") == 0) {
        strcpy(out, "FUNCTION");
        return;
    }
    if (strcmp(raw, "LOOP_LABEL") == 0) {
        strcpy(out, "LOOP_LABEL");
        return;
    }
    if (strcmp(raw, "WHILE_CONDITION") == 0 ||
        strcmp(raw, "WHILE_COND") == 0) {
        strcpy(out, "WHILE_CONDITION");
        return;
    }
    if (strcmp(raw, "COMMENT") == 0) {
        strcpy(out, "COMMENT");
        return;
    }
    if (strcmp(raw, "IDENTIFIER") == 0) {
        strcpy(out, "IDENTIFIER");
        return;
    }

    /* EOF token → parser e শুধু $ ব্যবহার করব */
    if (strcmp(raw, "EOF") == 0) {
        out[0] = '\0'; /* skip */
        return;
    }

    /* নিচেরগুলো low-level (type, main, paren, number, return, ইত্যাদি),
       grammar এ ব্যবহার করিনি, তাই skip করব */
    if (strcmp(raw, "TYPE_INT") == 0 ||
        strcmp(raw, "TYPE_DEC") == 0 ||
        strcmp(raw, "MAIN") == 0     ||
        strcmp(raw, "LPAREN") == 0   ||
        strcmp(raw, "RPAREN") == 0   ||
        strcmp(raw, "LBRACE") == 0   ||
        strcmp(raw, "RBRACE") == 0   ||
        strcmp(raw, "ASSIGN") == 0   ||
        strcmp(raw, "NUMBER") == 0   ||
        strcmp(raw, "COMMA") == 0    ||
        strcmp(raw, "KEYWORD_RETURN") == 0) {
        out[0] = '\0'; /* ignore for parser */
        return;
    }

    /* fallback: ধরে নিচ্ছি already grammar terminal */
    strcpy(out, raw);
}

/* =================== MAIN PARSER =================== */
int main(void) {
    char inputTokens[MAXTOK][MAXSYM];
    int  nTok = 0;
    int  i;

    /* -------- tokens.txt থেকে token পড়া -------- */
    FILE *fp = fopen(TOK_FILE, "r");
    if (!fp) {
        printf("Error: cannot open %s\n", TOK_FILE);
        return 1;
    }

    char line[256];
    char raw[MAXSYM], norm[MAXSYM];

    while (nTok < MAXTOK - 1 && fgets(line, sizeof(line), fp)) {
        /* ধরছি প্রতিটা লাইনের প্রথম word হচ্ছে token name */
        if (sscanf(line, "%49s", raw) != 1)
            continue;

        normalize_token(raw, norm);

        /* যেগুলো grammar-এ লাগে না (norm = ""), skip */
        if (norm[0] == '\0')
            continue;

        strcpy(inputTokens[nTok++], norm);
    }
    fclose(fp);

    /* end marker যোগ করছি */
    strcpy(inputTokens[nTok++], "$");

    if (nTok == 0) {
        printf("No tokens found in %s\n", TOK_FILE);
        return 0;
    }

    printf("Tokens (normalized) from %s:\n", TOK_FILE);
    for (i = 0; i < nTok; i++) {
        printf("%s ", inputTokens[i]);
    }
    printf("\n\n");

    /* initialise stack: bottom = $, top = start symbol P */
    top = -1;
    push("$");
    push("P");

    int ip    = 0; /* input pointer */
    int error = 0;

    printf("===== LL(1) PARSING STARTED =====\n");

    while (!isEmpty()) {
        char X[MAXSYM];
        strcpy(X, stack[top]);       /* top-of-stack */
        char *a = inputTokens[ip];   /* current lookahead */

        print_stack();
        printf("INPUT: ");
        for (i = ip; i < nTok; i++) {
            printf("%s ", inputTokens[i]);
        }
        printf("\n");
        printf("TOP: %s, LOOKAHEAD: %s\n\n", X, a);

        if (strcmp(X, "$") == 0) {
            if (strcmp(a, "$") == 0) {
                /* accept */
                pop();
                break;
            } else {
                printf("Error: stack has $, but input not finished.\n");
                error = 1;
                break;
            }
        }

        if (!isNonTerminal(X)) {
            /* X is terminal */
            if (strcmp(X, a) == 0) {
                /* match */
                printf("Match terminal: %s\n\n", a);
                pop();
                ip++;
            } else {
                printf("Error: expected terminal '%s' but found '%s'\n", X, a);
                error = 1;
                break;
            }
        } else {
            /* X is non-terminal: consult parse table */
            int row = getNTIndex(X);
            int col = getTIndex(a);

            if (row < 0 || col < 0) {
                printf("Error: unknown symbol (row=%d col=%d)\n", row, col);
                error = 1;
                break;
            }

            char *rhs = parseTable[row][col];
            if (rhs[0] == '\0') {
                printf("Error: no production for [%s, %s]\n", X, a);
                error = 1;
                break;
            }

            printf("Apply production: %s -> %s\n", X, rhs);
            pop(); /* pop X */

            if (strcmp(rhs, "e") != 0) {
                /* push RHS symbols in reverse order */
                char parts[10][MAXSYM];
                int  count = splitRHS(rhs, parts);
                for (i = count - 1; i >= 0; i--) {
                    push(parts[i]);
                }
            }
        }

        printf("-----------------------------------------\n");
    }

    if (!error && ip == nTok && isEmpty()) {
        printf("\n*** INPUT ACCEPTED by LL(1) parser ***\n");
    } else if (!error) {
        printf("\n*** INPUT REJECTED (stack/input mismatch) ***\n");
    } else {
        printf("\n*** INPUT REJECTED (parsing error) ***\n");
    }

    return 0;
}
