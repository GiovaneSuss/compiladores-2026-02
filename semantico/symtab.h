#ifndef _SYMTAB_H_
#define _SYMTAB_H_

#include "../parser/globals.h"

typedef struct LineListRec {
    int lineno;
    struct LineListRec * next;
} * LineList;

typedef struct BucketListRec {
    char * name;
    char * scope;
    DeclKind idkind;
    ExpType type;
    LineList lines;
    TreeNode * params;
    struct BucketListRec * next;
} * BucketList;

void st_insert(
    char * name,
    char * scope,
    DeclKind idkind,
    ExpType type,
    int lineno
);

BucketList st_lookup_scope(
    char * name,
    char * scope
);

BucketList st_lookup(
    char * name,
    char * scope
);

void st_add_line(
    BucketList b, 
    int lineno
);

void printSymTab(
    FILE * listing
);

#endif