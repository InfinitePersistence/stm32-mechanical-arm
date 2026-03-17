#ifndef __AG_STORE_H__
#define __AG_STORE_H__

#include <stdint.h>

//全片擦除
void ag_format_all(void);

// 写入接口
int ag_begin(uint16_t group_id);
int ag_push(int servo_id, int angle, int time_ms);
int ag_end(void);

// 读取接口
int ag_open(uint16_t group_id);
int ag_next(int *servo_id, int *angle, int *time_ms); // 1=有数据; 0=结束; <0=错误
void ag_close(void);

// 获取打开组的信息（上层可能需要）
int ag_get_open_info(uint16_t *group_id, uint32_t *count, uint32_t *data_len);


#endif


