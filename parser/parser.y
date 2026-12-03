%{
#include <stdio.h>
#include <stdlib.h>

#include "util.h"
#include "../semantico/symtab.h"
#include "../semantico/analyze.h"

int yylex(void);
void yyerror(const char *s);

extern FILE *yyin;
extern int line;
extern char *yytext;

int erros_lexicos=0;
int erros_sintaticos=0;

#define YYSTYPE TreeNode *
static TreeNode * finalTree;
%}

%token ID NUM
%token SOM SUB MUL DIV MEN_Q MEN_IG_Q MAI_Q MAI_IG_Q IGL DIF ATR
%token PEV VIR PAR_ESQ PAR_DIR COL_ESQ COL_DIR CHV_ESQ CHV_DIR
%token ELSE IF INT RETURN VOID WHILE

%start programa

%%

programa           : declaracao_lista
                        { finalTree = $1;}
                   ;

declaracao_lista   : declaracao_lista declaracao
                        { TreeNode * t = $1;
                          if (t != NULL) {
                              while (t->sibling != NULL) t = t->sibling;
                              t->sibling = $2;
                              $$ = $1;
                          }
                          else
                              $$ = $2;
                        }
                   | declaracao
                        { $$ = $1; }
                   ;

declaracao         : var_declaracao
                        { $$ = $1; }
                   | fun_declaracao
                        { $$ = $1; }
                   | error PEV
                        { yyerrok; $$ = NULL; }
                   | error CHV_DIR
                        { yyerrok; $$ = NULL; }
                   ;

var_declaracao     : tipo_especificador ID PEV
                        { $$ = newDeclNode(VarK);
                          $$->lineno = $2->lineno;
                          $$->type = $1->type;
                          $$->attr.name = $2->attr.name;
                        }
                   | tipo_especificador ID COL_ESQ NUM COL_DIR PEV
                        { $$ = newDeclNode(VetorK);
                          $$->lineno = $2->lineno;
                          $$->type = $1->type;
                          $$->attr.name = $2->attr.name;
                          $$->child[0] = $4;
                        }
                   | tipo_especificador error PEV
                        { yyerrok; $$ = NULL; }
                   ;

tipo_especificador : INT
                        { $$ = newDeclNode(VarK);
                          $$->type = Integer; }
                   | VOID
                        { $$ = newDeclNode(VarK);
                          $$->type = Void;}
                   ;

fun_declaracao    : tipo_especificador ID PAR_ESQ params PAR_DIR composto_decl
                        { $$ = newDeclNode(FunK);
                          $$->lineno = $2->lineno;
                          $$->type = $1->type;
                          $$->attr.name = $2->attr.name;
                          $$->child[0] = $4;
                          $$->child[1] = $6;
                        }
                   ;

params             : param_lista
                        { $$ = $1; }
                   | VOID
                        { $$ = NULL; }
                   ;

param_lista        : param_lista VIR param
                        { TreeNode * t = $1;
                          if (t != NULL) {
                              while (t->sibling != NULL) t = t->sibling;
                              t->sibling = $3;
                              $$ = $1;
                          }
                          else
                              $$ = $3;
                        }
                   | param
                        { $$ = $1;}
                   ;

param              : tipo_especificador ID
                        { $$ = newDeclNode(ParamK);
                          $$->lineno = $2->lineno;
                          $$->type = $1->type;
                          $$->attr.name = $2->attr.name;
                        }
                   | tipo_especificador ID COL_ESQ COL_DIR
                        { $$ = newDeclNode(ParamVetorK);
                          $$->lineno = $2->lineno;
                          $$->type = $1->type;
                          $$->attr.name = $2->attr.name;
                        }
                   ;

composto_decl      : CHV_ESQ local_declaracoes statement_lista CHV_DIR
                        { $$ = newStmtNode(CompostoK);
                          $$->child[0] = $2;
                          $$->child[1] = $3;
                        }
                   ;

local_declaracoes  : local_declaracoes var_declaracao
                        { TreeNode * t = $1;
                          if (t != NULL) {
                            while (t->sibling != NULL) t = t->sibling;
                            t->sibling = $2;
                            $$ = $1;
                          }
                          else
                              $$ = $2;
                        }
                   |    
                        { $$ = NULL; }
                   ;

statement_lista    : statement_lista statement
                        { TreeNode * t = $1;
                          if (t != NULL) {
                            while (t->sibling != NULL) t = t->sibling;
                            t->sibling = $2;
                            $$ = $1;
                          }
                          else
                              $$ = $2;
                        }
                   | /* vazio */
                        { $$ = NULL; }
                   ;

statement          : stmt_fechado
                        { $$ = $1; }
                   | stmt_aberto
                        { $$ = $1; }
                   ;

expressao_decl     : expressao PEV
                        { $$ = $1; }
                   | PEV
                        { $$ = NULL; }
                   ;

stmt_fechado       : expressao_decl
                        { $$ = $1; }
                   | error PEV
                        { yyerrok; $$ = NULL; }
                   | composto_decl
                        { $$ = $1; }
                   | retorno_decl
                        { $$ = $1; }
                   | IF PAR_ESQ expressao PAR_DIR stmt_fechado ELSE stmt_fechado
                        { $$ = newStmtNode(IfK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                          $$->child[2] = $7;
                        }
                   | WHILE PAR_ESQ expressao PAR_DIR stmt_fechado
                        { $$ = newStmtNode(WhileK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                        }
                   ;

stmt_aberto        : IF PAR_ESQ expressao PAR_DIR statement
                        { $$ = newStmtNode(IfK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                        }
                   | IF PAR_ESQ expressao PAR_DIR stmt_fechado ELSE stmt_aberto
                        { $$ = newStmtNode(IfK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                          $$->child[2] = $7;
                        }
                   | WHILE PAR_ESQ expressao PAR_DIR stmt_aberto
                        { $$ = newStmtNode(WhileK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                        }
                   ;

retorno_decl       : RETURN PEV
                        { $$ = newStmtNode(ReturnK); }
                   | RETURN expressao PEV
                        { $$ = newStmtNode(ReturnK); 
                          $$->child[0] = $2;
                        }
                   ;

expressao          : var ATR expressao
                        { $$ = newExpNode(AtribK);
                          $$->lineno = $1->lineno;
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                        }
                   | simples_expressao
                        { $$ = $1; }
                   ;

var                : ID
                        { $$ = $1; }
                   | ID COL_ESQ expressao COL_DIR
                        { $$ = $1;
                          $$->child[0] = $3;
                        }
                   ;

simples_expressao  : soma_expressao relacional soma_expressao
                        { $$ = $2;
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                        }
                   | soma_expressao
                        { $$ = $1; }
                   ;

relacional         : MEN_IG_Q
                        { $$ = newExpNode(OpK);
                          $$->attr.op = MEN_IG_Q;
                        }
                   | MEN_Q
                        { $$ = newExpNode(OpK);
                          $$->attr.op = MEN_Q;
                        }
                   | MAI_Q
                        { $$ = newExpNode(OpK);
                          $$->attr.op = MAI_Q;
                        }
                   | MAI_IG_Q
                        { $$ = newExpNode(OpK);
                          $$->attr.op = MAI_IG_Q;
                        }
                   | IGL
                        { $$ = newExpNode(OpK);
                          $$->attr.op = IGL;
                        }
                   | DIF
                        { $$ = newExpNode(OpK);
                          $$->attr.op = DIF;
                        }
                   ;

soma_expressao     : soma_expressao soma termo
                        { $$ = $2;
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                        }
                   | termo
                        { $$ = $1; }
                   ;

soma               : SOM
                        { $$ = newExpNode(OpK);
                          $$->attr.op = SOM;
                        }
                   | SUB
                        { $$ = newExpNode(OpK);
                          $$->attr.op = SUB;
                        }
                   ;

termo              : termo mult fator
                        { $$ = $2;
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                        }
                   | fator
                        { $$ = $1; }
                   ;

mult               : MUL
                        { $$ = newExpNode(OpK);
                          $$->attr.op = MUL;
                        }
                   | DIV
                        { $$ = newExpNode(OpK);
                          $$->attr.op = DIV;
                        }
                   ;

fator              : PAR_ESQ expressao PAR_DIR
                        { $$ = $2; }
                   | var
                        { $$ = $1; }
                   | ativacao
                        { $$ = $1; }
                   | NUM
                        { $$ = $1; }
                   ;

ativacao           : ID PAR_ESQ args PAR_DIR
                      { $$ = $1; 
                        $$->kind.exp = AtivacaoK;
                        $$->child[0] = $3;
                      }
                   ;

args               : arg_lista
                        { $$ = $1; }
                   |
                        { $$ = NULL; }
                   ;

arg_lista          : arg_lista VIR expressao
                        { TreeNode * t = $1;
                          if (t != NULL) {
                            while (t->sibling != NULL) t = t->sibling;
                            t->sibling = $3;
                            $$ = $1;
                          }
                          else
                              $$ = $3;
                        }
                   | expressao
                        { $$ = $1; }
                   ;

%%

void yyerror(const char *s){
  (void) s; /* mensagem do bison não usada: imprimimos o token */
  printf("ERRO SINTÁTICO: '%s' LINHA: %d\n", yytext, line);
  erros_sintaticos++;
}

int main(int argc, char *argv[]){
  FILE *f_in;

  if (argc == 2){
    if ((f_in = fopen(argv[1], "r")))  yyin = f_in;
    else { perror(argv[0]); return 1; }
  }else{
    yyin = stdin;
  }

  if (yyparse() == 0 && erros_lexicos == 0 && erros_sintaticos == 0) {
    printf("Analise sintatica concluida com sucesso.\n");
    printTree(finalTree);

    buildSymtab(finalTree);
    printSymTab(stdout);

    if (erros_semanticos > 0) {
      return 1;
    }
  } else {
    return 1;
  }

  return 0;
}
