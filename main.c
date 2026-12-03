//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

//scanf/fscanf 로 문자열을 읽을 때 최대 길이 제한 (MAX_CHARNAME-1 = 199글자, 버퍼 오버플로 방지)
#define STR_FMT "%199s"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player parameters
typedef struct player {
    char name[MAX_CHARNAME];
    int pos;            //current position on the board
    int credit;         //accumulated credit
    int energy;         //remained energy
    int flag_graduate;  //1 if graduated
    int flag_exp;       //1 if in experiment (stays in the laboratory)
    int exp_threshold;  //experiment success threshold (dice value, set at the experiment node)
} player_t;

static player_t* cur_player;
static int player_nr;


//function prototypes
int isGraduated(void);                                  //check if any player is graduated (returns player index, -1 if nobody)
void generatePlayers(int n, int initEnergy);            //generate new players
void printGrades(int player);                           //print grade history of the player
void goForward(int player, int step);                   //make player go "step" steps on the board
void gotoLab(int player);                               //move the player to the laboratory
void printPlayerStatus(void);                           //print all player status at the beginning of each turn
float calcAverageGrade(int player);                     //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName);         //find the grade from the player's grade history


//입력 스트림이 끝나면(EOF, Ctrl+Z/Ctrl+D) 게임을 계속할 수 없으므로 종료
static void exitOnEOF(void)
{
    if (feof(stdin))
    {
        printf("\n[ERROR] input stream is closed. exit the game.\n");
        exit(-1);
    }
}

//read the rest of the current input line (portable replacement of fflush(stdin))
static void consumeLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    exitOnEOF();
}

//wait until the user presses a key (Enter); returns the first character
static int waitKey(void)
{
    int c = getchar();
    if (c != '\n' && c != EOF)
        consumeLine();
    exitOnEOF();
    return c;
}


//get node of the board
static void* getNode(int pos)
{
    return smmdb_getData(LISTNO_NODE, pos);
}


int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_graduate == 1)
            return i;
    }
    return -1;
}


void generatePlayers(int n, int initEnergy)
{
    int i;
    
    cur_player = (player_t*)malloc(n * sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate memory for players\n");
        exit(-1);
    }
    
    for (i = 0; i < n; i++)
    {
        printf("Input player %i name :", i);
        if (scanf(STR_FMT, cur_player[i].name) != 1)   //이름을 못 읽으면 쓰레기값이 남지 않도록 처리
        {
            exitOnEOF();
            strcpy(cur_player[i].name, "noname");
        }
        consumeLine();
        
        cur_player[i].pos = 0;
        cur_player[i].credit = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].flag_graduate = 0;
        cur_player[i].flag_exp = 0;
        cur_player[i].exp_threshold = 0;
    }
}


void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (gradePtr != NULL && strcmp(smmObj_getName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


//credit-weighted average
float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    float sum = 0.0f;
    int totalCredit = 0;
    
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        sum += smmObj_getGradeScore(smmObj_getGrade(gradePtr)) * smmObj_getCredit(gradePtr);
        totalCredit += smmObj_getCredit(gradePtr);
    }
    
    if (totalCredit == 0)
        return 0.0f;
    return sum / totalCredit;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    
    printf("--> Printing player %s's grade (average %f) ::::\n", cur_player[player].name, calcAverageGrade(player));
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  => %s (credit:%i) : %s\n", smmObj_getName(gradePtr), smmObj_getCredit(gradePtr),
               smmObj_getGradeName(smmObj_getGrade(gradePtr)));
    }
}


void printPlayerStatus(void)
{
    int i;
    
    printf("========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_exp == 1)
            printf("%s at %i.%s(exp.), credit: %i, energy: %i\n", cur_player[i].name, cur_player[i].pos,
                   smmObj_getName(getNode(cur_player[i].pos)), cur_player[i].credit, cur_player[i].energy);
        else
            printf("%s at %i.%s, credit: %i, energy: %i\n", cur_player[i].name, cur_player[i].pos,
                   smmObj_getName(getNode(cur_player[i].pos)), cur_player[i].credit, cur_player[i].energy);
    }
    printf("========================== PLAYER STATUS ==========================\n");
}


//move the player to the laboratory
void gotoLab(int player)
{
    int i;
    for (i = 0; i < board_nr; i++)
    {
        void* nodePtr = getNode(i);
        if (smmObj_getNdType(nodePtr) == SMMNODE_TYPE_LABORATORY)
        {
            cur_player[player].pos = i;
            printf("  => Jump to %s\n", smmObj_getName(nodePtr));
            return;
        }
    }
    //보드에 실험실이 없으면 실험 중 상태를 해제 (해제하지 않으면 영원히 주사위를 못 굴림)
    printf("  => There is no laboratory on the board. experiment is canceled.\n");
    cur_player[player].flag_exp = 0;
    cur_player[player].exp_threshold = 0;
}


//make player go "step" steps on the board (check home & graduation)
void goForward(int player, int step)
{
    int i;
    
    for (i = 0; i < step; i++)
    {
        cur_player[player].pos = (cur_player[player].pos + 1) % board_nr;
        printf("%s->", smmObj_getName(getNode(cur_player[player].pos)));   //지나가는 칸 이름 출력
        
        if (smmObj_getNdType(getNode(cur_player[player].pos)) == SMMNODE_TYPE_HOME)
        {
            //passing or arriving at home : charge energy
            cur_player[player].energy += smmObj_getEnergy(getNode(cur_player[player].pos));
            printf("\n   -> returned to HOME! energy charged by %i (total : %i)\n",
                   smmObj_getEnergy(getNode(cur_player[player].pos)), cur_player[player].energy);
            
            //graduation check
            if (cur_player[player].credit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                return;
            }
        }
    }
    printf("\n");
}


smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = smmObj_getRandomGrade();
    void* gradePtr = smmObj_genObject(lectureName, SMMNODE_OBJTYPE_GRADE, 0, credit, 0, grade);
    
    //성적 생성/저장에 실패하면 -1 반환 (학점이 올라가지 않도록)
    if (gradePtr == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr) < 0)
    {
        free(gradePtr);
        return -1;
    }
    return grade;
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* nodePtr = getNode(cur_player[player].pos);   //지금 플레이어가 있는 칸 (구조체 포인터)
    int type = smmObj_getNdType(nodePtr);              //지금 플레이어가 있는 칸의 유형 (type 값)
    char* name = smmObj_getName(nodePtr);
    char* pname = cur_player[player].name;
    
    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            int credit = smmObj_getCredit(nodePtr);
            int energy = smmObj_getEnergy(nodePtr);
            char answer[MAX_CHARNAME];
            
            //already taken lecture
            if (findGrade(player, name) != NULL)
            {
                printf("   -> %s has already taken the lecture %s!!\n", pname, name);
                break;
            }
            //not enough energy
            if (cur_player[player].energy < energy)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                       pname, name, cur_player[player].energy, energy);
                break;
            }
            
            printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? :",
                   name, credit, energy);
            while (1)
            {
                if (scanf(STR_FMT, answer) != 1)
                {
                    exitOnEOF();
                    strcpy(answer, "drop");
                }
                consumeLine();
                
                if (strcmp(answer, "join") == 0)
                {
                    smmGrade_e grade = takeLecture(player, name, credit);
                    if (grade < 0)
                    {
                        printf("   -> [ERROR] failed to store the grade of %s\n", name);
                        break;
                    }
                    cur_player[player].credit += credit;
                    cur_player[player].energy -= energy;
                    printf("   -> %s successfully takes the lecture %s with grade %s (average : %f), remained energy : %i)\n",
                           pname, name, smmObj_getGradeName(grade), calcAverageGrade(player), cur_player[player].energy);
                    break;
                }
                else if (strcmp(answer, "drop") == 0)
                {
                    printf("   -> Player %s drops the lecture %s!\n", pname, name);
                    break;
                }
                else
                {
                    printf("   -> invalid input! input \"drop\" or \"join\"!\n");
                }
            }
            break;
        }
        
        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += smmObj_getEnergy(nodePtr);
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, smmObj_getEnergy(nodePtr), cur_player[player].energy);
            break;
        
        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].flag_exp == 1)
            {
                int threshold = cur_player[player].exp_threshold;
                int result;
                
                //실험을 시도할 때마다 실험실 칸에 지정된 에너지만큼 소모
                cur_player[player].energy -= smmObj_getEnergy(nodePtr);
                
                printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n", threshold);
                printf("   (Press any key to roll a die for the experiment.)");
                waitKey();
                result = rand() % MAX_DIE + 1;
                printf("   -> Experiment result : %i (energy -%i, remained : %i), ",
                       result, smmObj_getEnergy(nodePtr), cur_player[player].energy);
                if (result >= threshold)
                {
                    printf("success! %s can exit this lab!\n", pname);
                    cur_player[player].flag_exp = 0;
                    cur_player[player].exp_threshold = 0;
                }
                else
                {
                    printf("fail T_T. %s needs more experiment......\n", pname);
                }
            }
            else
            {
                printf("   -> This is not experiment time. You can go through this lab.\n");
            }
            break;
        
        case SMMNODE_TYPE_HOME:
            //energy was already charged in goForward()
            break;
        
        case SMMNODE_TYPE_GOTOLAB:
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n", pname);
            cur_player[player].flag_exp = 1;
            //실험 성공 기준값을 주사위 눈 범위(1 ~ MAX_DIE) 안에서 랜덤 지정
            cur_player[player].exp_threshold = rand() % MAX_DIE + 1;
            printf("   -> experiment success threshold : %i\n", cur_player[player].exp_threshold);
            gotoLab(player);
            break;
        
        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;
            
            printf("   -> %s gets a food chance! press any key to pick a food card:", pname);
            waitKey();
            
            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            cur_player[player].energy += smmObj_getEnergy(foodPtr);
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   pname, smmObj_getName(foodPtr), smmObj_getEnergy(foodPtr), cur_player[player].energy);
            break;
        }
        
        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr;
            
            printf("   -> %s participates to Snow Festival! press any key to pick a festival card:", pname);
            waitKey();
            
            festPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> MISSION : %s !!\n", smmObj_getName(festPtr));
            printf("   (Press any key when mission is ended.)");
            waitKey();
            break;
        }
        
        default:
            break;
    }
}


int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = waitKey();
    
    if (c == 'g')
        printGrades(player);
    
    return (rand() % MAX_DIE + 1);
}


int main(void) {
    
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int initEnergy;
    
    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    
    srand(time(NULL));
    
    
    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig 
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    printf("Reading board component......\n");
    while (fscanf(fp, STR_FMT " %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        void* nodePtr = smmObj_genObject(name, SMMNODE_OBJTYPE_BOARD, type, credit, energy, 0);
        if (nodePtr == NULL || smmdb_addTail(LISTNO_NODE, nodePtr) < 0)
        {
            printf("[ERROR] failed to store a board node\n");
            fclose(fp);
            return -1;
        }
        printf(" => %i. %s (%s), credit:%i, energy:%i\n", board_nr, smmObj_getName(nodePtr),
               smmObj_getNodeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);
    
    if (board_nr == 0)
    {
        printf("[ERROR] there is no board node.\n");
        getchar();
        return -1;
    }
    
    
    //2. food card config 
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        getchar();
        return -1;
    }
    
    printf("\n\nReading food card component......\n");
    while (fscanf(fp, STR_FMT " %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void* foodPtr = smmObj_genObject(name, SMMNODE_OBJTYPE_FOOD, 0, 0, energy, 0);
        if (foodPtr == NULL || smmdb_addTail(LISTNO_FOODCARD, foodPtr) < 0)
        {
            printf("[ERROR] failed to store a food card\n");
            fclose(fp);
            return -1;
        }
        printf(" => %i. %s, charge:%i\n", food_nr, smmObj_getName(foodPtr), energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);
    
    
    //3. festival card config 
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        getchar();
        return -1;
    }
    
    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, STR_FMT, name) == 1) //read a festival card string
    {
        //store the parameter set
        void* festPtr = smmObj_genObject(name, SMMNODE_OBJTYPE_FEST, 0, 0, 0, 0);
        if (festPtr == NULL || smmdb_addTail(LISTNO_FESTCARD, festPtr) < 0)
        {
            printf("[ERROR] failed to store a festival card\n");
            fclose(fp);
            return -1;
        }
        printf(" => %i. %s\n", festival_nr, smmObj_getName(festPtr));
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);
    
    if (food_nr == 0 || festival_nr == 0)
    {
        printf("[ERROR] food card or festival card is empty.\n");
        return -1;
    }
    
    
    //2. Game title ---------------------------------------------------------------------------------
    printf("\n");
    printf("=======================================================================\n");
    printf("-----------------------------------------------------------------------\n");
    printf("                Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("-----------------------------------------------------------------------\n");
    printf("=======================================================================\n");
    printf("\n\n\n\n");
    
    //3. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("Input No. of players (1 ~ %i) :", MAX_PLAYER);
        if (scanf("%d", &player_nr) != 1)
        {
            exitOnEOF();
            player_nr = 0;
        }
        consumeLine();
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);
    
    //initial energy = energy of the home node (node 0)
    initEnergy = smmObj_getEnergy(getNode(0));
    generatePlayers(player_nr, initEnergy);
    
    
    //4. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;
        
        //4-1. initial printing
        printPlayerStatus();
        
        printf("\nThis is %s's turn ::::\n", cur_player[turn].name);
        
        //4-2. die rolling (if not in experiment)
        //     실험 중이면 주사위로 이동하지 않고 실험실에서 실험을 시도함 (4-4의 actionNode)
        if (cur_player[turn].flag_exp == 0)
        {
            die_result = rolldie(turn);
            printf("--> result : %i\n", die_result);
            
            //4-3. go forward
            goForward(turn, die_result);
            
            if (cur_player[turn].flag_graduate == 1)
                break;
        }
        
        //4-4. take action at the destination node of the board
        actionNode(turn);
        
        //4-5. next turn
        turn = (turn + 1) % player_nr;
        printf("\n");
    }
    
    //graduation
    {
        int winner = isGraduated();
        printf("\nCongraturation!!!! %s graduates with credits %i (grade:%f)!\n",
               cur_player[winner].name, cur_player[winner].credit, calcAverageGrade(winner));
        printGrades(winner);
    }
    
    free(cur_player);
    
    //창이 바로 닫히지 않도록 키 입력을 기다림 (최종 결과 화면 유지)
    printf("\nPress any key to exit...");
    waitKey();
    
    return 0;
}