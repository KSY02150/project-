//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

#include "smm_common.h"

/* object type : 어떤 목록에 들어가는 객체인지 구분 */
#define SMMNODE_OBJTYPE_BOARD       0
#define SMMNODE_OBJTYPE_FOOD        1
#define SMMNODE_OBJTYPE_FEST        2
#define SMMNODE_OBJTYPE_GRADE       3

/* node type : MACRO(#define)로 정의 (marbleBoardConfig.txt 의 두 번째 값과 같은 번호)
   main.c 의 actionNode() switch 문에서 사용하므로 헤더에 둠
   노드 유형 개수(MAX_NODETYPE), 성적 매크로(SMMNODE_GRADE_*)는 smm_object.c 안에 정의 */
#define SMMNODE_TYPE_LECTURE        0
#define SMMNODE_TYPE_RESTAURANT     1
#define SMMNODE_TYPE_LABORATORY     2
#define SMMNODE_TYPE_HOME           3
#define SMMNODE_TYPE_GOTOLAB        4
#define SMMNODE_TYPE_FOODCHANCE     5
#define SMMNODE_TYPE_FESTIVAL       6

typedef int smmNode_e;     //node type 자료형 (base code 의 smmObj_getNodeName(smmNode_e type) 형태 유지)
typedef int smmGrade_e;    //grade 자료형

/* 노드 유형 이름 / 성적 이름 / 성적 점수 배열은 smm_object.c 안에 static으로 감춰 두고
   아래의 smmObj_getNodeName(), smmObj_getGradeName(), smmObj_getGradeScore() 로만 접근 (encapsulation) */


//object generation : 보드 노드 / 음식 카드 / 축제 카드 / 성적을 하나의 구조체로 만들어 void 포인터로 반환 (실패하면 NULL)
void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char* smmObj_getName(void* ptr);
int smmObj_getObjType(void* ptr);
int smmObj_getNdType(void* ptr);
int smmObj_getCredit(void* ptr);
int smmObj_getEnergy(void* ptr);
smmGrade_e smmObj_getGrade(void* ptr);

smmGrade_e smmObj_getRandomGrade(void);

//element to string
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradeScore(smmGrade_e grade);

#endif /* smm_object_h */