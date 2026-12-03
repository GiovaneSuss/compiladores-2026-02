#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"
#include "../parser/util.h"

#define SIZE 211

#define SHIFT 4

static BucketList hashTable[SIZE];

static int hash (char * key){
    int temp = 0;
    int i = 0;
    while (key[i] != '\0'){
        temp = ((temp << SHIFT) + key[i]) % SIZE;
        ++i;
    }
    return temp;
}

static LineList newLineNode(int lineno){
    LineList l = (LineList) malloc(sizeof(struct LineListRec));
    if (l == NULL){
        printf("Erro ao criar LineList\n");
        exit(1);
    }
    l->lineno = lineno;
    l->next   = NULL;
    return l;
}

void st_add_line(BucketList b, int lineno){
    if (b == NULL) return;
    //adiciona a linha do símbolo
    if (b->lines == NULL){
        b->lines = newLineNode(lineno);
    } else {
        //senão vai até a ultima linha já registrada e adiciona o simbolo
        LineList t = b->lines;
        while (t->next != NULL)
            t = t->next;
        t->next = newLineNode(lineno);
    }
}

BucketList st_lookup_scope(char * name, char * scope){
    int h = hash(name);
    BucketList b = hashTable[h];
    while (b != NULL){
        if (strcmp(name, b->name) == 0 && strcmp(scope, b->scope) == 0)
            return b;
        b = b->next;
    }
    return NULL;
}

BucketList st_lookup(char * name, char * scope) {
    BucketList b = st_lookup_scope(name, scope);
    if (b != NULL) return b;
    //se não encontrou no escopo atual, procura no escopo global
    return st_lookup_scope(name, "global");
}

void st_insert(char * name, char * scope, DeclKind idkind, ExpType type, int lineno){
    BucketList b = st_lookup_scope(name, scope);

    //se já existe no mesmo escopo, só registra a nova linha
    if (b != NULL) {
        st_add_line(b, lineno);
        return;
    }

    //senão cria o símbolo e insere no início da lista da posição hash
    b = (BucketList) malloc(sizeof(struct BucketListRec));
    if (b == NULL){
        printf("Erro ao criar BucketList\n");
        exit(1);
    }
    b->name = copyString(name);
    b->scope = copyString(scope);
    b->idkind = idkind;
    b->type = type;
    b->lines = NULL;
    b->params = NULL;
    st_add_line(b, lineno);

    int h = hash(name);
    b->next = hashTable[h];
    hashTable[h] = b;
}

static const char * idKindToString(DeclKind k){
    switch (k) {
        case VarK: return "var";
        case VetorK: return "vetor";
        case FunK: return "func";
        case ParamK: return "param";
        case ParamVetorK: return "param_vetor";
        default: return "unknown";
    }
}

static const char * typeToString(ExpType t){
    switch (t){
        case Void:    return "void";
        case Integer: return "int";
        case Boolean: return "bool";
        default:      return "?";
    }
}

void printSymTab(FILE * listing){
    fprintf(listing, "\nTABELA DE SIMBOLOS\n");
    fprintf(listing, "%-15s %-15s %-12s %-6s %s\n",
            "Nome", "Escopo", "Tipo ID", "Tipo", "Linhas");
    fprintf(listing, "%-15s %-15s %-12s %-6s %s\n",
            "---------------", "---------------", "------------", "------", "------");

    for (int i = 0; i < SIZE; ++i){
        BucketList b = hashTable[i];
        while (b != NULL){
            fprintf(listing, "%-15s %-15s %-12s %-6s ",
                    b->name, b->scope, idKindToString(b->idkind), typeToString(b->type));
            LineList l = b->lines;
            while (l != NULL){
                fprintf(listing, "%d ", l->lineno);
                l = l->next;
            }
            fprintf(listing, "\n");
            b = b->next;
        }
    }
}