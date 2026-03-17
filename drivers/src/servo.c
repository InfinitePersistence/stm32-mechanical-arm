#include "servo.h"

// 6个舵机状态全局变量
Servo_t Servo[6];

// 角度转CCR
uint16_t Angle_to_CCR(int id, int angle) {
    if (id == 1) { // id=1: -90°~90°
        if (angle < -90) angle = -90;
        if (angle > 90) angle = 90;
        return (angle * 2000 / 180) + 1500;
    } else { // 其他: -135°~135°
        if (angle < -135) angle = -135;
        if (angle > 135) angle = 135;
        return (angle * 2000 / 270) + 1500;
    }
}


// CCR转角度
int CCR_to_Angle(int id, uint16_t ccr) {
    if (ccr < 500) ccr = 500;
    if (ccr > 2500) ccr = 2500;
    if (id == 1) {
        return (ccr - 1500) * 180 / 2000;
    } else {
        return (ccr - 1500) * 270 / 2000;
    }
}


// 设置舵机CCR
void Set_Servo_CCR(int id, uint16_t ccr) {
    switch(id) {
        case 0: TIM_SetCompare2(TIM2, ccr); break; 
        case 1: TIM_SetCompare3(TIM4, ccr); break; 
        case 2: TIM_SetCompare4(TIM4, ccr); break; 
        case 3: TIM_SetCompare1(TIM4, ccr); break; 
        case 4: TIM_SetCompare2(TIM4, ccr); break; 
        case 5: TIM_SetCompare1(TIM3, ccr); break; 
    }
}


// TIM1初始化
void TIM1_Control_Init(void){
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    TIM_TimeBaseStructure.TIM_Period = 99;
    TIM_TimeBaseStructure.TIM_Prescaler = 7199;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);

    NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);
    TIM_Cmd(TIM1, ENABLE);
}


// TIM4_PWM初始化
void TIM4_PWM_Init(u16 arr,u16 psc){  
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);	
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB  | RCC_APB2Periph_AFIO, ENABLE); 
	
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_8 | GPIO_Pin_6 | GPIO_Pin_7;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
 
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period = arr; 
    TIM_TimeBaseStructure.TIM_Prescaler =psc; 
    TIM_TimeBaseStructure.TIM_ClockDivision = 0; 
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
	
    TIM_OCInitTypeDef  TIM_OCInitStructure;	
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; 
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; 
    TIM_OC1Init(TIM4, &TIM_OCInitStructure);  
    TIM_OC2Init(TIM4, &TIM_OCInitStructure);  
    TIM_OC3Init(TIM4, &TIM_OCInitStructure);  
    TIM_OC4Init(TIM4, &TIM_OCInitStructure);
	
    TIM_OC1PreloadConfig(TIM4, TIM_OCPreload_Enable);  
    TIM_OC2PreloadConfig(TIM4, TIM_OCPreload_Enable);  
    TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);  
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);
	
    TIM_ARRPreloadConfig(TIM4, ENABLE); 
    TIM_Cmd(TIM4, ENABLE);  
}


// TIM2_PWM初始化
void TIM2_PWM_Init(u16 arr,u16 psc){  
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);	
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB  | RCC_APB2Periph_AFIO, ENABLE); 
	
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE); 
    GPIO_PinRemapConfig(GPIO_PartialRemap1_TIM2, ENABLE); 
 
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
 
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period = arr; 
    TIM_TimeBaseStructure.TIM_Prescaler =psc; 
    TIM_TimeBaseStructure.TIM_ClockDivision = 0; 
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
	
    TIM_OCInitTypeDef  TIM_OCInitStructure;	
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; 
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; 
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);  
	
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM2, ENABLE); 
    TIM_Cmd(TIM2, ENABLE);  
}

// TIM3_PWM初始化
void TIM3_PWM_Init(u16 arr,u16 psc){  
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);	
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB  | RCC_APB2Periph_AFIO, ENABLE); 
	
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE); 
    GPIO_PinRemapConfig(GPIO_PartialRemap_TIM3, ENABLE); 
	
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
 
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period = arr; 
    TIM_TimeBaseStructure.TIM_Prescaler =psc; 
    TIM_TimeBaseStructure.TIM_ClockDivision = 0; 
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);
	
    TIM_OCInitTypeDef  TIM_OCInitStructure;	
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; 
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; 
    TIM_OC1Init(TIM3, &TIM_OCInitStructure);  
	
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM3, ENABLE); 
    TIM_Cmd(TIM3, ENABLE);  
}

// 舵机初始位置
void Servo_Init_Position(void){
    Servo_Move(0,Servo_Init_Position_0,100);
    Servo_Move(1,Servo_Init_Position_1,100);
    Servo_Move(2,Servo_Init_Position_2,100);
    Servo_Move(3,Servo_Init_Position_3,100);
    Servo_Move(4,Servo_Init_Position_4,100);
    Servo_Move(5,Servo_Init_Position_5,100);
}

// 舵机初始化
void Servo_Init(void) {
    u16 arr = 20000 - 1; 	// 20ms周期
    u16 psc = 72 - 1;		// 分频值

    // 1. 初始化PWM定时器
    TIM4_PWM_Init(arr, psc);
    TIM2_PWM_Init(arr, psc);
    TIM3_PWM_Init(arr, psc);

    // 2. 初始化舵机状态
    for (int i = 0; i < 6; i++) 
    {
        Servo[i].current_angle = 0;
        Servo[i].current_ccr = Angle_to_CCR(i, 0); 
        Servo[i].target_angle = 0;
        Servo[i].target_ccr = Servo[i].current_ccr;
        Servo[i].is_moving = 0;
        Servo[i].stop_flag = 0;
        Servo[i].total_diff = 0;    
        Servo[i].moved_steps = 0;   
        Set_Servo_CCR(i, Servo[i].current_ccr);
    }
    Servo_Init_Position();
	
    // 3. 初始化运动控制定时器TIM1
    TIM1_Control_Init();
}

// 舵机移动指令
void Servo_Move(int id, int angle, int time) {
    if (id < 0 || id > 5) return;

	// 处理非法时间参数
    if (time <= 0) time = 10;
	
    // 设置目标
    Servo[id].target_angle = angle;
    Servo[id].target_ccr = Angle_to_CCR(id, angle);
    // 计算总差值（绝对值）
    Servo[id].total_diff = abs(Servo[id].target_ccr - Servo[id].current_ccr);
    // 重置已移动步数
    Servo[id].moved_steps = 0;
    
	if( time < 100 ) Servo[id].max_step = 20;
	if( time > 10000 ) time = 10000;
	Servo[id].max_step = (Servo[id].total_diff + 148) / (time / 10);	
	Servo[id].max_step = MIN(Servo[id].max_step , 20);	// 最大步长不超过20
	
	// 启动运动
    Servo[id].stop_flag = 0;
    Servo[id].is_moving = 1;
}
// 舵机停止
void Servo_Stop(int id) {
    if (id == -1) 
    {   // 停止所有
        for (int i = 0; i < 6; i++) Servo[i].stop_flag = 1;
    } 
    else if (id >= 0 && id < 6) 
    {
        Servo[id].stop_flag = 1;
    }
}

// 更新舵机角度
void Servo_Updata_hostcom(){
    printf("%d %d %d %d %d %d",Servo[0].current_angle,Servo[1].current_angle,Servo[2].current_angle,Servo[3].current_angle,Servo[4].current_angle,Servo[5].current_angle);
}

// （核心：动态步长计算）
void Servo_Loop(){
		// 遍历所有舵机
        for (int i = 0; i < 6; i++) 
        {
            if (!Servo[i].is_moving) continue;  // 非运动状态跳过
            if (Servo[i].stop_flag) {           // 停止标志触发,跳过
                Servo[i].is_moving = 0;
                continue;
            }

            // 计算当前差值
            int ccr_diff = Servo[i].target_ccr - Servo[i].current_ccr;
            int abs_diff = abs(ccr_diff);		// 取绝对值
            if (abs_diff == 0) {                // 到达目标
                Servo[i].is_moving = 0;
                Servo[i].moved_steps = 0;
                continue;
            }

            // ---------------- 动态步长核心逻辑 ----------------
            int current_step_val; // 当前需要移动的步长值
            int total_needed = Servo[i].total_diff; // 总需要移动的ccr差值
            int moved = Servo[i].moved_steps;       // 已移动步数
			
			uint32_t acc_total = ACC_CCR;	// 加速阶段移动的总步数
			uint32_t dec_total = DEC_CCR;	// 减速阶段移动的总步数
			
			if(acc_total + dec_total > total_needed){
					acc_total = total_needed / 2;
					dec_total = total_needed - acc_total;
			}
			
			// T 型加减速
            // 1. 加速阶段：前ACC_CCR，步长从1→MAX_STEP
            if (moved < acc_total) {
				current_step_val = moved / 6;
            }
            // 2. 减速阶段：最后DEC_CCR，步长从MAX_STEP→1
            else if (abs_diff < dec_total) {
				current_step_val = abs_diff / 6;
            }
            // 3. 匀速阶段：步长保持MAX_STEP
            else {
                current_step_val = Servo[i].max_step;
            }

            // 安全限制：步长不超过剩余差值、不超过最大步长、不小于1
            current_step_val = MIN(current_step_val, Servo[i].max_step);
            current_step_val = MIN(current_step_val, abs_diff);
			current_step_val = MAX(current_step_val, 1);
            

            // 确定步长方向（正/负）
            int step = (ccr_diff > 0) ? current_step_val : -current_step_val;

            // ---------------- 执行移动 ----------------
            if (abs_diff <= abs(step)) {
                // 最后一步：直接到达目标
                Servo[i].current_ccr = Servo[i].target_ccr;
                Servo[i].current_angle = Servo[i].target_angle;
                Servo[i].is_moving = 0;
                Servo[i].moved_steps = 0;
            } else {
                // 移动一步
                Servo[i].current_ccr += step;
                Servo[i].current_angle = CCR_to_Angle(i, Servo[i].current_ccr);
                Servo[i].moved_steps += abs(step); // 累加已移动步数
            }
            Set_Servo_CCR(i, Servo[i].current_ccr);
        }
}


// TIM1中断服务函数
void TIM1_UP_IRQHandler(void) {
    if (TIM_GetITStatus(TIM1, TIM_IT_Update)!= RESET) 
    {
        TIM_ClearITPendingBit(TIM1, TIM_IT_Update);	//清中断标志位
		
		
		Servo_Loop();	// 舵机动态步长计算及控制  10ms执行一次
		Action_group_loop();	// 动作组控制	10ms执行一次
		
    }
}
