#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"
#include "../parser/util.h"

static LineList newLineNode(int lineno){
    LineList l = (LineList) malloc(sizeof(struct LineListRec));
    if (l == NULL){
        printf("Erro ao criar LineList\n");
        return NULL;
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