#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#define MAX_LEX 256
/* ================= INPUT CLASSES (18) ================= */
enum {
C_UNDERSCORE = 0, C_LETTER, C_DIGIT, C_DOT, C_LESS, C_SLASH, C_HASH,
C_COLON, C_SEMICOLON, C_OPEN_PAREN, C_CLOSE_PAREN, C_PLUS,
C_STAR, C_SPACE, C_TAB, C_NEWLINE, C_OTHER_PUNC, C_OTHER,
NUM_INPUT_CLASSES
};
/* ================= DFA STATES (77) ================= */
enum {
S_START=0,
S_HASH, S_I, S_IN, S_INC, S_INCL, S_INCLU, S_INCLUD,
S_INCLUDE, S_INCLUDE_LT, S_INCLUDE_STDIO,
S_INCLUDE_DOT, S_INCLUDE_H, S_INCLUDE_GT,
S_COMMENT_START, S_COMMENT_BODY,
S_VAR_START, S_VAR_LETTERS, S_VAR_DIGIT, S_VAR_LAST_LETTER,
S_FUNC_LETTERS, S_FUNC_F, S_FUNC_N,
S_LOOP_L, S_LOOP_LO, S_LOOP_LOO, S_LOOP_LOOP,
S_LOOP_UNDERSCORE, S_LOOP_NAME, S_LOOP_DIG1,
S_LOOP_DIG2, S_LOOP_COLON,
S_WHILE_VAR, S_WHILE_LESS, S_WHILE_NUM,
S_WHILE_DOT1, S_WHILE_DOT2,
S_PRINT_P, S_PRINT_PR, S_PRINT_PRI, S_PRINT_PRIN,
S_PRINT_PRINT, S_PRINT_OPEN, S_PRINT_BODY, S_PRINT_CLOSE,
S_DOT1, S_DOT2,
S_ID, S_ID_BODY,
S_WS,
S_ACCEPT_VAR, S_ACCEPT_FUNC, S_ACCEPT_LOOP,
S_ACCEPT_WHILE, S_ACCEPT_PRINT, S_ACCEPT_STMT_END,
S_ACCEPT_INCLUDE, S_ACCEPT_COMMENT, S_ACCEPT_ID,
S_DEAD,
NUM_STATES
};
/* ================= TOKEN NAMES ================= */
const char *TOKEN_NAMES[NUM_STATES] = {
[S_ACCEPT_VAR] = "VARIABLE",
[S_ACCEPT_FUNC] = "FUNCTION",
[S_ACCEPT_LOOP] = "LOOP_LABEL",
[S_ACCEPT_WHILE] = "WHILE_CONDITION",
[S_ACCEPT_PRINT] = "PRINTF_CALL",
[S_ACCEPT_STMT_END] = "STATEMENT_END",
[S_ACCEPT_INCLUDE] = "INCLUDE_DIRECTIVE",
[S_ACCEPT_COMMENT] = "COMMENT",
[S_ACCEPT_ID] = "IDENTIFIER"
};
/* =========================================================
CHARACTER → INPUT CLASS TABLE
(ক োনও if/else নে ই, pure table lookup)
========================================================= */
static const unsigned char CHAR_CLASS[256] = {
/* default: OTHER */
[0 ... 255] = C_OTHER,
['_'] = C_UNDERSCORE,
/* digits */
['0'] = C_DIGIT, ['1'] = C_DIGIT, ['2'] = C_DIGIT, ['3'] = C_DIGIT,
['4'] = C_DIGIT, ['5'] = C_DIGIT, ['6'] = C_DIGIT, ['7'] = C_DIGIT,
['8'] = C_DIGIT, ['9'] = C_DIGIT,
/* upper letters */
['A'] = C_LETTER, ['B'] = C_LETTER, ['C'] = C_LETTER, ['D'] = C_LETTER,
['E'] = C_LETTER, ['F'] = C_LETTER, ['G'] = C_LETTER, ['H'] = C_LETTER,
['I'] = C_LETTER, ['J'] = C_LETTER, ['K'] = C_LETTER, ['L'] = C_LETTER,
['M'] = C_LETTER, ['N'] = C_LETTER, ['O'] = C_LETTER, ['P'] = C_LETTER,
['Q'] = C_LETTER, ['R'] = C_LETTER, ['S'] = C_LETTER, ['T'] = C_LETTER,
['U'] = C_LETTER, ['V'] = C_LETTER, ['W'] = C_LETTER, ['X'] = C_LETTER,
['Y'] = C_LETTER, ['Z'] = C_LETTER,
/* lower letters */
['a'] = C_LETTER, ['b'] = C_LETTER, ['c'] = C_LETTER, ['d'] = C_LETTER,
['e'] = C_LETTER, ['f'] = C_LETTER, ['g'] = C_LETTER, ['h'] = C_LETTER,
['i'] = C_LETTER, ['j'] = C_LETTER, ['k'] = C_LETTER, ['l'] = C_LETTER,
['m'] = C_LETTER, ['n'] = C_LETTER, ['o'] = C_LETTER, ['p'] = C_LETTER,
['q'] = C_LETTER, ['r'] = C_LETTER, ['s'] = C_LETTER, ['t'] = C_LETTER,
['u'] = C_LETTER, ['v'] = C_LETTER, ['w'] = C_LETTER, ['x'] = C_LETTER,
['y'] = C_LETTER, ['z'] = C_LETTER,
/* single-char tokens */
['.'] = C_DOT,
['<'] = C_LESS,
['/'] = C_SLASH,
['#'] = C_HASH,
[':'] = C_COLON,
[';'] = C_SEMICOLON,
['('] = C_OPEN_PAREN,
[')'] = C_CLOSE_PAREN,
['+'] = C_PLUS,
['*'] = C_STAR,
[' '] = C_SPACE,
['\t'] = C_TAB,
['\n'] = C_NEWLINE,
/* other punctuation (not listed above) will be C_OTHER_PUNC.
But since static table can't “check”, we list the common ones: */
['!'] = C_OTHER_PUNC,
['"'] = C_OTHER_PUNC,
['%'] = C_OTHER_PUNC,
['&'] = C_OTHER_PUNC,
['\'']= C_OTHER_PUNC,
[','] = C_OTHER_PUNC,
['-'] = C_OTHER_PUNC,
['/'] = C_SLASH, /* already set above */
['='] = C_OTHER_PUNC,
['?'] = C_OTHER_PUNC,
['['] = C_OTHER_PUNC,
[']'] = C_OTHER_PUNC,
['{'] = C_OTHER_PUNC,
['}'] = C_OTHER_PUNC,
['|'] = C_OTHER_PUNC,
['^'] = C_OTHER_PUNC,
['~'] = C_OTHER_PUNC
};
/* pure table lookup: kono comparison nei */
static inline int get_input_class(unsigned char c){
return CHAR_CLASS[c];
}
/* ================= DFA TABLE ================= */
int DFA[NUM_STATES][NUM_INPUT_CLASSES] = {
/* ---- S_START ---- */
{
S_VAR_START, /* UNDERSCORE */
S_ID, /* LETTER */
S_WHILE_NUM, /* DIGIT */
S_DOT1, /* DOT */
S_DEAD, /* LESS (handled later if needed) */
S_COMMENT_START, /* SLASH */
S_HASH, /* HASH */
S_DEAD, /* COLON */
S_DEAD, /* SEMICOLON */
S_PRINT_OPEN, /* '(' */
S_PRINT_CLOSE,/* ')' */
S_DEAD, /* PLUS */
S_DEAD, /* STAR */
S_WS, /* SPACE */
S_WS, /* TAB */
S_WS, /* NEWLINE */
S_DEAD, /* OTHER_PUNC */
S_DEAD /* OTHER */
},
/* ---- S_HASH ---- */
{
S_DEAD, S_I, S_DEAD, S_DEAD, S_DEAD, S_DEAD,
S_DEAD, S_DEAD, S_DEAD, S_DEAD, S_DEAD, S_DEAD,
S_DEAD, S_DEAD, S_DEAD, S_DEAD, S_DEAD, S_DEAD
},
/* ---- INCLUDE CHAIN ---- */
{ S_DEAD,S_IN,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD
,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
{ S_DEAD,S_INC,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD
,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
{ S_DEAD,S_INCL,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD
,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
{
S_DEAD,S_INCLU,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
{
S_DEAD,S_INCLUD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
{
S_DEAD,S_INCLUDE,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
/* INCLUDE < */
{
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_INCLUDE_LT,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
/* INCLUDE <stdio */
{
S_DEAD,S_INCLUDE_STDIO,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
/* INCLUDE <stdio. */
{
S_DEAD,S_DEAD,S_DEAD,S_INCLUDE_DOT,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD
,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
/* INCLUDE <stdio.h */
{
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD
,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD},
/* INCLUDE > ACCEPT */
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_INCLUDE },
/* ---- COMMENTS ---- */
{
S_DEAD,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,
S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,
S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,
S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY },
{
S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,
S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,
S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,S_COMMENT_BODY,
S_ACCEPT_COMMENT,S_COMMENT_BODY,S_COMMENT_BODY },
/* ---- VARIABLES ---- */
{
S_VAR_START,S_VAR_LETTERS,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_DEAD,S_VAR_LETTERS,S_VAR_DIGIT,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_DEAD,S_ACCEPT_VAR,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_ACCEPT_VAR,S_ACCEPT_VAR,S_ACCEPT_VAR,S_ACCEPT_VAR,S_ACCEPT_VAR },
/* ---- FUNCTIONS ---- */
{
S_DEAD,S_FUNC_LETTERS,S_FUNC_LETTERS,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_DEAD,S_FUNC_N,S_FUNC_LETTERS,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_FUNC },
/* ---- LOOP LABEL ---- */
{ S_DEAD,S_LOOP_LO,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ S_DEAD,S_LOOP_LOO,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ S_DEAD,S_LOOP_LOOP,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_LOOP_UNDERSCORE,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_LOOP_UNDERSCORE,S_LOOP_NAME,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_DEAD,S_LOOP_NAME,S_LOOP_DIG1,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ S_DEAD,S_LOOP_DIG2,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_LOOP_COLON,S_DEAD
,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_LOOP },
/* ---- WHILE ---- */
{
S_VAR_START,S_WHILE_VAR,S_WHILE_VAR,S_DOT1,S_WHILE_LESS,S_DEAD,S_DEAD,
S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_ACCEPT_WHILE,S_ACCEPT_WHILE,S_ACCEPT_WHILE,S_ACCEPT_WHILE,S_ACCEPT_WHILE },
{ S_DEAD,S_DEAD,S_WHILE_NUM,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_DEAD,S_DEAD,S_WHILE_NUM,S_WHILE_DOT1,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_ACCEPT_WHILE,S_ACCEPT_WHILE,S_ACCEPT_WHILE,S_ACCEPT_WHILE,S_ACCEPT_WHILE },
{
S_DEAD,S_DEAD,S_DEAD,S_WHILE_DOT2,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_WHILE },
/* ---- PRINTF ---- */
{ S_DEAD,S_PRINT_PR,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ S_DEAD,S_PRINT_PRI,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ S_DEAD,S_PRINT_PRIN,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{
S_DEAD,S_PRINT_PRINT,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_PRINT_OPEN,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD
},
{ S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,
S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_CLOSE,S_PRINT_BODY,
S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,
S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY },
{ S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,
S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_CLOSE,S_PRINT_BODY,
S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY,
S_PRINT_BODY,S_PRINT_BODY,S_PRINT_BODY },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_PRINT },
/* ---- STATEMENT END ---- */
{ S_DEAD,S_DEAD,S_DEAD,S_DOT2,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_STMT_END },
/* ---- IDENTIFIERS ---- */
{
S_ID_BODY,S_ID_BODY,S_ID_BODY,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_DEAD,
S_DEAD,S_DEAD,S_DEAD,S_DEAD,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID },
{
S_ID_BODY,S_ID_BODY,S_ID_BODY,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,
S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID
,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID,S_ACCEPT_ID },
/* ---- WS ---- */
{
S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS,S_WS },
/* ---- ACCEPT ---- */
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_VAR },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_FUNC },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_LOOP },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_WHILE },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_PRINT },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_STMT_END },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_INCLUDE },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_COMMENT },
{ [0 ... NUM_INPUT_CLASSES-1] = S_ACCEPT_ID },
/* ---- DEAD ---- */
{ [0 ... NUM_INPUT_CLASSES-1] = S_DEAD }
};
/* ================= ACCEPT CHECK ================= */
int is_accept_state(int st){
return (st==S_ACCEPT_VAR || st==S_ACCEPT_FUNC ||
st==S_ACCEPT_LOOP || st==S_ACCEPT_WHILE ||
st==S_ACCEPT_PRINT || st==S_ACCEPT_STMT_END ||
st==S_ACCEPT_INCLUDE || st==S_ACCEPT_COMMENT ||
st==S_ACCEPT_ID);
}
const char* get_token_name(int st){
if(st>=0 && st<NUM_STATES && TOKEN_NAMES[st]!=NULL)
return TOKEN_NAMES[st];
return "UNKNOWN";
}
/* ================= DEBUG BLOCK ================= */
void print_debug(char c,int cls,int prev,int next){
printf("-------------------------------\n");
printf("[CHAR] '%c' (%d)\n",c,(int)c);
printf("[CLASS] %d\n",cls);
printf("[STATE] %d → %d\n",prev,next);
printf("-------------------------------\n");
}
/* ================= ACCEPT BLOCK ================= */
void print_accept(const char *lex,int final){
printf("========================================\n");
printf("TOKEN ACCEPTED\n");
printf("----------------------------------------\n");
printf("LEXEME : %s\n",lex);
printf("TYPE : %s\n", get_token_name(final));
printf("LENGTH : %zu\n",strlen(lex));
printf("FINAL : STATE %d\n",final);
printf("========================================\n");
}
/* ================= TOKENIZE ================= */
void tokenize(FILE *fp){
int state=S_START;
int c;
char lex[MAX_LEX];
int idx=0;
int tokenCount[NUM_STATES]={0};
while((c=fgetc(fp))!=EOF){
int cls = get_input_class((unsigned char)c); /* শুধুtable lookup */
int next = DFA[state][cls]; /* pure DFA transition */
print_debug(c,cls,state,next);
if(next==S_DEAD){
if(is_accept_state(state)){
lex[idx]='\0';
print_accept(lex,state);
tokenCount[state]++;
}
idx=0;
lex[idx++]=c;
state=DFA[S_START][cls];
if(state==S_DEAD){
printf("INVALID CHAR: %c\n",c);
idx=0;
state=S_START;
}
continue;
}
lex[idx++]=c;
state=next;
if(is_accept_state(state)){
lex[idx]='\0';
print_accept(lex,state);
tokenCount[state]++;
idx=0;
state=S_START;
}
}
if(idx>0 && is_accept_state(state)){
lex[idx]='\0';
print_accept(lex,state);
tokenCount[state]++;
}
printf("\n============= TOKEN SUMMARY =============\n");
for(int i=0;i<NUM_STATES;i++){
if(TOKEN_NAMES[i]!=NULL && tokenCount[i]>0){
printf("%-20s : %d\n",TOKEN_NAMES[i],tokenCount[i]);
}
}
printf("=========================================\n");
}
/* ================= MAIN ================= */
int main(void){
FILE *fp=fopen("source.txt","r");
if(!fp){
printf("Error: cannot open source.txt\n");
return 1;
}
tokenize(fp);
fclose(fp);
return 0;
}
