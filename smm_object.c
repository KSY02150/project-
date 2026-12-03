//
//  smm_object.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>


#define MAX_NODETYPE        7       //노드 유형 개수
#define MAX_GRADE           9       //성적 개수

#define MAX_NODE            50      //보드 칸 최대 개수

/* 노드 유형 (SMMNODE_TYPE_LECTURE ~ SMMNODE_TYPE_FESTIVAL, 0 ~ 6) 은
   main.c 의 switch 문에서도 써야 하므로 smm_object.h 에 정의되어 있음 */

#define SMMNODE_GRADE_APLUS     0   //A+
#define SMMNODE_GRADE_AZERO     1   //A0
#define SMMNODE_GRADE_AMINUS    2   //A-
#define SMMNODE_GRADE_BPLUS     3   //B+
#define SMMNODE_GRADE_BZERO     4   //B0
#define SMMNODE_GRADE_BMINUS    5   //B-
#define SMMNODE_GRADE_CPLUS     6   //C+
#define SMMNODE_GRADE_CZERO     7   //C0
#define SMMNODE_GRADE_CMINUS    8   //C-

//노드 유형 이름 (2차원 문자열 배열, 이 파일 안에서만 접근 가능)
static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

//성적 이름
static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

//성적 점수 (평균 계산용)
static float smmGradeScore[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};

//object definition (하나의 구조체를 노드/음식카드/축제카드/성적에 공용으로 사용)
typedef struct smmObject {
    char name[MAX_CHARNAME];
    int objType;
    int type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;


//object generation
void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr;
    
    //보드 노드의 유형이 정의된 범위를 벗어나면 생성하지 않음
    //(표준 입출력은 main.c 에서만 사용하므로 여기서는 출력하지 않고 NULL만 반환 -> main.c 에서 오류 출력)
    if (name == NULL || (objType == SMMNODE_OBJTYPE_BOARD && (type < 0 || type >= MAX_NODETYPE)))
        return NULL;
    
    ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    
    if (ptr == NULL)
        return NULL;    //메모리 할당 실패
    
    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;
    
    return (void*)ptr;
}


//member retrieving (구조체는 이 파일 안에서만 보이므로 아래 함수로만 접근 가능)
char* smmObj_getName(void* ptr)
{
    return ((smmObject_t*)ptr)->name;
}

int smmObj_getObjType(void* ptr)
{
    return ((smmObject_t*)ptr)->objType;
}

int smmObj_getNdType(void* ptr)
{
    return ((smmObject_t*)ptr)->type;
}

int smmObj_getCredit(void* ptr)
{
    return ((smmObject_t*)ptr)->credit;
}

int smmObj_getEnergy(void* ptr)
{
    return ((smmObject_t*)ptr)->energy;
}

smmGrade_e smmObj_getGrade(void* ptr)
{
    return ((smmObject_t*)ptr)->grade;
}


//랜덤 성적 생성 (A+ ~ C- 중 하나)
smmGrade_e smmObj_getRandomGrade(void)
{
    return (smmGrade_e)(rand() % MAX_GRADE);
}


//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "unknown";
    return smmGradeName[grade];
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0f;
    return smmGradeScore[grade];
}