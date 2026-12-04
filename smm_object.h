//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

#define MAX_NODETYPE    7
#define MAX_GRADE       9

/* node type */
typedef enum smmNode {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_EXPERIMENT,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL
} smmNode_e;

/* grade */
typedef enum smmGrade {
    smmObjGrade_Ap = 0,
    smmObjGrade_A0,
    smmObjGrade_Am,
    smmObjGrade_Bp,
    smmObjGrade_B0,
    smmObjGrade_Bm,
    smmObjGrade_Cp,
    smmObjGrade_C0,
    smmObjGrade_Cm
} smmGrade_e;


//object generation (return value : generated object pointer, NULL if failed)
void* smmObj_genNode(char* name, int type, int credit, int energy);
void* smmObj_genFood(char* name, int energy);
void* smmObj_genFestival(char* name);
void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade);

//member retrieving
char* smmObj_getObjName(void* obj);
int smmObj_getNodeType(void* obj);
int smmObj_getNodeCredit(void* obj);
int smmObj_getNodeEnergy(void* obj);
int smmObj_getFoodEnergy(void* obj);
int smmObj_getGradeCredit(void* obj);
smmGrade_e smmObj_getGradeGrade(void* obj);
float smmObj_getGradeScore(smmGrade_e grade);

//element to string
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);

#endif /* smm_object_h */
