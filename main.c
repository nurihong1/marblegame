//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_common.h"
#include "smm_object.h"
#include "smm_database.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player structure (only used in main.c)
typedef struct player {
    char name[MAX_CHARNAME];
    int pos;            //current node index
    int credit;         //accumulated credit
    int energy;         //current energy
    int flag_experiment;//1 : experiment state
    int exp_criterion;  //experiment success criterion (die value)
} player_t;

static player_t cur_player[MAX_PLAYER];
static int player_nr;
static int graduated_player;    //index of the graduated player (-1 : nobody)


//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
int findLabNode(void); //find the index of the laboratory node (-1 if not exist)


//discard the rest of the current input line
static void flushLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}


int isGraduated(void)
{
    return graduated_player;
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i = 0; i < n; i++)
    {
        printf("Input player %i's name : ", i + 1);
        if (scanf("%199s", cur_player[i].name) != 1)
            sprintf(cur_player[i].name, "Player%i", i + 1);
        flushLine();

        cur_player[i].pos = 0;
        cur_player[i].credit = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].flag_experiment = 0;
        cur_player[i].exp_criterion = 0;
    }
}


void printPlayerStatus(void)
{
    int i;

    printf("\n==================== PLAYER STATUS ====================\n");
    for (i = 0; i < player_nr; i++)
    {
        printf("%s : position %i (%s), experiment %s, credit %i, energy %i\n",
               cur_player[i].name,
               cur_player[i].pos,
               smmObj_getObjName(smmdb_getData(LISTNO_NODE, cur_player[i].pos)),
               cur_player[i].flag_experiment ? "ON" : "OFF",
               cur_player[i].credit,
               cur_player[i].energy);
    }
    printf("=======================================================\n");
}


float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    float sum = 0.0f;

    if (len == 0)
        return 0.0f;

    for (i = 0; i < len; i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        sum += smmObj_getGradeScore(smmObj_getGradeGrade(g));
    }

    return sum / len;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n---------- %s's grade history ----------\n", cur_player[player].name);
    if (len == 0)
        printf("(no lecture taken yet)\n");

    for (i = 0; i < len; i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("%i. %s (credit : %i) : %s\n", i + 1,
               smmObj_getObjName(g),
               smmObj_getGradeCredit(g),
               smmObj_getGradeName(smmObj_getGradeGrade(g)));
    }
    printf("Total credit : %i, Average grade : %.2f\n", cur_player[player].credit, calcAverageGrade(player));
    printf("---------------------------------------------\n");
}


void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < len; i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjName(g), lectureName) == 0)
            return g;
    }

    return NULL;
}


smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % MAX_GRADE);
    void* obj = smmObj_genGrade(lectureName, credit, grade);

    if (obj != NULL)
        smmdb_addTail(LISTNO_OFFSET_GRADE + player, obj);

    return grade;
}


int findLabNode(void)
{
    int i;

    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getNodeType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
            return i;
    }

    return -1;
}


void goForward(int player, int step)
{
    int i;
    void* node;

    printf(" %s goes forward %i step(s) from %s\n", cur_player[player].name, step,
           smmObj_getObjName(smmdb_getData(LISTNO_NODE, cur_player[player].pos)));

    for (i = 0; i < step; i++)
    {
        cur_player[player].pos = (cur_player[player].pos + 1) % board_nr;
        node = smmdb_getData(LISTNO_NODE, cur_player[player].pos);
        printf("  => %s\n", smmObj_getObjName(node));

        //home : energy is charged whenever the player passes (or stops at) it
        if (smmObj_getNodeType(node) == SMMNODE_TYPE_HOME)
        {
            cur_player[player].energy += smmObj_getNodeEnergy(node);
            printf("     (passed home : energy +%i -> %i)\n", smmObj_getNodeEnergy(node), cur_player[player].energy);

            //graduation check
            if (cur_player[player].credit >= GRADUATE_CREDIT)
            {
                graduated_player = player;
                return;
            }
        }
    }
}


int rolldie(int player)
{
    char c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c != '\n' && c != EOF)
        flushLine();

    if (c == 'g')
        printGrades(player);

    return (rand() % MAX_DIE + 1);
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* node = smmdb_getData(LISTNO_NODE, cur_player[player].pos);
    int type = smmObj_getNodeType(node);
    char* name = smmObj_getObjName(node);
    char c;

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            int credit = smmObj_getNodeCredit(node);
            int energy = smmObj_getNodeEnergy(node);

            if (findGrade(player, name) != NULL)
            {
                printf(" You already took the lecture [%s]. Nothing happens.\n", name);
            }
            else if (cur_player[player].energy < energy)
            {
                printf(" Not enough energy for [%s] (need %i, have %i).\n", name, energy, cur_player[player].energy);
            }
            else
            {
                printf(" Lecture [%s] (credit %i, energy %i). Take it? (y : take / n : drop) : ", name, credit, energy);
                if (scanf(" %c", &c) != 1)
                    c = 'n';
                flushLine();

                if (c == 'y' || c == 'Y')
                {
                    smmGrade_e grade = takeLecture(player, name, credit);
                    cur_player[player].credit += credit;
                    cur_player[player].energy -= energy;
                    printf(" You took [%s]. Grade : %s (credit +%i, energy -%i)\n",
                           name, smmObj_getGradeName(grade), credit, energy);
                }
                else
                {
                    printf(" You dropped [%s].\n", name);
                }
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += smmObj_getNodeEnergy(node);
            printf(" Eating at [%s] : energy +%i -> %i\n", name, smmObj_getNodeEnergy(node), cur_player[player].energy);
            break;

        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].flag_experiment)
            {
                int die;

                cur_player[player].energy -= smmObj_getNodeEnergy(node);
                printf(" Experiment attempt : energy -%i -> %i (success criterion : %i)\n",
                       smmObj_getNodeEnergy(node), cur_player[player].energy, cur_player[player].exp_criterion);

                die = rolldie(player);
                printf(" Die result : %i\n", die);

                if (die >= cur_player[player].exp_criterion)
                {
                    cur_player[player].flag_experiment = 0;
                    printf(" Experiment succeeded! You are free from the laboratory.\n");
                }
                else
                {
                    printf(" Experiment failed. You stay in the laboratory.\n");
                }
            }
            else
            {
                printf(" You are at the laboratory, but not in an experiment. Nothing happens.\n");
            }
            break;

        case SMMNODE_TYPE_HOME:
            //energy was already charged while moving (see goForward)
            printf(" You are at home.\n");
            break;

        case SMMNODE_TYPE_EXPERIMENT:
        {
            int lab = findLabNode();

            if (lab < 0)
            {
                printf(" There is no laboratory on the board. Nothing happens.\n");
                break;
            }

            cur_player[player].flag_experiment = 1;
            cur_player[player].exp_criterion = rand() % MAX_DIE + 1;
            cur_player[player].pos = lab;
            printf(" Experiment time! Moving to [%s]. Success criterion : %i or more\n",
                   smmObj_getObjName(smmdb_getData(LISTNO_NODE, lab)), cur_player[player].exp_criterion);
            break;
        }

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* food;

            if (food_nr <= 0)
            {
                printf(" There is no food card.\n");
                break;
            }

            printf(" Food chance! Press any key to pick a food card : ");
            c = getchar();
            if (c != '\n' && c != EOF)
                flushLine();

            food = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            cur_player[player].energy += smmObj_getFoodEnergy(food);
            printf(" You got [%s] : energy %+i -> %i\n", smmObj_getObjName(food),
                   smmObj_getFoodEnergy(food), cur_player[player].energy);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* fest;

            if (festival_nr <= 0)
            {
                printf(" There is no festival card.\n");
                break;
            }

            printf(" Festival! Press any key to pick a festival card : ");
            c = getchar();
            if (c != '\n' && c != EOF)
                flushLine();

            fest = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf(" MISSION : %s\n", smmObj_getObjName(fest));
            printf(" Press any key after you finish the mission : ");
            c = getchar();
            if (c != '\n' && c != EOF)
                flushLine();
            break;
        }

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    graduated_player = -1;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        void* obj = smmObj_genNode(name, type, credit, energy);
        if (obj == NULL || smmdb_addTail(LISTNO_NODE, obj) < 0)
        {
            printf("[ERROR] failed to store node %s\n", name);
            fclose(fp);
            return -1;
        }
        printf("Node %i : %s, type=%i (%s), credit=%i, energy=%i\n",
               board_nr, name, type,
               (type >= 0 && type < MAX_NODETYPE) ? smmObj_getNodeName((smmNode_e)type) : "unknown",
               credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr <= 0 || smmObj_getNodeType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[ERROR] the first node of the board must be the home node.\n");
        return -1;
    }


    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void* obj = smmObj_genFood(name, energy);
        if (obj == NULL || smmdb_addTail(LISTNO_FOODCARD, obj) < 0)
        {
            printf("[ERROR] failed to store food card %s\n", name);
            fclose(fp);
            return -1;
        }
        printf("Food card %i : %s, energy=%i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);


    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set
        void* obj = smmObj_genFestival(name);
        if (obj == NULL || smmdb_addTail(LISTNO_FESTCARD, obj) < 0)
        {
            printf("[ERROR] failed to store festival card %s\n", name);
            fclose(fp);
            return -1;
        }
        printf("Festival card %i : %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);



    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\nInput player number (1 ~ %i) : ", MAX_PLAYER);
        if (scanf("%i", &player_nr) != 1)
            player_nr = 0;
        flushLine();
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    //initial energy = energy of the home node
    generatePlayers(player_nr, smmObj_getNodeEnergy(smmdb_getData(LISTNO_NODE, 0)));

    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;
        int player = turn % player_nr;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n[Turn %i] %s's turn\n", turn + 1, cur_player[player].name);

        //4-2. die rolling (if not in experiment)
        if (cur_player[player].flag_experiment == 0)
        {
            die_result = rolldie(player);
            printf(" Die result : %i\n", die_result);

            //4-3. go forward
            goForward(player, die_result);

            if (isGraduated() >= 0)
                break;
        }

        //4-4. take action at the destination node of the board
        actionNode(player);

        //4-5. next turn
        turn++;
    }

    printf("\n\n*************** GAME OVER ***************\n");
    printf("%s graduated with %i credits!\n", cur_player[graduated_player].name, cur_player[graduated_player].credit);
    printGrades(graduated_player);

    return 0;
}
