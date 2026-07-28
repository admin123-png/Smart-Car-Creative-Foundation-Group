#include "main.h"
#include "test_lsm6dsr.h"
#include "math.h"

signed short Acc_X, Acc_Y, Acc_Z;
signed short Gyro_X, Gyro_Y, Gyro_Z;

//非矩阵卡尔曼滤波，这些参数不用改
float Peried = 1/180.0;	//150			//卡尔曼积分周期
float KalmanGain =1.5;//卡尔曼增益1.5
float Q = 2;//过程噪声2.0		越小积分越慢，跟踪加速度计越慢越平滑   2.5
float R = 1.1;//测量噪声5000.0	越小跟踪加速度计越快           3
float Pitch,Roll;

float GYRO_Speed_Y,GYRO_Ang_Y,ACCEL_Ang_Y,ACC_GYRO_Ang_Y;
float GYRO_Speed_X,GYRO_Ang_X,ACCEL_Ang_X,ACC_GYRO_Ang_X;
float temp_p,temp_d;

void KalmanFilter(void);

unsigned char yl_IIC_LSM60DSR_GetID(unsigned char dev, unsigned char reg)
{
    unsigned char ID[1];
    IIC_ReadMultByteFromSlave(dev, reg, 1, ID);
    return ID[0];
}

void yl_IIC_LSM60DSR_Init(void)
{
    //加速度计52HZ（倾斜角检测功能工作在26HZ，因此加速度计ODR必须设置为>=26hz）,2g量程。
    IIC_WriteByteToSlave(LSM6DSR_ADDR,LSM6DSR_CTRL1_XL,0X20);
    //使能加速度计x,y,z轴
    IIC_WriteByteToSlave(LSM6DSR_ADDR,LSM6DSR_CTRL9_XL,0X38);
    //陀螺仪电平触发，加速度计高性能使能
    IIC_WriteByteToSlave(LSM6DSR_ADDR,LSM6DSR_CTRL6_C,0X40|0x10);
    //陀螺仪高性能使能
    IIC_WriteByteToSlave(LSM6DSR_ADDR,LSM6DSR_CTRL7_G,0X80);
    //加速度计INT2引脚失能,陀螺仪数据INT2使能
    IIC_WriteByteToSlave(LSM6DSR_ADDR,LSM6DSR_INT2_CTRL,0X03);
    //陀螺仪12.5hz  2000dps
    IIC_WriteByteToSlave(LSM6DSR_ADDR,LSM6DSR_CTRL2_G,0X1C);
    //使能陀螺仪x,y,z轴
    IIC_WriteByteToSlave(LSM6DSR_ADDR,LSM6DSR_CTRL10_C,0X38);
}

void yl_IIC_LSM60DSR_Read(signed short *ax,signed short *ay,signed short *az,signed short *gx,signed short *gy,signed short *gz)
{
    unsigned char buf[12];
    IIC_ReadMultByteFromSlave(LSM6DSR_ADDR, LSM6DSR_OUTX_L_GYRO, 12, buf);
    *ax=((uint16_t)buf[1]<<8)|buf[0];
    *ay=((uint16_t)buf[3]<<8)|buf[2];
    *az=((uint16_t)buf[5]<<8)|buf[4];
    *gx=((uint16_t)buf[7]<<8)|buf[6];
    *gy=((uint16_t)buf[9]<<8)|buf[8];
    *gz=((uint16_t)buf[11]<<8)|buf[10];
}

void Test_LSM6DSR(void)
{
    unsigned char res=0;
    char  txt[30];

    IIC_Init();                	//IIC初始化//IIC初始化
		PIN_InitPushPull(1, 7);			//初始化AD0引脚
		P17=0;											//AD0引脚拉低，AD0引脚拉高时请把.h文件中AD0的宏定义置一
    OLED_Init();                //LCD初始化
    delayms(100);
    OLED_CLS();                 //LCD清屏

    /*读取设备ID*/
    res = yl_IIC_LSM60DSR_GetID(LSM6DSR_ADDR, WHO_AM_LSM6D);

    OLED_P8x16Str(0,0,"  LSM6DSR Test");// 字符串显示
		OLED_P6x8Str(86, 6, "ID:");       //显示字符串
	  sprintf(txt,"0X%X ",res);
		OLED_P6x8Str(103, 6, txt);       //显示字符串
		
   

    yl_IIC_LSM60DSR_Init();
    while(1)
    {
				KalmanFilter();
				sprintf((char*)txt,"ax:%06d  P:%3.2f  ",Acc_X,Pitch);
				OLED_P6x8Str(0,2,txt);
				sprintf((char*)txt,"ay:%06d  R:%3.2f  ",Acc_Y,Roll);
        OLED_P6x8Str(0,3,txt);
        sprintf((char*)txt,"az:%06d",Acc_Z);
        OLED_P6x8Str(0,4,txt);
        sprintf((char*)txt,"gx:%06d",Gyro_X);
        OLED_P6x8Str(0,5,txt);
        sprintf((char*)txt,"gy:%06d",Gyro_Y);
        OLED_P6x8Str(0,6,txt);
        sprintf((char*)txt,"gz:%06d",Gyro_Z);
        OLED_P6x8Str(0,7,txt);
    }
}

/**
 * @file		非矩阵卡尔曼滤波 
 * @note      	输入角速度g_fAngleSpeed[0]，角度g_fAngleOfAcce
 * @note      	得到全局变量g_AngleOfCar
 * @date		  
 */
void KalmanFilter(void)
{
	//卡尔曼滤波局部参量
    static float Priori_Estimation_Y = 0;//先验估计
    static float Posterior_Estimation_Y = 0;//后验估计
    static float Priori_Convariance_Y = 0;//先验方差
    static float Posterior_Convariance_Y = 0;//后验方差
	
		static float Priori_Estimation_X = 0;//先验估计
    static float Posterior_Estimation_X = 0;//后验估计
    static float Priori_Convariance_X = 0;//先验方差
    static float Posterior_Convariance_X = 0;//后验方差
	
	yl_IIC_LSM60DSR_Read(&Gyro_X,&Gyro_Y,&Gyro_Z,&Acc_X,&Acc_Y,&Acc_Z);
	
	GYRO_Speed_Y= (float)((Gyro_Y)*0.00032); //转换系数0.00018波形正常   0.00015
    GYRO_Ang_Y+=GYRO_Speed_Y;  //积分角度
	ACCEL_Ang_Y = atan2((float)Acc_X,(float)Acc_Z)*(180.0/3.1415);
	temp_p=(ACCEL_Ang_Y-GYRO_Ang_Y)*0.091;//融合系数  //0.025
    GYRO_Ang_Y=GYRO_Ang_Y+temp_p;  
//    ACC_GYRO_Ang_Y=GYRO_Ang_Y;
	
	//卡尔曼滤波
    //1.时间更新(预测) : X(k|k-1) = A(k,k-1)*X(k-1|k-1) + B(k)*u(k) 
    Priori_Estimation_Y = Posterior_Estimation_Y + GYRO_Speed_Y*Peried;		//先验估计，积分获得角度     //g_fAngleSpeed[0]
    //2.更新先验协方差  : P(k|k-1) = A(k,k-1)*P(k-1|k-1)*A(k,k-1)'+Q(k) 
    Priori_Convariance_Y = (float)sqrt( Posterior_Convariance_Y * Posterior_Convariance_Y + Q * Q );
	
    //  卡尔曼后验估计：测量更新  
    // 1.计算卡尔曼增益  : K(k) = P(k|k-1)*H(k)' / (H(k)*P(k|k-1)*H(k)' + R(k)) /
    KalmanGain = (float)sqrt( Priori_Convariance_Y * Priori_Convariance_Y / ( Priori_Convariance_Y * Priori_Convariance_Y + R * R ) );
    //2.测量更新(校正): X(k|k) = X(k|k-1)+K(k)*(Z(k)-H(k)*X(k|k-1)) 
    Posterior_Estimation_Y  = Priori_Estimation_Y + KalmanGain * (GYRO_Ang_Y - Priori_Estimation_Y );    /////g_fAngleOfAcce
    // 3.更新后验协方差  : P(k|k) =（I-K(k)*H(k)）*P(k|k-1) 
    Posterior_Convariance_Y = (float)sqrt(( 1 - KalmanGain ) * Priori_Convariance_Y * Priori_Convariance_Y );
    //得到最终角度 
    Pitch = Posterior_Estimation_Y;
	if((Pitch > 180) || (Pitch < -180)) Pitch = 0;
	
	
	
	GYRO_Speed_X= (float)((Gyro_X)*0.00032); //转换系数0.00018波形正常   0.00015
    GYRO_Ang_X+=GYRO_Speed_X;  //积分角度
	ACCEL_Ang_X = atan2((float)Acc_Y,(float)Acc_Z)*(180.0/3.1415);
	temp_d=(ACCEL_Ang_X-GYRO_Ang_X)*0.091;//融合系数  //0.025
    GYRO_Ang_X=GYRO_Ang_X+temp_d;  
    //ACC_GYRO_Ang_X=GYRO_Ang_X;
	
	//卡尔曼滤波
    //1.时间更新(预测) : X(k|k-1) = A(k,k-1)*X(k-1|k-1) + B(k)*u(k) 
    Priori_Estimation_X = Posterior_Estimation_X + GYRO_Speed_X*Peried;		//先验估计，积分获得角度     //g_fAngleSpeed[0]
    //2.更新先验协方差  : P(k|k-1) = A(k,k-1)*P(k-1|k-1)*A(k,k-1)'+Q(k) 
    Priori_Convariance_X = (float)sqrt( Posterior_Convariance_X * Posterior_Convariance_X + Q * Q );
	
    //  卡尔曼后验估计：测量更新  
    // 1.计算卡尔曼增益  : K(k) = P(k|k-1)*H(k)' / (H(k)*P(k|k-1)*H(k)' + R(k)) /
    KalmanGain = (float)sqrt( Priori_Convariance_X * Priori_Convariance_X / ( Priori_Convariance_X * Priori_Convariance_X + R * R ) );
    //2.测量更新(校正): X(k|k) = X(k|k-1)+K(k)*(Z(k)-H(k)*X(k|k-1)) 
    Posterior_Estimation_X  = Priori_Estimation_X + KalmanGain * (GYRO_Ang_X - Priori_Estimation_X );    /////g_fAngleOfAcce
    // 3.更新后验协方差  : P(k|k) =（I-K(k)*H(k)）*P(k|k-1) 
    Posterior_Convariance_X = (float)sqrt(( 1 - KalmanGain ) * Priori_Convariance_X * Priori_Convariance_X );
    //得到最终角度 
    Roll = Posterior_Estimation_X;
	if((Roll > 180) || (Roll < -180)) Roll = 0;

}


