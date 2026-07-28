#include "main.h"                          // 主头文件，包含硬件驱动基础定义
/* 测试函数头文件 */
#include "test_adc.h"                       // ADC驱动头文件（电感采集）
#include "test_enc.h"                       // 编码器驱动头文件（速度检测）
#include "test_exti.h"                      // 外部中断驱动头文件
#include "test_timer.h"                     // 定时器驱动头文件（5ms中断）
#include "test_uart.h"                      // 串口驱动头文件（通信）
#include "test_eeprom.h"                    // EEPROM驱动头文件（参数存储）
#include "test_mpu6050.h"                   // MPU6050陀螺仪驱动头文件
#include "test_icm20602.h"                  // ICM20602陀螺仪驱动头文件
#include "test_9ax.h"                       // 九轴传感器驱动头文件
#include "test_ano_dt.h"                    // 匿名数传驱动头文件
#include "test_key.h"                       // 按键驱动头文件
#include "test_led.h"                       // LED驱动头文件
#include "test_oled.h"                      // OLED显示驱动头文件
#include "test_pwm.h"                       // PWM驱动头文件（电机/舵机）
#include "test_ccd.h"                       // CCD摄像头驱动头文件
#include "test_lsm6dsr.h"                   // LSM6DSR陀螺仪驱动头文件
#include <stdlib.h>                         // 标准库（abs绝对值函数）2026/7/22

#define FILTER_COEFF  0.6f   // 一阶低通滤波系数：0.4~0.8，越小越平滑，越大响应越快
#define DEAD_ZONE     8      // 死区范围：±8，偏差小于此值时强制归零，消除小幅抖动


/**
 * @brief 毫秒级软件延时函数
 * @param ms 延时毫秒数
 * @note 使用xdata存储临时变量，利用外部RAM节省内部资源
 */
void delayms(uint32_t ms)  
{
    while(ms--)                 // 外层循环：毫秒数递减
    {
        uint16_t xdata i = 300; // 内层循环次数，决定1ms的延时长度
        while(i--)              // 内层循环：消耗时间
        {
            NOP(50);            // 执行50次空操作，进一步增加延时
        }
    }
}

// 舵机参数定义
#define Servo_Delta 150            // 舵机左右转动的最大偏移量，与舵机型号、拉杆长度有关
#define Servo_Left_Max   (Servo_Center_Mid+Servo_Delta)  // 舵机左转极限值（中心+偏移）
#define Servo_Right_Min  (Servo_Center_Mid-Servo_Delta)  // 舵机右转极限值（中心-偏移）

// ==================== 传感器数据变量 ====================
unsigned int  diangan[4];           // 4路电感原始ADC值（0~4095）
short leftP=0,leftV=0,rightV=0,rightP=0;  // 归一化后电感值（0~100）：V=垂直方向，P=水平方向
short TempAngle_P = 0,Last_TempAngle_P=0;   // 水平偏差（当前值、上次值）
short TempAngle_V = 0,Last_TempAngle_V=0;   // 垂直偏差（当前值、上次值）
short Error_P=0,Error_V=0;                  // 偏差微分值（用于PID的D项）

// ==================== 电机控制变量 ====================
short MotorDuty1=0;          // 左电机PWM占空比（正值前进，负值后退）
short MotorDuty2=0;          // 右电机PWM占空比（正值前进，负值后退）

// ==================== PID参数 ====================
float DJ_KP1=0.5,DJ_KD1=0.5,DJ_V1 = 0.00;  // 直道PD参数：KP=比例系数，KD=微分系数
float DJ_KP2=1.5,DJ_KD2=0.6,DJ_V2 = 0.00;  // 弯道PD参数：增大KP和KD提高响应速度
short ServoDuty=0,Last_ServoDuty=0;         // 舵机输出值（相对于中位的偏移量）

// ==================== 状态标志变量 ====================
short Err_speed = 0;                    // 转弯差速量
short S_curve=0,Straight=0,Stop=0;      // 路况标志：S_curve=弯道，Straight=直道，Stop=停车
short devi_fig=0;                       // 当前状态编号（0~8），用于steering_control的switch判断
static char is_straight = 1;            // 带滞回的直道标志：0=弯道，1=直道，上电默认直道
short time = 0;                         // 时间计数器（未使用）

// ==================== 按键与调试变量 ====================
short key_flag= 0;                      // 按键标志（未使用）
short zhi_wan = 25;                     // 直弯判断阈值（已被滞回逻辑替代，保留兼容）
short xiao_da = 1;                      // 小大弯判断阈值（未使用）
short motor_flag = 1;                   // 电机使能开关：1=使能，0=禁用（安全保护）
short jiemian = 0;                      // OLED显示界面编号：0=直道参数，1=弯道参数，2=阈值

// ==================== 圆环相关变量 ====================
//short DJ_KP4=1.8,DJ_KD4=0.0;           // 备用圆环PID参数（已注释）
short DJ_KP5=2.7  ,DJ_KD5=0.0;          // 圆环内部比例系数（积分法P项）
short DJ_KP6=2.0,DJ_KD6=0.0;            // 出圆环比例系数（纯P控制）
short DJ_KP7=1.5,DJ_KD7=0.0;            // 备用参数（未使用）

// 圆环状态机标志位
short Round=0;         // 圆环总标志：0=无圆环，1=检测到圆环
short Round_In=0;      // 进入圆环标志：0=未进入，1=已进入
short Rounding=0;      // 圆环中标志：0=不在圆环中，1=在圆环中（当前未使用）
short Round_Out=0;     // 出圆环标志：0=未出，1=已出
short Round_Oflag=0;   // 圆环状态细分：0=初始，1=检测到入口，2=进入内部

short infrared =0;     // 光电传感器标志位（未使用）

// 积分法入环变量（核心！）
float Round_Integral = 0.0f;   // 积分累加器，持续累加偏差驱动转向
float Round_KI = 0.9f;         // 积分系数，决定积分速度（0.3~1.5）
short Round_Int_Max = 200;     // 积分上限，防止积分饱和导致转向过度
short Round_Int_Min = -200;    // 积分下限

// ==================== 函数声明 ====================
void InductorNormal (void);              // 电感采集与归一化函数
void Discern(void);                      // 赛道元素识别函数（状态机）
void steering_control(void);             // 转向控制函数（PID计算）
void OLED_show(void);                    // OLED显示函数（调试信息）
void MotorCtrl (int16_t duty1,int16_t duty2);  // 电机控制函数
void Key_Scan(void);                     // 按键扫描函数（参数调节）

/**
 * @brief 主函数：系统初始化 + 主循环
 * @note 核心控制逻辑在定时器1中断中执行（dianci函数，每5ms）
 *       主循环仅处理按键扫描和OLED显示
 */
void main()
{
    char txt[36] = {0};  // OLED显示临时字符串缓冲
    
    // 系统配置说明（STC8单片机注意事项）
    // 1. 系统时钟默认使用ISP软件设置的IRC频率，修改需同步stc8.h中的MAIN_Fosc
    // 2. 单片机栈大小有限，尽量使用全局变量
    // 3. 局部变量需在函数开头声明
    // 4. P54默认为复位引脚，设为普通IO需改RSTCFG=0x00
    // 5. UART收发使用串口中断，需开启总中断
    
    RSTCFG = 0x50;       // 复位寄存器配置：P54用作复位引脚
    EA = 1;              // 开启总中断（必须在初始化外设前开启）
    
    // ==================== 外设初始化 ====================
    LED_Init();          // LED初始化（指示灯）
    KEY_Init();          // 按键初始化（参数调节）
    OLED_Init();         // OLED显示屏初始化
    delayms(500);       // 等待OLED稳定（500ms）
    OLED_CLS();          // 清屏（清除初始化残留画面）
    
    // ==================== 电机和舵机PWM初始化 ====================
    // 参数：(定时器编号, PWM通道, 频率Hz, 初始占空比)
    PWM_Init(0, 0, 12500, 0);   // 左电机正转通道（P10），12500Hz
    PWM_Init(1, 1, 12500, 0);   // 左电机反转通道（P22），12500Hz
    PWM_Init(1, 2, 12500, 0);   // 右电机正转通道（P24），12500Hz
    PWM_Init(1, 3, 12500, 0);   // 右电机反转通道（P26），12500Hz
    PWM_Init(0, 7, 50, Servo_Center_Mid);  // 舵机通道（P17），50Hz，初始中位
    
    // ==================== 传感器初始化 ====================
    ADC8_Init() ;       // ADC8通道初始化（P00，左垂直电感）
    ADC9_Init() ;       // ADC9通道初始化（P01，左水平电感）
    ADC10_Init();       // ADC10通道初始化（P02，右水平电感）
    ADC11_Init();       // ADC11通道初始化（P03，右垂直电感）
    
    PIN_InitStandard(1, 1);   // P11初始化（光电管方向管脚）
    PIN_InitStandard(3, 7);   // P37初始化（干簧管方向管脚）
    PIN_InitPushPull(1, 6);   // P16初始化（蜂鸣器，推挽输出）
    
    // ==================== 定时器中断初始化 ====================
    TIMER1_Init(5000);  // 定时器1初始化，5ms中断周期（核心控制周期）
    
    // ==================== 主循环 ====================
    // 主循环仅处理人机交互，核心控制逻辑在定时器中断中执行
    while(1)
    { 
        Key_Scan();        // 按键扫描（调节PID参数）
        OLED_show();       // OLED显示（调试信息）
        // 注意：主循环中没有延时，按键扫描内部有100ms消抖延时
    }
}

/**
 * @brief 核心控制函数：每5ms由定时器1中断调用
 * @note 执行顺序：采集电感 → 识别赛道 → 计算控制量 → 输出控制信号
 */
void dianci(void)
{
    InductorNormal();                      // 步骤1：采集4路电感ADC值，归一化，计算偏差（滤波+死区）
    Discern();                             // 步骤2：识别赛道元素（直道/弯道/圆环），设置状态标志
    steering_control();                    // 步骤3：根据状态计算舵机和电机控制量（PID/积分法）
    
    PWM_SetDuty(0, 7, Servo_Center_Mid + ServoDuty);  // 步骤4：输出舵机控制信号（中位+偏移）
    MotorCtrl(MotorDuty1, MotorDuty2);                 // 步骤5：输出电机控制信号（左右轮占空比）
}

/**
 * @brief 赛道元素识别函数（状态机）
 * @note 根据4路电感值判断当前路况，设置状态标志devi_fig
 *       优先级：停车 > 圆环 > 直道/弯道
 */
void Discern(void)
{
    // ==================== 1. 停车检测（最高优先级）====================
    if(leftV < 3 && rightV < 3)  // 左右垂直传感器都接近0，说明冲出赛道
    {
        Round = 0;      // 清除圆环标志
        Straight = 0;   // 清除直道标志
        S_curve = 0;    // 清除弯道标志
        Stop = 1;       // 设置停车标志
    }
    
    // ==================== 2. 圆环入口检测 ====================
    // 条件：右侧两个传感器(rightP, rightV)同时下降，且是首次检测
    else if((rightP < 30) && (rightV < 30) && Round==0 && Round_Oflag==0)
    {
        Round = 1;           // 标记检测到圆环
        Round_Oflag = 1;     // 圆环状态：检测到入口
    }
    
    // ==================== 3. 直道/弯道判断（带滞回的状态机）===================
    // 仅在非圆环状态时执行（Round == 0）
    else if(Round == 0)
    {
        if(is_straight)  // 当前是直道状态
        {
            // 直道切弯道：提前切换，防止冲出赛道
            // 条件：任一侧传感器值下降，或左右偏差过大
            if((leftV < 30) || (rightV < 25) || (abs(leftV - rightV) > 25))
            {
                is_straight = 0;  // 切换到弯道状态
                Straight = 0;     // 清除直道标志
                S_curve = 1;      // 设置弯道标志
            }
        }
        else  // 当前是弯道状态
        {
            // 弯道切直道：需要更高的阈值才切换，防止频繁抖动（滞回）
            // 条件：两侧传感器值都足够高，且左右偏差小
            if((leftV > 35) && (rightV > 35) && (abs(leftV - rightV) < 15))
            {
                is_straight = 1;  // 切换回直道状态
                Straight = 1;     // 设置直道标志
                S_curve = 0;      // 清除弯道标志
            }
        }
    }
    
    // ==================== 4. 圆环状态机 ====================
    // 阶段1：检测到圆环入口，等待进入
    if(Round==1 && Round_In==0 && Round_Oflag==1)
    {
        P(1,6) = 1;         // 蜂鸣器响（提示检测到圆环）
        Straight = 1;       // 暂时按直道行驶
        S_curve = 0;
        Stop = 0;
        
        // 进入圆环条件：右垂直传感器下降（离开黑线），左垂直仍有信号
        if((rightV < 20) && (leftV > 30))
        {
            Round_Oflag = 2;         // 圆环状态：进入内部
            Round_In = 1;            // 标记已进入圆环
            Straight = 0;            // 不再是直道
            S_curve = 0;
            Stop = 0;
            Round_Integral = 0.0f;   // 关键！重置积分器，准备积分法控制
        }
    }
    // 阶段2：圆环内部（积分法处理）
    else if(Round==1 && Round_In==1 && Round_Oflag==2)
    {
        P(1,6) = 0;         // 蜂鸣器关闭
        
        // 出圆环条件：左垂直传感器骤升（重新检测到黑线），右垂直仍低
        if((leftV > 70) && (rightV < 20))
        {
            Round_Out = 1;       // 标记出圆环
            P(1,6) = 1;          // 蜂鸣器响（提示出圆环）
            
            // 重置所有圆环标志，恢复正常循迹
            Round = 0;
            Round_In = 0;
            Rounding = 0;
            Round_Out = 0;
            Round_Oflag = 0;
            Round_Integral = 0.0f;  // 重置积分器
        }
    }
    // 阶段3：备用出圆环逻辑（Rounding状态，当前未使用）
    else if(Round==1 && Rounding==1 && (leftV > 70) && (rightV < 20))
    {
        Round_Out = 1;
        P(1,6) = 1;
        if(Round_Out == 1)
        {
            // 同上，重置所有标志位
            Round = 0;
            Round_In = 0;
            Rounding = 0;
				Round_Out = 0;
            Round_Oflag = 0;
            Round_Integral = 0.0f;  // 重置积分器
        }
    }
    
    // ==================== 5. 状态编号映射 ====================
    // 将各种标志位映射为唯一的状态编号，供steering_control的switch使用
    if(Straight == 1)
        devi_fig = 0;        // 状态0：直道
    else if(S_curve == 1)
        devi_fig = 1;        // 状态1：弯道
    else if(Stop == 1)
        devi_fig = 3;        // 状态3：停车
    else if(Round_In == 1)
        devi_fig = 4;        // 状态4：进圆环
    else if(Rounding == 1)
        devi_fig = 5;        // 状态5：圆环中（当前未使用）
    else if(Round_Out == 1)
        devi_fig = 6;        // 状态6：出圆环
    else if(Round_Oflag == 1)
        devi_fig = 7;        // 状态7：检测到圆环入口
}

/**
 * @brief 转向控制函数（PID计算 + 电机差速）
 * @note 根据devi_fig状态编号计算舵机和电机控制量
 *       舵机：PD控制（直道/弯道）或PI积分法（圆环）
 *       电机：基础速度 ± 差速
 */
void steering_control(void)
{
    // ===== 局部变量声明（Keil C51 要求放在函数开头） =====
    int base_speed;          // 基础速度（根据路况选择）
    int diff;                // 差速量（与舵机转角成正比）

    // ===== 1. 舵机控制（根据状态选择不同控制算法） =====
    switch(devi_fig)
    {
        case 0:  // 状态0：直道 → PD控制
            // ServoDuty = 比例项(P) + 微分项(D)
            // TempAngle_V：当前水平偏差，DJ_KP1：直道比例系数
            // Error_V：偏差微分（当前-上次），DJ_KD1：直道微分系数
            ServoDuty = (int)(TempAngle_V * DJ_KP1 + Error_V * DJ_KD1);
            break;

        case 1:  // 状态1：弯道 → PD控制（参数更大）
            // DJ_KP2和DJ_KD2比直道大，提高响应速度
            ServoDuty = (int)(TempAngle_V * DJ_KP2 + Error_V * DJ_KD2);
            break;

        case 3:  // 状态3：停车 → 舵机回中
            ServoDuty = 0;  // 舵机回到中位，不转向
            break;

        case 4:  // 状态4：进圆环 → 积分法（PI控制）
            // 积分累加：每5ms执行一次，持续累加偏差
            Round_Integral += (float)TempAngle_V * Round_KI;
            // 积分限幅：防止积分饱和导致转向过度
            if (Round_Integral > Round_Int_Max) Round_Integral = Round_Int_Max;
            if (Round_Integral < Round_Int_Min) Round_Integral = Round_Int_Min;
            // 舵机输出 = 比例控制(P) + 积分控制(I)
            // 积分器持续累积偏差，驱动舵机持续转向
            ServoDuty = (int)(TempAngle_V * DJ_KP5 + Round_Integral);
            break;

        case 5:  // 状态5：圆环中 → 积分法（PI控制）
            // 持续积分累加（与进圆环逻辑相同）
            Round_Integral += (float)TempAngle_V * Round_KI;
            // 积分限幅
            if (Round_Integral > Round_Int_Max) Round_Integral = Round_Int_Max;
            if (Round_Integral < Round_Int_Min) Round_Integral = Round_Int_Min;
            // 舵机输出 = 比例控制 + 积分控制
            ServoDuty = (int)(TempAngle_V * DJ_KP5 + Round_Integral);
            break;

        case 6:  // 状态6：出圆环 → 纯P控制
            // 恢复正常循迹，只用比例控制
            ServoDuty = (int)(TempAngle_V * DJ_KP6);
            break;

        case 7:  // 状态7：检测到圆环入口 → 预转向
            ServoDuty = -30;  // 小幅右转，准备进入圆环
            break;

        case 8:  // 状态8：备用（左转预转向）
            ServoDuty = 30;   // 小幅左转
            break;

        default:  // 未知状态 → 舵机回中
            ServoDuty = 0;
            break;
    }

    // 舵机输出限幅：防止舵机转角超过机械极限
    if (ServoDuty > Servo_Delta)  ServoDuty = Servo_Delta;   // 左转极限
    if (ServoDuty < -Servo_Delta) ServoDuty = -Servo_Delta;  // 右转极限


    // ===== 2. 电机控制 =====
    // 2.1 停车优先：停车标志为1时，直接停止电机
    if (Stop == 1) {
        MotorDuty1 = 0;
        MotorDuty2 = 0;
        return;
    }

    // 2.2 正常行驶：根据直弯选择基础速度
    // 负数表示前进方向（与MotorCtrl中正负定义一致）
    if (S_curve == 1) {
        base_speed = -1000;   // 弯道减速，避免冲出赛道
    } else {
        base_speed = -1700;   // 直道全速，提高速度
    }

    // 2.3 计算差速量：与舵机转角成正比
    // 系数0.2可调整（0.2~0.5），越大差速效果越强，转弯越灵敏
    diff = (int)(ServoDuty * 0.2);

    // 2.4 最终电机占空比 = 基础速度 ± 差速
    // 左转时：ServoDuty>0，左轮慢(base_speed+diff更接近0)，右轮快(base_speed-diff更负)
    // 右转时：ServoDuty<0，左轮快，右轮慢
    MotorDuty1 = base_speed + diff;   // 左轮占空比
    MotorDuty2 = base_speed - diff;   // 右轮占空比

    // 2.5 安全开关：motor_flag=0时禁用电机（紧急停车保护）
    if (motor_flag == 0) {
        MotorDuty1 = 0;
        MotorDuty2 = 0;
    }
}

/**
 * @brief 按键扫描函数（参数调节）
 * @note 三个按键功能：
 *       按键1：切换显示界面（0→1→2→0）
 *       按键2：增加当前界面的参数
 *       按键3：减少当前界面的参数
 */
void Key_Scan(void)
{
    char key_value = 0;       // 按键值缓冲
    key_value = KEY_Read(1);  // 读取按键值（1/2/3分别对应三个按键）
    
    // ========== 按键1：切换界面 ==========
    if(key_value == 1)
    {
        if(jiemian == 0)
            jiemian = 1;      // 界面0→界面1
        else if(jiemian == 1)
            jiemian = 2;      // 界面1→界面2
        else if(jiemian == 2)
            jiemian = 0;      // 界面2→界面0（循环）
    }
    // ========== 按键2：增加参数 ==========
    else if(key_value == 2)
    {
        if(jiemian == 0)
            DJ_KP1 += 0.1;    // 界面0：增加直道KP参数
        else if(jiemian == 1)
            DJ_KP2 += 0.1;    // 界面1：增加弯道KP参数
        else if(jiemian == 2)
            zhi_wan += 1;     // 界面2：增加直弯阈值（已被滞回逻辑替代）
    }
	// ========== 按键3：减少参数 ==========
    else if(key_value == 3)
    {
        if(jiemian == 0)
            DJ_KP1 -= 0.1;    // 界面0：减少直道KP参数
        else if(jiemian == 1)
            DJ_KP2 -= 0.1;    // 界面1：减少弯道KP参数
        else if(jiemian == 2)
            zhi_wan -= 1;     // 界面2：减少直弯阈值
    }
    
    delayms(100);  // 按键消抖延时（100ms），防止一次按键触发多次
}

/**
 * @brief OLED显示函数（调试信息）
 * @note 8行显示内容：
 *       第0行：电感原始ADC值
 *       第1行：归一化后电感值（leftV, leftP, rightP, rightV）
 *       第2行：水平偏差和垂直偏差（TempAngle_V, TempAngle_P）
 *       第3行：电机PWM占空比（MotorDuty1, MotorDuty2）
 *       第4行：当前状态编号（devi_fig）
 *       第5行：直道PID参数（DJ_KP1, DJ_KD1）+ 界面编号
 *       第6行：弯道PID参数（DJ_KP2, DJ_KD2）+ 直弯阈值
 *       第7行：圆环参数（Round标志, KI系数, 积分值）
 */
void OLED_show(void)
{
    char txt[30];  // 显示缓冲区
    
    sprintf(txt,"%4d %4d %4d %4d    ", diangan[0],diangan[1],diangan[2],diangan[3]);  // 第0行：电感原始ADC值
    OLED_P6x8Str(0,0,(u8*)txt);
    
    sprintf(txt,"L:%03d %03d %03d %03d", leftV,leftP,rightP,rightV);  // 第1行：归一化后电感值
    OLED_P6x8Str(0,1,(u8*)txt);
    
    sprintf(txt,"T:%04d %04d", TempAngle_V, TempAngle_P);  // 第2行：水平/垂直偏差
    OLED_P6x8Str(0,2,(u8*)txt);
    
    sprintf(txt,"PWM:%04d %04d ", MotorDuty1, MotorDuty2);  // 第3行：电机PWM值
    OLED_P6x8Str(0,3,(u8*)txt);
    
    sprintf(txt,"flag:%3d ", devi_fig);  // 第4行：状态标志编号
    OLED_P6x8Str(0,4,(u8*)txt);
    
    sprintf(txt,"P1:%1.1f  %1.3f  %d   ", DJ_KP1, DJ_KD1, jiemian);  // 第5行：直道参数+界面
    OLED_P6x8Str(0,5,(u8*)txt);
    
    sprintf(txt,"P2:%1.1f  %1.3f   %d  ", DJ_KP2, DJ_KD2, zhi_wan);  // 第6行：弯道参数+阈值
    OLED_P6x8Str(0,6,(u8*)txt);
    
    sprintf(txt,"Round:%d KI:%1.1f Int:%5.1f", Round, Round_KI, Round_Integral);  // 第7行：圆环参数
    OLED_P6x8Str(0,7,(u8*)txt);
}

/*void InductorNormal (void)
{
		ADC_GetValue(8,diangan[0]);    	// 读取ADC8通道值  P00
		ADC_GetValue(9,diangan[1]);			// 读取ADC9通道值	 P01
		ADC_GetValue(10,diangan[2]); 		// 读取ADC10通道值 P02
		ADC_GetValue(11,diangan[3]);		// 读取ADC11通道值 P03
		
		leftV =  (float)(diangan[0] - 100.0) / (1800.0 - 100.0) * 100.0;		// 电感归一化
		leftP =  (float)(diangan[1] - 100.0) / (1800.0 - 100.0) * 100.0;		// 电感归一化
		rightP = (float)(diangan[2] - 100.0) / (1800.0 - 100.0) * 100.0;		// 电感归一化
		rightV = (float)(diangan[3] - 100.0) / (1800.0 - 100.0) * 100.0;		// 电感归一化			

		leftP = (leftP < 0) ? 0 : leftP;            //归一化后限制输出幅度
		leftP = (leftP > 100) ? 100 : leftP;			  //归一化后限制输出幅度
		rightV = (rightV < 0) ? 0 : rightV;				  //归一化后限制输出幅度
		rightV = (rightV > 100) ? 100 : rightV;			//归一化后限制输出幅度
		leftV = (leftV < 0) ? 0 : leftV;				    //归一化后限制输出幅度
		leftV = (leftV > 100) ? 100 : leftV;			  //归一化后限制输出幅度
		rightP = (rightP < 0) ? 0 : rightP;				  //归一化后限制输出幅度
		rightP = (rightP > 100) ? 100 : rightP;			//归一化后限制输出幅度	
		
		// 防止除以零：当传感器值都为0时，设置默认偏差
		if((leftV + rightV) > 0)
			TempAngle_V=(leftV-rightV)*100/(leftV+rightV);	// 差比和计算水平偏差
		else
			TempAngle_V = 0;									// 传感器未检测到信号时默认无偏差
		Error_V = TempAngle_V-Last_TempAngle_V;					// 水平偏差微分
		
		if (TempAngle_V > -3 && TempAngle_V < 3)  // 死区设为 ±3
{
    TempAngle_V = 0;
}
		
		Last_TempAngle_V = TempAngle_V;								  // 记忆水平偏差
		
		if((leftP + rightP) > 0)
			TempAngle_P=(leftP-rightP)*100/(leftP+rightP);	// 垂直偏差
		else
			TempAngle_P = 0;									// 传感器未检测到信号时默认无偏差
		Error_P = TempAngle_P-Last_TempAngle_P;					// 垂直偏差微分
		Last_TempAngle_P = TempAngle_P;									// 记忆垂直偏差
}*/
/**
 * @brief 电感数据处理函数（采集 + 归一化 + 偏差计算）
 * @note 每5ms由dianci函数调用，执行步骤：
 *       1. ADC采集4路电感原始值
 *       2. 归一化到0~100范围
 *       3. 计算水平偏差（差比和算法）+ 一阶低通滤波 + 死区处理
 *       4. 计算垂直偏差（同样处理）
 *       5. 计算微分（用于PID的D项）
 */
void InductorNormal (void)
{
    // ===== 1. 局部变量声明（Keil C51 要求放在函数开头） =====
    static float filtered_V = 0;   // 水平偏差滤波记忆值（静态变量，保留上次值）
    static float filtered_P = 0;   // 垂直偏差滤波记忆值（静态变量，保留上次值）
    float raw_V;                   // 原始水平偏差（未滤波）
    float raw_P;                   // 原始垂直偏差（未滤波）
    //float temp;                    // 临时变量（预留）

    // ===== 2. ADC采集4路电感原始值 =====
    ADC_GetValue(8, diangan[0]);     // P00 - 左垂直电感（最左侧）
    ADC_GetValue(9, diangan[1]);     // P01 - 左水平电感（左内侧）
    ADC_GetValue(10, diangan[2]);    // P02 - 右水平电感（右内侧）
    ADC_GetValue(11, diangan[3]);    // P03 - 右垂直电感（最右侧）

    // ===== 3. 归一化（映射到0~100） =====
    // 公式：(原始值 - 最小值) / (最大值 - 最小值) × 100
    // 最小值=100（无信号时的ADC值），最大值=1800（检测到黑线时的ADC值）
    leftV  = (float)(diangan[0] - 100.0) / (1800.0 - 100.0) * 100.0;
    leftP  = (float)(diangan[1] - 100.0) / (1800.0 - 100.0) * 100.0;
    rightP = (float)(diangan[2] - 100.0) / (1800.0 - 100.0) * 100.0;
    rightV = (float)(diangan[3] - 100.0) / (1800.0 - 100.0) * 100.0;

    // 限幅到0~100：防止归一化后超出范围
    leftV  = (leftV  < 0) ? 0 : ((leftV  > 100) ? 100 : leftV);
    leftP  = (leftP  < 0) ? 0 : ((leftP  > 100) ? 100 : leftP);
    rightP = (rightP < 0) ? 0 : ((rightP > 100) ? 100 : rightP);
    rightV = (rightV < 0) ? 0 : ((rightV > 100) ? 100 : rightV);

    // ===== 4. 水平偏差计算（用于舵机转向控制） =====
    // 4.1 差比和算法：偏差 = (左-右)/(左+右) × 100
    // 优点：对传感器灵敏度差异不敏感，归一化后范围约-100~+100
    if ((leftV + rightV) > 0) {
        raw_V = (float)(leftV - rightV) * 100.0f / (float)(leftV + rightV);
    } else {
        raw_V = 0;  // 防止除零（两个传感器都无信号）
    }

    // 4.2 一阶低通滤波：平滑信号，减少噪声
    // 公式：新值 = 系数×当前值 + (1-系数)×上次值
    // FILTER_COEFF=0.6：60%当前值 + 40%上次值
    filtered_V = FILTER_COEFF * raw_V + (1.0f - FILTER_COEFF) * filtered_V;
    TempAngle_V = (short)filtered_V;  // 转换为整数

    // 4.3 死区处理：小幅偏差强制归零，消除抖动
    // DEAD_ZONE=8：偏差在-8~+8之间时视为无偏差
    if (TempAngle_V > -DEAD_ZONE && TempAngle_V < DEAD_ZONE) {
        TempAngle_V = 0;
        filtered_V = 0;   // 同步清零滤波记忆，防止累积误差
    }

    // 4.4 微分计算（用于PID的D项）
    Error_V = TempAngle_V - Last_TempAngle_V;  // 偏差变化率
    Last_TempAngle_V = TempAngle_V;            // 记忆本次偏差

    // ===== 5. 垂直偏差计算（用于圆环识别） =====
    // 处理逻辑与水平偏差相同
    if ((leftP + rightP) > 0) {
        raw_P = (float)(leftP - rightP) * 100.0f / (float)(leftP + rightP);
    } else {
        raw_P = 0;
    }

    filtered_P = FILTER_COEFF * raw_P + (1.0f - FILTER_COEFF) * filtered_P;
    TempAngle_P = (short)filtered_P;

    if (TempAngle_P > -DEAD_ZONE && TempAngle_P < DEAD_ZONE) {
        TempAngle_P = 0;
        filtered_P = 0;
    }

    Error_P = TempAngle_P - Last_TempAngle_P;
    Last_TempAngle_P = TempAngle_P;
}

/**
 * @brief 电机控制函数（BTN7971半桥驱动）
 * @param duty1 左电机占空比（正值前进，负值后退）
 * @param duty2 右电机占空比（正值前进，负值后退）
 * @note BTN7971是半桥驱动芯片，每个电机需要两个PWM通道：
 *       左电机：P10(正转) + P22(反转)
 *       右电机：P24(正转) + P26(反转)
 */
void MotorCtrl (int16_t duty1, int16_t duty2)
{
    // 电机输出限幅（已注释，可根据需要启用）
    // if(duty1 > 2000) duty1 = 2000;
    // else if(duty1 < -2000) duty1 = -2000;
    // if(duty2 > 2000) duty2 = 2000;
    // else if(duty2 < -2000) duty2 = -2000;
    
    // ========== 左电机控制 ==========
    if(duty1 >= 0)  // 正转（前进）
    {
        PWM_SetDuty(0, 0, duty1);     // P10 - 左电机正转通道
        PWM_SetDuty(1, 1, 0);         // P22 - 左电机反转通道关闭
    }
    else  // 反转（后退）
    {
        PWM_SetDuty(0, 0, 0);         // P10 - 左电机正转通道关闭
        PWM_SetDuty(1, 1, 0-duty1);   // P22 - 左电机反转通道（取绝对值）
    }
    
    // ========== 右电机控制 ==========
    if(duty2 >= 0)  // 正转（前进）
    {
        PWM_SetDuty(1, 2, duty2);     // P24 - 右电机正转通道
        PWM_SetDuty(1, 3, 0);         // P26 - 右电机反转通道关闭
    }
    else  // 反转（后退）
    {
        PWM_SetDuty(1, 2, 0);         // P24 - 右电机正转通道关闭
        PWM_SetDuty(1, 3, 0-duty2);   // P26 - 右电机反转通道（取绝对值）
	}
}

