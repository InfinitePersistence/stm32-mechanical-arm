#include "servo_action_group.h"

int Action_group[ACTION_MAX*3*6] = {0};
uint16_t par_id=0;
uint16_t Action_group_ID=0;

uint8_t Action_exec_flag = 1;
uint8_t Action_busy_flag = 0;
uint16_t max_time = 0;
uint16_t count = 0;



void Action_group_Init_W25(){
	par_id = 0;	// 清零，准备接收参数
	printf("par_id:%d \r\n",par_id);
	printf("Action_group_ID:%d \r\n",Action_group_ID);
}


void Action_group_Wirte_W25(uint16_t Action_group_ID)
{
    printf("Action_group_ID:%hu write begin!\r\n", Action_group_ID);
    printf("par_id:%d \r\n", par_id);

    int rc = ag_begin(Action_group_ID);
    printf("ag_begin rc=%d\r\n", rc);
    if (rc != 0) return;

    for (int i = 0; i < par_id; i += 3)
    {
        rc = ag_push(Action_group[i], Action_group[i+1], Action_group[i+2]);
        printf("ag_push rc=%d -> %d %d %d\r\n", rc,
               Action_group[i], Action_group[i+1], Action_group[i+2]);
        if (rc != 0) { ag_end(); return; } // 防呆：提前结束会话
    }

    rc = ag_end();
    printf("ag_end rc=%d\r\n", rc);

    if (rc == 0) printf("Action_group_ID:%hu write success!\r\n", Action_group_ID);
}

void Action_group_Read_W25(uint16_t Action_group_ID)
{
    memset(Action_group, 0, sizeof(Action_group));
    printf("Action_group_ID:%hu read begin!\r\n", Action_group_ID);

    int rc = ag_open(Action_group_ID);
    printf("ag_open rc=%d\r\n", rc);
    if (rc != 0) return;

    int id, angle, time;
    par_id = 0;

    while (1)
    {
        rc = ag_next(&id, &angle, &time);
        if (rc != 1) break;

        Action_group[par_id++] = id;
        Action_group[par_id++] = angle;
        Action_group[par_id++] = time;
        printf("%d %d %d\r\n", id, angle, time);

        // 防止数组越界
        if (par_id + 3 > (ACTION_MAX*3*6)) {
            printf("Action_group buffer overflow!\r\n");
            break;
        }
    }

    printf("ag_next end rc=%d\r\n", rc); // 0=正常结束; 负数=错误
    ag_close();
    printf("Action_group_ID:%hu read success!\r\n", Action_group_ID);
}

// -----------------------  执行动作组函数  -------------------
void Action_group_Move()
{
	Action_exec_flag = 1;
	Action_busy_flag = 0;
	max_time = 0;
	count = 0;
}

// -----------------------  执行动作组loop  -------------------
void Action_group_loop()	// 10ms执行一次
{
	if(Action_exec_flag && !Action_busy_flag)	// 判断运动标志位置1 与 忙标志位置0
	{
		for(int i = 0; i < 6; i++)
		{
			Servo_Move(Action_group[count+i*3+0],Action_group[count+i*3+1],Action_group[count+i*3+2]);
			if(max_time <= Action_group[count+i*3+2])max_time = Action_group[count+i*3+2];
		}
		Action_busy_flag = 1;
		count+=18;
	}
	
	if(max_time <= 0)
	{
		Action_busy_flag = 0;
	}
	if(count >= par_id)
	{
		Action_exec_flag = 0;
	}
	max_time-=10;
}





