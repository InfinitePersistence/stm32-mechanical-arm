/**
 * @file    ps2_loop.c
 * @brief   PS2 手柄主循环处理模块（舵机5范围修正为-135~135）
 * 
 * 摇杆控制策略：
 *   - 使用原始偏差（ps2.h宏已减中心）
 *   - 死区设为10，大于死区则调用Servo_Move，否则调用Servo_Stop停止舵机
 *   - 运动时间200ms，使运动平滑
 *   - 放开摇杆即停止，不会继续运动
 *   - 右摇杆X轴（舵机5）范围 -135°~135°，与舵机0、4一致
 */

#include "ps2_loop.h"
#include "ps2_timer.h"
#include "ps2.h"
#include "servo.h"
#include "main.h"
#include <stdio.h>

/*============================================================================
 * 常量与宏定义
 *============================================================================*/
#define KEY_COUNT               16
#define LONG_PRESS_THRESHOLD    500
#define REPEAT_INTERVAL         100

#define DEAD_ZONE               10          // 摇杆死区
#define MOVE_TIME               200         // 舵机运动时间（毫秒）

// 右摇杆X轴方向调整：1表示向右推为正角度，-1表示向左推为正角度
#define RIGHT_X_DIRECTION       1

/*============================================================================
 * 按键枚举定义
 *============================================================================*/
typedef enum {
    KEY_SELECT = 0,
    KEY_START,
    KEY_LEFT_UP,
    KEY_LEFT_RIGHT,
    KEY_LEFT_DOWN,
    KEY_LEFT_LEFT,
    KEY_LEFT_2,
    KEY_RIGHT_2,
    KEY_LEFT_1,
    KEY_RIGHT_1,
    KEY_RIGHT_UP,
    KEY_RIGHT_RIGHT,
    KEY_RIGHT_DOWN,
    KEY_RIGHT_LEFT,
    KEY_L3,
    KEY_R3
} KeyIndex;

/*============================================================================
 * 按键状态机数据结构
 *============================================================================*/
typedef struct {
    uint8_t  last_state;
    uint32_t press_time;
    uint8_t  continuous_flag;
    uint32_t last_action;
} KeyState;

static KeyState key_states[KEY_COUNT];

/*============================================================================
 * 按键→舵机映射表
 *============================================================================*/
typedef struct {
    int8_t servo_id;
    int8_t delta;
} KeyMapping;

static const KeyMapping key_map[KEY_COUNT] = {
    [KEY_SELECT]      = {-1, 0},
    [KEY_START]       = {-1, 0},
    [KEY_LEFT_UP]     = {1,  +1},
    [KEY_LEFT_DOWN]   = {1,  -1},
    [KEY_LEFT_LEFT]   = {0,  -1},
    [KEY_LEFT_RIGHT]  = {0,  +1},
    [KEY_RIGHT_UP]    = {4,  -2},
    [KEY_RIGHT_DOWN]  = {4,  +2},
    [KEY_RIGHT_LEFT]  = {5,  -2},
    [KEY_RIGHT_RIGHT] = {5,  +2},
    [KEY_LEFT_1]      = {2,  -1},
    [KEY_LEFT_2]      = {2,  +1},
    [KEY_RIGHT_1]     = {3,  -1},
    [KEY_RIGHT_2]     = {3,  +1},
    [KEY_L3]          = {-1, 0},
    [KEY_R3]          = {-1, 0}
};

/*============================================================================
 * 静态函数声明
 *============================================================================*/
static void key_init       (void);
static uint8_t get_key_state(KeyIndex key);
static void do_key_action  (KeyIndex key);
static void handle_key     (KeyIndex key);

/*============================================================================
 * 按键状态机函数实现
 *============================================================================*/
static void key_init(void)
{
    for (int i = 0; i < KEY_COUNT; i++) {
        key_states[i].last_state      = 0;
        key_states[i].press_time      = 0;
        key_states[i].continuous_flag = 0;
        key_states[i].last_action     = 0;
    }
}

static uint8_t get_key_state(KeyIndex key)
{
    switch (key) {
        case KEY_SELECT:      return PS2_SELECT;
        case KEY_START:       return PS2_START;
        case KEY_LEFT_UP:     return PS2_LEFT_UP;
        case KEY_LEFT_DOWN:   return PS2_LEFT_DOWN;
        case KEY_LEFT_LEFT:   return PS2_LEFT_LEFT;
        case KEY_LEFT_RIGHT:  return PS2_LEFT_RIGHT;
        case KEY_LEFT_1:      return PS2_LEFT_1;
        case KEY_LEFT_2:      return PS2_LEFT_2;
        case KEY_RIGHT_1:     return PS2_RIGHT_1;
        case KEY_RIGHT_2:     return PS2_RIGHT_2;
        case KEY_RIGHT_UP:    return PS2_RIGHT_UP;
        case KEY_RIGHT_DOWN:  return PS2_RIGHT_DOWN;
        case KEY_RIGHT_LEFT:  return PS2_RIGHT_LEFT;
        case KEY_RIGHT_RIGHT: return PS2_RIGHT_RIGHT;
        default:               return 0;
    }
}

static void do_key_action(KeyIndex key)
{
    if (key == KEY_SELECT) {
        Servo_Move(0, 0, MOVE_TIME);
        Servo_Move(1, 0, MOVE_TIME);
        Servo_Move(2, 0, MOVE_TIME);
        Servo_Move(3, 0, MOVE_TIME);
        Servo_Move(4, 0, MOVE_TIME);
        Servo_Move(5, 0, MOVE_TIME);
        return;
    }

    if (key == KEY_START) {
        Servo_Move(0, Servo_Init_Position_0, MOVE_TIME);
        Servo_Move(1, Servo_Init_Position_1, MOVE_TIME);
        Servo_Move(2, Servo_Init_Position_2, MOVE_TIME);
        Servo_Move(3, Servo_Init_Position_3, MOVE_TIME);
        Servo_Move(4, Servo_Init_Position_4, MOVE_TIME);
        Servo_Move(5, Servo_Init_Position_5, MOVE_TIME);
        return;
    }

    const KeyMapping *map = &key_map[key];
    if (map->servo_id < 0 || map->servo_id >= 6) return;

    int current = Servo[map->servo_id].current_angle;
    int new_angle = current + map->delta;
    Servo_Move(map->servo_id, new_angle, MOVE_TIME);
}

static void handle_key(KeyIndex key)
{
    uint8_t  state = get_key_state(key);
    uint32_t now   = millis();
    KeyState *ks   = &key_states[key];

    if (state) {
        if (!ks->last_state) {
            ks->press_time      = now;
            ks->continuous_flag = 0;
            ks->last_action     = now;
            do_key_action(key);
        } else {
            if (!ks->continuous_flag) {
                if (now - ks->press_time >= LONG_PRESS_THRESHOLD) {
                    ks->continuous_flag = 1;
                    ks->last_action     = now;
                    do_key_action(key);
                }
            } else {
                if (now - ks->last_action >= REPEAT_INTERVAL) {
                    ks->last_action = now;
                    do_key_action(key);
                }
            }
        }
    } else {
        ks->continuous_flag = 0;
    }

    ks->last_state = state;
}

/*============================================================================
 * PS2 主循环函数
 *============================================================================*/
void loop_ps2(void)
{
    static uint32_t last_read = 0;
    static uint8_t initialized = 0;

    if (!initialized) {
        key_init();
        initialized = 1;
    }

    // 每20ms读取一次手柄数据
    if (millis() - last_read >= 20) {
        last_read = millis();
        ps2_write_read(ps2_buf);

        // 判断手柄模式
        if (ps2_buf[1] == PS2_MODE_GRN)
            ps2_mode = 0;
        else if (ps2_buf[1] == PS2_MODE_RED)
            ps2_mode = 1;

        /*---------------- 摇杆模拟量控制（仅红灯模式） ----------------*/
        if (ps2_mode == 1) {
            // 获取原始偏差（宏已减去中心值）
            int lx = PS2_LEFT_X;
            int ly = PS2_LEFT_Y;
            int rx = PS2_RIGHT_X;
            int ry = PS2_RIGHT_Y;

            /* 左摇杆 X → 舵机0 (底座旋转) 范围 -135°~135° */
            if (abs(lx) > DEAD_ZONE) {
                int target0 = lx * 135 / 127;
                if (target0 < -135) target0 = -135;
                if (target0 > 135)  target0 = 135;
                Servo_Move(0, target0, MOVE_TIME);
            } else {
                Servo_Stop(0);
            }

            /* 左摇杆 Y → 舵机1 (大臂俯仰) 范围 -90°~90° */
            if (abs(ly) > DEAD_ZONE) {
                int target1 = ly * 90 / 127;
                if (target1 < -90) target1 = -90;
                if (target1 > 90)  target1 = 90;
                Servo_Move(1, target1, MOVE_TIME);
            } else {
                Servo_Stop(1);
            }

            /* 右摇杆 X → 舵机5 (根据物理结构确定功能) 范围 -135°~135° */
            if (abs(rx) > DEAD_ZONE) {
                int target5 = (rx * 135 / 127) * RIGHT_X_DIRECTION;
                if (target5 < -135) target5 = -135;
                if (target5 > 135)  target5 = 135;
                Servo_Move(5, target5, MOVE_TIME);
            } else {
                Servo_Stop(5);
            }

            /* 右摇杆 Y → 舵机4 (腕部俯仰) 范围 -135°~135° */
            if (abs(ry) > DEAD_ZONE) {
                int target4 = ry * 135 / 127;
                if (target4 < -135) target4 = -135;
                if (target4 > 135)  target4 = 135;
                Servo_Move(4, target4, MOVE_TIME);
            } else {
                Servo_Stop(4);
            }

            /* 调试打印：观察原始值和目标值（取消注释即可） */
            // printf("rx=%d, target5=%d\n", rx, target5);
        }

        /*---------------- 按键处理（所有模式均响应） ----------------*/
        for (int i = 0; i < KEY_COUNT; i++) {
            handle_key((KeyIndex)i);
        }
    }
}
