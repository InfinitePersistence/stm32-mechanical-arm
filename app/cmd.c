#include "cmd.h"
#include "uart.h"
#include <string.h>
#include <stdio.h>
#include "protocol.h"
#include "servo.h"
#include "servo_action_group.h"

#define CMD_LINE_MAX 64

typedef struct {
    char line[CMD_LINE_MAX];
    int  idx;
    int  overflow;
} CmdCtx;

static CmdCtx ctx_usb = {0};  // USART1
static CmdCtx ctx_bt  = {0};  // USART3（蓝牙）

static void cmd_handle_line(const char *s)
{
	
    // 空行直接丢掉
    if (s[0] == '\0') return;

    if (strcmp(s, "selfcheck") == 0) {
        uart_selftest();
        return;
    }

    int id, angle,time;
    if (sscanf(s, "MOVE %d %d %d", &id, &angle,&time) == 3) {
        Servo_Move(id, angle,time);
				printf("OK theta%d to %d\r\n", id, angle);
        return;
    }
	
	if (strcmp(s, "STOP") == 0) {
        Servo_Stop(-1);
        return;
    }
	
	if (strcmp(s, "GET") == 0) {
        Servo_Updata_hostcom();
        return;
    }
	
	if (sscanf(s, "START %hu",&Action_group_ID) == 1) {
		Action_group_Init_W25();
        return;
    }
	
    if (sscanf(s, "ACTION %d %d %d", &id, &angle, &time) == 3) {
		
		Action_group[par_id++] = id;
		Action_group[par_id++] = angle;
		Action_group[par_id++] = time;
		
		printf("OK, %d %d %d \r\n", Action_group[par_id-3], Action_group[par_id-2], Action_group[par_id-1]);
		printf("par_id:%d \r\n",par_id);
        return;
    }
	
	if (strcmp(s, "END") == 0) {
        Action_group_Wirte_W25(Action_group_ID);
        return;
    }
	
	if (strcmp(s, "CLEARALL") == 0) {
        ag_format_all();
        return;
    }
	
	if (sscanf(s, "EXEC %hu", &Action_group_ID) == 1) {
        
		Action_group_Read_W25(Action_group_ID);
		Action_group_Move();
		
        return;
    }
	

    printf("Unknown cmd: [%s]\r\n", s);
}

static void feed_char(CmdCtx *ctx, uint8_t b)
{
    // 忽略回车
    if (b == '\r') return;

    // 如果是结束符：# 或 \n
    if (b == '#' || b == '\n')
    {
        if (!ctx->overflow && ctx->idx > 0)
        {
            ctx->line[ctx->idx] = '\0';
            cmd_handle_line(ctx->line);
        }

        // 清空状态
        ctx->idx = 0;
        ctx->overflow = 0;
        return;
    }

    if (ctx->overflow) return;

    if (ctx->idx < (CMD_LINE_MAX - 1))
    {
        ctx->line[ctx->idx++] = (char)b;
    }
    else
    {
        ctx->overflow = 1;  // 超长丢弃直到遇到结束符
    }
}

void cmd_init(void)
{
    memset(&ctx_usb, 0, sizeof(ctx_usb));
    memset(&ctx_bt,  0, sizeof(ctx_bt));
}

void cmd_poll(void)
{
    uint8_t b;
		

    while (uart_read_byte(&b)) {
        feed_char(&ctx_usb, b);
    }

    while (uart3_read_byte(&b)) {
        feed_char(&ctx_bt, b);
    }
}

