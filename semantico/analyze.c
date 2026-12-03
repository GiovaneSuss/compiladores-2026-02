#include <stdio.h>
#include <string.h>
#include "analyze.h"
#include "symtab.h"

#include "../parser/util.h"

int erros_semanticos = 0;

static char * escopoAtual = "global";

static ExpType tipoFuncaoAtual = Void;

static void analisaNo(TreeNode * t);

static void erroSemantico(char * nome, int lineno) {
    printf("ERRO SEMÂNTICO: %s LINHA: %d\n", nome, lineno);
    erros_semanticos++;
}

static void analisaLista(TreeNode * t) {
    while (t != NULL) {
        analisaNo(t);
        t = t->sibling;
    }
}

static char * nomeExp(TreeNode * t) {
    if (t->nodekind == ExpK && (t->kind.exp == IdK || t->kind.exp == AtivacaoK)) {
        return t->attr.name;
    }
    return escopoAtual;
}

static int ehVetorSemIndice(TreeNode * t) {
    if (t == NULL || t->nodekind != ExpK || t->kind.exp != IdK || t->child[0] != NULL) {
        return 0;
    }
    BucketList b = st_lookup(t->attr.name, escopoAtual);
    return b != NULL && (b->idkind == VetorK || b->idkind == ParamVetorK);
}

static void analisaDecl(TreeNode * t){
    switch (t->kind.decl){
        case FunK:
            //funções sempre ficam no escopo global
            if (st_lookup_scope(t->attr.name, "global") != NULL)
                erroSemantico(t->attr.name, t->lineno);
            else
            {
                st_insert(t->attr.name, "global", FunK, t->type, t->lineno);
                st_lookup_scope(t->attr.name, "global")->params = t->child[0];  //lista de parâmetros
            }

            //entra no escopo da função: parâmetros e corpo
            escopoAtual = t->attr.name;
            tipoFuncaoAtual = t->type;
            analisaLista(t->child[0]);
            analisaLista(t->child[1]);
            escopoAtual = "global";
            tipoFuncaoAtual = Void;
            break;

        case VarK:
        case VetorK:
        case ParamK:
        case ParamVetorK:
            //variável ou parâmetro não pode ser void
            if (t->type == Void){
                erroSemantico(t->attr.name, t->lineno);
                break;
            }
            //redeclaração no mesmo escopo
            if (st_lookup_scope(t->attr.name, escopoAtual) != NULL)
                erroSemantico(t->attr.name, t->lineno);
            else
                st_insert(t->attr.name, escopoAtual, t->kind.decl, t->type, t->lineno);
            break;
    }
}

static void analisaStmt(TreeNode * t){
    switch (t->kind.stmt){
        case IfK:
        case WhileK:
            analisaLista(t->child[0]);
            analisaLista(t->child[1]);
            analisaLista(t->child[2]);
            //condição não pode ser void (ex.: if (output(x)))
            if (t->child[0] != NULL && t->child[0]->type == Void)
                erroSemantico(nomeExp(t->child[0]), t->child[0]->lineno);
            break;

        case CompostoK:
            analisaLista(t->child[0]);  //declarações locais
            analisaLista(t->child[1]);  //statements
            break;

        case ReturnK:
            analisaLista(t->child[0]);
            if (t->child[0] != NULL && tipoFuncaoAtual == Void)
                //função void retornando valor
                erroSemantico(escopoAtual, t->lineno);
            else if (t->child[0] == NULL && tipoFuncaoAtual == Integer)
                //função int sem valor de retorno
                erroSemantico(escopoAtual, t->lineno);
            else if (t->child[0] != NULL && t->child[0]->type == Void)
                //retornando o resultado de uma função void
                erroSemantico(nomeExp(t->child[0]), t->lineno);
            break;
    }
}

static void analisaExp(TreeNode * t){
    BucketList b;
    TreeNode * p;
    TreeNode * a;
    int i;

    switch (t->kind.exp){
        case ConstK:
            t->type = Integer;
            break;

        case IdK:
            analisaLista(t->child[0]);  //índice, se for vetor
            t->type = Integer;
            b = st_lookup(t->attr.name, escopoAtual);
            if (b == NULL || b->idkind == FunK){
                //não declarada, ou nome de função usado como variável
                erroSemantico(t->attr.name, t->lineno);
                break;
            }
            st_add_line(b, t->lineno);
            if (t->child[0] != NULL){
                //só vetor pode ter índice, e o índice tem que ser inteiro
                if (b->idkind != VetorK && b->idkind != ParamVetorK)
                    erroSemantico(t->attr.name, t->lineno);
                else if (t->child[0]->type == Void || ehVetorSemIndice(t->child[0]))
                    erroSemantico(nomeExp(t->child[0]), t->lineno);
            }
            break;

        case AtivacaoK:
            analisaLista(t->child[0]);  //argumentos
            b = st_lookup_scope(t->attr.name, "global");
            if (b == NULL || b->idkind != FunK){
                //função não declarada
                erroSemantico(t->attr.name, t->lineno);
                t->type = Integer;
                break;
            }
            st_add_line(b, t->lineno);
            t->type = b->type;
            //confere cada argumento com o parâmetro correspondente
            p = b->params;
            a = t->child[0];
            while (p != NULL && a != NULL){
                if (a->type == Void)
                    //argumento não pode ser resultado de função void
                    erroSemantico(nomeExp(a), a->lineno);
                else if ((p->kind.decl == ParamVetorK) != ehVetorSemIndice(a))
                    //vetor passado para int, ou int passado para vetor
                    erroSemantico(t->attr.name, a->lineno);
                p = p->sibling;
                a = a->sibling;
            }
            //sobrou parâmetro ou argumento: quantidade diferente
            if (p != NULL || a != NULL)
                erroSemantico(t->attr.name, t->lineno);
            break;

        case OpK:
            analisaLista(t->child[0]);
            analisaLista(t->child[1]);
            //operandos têm que ser inteiros: nada de void nem vetor sem índice
            for (i = 0; i < 2; i++){
                TreeNode * c = t->child[i];
                if (c != NULL && (c->type == Void || ehVetorSemIndice(c)))
                    erroSemantico(nomeExp(c), c->lineno);
            }
            t->type = Integer;
            break;

        case AtribK:
            analisaLista(t->child[0]);
            analisaLista(t->child[1]);
            //não dá para atribuir a um vetor inteiro
            if (ehVetorSemIndice(t->child[0]))
                erroSemantico(t->child[0]->attr.name, t->child[0]->lineno);
            //lado direito tem que ser inteiro
            if (t->child[1] != NULL &&
                (t->child[1]->type == Void || ehVetorSemIndice(t->child[1])))
                erroSemantico(nomeExp(t->child[1]), t->lineno);
            t->type = Integer;
            break;
    }
}

static void analisaNo(TreeNode * t){
    switch (t->nodekind){
        case DeclK: analisaDecl(t); break;
        case StmtK: analisaStmt(t); break;
        case ExpK:  analisaExp(t);  break;
    }
}

void buildSymtab(TreeNode * syntaxTree){
    //funções pré-definidas da linguagem C-
    st_insert("input",  "global", FunK, Integer, 0);
    st_insert("output", "global", FunK, Void,    0);
    //output recebe um parâmetro int: void output(int x)
    TreeNode * x = newDeclNode(ParamK);
    x->type = Integer;
    x->attr.name = "x";
    st_lookup_scope("output", "global")->params = x;

    analisaLista(syntaxTree);

    //a última declaração do programa deve ser a função main
    TreeNode * ultima = syntaxTree;
    while (ultima != NULL && ultima->sibling != NULL)
        ultima = ultima->sibling;
    if (ultima == NULL || ultima->nodekind != DeclK ||
        ultima->kind.decl != FunK || strcmp(ultima->attr.name, "main") != 0)
        erroSemantico("main", ultima != NULL ? ultima->lineno : 0);
}