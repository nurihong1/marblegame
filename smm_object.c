//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

//string tables
static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradeScore[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};

//object kinds (the same structure is used for all of them)
#define OBJ_NODE        0
#define OBJ_FOOD        1
#define OBJ_FEST        2
#define OBJ_GRADE       3

//one structure for node / food card / festival card / grade history
typedef struct smmObject {
    char name[MAX_CHARNAME];    //node name / food name / festival mission / lecture name
    int objType;                //OBJ_xxx
    int type;                   //node type (node only)
    int credit;                 //credit (node, grade history)
    int energy;                 //energy (node, food card)
    smmGrade_e grade;           //grade (grade history only)
} smmObject_t;


static smmObject_t* smmObj_alloc(char* name, int objType)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;

    memset(ptr, 0, sizeof(smmObject_t));
    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;

    return ptr;
}


//object generation
void* smmObj_genNode(char* name, int type, int credit, int energy)
{
    smmObject_t* ptr = smmObj_alloc(name, OBJ_NODE);
    if (ptr == NULL)
        return NULL;

    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;

    return (void*)ptr;
}

void* smmObj_genFood(char* name, int energy)
{
    smmObject_t* ptr = smmObj_alloc(name, OBJ_FOOD);
    if (ptr == NULL)
        return NULL;

    ptr->energy = energy;

    return (void*)ptr;
}

void* smmObj_genFestival(char* name)
{
    return (void*)smmObj_alloc(name, OBJ_FEST);
}

void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade)
{
    smmObject_t* ptr = smmObj_alloc(lectureName, OBJ_GRADE);
    if (ptr == NULL)
        return NULL;

    ptr->credit = credit;
    ptr->grade = grade;

    return (void*)ptr;
}


//member retrieving
char* smmObj_getObjName(void* obj)
{
    return ((smmObject_t*)obj)->name;
}

int smmObj_getNodeType(void* obj)
{
    return ((smmObject_t*)obj)->type;
}

int smmObj_getNodeCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

int smmObj_getNodeEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

int smmObj_getFoodEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

int smmObj_getGradeCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

smmGrade_e smmObj_getGradeGrade(void* obj)
{
    return ((smmObject_t*)obj)->grade;
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    return smmGradeScore[grade];
}


//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}
